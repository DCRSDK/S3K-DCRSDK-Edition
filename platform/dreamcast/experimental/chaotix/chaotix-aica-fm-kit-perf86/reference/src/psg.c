#ifdef CHAOTIX_DREAMCAST
#include "audio_average.h"
#endif
/* Native tone/noise synthesis from named voices. Oscillator reloads and
 * the Sega noise sequence follow Maxim's hardware research:
 * https://www.smspower.org/Development/SN76489
 * Phase progression is checked separately against Genesis Plus GX.
 * There is no register image or device-write interface. */
#include "psg.h"

#include <math.h>
#include <string.h>

void chaotix_psg_begin(ChaotixPsg *psg, unsigned sample_rate)
{
    memset(psg, 0, sizeof(*psg));
    /* Time is measured in master-clock periods multiplied by sample rate.
     * This keeps oscillator edges exact across host sample boundaries. */
    psg->clock_step = (uint64_t)sample_rate * 15 * 16;
    for (unsigned index = 0; index < 15; index++) {
        psg->levels[index] = (unsigned)(4608.0 / pow(10, index / 10.0));
    }
    for (unsigned index = 0; index < 3; index++) {
        psg->tones[index].period = psg->clock_step;
    }
    psg->noise.period = psg->clock_step * 16;
    psg->noise_bits = 0x8000;
}

static void set_tone_divider(ChaotixPsg *psg, unsigned index, unsigned divider)
{
    ChaotixTone *tone = &psg->tones[index];
    tone->divider = (uint16_t)divider;
    tone->period = psg->clock_step * (divider ? divider : 1);
    /* A pitch change supplies the next reload; it does not truncate
     * the half-wave that is already in progress. */
}

static void set_noise_mode(ChaotixPsg *psg, uint8_t mode)
{
    psg->noise_mode = mode;
    psg->noise_bits = 0x8000;
    psg->noise.high = false;
    if ((mode & 3) == 3) {
        psg->noise.remaining = psg->tones[2].remaining;
    }
}

static void set_driver_pitch(ChaotixPsg *psg, unsigned index, uint16_t pitch)
{
    ChaotixTone *tone = &psg->tones[index];
    set_tone_divider(psg, index, (tone->divider & 0x3f0) | (pitch & 15));

    /* UpdatePsgTrack combines L's upper nibble with H, then rotates four
     * times. It does not clamp the pitch to ten bits. Tube Panic's vibrato
     * reaches FFFE: its second output is FF, which mutes noise instead of
     * supplying the tone's upper divider. Preserve that original side effect. */
    uint8_t upper = (uint8_t)((pitch & 0xf0) | (pitch >> 8));
    upper = (uint8_t)((upper >> 4) | (upper << 4));
    if (!(upper & 0x80)) {
        set_tone_divider(psg, index, (tone->divider & 15) | ((upper & 63) << 4));
        return;
    }

    unsigned selected = (upper >> 5) & 3;
    if (upper & 0x10) {
        ChaotixTone *voice = selected < 3 ? &psg->tones[selected] : &psg->noise;
        voice->level = psg->levels[upper & 15];
    } else if (selected < 3) {
        set_tone_divider(psg, selected, (psg->tones[selected].divider & 0x3f0) | (upper & 15));
    } else {
        set_noise_mode(psg, upper & 7);
    }
}

void chaotix_psg_set_voices(ChaotixPsg *psg, const ChaotixSound *sound)
{
    /* UpdatePsgRegisters applies each tone's pitch and volume in order,
     * followed by the noise settings. Later settings can replace the side
     * effect of an underflowing pitch earlier in the same driver update. */
    for (unsigned index = 0; index < 3; index++) {
        const ChaotixPsgVoice *voice = &sound->psg[index];
        if (voice->frequency_changed) {
            set_driver_pitch(psg, index, voice->divider);
        }
        if (voice->volume_changed) {
            psg->tones[index].level = psg->levels[voice->attenuation];
        }
    }
    if (sound->noise_mode_changed) {
        set_noise_mode(psg, sound->noise_mode);
    }
    unsigned rate = psg->noise_mode & 3;
    psg->noise.period = rate == 3 ? psg->tones[2].period : psg->clock_step << (4 + rate);
    if (sound->noise_volume_changed) {
        psg->noise.level = psg->levels[sound->noise_attenuation];
    }
}

static uint64_t tone_area(ChaotixTone *tone)
{
    uint64_t span = 53693175;
#ifdef CHAOTIX_DREAMCAST
    if (!tone->level) {
        /* A muted oscillator must retain its exact phase for later volume and
         * noise-mode changes. Consume its current half-wave, then count reloads
         * without visiting every inaudible edge. Subtracting one keeps an edge
         * exactly at the output boundary pending until the next sample. */
        if (tone->remaining >= span) {
            tone->remaining -= span;
            return 0;
        }
        span -= tone->remaining;
        uint32_t complete = 0;
        if (tone->period < span) {
            complete = ((uint32_t)span - 1) / (uint32_t)tone->period;
        }
        tone->high ^= (complete + 1) & 1;
        tone->remaining = tone->period - (span - (uint64_t)complete * tone->period);
        return 0;
    }
#endif
    uint64_t high = 0;
    while (span) {
        if (!tone->remaining) {
            tone->remaining = tone->period;
            tone->high = !tone->high;
        }
        uint64_t duration = tone->remaining < span ? tone->remaining : span;
        if (tone->high) {
            high += duration;
        }
        tone->remaining -= duration;
        span -= duration;
    }
    return high * tone->level;
}

static uint64_t noise_area(ChaotixPsg *psg)
{
    uint64_t span = 53693175;
    uint64_t high = 0;
    while (span) {
        if (!psg->noise.remaining) {
            psg->noise.remaining = psg->noise.period;
            psg->noise_clock_high = !psg->noise_clock_high;
            if (psg->noise_clock_high) {
                unsigned feedback = psg->noise_bits & 1;
                if (psg->noise_mode & 4) {
                    feedback ^= (psg->noise_bits >> 3) & 1;
                }
                psg->noise_bits = (uint16_t)((psg->noise_bits >> 1) | (feedback << 15));
                psg->noise.high = (psg->noise_bits & 1) != 0;
            }
        }
        uint64_t duration = psg->noise.remaining < span ? psg->noise.remaining : span;
        if (psg->noise.high) {
            high += duration;
        }
        psg->noise.remaining -= duration;
        span -= duration;
    }
    return high * psg->noise.level;
}

void chaotix_psg_render(ChaotixPsg *psg, int32_t (*output)[2], size_t frames)
{
    for (size_t frame = 0; frame < frames; frame++) {
        uint64_t area = noise_area(psg);
        for (unsigned index = 0; index < 3; index++) {
            area += tone_area(&psg->tones[index]);
        }
#ifdef CHAOTIX_DREAMCAST
        int sample = (int)chaotix_dc_audio_average(area, 53693175);
#else
        int sample = (int)(area / 53693175);
#endif
        output[frame][0] += sample;
        output[frame][1] += sample;
    }
}
