#ifndef CHAOTIX_PCM_H
#define CHAOTIX_PCM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    CHAOTIX_PCM_SAMPLES = 22,
    CHAOTIX_PCM_CHANNELS = 4
};

typedef struct {
    uint8_t *data;
    uint32_t length;
    uint32_t pitch;
} ChaotixPcmSample;

typedef struct {
    ChaotixPcmSample samples[CHAOTIX_PCM_SAMPLES];
} ChaotixPcmBank;

typedef struct {
    const ChaotixPcmSample *sample;
    uint32_t position;
    uint32_t remaining;
    uint32_t pitch;
    uint32_t pitch_counter;
    int pan_left;
    int pan_right;
    int previous_left;
    int previous_right;
    const ChaotixPcmSample *queued_sample;
    uint8_t queued_left_level;
    uint8_t queued_right_level;
} ChaotixPcmChannel;

typedef struct {
    ChaotixPcmChannel channels[CHAOTIX_PCM_CHANNELS];
} ChaotixPcm;

/* Owns the original 22 sample entries, including their pitch variants.
 * No ROM or console address space is retained. Initialize the bank to zero. */
bool chaotix_pcm_bank_load(ChaotixPcmBank *bank, const uint8_t *rom, size_t size);
void chaotix_pcm_bank_destroy(ChaotixPcmBank *bank);
void chaotix_pcm_begin(ChaotixPcm *pcm);

/* Forward a channel request without starting it yet. The next mixer visit
 * consumes the most recent request. An all-zero request cancels pending work
 * without stopping the currently playing sample, as the original queue does.
 * Levels are the original 0..15 nibbles; retriggers preserve interpolation
 * history when the mixer starts the new sample. */
bool chaotix_pcm_queue(ChaotixPcm *pcm,
                       const ChaotixPcmBank *bank,
                       unsigned channel,
                       unsigned sample,
                       unsigned left_level,
                       unsigned right_level);

/* One original mixer update produces two successive stereo samples.
 * Results are signed 11-bit amplitudes, before output-device conversion. */
void chaotix_pcm_mix(ChaotixPcm *pcm, int16_t output[2][2]);

#endif
