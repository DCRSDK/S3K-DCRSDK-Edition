#include "pcm.h"

#include <stdlib.h>
#include <string.h>

static uint32_t longword(const uint8_t *source)
{
    return (uint32_t)source[0] << 24 | (uint32_t)source[1] << 16 | (uint32_t)source[2] << 8 |
           source[3];
}

void chaotix_pcm_bank_destroy(ChaotixPcmBank *bank)
{
    for (unsigned index = 0; index < CHAOTIX_PCM_SAMPLES; index++) {
        free(bank->samples[index].data);
    }
    *bank = (ChaotixPcmBank){0};
}

bool chaotix_pcm_bank_load(ChaotixPcmBank *bank, const uint8_t *rom, size_t size)
{
    if (!bank || !rom || size != 0x300000) {
        return false;
    }
    ChaotixPcmBank loaded = {0};
    /* The relocated driver at ROM 7FC00 points to the 22-entry table
     * at 58000. All entries in this game are non-looping samples. */
    for (unsigned index = 0; index < CHAOTIX_PCM_SAMPLES; index++) {
        const uint8_t *entry = rom + 0x58000 + index * 16;
        uint32_t address = longword(entry);
        uint32_t length = longword(entry + 4);
        uint32_t loop = longword(entry + 8);
        uint32_t pitch = longword(entry + 12);
        if (address < 0x22000000 || address >= 0x22300000 || !length ||
            length > size - (address - 0x22000000) || loop) {
            chaotix_pcm_bank_destroy(&loaded);
            return false;
        }
        uint8_t *data = malloc(length);
        if (!data) {
            chaotix_pcm_bank_destroy(&loaded);
            return false;
        }
        size_t offset = address - 0x22000000;
        memcpy(data, rom + offset, length);
        loaded.samples[index] = (ChaotixPcmSample){data, length, pitch};
    }
    *bank = loaded;
    return true;
}

void chaotix_pcm_begin(ChaotixPcm *pcm)
{
    *pcm = (ChaotixPcm){0};
    for (unsigned index = 0; index < CHAOTIX_PCM_CHANNELS; index++) {
        pcm->channels[index] = (ChaotixPcmChannel){
            .remaining = 1,
            .pitch = 0x800,
            .pan_left = 0x10,
            .pan_right = 0x10,
        };
    }
}

static void start_sample(ChaotixPcmChannel *channel,
                         const ChaotixPcmSample *sample,
                         unsigned left_level,
                         unsigned right_level)
{
    channel->sample = sample;
    channel->position = 0;
    channel->remaining = sample->length;
    channel->pitch = sample->pitch;
    channel->pitch_counter = 0;
    channel->pan_left = (int)(left_level + 1) * 2;
    channel->pan_right = (int)(right_level + 1) * 2;
}

bool chaotix_pcm_queue(ChaotixPcm *pcm,
                       const ChaotixPcmBank *bank,
                       unsigned channel_index,
                       unsigned sample_index,
                       unsigned left_level,
                       unsigned right_level)
{
    if (!pcm || !bank || channel_index >= CHAOTIX_PCM_CHANNELS ||
        sample_index >= CHAOTIX_PCM_SAMPLES || left_level > 15 || right_level > 15) {
        return false;
    }
    ChaotixPcmChannel *channel = &pcm->channels[channel_index];
    if (!(sample_index | left_level | right_level)) {
        channel->queued_sample = NULL;
        return true;
    }
    const ChaotixPcmSample *sample = &bank->samples[sample_index];
    if (!sample->data || !sample->length) {
        return false;
    }
    channel->queued_sample = sample;
    channel->queued_left_level = (uint8_t)left_level;
    channel->queued_right_level = (uint8_t)right_level;
    return true;
}

static int floor_shift(int value, unsigned bits)
{
    int divisor = 1 << bits;
    return value >= 0 ? value / divisor : -((-value + divisor - 1) / divisor);
}

static void mix_channel(ChaotixPcmChannel *channel, int output[2][2])
{
    channel->pitch_counter += channel->pitch;
    if (channel->pitch_counter < 0x800) {
        output[0][0] += channel->previous_left;
        output[1][0] += channel->previous_left;
        output[0][1] += channel->previous_right;
        output[1][1] += channel->previous_right;
        return;
    }
    channel->pitch_counter -= 0x800;

    /* The original decrements before reading and returns without storing
     * the zero count. Its last byte is never read. Retain the old sample:
     * a later low-pitch update can still take the reuse path above. */
    if (channel->remaining == 1) {
        return;
    }
    channel->remaining--;
    int sample = (int)channel->sample->data[channel->position++] - 128;
    int left = floor_shift(sample * channel->pan_left, 4);
    int right = floor_shift(sample * channel->pan_right, 4);
    output[0][0] += floor_shift(left + channel->previous_left, 1);
    output[0][1] += floor_shift(right + channel->previous_right, 1);
    output[1][0] += left;
    output[1][1] += right;
    channel->previous_left = left;
    channel->previous_right = right;
}

void chaotix_pcm_mix(ChaotixPcm *pcm, int16_t output[2][2])
{
    int mixed[2][2] = {{0}};
    for (unsigned index = 0; index < CHAOTIX_PCM_CHANNELS; index++) {
        ChaotixPcmChannel *channel = &pcm->channels[index];
        if (channel->queued_sample) {
            start_sample(channel,
                         channel->queued_sample,
                         channel->queued_left_level,
                         channel->queued_right_level);
            channel->queued_sample = NULL;
        }
        mix_channel(channel, mixed);
    }
    for (unsigned frame = 0; frame < 2; frame++) {
        for (unsigned side = 0; side < 2; side++) {
            /* Preserve the original 11-bit wrap, removing its output bias.
             * The host audio sink, not the game mixer, converts to PCM16. */
            output[frame][side] =
                (int16_t)((int)(((uint32_t)mixed[frame][side] ^ 0x400) & 0x7ff) - 0x400);
        }
    }
}
