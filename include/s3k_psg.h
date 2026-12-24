/*
 * s3k_psg.h - project-written SN76489-style PSG as integrated in the
 * Mega Drive VDP (clock 3,579,545 Hz). Written from documented behaviour.
 */
#ifndef S3K_PSG_H
#define S3K_PSG_H

#include <stdint.h>
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS */

#define S3K_PSG_CLOCK_NTSC 3579545u

typedef struct S3kPsg {
    uint16_t period[4];   /* tone 0-2: 10-bit periods; [3] = noise control (3 bits) */
    uint8_t atten[4];     /* 4-bit attenuation, 15 = off */
    uint16_t counter[4];
    uint8_t output[4];    /* current square/noise output bit */
    uint16_t lfsr;        /* noise shift register */
    uint8_t latch;        /* latched register 0-7 */
    uint32_t frac;        /* fractional tick accumulator */
    int32_t vol[16];      /* amplitude per attenuation step (generated at reset) */
#if S3K_TONGARA_EXTRAS
    uint8_t one_sided;   /* TONGARA-EXTRAS: FM MIX: each channel 0 or twice its level, as the chip's own output */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    uint64_t tick_mc;              /* TONGARA-EXTRAS: FM MIX: timed: the next tick's master clock */
    uint64_t queued_mc[64];        /* TONGARA-EXTRAS: FM MIX: timed: writes waiting for their tick */
    uint8_t queued_value[64], queued_from, queued_count;   /* TONGARA-EXTRAS: FM MIX */
#endif
} S3kPsg;

void s3k_psg_reset(S3kPsg *psg);
void s3k_psg_write(S3kPsg *psg, uint8_t value);
int32_t s3k_psg_sample(S3kPsg *psg, unsigned output_rate);
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX: the PSG on the master clock, as the chip: a tick every 240 master
 * clocks (16 Z80 cycles), counted from master clock 0. A write made at master clock 'mc' is
 * applied just before the first tick at or after it, as Genesis Plus GX applies it.
 * s3k_psg_sample_to runs every tick before 'until_mc' and gives their average level. */
void s3k_psg_write_at(S3kPsg *psg, uint8_t value, uint64_t mc);   /* TONGARA-EXTRAS: FM MIX */
int32_t s3k_psg_sample_to(S3kPsg *psg, uint64_t until_mc);         /* TONGARA-EXTRAS: FM MIX */
void s3k_psg_untimed(S3kPsg *psg);   /* TONGARA-EXTRAS: FM MIX: any waiting writes applied now */
#endif

#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: stems, for offline tools that record one channel at a time (the Dreamcast's
 * prerendered effects): bit i on lets channel i (0 to 2 the tones, 3 the noise) be heard; one
 * left out is held at attenuation 15, silent. All four are on unless a tool changes it; the game
 * never does. */
extern unsigned s3k_stem_psg_mask;
#endif

#endif
