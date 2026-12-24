/* Compare every generated PCM8 loop with its precompression companion using
 * the production loader and decoder. This is an offline tool, not game code. */
#include "sample_bank.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t read_unsigned(FILE *file, unsigned bytes)
{
    uint32_t value = 0;

    for (unsigned index = 0; index < bytes; index++) {
        int byte = fgetc(file);
        assert(byte != EOF);
        value |= (uint32_t)(uint8_t)byte << (8 * index);
    }

    return value;
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *bank_file = fopen(argv[1], "rb");
    FILE *reference_file = fopen(argv[2], "rb");
    assert(bank_file && reference_file);

    ChaotixDcSampleBank bank = {0};
    assert(chaotix_dc_sample_bank_read(&bank, bank_file));
    assert(bank.version == 3);
    uint8_t *pool = malloc(bank.sample_bytes);
    assert(pool);
    assert(fread(pool, 1, bank.sample_bytes, bank_file) == bank.sample_bytes);
    assert(fgetc(bank_file) == EOF);
    assert(fclose(bank_file) == 0);
    assert(read_unsigned(reference_file, 4) == bank.wave_count);

    for (unsigned index = 0; index < bank.wave_count; index++) {
        const ChaotixDcSampleWave *wave = &bank.waves[index];
        int8_t decoded[1024];
        int8_t expected[1024];
        unsigned length = read_unsigned(reference_file, 2);
        assert(length <= sizeof(expected));
        assert(length == wave->length);
        assert(fread(expected, 1, length, reference_file) == length);
        assert(wave->offset <= bank.sample_bytes);
        assert(wave->stored_bytes <= bank.sample_bytes - wave->offset);
        assert(chaotix_dc_sample_decode_pcm8(wave, pool + wave->offset, wave->stored_bytes,
                                           decoded, sizeof(decoded)));
        assert(memcmp(decoded, expected, length) == 0);
    }

    assert(fgetc(reference_file) == EOF);
    assert(fclose(reference_file) == 0);
    printf("PASS: %u patches; %u PCM8 loops match precompression bytes\n",
           bank.patch_count,
           bank.wave_count);
    free(pool);
    chaotix_dc_sample_bank_destroy(&bank);
    return 0;
}
