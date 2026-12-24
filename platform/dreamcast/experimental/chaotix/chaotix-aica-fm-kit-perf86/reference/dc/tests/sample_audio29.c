/* Offline experiment: pitch zones x note age x modulation strength.
 * The baseline is included as test-only code, not modified or linked to DC.
 */
#define main sample28_unused_main
#include "sample_audio28.c"
#undef main
#include "sample_audio29_bank.h"
#define EXPERIMENT_REFRESHES 3600
#define TIMBRE_LIMIT 128

int pcm2adpcm_beam(uint8_t *out, int16_t *in, size_t bytes, int width);

/* Match the installed beam encoder's explicit decoder model. This differs
 * from KOS wav2adpcm's legacy decoder (high-pass/delta clamp). It is a host
 * codec experiment, not evidence of AICA loop predictor behavior. */
static void decode_beam_model(int16_t *output, const uint8_t *input, unsigned count)
{
    static const int scales[8] = {230, 230, 230, 230, 307, 409, 512, 614};
    int history = 0;
    int step = 127;
    for (unsigned i = 0; i < count; i++) {
        unsigned nibble = (input[i / 2] >> ((i & 1) * 4)) & 15;
        int difference = 1 + 2 * (int)(nibble & 7);
        if (nibble & 8) {
            difference = -difference;
        }
        history += step * difference / 8;
        if (history < -32768) {
            history = -32768;
        }
        if (history > 32767) {
            history = 32767;
        }
        step = step * scales[nibble & 7] / 256;
        if (step < 127) {
            step = 127;
        }
        if (step > 24576) {
            step = 24576;
        }
        output[i] = (int16_t)history;
    }
}

typedef struct {
    ChaotixFmInstrument instrument;
    unsigned octave;
    unsigned key_group;
    unsigned root;
    float *waves;
    float *decoded;
    float scale[DEPTH_COUNT][AGE_COUNT];
    float release[AGE_COUNT][RELEASE_COUNT];
} TimbrePatch;

typedef struct {
    TimbrePatch *patch;
    ChaotixFmVoice previous;
    double phase;
    double step;
    float age;
    float release_age;
    float release_from;
    float gain;
    bool playing;
} TimbreVoice;

typedef struct {
    TimbreVoice voices[6];
    unsigned starts;
    unsigned stops;
    unsigned patches_changed;
    double energy[6];
} TimbrePlayer;

static TimbrePatch timbres[TIMBRE_LIMIT];
static unsigned timbre_count;
static bool bank_frozen;
static FILE *encoded_bank;
static double codec_error;
static double codec_signal;
static unsigned max_note_age_ms;
static bool use_key_groups = true;

static void bracket(float value, const float *points, unsigned count,
                    unsigned *lower, unsigned *upper, float *fraction)
{
    *lower = 0;
    while (*lower + 1 < count && points[*lower + 1] <= value) {
        (*lower)++;
    }
    *upper = *lower + 1 < count ? *lower + 1 : *lower;
    *fraction = *lower == *upper ? 0 :
                (value - points[*lower]) / (points[*upper] - points[*lower]);
}

static float wave_rms(const float *wave)
{
    double energy = 0;
    for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
        energy += wave[i] * wave[i];
    }
    return (float)sqrt(energy / WAVE_SAMPLES);
}

static void align_wave(float *wave, const float *reference)
{
    double best = -HUGE_VAL;
    unsigned chosen = 0;
    for (unsigned shift = 0; shift < WAVE_PERIOD; shift++) {
        double correlation = 0;
        for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
            correlation += wave[(i + shift) % WAVE_SAMPLES] * (double)reference[i];
        }
        if (correlation > best) {
            best = correlation;
            chosen = shift;
        }
    }
    float aligned[WAVE_SAMPLES];
    for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
        aligned[i] = wave[(i + chosen) % WAVE_SAMPLES];
    }
    memcpy(wave, aligned, sizeof(aligned));
}

static TimbrePatch *timbre_patch(const ChaotixFmVoice *voice, float *gain)
{
    ChaotixFmInstrument instrument = normalized_instrument(&voice->instrument, gain);
    static const unsigned key_groups[16] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3};
    unsigned key_group = use_key_groups ? key_groups[voice->frequency_number >> 7] : 0;
    for (unsigned i = 0; i < timbre_count; i++) {
        if (timbres[i].octave == voice->octave && timbres[i].key_group == key_group &&
            !memcmp(&timbres[i].instrument, &instrument, sizeof(instrument))) {
            return &timbres[i];
        }
    }
    assert(!bank_frozen && timbre_count < TIMBRE_LIMIT);
    TimbrePatch *patch = &timbres[timbre_count++];
    patch->instrument = instrument;
    patch->octave = voice->octave;
    patch->key_group = key_group;
    patch->root = use_key_groups ? voice->frequency_number : root_frequency;
    size_t count = DEPTH_COUNT * AGE_COUNT * WAVE_SAMPLES;
    patch->waves = calloc(count, sizeof(float));
    patch->decoded = calloc(count, sizeof(float));
    assert(patch->waves && patch->decoded);
    for (unsigned age = 0; age < AGE_COUNT; age++) {
        ChaotixFm state;
        sample29_state(&state, &instrument, voice->octave, patch->root, sample29_ages[age]);
        float held_rms = 0;
        const unsigned depth_order[] = {1, 0, 2};
        for (unsigned depth_index = 0; depth_index < DEPTH_COUNT; depth_index++) {
            unsigned depth = depth_order[depth_index];
            float *wave = patch->waves + (depth * AGE_COUNT + age) * WAVE_SAMPLES;
            sample29_wave(&state, ((int)depth - 1) * 8, wave);
            if (depth != 1) {
                align_wave(wave, patch->waves + (AGE_COUNT + age) * WAVE_SAMPLES);
            } else if (age) {
                align_wave(wave, patch->waves + (AGE_COUNT + age - 1) * WAVE_SAMPLES);
            }
            if (depth == 1) {
                held_rms = wave_rms(wave);
            }
            float peak = 1;
            for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
                if (fabsf(wave[i]) > peak) {
                    peak = fabsf(wave[i]);
                }
            }
            float scale = peak / 24576;
            patch->scale[depth][age] = scale;
            int16_t pcm[WAVE_SAMPLES];
            int16_t decoded[WAVE_SAMPLES];
            uint8_t encoded[WAVE_SAMPLES / 2];
            for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
                pcm[i] = (int16_t)lrintf(wave[i] / scale);
            }
            assert(!pcm2adpcm_beam(encoded, pcm, sizeof(pcm), 8));
            decode_beam_model(decoded, encoded, WAVE_SAMPLES);
            if (encoded_bank) {
                assert(fwrite(encoded, 1, sizeof(encoded), encoded_bank) == sizeof(encoded));
            }
            float *decoded_wave = patch->decoded + (depth * AGE_COUNT + age) * WAVE_SAMPLES;
            for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
                decoded_wave[i] = decoded[i] * scale;
                double error = decoded_wave[i] - wave[i];
                codec_error += error * error;
                codec_signal += wave[i] * wave[i];
            }
        }
        for (unsigned i = 0; i < 4; i++) {
            ChaotixFmOscillator *oscillator = &state.channels[0].oscillators[i];
            if (oscillator->envelope > CHAOTIX_ENVELOPE_RELEASE) {
                oscillator->envelope = CHAOTIX_ENVELOPE_RELEASE;
            }
        }
        for (unsigned release = 0; release < RELEASE_COUNT; release++) {
            if (release) {
                sample29_advance_envelopes(&state, sample29_release_times[release] -
                                          sample29_release_times[release - 1]);
            }
            float wave[WAVE_SAMPLES];
            sample29_wave(&state, 0, wave);
            patch->release[age][release] = held_rms > 0.01f ? wave_rms(wave) / held_rms : 0;
        }
    }
    return patch;
}

static void timbre_apply(TimbrePlayer *player, const ChaotixSound *sound)
{
    for (unsigned i = 0; i < 6; i++) {
        TimbreVoice *voice = &player->voices[i];
        const ChaotixFmVoice *next = &sound->fm[i];
        bool key_on = next->keyed && (!voice->previous.keyed || next->retrigger);
        bool key_off = !next->keyed && voice->previous.keyed;
        if (next->keyed || voice->playing) {
            TimbrePatch *patch = timbre_patch(next, &voice->gain);
            if (voice->patch != patch && voice->playing && !key_on) {
                player->patches_changed++;
            }
            voice->patch = patch;
            /* Table fundamental has128 samples. Playback rate follows native
             * frequency without speeding/slowing the wall-time envelope. */
            double fundamental = (double)next->frequency_number * (53693175 / 7) /
                                 (144.0 * 16384 * (1u << (7 - next->octave)));
            voice->step = fundamental * WAVE_PERIOD / RATE;
        }
        if (key_on) {
            voice->phase = 0;
            voice->age = 0;
            voice->release_age = 0;
            voice->playing = true;
            player->starts++;
        }
        if (key_off) {
            voice->release_from = voice->age;
            voice->release_age = 0;
            player->stops++;
        }
        voice->previous = *next;
    }
}

static float release_gain(const TimbreVoice *voice)
{
    unsigned age0;
    unsigned age1;
    unsigned release0;
    unsigned release1;
    float age_fraction;
    float release_fraction;
    bracket(voice->release_from, sample29_ages, AGE_COUNT, &age0, &age1, &age_fraction);
    bracket(voice->release_age, sample29_release_times, RELEASE_COUNT,
            &release0, &release1, &release_fraction);
    const TimbrePatch *patch = voice->patch;
    float low = patch->release[age0][release0] + release_fraction *
                (patch->release[age0][release1] - patch->release[age0][release0]);
    float high = patch->release[age1][release0] + release_fraction *
                 (patch->release[age1][release1] - patch->release[age1][release0]);
    return low + age_fraction * (high - low);
}

static float wave_at(const float *wave, double phase)
{
    unsigned first = (unsigned)phase;
    unsigned second = (first + 1) % WAVE_SAMPLES;
    float fraction = (float)(phase - first);
    return wave[first] + fraction * (wave[second] - wave[first]);
}

static void timbre_render(TimbrePlayer *player, int16_t (*output)[2], unsigned count,
                          bool adpcm, float depth)
{
    /* Two age samples at an exact depth; up to four samples between depths.
     * Ideal host interpolation is deliberate; this is not an AICA emulator. */
    unsigned depth0 = (unsigned)depth;
    unsigned depth1 = depth0 < DEPTH_COUNT - 1 ? depth0 + 1 : depth0;
    float depth_fraction = depth - depth0;
    for (unsigned frame = 0; frame < count; frame++) {
        float mixed[2] = {output[frame][0], output[frame][1]};
        for (unsigned i = 0; i < 6; i++) {
            TimbreVoice *voice = &player->voices[i];
            if (!voice->playing) {
                continue;
            }
            unsigned lower;
            unsigned upper;
            float age_fraction;
            bracket(voice->age, sample29_ages, AGE_COUNT, &lower, &upper, &age_fraction);
            const float *bank = adpcm ? voice->patch->decoded : voice->patch->waves;
            float values[2];
            unsigned depths[] = {depth0, depth1};
            for (unsigned side = 0; side < 2; side++) {
                const float *low = bank + (depths[side] * AGE_COUNT + lower) * WAVE_SAMPLES;
                const float *high = bank + (depths[side] * AGE_COUNT + upper) * WAVE_SAMPLES;
                float a = wave_at(low, voice->phase);
                float b = wave_at(high, voice->phase);
                values[side] = a + age_fraction * (b - a);
            }
            float sample = (values[0] + depth_fraction * (values[1] - values[0])) * voice->gain;
            if (!voice->previous.keyed) {
                sample *= release_gain(voice);
                voice->release_age += 1.0f / RATE;
            } else {
                voice->age += 1.0f / RATE;
                if (voice->age * 1000 > max_note_age_ms) {
                    max_note_age_ms = (unsigned)(voice->age * 1000);
                }
            }
            voice->phase = fmod(voice->phase + voice->step, WAVE_SAMPLES);
            player->energy[i] += sample * (double)sample;
            if (voice->previous.pan_ams_fms & 128) {
                mixed[0] += sample;
            }
            if (voice->previous.pan_ams_fms & 64) {
                mixed[1] += sample;
            }
        }
        for (unsigned side = 0; side < 2; side++) {
            float sample = mixed[side] * 0.5f;
            assert(sample >= -32768 && sample <= 32767);
            output[frame][side] = (int16_t)sample;
        }
    }
}

static FILE *experiment_wav(const char *directory, const char *name)
{
    FILE *file = open_wav(directory, "door-into-summer", name);
    unsigned bytes = EXPERIMENT_REFRESHES / 60 * RATE * 4;
    assert(!fseek(file, 4, SEEK_SET));
    write_u32(file, bytes + 36);
    assert(!fseek(file, 40, SEEK_SET));
    write_u32(file, bytes);
    return file;
}

static void experiment(const ChaotixSoundArt *art, const ChaotixPcmBank *pcm,
                       const char *directory, bool discover)
{
    ChaotixAudio reference;
    ChaotixAudio candidate;
    SamplePlayer baseline = {0};
    TimbrePlayer improved = {0};
    TimbrePlayer compressed = {0};
    TimbrePlayer sweep = {0};
    chaotix_audio_begin(&reference);
    chaotix_audio_begin(&candidate);
    chaotix_psg_begin(&baseline.psg, RATE);
    const char *names[] = {"native", "baseline28", "age-depth-pcm", "age-depth-adpcm", "depth-sweep"};
    FILE *files[5] = {0};
    if (!discover) {
        for (unsigned i = 0; i < 5; i++) {
            files[i] = experiment_wav(directory, names[i]);
        }
    }
    double reference_energy[6] = {0};
    chaotix_sound_queue(&reference.sound, 1);
    chaotix_sound_queue(&candidate.sound, 1);
    for (unsigned refresh = 0; refresh < EXPERIMENT_REFRESHES; refresh++) {
        assert(chaotix_audio_interrupt(&reference, art));
        for (unsigned visit = 0; visit < 2; visit++) {
            if (!chaotix_sound_interrupt_phase(&candidate.sound)) {
                continue;
            }
            chaotix_sound_select_request(&candidate.sound, art);
            ChaotixSoundSampleRequest requests[4];
            assert(chaotix_sound_update(&candidate.sound, art, requests));
            apply_sample_voices(&baseline, &candidate.sound);
            timbre_apply(&improved, &candidate.sound);
            timbre_apply(&compressed, &candidate.sound);
            timbre_apply(&sweep, &candidate.sound);
        }
        assert(!memcmp(&candidate.sound, &reference.sound, sizeof(reference.sound)));
        assert(chaotix_audio_transfer_samples(&reference, pcm));
        assert(chaotix_audio_transfer_samples(&candidate, pcm));
        assert(!memcmp(&candidate.sound, &reference.sound, sizeof(reference.sound)));
        unsigned count = chaotix_audio_samples_for_refresh(refresh);
        int16_t native[368][2];
        int16_t old[368][2];
        int16_t new[368][2];
        int16_t encoded[368][2];
        int16_t modulated[368][2];
        chaotix_audio_render(&candidate, old, count);
        /* Same sampled PSG in all sample variants: isolate changes to FM. */
        SamplePlayer only_psg = baseline;
        for (unsigned i = 0; i < 6; i++) {
            only_psg.fm[i].playing = false;
        }
        memcpy(new, old, sizeof(new));
        render_samples(&only_psg, new, count);
        for (unsigned i = 0; i < count; i++) {
            new[i][0] *= 2;
            new[i][1] *= 2;
        }
        memcpy(encoded, new, sizeof(new));
        memcpy(modulated, new, sizeof(new));
        render_samples(&baseline, old, count);
        timbre_render(&improved, new, count, false, 1);
        timbre_render(&compressed, encoded, count, true, 1);
        float depth = 1 - cosf((float)refresh / 60 * 6.28318530718f / 8);
        timbre_render(&sweep, modulated, count, true, depth);
        if (!discover) {
            for (unsigned channel = 0; channel < 6; channel++) {
                ChaotixFm solo = reference.fm;
                for (unsigned i = 0; i < 6; i++) {
                    solo.channels[i].voice.pan_ams_fms = i == channel ? 0xc0 : 0;
                }
                int32_t samples[368][2];
                chaotix_fm_render(&solo, samples, count);
                for (unsigned i = 0; i < count; i++) {
                    reference_energy[channel] += samples[i][0] * (double)samples[i][0];
                }
            }
            chaotix_audio_render(&reference, native, count);
            for (unsigned i = 0; i < count; i++) {
                native[i][0] /= 2;
                native[i][1] /= 2;
            }
            int16_t (*blocks[])[2] = {native, old, new, encoded, modulated};
            for (unsigned i = 0; i < 5; i++) {
                assert(fwrite(blocks[i], sizeof(native[0]), count, files[i]) == count);
            }
        }
    }
    if (!discover) {
        for (unsigned i = 0; i < 5; i++) {
            assert(!fclose(files[i]));
        }
        assert(baseline.starts == improved.starts && improved.starts == compressed.starts);
        assert(baseline.key_offs == improved.stops && improved.stops == compressed.stops);
        printf("driver_matches=%u starts=%u key_offs=%u mid_note_patch_changes=%u\n",
               EXPERIMENT_REFRESHES, improved.starts, improved.stops, improved.patches_changed);
        for (unsigned i = 0; i < 6; i++) {
            double denominator = EXPERIMENT_REFRESHES / 60 * RATE;
            printf("FM%u native_rms=%.2f new_rms=%.2f adpcm_rms=%.2f\n", i + 1,
                   sqrt(reference_energy[i] / denominator), sqrt(improved.energy[i] / denominator),
                   sqrt(compressed.energy[i] / denominator));
        }
    }
}

static void check_envelope_generator(const ChaotixMusicSong *song)
{
    unsigned checked = 0;
    for (unsigned patch = 0; patch < song->data.instrument_count; patch++) {
        for (unsigned octave = 1; octave <= 7; octave += 3) {
            ChaotixFm reference;
            ChaotixFm generated;
            chaotix_fm_begin(&reference, RATE);
            ChaotixFmVoice voices[6] = {0};
            voices[0].instrument = song->data.instruments[patch];
            voices[0].octave = (uint8_t)octave;
            voices[0].frequency_number = root_frequency;
            voices[0].keyed = true;
            voices[0].retrigger = true;
            chaotix_fm_set_voices(&reference, voices);
            sample29_state(&generated, &voices[0].instrument, octave, root_frequency, 0.09f);
            unsigned remaining = (unsigned)llround(0.09f * RATE);
            int32_t scratch[368][2];
            while (remaining) {
                unsigned count = remaining > 368 ? 368 : remaining;
                chaotix_fm_render(&reference, scratch, count);
                remaining -= count;
            }
            assert(reference.envelope_counter == generated.envelope_counter);
            assert(reference.envelope_divider == generated.envelope_divider);
            assert(reference.envelope_fraction == generated.envelope_fraction);
            for (unsigned i = 0; i < 4; i++) {
                assert(reference.channels[0].oscillators[i].attenuation ==
                       generated.channels[0].oscillators[i].attenuation);
                assert(reference.channels[0].oscillators[i].envelope ==
                       generated.channels[0].oscillators[i].envelope);
            }
            checked++;
        }
    }
    printf("native_envelope_reference_checks=%u\n", checked);
}

int main(int argc, char **argv)
{
    assert(argc == 2 || argc == 3);
    use_key_groups = argc == 2 || strcmp(argv[2], "octave") != 0;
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
    check_envelope_generator(&art.tutorial_return);
    make_psg_samples();
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/timbres.adpcm", argv[1]);
    assert(length > 0 && (size_t)length < sizeof(path));
    encoded_bank = fopen(path, "wb");
    assert(encoded_bank);
    experiment(&art, &pcm, argv[1], true);
    assert(!fclose(encoded_bank));
    encoded_bank = NULL;
    frozen = true;
    bank_frozen = true;
    unsigned before = bank_synthesis_calls;
    unsigned timbres_before = timbre_count;
    experiment(&art, &pcm, argv[1], false);
    assert(before == bank_synthesis_calls && timbres_before == timbre_count);
    size_t encoded_bytes = timbre_count * DEPTH_COUNT * AGE_COUNT * WAVE_SAMPLES / 2;
    printf("patch_zone_count=%u age_states=%u depth_states=%u adpcm_bytes=%zu "
           "metadata_bytes=%zu psg_bytes=%u codec_snr_db=%.2f longest_held_note_ms=%u\n",
           timbre_count, AGE_COUNT, DEPTH_COUNT, encoded_bytes,
           timbre_count * (sizeof(timbres[0].scale) + sizeof(timbres[0].release)),
           white_length + 16 + 128 * 2, 10 * log10(codec_signal / codec_error), max_note_age_ms);
    for (unsigned i = 0; i < patch_count; i++) {
        free(patches[i].samples);
    }
    for (unsigned i = 0; i < timbre_count; i++) {
        free(timbres[i].waves);
        free(timbres[i].decoded);
    }
    chaotix_sound_art_destroy(&art);
    chaotix_pcm_bank_destroy(&pcm);
    return 0;
}
