/* The real native sequencer and sample voice owner reproduce the photographed
 * failure. Existing transport stand-ins check the emitted AICA controls. */
#define main previous_controls_main
#include "sample_audio46_controls.c"
#undef main

int main(int argc, char **argv)
{
    assert(argc == 3);
    bool expect_failure = !strcmp(argv[2], "old");
    FILE *file = fopen(argv[1], "rb");
    ChaotixDcSampleBank bank;
    assert(file && chaotix_dc_sample_bank_read(&bank, file));
    fclose(file);
    wave_count = bank.wave_count;
    uint8_t *rom = malloc(0x300000);
    file = fopen("dc/knuckles.32x", "rb");
    assert(file && rom && fread(rom, 1, 0x300000, file) == 0x300000);
    fclose(file);
    /* Original SFX32 header/entries: FM6 begins with a note, FM5 with EF00.
     * Preserve that ordering rather than installing an invented initial patch. */
    static const uint8_t rumble_entry[] = {0x85, 0x05, 0xef, 0x00, 0x89, 0x09};
    assert(!memcmp(rom + 0x56211, rumble_entry, sizeof(rumble_entry)));
    ChaotixSoundArt art = {0};
    assert(chaotix_sound_art_load(&art, rom, 0x300000));
    free(rom);
    for (unsigned offset_index = 0; offset_index < 3; offset_index++) {
        static const unsigned offsets[] = {1, 31, 120};
        unsigned injection = offsets[offset_index];
        ChaotixAudio candidate;
        ChaotixSound reference;
        chaotix_audio_begin(&candidate);
        chaotix_sound_begin(&reference);
        chaotix_dc_sample_voices_begin(&bank);
        previous_time = 0;
        starts = 0;
        group_starts = 0;
        chaotix_sound_queue(&candidate.sound, 0x23);
        chaotix_sound_queue(&reference, 0x23);
        bool failed = false;
        for (unsigned refresh = 0; refresh < 600; refresh++) {
            if (refresh == injection || refresh == 180 || refresh == 300) {
                chaotix_sound_queue(&candidate.sound, 0x32);
                chaotix_sound_queue(&reference, 0x32);
            }
            if (refresh == 200 || refresh == 240) {
                chaotix_audio_pause(&candidate, refresh == 200);
                chaotix_sound_pause(&reference, refresh == 200);
            }
            if (refresh == 400 || refresh == 500) {
                unsigned request = refresh == 400 ? 0xf0 : 0xf1;
                chaotix_sound_queue(&candidate.sound, request);
                chaotix_sound_queue(&reference, request);
            }
            bool previous_keyed = candidate.sound.fm[5].keyed;
            bool actual = chaotix_audio_interrupt(&candidate, &art);
            for (unsigned visit = 0; visit < 2; visit++) {
                if (chaotix_sound_interrupt_phase(&reference)) {
                    chaotix_sound_select_request(&reference, &art);
                    ChaotixSoundSampleRequest samples[4];
                    assert(chaotix_sound_update(&reference, &art, samples));
                }
            }
            if (refresh == injection) {
                const ChaotixFmVoice *voice = &candidate.sound.fm[5];
                unsigned minimum = 127;
                for (unsigned operator= 0; operator<4; operator++) {
                    if (voice->instrument.operators[operator].output &&
                        voice->instrument.operators[operator].level < minimum) {
                        minimum = voice->instrument.operators[operator].level;
                    }
                }
                assert(voice->octave == 0 && voice->frequency_number == 813);
                assert(minimum == 28 && voice->keyed && !previous_keyed && voice->retrigger);
                printf("Screenshot fields reproduced: injection=%u channel=5 octave=0 "
                       "group=0 fnum=813 minimum=28 keyed=1 previous_keyed=0 retrigger=1\n",
                       injection);
            }
            if (!actual) {
                assert(expect_failure && refresh == injection);
                failed = true;
                break;
            }
            assert(!memcmp(&candidate.sound, &reference, sizeof(reference)));
            ChaotixSoundSampleRequest samples[4];
            chaotix_sound_take_samples(&reference, samples);
            chaotix_sound_take_samples(&candidate.sound, samples);
            chaotix_dc_sample_voices_advance(chaotix_audio_samples_for_refresh(refresh));
        }
        assert(failed == expect_failure);
        if (!expect_failure) {
            assert(starts == group_starts * 4 && group_starts > 0);
        }
    }
    printf("%s: 3 fixtures passed; commands=%u\n",
           expect_failure ? "Old-bank failure" : "Repaired-bank playback",
           commands);
    chaotix_sound_art_destroy(&art);
    chaotix_dc_sample_bank_destroy(&bank);
    return 0;
}
