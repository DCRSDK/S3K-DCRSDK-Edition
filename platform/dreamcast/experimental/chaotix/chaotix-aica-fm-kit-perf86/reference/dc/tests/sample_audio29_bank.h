#ifndef SAMPLE_AUDIO29_BANK_H
#define SAMPLE_AUDIO29_BANK_H
#include "fm.h"
#define WAVE_SAMPLES 1024
#ifndef WAVE_PERIOD
#define WAVE_PERIOD 128
#endif
#ifndef SAMPLE29_SYNTH_RATE
#define SAMPLE29_SYNTH_RATE 22050
#endif
#define AGE_COUNT 26
#define DEPTH_COUNT 3
#define RELEASE_COUNT 9
extern const float sample29_ages[AGE_COUNT];
extern const float sample29_release_times[RELEASE_COUNT];
void sample29_state(ChaotixFm *fm, const ChaotixFmInstrument *instrument,
                    unsigned octave, unsigned frequency, float age);
void sample29_advance_envelopes(ChaotixFm *fm, float seconds);
void sample29_wave(const ChaotixFm *state, int depth_offset,
                   float output[WAVE_SAMPLES]);
#endif
