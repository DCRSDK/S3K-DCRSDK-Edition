#include "runtime.h"
#include "sample_aica.h"
#include "sample_voices.h"
#include <kos.h>
#include <dc/sound/sound.h>
#include <dc/sound/sfxmgr.h>
#include <dc/sound/aica_comm.h>
#include <dc/spu.h>
#include <dc/g2bus.h>
#include <stddef.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* Unmodified KOS driver and 4410 Hz timer. Setup, grouped starts and
 * controls are timestamped packets executed by the stock ARM queue. */
enum {
    COMMAND_QUEUE = 0x10000,
    DRIVER_CLOCK = 0x21000,
    PENDING_COUNT = 1024,
    SAMPLE_SLOTS = 32,
    NATIVE_PCM_FIRST = 28,
    FM_HOST_BYTES = 48 * 1024,
    COMMAND_LEAD_TICKS = 176,
    WHITE_LENGTH = 57337,
    PSG_BYTES = 57408,
    FM_SLOTS = 24,
    PCM_LOOP_BYTES = 1024 * sizeof(int16_t),
    /* The stock 32744-byte queue holds fewer than 342 96-byte commands.
     * Keep room for every queued START plus all 24 currently sounding loops. */
    PCM_LOOP_COUNT = 384,
    FM_PCM_BYTES = PCM_LOOP_COUNT * PCM_LOOP_BYTES
};

typedef struct {
    uint32_t words[24];
    uint64_t time;
} SampleCommand;

typedef struct {
    unsigned frequency;
    unsigned volume;
    unsigned pan;
    bool valid;
} ChannelControls;

static ChaotixDcSampleBank bank;
static uint32_t sample_base;
static uint8_t *fm_compressed_pool;
static uint32_t psg_base;
static uint32_t pcm_base;
static uint8_t fm_host_tail[FM_HOST_BYTES] __attribute__((aligned(32)));
static unsigned fm_resident_bytes;
static uint32_t native_pcm_base;
static unsigned native_pcm_bytes;
static uint32_t native_pcm_offset[CHAOTIX_PCM_SAMPLES];
static unsigned native_pcm_length[CHAOTIX_PCM_SAMPLES];
static unsigned native_pcm_rate[CHAOTIX_PCM_SAMPLES];
static ChaotixSoundSampleRequest native_pcm_pending[CHAOTIX_PCM_CHANNELS];
static unsigned native_pcm_starts;
static uint64_t committed_time;
static unsigned clock_rebases;
static unsigned clock_rebase_ticks;
static unsigned clock_slew_steps;
static int clock_slew_ticks;

typedef struct {
    unsigned wave;
    unsigned references;
    uint32_t last_use;
    bool valid;
} ResidentLoop;

typedef struct {
    unsigned queue_offset;
    unsigned slot;
    unsigned loop;
} QueuedLoop;

static ResidentLoop resident_loops[PCM_LOOP_COUNT];
static unsigned loop_capacity = PCM_LOOP_COUNT;
/* Values are cache indices plus one; zero means no resident copy. */
static uint16_t *resident_wave;
static unsigned playing_loop[FM_SLOTS];
static QueuedLoop queued_loops[PCM_LOOP_COUNT];
static unsigned queued_loop_read;
static unsigned queued_loop_count;
static uint32_t loop_use_clock;
static unsigned loop_evictions;
static uint64_t buffer_block_started;
static uint64_t buffer_block_us;
static uint64_t queue_block_started;
static uint64_t queue_block_us;
static uint64_t producer_block_us;
static unsigned late_peak_ticks;
static uint32_t prepared_slots;
static uint8_t compressed_loop[512] __attribute__((aligned(32)));
static int16_t decoded_loop[1024] __attribute__((aligned(32)));
static unsigned loop_decodes;
static unsigned loop_cache_hits;
static unsigned loop_upload_bytes;
static unsigned loop_prepare_peak_us;
static int channels[SAMPLE_SLOTS];
static unsigned allocated_channels;
static SampleCommand pending[PENDING_COUNT];
static unsigned pending_count;
static unsigned pending_read;
static uint32_t publication_mask;
static mutex_t pending_lock = MUTEX_INITIALIZER;
static unsigned queued_groups;
static unsigned pcm_reuse_waits;
static unsigned pitch_floor_count;
static ChannelControls controls[SAMPLE_SLOTS];
static bool clock_started;
static uint32_t origin;
static uint32_t last_stamp;
static unsigned late_commands;
static unsigned submitted_commands;
static unsigned queue_waits;
static unsigned pending_peak;
static bool load_hold;
static bool channels_muted;
static uint32_t saved_attenuation[SAMPLE_SLOTS];
static unsigned load_mutes;

static uint64_t report_wall;
static uint32_t report_clock;
static unsigned fm_rate_min = UINT32_MAX;
static unsigned fm_rate_max;

static uint32_t clock_now(void)
{
    return g2_read_32(SPU_RAM_UNCACHED_BASE + DRIVER_CLOCK);
}

/* A queued START owns its loop until the ARM executes it. At that point
 * its reference becomes the sounding reference, and the preceding loop can
 * be released. KOS publishes tail only after process_one finishes. Reading
 * head first and tail second gives a conservative snapshot: this thread is
 * the sole writer of head, while the ARM can only advance tail. */
static void retire_loop_starts(unsigned head, unsigned tail, unsigned size)
{
    unsigned unread = (head + size - tail) % size;
    while (queued_loop_count) {
        const QueuedLoop *start = &queued_loops[queued_loop_read];
        unsigned distance = (start->queue_offset + size - tail) % size;
        if (distance < unread) {
            break;
        }
        unsigned previous = playing_loop[start->slot];
        if (previous) {
            assert(resident_loops[previous - 1].references);
            resident_loops[previous - 1].references--;
        }
        playing_loop[start->slot] = start->loop + 1;
        queued_loop_read = (queued_loop_read + 1) % PCM_LOOP_COUNT;
        queued_loop_count--;
    }
}

static void finish_block(uint64_t *started, uint64_t *total)
{
    if (*started) {
        *total += timer_us_gettime64() - *started;
        *started = 0;
    }
}

/* The command consumer owns load muting. Wait for ARM writes to finish,
 * then change only our channels' TL, retaining their current hardware levels. */
static bool silence_load_hold(void)
{
    mutex_lock(&pending_lock);
    bool starved = load_hold;
    mutex_unlock(&pending_lock);
    if (starved == channels_muted) {
        return starved;
    }

    uintptr_t queue = SPU_RAM_UNCACHED_BASE + COMMAND_QUEUE;
    unsigned head = g2_read_32(queue + offsetof(aica_queue_t, head));
    unsigned tail = g2_read_32(queue + offsetof(aica_queue_t, tail));
    if (head != tail) {
        return true;
    }

    g2_ctx_t context = g2_lock();
    for (unsigned slot = 0; slot < allocated_channels; slot++) {
        uintptr_t address = 0xa0700000 + channels[slot] * 0x80 + 0x28;
        g2_fifo_wait();
        uint32_t control = g2_read_32_raw(address);
        if (starved) {
            saved_attenuation[slot] = control & 0xff00;
            control |= 0xff00;
        } else {
            control = (control & ~0xff00u) | saved_attenuation[slot];
        }
        g2_write_32_raw(address, control);
    }
    g2_fifo_wait();
    g2_unlock(context);
    mutex_lock(&pending_lock);
    channels_muted = starved;
    mutex_unlock(&pending_lock);
    load_mutes += starved;
    return starved;
}

bool chaotix_dc_sample_aica_idle(void)
{
    uintptr_t queue = SPU_RAM_UNCACHED_BASE + COMMAND_QUEUE;
    return g2_read_32(queue + offsetof(aica_queue_t, head)) ==
           g2_read_32(queue + offsetof(aica_queue_t, tail));
}

void chaotix_dc_sample_aica_hold(bool hold)
{
    mutex_lock(&pending_lock);
    load_hold = hold;
    mutex_unlock(&pending_lock);
}

bool chaotix_dc_sample_aica_held(void)
{
    mutex_lock(&pending_lock);
    bool held = load_hold && channels_muted;
    mutex_unlock(&pending_lock);
    return held && chaotix_dc_sample_aica_idle();
}

uint32_t chaotix_dc_sample_aica_clock(void)
{
    return clock_now();
}

void chaotix_dc_sample_aica_delay(uint32_t ticks)
{
    /* Called while the consumer has acknowledged the load hold. Commands
     * already pending keep their native order across the filesystem stall. */
    mutex_lock(&pending_lock);
    assert(load_hold && channels_muted);
    origin += ticks;
    last_stamp += ticks;
    mutex_unlock(&pending_lock);
}

/* Share immutable decoded loops across voices and queued notes. Only an
 * unreferenced entry can be replaced; note starts never rewrite a loop that
 * the ARM is playing or has not consumed yet. */
static int prepare_pcm_loop(aica_cmd_t *packet, aica_channel_t *channel)
{
    unsigned slot = packet->misc[0];
    unsigned wave_index = packet->misc[1];
    assert(slot < FM_SLOTS && wave_index < bank.wave_count);
    assert(channel->cmd & AICA_CH_START_DELAY);
    assert(!(prepared_slots & (1u << slot)));

    uint64_t began = timer_us_gettime64();
    unsigned entry = resident_wave[wave_index];
    if (!entry) {
        unsigned oldest = loop_capacity;
        for (unsigned index = 0; index < loop_capacity; index++) {
            const ResidentLoop *candidate = &resident_loops[index];
            if (candidate->references) {
                continue;
            }
            if (!candidate->valid) {
                oldest = index;
                break;
            }
            if (oldest == loop_capacity || candidate->last_use < resident_loops[oldest].last_use) {
                oldest = index;
            }
        }
        if (oldest == loop_capacity) {
            return -1;
        }
        entry = oldest + 1;
        ResidentLoop *replacement = &resident_loops[oldest];
        if (replacement->valid) {
            resident_wave[replacement->wave] = 0;
            loop_evictions++;
        }
        uint32_t destination = pcm_base + oldest * PCM_LOOP_BYTES;
        const ChaotixDcSampleWave *wave = &bank.waves[wave_index];
        unsigned upload_bytes = wave->length;
        if (bank.version == 3) {
            bool decoded = chaotix_dc_sample_decode_pcm8(wave,
                                                         fm_compressed_pool + wave->offset,
                                                         wave->stored_bytes,
                                                         (int8_t *)decoded_loop,
                                                         sizeof(decoded_loop));
            /* The complete compressed pool was validated at startup. */
            assert(decoded);
            (void)decoded;
        } else {
            unsigned resident = 0;
            if (wave->offset < fm_resident_bytes) {
                resident = fm_resident_bytes - wave->offset;
                if (resident > wave->length / 2) {
                    resident = wave->length / 2;
                }
                spu_memread(compressed_loop, sample_base + wave->offset, resident);
            }
            if (resident < wave->length / 2) {
                memcpy(compressed_loop + resident,
                       fm_host_tail + (wave->offset + resident - fm_resident_bytes),
                       wave->length / 2 - resident);
            }
            chaotix_dc_sample_decode(decoded_loop, compressed_loop, wave->length);
            upload_bytes *= sizeof(int16_t);
        }
        spu_memload_sq(destination, decoded_loop, upload_bytes);
        loop_upload_bytes += upload_bytes;
        *replacement = (ResidentLoop){.wave = wave_index, .valid = true};
        resident_wave[wave_index] = entry;
        loop_decodes++;
    } else {
        loop_cache_hits++;
    }
    ResidentLoop *loop = &resident_loops[entry - 1];
    loop->last_use = ++loop_use_clock;
    prepared_slots |= 1u << slot;
    channel->base = pcm_base + (entry - 1) * PCM_LOOP_BYTES;
    channel->type = bank.version == 3 ? AICA_SM_8BIT : AICA_SM_16BIT;
    unsigned elapsed = (unsigned)(timer_us_gettime64() - began);
    if (elapsed > loop_prepare_peak_us) {
        loop_prepare_peak_us = elapsed;
    }
    return (int)(entry - 1);
}

void chaotix_dc_sample_aica_poll(void)
{
    if (silence_load_hold()) {
        return;
    }

    /* This consumer alone submits packets; load and shutdown hold/join it. */
    for (;;) {
        mutex_lock(&pending_lock);
        if (!clock_started || !pending_count || pending[pending_read].time >= committed_time) {
            mutex_unlock(&pending_lock);
            return;
        }
        SampleCommand command = pending[pending_read];
        uint32_t frame_origin = origin;
        mutex_unlock(&pending_lock);

        aica_cmd_t *packet = (aica_cmd_t *)command.words;
        aica_channel_t *channel = (aica_channel_t *)packet->cmd_data;
        uint32_t stamp = frame_origin + (uint32_t)(command.time / 5);
        if ((int32_t)(stamp - last_stamp) < 0) {
            stamp = last_stamp;
        }
        uintptr_t queue = SPU_RAM_UNCACHED_BASE + COMMAND_QUEUE;
        unsigned head = g2_read_32(queue + offsetof(aica_queue_t, head));
        unsigned tail = g2_read_32(queue + offsetof(aica_queue_t, tail));
        unsigned size = g2_read_32(queue + offsetof(aica_queue_t, size));
        assert(size);
        retire_loop_starts(head, tail, size);
        unsigned room = size - (head + size - tail) % size;
        if (room < sizeof(command.words) + 256) {
            queue_waits++;
            if (!queue_block_started) {
                queue_block_started = timer_us_gettime64();
            }
            return;
        }
        finish_block(&queue_block_started, &queue_block_us);

        bool group = packet->cmd == AICA_CMD_NONE;
        bool pcm_start = !group && (channel->cmd & AICA_CH_CMD_MASK) == AICA_CH_CMD_START &&
                         channel->type == AICA_SM_ADPCM;
        unsigned slot = packet->misc[0];
        int loop = -1;
        if (group) {
            /* Stock process_chn interprets cmd_id as a channel mask for SYNC.
             * The packet follows every delayed START at this native time. */
            packet->cmd = AICA_CMD_CHAN;
            channel->cmd = AICA_CH_CMD_START | AICA_CH_START_SYNC;
            prepared_slots = 0;
            queued_groups++;
        } else if (pcm_start) {
            loop = prepare_pcm_loop(packet, channel);
            if (loop < 0) {
                pcm_reuse_waits++;
                if (!buffer_block_started) {
                    buffer_block_started = timer_us_gettime64();
                }
                return;
            }
            finish_block(&buffer_block_started, &buffer_block_us);
        }

        packet->timestamp = stamp;
        int lateness = (int32_t)(clock_now() - stamp);
        if (lateness >= 0) {
            late_commands++;
            if ((unsigned)lateness > late_peak_ticks) {
                late_peak_ticks = (unsigned)lateness;
            }
        }
        if (pcm_start) {
            assert(queued_loop_count < PCM_LOOP_COUNT);
            unsigned next = (queued_loop_read + queued_loop_count) % PCM_LOOP_COUNT;
            queued_loops[next] = (QueuedLoop){head, slot, (unsigned)loop};
            queued_loop_count++;
            resident_loops[loop].references++;
        }
        snd_sh4_to_aica(command.words, 24);
        submitted_commands++;
        last_stamp = stamp;
        mutex_lock(&pending_lock);
        pending_read = (pending_read + 1) % PENDING_COUNT;
        pending_count--;
        mutex_unlock(&pending_lock);
    }
}

static aica_channel_t *new_command(unsigned slot, uint64_t time)
{
    mutex_lock(&pending_lock);
    uint64_t blocked = pending_count == PENDING_COUNT ? timer_us_gettime64() : 0;
    while (pending_count == PENDING_COUNT) {
        assert(clock_started);
        mutex_unlock(&pending_lock);
        thd_pass();
        mutex_lock(&pending_lock);
    }
    if (blocked) {
        producer_block_us += timer_us_gettime64() - blocked;
    }
    SampleCommand *command = &pending[(pending_read + pending_count) % PENDING_COUNT];
    memset(command, 0, sizeof(*command));
    command->time = time;
    aica_cmd_t *packet = (aica_cmd_t *)command->words;
    packet->size = 24;
    packet->cmd = AICA_CMD_CHAN;
    packet->cmd_id = channels[slot];
    packet->misc[0] = slot;
    return (aica_channel_t *)packet->cmd_data;
}

static void post_command(void)
{
    pending_count++;
    if (pending_count > pending_peak) {
        pending_peak = pending_count;
    }
    mutex_unlock(&pending_lock);
}

static unsigned legal_frequency(unsigned frequency)
{
    /* Avoid KOS's mantissa wrap below OCT=-8. This is the nearest legal
     * hardware pitch, rather than wrapping a sub-minimum rate up an octave. */
    if (frequency < 172) {
        pitch_floor_count++;
        return 172;
    }
    unsigned base = 5644800;
    int octave = 7;
    while (frequency < base && octave > -8) {
        base >>= 1;
        octave--;
    }
    if (frequency >= 2 * base) {
        return 2 * base - 1;
    }
    return frequency;
}

void chaotix_dc_sample_start(unsigned slot,
                             unsigned wave,
                             unsigned frequency,
                             unsigned volume,
                             unsigned pan,
                             bool delayed,
                             uint64_t time)
{
    frequency = legal_frequency(frequency);
    aica_channel_t *channel = new_command(slot, time);
    channel->cmd = AICA_CH_CMD_START | (delayed ? AICA_CH_START_DELAY : 0);
    if (wave < bank.wave_count) {
        if (frequency < fm_rate_min) {
            fm_rate_min = frequency;
        }
        if (frequency > fm_rate_max) {
            fm_rate_max = frequency;
        }
        aica_cmd_t *packet = (aica_cmd_t *)((uint8_t *)channel - sizeof(aica_cmd_t));
        packet->misc[1] = wave;
        channel->base = sample_base + bank.waves[wave].offset;
        channel->length = bank.waves[wave].length;
        /* Internal preparation marker only: poll replaces it with the
         * decoded PCM type before any packet reaches the stock ARM driver. */
        channel->type = AICA_SM_ADPCM;
    } else {
        unsigned kind = wave - bank.wave_count;
        channel->base = psg_base + (kind == 0 ? 0 : kind == 1 ? 32 : 64);
        channel->length = kind == 0 ? 8 : kind == 1 ? 16 : WHITE_LENGTH;
        channel->type = AICA_SM_8BIT;
    }
    channel->loop = 1;
    /* LEA is the loop boundary, not the last sample index. The bank and
     * host audition use the full sample count; subtracting one shortens
     * the period, especially for the eight-sample PSG tone. */
    channel->loopend = channel->length;
    channel->freq = frequency;
    channel->vol = volume;
    channel->pan = pan;
    controls[slot] = (ChannelControls){frequency, volume, pan, true};
    post_command();
}

void chaotix_dc_sample_update(
    unsigned slot, unsigned frequency, unsigned volume, unsigned pan, uint64_t time)
{
    frequency = legal_frequency(frequency);
    ChannelControls *previous = &controls[slot];
    if (previous->valid && previous->frequency == frequency && previous->volume == volume &&
        previous->pan == pan) {
        return;
    }
    aica_channel_t *channel = new_command(slot, time);
    channel->cmd = AICA_CH_CMD_UPDATE;
    if (!previous->valid || previous->frequency != frequency) {
        channel->cmd |= AICA_CH_UPDATE_SET_FREQ;
    }
    if (!previous->valid || previous->volume != volume) {
        channel->cmd |= AICA_CH_UPDATE_SET_VOL;
    }
    if (!previous->valid || previous->pan != pan) {
        channel->cmd |= AICA_CH_UPDATE_SET_PAN;
    }
    channel->freq = frequency;
    channel->vol = volume;
    channel->pan = pan;
    *previous = (ChannelControls){frequency, volume, pan, true};
    post_command();
}

void chaotix_dc_sample_sync(unsigned first_slot, uint64_t time)
{
    (void)time;
    for (unsigned layer = 0; layer < 4; layer++) {
        publication_mask |= 1u << channels[first_slot + layer];
    }
}

void chaotix_dc_sample_publish(uint64_t time)
{
    if (!publication_mask) {
        return;
    }
    aica_channel_t *channel = new_command(0, time);
    aica_cmd_t *packet = (aica_cmd_t *)((uint8_t *)channel - sizeof(aica_cmd_t));
    /* Internal marker becomes a stock ARM SYNC packet at submission. Each
     * publication ends its own group; same-time driver visits stay distinct. */
    packet->cmd = AICA_CMD_NONE;
    packet->cmd_id = publication_mask;
    publication_mask = 0;
    post_command();
}

bool chaotix_dc_sample_aica_begin(void)
{
    _Static_assert(AICA_CMDSTR_CHANNEL_SIZE == 24, "Installed KOS packet layout");
    FILE *file = fopen(chaotix_dc_bank_path(), "rb");
    if (!file || !chaotix_dc_sample_bank_read(&bank, file)) {
        chaotix_dc_report("Unable to load %s\n", chaotix_dc_bank_path());
        if (file) {
            fclose(file);
        }
        return false;
    }
    bool ok = true;
    uint8_t chunk[4096] __attribute__((aligned(32)));
    if (bank.version == 3) {
        /* The compressed pool is resident in SH-4 RAM: note preparation is
         * bounded RAM-to-RAM decoding followed by a single PCM8 upload. */
        fm_compressed_pool = malloc(bank.sample_bytes);
        ok = fm_compressed_pool != NULL;
        if (ok) {
            ok = fread(fm_compressed_pool, 1, bank.sample_bytes, file) == bank.sample_bytes;
        }
        for (unsigned index = 0; ok && index < bank.wave_count; index++) {
            const ChaotixDcSampleWave *wave = &bank.waves[index];
            ok = chaotix_dc_sample_decode_pcm8(wave,
                                               fm_compressed_pool + wave->offset,
                                               wave->stored_bytes,
                                               (int8_t *)decoded_loop,
                                               sizeof(decoded_loop));
        }
    } else if (bank.sample_bytes < FM_HOST_BYTES) {
        ok = false;
    } else {
        /* Retain old-bank playback for controlled rollback comparisons. */
        fm_resident_bytes = bank.sample_bytes - FM_HOST_BYTES;
        sample_base = snd_mem_malloc(fm_resident_bytes);
        ok = sample_base != 0;
        for (unsigned offset = 0; ok && offset < bank.sample_bytes;) {
            unsigned count = bank.sample_bytes - offset;
            if (count > sizeof(chunk)) {
                count = sizeof(chunk);
            }
            ok = fread(chunk, 1, count, file) == count;
            if (ok) {
                if (offset < fm_resident_bytes) {
                    unsigned resident = fm_resident_bytes - offset;
                    if (resident > count) {
                        resident = count;
                    }
                    spu_memload_sq(sample_base + offset, chunk, resident);
                    if (resident < count) {
                        memcpy(fm_host_tail, chunk + resident, count - resident);
                    }
                } else {
                    memcpy(fm_host_tail + (offset - fm_resident_bytes), chunk, count);
                }
                offset += count;
            }
        }
    }
    ok = ok && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    resident_wave = calloc(bank.wave_count, sizeof(*resident_wave));
    ok = ok && resident_wave != NULL;
    psg_base = snd_mem_malloc(PSG_BYTES);
    /* Legacy banks keep their large resident ADPCM prefix. Preserve their
     * former 96 KiB workspace; the PCM8 bank uses the larger loop cache. */
    loop_capacity = bank.version == 3 ? PCM_LOOP_COUNT : FM_SLOTS * 2;
    pcm_base = snd_mem_malloc(loop_capacity * PCM_LOOP_BYTES);
    ok = ok && psg_base != 0 && pcm_base != 0;
    uint16_t bits = 0x8000;
    unsigned white_index = 0;
    for (unsigned offset = 0; ok && offset < PSG_BYTES;) {
        unsigned count = PSG_BYTES - offset;
        if (count > sizeof(chunk)) {
            count = sizeof(chunk);
        }
        memset(chunk, 0, count);
        for (unsigned index = 0; index < count; index++) {
            unsigned position = offset + index;
            if (position < 4) {
                chunk[index] = 127;
            } else if (position >= 32 && position < 48) {
                /* First shifted bit from the native 0x8000 LFSR is zero;
                 * its sole one arrives at index14. */
                chunk[index] = position == 46 ? 127 : 0;
            } else if (position >= 64 && white_index < WHITE_LENGTH) {
                unsigned feedback = (bits ^ (bits >> 3)) & 1;
                bits = (uint16_t)((bits >> 1) | (feedback << 15));
                chunk[index] = (bits & 1) ? 127 : 0;
                white_index++;
            }
        }
        spu_memload_sq(psg_base + offset, chunk, count);
        offset += count;
    }
    for (; ok && allocated_channels < SAMPLE_SLOTS; allocated_channels++) {
        int channel = snd_sfx_chn_alloc();
        if (channel < 0 || channel >= 32) {
            if (channel >= 0) {
                snd_sfx_chn_free(channel);
            }
            ok = false;
            break;
        }
        channels[allocated_channels] = channel;
    }
    if (!ok) {
        chaotix_dc_sample_aica_end();
        return false;
    }
    chaotix_dc_sample_voices_begin(&bank);
    printf("DC samples46: direct PCM8 FM; LZ4 pool in main RAM; "
           "resident PCM percussion; one ARM timeline; no PCM stream; "
           "32 channels; %u AICA bytes; %u RAM metadata bytes; %u RAM pool bytes\n",
           fm_resident_bytes + PSG_BYTES + loop_capacity * PCM_LOOP_BYTES + native_pcm_bytes,
           bank.patch_count * (unsigned)sizeof(*bank.patches) +
               bank.wave_count * (unsigned)sizeof(*bank.waves),
           fm_compressed_pool ? bank.sample_bytes : FM_HOST_BYTES);
    return true;
}

void chaotix_dc_sample_aica_start_clock(void)
{
    mutex_lock(&pending_lock);
    origin = clock_now() + COMMAND_LEAD_TICKS;
    last_stamp = origin;
    clock_started = true;
    report_wall = timer_us_gettime64();
    report_clock = origin;
    mutex_unlock(&pending_lock);
}

/* Called once after the native refresh has published every note and control.
 * Track the producer slowly so ordinary frame jitter does not cause repeated
 * 20ms phase jumps. Preserve native event spacing within each refresh. Only an
 * exhausted lookahead needs a hard recovery; no extra sequencer ticks run. */
void chaotix_dc_sample_aica_commit(uint64_t time)
{
    if (!clock_started) {
        chaotix_dc_sample_aica_start_clock();
    }
    mutex_lock(&pending_lock);
    assert(time >= committed_time);
    uint32_t now = clock_now();
    uint32_t start = origin + (uint32_t)(committed_time / 5);
    int lead = (int32_t)(start - now);
    if (lead <= 0) {
        unsigned shift = now + COMMAND_LEAD_TICKS - start;
        origin += shift;
        clock_rebases++;
        clock_rebase_ticks += shift;
    } else {
        /* At most two 4410Hz ticks (0.454ms) of phase correction per refresh.
         * The deadband avoids following the ARM timer's single-tick noise.
         * Moving both ways also removes excess latency after a slow interval. */
        int correction = (COMMAND_LEAD_TICKS - lead) / 16;
        if (correction > 2) {
            correction = 2;
        } else if (correction < -2) {
            correction = -2;
        }
        origin += correction;
        clock_slew_ticks += correction;
        clock_slew_steps += correction != 0;
    }
    committed_time = time;
    mutex_unlock(&pending_lock);
}

bool chaotix_dc_sample_pcm_load(const ChaotixPcmBank *source)
{
    unsigned owners[CHAOTIX_PCM_SAMPLES];
    for (unsigned index = 0; index < CHAOTIX_PCM_SAMPLES; index++) {
        const ChaotixPcmSample *sample = &source->samples[index];
        if (!sample->data || sample->length < 2 || sample->length > 65535 || !sample->pitch ||
            sample->pitch > 0x800) {
            return false;
        }
        /* The native mixer decrements before reading: its final byte is not
         * played. This is source behavior, not an AICA endpoint adjustment. */
        native_pcm_length[index] = sample->length - 1;
        uint64_t numerator = UINT64_C(53693175) * 3 * sample->pitch;
        uint64_t denominator = UINT64_C(7) * 1046 * 2 * 2048;
        native_pcm_rate[index] = (unsigned)((numerator + denominator / 2) / denominator);
        owners[index] = index;
        for (unsigned previous = 0; previous < index; previous++) {
            if (source->samples[previous].length == sample->length &&
                memcmp(source->samples[previous].data, sample->data, sample->length) == 0) {
                owners[index] = owners[previous];
                break;
            }
        }
        if (owners[index] == index) {
            native_pcm_offset[index] = native_pcm_bytes;
            native_pcm_bytes += (native_pcm_length[index] + 31) & ~31u;
        } else {
            native_pcm_offset[index] = native_pcm_offset[owners[index]];
        }
    }
    native_pcm_base = snd_mem_malloc(native_pcm_bytes);
    if (!native_pcm_base) {
        return false;
    }
    uint8_t chunk[4096] __attribute__((aligned(32)));
    for (unsigned index = 0; index < CHAOTIX_PCM_SAMPLES; index++) {
        if (owners[index] != index) {
            continue;
        }
        unsigned length = native_pcm_length[index];
        for (unsigned offset = 0; offset < length;) {
            unsigned count = length - offset;
            if (count > sizeof(chunk)) {
                count = sizeof(chunk);
            }
            memset(chunk, 0, sizeof(chunk));
            for (unsigned byte = 0; byte < count; byte++) {
                chunk[byte] = source->samples[index].data[offset + byte] ^ 0x80;
            }
            spu_memload_sq(
                native_pcm_base + native_pcm_offset[index] + offset, chunk, (count + 31) & ~31u);
            offset += count;
        }
    }
    printf(
        "DC PCM37: resident_bytes=%u total_aica_bytes=%u FM_host_bytes=%u; four one-shot voices\n",
        native_pcm_bytes,
        fm_resident_bytes + PSG_BYTES + loop_capacity * PCM_LOOP_BYTES + native_pcm_bytes,
        fm_compressed_pool ? bank.sample_bytes : FM_HOST_BYTES);
    return true;
}

bool chaotix_dc_sample_pcm_queue(unsigned voice, unsigned sample, unsigned left, unsigned right)
{
    if (voice >= CHAOTIX_PCM_CHANNELS || sample >= CHAOTIX_PCM_SAMPLES || left > 15 || right > 15 ||
        !native_pcm_base) {
        return false;
    }
    /* The last request wins before the next mixer visit. An all-zero request
     * cancels pending work only; it must not stop a currently playing sound. */
    native_pcm_pending[voice] = (ChaotixSoundSampleRequest){
        .play = (sample | left | right) != 0,
        .sample = sample,
        .left_level = left,
        .right_level = right,
    };
    return true;
}

void chaotix_dc_sample_pcm_commit(uint64_t time)
{
    for (unsigned voice = 0; voice < CHAOTIX_PCM_CHANNELS; voice++) {
        ChaotixSoundSampleRequest *request = &native_pcm_pending[voice];
        if (!request->play) {
            continue;
        }
        unsigned left = request->left_level + 1;
        unsigned right = request->right_level + 1;
        unsigned loud = left > right ? left : right;
        unsigned quiet = left < right ? left : right;
        unsigned pan = 128;
        if (left != right) {
            /* AICA attenuates one side in 3 dB steps. Choose the nearest step
             * to the original independent four-bit levels, not linear pan. */
            unsigned attenuation = (unsigned)floorf(2 * log2f((float)loud / quiet) + 0.5f);
            pan = left > right ? 127 - attenuation * 8 : 128 + attenuation * 8;
        }
        /* Native channel gain = (level+1)/8, PWM scale = 65536/1047.
         * AICA PCM8 expands by 256. The small native rounding/interpolation
         * and final PWM saturation are not reproduced by hardware mixing. */
        unsigned volume = (unsigned)floorf(loud * (32.0f * 255 / 1047) + 0.5f);
        unsigned sample = request->sample;
        unsigned slot = NATIVE_PCM_FIRST + voice;
        aica_channel_t *channel = new_command(slot, time);
        channel->cmd = AICA_CH_CMD_START | AICA_CH_START_DELAY;
        channel->base = native_pcm_base + native_pcm_offset[sample];
        channel->type = AICA_SM_8BIT;
        channel->length = native_pcm_length[sample];
        channel->loopend = channel->length;
        channel->loop = 0;
        channel->freq = native_pcm_rate[sample];
        channel->vol = volume;
        channel->pan = pan;
        post_command();
        publication_mask |= 1u << channels[slot];
        native_pcm_starts++;
        request->play = false;
    }
    chaotix_dc_sample_publish(time);
}

void chaotix_dc_sample_aica_report(void)
{
    printf("DC sample commands: submitted=%u late=%u waits=%u pending_peak=%u\n",
           submitted_commands,
           late_commands,
           queue_waits,
           pending_peak);
    printf("DC sample gaps: load_mutes=%u muted=%u; sample_ram=%u metadata=%u pool_ram=%u\n",
           load_mutes,
           channels_muted,
           fm_resident_bytes + PSG_BYTES + loop_capacity * PCM_LOOP_BYTES + native_pcm_bytes,
           bank.patch_count * (unsigned)sizeof(*bank.patches) +
               bank.wave_count * (unsigned)sizeof(*bank.waves),
           fm_compressed_pool ? bank.sample_bytes : FM_HOST_BYTES);
    printf("DC sample sync36: groups_queued=%u pcm_reuse_waits=%u pitch_floor=%u; stock KOS "
           "firmware\n",
           queued_groups,
           pcm_reuse_waits,
           pitch_floor_count);
    uint64_t wall = timer_us_gettime64();
    uint32_t clock = clock_now();
    printf("DC sample clock36: wall_us=%llu arm_ticks=%lu stamp_lead_ticks=%ld pending=%u\n",
           (unsigned long long)(wall - report_wall),
           (unsigned long)(clock - report_clock),
           (long)(int32_t)(last_stamp - clock),
           pending_count);
    printf("DC sample rates36: fm_rate_min=%u fm_rate_max=%u\n",
           fm_rate_min == UINT32_MAX ? 0 : fm_rate_min,
           fm_rate_max);
    report_wall = wall;
    report_clock = clock;
    printf("DC sample PCM46: buffers=%u decodes=%u cache_hits=%u upload_bytes=%u "
           "prepare_peak_us=%u; no ADPCM playback channels\n",
           loop_capacity * PCM_LOOP_BYTES,
           loop_decodes,
           loop_cache_hits,
           loop_upload_bytes,
           loop_prepare_peak_us);
    printf("DC PCM37 timing: starts=%u committed_frames=%llu rebases=%u rebase_ticks=%u\n",
           native_pcm_starts,
           (unsigned long long)committed_time,
           clock_rebases,
           clock_rebase_ticks);
    printf("DC clock38: slew_steps=%u slew_ticks=%d recovery_count=%u recovery_ticks=%u "
           "target_lead_ticks=%u\n",
           clock_slew_steps,
           clock_slew_ticks,
           clock_rebases,
           clock_rebase_ticks,
           COMMAND_LEAD_TICKS);
    printf("DC audio86: resident_loops=%u evictions=%u late_peak_ticks=%u "
           "buffer_block_us=%llu queue_block_us=%llu producer_block_us=%llu\n",
           loop_decodes - loop_evictions,
           loop_evictions,
           late_peak_ticks,
           (unsigned long long)buffer_block_us,
           (unsigned long long)queue_block_us,
           (unsigned long long)producer_block_us);
    chaotix_dc_sample_voices_report();
}

void chaotix_dc_sample_aica_end(void)
{
    /* Caller stops/shuts down the driver before releasing sample RAM. */
    for (unsigned index = 0; index < allocated_channels; index++) {
        snd_sfx_chn_free(channels[index]);
    }
    allocated_channels = 0;
    if (sample_base) {
        snd_mem_free(sample_base);
        sample_base = 0;
    }
    if (psg_base) {
        snd_mem_free(psg_base);
        psg_base = 0;
    }
    if (pcm_base) {
        snd_mem_free(pcm_base);
        pcm_base = 0;
    }
    if (native_pcm_base) {
        snd_mem_free(native_pcm_base);
        native_pcm_base = 0;
    }
    free(fm_compressed_pool);
    fm_compressed_pool = NULL;
    fm_resident_bytes = 0;
    free(resident_wave);
    resident_wave = NULL;
    memset(resident_loops, 0, sizeof(resident_loops));
    memset(playing_loop, 0, sizeof(playing_loop));
    queued_loop_read = 0;
    queued_loop_count = 0;
    chaotix_dc_sample_bank_destroy(&bank);
}
