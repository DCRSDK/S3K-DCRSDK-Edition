/* Offline bank generator only. Reuse native private envelope/operator routines
 * here so the experiment does not invent a second FM reference implementation.
 * No part of this file is linked into the game or proposed sample playback path.
 */
#define chaotix_fm_begin sample29_reference_begin
#define chaotix_fm_set_voices sample29_reference_set
#define chaotix_fm_render sample29_reference_render
#include "../../src/fm.c"
#undef chaotix_fm_begin
#undef chaotix_fm_set_voices
#undef chaotix_fm_render
#include "sample_audio29_bank.h"
#include <assert.h>
#include <stdlib.h>

const float sample29_ages[AGE_COUNT] = {
    0, 0.001f, 0.002f, 0.003f, 0.004f, 0.006f, 0.008f, 0.010f, 0.012f,
    0.016f, 0.020f, 0.025f, 0.030f, 0.040f, 0.050f, 0.070f, 0.090f,
    0.120f, 0.160f, 0.220f, 0.280f, 0.360f, 0.500f, 0.900f, 1.800f, 4.0f
};
const float sample29_release_times[RELEASE_COUNT] = {
    0, 0.01f, 0.025f, 0.06f, 0.15f, 0.35f, 0.8f, 1.8f, 4.0f
};

void sample29_advance_envelopes(ChaotixFm *fm, float seconds)
{
    unsigned frames = (unsigned)llround(seconds * SAMPLE29_SYNTH_RATE);
    for (unsigned frame = 0; frame < frames; frame++) {
        fm->envelope_fraction += fm->envelope_step;
        while (fm->envelope_fraction >= 65536) {
            fm->envelope_fraction -= 65536;
            if (++fm->envelope_divider < 3) {
                continue;
            }
            fm->envelope_divider = 0;
            if (++fm->envelope_counter >= 4096) {
                fm->envelope_counter = 1;
            }
            for (unsigned i = 0; i < 4; i++) {
                advance_envelope(&fm->channels[0].oscillators[i], fm->envelope_counter);
            }
        }
    }
}

void sample29_state(ChaotixFm *fm, const ChaotixFmInstrument *instrument,
                    unsigned octave, unsigned frequency, float age)
{
    sample29_reference_begin(fm, SAMPLE29_SYNTH_RATE);
    ChaotixFmVoice voices[6] = {0};
    voices[0].instrument = *instrument;
    voices[0].octave = (uint8_t)octave;
    voices[0].frequency_number = (uint16_t)frequency;
    voices[0].keyed = true;
    voices[0].retrigger = true;
    voices[0].pan_ams_fms = 0xc0;
    sample29_reference_set(fm, voices);
    sample29_advance_envelopes(fm, age);
}

void sample29_wave(const ChaotixFm *state, int depth_offset,
                   float output[WAVE_SAMPLES])
{
    ChaotixFm fm = *state;
    ChaotixFmChannel *channel = &fm.channels[0];
    double base_step = channel->voice.frequency_number * 4096 * fm.frequency_scale;
    base_step /= 1u << (7 - channel->voice.octave);
    double root_hz = base_step * SAMPLE29_SYNTH_RATE / 67108864.0;
    for (unsigned i = 0; i < 4; i++) {
        channel->oscillators[i].phase = 0;
        if (!channel->voice.instrument.operators[i].output) {
            int level = channel->voice.instrument.operators[i].level + depth_offset;
            if (level < 0) {
                level = 0;
            }
            if (level > 127) {
                level = 127;
            }
            channel->voice.instrument.operators[i].level = (uint8_t)level;
        }
    }
    channel->feedback_previous = 0;
    channel->feedback_current = 0;
    channel->delayed_modulation = 0;
    /* Preserve the original sample-rate-relative feedback and one-sample
     * operator delays while generating the frozen waveform. Resample AFTER
     * synthesis to the phase-normalized lookup grid. Changing oscillator
     * steps before feedback evaluation changes the patch itself. */
    double source_step = SAMPLE29_SYNTH_RATE / (root_hz * WAVE_PERIOD);
    unsigned raw_count = (unsigned)ceil(WAVE_SAMPLES * source_step) + 2;
    assert(raw_count >= 2 && raw_count < 1000000);
    float *raw = malloc(raw_count * sizeof(float));
    assert(raw);
    for (unsigned frame = 0; frame < raw_count * 2; frame++) {
        int value = channel_output(&fm, channel);
        if (frame >= raw_count) {
            raw[frame - raw_count] = (float)value;
        }
        for (unsigned i = 0; i < 4; i++) {
            channel->oscillators[i].phase += channel->oscillators[i].step;
        }
    }
    for (unsigned frame = 0; frame < WAVE_SAMPLES; frame++) {
        double position = frame * source_step;
        unsigned index = (unsigned)position;
        double fraction = position - index;
        assert(index + 1 < raw_count);
        output[frame] = (float)(raw[index] + fraction * (raw[index + 1] - raw[index]));
    }
    free(raw);
}
