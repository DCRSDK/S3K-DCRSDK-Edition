/* Offline listening experiment only. No game or Dreamcast backend changes.
 * Build the sample bank in a discovery pass, then freeze it before playback.
 * The second pass uses sample interpolation, gains and native driver events;
 * the original FM renderer is called only for bank construction/reference audio.
 */
#include "audio.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 22050
#define REFRESHES 720
#define BANK_LIMIT 256
#define CAPTURE_SAMPLES (RATE / 2)

typedef struct {
    ChaotixFmInstrument instrument;
    unsigned octave;
    unsigned loop_start;
    unsigned length;
    int16_t *samples;
    float release_seconds;
} SamplePatch;

typedef struct {
    SamplePatch *patch;
    ChaotixFmVoice previous;
    double position;
    double step;
    float gain;
    float release_gain;
    float release_multiplier;
    bool playing;
} SampleVoice;

typedef struct {
    SampleVoice fm[6];
    double tone_phase[3];
    double noise_phase;
    ChaotixPsg psg;
    unsigned starts;
    unsigned key_offs;
    unsigned patch_changes;
    unsigned max_active;
    unsigned clipped;
} SamplePlayer;

static SamplePatch patches[BANK_LIMIT];
static unsigned patch_count;
static bool frozen;
static uint16_t root_frequency;
static int8_t white_noise[65536];
static unsigned white_length;
static int8_t periodic_noise[16];
static float square_wave[128];
static unsigned bank_synthesis_calls;

static void make_psg_samples(void)
{
    /* Stored one-bit sequences, advanced by hardware sample playback in the
     * proposed backend. No live LFSR simulation is needed there. */
    uint16_t bits = 0x8000;
    do {
        unsigned feedback = (bits ^ (bits >> 3)) & 1;
        bits = (uint16_t)((bits >> 1) | (feedback << 15));
        assert(white_length < 65536);
        white_noise[white_length++] = bits & 1;
    } while (bits != 0x8000);
    assert(white_length <= 65535);

    bits = 0x8000;
    for (unsigned i = 0; i < 16; i++) {
        bits = (uint16_t)((bits >> 1) | ((bits & 1) << 15));
        periodic_noise[i] = bits & 1;
    }
    for (unsigned i = 0; i < 128; i++) {
        square_wave[i] = i < 64 ? 1.0f : 0.0f;
    }
}

static ChaotixFmInstrument normalized_instrument(const ChaotixFmInstrument *source,
                                                float *gain)
{
    ChaotixFmInstrument result = *source;
    unsigned minimum = 127;
    for (unsigned i = 0; i < 4; i++) {
        if (source->operators[i].output && source->operators[i].level < minimum) {
            minimum = source->operators[i].level;
        }
    }
    for (unsigned i = 0; i < 4; i++) {
        if (result.operators[i].output) {
            result.operators[i].level -= minimum;
        }
    }
    /* Carrier total-level steps are approximately 0.75 dB (32 / 256 in log2 amplitude).
     * Relative carrier levels stay in the patch; common attenuation is gain. */
    *gain = exp2f(-(float)minimum / 8.0f);
    return result;
}

static SamplePatch *find_patch(const ChaotixFmVoice *voice, float *gain)
{
    ChaotixFmInstrument instrument = normalized_instrument(&voice->instrument, gain);
    /* A sample per used octave, not a new sample for every pitch/vibrato step. */
    for (unsigned i = 0; i < patch_count; i++) {
        if (patches[i].octave == voice->octave &&
            !memcmp(&patches[i].instrument, &instrument, sizeof(instrument))) {
            return &patches[i];
        }
    }
    assert(!frozen && patch_count < BANK_LIMIT);
    SamplePatch *patch = &patches[patch_count++];
    patch->instrument = instrument;
    patch->octave = voice->octave;
    patch->samples = malloc(CAPTURE_SAMPLES * sizeof(int16_t));
    assert(patch->samples);

    ChaotixFm fm;
    chaotix_fm_begin(&fm, RATE);
    ChaotixFmVoice voices[6] = {0};
    voices[0] = *voice;
    voices[0].instrument = instrument;
    voices[0].frequency_number = root_frequency;
    voices[0].pan_ams_fms = 0xc0;
    voices[0].keyed = true;
    voices[0].retrigger = true;
    chaotix_fm_set_voices(&fm, voices);
    int32_t generated[CAPTURE_SAMPLES][2];
    chaotix_fm_render(&fm, generated, CAPTURE_SAMPLES);
    bank_synthesis_calls++;
    for (unsigned i = 0; i < CAPTURE_SAMPLES; i++) {
        patch->samples[i] = (int16_t)generated[i][0];
    }

    /* Keep the first quarter-second attack. Find a matching later waveform
     * window to close the sustain loop. This baseline freezes later timbral
     * evolution; a layered version is a separate listening experiment. */
    patch->loop_start = RATE / 4;
    double best = HUGE_VAL;
    unsigned best_end = patch->loop_start + 128;
    for (unsigned end = patch->loop_start + 128; end < CAPTURE_SAMPLES - 64; end++) {
        double error = 0;
        for (unsigned i = 0; i < 32; i++) {
            double delta = generated[patch->loop_start + i][0] - generated[end + i][0];
            error += delta * delta;
        }
        if (error < best) {
            best = error;
            best_end = end;
        }
    }
    patch->length = best_end;
    unsigned release = 0;
    unsigned carriers = 0;
    for (unsigned i = 0; i < 4; i++) {
        if (instrument.operators[i].output) {
            release += instrument.operators[i].release;
            carriers++;
        }
    }
    /* Deliberate first-prototype approximation, not an AICA/YM envelope model. */
    float mean_release = carriers ? (float)release / carriers : 15;
    patch->release_seconds = 0.02f * exp2f((15 - mean_release) / 2);
    return patch;
}

static bool pitch_resets_noise(uint16_t pitch)
{
    uint8_t upper = (uint8_t)((pitch & 0xf0) | (pitch >> 8));
    upper = (uint8_t)((upper >> 4) | (upper << 4));
    return (upper & 0xf0) == 0xe0;
}

static void apply_sample_voices(SamplePlayer *player, const ChaotixSound *sound)
{
    for (unsigned i = 0; i < 6; i++) {
        SampleVoice *channel = &player->fm[i];
        const ChaotixFmVoice *voice = &sound->fm[i];
        bool key_on = voice->keyed && (!channel->previous.keyed || voice->retrigger);
        bool key_off = !voice->keyed && channel->previous.keyed;
        if (voice->keyed || channel->playing) {
            float gain;
            SamplePatch *patch = find_patch(voice, &gain);
            if (patch != channel->patch) {
                if (channel->playing && !key_on) {
                    player->patch_changes++;
                }
                channel->patch = patch;
                /* A mid-note patch change retains elapsed sample position.
                 * This is approximate and counted explicitly. */
                if (channel->position >= patch->length) {
                    channel->position = patch->loop_start;
                }
            }
            channel->gain = gain;
            channel->step = (double)voice->frequency_number / root_frequency;
            channel->release_multiplier = expf(logf(0.001f) / (RATE * patch->release_seconds));
        }
        if (key_on) {
            channel->position = 0;
            channel->release_gain = 1;
            channel->playing = true;
            player->starts++;
        }
        if (key_off) {
            player->key_offs++;
        }
        channel->previous = *voice;
    }
    bool reset_noise = sound->noise_mode_changed;
    for (unsigned i = 0; i < 3; i++) {
        reset_noise |= sound->psg[i].frequency_changed && pitch_resets_noise(sound->psg[i].divider);
    }
    /* Reuse only the existing pitch/volume interpretation, including native
     * overflowing-pitch side effects. Do not render its software oscillators. */
    chaotix_psg_set_voices(&player->psg, sound);
    if (reset_noise) {
        player->noise_phase = 0;
    }
}

static int16_t clamp_output(SamplePlayer *player, float value)
{
    if (value > 32767 || value < -32768) {
        player->clipped++;
    }
    return value > 32767 ? 32767 : value < -32768 ? -32768 : (int16_t)value;
}

static void render_samples(SamplePlayer *player, int16_t (*output)[2], unsigned count)
{
    for (unsigned frame = 0; frame < count; frame++) {
        float mixed[2] = {output[frame][0], output[frame][1]};
        unsigned active = 0;
        for (unsigned i = 0; i < 6; i++) {
            SampleVoice *voice = &player->fm[i];
            if (!voice->playing) {
                continue;
            }
            active++;
            SamplePatch *patch = voice->patch;
            unsigned index = (unsigned)voice->position;
            assert(index < patch->length);
            unsigned next = index + 1 < patch->length ? index + 1 : patch->loop_start;
            float fraction = (float)(voice->position - index);
            float sample = patch->samples[index] +
                           fraction * (patch->samples[next] - patch->samples[index]);
            sample *= voice->gain * voice->release_gain;
            if (voice->previous.pan_ams_fms & 128) {
                mixed[0] += sample;
            }
            if (voice->previous.pan_ams_fms & 64) {
                mixed[1] += sample;
            }
            voice->position += voice->step;
            while (voice->position >= patch->length) {
                voice->position -= patch->length - patch->loop_start;
            }
            if (!voice->previous.keyed) {
                voice->release_gain *= voice->release_multiplier;
                if (voice->release_gain < 0.001f) {
                    voice->playing = false;
                }
            }
        }
        if (active > player->max_active) {
            player->max_active = active;
        }
        float psg = 0;
        for (unsigned i = 0; i < 3; i++) {
            const ChaotixTone *tone = &player->psg.tones[i];
            double *phase = &player->tone_phase[i];
            unsigned index = (unsigned)*phase;
            float fraction = (float)(*phase - index);
            psg += (square_wave[index] + fraction *
                    (square_wave[(index + 1) % 128] - square_wave[index])) * tone->level;
            double divider = tone->divider ? tone->divider : 1;
            *phase = fmod(*phase + 128 * (53693175.0 / (15 * 32 * divider)) / RATE, 128);
        }
        unsigned mode = player->psg.noise_mode;
        unsigned length = mode & 4 ? white_length : 16;
        const int8_t *noise = mode & 4 ? white_noise : periodic_noise;
        unsigned index = (unsigned)player->noise_phase;
        float fraction = (float)(player->noise_phase - index);
        psg += (noise[index] + fraction * (noise[(index + 1) % length] - noise[index])) *
               player->psg.noise.level;
        double divider = (mode & 3) == 3 ? player->psg.tones[2].divider : 16u << (mode & 3);
        if (!divider) {
            divider = 1;
        }
        player->noise_phase = fmod(player->noise_phase +
                                  (53693175.0 / (15 * 32 * divider)) / RATE, length);
        for (unsigned side = 0; side < 2; side++) {
            /* Shared fixed headroom for both listening files; no normalization. */
            output[frame][side] = clamp_output(player, (mixed[side] + psg) * 0.5f);
        }
    }
}

static void write_u32(FILE *file, unsigned value)
{
    for (unsigned byte = 0; byte < 4; byte++) {
        assert(fputc((value >> (byte * 8)) & 255, file) != EOF);
    }
}

static FILE *open_wav(const char *directory, const char *name, const char *variant)
{
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/%s-%s.wav", directory, name, variant);
    assert(length >= 0 && (size_t)length < sizeof(path));
    FILE *file = fopen(path, "wb");
    assert(file);
    unsigned bytes = REFRESHES / 60 * RATE * 4;
    fwrite("RIFF", 1, 4, file);
    write_u32(file, bytes + 36);
    fwrite("WAVEfmt ", 1, 8, file);
    write_u32(file, 16);
    write_u32(file, 0x00020001);
    write_u32(file, RATE);
    write_u32(file, RATE * 4);
    write_u32(file, 0x00100004);
    fwrite("data", 1, 4, file);
    write_u32(file, bytes);
    return file;
}

static void run_clip(const ChaotixSoundArt *art, const ChaotixPcmBank *pcm,
                     unsigned request, const char *name, const char *directory, bool discovery)
{
    ChaotixAudio reference;
    ChaotixAudio candidate;
    SamplePlayer player = {0};
    chaotix_audio_begin(&reference);
    chaotix_audio_begin(&candidate);
    chaotix_psg_begin(&player.psg, RATE);
    FILE *original_file = discovery ? NULL : open_wav(directory, name, "native");
    FILE *sample_file = discovery ? NULL : open_wav(directory, name, "sample");
    unsigned ticks = 0;
    unsigned synthesis_before = bank_synthesis_calls;
    for (unsigned refresh = 0; refresh < REFRESHES; refresh++) {
        unsigned event = refresh == 0 ? request : refresh == 240 ? 0x2d :
                         refresh == 360 ? 0x2f : refresh == 600 ? 0xf0 :
                         refresh == 660 ? 0xf1 : 0;
        if (event) {
            chaotix_sound_queue(&reference.sound, event);
            chaotix_sound_queue(&candidate.sound, event);
        }
        if (refresh == 480 || refresh == 510) {
            chaotix_sound_request_pause(&reference.sound, refresh == 480);
            chaotix_sound_request_pause(&candidate.sound, refresh == 480);
        }
        assert(chaotix_audio_interrupt(&reference, art));
        for (unsigned visit = 0; visit < 2; visit++) {
            if (!chaotix_sound_interrupt_phase(&candidate.sound)) {
                continue;
            }
            chaotix_sound_select_request(&candidate.sound, art);
            ChaotixSoundSampleRequest requests[4];
            assert(chaotix_sound_update(&candidate.sound, art, requests));
            apply_sample_voices(&player, &candidate.sound);
            ticks++;
        }
        assert(!memcmp(&reference.sound, &candidate.sound, sizeof(reference.sound)));
        assert(chaotix_audio_transfer_samples(&reference, pcm));
        assert(chaotix_audio_transfer_samples(&candidate, pcm));
        assert(!memcmp(&reference.sound, &candidate.sound, sizeof(reference.sound)));
        unsigned count = chaotix_audio_samples_for_refresh(refresh);
        int16_t original[368][2];
        int16_t sampled[368][2];
        /* The candidate's FM/PSG synths never receive events. Rendering it
         * supplies unchanged native PCM only, for an isolated FM/PSG A/B. */
        chaotix_audio_render(&candidate, sampled, count);
        render_samples(&player, sampled, count);
        if (!discovery) {
            chaotix_audio_render(&reference, original, count);
            for (unsigned i = 0; i < count; i++) {
                original[i][0] /= 2;
                original[i][1] /= 2;
            }
            assert(fwrite(original, sizeof(original[0]), count, original_file) == count);
            assert(fwrite(sampled, sizeof(sampled[0]), count, sample_file) == count);
        }
    }
    if (!discovery) {
        assert(bank_synthesis_calls == synthesis_before);
        assert(!fclose(original_file));
        assert(!fclose(sample_file));
        printf("clip=%s ticks=%u state_matches=%u starts=%u key_offs=%u "
               "mid_note_patch_changes=%u max_fm_channels=%u output_clips=%u "
               "bank_generation_during_playback=0\n", name, ticks, REFRESHES,
               player.starts, player.key_offs, player.patch_changes,
               player.max_active, player.clipped);
    }
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    FILE *file = fopen("dc/knuckles.32x", "rb");
    uint8_t *rom = malloc(0x300000);
    assert(file && rom && fread(rom, 1, 0x300000, file) == 0x300000);
    assert(!fclose(file));
    ChaotixSoundArt art = {0};
    ChaotixPcmBank pcm = {0};
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    assert(chaotix_pcm_bank_load(&pcm, rom, 0x300000));
    free(rom);
    root_frequency = art.fm_frequencies[0];
    make_psg_samples();
    const unsigned requests[] = {0x0e, 0x05, 0x14};
    const char *names[] = {"title", "botanic", "tube-panic"};
    for (unsigned clip = 0; clip < 3; clip++) {
        run_clip(&art, &pcm, requests[clip], names[clip], argv[1], true);
    }
    frozen = true;
    for (unsigned clip = 0; clip < 3; clip++) {
        run_clip(&art, &pcm, requests[clip], names[clip], argv[1], false);
    }
    size_t bytes = white_length + 16 + 128 * 2;
    for (unsigned i = 0; i < patch_count; i++) {
        bytes += patches[i].length * 2;
        free(patches[i].samples);
    }
    printf("bank_patches=%u bank_pcm16_and_noise_bytes=%zu white_noise_loop=%u "
           "rate=%u duration_each_seconds=%u\n", patch_count, bytes, white_length,
           RATE, REFRESHES / 60);
    chaotix_sound_art_destroy(&art);
    chaotix_pcm_bank_destroy(&pcm);
    return 0;
}
