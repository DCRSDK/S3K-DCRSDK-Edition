/* Host model of the installed command queue, testing the actual SH-4 transport
 * code. This establishes queue/order properties, not AICA hardware timing. */
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef SAMPLE46_BANK_PATH
#define SAMPLE46_BANK_PATH "dc/build/sample-audio46/chaotix-fm46.bank"
#endif
#ifndef SAMPLE46_REFERENCE_PATH
#define SAMPLE46_REFERENCE_PATH "dc/build/sample-audio46/reference-pcm8.bin"
#endif
#define __ARCH_TYPES_H
#define uint32 uint32_t
#define uint8 uint8_t
#include <dc/sound/aica_comm.h>
#undef uint32
#undef uint8
#define SPU_RAM_UNCACHED_BASE 0xa0800000u
#define MUTEX_INITIALIZER 0
typedef int mutex_t;
typedef int g2_ctx_t;
static unsigned fake_head;
static unsigned fake_tail;
static unsigned fake_clock = 12;
static uint32_t registers[32];
static uint32_t volume_registers[32];
static uint32_t pitch_registers[32];
static uint32_t sample_addresses[32];
static unsigned sample_lengths[32];
static bool sample_playing[32];
static unsigned sample_widths[32];
static uint8_t sound_ram[2 * 1024 * 1024];

static uint64_t timer_us_gettime64(void)
{
    return (uint64_t)fake_clock * 1000000 / 4410;
}

static unsigned execute_count;
static uint32_t executed_mask;
static bool bus_locked;
static uint32_t arm_packets[1024][24];
static unsigned arm_count;
static unsigned arm_read;

static void mutex_lock(mutex_t *m)
{
    assert(!*m);
    *m = 1;
}

static void mutex_unlock(mutex_t *m)
{
    assert(*m);
    *m = 0;
}

static void thd_pass(void)
{
    assert(!"Unexpected queue backpressure in fixture");
}

static g2_ctx_t g2_lock(void)
{
    assert(!bus_locked);
    bus_locked = true;
    return 0;
}

static void g2_unlock(g2_ctx_t c)
{
    (void)c;
    assert(bus_locked);
    bus_locked = false;
}

static void g2_fifo_wait(void)
{
}

static uint32_t g2_read_32(uintptr_t a)
{
    if (a == SPU_RAM_UNCACHED_BASE + 0x21000) {
        return fake_clock;
    }
    if (a >= 0xa0700000u && a < 0xa0701000u && (a & 127) == 0x18) {
        return pitch_registers[(a - 0xa0700000u) / 128];
    }
    a -= SPU_RAM_UNCACHED_BASE + 0x10000;
    if (a == offsetof(aica_queue_t, head)) {
        return fake_head;
    }
    if (a == offsetof(aica_queue_t, tail)) {
        return fake_tail;
    }
    if (a == offsetof(aica_queue_t, size)) {
        return 32744;
    }
    assert(0);
    return 0;
}

static uint32_t g2_read_32_raw(uintptr_t a)
{
    assert(bus_locked && a >= 0xa0700000u && a < 0xa0701000u);
    unsigned channel = (a - 0xa0700000u) / 128;
    return (a & 127) == 0x28 ? volume_registers[channel] : registers[channel];
}

static void g2_write_32_raw(uintptr_t a, uint32_t value)
{
    assert(bus_locked && fake_head == fake_tail);
    unsigned channel = (a - 0xa0700000u) / 128;
    assert(channel < 32);
    if ((a & 127) == 0x28) {
        volume_registers[channel] = value;
        return;
    }
    registers[channel] = value;
    if (value & 0x8000) {
        execute_count++;
        executed_mask = 0;
        for (unsigned i = 0; i < 32; i++) {
            if (registers[i] & 0x4000) {
                executed_mask |= 1u << i;
            }
        }
        registers[channel] &= ~0x8000;
        for (unsigned index = 0; index < 28; index++) {
            sample_playing[index] = (registers[index] & 0x4000) != 0;
        }
    }
}

static int snd_sh4_to_aica(void *p, uint32_t words)
{
    assert(words == 24 && arm_count < 1024);
    memcpy(arm_packets[arm_count++], p, 96);
    fake_head = (fake_head + 96) % 32744;
    return 0;
}

static unsigned group_executed_at;
static unsigned update_executed_at;

/* Match stock process_cmd_queue/process_chn dispatch, including timestamp
 * strictness and START_SYNC's channel-mask interpretation. The SH-4 does
 * not run while this simulated ARM owner executes due packets. */
static void arm_drain(void)
{
    while (arm_read < arm_count) {
        aica_cmd_t *packet = (aica_cmd_t *)arm_packets[arm_read];
        if (packet->timestamp && packet->timestamp >= fake_clock) {
            break;
        }
        aica_channel_t *channel = (aica_channel_t *)packet->cmd_data;
        if (channel->cmd & AICA_CH_START_SYNC) {
            assert((channel->cmd & AICA_CH_CMD_MASK) == AICA_CH_CMD_START);
            execute_count++;
            executed_mask = packet->cmd_id;
            group_executed_at = fake_clock;
            for (unsigned i = 0; i < 32; i++) {
                if (packet->cmd_id & (1u << i)) {
                    registers[i] |= 0x4000;
                    sample_playing[i] = true;
                }
            }
        } else if ((channel->cmd & AICA_CH_CMD_MASK) == AICA_CH_CMD_START) {
            assert(channel->loopstart == 0 && channel->loopend == channel->length);
            assert(channel->type == AICA_SM_16BIT || channel->type == AICA_SM_8BIT);
            registers[packet->cmd_id] = 0x200;
            sample_addresses[packet->cmd_id] = channel->base;
            sample_lengths[packet->cmd_id] = channel->length;
            sample_widths[packet->cmd_id] = channel->type == AICA_SM_8BIT ? 1 : 2;
            sample_playing[packet->cmd_id] = !(channel->cmd & AICA_CH_START_DELAY);
        } else {
            assert((channel->cmd & AICA_CH_CMD_MASK) == AICA_CH_CMD_UPDATE);
            update_executed_at = fake_clock;
        }
        arm_read++;
        fake_tail = (fake_tail + 96) % 32744;
    }
}

static unsigned allocation_cursor = 0x30000;

static uint32_t snd_mem_malloc(size_t count)
{
    count = (count + 31) & ~31u;
    unsigned address = allocation_cursor;
    assert(count <= sizeof(sound_ram) - address);
    allocation_cursor += count;
    return address;
}

static void snd_mem_free(uint32_t a)
{
    (void)a;
}

static unsigned sound_ram_reads;

static void spu_memread(void *destination, uintptr_t source, size_t count)
{
    sound_ram_reads++;
    assert(source + count <= sizeof(sound_ram));
    memcpy(destination, sound_ram + source, count);
}

static void spu_memload_sq(uint32_t destination, void *source, size_t count)
{
    assert(destination + count <= sizeof(sound_ram));
    /* Reject overwriting any loop still audible while future commands wait. */
    for (unsigned channel = 0; channel < 28; channel++) {
        if (sample_playing[channel]) {
            unsigned end =
                sample_addresses[channel] + sample_lengths[channel] * sample_widths[channel];
            assert(destination + count <= sample_addresses[channel] || destination >= end);
        }
    }
    for (unsigned index = arm_read; index < arm_count; index++) {
        aica_cmd_t *packet = (aica_cmd_t *)arm_packets[index];
        aica_channel_t *command = (aica_channel_t *)packet->cmd_data;
        if ((command->cmd & AICA_CH_CMD_MASK) == AICA_CH_CMD_START &&
            !(command->cmd & AICA_CH_START_SYNC)) {
            unsigned bytes = command->length * (command->type == AICA_SM_8BIT ? 1 : 2);
            assert(destination + count <= command->base || destination >= command->base + bytes);
        }
    }
    memcpy(sound_ram + destination, source, count);
}

static unsigned next_channel;

static int snd_sfx_chn_alloc(void)
{
    return next_channel++;
}

static void snd_sfx_chn_free(int c)
{
    (void)c;
}

#include "audio.h"
#include "sample_aica_under_test.inc"

void chaotix_dc_sample_voices_begin(const ChaotixDcSampleBank *b)
{
    (void)b;
}

void chaotix_dc_sample_voices_report(void)
{
}

static uint64_t native_time;

uint64_t chaotix_dc_sample_time(void)
{
    return native_time;
}

void chaotix_dc_sample_voices_advance(unsigned frames)
{
    native_time += frames;
}

bool chaotix_dc_sample_voices_apply(const ChaotixSound *sound,
                                    const ChaotixPsg *psg,
                                    bool volume_only)
{
    (void)sound;
    (void)psg;
    (void)volume_only;
    return true;
}

static void prepare_voice(unsigned first, uint64_t time)
{
    for (unsigned i = 0; i < 4; i++) {
        chaotix_dc_sample_start(first + i, 0, 22050, 40, 128, true, time);
    }
    chaotix_dc_sample_sync(first, time);
}

int main(void)
{
    ChaotixDcSampleWave waves[] = {{0, 1024, 0}, {512, 1024, 0}, {1024, 1024, 0}};
    bank.wave_count = 3;
    bank.waves = waves;
    sample_base = 0x30000;
    fm_resident_bytes = 1536;
    committed_time = UINT64_MAX;
    pcm_base = 0x80000;
    resident_wave = calloc(3, sizeof(*resident_wave));
    assert(resident_wave);
    memset(sound_ram + sample_base, 0x81, 1536);
    for (unsigned i = 0; i < 28; i++) {
        channels[i] = i;
    }
    allocated_channels = 28;
    registers[30] = 0x4200;
    volume_registers[30] = 0x87651424;
    volume_registers[0] = 0x12342324;
    fake_head = fake_tail = 32744 - 48;
    chaotix_dc_sample_aica_start_clock();

    prepare_voice(0, 500);
    prepare_voice(4, 500);
    chaotix_dc_sample_publish(500);
    chaotix_dc_sample_update(0, 24000, 41, 0, 520);
    chaotix_dc_sample_aica_poll();
    assert(arm_count == 10 && pending_count == 0 && execute_count == 0);
    assert(fake_head < 1000); /* Packets crossed the ARM queue boundary. */
    fake_clock = origin + 100;
    arm_drain();
    assert(execute_count == 0);
    fake_clock = origin + 101;
    arm_drain();
    assert(execute_count == 1 && executed_mask == 255 && group_executed_at == origin + 101);
    assert(update_executed_at == 0);
    fake_clock = origin + 105;
    arm_drain();
    assert(update_executed_at == origin + 105 && fake_head == fake_tail);
    assert(registers[30] == 0x4200);
    puts("PASS: eight delayed channels start and receive later controls on ARM timestamps without "
         "another SH-4 poll; ring wrap preserved.");

    unsigned groups_before = execute_count;
    for (unsigned note = 0; note < 3; note++) {
        for (unsigned layer = 0; layer < 4; layer++) {
            chaotix_dc_sample_start(layer, note, 2123, 40, 128, true, 1000 + note * 100);
        }
        chaotix_dc_sample_sync(0, 1000 + note * 100);
        chaotix_dc_sample_publish(1000 + note * 100);
    }
    chaotix_dc_sample_aica_poll();
    assert(pending_count == 0 && pcm_reuse_waits == 0);
    unsigned uploads = loop_upload_bytes;
    chaotix_dc_sample_aica_poll();
    assert(loop_upload_bytes == uploads && pending_count == 0);
    for (unsigned note = 0; note < 3; note++) {
        fake_clock = origin + 201 + note * 20;
        arm_drain();
        assert(execute_count == groups_before + note + 1);
        chaotix_dc_sample_aica_poll();
    }
    assert(pending_count == 0 && fake_head == fake_tail);
    puts("PASS: all three future PCM retriggers queued immediately; no playing/queued loop "
         "overwrite.");

    groups_before = execute_count;
    prepare_voice(0, 1500);
    chaotix_dc_sample_publish(1500);
    prepare_voice(0, 1500);
    chaotix_dc_sample_publish(1500);
    chaotix_dc_sample_aica_poll();
    fake_clock = origin + 301;
    arm_drain();
    chaotix_dc_sample_aica_poll();
    arm_drain();
    assert(execute_count == groups_before + 2 && pending_count == 0);
    puts("PASS: distinct native same-time publications retain both retriggers.");

    chaotix_dc_sample_update(0, 22050, 12, 128, 1600);
    chaotix_dc_sample_aica_hold(true);
    chaotix_dc_sample_aica_poll();
    assert(channels_muted && load_mutes == 1 && pending_count == 1);
    assert(volume_registers[0] == 0x1234ff24);
    assert(volume_registers[30] == 0x87651424);
    assert(chaotix_dc_sample_aica_held());
    uint32_t old_origin = origin;
    chaotix_dc_sample_aica_delay(13230);
    assert(origin == old_origin + 13230);
    chaotix_dc_sample_aica_hold(false);
    chaotix_dc_sample_aica_poll();
    assert(!channels_muted && pending_count == 0);
    assert(volume_registers[0] == 0x12342324);
    fake_clock = 20000;
    arm_drain();
    puts("PASS: explicit load hold preserves pending notes and restores hardware levels.");

    const unsigned lengths[] = {8, 16, 57337};
    for (unsigned kind = 0; kind < 3; kind++) {
        unsigned index = (pending_read + pending_count) % PENDING_COUNT;
        chaotix_dc_sample_start(24 + kind, bank.wave_count + kind, 22050, 40, 128, false, 2000);
        aica_channel_t *channel = (aica_channel_t *)((aica_cmd_t *)pending[index].words)->cmd_data;
        assert(channel->loopend == lengths[kind] && channel->freq == 22050);
    }
    assert(legal_frequency(169) == 172 && legal_frequency(88200) == 88200);
    puts("PASS: Samples35 full loop endpoints and requested pitch retained.");
    /* Start a fresh real bank load through the actual resident uploader. */
    pending_count = 0;
    pending_read = 0;
    prepared_slots = 0;
    publication_mask = 0;
    allocated_channels = 0;
    committed_time = 0;
    clock_started = false;
    clock_rebases = 0;
    sample_base = 0;
    fm_resident_bytes = 0;
    memset(sample_playing, 0, sizeof(sample_playing));
    memset(playing_loop, 0, sizeof(playing_loop));
    queued_loop_count = 0;
    queued_loop_read = 0;
    free(resident_wave);
    resident_wave = NULL;
    memset(&bank, 0, sizeof(bank));
    memset(resident_loops, 0, sizeof(resident_loops));
    fake_head = fake_tail = 0;
    arm_read = arm_count = 0;
    fake_clock = 100;
    assert(chaotix_dc_sample_aica_begin());
    assert(allocated_channels == 32);
    FILE *file = fopen("dc/knuckles.32x", "rb");
    uint8_t *rom = malloc(0x300000);
    assert(file && rom && fread(rom, 1, 0x300000, file) == 0x300000);
    fclose(file);
    ChaotixPcmBank pcm = {0};
    ChaotixSoundArt art = {0};
    assert(chaotix_pcm_bank_load(&pcm, rom, 0x300000));
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    free(rom);
    assert(chaotix_dc_sample_pcm_load(&pcm));
    assert(native_pcm_bytes == 114368);
    assert(allocation_cursor <= sizeof(sound_ram));
    const unsigned expected_rates[22] = {11000, 11000, 11000, 11000, 11000, 8728,  6542,  11000,
                                         11000, 11000, 11000, 11000, 11000, 11000, 11000, 11000,
                                         8239,  11000, 8239,  11000, 8239,  11000};
    for (unsigned index = 0; index < 22; index++) {
        assert(native_pcm_rate[index] == expected_rates[index]);
        assert(native_pcm_length[index] == pcm.samples[index].length - 1);
        for (unsigned byte = 0; byte < native_pcm_length[index]; byte++) {
            assert(sound_ram[native_pcm_base + native_pcm_offset[index] + byte] ==
                   (uint8_t)(pcm.samples[index].data[byte] ^ 0x80));
        }
    }
    assert(native_pcm_offset[4] == native_pcm_offset[5]);
    assert(native_pcm_offset[5] == native_pcm_offset[6]);
    printf("PASS: all 22 PCM entries match original bytes, endpoints and pitches; 17 waveforms; %u "
           "sound RAM bytes free.\n",
           (unsigned)sizeof(sound_ram) - allocation_cursor);

    file = fopen(SAMPLE46_BANK_PATH, "rb");
    assert(file);
    ChaotixDcSampleBank reference = {0};
    assert(chaotix_dc_sample_bank_read(&reference, file));
    uint8_t *original_pool = malloc(reference.sample_bytes);
    assert(original_pool &&
           fread(original_pool, 1, reference.sample_bytes, file) == reference.sample_bytes);
    fclose(file);
    assert(bank.version == 3 && sample_base == 0 && fm_resident_bytes == 0);
    assert(memcmp(original_pool, fm_compressed_pool, bank.sample_bytes) == 0);
    retire_loop_starts(fake_head, fake_tail, 32744);
    unsigned reads_before = sound_ram_reads;
    FILE *pcm_reference = fopen(SAMPLE46_REFERENCE_PATH, "rb");
    assert(pcm_reference);
    uint32_t reference_count;
    assert(fread(&reference_count, 4, 1, pcm_reference) == 1);
    assert(reference_count == bank.wave_count);
    int8_t expected_loop[1024];
    for (unsigned wave = 0; wave < bank.wave_count; wave++) {
        uint32_t words[24] = {0};
        aica_cmd_t *packet = (aica_cmd_t *)words;
        aica_channel_t *channel = (aica_channel_t *)packet->cmd_data;
        packet->misc[1] = wave;
        channel->cmd = AICA_CH_CMD_START | AICA_CH_START_DELAY;
        prepared_slots = 0;
        assert(prepare_pcm_loop(packet, channel) >= 0);
        uint16_t count;
        assert(fread(&count, 2, 1, pcm_reference) == 1);
        assert(count == bank.waves[wave].length);
        assert(fread(expected_loop, 1, count, pcm_reference) == count);
        assert(channel->type == AICA_SM_8BIT);
        assert(memcmp(expected_loop, sound_ram + channel->base, count) == 0);
    }
    assert(sound_ram_reads == reads_before);
    assert(fgetc(pcm_reference) == EOF);
    fclose(pcm_reference);
    free(original_pool);
    chaotix_dc_sample_bank_destroy(&reference);
    printf("PASS: all %u FM loops match direct PCM8 exports; no sound-RAM reads during note "
           "preparation.\n",
           bank.wave_count);

    /* Fill the ARM queue with distinct future loops while older loops are
     * sounding. Cycle beyond the resident capacity without freeing pinned art. */
    committed_time = UINT64_MAX;
    chaotix_dc_sample_aica_start_clock();
    unsigned pressure_evictions = loop_evictions;
    prepared_slots = 0;
    for (unsigned batch = 0; batch < 8; batch++) {
        for (unsigned group = 0; group < 60; group++) {
            unsigned first = (group % 6) * 4;
            uint64_t time = 1000 + batch * 1000 + group * 5;
            for (unsigned layer = 0; layer < 4; layer++) {
                unsigned wave = (batch * 240 + group * 4 + layer) % bank.wave_count;
                chaotix_dc_sample_start(first + layer, wave, 22050, 40, 128, true, time);
            }
            chaotix_dc_sample_sync(first, time);
            chaotix_dc_sample_publish(time);
        }
        chaotix_dc_sample_aica_poll();
        assert(pending_count == 0 && pcm_reuse_waits == 0);
        fake_clock = origin + 260 + batch * 200;
        arm_drain();
        assert(fake_head == fake_tail);
        arm_count = arm_read = 0;
    }
    assert(loop_evictions > pressure_evictions);
    retire_loop_starts(fake_head, fake_tail, 32744);
    unsigned references = 0;
    for (unsigned entry = 0; entry < PCM_LOOP_COUNT; entry++) {
        references += resident_loops[entry].references;
    }
    assert(references == 24 && queued_loop_count == 0);
    puts("PASS: 1920 distinct future starts preserve queued and playing loops through eviction and "
         "ring wrap.");
    committed_time = 0;
    clock_started = false;

    assert(chaotix_dc_sample_pcm_queue(0, 1, 15, 7));
    assert(chaotix_dc_sample_pcm_queue(0, 0, 0, 0));
    chaotix_dc_sample_pcm_commit(0);
    assert(pending_count == 0);
    assert(chaotix_dc_sample_pcm_queue(0, 1, 15, 7));
    assert(chaotix_dc_sample_pcm_queue(0, 3, 15, 7));
    chaotix_dc_sample_pcm_commit(0);
    assert(pending_count == 2);
    aica_channel_t *pcm_start =
        (aica_channel_t *)((aica_cmd_t *)pending[pending_read].words)->cmd_data;
    assert(pcm_start->base == native_pcm_base + native_pcm_offset[3]);
    assert(pcm_start->loop == 0 && pcm_start->vol == 125 && pcm_start->pan == 111);
    chaotix_dc_sample_aica_poll();
    assert(arm_count == 0); /* Uncommitted native refresh cannot reach hardware. */
    chaotix_dc_sample_aica_commit(368);
    chaotix_dc_sample_aica_poll();
    assert(arm_count == 2);
    fake_clock += COMMAND_LEAD_TICKS + 1;
    arm_drain();
    assert(sample_playing[28]);
    assert(chaotix_dc_sample_pcm_queue(0, 0, 0, 0));
    chaotix_dc_sample_pcm_commit(368);
    assert(pending_count == 0 && sample_playing[28]);
    puts("PASS: latest request wins; zero cancels pending start without stopping playing sound; "
         "one-shot/levels and frame publication preserved.");

    /* Obtain expected starts from the original PCM queue, including sample 0
     * when its levels are nonzero. That is a real sample, not a no-op. */
    unsigned expected_starts[3600] = {0};
    unsigned expected_total = 0;
    ChaotixAudio reference_audio;
    chaotix_audio_begin(&reference_audio);
    chaotix_sound_queue(&reference_audio.sound, 1);
    for (unsigned refresh = 0; refresh < 3600; refresh++) {
        assert(chaotix_audio_interrupt(&reference_audio, &art));
        ChaotixSoundSampleRequest requests[4];
        if (chaotix_sound_take_samples(&reference_audio.sound, requests)) {
            for (unsigned voice = 0; voice < 4; voice++) {
                ChaotixSoundSampleRequest *request = &requests[voice];
                assert(chaotix_pcm_queue(&reference_audio.pcm,
                                         &pcm,
                                         voice,
                                         request->sample,
                                         request->left_level,
                                         request->right_level));
                expected_starts[refresh] +=
                    reference_audio.pcm.channels[voice].queued_sample != NULL;
            }
        }
        int16_t pair[2][2];
        chaotix_pcm_mix(&reference_audio.pcm, pair);
        expected_total += expected_starts[refresh];
    }

    /* Exercise the actual native transfer/render integration for the song. */
    chaotix_pcm_bank_destroy(&pcm);
    memset(sample_playing, 0, sizeof(sample_playing));
    arm_read = arm_count = 0;
    fake_head = fake_tail = 0;
    committed_time = 0;
    clock_started = false;
    pending_count = 0;
    pending_read = 0;
    native_pcm_starts = 0;
    ChaotixAudio audio;
    chaotix_audio_begin(&audio);
    chaotix_sound_queue(&audio.sound, 1);
    for (unsigned refresh = 0; refresh < 3600; refresh++) {
        fake_clock = 1000 + (refresh * 4410u) / 60;
        arm_drain();
        assert(chaotix_audio_interrupt(&audio, &art));
        assert(chaotix_audio_transfer_samples(&audio, &pcm));
        int16_t output[CHAOTIX_AUDIO_FRAME_SAMPLES][2];
        unsigned count = chaotix_audio_samples_for_refresh(refresh);
        unsigned starts_before = native_pcm_starts;
        chaotix_audio_render(&audio, output, count);
        assert(native_pcm_starts - starts_before == expected_starts[refresh]);
        for (unsigned frame = 0; frame < count; frame++) {
            assert(output[frame][0] == 0 && output[frame][1] == 0);
        }
        chaotix_dc_sample_aica_commit(native_time);
        chaotix_dc_sample_aica_poll();
    }
    fake_clock += 200;
    arm_drain();
    printf("Observed PCM starts=%u native time=%llu\n",
           native_pcm_starts,
           (unsigned long long)native_time);
    assert(native_pcm_starts == expected_total && expected_total == 409 && native_time == 1323000);
    assert(pending_count == 0 && arm_count == arm_read);
    assert(clock_rebases == 0);
    puts("PASS: 60 seconds of original Door Into Summer issues all 409 PCM starts after freeing "
         "CPU samples; no PCM mix, no normal-cadence clock rebase.");

    uint32_t before_stall = origin;
    fake_clock += 2000;
    chaotix_dc_sample_pcm_queue(0, 1, 15, 15);
    chaotix_dc_sample_pcm_commit(native_time);
    chaotix_dc_sample_update(0, 22050, 50, 128, native_time);
    chaotix_dc_sample_aica_commit(native_time + 368);
    chaotix_dc_sample_aica_poll();
    assert(origin > before_stall && clock_rebases == 1);
    assert(((aica_cmd_t *)arm_packets[arm_count - 1])->timestamp ==
           ((aica_cmd_t *)arm_packets[arm_count - 3])->timestamp);
    assert(((aica_cmd_t *)arm_packets[arm_count - 1])->timestamp ==
           fake_clock + COMMAND_LEAD_TICKS);
    puts("PASS: stalled native frame shifts PCM and FM commands together onto the same future "
         "deadline.");
    /* Synthetic frame jitter, with block durations taken from the supplied
     * hardware logs. This is not a recovered per-frame hardware recording. */
    const unsigned block_us[] = {5131687, 5018543, 5008895, 5019822, 5002890};
    uint64_t elapsed_us = 0;
    uint64_t frames = 0;
    clock_started = false;
    committed_time = 0;
    clock_rebases = 0;
    clock_slew_steps = 0;
    clock_slew_ticks = 0;
    unsigned old_rebases = 0;
    unsigned old_added_ticks = 0;
    uint32_t baseline_origin = 0;
    for (unsigned interval = 0; interval < 5; interval++) {
        for (unsigned frame = 0; frame < 300; frame++) {
            /* Alternating +/-8ms displacement has zero sum over the block. */
            uint64_t within = (uint64_t)block_us[interval] * frame / 300;
            if (frame & 1) {
                within += 8000;
            }
            fake_clock = 1000 + (unsigned)((elapsed_us + within) * 4410 / 1000000);
            if (!frames) {
                baseline_origin = fake_clock + 88;
            }
            uint32_t old_start = baseline_origin + (uint32_t)((frames * 22050 / 60) / 5);
            if ((int32_t)(old_start - fake_clock) < 11) {
                unsigned shift = fake_clock + 88 - old_start;
                baseline_origin += shift;
                old_added_ticks += shift;
                old_rebases++;
            }
            uint32_t before = origin;
            bool was_started = clock_started;
            chaotix_dc_sample_aica_commit((frames + 1) * 22050 / 60);
            if (was_started) {
                int correction = (int32_t)(origin - before);
                assert(correction >= -2 && correction <= 2);
            }
            frames++;
        }
        elapsed_us += block_us[interval];
    }
    assert(clock_rebases == 0 && clock_slew_steps > 0 && old_rebases > 0);
    printf("PASS: synthetic hardware-duration jitter profile: old clock %u jumps/%u ticks; new "
           "clock zero hard recoveries, all corrections within +/-2ticks.\n",
           old_rebases,
           old_added_ticks);

    chaotix_sound_art_destroy(&art);
    chaotix_dc_sample_bank_destroy(&bank);
    return 0;
}
