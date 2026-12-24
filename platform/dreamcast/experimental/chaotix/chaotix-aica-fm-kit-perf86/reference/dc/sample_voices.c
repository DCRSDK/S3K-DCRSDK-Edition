#include "runtime.h"
#include "sample_voices.h"
#include "sample_aica.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const float ages[CHAOTIX_SAMPLE_AGES] = {
    0, .001f, .002f, .003f, .004f, .006f, .008f, .010f, .012f,
    .016f, .020f, .025f, .030f, .040f, .050f, .070f, .090f,
    .120f, .160f, .220f, .280f, .360f, .500f, .900f, 1.800f, 4
};
static const float release_times[CHAOTIX_SAMPLE_RELEASES] = {
    0, .01f, .025f, .06f, .15f, .35f, .8f, 1.8f, 4
};

typedef struct {
    const ChaotixDcSamplePatch *patch;
    ChaotixFmVoice previous;
    uint64_t started;
    uint64_t released;
    float held_age;
    float gain;
    unsigned frequency;
    bool playing;
} SampleVoice;

static const ChaotixDcSampleBank *bank;
static SampleVoice voices[6];
static uint64_t sample_time;
static uint64_t next_control;
static unsigned note_starts;
static unsigned note_releases;
static unsigned patch_restarts;
static bool psg_started;
static bool valid;

static unsigned bracket(float time, const float *points, unsigned count, float *fraction)
{
    unsigned lower = 0;
    while (lower + 2 < count && time >= points[lower + 1]) {
        lower++;
    }
    float part = (time - points[lower]) / (points[lower + 1] - points[lower]);
    *fraction = fminf(1, fmaxf(0, part));
    return lower;
}

static float seconds_since(uint64_t time)
{
    return (float)(sample_time - time) * (1.0f / 22050);
}

static unsigned volume_for_gain(float gain)
{
    /* Same headroom and 8-bit controls as the approved listening model. */
    return (unsigned)fminf(255, fmaxf(0, floorf(gain * 255 + .5f)));
}

static void fm_controls(unsigned channel, bool start)
{
    SampleVoice *voice = &voices[channel];
    if (!voice->playing || !voice->patch) {
        return;
    }
    const ChaotixDcSamplePatch *patch = voice->patch;
    float age = voice->previous.keyed ? seconds_since(voice->started) : voice->held_age;
    float age_fraction;
    unsigned age_index = bracket(age, ages, CHAOTIX_SAMPLE_AGES, &age_fraction);
    float release = 1;
    if (!voice->previous.keyed) {
        float fraction;
        unsigned index = bracket(seconds_since(voice->released), release_times,
                                  CHAOTIX_SAMPLE_RELEASES, &fraction);
        float low = patch->releases[age_index][index] + fraction *
            ((float)patch->releases[age_index][index + 1] - patch->releases[age_index][index]);
        float high = patch->releases[age_index + 1][index] + fraction *
            ((float)patch->releases[age_index + 1][index + 1] - patch->releases[age_index + 1][index]);
        release = (low + age_fraction * (high - low)) * patch->release_scale;
    }
    unsigned sides = voice->previous.pan_ams_fms & 0xc0;
    unsigned pan = sides == 0x80 ? 0 : sides == 0x40 ? 255 : 128;
    for (unsigned layer = 0; layer < CHAOTIX_SAMPLE_LAYERS; layer++) {
        float gain = patch->gains[age_index][layer] + age_fraction *
            ((float)patch->gains[age_index + 1][layer] - patch->gains[age_index][layer]);
        gain *= patch->gain_scale * voice->gain * release;
        unsigned volume = sides ? volume_for_gain(gain) : 0;
        unsigned slot = channel * CHAOTIX_SAMPLE_LAYERS + layer;
        if (start) {
            chaotix_dc_sample_start(slot, patch->waves[layer], voice->frequency,
                                     volume, pan, true, sample_time);
        } else {
            chaotix_dc_sample_update(slot, voice->frequency, volume, pan, sample_time);
        }
    }
    if (start) {
        chaotix_dc_sample_sync(channel * CHAOTIX_SAMPLE_LAYERS, sample_time);
    }
    if (!voice->previous.keyed && release == 0) {
        /* The sampled original release has reached silence. Keep the note
         * off until another native key-on; patch setup alone is not a note. */
        voice->playing = false;
        voice->patch = NULL;
    }
}

void chaotix_dc_sample_voices_begin(const ChaotixDcSampleBank *source)
{
    bank = source;
    valid = true;
    memset(voices, 0, sizeof(voices));
    sample_time = 0;
    next_control = 0;
    note_starts = 0;
    note_releases = 0;
    patch_restarts = 0;
    psg_started = false;
}

static bool pitch_resets_noise(uint16_t pitch)
{
    uint8_t upper = (uint8_t)((pitch & 0xf0) | (pitch >> 8));
    upper = (uint8_t)((upper >> 4) | (upper << 4));
    return (upper & 0xf0) == 0xe0;
}

bool chaotix_dc_sample_voices_apply(const ChaotixSound *sound, const ChaotixPsg *psg,
                                    bool volume_only)
{
    static const unsigned key_groups[16] = {
        0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3
    };
    for (unsigned channel = 0; channel < 6; channel++) {
        SampleVoice *voice = &voices[channel];
        const ChaotixFmVoice *next = &sound->fm[channel];
        /* Pause republishes only pan/volume; a retained retrigger flag is not
         * another note edge. Normal driver publications remain distinct. */
        bool key_on = !volume_only && next->keyed && (!voice->previous.keyed || next->retrigger);
        bool key_off = !next->keyed && voice->previous.keyed;
        bool changed = false;
        bool stopped = false;
        if (next->keyed || voice->playing) {
            ChaotixFmInstrument instrument = next->instrument;
            unsigned minimum = 127;
            for (unsigned operator = 0; operator < 4; operator++) {
                if (instrument.operators[operator].output && instrument.operators[operator].level < minimum) {
                    minimum = instrument.operators[operator].level;
                }
            }
            for (unsigned operator = 0; operator < 4; operator++) {
                if (instrument.operators[operator].output) {
                    instrument.operators[operator].level -= minimum;
                }
            }
            if (minimum == 127) {
                /* StopSound sets every carrier to maximum attenuation before
                 * changing its release registers. All four sampled gains round
                 * to zero: publish that mute without requiring an inaudible
                 * stopped-instrument/pitch combination in the bank. */
                voice->gain = 0;
                stopped = !next->keyed;
            } else if (next->keyed) {
                /* A released sample belongs to its last keyed note. Native
                 * effect completion can restore a music instrument without
                 * a key-on; do not restart that instrument as an effect tail.
                 * Keep the existing sample, pitch, gain and pan until release
                 * ends. This release-register approximation is user-approved. */
                unsigned group = key_groups[(next->frequency_number & 2047) >> 7];
                const ChaotixDcSamplePatch *patch = voice->patch;
                if (!patch || patch->octave != next->octave || patch->key_group != group ||
                    memcmp(&patch->instrument, &instrument, sizeof(instrument))) {
                    patch = chaotix_dc_sample_bank_find(bank, &instrument, next->octave, group);
                    if (!patch) {
                        chaotix_dc_report(
                            "DC sample bank missing: channel=%u octave=%u group=%u fnum=%u\n",
                            channel,
                            next->octave,
                            group,
                            next->frequency_number);
                        chaotix_dc_report("minimum=%u keyed=%u previous_keyed=%u retrigger=%u\n",
                                          minimum,
                                          next->keyed,
                                          voice->previous.keyed,
                                          next->retrigger);
                        valid = false;
                        return false;
                    }
                    changed = true;
                }
                voice->patch = patch;
                voice->gain = exp2f(-(float)minimum / 8);
                float fundamental = (float)next->frequency_number * (53693175 / 7) /
                    (144.0f * 16384 * (1u << (7 - next->octave)));
                unsigned period = bank->phase_period >> patch->sample_shift;
                voice->frequency = (unsigned)fmaxf(1, fundamental * period);
            }
        }
        if (key_on) {
            voice->started = sample_time;
            voice->playing = true;
            note_starts++;
        }
        if (key_off) {
            voice->held_age = seconds_since(voice->started);
            voice->released = sample_time;
            note_releases++;
        }
        if (changed && voice->playing && !key_on) {
            patch_restarts++;
        }
        unsigned release_pan = voice->previous.pan_ams_fms;
        voice->previous = *next;
        if (!next->keyed && !stopped) {
            voice->previous.pan_ams_fms = (uint8_t)release_pan;
        }
        fm_controls(channel, key_on || changed);
        if (stopped) {
            /* Later instrument setup must not revive a voice that StopSound
             * muted and released. Its next key-on will select fresh loops. */
            voice->playing = false;
            voice->patch = NULL;
        }
    }

    bool reset_noise = !volume_only && sound->noise_mode_changed;
    for (unsigned channel = 0; channel < 3; channel++) {
        reset_noise |= !volume_only && sound->psg[channel].frequency_changed &&
                       pitch_resets_noise(sound->psg[channel].divider);
        unsigned divider = psg->tones[channel].divider ? psg->tones[channel].divider : 1;
        /* Eight table points per square period keep even divider1 inside the
         * stock driver's 32-bit frequency arithmetic. */
        unsigned frequency = (unsigned)((53693175.0f / (15 * 32)) * 8 / divider);
        unsigned volume = volume_for_gain(psg->tones[channel].level * (1.0f / 32512));
        if (!psg_started) {
            chaotix_dc_sample_start(24 + channel, bank->wave_count, frequency, volume,
                                     128, false, sample_time);
        } else {
            chaotix_dc_sample_update(24 + channel, frequency, volume, 128, sample_time);
        }
    }
    unsigned rate = psg->noise_mode & 3;
    unsigned divider = rate == 3 ? psg->tones[2].divider : (16u << rate);
    if (!divider) {
        divider = 1;
    }
    unsigned frequency = (unsigned)((53693175.0f / (15 * 32)) / divider);
    unsigned volume = volume_for_gain(psg->noise.level * (1.0f / 32512));
    if (!psg_started || reset_noise) {
        unsigned wave = bank->wave_count + ((psg->noise_mode & 4) ? 2 : 1);
        chaotix_dc_sample_start(27, wave, frequency, volume, 128, false, sample_time);
    } else {
        chaotix_dc_sample_update(27, frequency, volume, 128, sample_time);
    }
    psg_started = true;
    chaotix_dc_sample_publish(sample_time);
    return true;
}

void chaotix_dc_sample_voices_advance(unsigned frames)
{
    uint64_t end = sample_time + frames;
    while (next_control < end) {
        sample_time = next_control;
        for (unsigned channel = 0; channel < 6; channel++) {
            fm_controls(channel, false);
        }
        chaotix_dc_sample_publish(sample_time);
        next_control += 88;
    }
    sample_time = end;
}

uint64_t chaotix_dc_sample_time(void)
{
    return sample_time;
}

void chaotix_dc_sample_voices_report(void)
{
    printf("DC sample voices: starts=%u releases=%u patch_restarts=%u frames=%llu\n",
           note_starts, note_releases, patch_restarts, (unsigned long long)sample_time);
}

bool chaotix_dc_sample_voices_valid(void)
{
    return valid;
}
