/* Offline bank generation from measured native patch/pitch owners.
 * Stream one patch at a time so full-game generation needs bounded RAM staging. */
#include "sample_audio46_library.inc"
#define main sample31_inventory_main
#include "sample_audio30_inventory.c"
#undef main

static void write_bytes(const void *bytes, size_t count)
{
    assert(fwrite(bytes, 1, count, stdout) == count);
}

int main(int argc, char **argv)
{
    assert(argc == 2 || argc == 3);
    FILE *inventory = fopen(argv[1], "rb");
    assert(inventory);
    assert(fread(&zone_count, sizeof(zone_count), 1, inventory) == 1);
    assert(zone_count > 0 && zone_count <= ZONE_LIMIT);
    assert(fread(zones, sizeof(zones[0]), zone_count, inventory) == zone_count);
    assert(fgetc(inventory) == EOF && fclose(inventory) == 0);
    _Static_assert(sizeof(ChaotixFmInstrument) == 47, "Explicit one-byte instrument fields");
    unsigned first_zone = argc == 3 ? (unsigned)strtoul(argv[2], NULL, 10) : 0;
    assert(first_zone <= zone_count);
    write_u32(stdout, zone_count - first_zone);
    for (unsigned zone = first_zone; zone < zone_count; zone++) {
        const ObservedZone *source = &zones[zone];
        assert(source->octave < 8);
        ChaotixFmVoice voice = {0};
        voice.instrument = source->instrument;
        voice.octave = (uint8_t)source->octave;
        voice.frequency_number = (uint16_t)source->root_frequency;
        voice.keyed = true;
        voice.retrigger = true;
        voice.pan_ams_fms = 0xc0;
        float gain;
        TimbrePatch *patch = timbre_patch(&voice, &gain);
        bool carrier = false;
        for (unsigned operator = 0; operator < 4; operator++) {
            carrier |= voice.instrument.operators[operator].output;
        }
        assert(gain == 1.0f || !carrier);
        unsigned shift = 0;
        /* Retain the original octave-dependent storage lengths. The new
         * 256-point period has twice the phase detail and four periods per
         * loop. PCM16 playback uses twice the old sample rate for equal pitch. */
        double maximum_fundamental =
            2047.0 * (53693175 / 7) / (144.0 * 16384 * (1u << (7 - source->octave)));
        while (maximum_fundamental * (128u >> shift) > 88200.0) {
            shift++;
        }
        unsigned length = WAVE_SAMPLES >> shift;
        assert(length >= 64 && length % 64 == 0);
        uint8_t key[56] = {0};
        memcpy(key, &patch->instrument, sizeof(patch->instrument));
        key[51] = (uint8_t)source->octave;
        key[52] = (uint8_t)source->key_group;
        key[53] = (uint8_t)shift;
        key[54] = (uint8_t)source->root_frequency;
        key[55] = (uint8_t)(source->root_frequency >> 8);
        write_bytes(key, sizeof(key));
        write_bytes(patch->waves + AGE_COUNT * WAVE_SAMPLES,
                    AGE_COUNT * WAVE_SAMPLES * sizeof(float));
        int8_t encoded[AGE_COUNT][WAVE_SAMPLES];
        for (unsigned age = 0; age < AGE_COUNT; age++) {
            const float *wave = patch->waves + (AGE_COUNT + age) * WAVE_SAMPLES;
            float peak = 1;
            for (unsigned i = 0; i < length; i++) {
                float value = fabsf(wave[i << shift]);
                if (value > peak) {
                    peak = value;
                }
            }
            float resampled[WAVE_SAMPLES];
            for (unsigned i = 0; i < length; i++) {
                /* Quantize the normalized floating waveform directly to PCM8.
                 * Keep the former 75% peak scale so coefficient fitting has
                 * the same gain range and headroom. */
                encoded[age][i] = (int8_t)lrintf(wave[i << shift] * 96 / peak);
            }
            for (unsigned i = 0; i < WAVE_SAMPLES; i++) {
                unsigned first = i >> shift;
                unsigned second = (first + 1) % length;
                float fraction = (float)(i & ((1u << shift) - 1)) / (1u << shift);
                resampled[i] = (encoded[age][first] +
                                fraction * (encoded[age][second] - encoded[age][first])) *
                               256.0f;
            }
            write_bytes(resampled, sizeof(resampled));
        }
        for (unsigned age = 0; age < AGE_COUNT; age++) {
            write_bytes(encoded[age], length);
        }
        write_bytes(patch->release, sizeof(patch->release));
        assert(fflush(stdout) == 0);
        free(patch->waves);
        free(patch->decoded);
        memset(patch, 0, sizeof(*patch));
        timbre_count = 0;
    }
    return 0;
}
