/* Test-only native driver coverage. Observe real ROM commands; never inject
 * instrument registers or substitute a sample when a lookup fails. */
#define main previous_inventory_main
#include "sample_audio31_inventory.c"
#undef main
#include "sample_bank.h"

static ChaotixDcSampleBank bank;
static ChaotixFmVoice previous[6];
static unsigned first_request;
static unsigned second_request;
static unsigned injection_frame;
static unsigned current_frame;
static unsigned long long publications;
static unsigned screenshot_matches;

static void check_voice(const ChaotixFmVoice *voice, unsigned channel)
{
    if (!voice->keyed) {
        previous[channel] = *voice;
        return;
    }
    ChaotixFmInstrument instrument = voice->instrument;
    unsigned minimum = 127;
    for (unsigned operator= 0; operator<4; operator++) {
        const ChaotixFmOperator *source = &instrument.operators[operator];
        if (source->output && source->level < minimum) {
            minimum = source->level;
        }
    }
    if (minimum == 127) {
        previous[channel] = *voice;
        return;
    }
    for (unsigned operator= 0; operator<4; operator++) {
        if (instrument.operators[operator].output) {
            instrument.operators[operator].level -= minimum;
        }
    }
    unsigned group = voice->frequency_number < 896    ? 0
                     : voice->frequency_number < 1024 ? 1
                     : voice->frequency_number < 1152 ? 2
                                                      : 3;
    if (!chaotix_dc_sample_bank_find(&bank, &instrument, voice->octave, group)) {
        unsigned before = zone_count;
        observe(voice, first_request | (second_request << 8));
        bool screenshot = channel == 5 && voice->octave == 0 && group == 0 &&
                          voice->frequency_number == 813 && minimum == 28 &&
                          !previous[channel].keyed && voice->retrigger;
        if (screenshot) {
            screenshot_matches++;
        }
        if (zone_count != before || (screenshot && screenshot_matches <= 5)) {
            printf("missing zone=%u first=%02x second=%02x injection=%u frame=%u "
                   "channel=%u octave=%u group=%u fnum=%u minimum=%u "
                   "previous_keyed=%u retrigger=%u screenshot=%u instrument=",
                   zone_count - 1,
                   first_request,
                   second_request,
                   injection_frame,
                   current_frame,
                   channel,
                   voice->octave,
                   group,
                   voice->frequency_number,
                   minimum,
                   previous[channel].keyed,
                   voice->retrigger,
                   screenshot);
            const unsigned char *bytes = (const unsigned char *)&instrument;
            for (unsigned byte = 0; byte < sizeof(instrument); byte++) {
                printf("%02x", bytes[byte]);
            }
            putchar('\n');
            fflush(stdout);
        }
    }
    previous[channel] = *voice;
}

static void advance(ChaotixSound *sound, const ChaotixSoundArt *art)
{
    for (unsigned visit = 0; visit < 2; visit++) {
        if (!chaotix_sound_interrupt_phase(sound)) {
            continue;
        }
        chaotix_sound_select_request(sound, art);
        ChaotixSoundSampleRequest samples[4];
        assert(chaotix_sound_update(sound, art, samples));
        for (unsigned channel = 0; channel < 6; channel++) {
            check_voice(&sound->fm[channel], channel);
        }
        publications++;
    }
    ChaotixSoundSampleRequest samples[4];
    chaotix_sound_take_samples(sound, samples);
}

static void check_rumble_entry(const ChaotixSound *source, const ChaotixSoundArt *art)
{
    static ChaotixFmInstrument seen[ZONE_LIMIT];
    static unsigned seen_count;
    const ChaotixFmInstrument *instrument = &source->fm[5].instrument;
    for (unsigned index = 0; index < seen_count; index++) {
        if (!memcmp(&seen[index], instrument, sizeof(*instrument))) {
            return;
        }
    }
    assert(seen_count < ZONE_LIMIT);
    seen[seen_count++] = *instrument;
    ChaotixSound branch = *source;
    ChaotixFmVoice saved_previous[6];
    memcpy(saved_previous, previous, sizeof(previous));
    memcpy(previous, source->fm, sizeof(previous));
    unsigned saved_second = second_request;
    unsigned saved_frame = current_frame;
    unsigned saved_injection = injection_frame;
    second_request = 0x32;
    injection_frame = current_frame;
    chaotix_sound_queue(&branch, 0x32);
    for (unsigned tick = 0; tick < 12; tick++) {
        advance(&branch, art);
        current_frame++;
    }
    second_request = saved_second;
    current_frame = saved_frame;
    injection_frame = saved_injection;
    memcpy(previous, saved_previous, sizeof(previous));
}

int main(int argc, char **argv)
{
    assert(argc == 4 || argc == 5);
    bool verify = argc == 5;
    FILE *file = fopen(argv[1], "rb");
    assert(file && chaotix_dc_sample_bank_read(&bank, file));
    fclose(file);
    file = fopen("dc/knuckles.32x", "rb");
    uint8_t *rom = malloc(0x300000);
    assert(file && rom && fread(rom, 1, 0x300000, file) == 0x300000);
    fclose(file);
    ChaotixSoundArt art = {0};
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    free(rom);
    /* ROM effect 56201: FM6 enters at E211 with 85 05 (note/duration),
     * while FM5 enters two bytes later with EF 00 (select instrument).
     * FM6 reaches that selection only after its inherited first note. */
    assert(art.rumble.track_count == 2);
    assert(art.rumble.tracks[0].channel == 5);
    const ChaotixMusicCommand *entry =
        &art.rumble.data.commands[art.rumble.tracks[0].track.first_command];
    assert(entry->type == CHAOTIX_MUSIC_NOTE);
    assert(art.rumble.data.commands[entry->next].type == CHAOTIX_MUSIC_FM_INSTRUMENT);
    bool pairs = strcmp(argv[2], "pairs") == 0;
    bool rumble = strcmp(argv[2], "rumble") == 0;
    if (rumble && !verify) {
        file = fopen("dc/build/audio81/pair-zones.bin", "rb");
        assert(file && fread(&zone_count, sizeof(zone_count), 1, file) == 1);
        assert(zone_count < ZONE_LIMIT);
        assert(fread(zones, sizeof(zones[0]), zone_count, file) == zone_count);
        fclose(file);
    }
    unsigned runs = 0;
    for (first_request = 1; first_request <= 0x6e; first_request++) {
        unsigned last_second = pairs ? 0x6e : 0;
        for (second_request = pairs ? 0x2a : 0; second_request <= last_second; second_request++) {
            for (unsigned phase = 0; phase < (pairs ? 3u : 1u); phase++) {
                static const unsigned offsets[] = {1, 31, 120};
                injection_frame = offsets[phase];
                ChaotixSound sound;
                chaotix_sound_begin(&sound);
                memset(previous, 0, sizeof(previous));
                chaotix_sound_queue(&sound, first_request);
                unsigned frames = pairs ? 600 : 7200;
                for (current_frame = 0; current_frame < frames; current_frame++) {
                    if (pairs && current_frame == injection_frame) {
                        chaotix_sound_queue(&sound, second_request);
                    }
                    advance(&sound, &art);
                    if (rumble) {
                        check_rumble_entry(&sound, &art);
                    }
                }
                runs++;
            }
        }
        printf("request=%02x runs=%u missing=%u publications=%llu\n",
               first_request,
               runs,
               zone_count,
               publications);
        fflush(stdout);
    }
    file = fopen(argv[3], "wb");
    assert(file && fwrite(&zone_count, sizeof(zone_count), 1, file) == 1);
    assert(fwrite(zones, sizeof(zones[0]), zone_count, file) == zone_count);
    assert(fclose(file) == 0);
    printf("coverage mode=%s runs=%u missing=%u screenshot_matches=%u publications=%llu\n",
           argv[2],
           runs,
           zone_count,
           screenshot_matches,
           publications);
    assert(!verify || zone_count == 0);
    chaotix_sound_art_destroy(&art);
    chaotix_dc_sample_bank_destroy(&bank);
    return 0;
}
