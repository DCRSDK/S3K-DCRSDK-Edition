#ifndef CHAOTIX_PSG_H
#define CHAOTIX_PSG_H

#include "sound.h"

typedef struct {
    uint64_t remaining;
    uint64_t period;
    unsigned level;
    uint16_t divider;
    bool high;
} ChaotixTone;

typedef struct {
    ChaotixTone tones[3];
    ChaotixTone noise;
    uint16_t noise_bits;
    uint8_t noise_mode;
    uint64_t clock_step;
    bool noise_clock_high;
    unsigned levels[16];
} ChaotixPsg;

void chaotix_psg_begin(ChaotixPsg *psg, unsigned sample_rate);
void chaotix_psg_set_voices(ChaotixPsg *psg, const ChaotixSound *sound);
/* Adds the original three square waves and noise to both stereo channels.
 * Integrates the high portion of each wave across an output sample. */
void chaotix_psg_render(ChaotixPsg *psg, int32_t (*output)[2], size_t frames);

#endif
