/* Offline coverage measurement. Run the actual native sequencer for each
 * supported request; do not generate waves or change the game audio backend. */
#include "audio.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ZONE_LIMIT 16384
#define INVENTORY_REFRESHES 7200

typedef struct {
    ChaotixFmInstrument instrument;
    unsigned octave;
    unsigned key_group;
    unsigned first_request;
    unsigned root_frequency;
    unsigned minimum_frequency;
    unsigned maximum_frequency;
    unsigned observations;
    unsigned last_request;
} ObservedZone;

static ObservedZone zones[ZONE_LIMIT];
static unsigned zone_count;

static unsigned observe(const ChaotixFmVoice *voice, unsigned request)
{
    static const unsigned key_groups[16] = {
        0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3
    };
    ChaotixFmInstrument instrument = voice->instrument;
    unsigned minimum = 127;
    for (unsigned operator = 0; operator < 4; operator++) {
        const ChaotixFmOperator *source = &instrument.operators[operator];
        if (source->output && source->level < minimum) {
            minimum = source->level;
        }
    }
    for (unsigned operator = 0; operator < 4; operator++) {
        if (instrument.operators[operator].output) {
            instrument.operators[operator].level -= minimum;
        }
    }
    assert(voice->frequency_number < 2048);
    unsigned group = key_groups[voice->frequency_number >> 7];
    unsigned index = 0;
    while (index < zone_count) {
        if (zones[index].octave == voice->octave && zones[index].key_group == group &&
            memcmp(&zones[index].instrument, &instrument, sizeof(instrument)) == 0) {
            break;
        }
        index++;
    }
    if (index == zone_count) {
        assert(zone_count < ZONE_LIMIT);
        zone_count++;
        zones[index].instrument = instrument;
        zones[index].octave = voice->octave;
        zones[index].key_group = group;
        zones[index].first_request = request;
        zones[index].root_frequency = voice->frequency_number;
        zones[index].minimum_frequency = voice->frequency_number;
        zones[index].maximum_frequency = voice->frequency_number;
    }
    ObservedZone *zone = &zones[index];
    if (voice->frequency_number < zone->minimum_frequency) {
        zone->minimum_frequency = voice->frequency_number;
    }
    if (voice->frequency_number > zone->maximum_frequency) {
        zone->maximum_frequency = voice->frequency_number;
    }
    zone->observations++;
    bool newly_used = zone->last_request != request;
    zone->last_request = request;
    return newly_used;
}

int main(int argc, char **argv)
{
    assert(argc >= 1 && argc <= 3);
    unsigned refresh_limit = argc >= 2 ? (unsigned)strtoul(argv[1], NULL, 10) : INVENTORY_REFRESHES;
    assert(refresh_limit > 0 && refresh_limit <= INVENTORY_REFRESHES);
    FILE *rom_file = fopen("dc/knuckles.32x", "rb");
    uint8_t *rom = malloc(0x300000);
    assert(rom_file && rom);
    assert(fread(rom, 1, 0x300000, rom_file) == 0x300000);
    assert(fclose(rom_file) == 0);
    ChaotixSoundArt art = {0};
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    free(rom);

    unsigned supported = 0;
    unsigned failed = 0;
    unsigned long long driver_checks = 0;
    puts("request,refreshes,zones,new_zones,starts,keyoffs,update_failure");
    for (unsigned run = 0; run < 220; run++) {
        unsigned request = run % 110 + 1;
        bool transitions = run >= 110;
        ChaotixSound probe;
        chaotix_sound_begin(&probe);
        if (!chaotix_sound_request(&probe, &art, request)) {
            continue;
        }
        supported++;
        ChaotixSound sound;
        ChaotixAudio reference;
        ChaotixFmVoice previous[6] = {0};
        bool started[6] = {0};
        chaotix_sound_begin(&sound);
        chaotix_audio_begin(&reference);
        chaotix_sound_queue(&sound, request);
        chaotix_sound_queue(&reference.sound, request);
        unsigned zones_before = zone_count;
        unsigned used = 0;
        unsigned starts = 0;
        unsigned keyoffs = 0;
        unsigned refresh = 0;
        bool update_failed = false;
        for (; refresh < refresh_limit; refresh++) {
            if (transitions && (refresh == 120 || refresh == 240)) {
                bool paused = refresh == 120;
                chaotix_sound_pause(&sound, paused);
                chaotix_audio_pause(&reference, paused);
            }
            if (transitions && (refresh == 360 || refresh == 720 || refresh == 1080)) {
                unsigned extra = refresh == 360 ? 0x33 : refresh == 720 ? 0xf0 : 0xf1;
                chaotix_sound_queue(&sound, extra);
                chaotix_sound_queue(&reference.sound, extra);
            }
            bool expected = chaotix_audio_interrupt(&reference, &art);
            bool actual = true;
            for (unsigned visit = 0; visit < 2; visit++) {
                if (!chaotix_sound_interrupt_phase(&sound)) {
                    continue;
                }
                chaotix_sound_select_request(&sound, &art);
                ChaotixSoundSampleRequest samples[4];
                if (!chaotix_sound_update(&sound, &art, samples)) {
                    actual = false;
                    break;
                }
                for (unsigned channel = 0; channel < 6; channel++) {
                    const ChaotixFmVoice *voice = &sound.fm[channel];
                    starts += voice->keyed && (!previous[channel].keyed || voice->retrigger);
                    keyoffs += !voice->keyed && previous[channel].keyed;
                    /* Prototype29 keeps release tails alive after key-off.
                     * Include their later patch and pitch changes as well. */
                    started[channel] |= voice->keyed;
                    if (started[channel]) {
                        used += observe(voice, request);
                    }
                    previous[channel] = *voice;
                }
            }
            assert(actual == expected);
            assert(memcmp(&sound, &reference.sound, sizeof(sound)) == 0);
            driver_checks++;
            if (!actual) {
                update_failed = true;
                failed++;
                break;
            }
            /* Match the native consumer's clearing of pending sample requests.
             * This measurement does not render FM/PSG/PCM or imply AICA output. */
            ChaotixSoundSampleRequest samples[4];
            chaotix_sound_take_samples(&sound, samples);
            chaotix_sound_take_samples(&reference.sound, samples);
        }
        printf("%02x,%u,%u,%u,%u,%u,%u\n", request, refresh, used,
               zone_count - zones_before, starts, keyoffs, update_failed);
    }
    printf("supported_requests=%u observed_zones=%u native_update_failures=%u "
           "driver_state_checks=%llu\n", supported, zone_count, failed, driver_checks);
    printf("undeduplicated_center_depth_bytes=%u all_three_depth_bytes=%u\n",
           zone_count * 26 * 512, zone_count * 26 * 3 * 512);
    if (argc == 3) {
        FILE *file = fopen(argv[2], "wb");
        assert(file);
        /* Host-only export consumed by the host bank generator. Both tools
         * compile this record with the same host ABI; not a target format. */
        assert(fwrite(&zone_count, sizeof(zone_count), 1, file) == 1);
        assert(fwrite(zones, sizeof(zones[0]), zone_count, file) == zone_count);
        assert(fclose(file) == 0);
    }
    chaotix_sound_art_destroy(&art);
    return failed ? 2 : 0;
}
