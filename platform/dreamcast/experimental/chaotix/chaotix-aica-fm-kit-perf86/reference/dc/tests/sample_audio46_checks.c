/* Compare the runtime decoder with direct floating-generator exports, then
 * exercise malformed input under ASan/UBSan. No synthesis runs in playback. */
#include "sample_bank.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static uint32_t random_state = 17;

static uint32_t random_word(void)
{
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void reject_metadata(const char *path, long offset, unsigned width, uint32_t value)
{
    FILE *source = fopen(path, "rb");
    FILE *modified = tmpfile();
    assert(source && modified);
    int byte;
    while ((byte = fgetc(source)) != EOF) {
        assert(fputc(byte, modified) != EOF);
    }
    fclose(source);
    assert(fseek(modified, offset, SEEK_SET) == 0);
    for (unsigned index = 0; index < width; index++) {
        assert(fputc((value >> (index * 8)) & 255, modified) != EOF);
    }
    rewind(modified);
    ChaotixDcSampleBank invalid;
    assert(!chaotix_dc_sample_bank_read(&invalid, modified));
    assert(!invalid.patches && !invalid.waves);
    fclose(modified);
}

int main(int argc, char **argv)
{
    assert(argc == 1 || argc == 3 || argc == 5);
    const char *bank_path = argc >= 3 ? argv[1] : "dc/build/sample-audio46/chaotix-fm46.bank";
    const char *reference_path = argc >= 3 ? argv[2] : "dc/build/sample-audio46/reference-pcm8.bin";
    FILE *file = fopen(bank_path, "rb");
    ChaotixDcSampleBank bank;
    assert(file && chaotix_dc_sample_bank_read(&bank, file));
    assert(bank.version == 3 && bank.phase_period == 256);
    uint8_t *pool = malloc(bank.sample_bytes);
    assert(pool && fread(pool, 1, bank.sample_bytes, file) == bank.sample_bytes);
    assert(fgetc(file) == EOF);
    fclose(file);
    const char *path = bank_path;
    long first_wave = 32 + (long)bank.patch_count * sizeof(*bank.patches);
    reject_metadata(path, 8, 4, 4);
    reject_metadata(path, 24, 4, 2 * 1024 * 1024 + 1);
    reject_metadata(path, 28, 4, 128);
    reject_metadata(path, first_wave, 4, bank.sample_bytes);
    reject_metadata(path, first_wave + 4, 2, 63);
    reject_metadata(path, first_wave + 6, 2, 0);
    reject_metadata(path, first_wave + 8, 1, 7);
    reject_metadata(path, first_wave + 9, 1, 127);
    reject_metadata(path, first_wave + 10, 2, 0);
    FILE *reference = fopen(reference_path, "rb");
    uint32_t count;
    assert(reference && fread(&count, 4, 1, reference) == 1 && count == bank.wave_count);
    for (unsigned index = 0; index < count; index++) {
        const ChaotixDcSampleWave *wave = &bank.waves[index];
        uint16_t length;
        int8_t expected[1024];
        int8_t actual[1026];
        assert(fread(&length, 2, 1, reference) == 1 && length == wave->length);
        assert(fread(expected, 1, length, reference) == length);
        memset(actual, 0x5a, sizeof(actual));
        assert(chaotix_dc_sample_decode_pcm8(
            wave, pool + wave->offset, wave->stored_bytes, actual + 1, length));
        assert(memcmp(expected, actual + 1, length) == 0);
        assert(actual[0] == 0x5a && actual[length + 1] == 0x5a);
        assert(!chaotix_dc_sample_decode_pcm8(
            wave, pool + wave->offset, wave->stored_bytes - 1, actual + 1, length));
        assert(!chaotix_dc_sample_decode_pcm8(
            wave, pool + wave->offset, wave->stored_bytes, actual + 1, length - 1));
        ChaotixDcSampleWave damaged = *wave;
        damaged.stored_bytes--;
        assert(!chaotix_dc_sample_decode_pcm8(
            &damaged, pool + wave->offset, damaged.stored_bytes, actual + 1, length));
    }
    assert(fgetc(reference) == EOF);
    fclose(reference);
    for (unsigned trial = 0; trial < 20000; trial++) {
        ChaotixDcSampleWave wave = bank.waves[random_word() % count];
        uint8_t bytes[1024];
        int8_t output[1026];
        memset(output, 0x5a, sizeof(output));
        wave.stored_bytes = (uint16_t)(1 + random_word() % wave.length);
        for (unsigned index = 0; index < wave.stored_bytes; index++) {
            bytes[index] = (uint8_t)(random_word() >> 24);
        }
        (void)chaotix_dc_sample_decode_pcm8(
            &wave, bytes, wave.stored_bytes, output + 1, wave.length);
        assert(output[0] == 0x5a && output[wave.length + 1] == 0x5a);
    }
    FILE *old_file = fopen(argc == 5 ? argv[3] : "dc/chaotix-fm41.bank", "rb");
    ChaotixDcSampleBank old;
    assert(old_file && chaotix_dc_sample_bank_read(&old, old_file));
    fclose(old_file);
    assert(old.version == 2 && old.phase_period == bank.phase_period);
    assert(old.patch_count <= bank.patch_count);
    unsigned retained_patches = old.patch_count;
    for (unsigned index = 0; index < old.patch_count; index++) {
        assert(memcmp(&old.patches[index], &bank.patches[index], 56) == 0);
    }
    chaotix_dc_sample_bank_destroy(&old);
    old_file = fopen(argc == 5 ? argv[4] : "dc/chaotix-fm31.bank", "rb");
    assert(old_file && chaotix_dc_sample_bank_read(&old, old_file));
    fclose(old_file);
    assert(old.version == 1 && old.phase_period == 128);
    chaotix_dc_sample_bank_destroy(&old);
    printf("PASS: %u direct PCM8 loops byte-exact; truncation and capacity rejection; "
           "20000 malformed blocks; all %u zone identities unchanged; v1/v2 compatibility.\n",
           count,
           retained_patches);
    free(pool);
    chaotix_dc_sample_bank_destroy(&bank);
    return 0;
}
