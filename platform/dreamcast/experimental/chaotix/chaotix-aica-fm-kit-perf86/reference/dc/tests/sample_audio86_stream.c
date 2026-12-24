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

static void arm_drain(void);
void chaotix_dc_sample_aica_poll(void);

static void thd_pass(void)
{
    fake_clock++;
    arm_drain();
    chaotix_dc_sample_aica_poll();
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

static uint64_t command_hash = UINT64_C(1469598103934665603);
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
        for (unsigned word = 0; word < 24; word++) {
            /* base is a storage address; all other packet fields are semantic. */
            if (word == (sizeof(aica_cmd_t) + offsetof(aica_channel_t, base)) / 4) {
                continue;
            }
            command_hash ^= arm_packets[arm_read][word];
            command_hash *= UINT64_C(1099511628211);
        }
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
    if (arm_read) {
        memmove(
            arm_packets, arm_packets + arm_read, (arm_count - arm_read) * sizeof(arm_packets[0]));
        arm_count -= arm_read;
        arm_read = 0;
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

#include "sample_voices.h"

int main(int argc, char **argv)
{
    unsigned request = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 1;
    assert(chaotix_dc_sample_aica_begin());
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
    ChaotixAudio audio;
    chaotix_audio_begin(&audio);
    chaotix_sound_queue(&audio.sound, request);
    unsigned maximum_pending = 0;
    for (unsigned refresh = 0; refresh < 7200; refresh++) {
        unsigned deadline = 1000 + refresh * 4410u / 60;
        while (fake_clock < deadline) {
            fake_clock++;
            arm_drain();
            /* Poll at 1 ms intervals; the real ARM runs independently. */
            if (!(fake_clock % 4)) {
                chaotix_dc_sample_aica_poll();
            }
        }
        if (refresh % 181 == 180) {
            chaotix_sound_queue(&audio.sound, 0x32);
        }
        assert(chaotix_audio_interrupt(&audio, &art));
        assert(chaotix_audio_transfer_samples(&audio, &pcm));
        int16_t output[CHAOTIX_AUDIO_FRAME_SAMPLES][2];
        chaotix_audio_render(&audio, output, chaotix_audio_samples_for_refresh(refresh));
        assert(chaotix_dc_sample_voices_valid());
        chaotix_dc_sample_aica_commit(chaotix_dc_sample_time());
        chaotix_dc_sample_aica_poll();
        if (pending_count > maximum_pending) {
            maximum_pending = pending_count;
        }
    }
    for (unsigned tick = 0; tick < 1000; tick++) {
        fake_clock++;
        arm_drain();
        chaotix_dc_sample_aica_poll();
    }
    assert(pending_count == 0 && arm_count == 0);
    printf("STREAM86 request=%u submitted=%u late=%u waits=%u buffer_waits=%u "
           "pending_max=%u hash=%016llx\n",
           request,
           submitted_commands,
           late_commands,
           queue_waits,
           pcm_reuse_waits,
           maximum_pending,
           (unsigned long long)command_hash);
    chaotix_dc_sample_aica_report();
    chaotix_dc_sample_aica_end();
    chaotix_sound_art_destroy(&art);
    chaotix_pcm_bank_destroy(&pcm);
    return 0;
}
