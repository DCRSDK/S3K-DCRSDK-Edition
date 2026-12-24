/*
 * s3k_ym2612_exact.h - TONGARA-EXTRAS: a Yamaha YM2612 (OPN2) that sounds as Genesis Plus GX's
 * does, sample for sample. From Blue Sphere 32Y (src/platform/ym2612.c), by the same author;
 * the YM2612 heard when the extras are on (src/ym2612.c runs it beside DCRSDK's own chip).
 * One call to s3k_ym_exact_clock() produces one native sample (master clock / 144,
 * about 53267 Hz on NTSC). The chip it matches is Genesis Plus GX's "discrete" one, which
 * the console's sound is measured against.
 */
#ifndef S3K_YM2612_EXACT_H
#define S3K_YM2612_EXACT_H

#include <stdint.h>

typedef struct {
    uint32_t phase;           /* phase counter (its bits 10 to 19 index the sine) */
    int32_t  inc;             /* phase step per sample; -1: to be worked out again */
    const int32_t *dt;        /* detune: the table for its DT */
    uint8_t  ks_shift;        /* key scale: the key code is shifted right this much (3 - KS) */
    uint8_t  ksr;             /* the key code, so shifted: added to the rates */
    uint32_t ar, d1r, d2r, rr; /* rates: 0, or 32 + twice the register's (rr: 34 + four times) */
    uint32_t mul;             /* multiple, doubled (0 counts as a half: 1) */
    uint8_t  state;           /* EG_OFF .. EG_ATTACK */
    uint32_t tl;              /* total level, << 3 */
    int32_t  volume;          /* envelope's attenuation, 0 to 0x3FF */
    uint32_t sl;              /* sustain level */
    uint32_t vol_out;         /* envelope's output (volume, or SSG-EG's inverted, + tl) */
    uint8_t  sh_ar, sel_ar, sh_d1r, sel_d1r, sh_d2r, sel_d2r, sh_rr, sel_rr;
    uint8_t  ssg, ssgn;       /* SSG-EG mode, and its inversion (4 or 0) */
    uint8_t  key;
    uint32_t am_mask;         /* LFO amplitude modulation on: all ones */
} S3kYmExactOp;

typedef struct {
    S3kYmExactOp op[4];       /* in the registers' order: S1, S3, S2, S4 */
    uint8_t  alg, fb;         /* algorithm; feedback as a shift (10 - FB: 10 is none) */
    int32_t  op1_out[2];      /* S1's last two outputs, for feedback */
    int32_t  mem_value;       /* the one-sample delayed modulation (MEM) */
    int32_t  pms;             /* PM depth * 32 */
    uint8_t  ams;             /* AM depth as a shift */
    uint32_t fc;              /* (fnum << block) >> 1 */
    uint8_t  kcode;
    uint32_t block_fnum;      /* block << 11 | fnum */
    uint8_t  l, r;            /* panning */
    int32_t  out;             /* the channel's output, 14-bit */
} S3kYmExactCh;

typedef struct {
    S3kYmExactCh ch[6];
    uint16_t address;         /* the address register (bit 8: the second part) */
    uint8_t  fn_h;            /* block/fnum high latch (A4-A6) */
    uint8_t  fn_h3;           /* channel 3 special mode's (AC-AE) */
    uint32_t fc3[3];          /* channel 3 special mode's frequencies: from A8, A9, AA */
    uint8_t  kcode3[3];
    uint32_t block_fnum3[3];
    uint8_t  key_csm;
    uint8_t  mode;            /* reg 27 */
    uint32_t lfo_timer, lfo_overflow;
    uint8_t  lfo_cnt;         /* 0..127 */
    uint32_t lfo_am, lfo_pm;
    uint8_t  dac_en;
    int32_t  dac_out;         /* the DAC's output, 14-bit */
    uint16_t timer_a, timer_a_cnt;
    uint8_t  timer_b, timer_b_cnt, timer_b_sub;
    uint8_t  status;
    uint32_t eg_timer;        /* counts samples, the envelope steps every 3 */
    uint8_t  active;
    uint8_t  freq_dirty;      /* TONGARA-EXTRAS: Dreamcast: a write marked a channel's phase steps to be worked out again */          /* TONGARA-EXTRAS: Dreamcast: the channels keyed on since they were last silent; the rest are not worked out */
    uint32_t eg_cnt;          /* envelope cycle counter (12 bits, 0 skipped) */
    int32_t  out_l, out_r;    /* last mixed output, 14-bit units (with the DAC's ladder effect) */
} S3kYmExact;

void    s3k_ym_exact_reset(S3kYmExact *ym);
void    s3k_ym_exact_write(S3kYmExact *ym, int port, uint8_t v);
uint8_t s3k_ym_exact_status(S3kYmExact *ym);
void    s3k_ym_exact_clock(S3kYmExact *ym);   /* one sample: updates out_l / out_r */
/* TONGARA-EXTRAS: Dreamcast: n samples with nothing written between them, as n calls of s3k_ym_exact_clock
 * (out_l[i], out_r[i]: its out_l, out_r after the i-th), worked out a channel at a time (much faster) */
void    s3k_ym_exact_run(S3kYmExact *ym, unsigned n, int32_t *out_l, int32_t *out_r);
void    s3k_ym_exact_silence(S3kYmExact *ym, int c);    /* TONGARA-EXTRAS: Dreamcast: channel c silent at once */
int     s3k_ym_exact_live(const S3kYmExact *ym, int c); /* TONGARA-EXTRAS: Dreamcast: whether it can still sound */
/* TONGARA-EXTRAS: Dreamcast: 'samples' samples of a chip with nothing that can sound, in one step: only
 * its envelope counter and its LFO go on (every operator is at full attenuation and keyed off, so each
 * comes back from its key-on, which starts its phase again). 0, and nothing done, if any part of it could
 * still sound or count (an operator not at rest, SSG-EG, timers, CSM, the DAC): run s3k_ym_exact_clock. */
int     s3k_ym_exact_idle(S3kYmExact *ym, uint32_t samples);
int     s3k_ym_exact_releasing(const S3kYmExact *ym, int c);   /* TONGARA-EXTRAS: Dreamcast: keyed off, releasing */

/* Stems, for offline tools that record one channel at a time (the Dreamcast's prerendered
 * effects): bit c on lets channel c (0 to 5, the DAC with 5) into the mix. A channel left out
 * still runs, it just isn't heard. All six are on unless a tool changes it; the game never does. */
extern unsigned s3k_stem_fm_mask;

#endif
