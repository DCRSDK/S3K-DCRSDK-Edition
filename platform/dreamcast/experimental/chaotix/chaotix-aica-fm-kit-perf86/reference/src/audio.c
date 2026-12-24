#ifdef CHAOTIX_SAMPLE_AUDIO
#include "sample_voices.h"
#ifdef CHAOTIX_AICA_PCM
#include "sample_aica.h"
#endif
#endif
#ifdef CHAOTIX_DREAMCAST
#include "audio_average.h"
#endif
#include "audio.h"

#include <string.h>
#ifdef __DREAMCAST__
#include <kos.h>
#endif

unsigned chaotix_audio_samples_for_refresh(unsigned refresh)
{
    /* Derive the output boundary from the original refresh count. This also
     * resumes at the right half-sample phase without adding a driver clock. */
    unsigned phase = refresh % 60;
    return (phase + 1) * CHAOTIX_AUDIO_RATE / 60 - phase * CHAOTIX_AUDIO_RATE / 60;
}

void chaotix_audio_begin(ChaotixAudio *audio)
{
    memset(audio, 0, sizeof(*audio));
    chaotix_sound_begin(&audio->sound);
    chaotix_fm_begin(&audio->fm, CHAOTIX_AUDIO_RATE);
    chaotix_psg_begin(&audio->psg, CHAOTIX_AUDIO_RATE);
    chaotix_pcm_begin(&audio->pcm);
    audio->pcm_position = 2;
    audio->frame_samples = chaotix_audio_samples_for_refresh(0);
}

#ifndef CHAOTIX_AICA_PCM
static int pcm_amplitude(int sample)
{
    /* The original mixer centers its 11-bit output at duty 512. The PWM
     * period is 1047; duty is counted from one and saturates at 1046.
     * Preserve that transfer function, including the original wrap. */
    unsigned duty = (unsigned)(sample + 512 - 1) & 4095;
    if (duty > 1046) {
        duty = 1046;
    }
    unsigned scale = (65536u << 8) / 1047;
    return (int)((duty * scale) >> 8) - 32768;
}

static void mix_pcm(ChaotixAudio *audio, int32_t (*output)[2], size_t frames)
{
    /* The original 1047 period setting gives 1046 SH2 clocks per output.
     * Resample the mixer's alternating interpolated/current samples by
     * integrating their held amplitude across each host sample. */
    const uint64_t period = (uint64_t)CHAOTIX_AUDIO_RATE * 7 * 1046;
    const uint64_t span = 53693175u * 3;
    for (size_t frame = 0; frame < frames; frame++) {
        uint64_t remaining = span;
        int64_t sum[2] = {0};
        while (remaining) {
            if (!audio->pcm_fraction) {
                if (audio->pcm_position == 2) {
                    chaotix_pcm_mix(&audio->pcm, audio->pcm_pair);
                    audio->pcm_position = 0;
                }
                audio->pcm_fraction = period;
            }
            uint64_t duration = audio->pcm_fraction < remaining ? audio->pcm_fraction : remaining;
            for (unsigned side = 0; side < 2; side++) {
                int sample = pcm_amplitude(audio->pcm_pair[audio->pcm_position][side]);
                sum[side] += sample * (int64_t)duration;
            }
            remaining -= duration;
            audio->pcm_fraction -= duration;
            if (!audio->pcm_fraction) {
                audio->pcm_position++;
            }
        }
#ifdef CHAOTIX_DREAMCAST
        output[frame][0] += chaotix_dc_pcm_average(sum[0]);
        output[frame][1] += chaotix_dc_pcm_average(sum[1]);
#else
        output[frame][0] += (int)(sum[0] / (int64_t)span);
        output[frame][1] += (int)(sum[1] / (int64_t)span);
#endif
    }
}

#endif

static bool apply_voices(ChaotixAudio *audio)
{
    chaotix_fm_set_voices(&audio->fm, audio->sound.fm);
    chaotix_psg_set_voices(&audio->psg, &audio->sound);
#ifdef CHAOTIX_SAMPLE_AUDIO
    return chaotix_dc_sample_voices_apply(&audio->sound, &audio->psg, false);
#else
    return true;
#endif
}

void chaotix_audio_pause(ChaotixAudio *audio, bool paused)
{
    bool stopped_on_resume = !paused && audio->sound.fade_timer != 0;
    chaotix_sound_pause(&audio->sound, paused);
    chaotix_fm_set_voices(&audio->fm, audio->sound.fm);

    /* MutePsg writes only the four volume registers. Replaying retained pitch
     * or noise-mode flags here would reset noise state that the original keeps.
     * A normal resume restores FM pans and leaves the muted PSG volumes alone. */
    if (paused || stopped_on_resume) {
        for (unsigned index = 0; index < 3; index++) {
            audio->psg.tones[index].level = audio->psg.levels[audio->sound.psg[index].attenuation];
        }
        audio->psg.noise.level = audio->psg.levels[audio->sound.noise_attenuation];
    }
#ifdef CHAOTIX_SAMPLE_AUDIO
    chaotix_dc_sample_voices_apply(&audio->sound, &audio->psg, true);
#endif
}

bool chaotix_audio_transfer_samples(ChaotixAudio *audio, const ChaotixPcmBank *bank)
{
    ChaotixSoundSampleRequest requests[4];
    if (!chaotix_sound_take_samples(&audio->sound, requests)) {
        return true;
    }
    for (unsigned channel = 0; channel < 4; channel++) {
        const ChaotixSoundSampleRequest *request = &requests[channel];
#ifdef CHAOTIX_AICA_PCM
        (void)bank;
        if (!chaotix_dc_sample_pcm_queue(channel, request->sample,
                                        request->left_level, request->right_level)) {
            return false;
        }
#else
        if (!chaotix_pcm_queue(&audio->pcm,
                               bank,
                               channel,
                               request->sample,
                               request->left_level,
                               request->right_level)) {
            return false;
        }
#endif
    }
    return true;
}

bool chaotix_audio_interrupt(ChaotixAudio *audio, const ChaotixSoundArt *art)
{
    for (unsigned visit = 0; visit < 2; visit++) {
        if (!chaotix_sound_interrupt_phase(&audio->sound)) {
            continue;
        }
        chaotix_sound_select_request(&audio->sound, art);
        ChaotixSoundSampleRequest requests[4];
        if (!chaotix_sound_update(&audio->sound, art, requests)) {
            return false;
        }
        if (!apply_voices(audio)) {
            return false;
        }
    }
    return true;
}

bool chaotix_audio_update(ChaotixAudio *audio, const ChaotixSoundArt *art, unsigned music_request)
{
    chaotix_sound_advance_tempo(&audio->sound);
    if (!chaotix_sound_update_fade(&audio->sound) ||
        !chaotix_sound_request(&audio->sound, art, music_request) ||
        !chaotix_sound_update_effects(&audio->sound, art)) {
        return false;
    }
    ChaotixSoundSampleRequest requests[4] = {0};
    if (audio->sound.song) {
        if (!chaotix_sound_update_music(&audio->sound, art, requests)) {
            return false;
        }
    }
    chaotix_sound_send_samples(&audio->sound);
    return apply_voices(audio);
}

void chaotix_audio_render(ChaotixAudio *audio, int16_t (*output)[2], size_t frames)
{
#ifdef __DREAMCAST__
    uint64_t started = timer_us_gettime64();
#endif
    int32_t mixed[CHAOTIX_AUDIO_FRAME_SAMPLES][2];
    while (frames) {
        size_t count = frames < CHAOTIX_AUDIO_FRAME_SAMPLES ? frames : CHAOTIX_AUDIO_FRAME_SAMPLES;
#ifdef __DREAMCAST__
        uint64_t part_started = timer_us_gettime64();
#endif
#ifdef CHAOTIX_SAMPLE_AUDIO
        memset(mixed, 0, count * sizeof(mixed[0]));
#ifdef CHAOTIX_AICA_PCM
        chaotix_dc_sample_pcm_commit(chaotix_dc_sample_time());
#endif
        chaotix_dc_sample_voices_advance((unsigned)count);
#else
        chaotix_fm_render(&audio->fm, mixed, count);
#endif
#ifdef __DREAMCAST__
        audio->fm_us += timer_us_gettime64() - part_started;
        part_started = timer_us_gettime64();
#endif
#ifndef CHAOTIX_SAMPLE_AUDIO
        chaotix_psg_render(&audio->psg, mixed, count);
#endif
#ifdef __DREAMCAST__
        audio->psg_us += timer_us_gettime64() - part_started;
        part_started = timer_us_gettime64();
#endif
#ifndef CHAOTIX_AICA_PCM
        mix_pcm(audio, mixed, count);
#endif
#ifdef __DREAMCAST__
        audio->pcm_us += timer_us_gettime64() - part_started;
#endif
        for (size_t frame = 0; frame < count; frame++) {
            for (unsigned side = 0; side < 2; side++) {
                int sample = mixed[frame][side];
                if (sample > 32767) {
                    sample = 32767;
                } else if (sample < -32768) {
                    sample = -32768;
                }
                output[frame][side] = (int16_t)sample;
            }
        }
        output += count;
        frames -= count;
    }
#ifdef __DREAMCAST__
    audio->synthesis_us += timer_us_gettime64() - started;
#endif
}
