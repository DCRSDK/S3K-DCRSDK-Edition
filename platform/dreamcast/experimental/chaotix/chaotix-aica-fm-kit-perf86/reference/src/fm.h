#ifndef CHAOTIX_FM_H
#define CHAOTIX_FM_H

#include "sound.h"

typedef enum {
    CHAOTIX_ENVELOPE_OFF,
    CHAOTIX_ENVELOPE_RELEASE,
    CHAOTIX_ENVELOPE_SUSTAIN,
    CHAOTIX_ENVELOPE_DECAY,
    CHAOTIX_ENVELOPE_ATTACK,
} ChaotixEnvelopePhase;

typedef struct {
    uint32_t phase;
    uint32_t step;
    unsigned attenuation;
    unsigned sustain;
    unsigned rates[5];
    ChaotixEnvelopePhase envelope;
} ChaotixFmOscillator;

typedef struct {
    ChaotixFmVoice voice;
    ChaotixFmOscillator oscillators[4];
    int feedback_previous;
    int feedback_current;
    int delayed_modulation;
} ChaotixFmChannel;

typedef struct {
    ChaotixFmChannel channels[6];
    uint16_t sine_attenuation[256];
    uint16_t amplitudes[256];
    double frequency_scale;
    uint32_t envelope_fraction;
    uint32_t envelope_step;
    unsigned envelope_divider;
    unsigned envelope_counter;
} ChaotixFm;

/* Direct instrument synthesis. There is no chip/register interface or guest
 * memory. Output is the six original FM voices summed into signed stereo. */
void chaotix_fm_begin(ChaotixFm *fm, unsigned sample_rate);
void chaotix_fm_set_voices(ChaotixFm *fm, const ChaotixFmVoice voices[6]);
void chaotix_fm_render(ChaotixFm *fm, int32_t (*output)[2], size_t frames);

#endif
