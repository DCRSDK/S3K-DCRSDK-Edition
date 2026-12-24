#ifndef CHAOTIX_DC_SAMPLE_BANK_H
#define CHAOTIX_DC_SAMPLE_BANK_H
#include "sound.h"
#include <stdio.h>

enum {
    CHAOTIX_SAMPLE_AGES = 26,
    CHAOTIX_SAMPLE_RELEASES = 9,
    CHAOTIX_SAMPLE_LAYERS = 4
};

typedef struct {
    ChaotixFmInstrument instrument;
    uint8_t reserved[4];
    uint8_t octave;
    uint8_t key_group;
    uint8_t sample_shift;
    uint16_t root_frequency;
    uint16_t waves[CHAOTIX_SAMPLE_LAYERS];
    float gain_scale;
    float release_scale;
    uint16_t gains[CHAOTIX_SAMPLE_AGES][CHAOTIX_SAMPLE_LAYERS];
    uint16_t releases[CHAOTIX_SAMPLE_AGES][CHAOTIX_SAMPLE_RELEASES];
} ChaotixDcSamplePatch;

typedef struct {
    uint32_t offset;
    uint16_t length;
    uint16_t stored_bytes;
    uint8_t predictor;
    uint8_t layout;
    uint16_t period;
} ChaotixDcSampleWave;

typedef struct {
    ChaotixDcSamplePatch *patches;
    ChaotixDcSampleWave *waves;
    unsigned version;
    unsigned patch_count;
    unsigned wave_count;
    unsigned sample_bytes;
    /* Samples per nominal waveform period before the patch octave shift. */
    unsigned phase_period;
} ChaotixDcSampleBank;

/* Reads metadata sequentially, leaving the file positioned at its sample pool.
 * Version 3 holds losslessly compressed PCM8 loops in main RAM. */
bool chaotix_dc_sample_bank_read(ChaotixDcSampleBank *bank, FILE *file);
/* Decode one stored Yamaha ADPCM loop once at note setup. Playback uses
 * PCM16 so AICA's ADPCM octave restriction cannot change the note's pitch. */
void chaotix_dc_sample_decode(int16_t *output, const uint8_t *input, unsigned count);
/* Decode one independent version-3 loop into caller-owned PCM8 storage.
 * Explicit bounds also permit offline malformed-bank tests. */
bool chaotix_dc_sample_decode_pcm8(const ChaotixDcSampleWave *wave,
                                   const uint8_t *input,
                                   size_t input_bytes,
                                   int8_t *output,
                                   size_t output_bytes);
void chaotix_dc_sample_bank_destroy(ChaotixDcSampleBank *bank);
const ChaotixDcSamplePatch *chaotix_dc_sample_bank_find(const ChaotixDcSampleBank *bank,
                                                        const ChaotixFmInstrument *instrument,
                                                        unsigned octave,
                                                        unsigned key_group);
#endif
