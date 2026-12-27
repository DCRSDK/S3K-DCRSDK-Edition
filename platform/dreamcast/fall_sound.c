/* TONGARA-EXTRAS: see fall_sound.h. A thread behind the game's reads the file into a ring; that thread and the game's
 * frame both top up the sound chip from it, so neither a slow read nor a busy frame is heard. */
#include <kos.h>
#include <dc/sound/sound.h>
#include <dc/sound/stream.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include "fall_sound.h"
#include "music_format.h"
#include "stream_direct.h"

#define RING_BYTES (128u * 1024u)        /* three quarters of a second */
#define READ_BYTES (16u * 1024u)
#define READY_BYTES (32u * 1024u)        /* read before it starts */
#define STREAM_BYTES 16384u              /* each side's, in the sound chip's memory */
#define HEADER_BYTES 2048u
#define SOUND_MEMORY (40u * 1024u)       /* the two sides, and room for what goes round them */
#define START_MS 113u                    /* the picture is some 7 frames behind the game: the sound waits for it */
#define FADE_STEP 30057                  /* of 32768: 0.75 dB, ten times a second, as the game's music fade */

static uint8_t *ring, *output;
static kthread_t *reader;
static mutex_t lock = MUTEX_INITIALIZER;
static volatile unsigned read_pos, write_pos, wanted, playing, quitting, failed;
static unsigned rate, total;
static uint32_t asked_ms;                /* when the game asked for it */
static volatile int fading;
static int gain, fade_left;
static snd_stream_hnd_t stream = SND_STREAM_INVALID;
static char file[96];

static void *next_samples(snd_stream_hnd_t from, int bytes, int *got)
{
    (void)from;
    unsigned want = bytes > 0 ? (unsigned)bytes & ~3u : 0u;
    if (want > STREAM_BYTES * 2u)
        want = STREAM_BYTES * 2u;
    const unsigned ready = write_pos - read_pos, take = ready < want ? ready : want;
    const unsigned at = read_pos % RING_BYTES, first = take < RING_BYTES - at ? take : RING_BYTES - at;
    memcpy(output, ring + at, first);
    memcpy(output + first, ring, take - first);
    memset(output + take, 0, want - take);
    if (fading) {
        int16_t *sample = (int16_t *)output;
        for (unsigned i = 0; i < take / 4u; i++, sample += 2) {
            if (!fade_left--) {
                gain = gain * FADE_STEP / 32768;
                fade_left = (int)rate / 10;
            }
            sample[0] = (int16_t)(sample[0] * gain / 32768);
            sample[1] = (int16_t)(sample[1] * gain / 32768);
        }
    }
    read_pos += take;
    *got = (int)want;
    return output;
}

#if DC_STREAM_DIRECT
static size_t next_samples_direct(snd_stream_hnd_t from, uintptr_t left, uintptr_t right, size_t bytes)
{
    int got = 0;
    const int16_t *samples = next_samples(from, (int)bytes, &got);
    return s3k_stream_direct_put(left, right, samples, got, STREAM_BYTES / 2u);
}
#endif

static int begin(void)
{
    mutex_lock(&lock);
    stream = snd_stream_alloc(next_samples, STREAM_BYTES);
    if (stream != SND_STREAM_INVALID) {
#if DC_STREAM_DIRECT
        snd_stream_set_callback_direct(stream, next_samples_direct);
#endif
        snd_stream_start(stream, rate, 1);
        snd_stream_volume(stream, 255);
        playing = 1;
    }
    mutex_unlock(&lock);
    return playing != 0;
}

static void *read_file(void *unused)
{
    (void)unused;
    uint8_t header[88];
    S3kMusicInfo info;
    file_t f = fs_open(file, O_RDONLY);
    int good = f != FILEHND_INVALID && fs_read(f, header, sizeof header) == (ssize_t)sizeof header
        && s3k_music_header(header, sizeof header, fs_total(f), &info) && info.codec == 16 && info.channels == 2
        && fs_seek(f, HEADER_BYTES, SEEK_SET) == (off_t)HEADER_BYTES;
    if (good) {
        rate = info.rate;
        total = info.total * 4u;
    }
    while (good && !quitting) {
        unsigned count = total - write_pos;
        if (count > READ_BYTES)
            count = READ_BYTES;
        const int room = count && RING_BYTES - (write_pos - read_pos) >= READ_BYTES;
        if (room) {
            good = fs_read(f, ring + write_pos % RING_BYTES, count) == (ssize_t)count;
            if (good)
                write_pos += count;
        }
        if (good && wanted && !playing && (uint32_t)timer_ms_gettime64() - asked_ms >= START_MS && (write_pos >= READY_BYTES || write_pos == total))
            good = begin();
        s3k_fall_sound_frame();
        if (playing && read_pos == total)
            break;
        if (!room || playing)
            thd_sleep(2);
    }
    for (unsigned left = good ? STREAM_BYTES / 2u * 1000u / rate : 0u; left > 2u && !quitting; left -= 2u)
        thd_sleep(2);                    /* what the sound chip still has of it */
    failed = !good;
    if (f != FILEHND_INVALID)
        fs_close(f);
    mutex_lock(&lock);
    playing = 0;
    if (stream != SND_STREAM_INVALID) {
        snd_stream_stop(stream);
        snd_stream_destroy(stream);
        stream = SND_STREAM_INVALID;
    }
    mutex_unlock(&lock);
    return NULL;
}

void s3k_fall_sound_frame(void)
{
    if (!playing)
        return;
    mutex_lock(&lock);
    if (playing)
        snd_stream_poll(stream);
    mutex_unlock(&lock);
}

void s3k_fall_sound_stop(void)
{
    if (!reader)
        return;
    quitting = 1;
    thd_join(reader, NULL);
    reader = NULL;
    free(ring);
    ring = NULL;
}

int s3k_fall_sound_prepare(const char *path)
{
    s3k_fall_sound_stop();
    if (snd_mem_available() < SOUND_MEMORY)
        return 0;
    ring = memalign(32, RING_BYTES + STREAM_BYTES * 2u);
    if (!ring)
        return 0;
    output = ring + RING_BYTES;
    snprintf(file, sizeof file, "%s", path);
    read_pos = write_pos = wanted = playing = quitting = failed = 0;
    fading = 0;
    gain = 32768;
    fade_left = 0;
    reader = thd_create(false, read_file, NULL);
    if (!reader) {
        free(ring);
        ring = NULL;
        return 0;
    }
    thd_set_prio(reader, PRIO_DEFAULT + 1);
    return 1;
}

int s3k_fall_sound_start(void)
{
    if (!reader || failed) {
        s3k_fall_sound_stop();
        return 0;
    }
    asked_ms = (uint32_t)timer_ms_gettime64();
    wanted = 1;
    return 1;
}

int s3k_fall_sound_fade(void)
{
    if (!reader)
        return 0;
    fading = 1;
    return 1;
}
