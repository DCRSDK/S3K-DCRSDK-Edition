#include "sample_bank.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(ChaotixFmInstrument) == 47, "Native FM field layout");
_Static_assert(sizeof(ChaotixDcSamplePatch) == 748, "FM bank record layout");
_Static_assert(sizeof(ChaotixDcSampleWave) == 12, "FM wave record layout");

void chaotix_dc_sample_bank_destroy(ChaotixDcSampleBank *bank)
{
    free(bank->patches);
    free(bank->waves);
    memset(bank, 0, sizeof(*bank));
}

bool chaotix_dc_sample_bank_read(ChaotixDcSampleBank *bank, FILE *file)
{
    uint8_t signature[8];
    uint32_t header[6];
    memset(bank, 0, sizeof(*bank));
    if (fread(signature, 1, sizeof(signature), file) != sizeof(signature) ||
        memcmp(signature, "CHFM31\0\0", 8) != 0 || fread(header, sizeof(header[0]), 6, file) != 6) {
        return false;
    }
    /* Version 3 stores compressed PCM8 in main RAM. Earlier versions put
     * part of the pool in AICA RAM and retain their smaller hardware bound. */
    unsigned pool_limit = header[0] == 3 ? 2u * 1024 * 1024 : 0x1d0000;
    if ((header[0] < 1 || header[0] > 3) || !header[1] || header[1] > 4096 || !header[2] ||
        header[2] > 16384 || header[3] != sizeof(ChaotixDcSamplePatch) || !header[4] ||
        header[4] > pool_limit || (header[0] == 1 ? header[5] != 0 : header[5] != 256)) {
        return false;
    }
    /* Version 1 stores eight 128-point periods; versions 2 and 3 store
     * four 256-point periods at the same loop length. Pitch follows phase detail,
     * independently of the driver's unchanged 22050 Hz event timeline. */
    bank->version = header[0];
    bank->phase_period = header[0] == 1 ? 128 : header[5];
    bank->patch_count = header[1];
    bank->wave_count = header[2];
    bank->sample_bytes = header[4];
    bank->patches = malloc(bank->patch_count * sizeof(*bank->patches));
    bank->waves = malloc(bank->wave_count * sizeof(*bank->waves));
    if (!bank->patches || !bank->waves ||
        fread(bank->patches, sizeof(*bank->patches), bank->patch_count, file) !=
            bank->patch_count) {
        goto invalid;
    }
    for (unsigned index = 0; index < bank->wave_count; index++) {
        ChaotixDcSampleWave *wave = &bank->waves[index];
        memset(wave, 0, sizeof(*wave));
        size_t record_bytes = bank->version == 3 ? sizeof(*wave) : 8;
        if (fread(wave, 1, record_bytes, file) != record_bytes) {
            goto invalid;
        }
        if (wave->length < 64 || wave->length > 1024 || (wave->length & (wave->length - 1))) {
            goto invalid;
        }
        if (bank->version < 3) {
            if (wave->stored_bytes || (wave->offset & 31)) {
                goto invalid;
            }
            wave->stored_bytes = wave->length / 2;
        } else {
            bool raw = wave->layout == 128;
            if (wave->predictor > 6 || (!raw && wave->layout > 2) ||
                wave->period != wave->length / 4 || !wave->stored_bytes ||
                wave->stored_bytes > wave->length ||
                (raw && (wave->predictor || wave->stored_bytes != wave->length))) {
                goto invalid;
            }
        }
        if (wave->offset > bank->sample_bytes ||
            wave->stored_bytes > bank->sample_bytes - wave->offset) {
            goto invalid;
        }
    }
    for (unsigned index = 0; index < bank->patch_count; index++) {
        const ChaotixDcSamplePatch *patch = &bank->patches[index];
        if (patch->octave > 7 || patch->key_group > 3 || patch->sample_shift > 4 ||
            patch->root_frequency > 2047 || !isfinite(patch->gain_scale) || patch->gain_scale < 0 ||
            patch->gain_scale * 65535 > 1.00001f || !isfinite(patch->release_scale) ||
            patch->release_scale < 0) {
            goto invalid;
        }
        for (unsigned layer = 0; layer < CHAOTIX_SAMPLE_LAYERS; layer++) {
            if (patch->waves[layer] >= bank->wave_count ||
                bank->waves[patch->waves[layer]].length != (1024u >> patch->sample_shift)) {
                goto invalid;
            }
        }
        float maximum_rate = 2047.0f * (53693175 / 7) /
                             (144.0f * 16384 * (1u << (7 - patch->octave))) *
                             (bank->phase_period >> patch->sample_shift);
        if (maximum_rate > 176400.0f) {
            goto invalid;
        }
    }
    return true;

invalid:
    chaotix_dc_sample_bank_destroy(bank);
    return false;
}

const ChaotixDcSamplePatch *chaotix_dc_sample_bank_find(const ChaotixDcSampleBank *bank,
                                                        const ChaotixFmInstrument *instrument,
                                                        unsigned octave,
                                                        unsigned key_group)
{
    for (unsigned index = 0; index < bank->patch_count; index++) {
        const ChaotixDcSamplePatch *patch = &bank->patches[index];
        if (patch->octave == octave && patch->key_group == key_group &&
            memcmp(&patch->instrument, instrument, sizeof(*instrument)) == 0) {
            return patch;
        }
    }
    return NULL;
}

void chaotix_dc_sample_decode(int16_t *output, const uint8_t *input, unsigned count)
{
    static const int scales[8] = {230, 230, 230, 230, 307, 409, 512, 614};
    int history = 0;
    int step = 127;

    for (unsigned index = 0; index < count; index++) {
        unsigned nibble = (input[index / 2] >> ((index & 1) * 4)) & 15;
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
        output[index] = (int16_t)history;
    }
}

/* Raw LZ4 block decoder. Bounds are the bank's compressed byte count and the
 * exact loop length; overlapping matches copy forward as required by LZ4. */
static bool decode_lz4(const uint8_t *input,
                       size_t input_bytes,
                       uint8_t *output,
                       size_t output_bytes)
{
    size_t read = 0;
    size_t written = 0;
    while (read < input_bytes) {
        unsigned token = input[read++];
        size_t literal_count = token >> 4;
        if (literal_count == 15) {
            unsigned extension;
            do {
                if (read == input_bytes) {
                    return false;
                }
                extension = input[read++];
                literal_count += extension;
                if (literal_count > output_bytes - written) {
                    return false;
                }
            } while (extension == 255);
        }
        if (literal_count > input_bytes - read || literal_count > output_bytes - written) {
            return false;
        }
        memcpy(output + written, input + read, literal_count);
        read += literal_count;
        written += literal_count;
        if (read == input_bytes) {
            return written == output_bytes;
        }
        if (input_bytes - read < 2) {
            return false;
        }
        unsigned distance = input[read] | ((unsigned)input[read + 1] << 8);
        read += 2;
        if (!distance || distance > written) {
            return false;
        }
        size_t match_count = token & 15;
        if (match_count == 15) {
            unsigned extension;
            do {
                if (read == input_bytes) {
                    return false;
                }
                extension = input[read++];
                match_count += extension;
                if (match_count > output_bytes - written) {
                    return false;
                }
            } while (extension == 255);
        }
        match_count += 4;
        if (match_count > output_bytes - written) {
            return false;
        }
        for (size_t index = 0; index < match_count; index++) {
            output[written] = output[written - distance];
            written++;
        }
    }
    return false;
}

bool chaotix_dc_sample_decode_pcm8(const ChaotixDcSampleWave *wave,
                                   const uint8_t *input,
                                   size_t input_bytes,
                                   int8_t *output,
                                   size_t output_bytes)
{
    unsigned count = wave->length;
    if (count < 64 || count > 1024 || (count & (count - 1)) || output_bytes < count ||
        input_bytes != wave->stored_bytes || !input_bytes || input_bytes > count ||
        wave->predictor > 6 || wave->period != count / 4) {
        return false;
    }
    uint8_t *samples = (uint8_t *)output;
    if (wave->layout == 128) {
        if (input_bytes != count || wave->predictor) {
            return false;
        }
        memcpy(samples, input, count);
        return true;
    }
    if (wave->layout > 2 || !decode_lz4(input, input_bytes, samples, count)) {
        return false;
    }
    if (wave->layout == 1) {
        for (unsigned index = 0; index < count; index++) {
            unsigned value = samples[index];
            samples[index] = (uint8_t)((int)(value >> 1) ^ -(int)(value & 1));
        }
    } else if (wave->layout == 2) {
        uint8_t planes[1024];
        memcpy(planes, samples, count);
        memset(samples, 0, count);
        for (unsigned bit = 0; bit < 8; bit++) {
            for (unsigned index = 0; index < count; index++) {
                unsigned value = planes[bit * (count / 8) + index / 8];
                samples[index] |= (uint8_t)(((value >> (index & 7)) & 1) << bit);
            }
        }
    }
    unsigned differences = wave->predictor < 5 ? wave->predictor : wave->predictor == 6;
    for (unsigned pass = 0; pass < differences; pass++) {
        for (unsigned index = 1; index < count; index++) {
            samples[index] = (uint8_t)(samples[index] + samples[index - 1]);
        }
    }
    if (wave->predictor >= 5) {
        for (unsigned index = wave->period; index < count; index++) {
            samples[index] = (uint8_t)(samples[index] + samples[index - wave->period]);
        }
    }
    return true;
}
