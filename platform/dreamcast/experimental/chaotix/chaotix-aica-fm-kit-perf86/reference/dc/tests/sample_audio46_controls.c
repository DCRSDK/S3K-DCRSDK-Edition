#include "audio.h"
#include "sample_bank.h"
#include "sample_voices.h"
#include "sample_aica.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned starts;
static unsigned group_starts;
static unsigned commands;
static unsigned low_noise_rates;
static unsigned lowest_noise_rate = 100000;
static unsigned wave_count;
static uint64_t previous_time;

void chaotix_dc_sample_start(unsigned slot,
                             unsigned wave,
                             unsigned frequency,
                             unsigned volume,
                             unsigned pan,
                             bool delayed,
                             uint64_t time)
{
    assert(slot < 28 && volume <= 255 && pan <= 255);
    assert(time >= previous_time);
    previous_time = time;
    if (slot < 24) {
        assert(delayed && wave < wave_count && frequency <= 176400);
        starts++;
    } else {
        assert(!delayed && wave >= wave_count && wave < wave_count + 3);
    }
    commands++;
}

void chaotix_dc_sample_update(
    unsigned slot, unsigned frequency, unsigned volume, unsigned pan, uint64_t time)
{
    assert(slot < 28 && volume <= 255 && pan <= 255);
    assert(time >= previous_time);
    previous_time = time;
    assert(frequency <= (slot < 24 ? 176400 : 900000));
    if (slot == 27 && volume && frequency < 173) {
        low_noise_rates++;
        if (frequency < lowest_noise_rate) {
            lowest_noise_rate = frequency;
        }
    }
    commands++;
}

void chaotix_dc_sample_sync(unsigned first, uint64_t time)
{
    assert(first < 24 && first % 4 == 0 && time == previous_time);
    group_starts++;
    commands++;
}

void chaotix_dc_sample_publish(uint64_t time)
{
    assert(time >= previous_time);
}

int main(int argc, char **argv)
{
    assert(argc >= 2 && argc <= 4);
    bool rings = argc >= 3 && strcmp(argv[2], "rings") == 0;
    bool transitions = argc >= 3 && !strcmp(argv[2], "transitions");
    const char *bank_path = argc == 4 ? argv[3] : "dc/build/sample-audio46/chaotix-fm46.bank";
    FILE *file = fopen(bank_path, "rb");
    ChaotixDcSampleBank bank;
    assert(file && chaotix_dc_sample_bank_read(&bank, file));
    assert(fseek(file, bank.sample_bytes, SEEK_CUR) == 0 && fgetc(file) == EOF);
    fclose(file);
    wave_count = bank.wave_count;
    file = fopen("dc/knuckles.32x", "rb");
    uint8_t *rom = malloc(0x300000);
    assert(file && rom && fread(rom, 1, 0x300000, file) == 0x300000);
    fclose(file);
    ChaotixSoundArt art = {0};
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    free(rom);
    unsigned refresh_limit = (unsigned)atoi(argv[1]);
    unsigned failures = 0;
    unsigned long comparisons = 0;
    for (unsigned request = 1; request <= 0x6e; request++) {
        ChaotixAudio candidate;
        ChaotixSound reference;
        ChaotixFmVoice previous[6] = {0};
        unsigned expected_starts = 0;
        unsigned muted_starts = 0;
        chaotix_audio_begin(&candidate);
        chaotix_sound_begin(&reference);
        chaotix_dc_sample_voices_begin(&bank);
        previous_time = 0;
        starts = 0;
        group_starts = 0;
        chaotix_sound_queue(&candidate.sound, request);
        chaotix_sound_queue(&reference, request);
        bool success = true;
        for (unsigned refresh = 0; refresh < refresh_limit; refresh++) {
            if (transitions && (refresh == 120 || refresh == 240)) {
                bool paused = refresh == 120;
                chaotix_audio_pause(&candidate, paused);
                chaotix_sound_pause(&reference, paused);
            }
            if (transitions && (refresh == 360 || refresh == 720 || refresh == 1080)) {
                unsigned extra = refresh == 360 ? 0x33 : refresh == 720 ? 0xf0 : 0xf1;
                chaotix_sound_queue(&candidate.sound, extra);
                chaotix_sound_queue(&reference, extra);
            }
            if (rings && refresh >= 120 && refresh < 360 && refresh % 8 == 0) {
                unsigned request = (refresh / 8) % 2 ? 0x2d : 0x69;
                chaotix_sound_queue(&candidate.sound, request);
                chaotix_sound_queue(&reference, request);
            }
            bool actual = chaotix_audio_interrupt(&candidate, &art);
            for (unsigned visit = 0; visit < 2; visit++) {
                if (!chaotix_sound_interrupt_phase(&reference)) {
                    continue;
                }
                chaotix_sound_select_request(&reference, &art);
                ChaotixSoundSampleRequest samples[4];
                assert(chaotix_sound_update(&reference, &art, samples));
                for (unsigned i = 0; i < 6; i++) {
                    const ChaotixFmVoice *voice = &reference.fm[i];
                    bool note_edge = voice->keyed && (!previous[i].keyed || voice->retrigger);
                    bool audible_carrier = false;
                    for (unsigned operator = 0; operator < 4; operator++) {
                        const ChaotixFmOperator *carrier = &voice->instrument.operators[operator];
                        audible_carrier |= carrier->output && carrier->level < 127;
                    }
                    expected_starts += note_edge && audible_carrier;
                    muted_starts += note_edge && !audible_carrier;
                    previous[i] = reference.fm[i];
                }
            }
            if (!actual) {
                fprintf(stderr, "request=%02x refresh=%u failed\n", request, refresh);
                failures++;
                success = false;
                break;
            }
            assert(!memcmp(&reference, &candidate.sound, sizeof(reference)));
            comparisons++;
            ChaotixSoundSampleRequest samples[4];
            chaotix_sound_take_samples(&reference, samples);
            chaotix_sound_take_samples(&candidate.sound, samples);
            chaotix_dc_sample_voices_advance(chaotix_audio_samples_for_refresh(refresh));
        }
        if (success) {
            assert(starts == group_starts * 4 && group_starts >= expected_starts);
        }
        printf("request=%02x audible_starts=%u muted_starts=%u sample_groups=%u success=%u\n",
               request,
               expected_starts,
               muted_starts,
               group_starts,
               success);
    }
    printf("driver_checks=%lu commands=%u failures=%u low_noise_rates=%u minimum_noise_rate=%u\n",
           comparisons,
           commands,
           failures,
           low_noise_rates,
           lowest_noise_rate);
    chaotix_sound_art_destroy(&art);
    chaotix_dc_sample_bank_destroy(&bank);
    return failures ? 1 : 0;
}
