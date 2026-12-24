/* Native four-operator instrument synthesis for the title music.
 *
 * Waveform quantization, detune and envelope arithmetic are checked against
 * PicoDrive's ym2612.c (MAME FM work by Jarek Burczynski and Tatsuyuki Satoh).
 * Those describe the original instrument's sound, not game instructions.
 * The game supplies owned instrument parameters directly; no device writes,
 * bus timing, register image, CPU or console memory exist here.
 *
 * Title music uses normal envelopes and software vibrato. Hardware LFO,
 * special channel-three pitches, SSG envelopes and FM DAC are not implemented.
 */
#include "fm.h"

#include <math.h>
#include <string.h>

static const uint8_t detune_steps[4][32] = {
    {0},
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
     2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8},
    {1, 1, 1, 1, 2, 2, 2, 2,  2,  3,  3,  3,  4,  4,  4,  5,
     5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16},
    {2, 2, 2, 2,  2,  3,  3,  3,  4,  4,  4,  5,  5,  6,  6,  7,
     8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22},
};

static const uint8_t envelope_steps[8][8] = {
    {0, 1, 0, 1, 0, 1, 0, 1},
    {0, 1, 0, 1, 1, 1, 0, 1},
    {0, 1, 1, 1, 0, 1, 1, 1},
    {0, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 2, 1, 1, 1, 2},
    {1, 2, 1, 2, 1, 2, 1, 2},
    {1, 2, 2, 2, 1, 2, 2, 2},
};

/* Explicit floor division also defines negative modulation on C hosts that
 * do not use an arithmetic right shift for signed integers. */
static int divide_floor(int value, unsigned shift)
{
    int divisor = 1 << shift;
    return value >= 0 ? value / divisor : -1 - (-1 - value) / divisor;
}

static unsigned envelope_increment(unsigned rate, unsigned counter)
{
    if (rate < 34) {
        return 0;
    }
    if (rate >= 92) {
        return 8;
    }
    if (rate >= 80) {
        unsigned multiplier = 1u << ((rate - 80) / 4);
        return multiplier * envelope_steps[4 + (rate & 3)][counter & 7];
    }
    unsigned shift = 11 - (rate - 32) / 4;
    if (counter & ((1u << shift) - 1)) {
        return 0;
    }
    return envelope_steps[rate & 3][(counter >> shift) & 7];
}

static void advance_envelope(ChaotixFmOscillator *oscillator, unsigned counter)
{
    if (oscillator->envelope == CHAOTIX_ENVELOPE_OFF) {
        return;
    }
    unsigned increment = envelope_increment(oscillator->rates[oscillator->envelope], counter);
    if (oscillator->envelope == CHAOTIX_ENVELOPE_ATTACK) {
        int attenuation = (int)oscillator->attenuation;
        attenuation += divide_floor((-1 - attenuation) * (int)increment, 4);
        if (attenuation <= 0) {
            attenuation = 0;
            oscillator->envelope =
                oscillator->sustain ? CHAOTIX_ENVELOPE_DECAY : CHAOTIX_ENVELOPE_SUSTAIN;
        }
        oscillator->attenuation = (unsigned)attenuation;
        return;
    }
    oscillator->attenuation += increment;
    if (oscillator->envelope == CHAOTIX_ENVELOPE_DECAY &&
        oscillator->attenuation >= oscillator->sustain) {
        oscillator->envelope = CHAOTIX_ENVELOPE_SUSTAIN;
    }
    if (oscillator->attenuation >= 1023) {
        oscillator->attenuation = 1023;
        if (oscillator->envelope == CHAOTIX_ENVELOPE_RELEASE) {
            oscillator->envelope = CHAOTIX_ENVELOPE_OFF;
        }
    }
}

void chaotix_fm_begin(ChaotixFm *fm, unsigned sample_rate)
{
    memset(fm, 0, sizeof(*fm));
    /* NTSC master oscillator / 7 is the original FM clock. */
    fm->frequency_scale = (53693175 / 7) / (144.0 * sample_rate);
    fm->envelope_step = (uint32_t)(65536.0 * fm->frequency_scale);
    fm->envelope_divider = 2;
    for (unsigned index = 0; index < 256; index++) {
        double sine = sin((2 * index + 1) * 3.14159265358979323846 / 1024);
        fm->sine_attenuation[index] = (uint16_t)floor(-256 * log2(sine) + 0.5);
        unsigned amplitude = (unsigned)floor(65536 / exp2((index + 1) / 256.0));
        amplitude >>= 4;
        fm->amplitudes[index] = (uint16_t)(((amplitude + 1) / 2) * 4);
    }
    for (unsigned channel = 0; channel < 6; channel++) {
        for (unsigned index = 0; index < 4; index++) {
            fm->channels[channel].oscillators[index].attenuation = 1023;
        }
    }
}

static unsigned scaled_rate(unsigned rate, unsigned key_scale)
{
    return (rate ? 32 + rate * 2 : 0) + key_scale;
}

void chaotix_fm_set_voices(ChaotixFm *fm, const ChaotixFmVoice voices[6])
{
    static const uint8_t key_codes[16] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3};
    for (unsigned channel_index = 0; channel_index < 6; channel_index++) {
        ChaotixFmChannel *channel = &fm->channels[channel_index];
        const ChaotixFmVoice *voice = &voices[channel_index];
        unsigned key_code = voice->octave * 4 + key_codes[voice->frequency_number >> 7];
        uint32_t frequency = (uint32_t)(voice->frequency_number * 4096 * fm->frequency_scale);
        frequency >>= 7 - voice->octave;
        bool key_on = voice->keyed && (!channel->voice.keyed || voice->retrigger);
        bool key_off = !voice->keyed && channel->voice.keyed;
        for (unsigned index = 0; index < 4; index++) {
            const ChaotixFmOperator *parameters = &voice->instrument.operators[index];
            ChaotixFmOscillator *oscillator = &channel->oscillators[index];
            int detune =
                (int)(detune_steps[parameters->detune & 3][key_code] * fm->frequency_scale * 64);
            if (parameters->detune & 4) {
                detune = -detune;
            }
            int step = (int)frequency + detune;
            if (step < 0) {
                step += (uint32_t)(4094 * 2048 * fm->frequency_scale) >> 2;
            }
            unsigned multiple = parameters->multiple ? parameters->multiple * 2 : 1;
            oscillator->step = (uint32_t)step * multiple / 2;
            unsigned key_scale = key_code >> (3 - parameters->rate_scale);
            oscillator->rates[CHAOTIX_ENVELOPE_ATTACK] = scaled_rate(parameters->attack, key_scale);
            oscillator->rates[CHAOTIX_ENVELOPE_DECAY] = scaled_rate(parameters->decay, key_scale);
            oscillator->rates[CHAOTIX_ENVELOPE_SUSTAIN] =
                scaled_rate(parameters->sustain_rate, key_scale);
            oscillator->rates[CHAOTIX_ENVELOPE_RELEASE] = 34 + parameters->release * 4 + key_scale;
            oscillator->sustain =
                (parameters->sustain_level == 15 ? 31 : parameters->sustain_level) * 32;
            if (oscillator->envelope == CHAOTIX_ENVELOPE_DECAY &&
                oscillator->attenuation >= oscillator->sustain) {
                oscillator->envelope = CHAOTIX_ENVELOPE_SUSTAIN;
            }
            if (key_on) {
                oscillator->phase = 0;
                if (oscillator->rates[CHAOTIX_ENVELOPE_ATTACK] >= 94) {
                    oscillator->attenuation = 0;
                }
                oscillator->envelope = oscillator->attenuation ? CHAOTIX_ENVELOPE_ATTACK
                                       : oscillator->sustain   ? CHAOTIX_ENVELOPE_DECAY
                                                               : CHAOTIX_ENVELOPE_SUSTAIN;
            } else if (key_off && oscillator->envelope > CHAOTIX_ENVELOPE_RELEASE) {
                oscillator->envelope = CHAOTIX_ENVELOPE_RELEASE;
            }
        }
        channel->voice = *voice;
    }
}

static int sine_output(const ChaotixFm *fm, unsigned phase, unsigned attenuation)
{
    if (attenuation >= 832) {
        return 0;
    }
    bool negative = (phase & 512) != 0;
    if (phase & 256) {
        phase ^= 255;
    }
    unsigned logarithm = fm->sine_attenuation[phase & 255] + (attenuation & ~1u) * 4;
    if (logarithm >= 13 * 256) {
        return 0;
    }
    int amplitude = fm->amplitudes[logarithm & 255] >> (logarithm >> 8);
    return negative ? -amplitude : amplitude;
}

static int operator_output(const ChaotixFm *fm,
                           const ChaotixFmChannel *channel,
                           unsigned index,
                           int modulation)
{
    const ChaotixFmOscillator *oscillator = &channel->oscillators[index];
    unsigned phase = (oscillator->phase >> 16) + divide_floor(modulation, 1);
    unsigned attenuation =
        oscillator->attenuation + channel->voice.instrument.operators[index].level * 8;
    return sine_output(fm, phase, attenuation);
}

static int channel_output(const ChaotixFm *fm, ChaotixFmChannel *channel)
{
    const ChaotixFmInstrument *instrument = &channel->voice.instrument;
    int feedback = 0;
    if (instrument->feedback) {
        feedback = (channel->feedback_previous + channel->feedback_current) *
                   (1 << (instrument->feedback + 6));
    }
    int first = channel->feedback_current;
    channel->feedback_previous = first;
    uint32_t phase = channel->oscillators[0].phase + (uint32_t)feedback;
    unsigned attenuation = channel->oscillators[0].attenuation + instrument->operators[0].level * 8;
    channel->feedback_current = sine_output(fm, phase >> 16, attenuation);

    /* The first operator and the middle connection each have their original
     * one-sample delay. Removing either changes the sound of FM instruments. */
    int delayed = channel->delayed_modulation;
    int second;
    int third;
    switch (instrument->algorithm) {
    case 0:
        channel->delayed_modulation = operator_output(fm, channel, 1, first);
        third = operator_output(fm, channel, 2, delayed);
        return operator_output(fm, channel, 3, third);
    case 1:
        channel->delayed_modulation = first + operator_output(fm, channel, 1, 0);
        third = operator_output(fm, channel, 2, delayed);
        return operator_output(fm, channel, 3, third);
    case 2:
        channel->delayed_modulation = operator_output(fm, channel, 1, 0);
        third = operator_output(fm, channel, 2, delayed);
        return operator_output(fm, channel, 3, first + third);
    case 3:
        channel->delayed_modulation = operator_output(fm, channel, 1, first);
        third = operator_output(fm, channel, 2, 0);
        return operator_output(fm, channel, 3, delayed + third);
    case 4:
        second = operator_output(fm, channel, 1, first);
        third = operator_output(fm, channel, 2, 0);
        return second + operator_output(fm, channel, 3, third);
    case 5:
        channel->delayed_modulation = first;
        second = operator_output(fm, channel, 1, first);
        third = operator_output(fm, channel, 2, delayed);
        return second + third + operator_output(fm, channel, 3, first);
    case 6:
        second = operator_output(fm, channel, 1, first);
        third = operator_output(fm, channel, 2, 0);
        return second + third + operator_output(fm, channel, 3, 0);
    default:
        second = operator_output(fm, channel, 1, 0);
        third = operator_output(fm, channel, 2, 0);
        return first + second + third + operator_output(fm, channel, 3, 0);
    }
}

void chaotix_fm_render(ChaotixFm *fm, int32_t (*output)[2], size_t frames)
{
    for (size_t frame = 0; frame < frames; frame++) {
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
            for (unsigned channel = 0; channel < 6; channel++) {
                for (unsigned index = 0; index < 4; index++) {
                    advance_envelope(&fm->channels[channel].oscillators[index],
                                     fm->envelope_counter);
                }
            }
        }
        output[frame][0] = 0;
        output[frame][1] = 0;
        for (unsigned index = 0; index < 6; index++) {
            ChaotixFmChannel *channel = &fm->channels[index];
            int sample = channel_output(fm, channel);
            if (sample < -8192) {
                sample = -8192;
            } else if (sample > 8191) {
                sample = 8191;
            }
            if (channel->voice.pan_ams_fms & 128) {
                output[frame][0] += sample;
            }
            if (channel->voice.pan_ams_fms & 64) {
                output[frame][1] += sample;
            }
            for (unsigned oscillator = 0; oscillator < 4; oscillator++) {
                channel->oscillators[oscillator].phase += channel->oscillators[oscillator].step;
            }
        }
    }
}
