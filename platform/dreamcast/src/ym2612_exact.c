/*
 * ym2612_exact.c - TONGARA-EXTRAS: Yamaha YM2612 (OPN2) FM synthesis, from Blue Sphere 32Y
 * (src/platform/ym2612.c), by the same author.
 *
 * Adapted from Genesis Plus GX's core/sound/ym2612.c, itself from MAME's fm.c, and under
 * Genesis Plus GX's licence (src/ym2612_exact-LICENSE.txt): it may not be sold or used in a
 * commercial product, and its notice is kept:
 *   Copyright (C) 2001, 2002, 2003 Jarek Burczynski (MAME fm.c)
 *   Copyright (C) 1998 Tatsuyuki Satoh, MultiArcadeMachineEmulator development
 *   Copyright (c) 1998-2003 Charles MacDonald; Copyright (c) 2007-2026 Eke-Eke (Genesis Plus GX)
 *   Some portions copyright Nicola Salmoria and the MAME team
 *
 * It sounds as Genesis Plus GX's YM2612 does (its "discrete" chip, the one
 * the console sound is measured against), sample for sample:
 *   - operators: a log-sine table and a power table (13-bit, as the chip),
 *     each carrier's output cut to the 9-bit DAC's resolution before the
 *     channel adds them up, the channel clipped to 14 bits;
 *   - phase generator: (fnum << block) >> 1, plus detune (17 bits), times
 *     the multiple; LFO pitch modulation from the fnum's top 7 bits;
 *   - envelope generator: stepped every 3 samples by a 12-bit counter (which
 *     skips 0), the chip's increment patterns per rate, the attack blocked at
 *     rates 62 and 63 (the level jumps to the top on key on), SSG-EG;
 *     its output latched as it steps (and as TL, SSG-EG or key on change it);
 *   - LFO: amplitude (a triangle, 126 at rest) and pitch, its step every
 *     108, 77, 71, 67, 62, 44, 8 or 5 samples;
 *   - channel 3's special mode, CSM, the DAC (channel 6), timers A and B;
 *   - the output: the six channels added, each panned, with the discrete
 *     chip's DAC "ladder effect".
 * Registers are written through one address register, as on the chip.
 */
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS: Dreamcast: S3K_DC_MAIN_SOUND */
#if S3K_DC_MAIN_SOUND                                               /* TONGARA-EXTRAS: Dreamcast */
#include <string.h>
#include <math.h>
#ifdef DC_LATE_DEEP
#include <arch/timer.h>   /* TEST ONLY */
#endif
#include "s3k_ym2612_exact.h"
#if defined(_arch_dreamcast) && defined(DC_LAYOUT)   /* TONGARA-EXTRAS: Dreamcast: each in its place in layout.ld */
#define S3K_HOT
#define S3K_HOT_ENTRY __attribute__((noinline))
#elif defined(_arch_dreamcast)   /* TONGARA-EXTRAS: Dreamcast: the live sound's per-sample code, all in one block that fits the 8 KB code cache */
#define S3K_HOT __attribute__((section(".s3k_hot")))
#define S3K_HOT_ENTRY __attribute__((section(".s3k_hot"), noinline))   /* (kept whole: not merged into a caller elsewhere) */
#else
#define S3K_HOT
#define S3K_HOT_ENTRY
#endif

unsigned s3k_stem_fm_mask = 63u;   /* every channel heard (see s3k_ym2612_exact.h) */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

enum { EG_OFF, EG_RELEASE, EG_SUSTAIN, EG_DECAY, EG_ATTACK };
enum { S1, S3, S2, S4 };                    /* the operators' places in S3kYmExactCh.op (registers' order) */

#define MAX_ATT    0x3FF
#define TL_RES     256
#define TL_TAB_LEN (13 * 2 * TL_RES)
#define ENV_QUIET  (TL_TAB_LEN >> 3)
#define DT_MASK    0x1FFFF

#if S3K_DC_MAIN_SOUND
static int16_t tl_pow[TL_RES];      /* TONGARA-EXTRAS: Dreamcast: the power table's 256 values only; its shifted and negative
                                       copies are worked out as they are read (op_out), so 512 bytes in the 16 KB data cache, not 13 KB */
#else
static int16_t tl_tab[TL_TAB_LEN];   /* TONGARA-EXTRAS: Dreamcast: 16 bits (13-bit values), half the cache */          /* power: index 2n + sign, then the shifted copies */
#endif
#if S3K_DC_MAIN_SOUND && !defined(DC_CHIP_ASM) && (defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__))
#define DC_CHIP_ASM 1   /* TONGARA-EXTRAS: the fast loop's samples in SH4 assembly, the same sums (0: the C loop, run_channel_alg) */
#endif
#if S3K_DC_MAIN_SOUND && DC_CHIP_ASM
/* TONGARA-EXTRAS: tl_pow with its sign, for the assembly loop: entry p & 1023 is n or, for a negative one, ~n (n the
   value for (p >> 1) & 255). Its value shifted down by p >> 9, plus p & 1, is op_out's: ~n >> s + 1 is -(n >> s). */
static int16_t tl_sgn[1024];
#endif
static uint16_t sin_tab[1024];      /* TONGARA-EXTRAS: Dreamcast: 16 bits (values under 4,400) */              /* log-sine: 2 * attenuation + sign */
static int16_t lfo_pm_table[128 * 8 * 32];   /* TONGARA-EXTRAS: Dreamcast: 16 bits (values under 200) */  /* fnum's top 7 bits, depth, LFO step */
static int32_t dt_table[8][32];
static int tables_ready;

static const uint8_t dt_base[4][32] = {
    { 0 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8 },
    { 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16 },
    { 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22 },
};
static const uint8_t fk_table[16] = { 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3 };
static const uint32_t lfo_period[8] = { 108, 77, 71, 67, 62, 44, 8, 5 };
static const uint8_t lfo_ams_shift[4] = { 8, 3, 1, 0 };

/* sustain levels: 0 to 14 in 3 dB steps (32 attenuation steps), 15 at the bottom */
static const uint32_t sl_table[16] = {
    0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 992
};

/* the envelope's increments over its 8-step cycle, per pattern */
static const uint8_t eg_inc[19][8] = {
    {0,1,0,1,0,1,0,1}, {0,1,0,1,1,1,0,1}, {0,1,1,1,0,1,1,1}, {0,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1}, {1,1,1,2,1,1,1,2}, {1,2,1,2,1,2,1,2}, {1,2,2,2,1,2,2,2},
    {2,2,2,2,2,2,2,2}, {2,2,2,4,2,2,2,4}, {2,4,2,4,2,4,2,4}, {2,4,4,4,2,4,4,4},
    {4,4,4,4,4,4,4,4}, {4,4,4,8,4,4,4,8}, {4,8,4,8,4,8,4,8}, {4,8,8,8,4,8,8,8},
    {8,8,8,8,8,8,8,8}, {16,16,16,16,16,16,16,16}, {0,0,0,0,0,0,0,0},
};

/* a rate (0 to 127: 32 + twice the register's + the key scale, 0 for none)
   to its increment pattern and its counter shift */
static uint8_t rate_pattern(int rate)
{
    if (rate < 32 + 2) return 18;           /* none (rates 0 and 1 too) */
    if (rate < 32 + 48) return (uint8_t)((rate - 32) & 3);
    if (rate < 32 + 60) return (uint8_t)(4 + (rate - 32 - 48));
    return 16;
}
static uint8_t rate_shift(int rate)
{
    if (rate < 32) return 11;
    if (rate < 32 + 48) return (uint8_t)(11 - ((rate - 32) >> 2));
    return 0;
}

/* LFO pitch modulation: per fnum bit (4 to 10) and depth, the offset at each
   of the 8 steps of a quarter of the waveform */
static const uint8_t lfo_pm_output[7 * 8][8] = {
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,1,1,1,1},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,1,1,1,1}, {0,0,1,1,2,2,2,3},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,1}, {0,0,0,0,1,1,1,1}, {0,0,1,1,2,2,2,3}, {0,0,2,3,4,4,5,6},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,1,1}, {0,0,0,0,1,1,1,1},
    {0,0,0,1,1,1,1,2}, {0,0,1,1,2,2,2,3}, {0,0,2,3,4,4,5,6}, {0,0,4,6,8,8,0xa,0xc},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,1,1,1,1}, {0,0,0,1,1,1,2,2}, {0,0,1,1,2,2,3,3},
    {0,0,1,2,2,2,3,4}, {0,0,2,3,4,4,5,6}, {0,0,4,6,8,8,0xa,0xc}, {0,0,8,0xc,0x10,0x10,0x14,0x18},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,2,2,2,2}, {0,0,0,2,2,2,4,4}, {0,0,2,2,4,4,6,6},
    {0,0,2,4,4,4,6,8}, {0,0,4,6,8,8,0xa,0xc}, {0,0,8,0xc,0x10,0x10,0x14,0x18}, {0,0,0x10,0x18,0x20,0x20,0x28,0x30},
    {0,0,0,0,0,0,0,0}, {0,0,0,0,4,4,4,4}, {0,0,0,4,4,4,8,8}, {0,0,4,4,8,8,0xc,0xc},
    {0,0,4,8,8,8,0xc,0x10}, {0,0,8,0xc,0x10,0x10,0x14,0x18}, {0,0,0x10,0x18,0x20,0x20,0x28,0x30}, {0,0,0x20,0x30,0x40,0x40,0x50,0x60},
};

static void make_tables(void)
{
    for (int x = 0; x < TL_RES; x++) {
        int n = (int)floor((1 << 16) / pow(2, (x + 1) * (128.0 / 1024 / 4) / 8.0));
        n >>= 4;                                /* 12 bits */
        n = (n & 1) ? (n >> 1) + 1 : n >> 1;    /* rounded */
        n <<= 2;                                /* 13 bits, as the chip */
#if S3K_DC_MAIN_SOUND
        tl_pow[x] = (int16_t)n;                 /* TONGARA-EXTRAS: Dreamcast (see tl_pow) */
#if DC_CHIP_ASM
        tl_sgn[x * 2] = tl_sgn[x * 2 + 512] = (int16_t)n;                 /* TONGARA-EXTRAS (see tl_sgn) */
        tl_sgn[x * 2 + 1] = tl_sgn[x * 2 + 513] = (int16_t)~n;
#endif
#else
        tl_tab[x * 2] = (int16_t)n;
        tl_tab[x * 2 + 1] = (int16_t)-n;
        for (int i = 1; i < 13; i++) {
            tl_tab[x * 2 + i * 2 * TL_RES] = (int16_t)(n >> i);
            tl_tab[x * 2 + 1 + i * 2 * TL_RES] = (int16_t)-(n >> i);
        }
#endif
    }
    for (int i = 0; i < 1024; i++) {
        double m = sin(((i * 2) + 1) * M_PI / 1024);
        double o = 8 * log(1.0 / fabs(m)) / log(2);
        o = o / (128.0 / 1024 / 4);
        int n = (int)(2.0 * o);
        n = (n & 1) ? (n >> 1) + 1 : n >> 1;
        sin_tab[i] = (uint16_t)(n * 2 + (m >= 0.0 ? 0 : 1));
    }
    for (int depth = 0; depth < 8; depth++)
        for (int fnum = 0; fnum < 128; fnum++)
            for (int step = 0; step < 8; step++) {
                int value = 0;
                for (int bit = 0; bit < 7; bit++)
                    if (fnum & (1 << bit))
                        value += lfo_pm_output[bit * 8 + depth][step];
                int16_t *t = &lfo_pm_table[fnum * 32 * 8 + depth * 32];
                t[step] = (int16_t)value;
                t[(step ^ 7) + 8] = (int16_t)value;
                t[step + 16] = (int16_t)-value;
                t[(step ^ 7) + 24] = (int16_t)-value;
            }
    for (int d = 0; d < 4; d++)
        for (int i = 0; i < 32; i++) {
            dt_table[d][i] = dt_base[d][i];
            dt_table[d + 4][i] = -dt_base[d][i];
        }
    tables_ready = 1;
}

/* ---- the envelope ------------------------------------------------------------ */
S3K_HOT static void op_vol_out(S3kYmExactOp *op)
{
    if ((op->ssg & 8) && (op->ssgn ^ (op->ssg & 4)))
        op->vol_out = ((uint32_t)(0x200 - op->volume) & MAX_ATT) + op->tl;
    else
        op->vol_out = (uint32_t)op->volume + op->tl;
}

static void op_rates(S3kYmExactOp *op)
{
    if (op->ar + op->ksr < 32 + 62) {
        op->sh_ar = rate_shift((int)(op->ar + op->ksr));
        op->sel_ar = rate_pattern((int)(op->ar + op->ksr));
    } else {                                    /* (the attack is blocked) */
        op->sh_ar = 0;
        op->sel_ar = 18;
    }
    op->sh_d1r = rate_shift((int)(op->d1r + op->ksr)); op->sel_d1r = rate_pattern((int)(op->d1r + op->ksr));
    op->sh_d2r = rate_shift((int)(op->d2r + op->ksr)); op->sel_d2r = rate_pattern((int)(op->d2r + op->ksr));
    op->sh_rr = rate_shift((int)(op->rr + op->ksr));   op->sel_rr = rate_pattern((int)(op->rr + op->ksr));
}

S3K_HOT static void op_restart(S3kYmExactOp *op)                  /* key on, and SSG-EG's loops: attack, or straight to the top */
{
    if (op->ar + op->ksr < 32 + 62) {
        op->state = op->volume <= 0 ? (op->sl == 0 ? EG_SUSTAIN : EG_DECAY) : EG_ATTACK;
    } else {
        op->volume = 0;
        op->state = op->sl == 0 ? EG_SUSTAIN : EG_DECAY;
    }
}

static void key_on(S3kYmExact *ym, S3kYmExactOp *op, int csm)
{
    ym->active |= (uint8_t)(1u << (((const char *)op - (const char *)ym->ch) / (int)sizeof ym->ch[0]));   /* TONGARA-EXTRAS: Dreamcast */
    if (!op->key && !ym->key_csm) {
        op->phase = 0;
        op->ssgn = 0;
        op_restart(op);
        op_vol_out(op);
    }
    if (!csm) op->key = 1;
}

static void key_off(S3kYmExact *ym, S3kYmExactOp *op, int csm)
{
    if (csm ? !op->key : (op->key && !ym->key_csm)) {
        if (op->state > EG_RELEASE) {
            op->state = EG_RELEASE;
            if (op->ssg & 8) {
                if (op->ssgn ^ (op->ssg & 4))
                    op->volume = (0x200 - op->volume) & MAX_ATT;
                if (op->volume >= 0x200) {
                    op->volume = MAX_ATT;
                    op->state = EG_OFF;
                }
                op->vol_out = (uint32_t)op->volume + op->tl;
            }
        }
    }
    if (!csm) op->key = 0;
}

S3K_HOT static void ssg_step(S3kYmExactOp *op)                    /* every sample */
{
    if (!(op->ssg & 8) || op->volume < 0x200 || op->state <= EG_RELEASE)
        return;
    if (op->ssg & 1) {                              /* hold */
        if (op->ssg & 2) op->ssgn = 4;
        if (op->state != EG_ATTACK && !(op->ssgn ^ (op->ssg & 4)))
            op->volume = MAX_ATT;
    } else {                                        /* loop */
        if (op->ssg & 2) op->ssgn ^= 4;
        else op->phase = 0;
        if (op->state != EG_ATTACK) op_restart(op);
    }
    op_vol_out(op);
}

S3K_HOT static void eg_step(S3kYmExactOp *op, uint32_t cnt)       /* every third sample */
{
    switch (op->state) {
    case EG_ATTACK:
        if (!(cnt & ((1u << op->sh_ar) - 1))) {
            op->volume += (~op->volume * eg_inc[op->sel_ar][(cnt >> op->sh_ar) & 7]) >> 4;
            if (op->volume <= 0) {
                op->volume = 0;
                op->state = op->sl == 0 ? EG_SUSTAIN : EG_DECAY;
            }
            op_vol_out(op);
        }
        break;
    case EG_DECAY:
        if (!(cnt & ((1u << op->sh_d1r) - 1))) {
            int inc = eg_inc[op->sel_d1r][(cnt >> op->sh_d1r) & 7];
            if (op->ssg & 8) {
                if (op->volume < 0x200) {
                    op->volume += 4 * inc;
                    op_vol_out(op);
                }
            } else {
                op->volume += inc;
                op->vol_out = (uint32_t)op->volume + op->tl;
            }
            if (op->volume >= (int32_t)op->sl)
                op->state = EG_SUSTAIN;
        }
        break;
    case EG_SUSTAIN:
        if (!(cnt & ((1u << op->sh_d2r) - 1))) {
            int inc = eg_inc[op->sel_d2r][(cnt >> op->sh_d2r) & 7];
            if (op->ssg & 8) {
                if (op->volume < 0x200) {
                    op->volume += 4 * inc;
                    op_vol_out(op);
                }
            } else {
                op->volume += inc;
                if (op->volume >= MAX_ATT) op->volume = MAX_ATT;   /* (the state stays) */
                op->vol_out = (uint32_t)op->volume + op->tl;
            }
        }
        break;
    case EG_RELEASE:
        if (!(cnt & ((1u << op->sh_rr) - 1))) {
            int inc = eg_inc[op->sel_rr][(cnt >> op->sh_rr) & 7];
            if (op->ssg & 8) {
                if (op->volume < 0x200) op->volume += 4 * inc;
                if (op->volume >= 0x200) {
                    op->volume = MAX_ATT;
                    op->state = EG_OFF;
                }
            } else {
                op->volume += inc;
                if (op->volume >= MAX_ATT) {
                    op->volume = MAX_ATT;
                    op->state = EG_OFF;
                }
            }
            op->vol_out = (uint32_t)op->volume + op->tl;
        }
        break;
    }
}

/* ---- frequencies --------------------------------------------------------------- */
static void op_freq(S3kYmExactOp *op, uint32_t fc, uint8_t kc)
{
    fc = (fc + (uint32_t)op->dt[kc]) & DT_MASK;    /* (detune can overflow) */
    op->inc = (int32_t)((fc * op->mul) >> 1);
    kc = (uint8_t)(kc >> op->ks_shift);
    if (op->ksr != kc) {
        op->ksr = kc;
        op_rates(op);
    }
}

S3K_HOT static void refresh(S3kYmExact *ym)                  /* the phase steps, where a write changed them */
{
    if (!ym->freq_dirty) return;                     /* TONGARA-EXTRAS: Dreamcast: none marked since the last time */
    ym->freq_dirty = 0;
    for (int c = 0; c < 6; c++) {
        S3kYmExactCh *ch = &ym->ch[c];
        if (ch->op[S1].inc != -1) continue;
        if (c == 2 && (ym->mode & 0xC0)) {           /* channel 3's special mode */
            op_freq(&ch->op[S1], ym->fc3[1], ym->kcode3[1]);
            op_freq(&ch->op[S2], ym->fc3[2], ym->kcode3[2]);
            op_freq(&ch->op[S3], ym->fc3[0], ym->kcode3[0]);
            op_freq(&ch->op[S4], ch->fc, ch->kcode);
        } else {
            for (int o = 0; o < 4; o++) op_freq(&ch->op[o], ch->fc, ch->kcode);
        }
    }
}

S3K_HOT static uint32_t lfo_phase_step(const S3kYmExactOp *op, uint32_t pm, uint8_t kc, uint32_t block_fnum)
{
    int32_t offset = lfo_pm_table[((block_fnum & 0x7F0) << 4) + pm];
    if (!offset) return (uint32_t)op->inc;
    uint8_t block = (uint8_t)(block_fnum >> 11);
    uint32_t fc = ((block_fnum << 1) + (uint32_t)offset) & 0xFFF;
    fc = (((fc << block) >> 2) + (uint32_t)op->dt[kc]) & DT_MASK;
    return (fc * op->mul) >> 1;
}

/* ---- register writes ------------------------------------------------------------ */
static void write_mode(S3kYmExact *ym, int reg, uint8_t v)
{
    switch (reg) {
    case 0x22:                                      /* LFO */
        if (v & 8) {
            ym->lfo_overflow = lfo_period[v & 7];
        } else {
            ym->lfo_overflow = 0;
            ym->lfo_timer = 0;
            ym->lfo_cnt = 0;
            ym->lfo_pm = 0;
            ym->lfo_am = 126;
        }
        break;
    case 0x24: ym->timer_a = (uint16_t)((ym->timer_a & 3) | (v << 2)); break;
    case 0x25: ym->timer_a = (uint16_t)((ym->timer_a & 0x3FC) | (v & 3)); break;
    case 0x26: ym->timer_b = v; break;
    case 0x27:
        if ((ym->mode ^ v) & 0xC0) {
            ym->ch[2].op[S1].inc = -1; ym->freq_dirty = 1;
            if ((v & 0xC0) != 0x80 && ym->key_csm) {
                for (int o = 0; o < 4; o++) key_off(ym, &ym->ch[2].op[o], 1);
                ym->key_csm = 0;
            }
        }
        if ((v & 1) && !(ym->mode & 1)) ym->timer_a_cnt = ym->timer_a;
        if ((v & 2) && !(ym->mode & 2)) { ym->timer_b_cnt = ym->timer_b; ym->timer_b_sub = 0; }
        if (v & 0x10) ym->status &= ~1;
        if (v & 0x20) ym->status &= ~2;
        ym->mode = v;
        break;
    case 0x28: {                                    /* key on / off: bits 4 to 7 = S1, S2, S3, S4 */
        int c = v & 3;
        if (c == 3) break;
        if (v & 4) c += 3;
        static const int place[4] = { S1, S2, S3, S4 };
        for (int k = 0; k < 4; k++) {
            S3kYmExactOp *op = &ym->ch[c].op[place[k]];
            if (v & (0x10 << k)) key_on(ym, op, 0);
            else key_off(ym, op, 0);
        }
        break;
    }
    }
}

static void write_reg(S3kYmExact *ym, int reg, uint8_t v)
{
    int c = reg & 3;
    if (c == 3) return;
    if (reg >= 0x100) c += 3;
    S3kYmExactCh *ch = &ym->ch[c];
    S3kYmExactOp *op = &ch->op[(reg >> 2) & 3];
    switch (reg & 0xF0) {
    case 0x30:
        op->mul = (v & 15) ? (v & 15) * 2u : 1u;
        op->dt = dt_table[(v >> 4) & 7];
        ch->op[S1].inc = -1; ym->freq_dirty = 1;
        break;
    case 0x40:
        op->tl = (uint32_t)(v & 0x7F) << 3;
        if ((op->ssg & 8) && (op->ssgn ^ (op->ssg & 4)) && op->state > EG_RELEASE)
            op->vol_out = ((uint32_t)(0x200 - op->volume) & MAX_ATT) + op->tl;
        else
            op->vol_out = (uint32_t)op->volume + op->tl;
        break;
    case 0x50: {
        uint8_t old = op->ks_shift;
        op->ar = (v & 31) ? 32 + ((v & 31u) << 1) : 0;
        op->ks_shift = (uint8_t)(3 - (v >> 6));
        if (op->ks_shift != old) { ch->op[S1].inc = -1; ym->freq_dirty = 1; }
        op_rates(op);
        break;
    }
    case 0x60:
        op->d1r = (v & 31) ? 32 + ((v & 31u) << 1) : 0;
        op_rates(op);
        op->am_mask = (v & 0x80) ? ~0u : 0;
        break;
    case 0x70:
        op->d2r = (v & 31) ? 32 + ((v & 31u) << 1) : 0;
        op_rates(op);
        break;
    case 0x80:
        op->sl = sl_table[v >> 4];
        if (op->state == EG_DECAY && op->volume >= (int32_t)op->sl)
            op->state = EG_SUSTAIN;
        op->rr = 34 + ((v & 15u) << 2);
        op_rates(op);
        break;
    case 0x90:
        op->ssg = v & 15;
        if (op->state > EG_RELEASE) op_vol_out(op);
        break;
    case 0xA0:
        switch ((reg >> 2) & 3) {
        case 0: {                                   /* A0-A2: fnum low */
            uint32_t fn = ((uint32_t)(ym->fn_h & 7) << 8) + v;
            uint8_t block = ym->fn_h >> 3;
            ch->kcode = (uint8_t)((block << 2) | fk_table[fn >> 7]);
            ch->fc = (fn << block) >> 1;
            ch->block_fnum = ((uint32_t)block << 11) | fn;
            ch->op[S1].inc = -1; ym->freq_dirty = 1;
            break;
        }
        case 1: ym->fn_h = v & 0x3F; break;          /* A4-A6: block, fnum high */
        case 2:                                     /* A8-AA: channel 3's special mode */
            if (reg < 0x100) {
                uint32_t fn = ((uint32_t)(ym->fn_h3 & 7) << 8) + v;
                uint8_t block = ym->fn_h3 >> 3;
                ym->kcode3[c] = (uint8_t)((block << 2) | fk_table[fn >> 7]);
                ym->fc3[c] = (fn << block) >> 1;
                ym->block_fnum3[c] = ((uint32_t)block << 11) | fn;
                ym->ch[2].op[S1].inc = -1; ym->freq_dirty = 1;
            }
            break;
        case 3: if (reg < 0x100) ym->fn_h3 = v & 0x3F; break;
        }
        break;
    case 0xB0:
        switch ((reg >> 2) & 3) {
        case 0: ch->alg = v & 7; ch->fb = (uint8_t)(10 - ((v >> 3) & 7)); break;
        case 1:
            ch->pms = (v & 7) * 32;
            ch->ams = lfo_ams_shift[(v >> 4) & 3];
            ch->l = (v >> 7) & 1;
            ch->r = (v >> 6) & 1;
            break;
        }
        break;
    }
}

void s3k_ym_exact_write(S3kYmExact *ym, int port, uint8_t v)
{
    switch (port & 3) {
    case 0: ym->address = v; break;
    case 2: ym->address = (uint16_t)(v | 0x100); break;
    default: {                                      /* data: to the address last written, whichever port */
        int reg = ym->address;
        if ((reg & 0x1F0) == 0x20) {
            if (reg == 0x2A) ym->dac_out = ((int)v - 0x80) << 6;
            else if (reg == 0x2B) ym->dac_en = v >> 7;
            else write_mode(ym, reg, v);
        } else if (reg >= 0x30) {
            write_reg(ym, reg, v);
        }
        break;
    }
    }
}

void s3k_ym_exact_reset(S3kYmExact *ym)
{
    if (!tables_ready) make_tables();
    memset(ym, 0, sizeof *ym);
    ym->lfo_am = 126;
    for (int c = 0; c < 6; c++)
        for (int o = 0; o < 4; o++) {
            S3kYmExactOp *op = &ym->ch[c].op[o];
            op->inc = -1; ym->freq_dirty = 1;
            op->dt = dt_table[0];
            op->state = EG_OFF;
            op->volume = MAX_ATT;
            op->vol_out = MAX_ATT;
        }
    for (int reg = 0xB6; reg >= 0xB4; reg--) {
        write_reg(ym, reg, 0xC0);
        write_reg(ym, reg | 0x100, 0xC0);
    }
    for (int reg = 0xB2; reg >= 0x30; reg--) {
        write_reg(ym, reg, 0);
        write_reg(ym, reg | 0x100, 0);
    }
}

uint8_t s3k_ym_exact_status(S3kYmExact *ym) { return ym->status; }

/* ---- one sample --------------------------------------------------------------- */
/* An operator: its phase (plus modulation) into the log-sine, the envelope
   added, through the power table; a carrier's cut to the DAC's 9 bits. */
S3K_HOT static int32_t op_out(uint32_t phase, uint32_t env, int32_t mod, uint32_t mask)
{
    uint32_t p = (env << 3) + sin_tab[((phase >> 10) + (uint32_t)mod) & 1023];
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: Dreamcast: the table's entry p, worked out: 2n + sign, then 512 more for each halving */
    if (p >= TL_TAB_LEN) return 0;
    int32_t v = tl_pow[(p >> 1) & (TL_RES - 1)] >> (p >> 9);
    return (int32_t)((uint32_t)((p & 1) ? -v : v) & mask);
#else
    return p >= TL_TAB_LEN ? 0 : (int32_t)((uint32_t)tl_tab[p] & mask);
#endif
}

static void phases(S3kYmExact *ym, int c);

/* TONGARA-EXTRAS: Dreamcast: muted, a channel the port has given to a recording or the music
 * stream: nothing of it is heard, so the operators that go only to its output are not worked out.
 * What carries on is: S1 (its feedback) and the delayed modulation, so it comes back exactly. */
S3K_HOT static void channel(S3kYmExact *ym, int c, int muted)
{
    S3kYmExactCh *ch = &ym->ch[c];
    int32_t m2 = 0, c1 = 0, c2 = 0, mem = 0, carrier = 0;
    int32_t *con1, *con2, *con3, *memc;
    switch (ch->alg) {                               /* where each operator's output goes */
    case 0: con1 = &c1; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 1: con1 = &mem; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 2: con1 = &c2; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 3: con1 = &c1; con2 = &mem; con3 = &c2; memc = &c2; break;
    case 4: con1 = &c1; con2 = &carrier; con3 = &c2; memc = &mem; break;
    case 5: con1 = 0; con2 = &carrier; con3 = &carrier; memc = &m2; break;
    case 6: con1 = &c1; con2 = &carrier; con3 = &carrier; memc = &mem; break;
    default: con1 = &carrier; con2 = &carrier; con3 = &carrier; memc = &mem; break;
    }
    /* the carriers' outputs cut to the 9-bit DAC (the low 5 bits gone) */
    const uint32_t cut = ~31u, whole = ~0u;
    uint32_t mask1 = con1 == &carrier ? cut : whole;
    uint32_t mask3 = con3 == &carrier ? cut : whole;
    uint32_t mask2 = con2 == &carrier ? cut : whole;
    uint32_t am = ym->lfo_am >> ch->ams;
    *memc = ch->mem_value;                           /* the delayed modulation, back */

    int32_t out = 0;
    uint32_t env = ch->op[S1].vol_out + (am & ch->op[S1].am_mask);
    if (env < ENV_QUIET) {                           /* S1, with its feedback */
        int32_t fb = ch->fb < 10 ? (ch->op1_out[0] + ch->op1_out[1]) >> ch->fb : 0;
        out = op_out(ch->op[S1].phase, env, fb, mask1);
    }
    ch->op1_out[0] = ch->op1_out[1];
    ch->op1_out[1] = out;
    if (!con1) mem = c1 = c2 = out;
    else *con1 = out;
    if (muted) {                                     /* TONGARA-EXTRAS: Dreamcast: S3 and S4 reach only */
        if (con2 == &mem) {                          /* the output; S2 too unless it feeds the delay */
            env = ch->op[S2].vol_out + (am & ch->op[S2].am_mask);
            if (env < ENV_QUIET) mem += op_out(ch->op[S2].phase, env, c1 >> 1, mask2);
        }
        ch->mem_value = mem;
        ch->out = 0;
        phases(ym, c);
        return;
    }
    env = ch->op[S3].vol_out + (am & ch->op[S3].am_mask);
    if (env < ENV_QUIET) *con3 += op_out(ch->op[S3].phase, env, m2 >> 1, mask3);
    env = ch->op[S2].vol_out + (am & ch->op[S2].am_mask);
    if (env < ENV_QUIET) *con2 += op_out(ch->op[S2].phase, env, c1 >> 1, mask2);
    env = ch->op[S4].vol_out + (am & ch->op[S4].am_mask);
    if (env < ENV_QUIET) carrier += op_out(ch->op[S4].phase, env, c2 >> 1, cut);
    ch->mem_value = mem;
    ch->out = carrier;
    phases(ym, c);
}

/* the phases on, with the LFO's pitch modulation */
S3K_HOT static void phases(S3kYmExact *ym, int c)
{
    S3kYmExactCh *ch = &ym->ch[c];
    if (ch->pms) {
        uint32_t pm = (uint32_t)ch->pms + ym->lfo_pm;
        if (c == 2 && (ym->mode & 0xC0)) {
            ch->op[S1].phase += lfo_phase_step(&ch->op[S1], pm, ch->kcode, ym->block_fnum3[1]);
            ch->op[S2].phase += lfo_phase_step(&ch->op[S2], pm, ch->kcode, ym->block_fnum3[2]);
            ch->op[S3].phase += lfo_phase_step(&ch->op[S3], pm, ch->kcode, ym->block_fnum3[0]);
            ch->op[S4].phase += lfo_phase_step(&ch->op[S4], pm, ch->kcode, ch->block_fnum);
        } else {
            for (int o = 0; o < 4; o++)
                ch->op[o].phase += lfo_phase_step(&ch->op[o], pm, ch->kcode, ch->block_fnum);
        }
    } else {
        for (int o = 0; o < 4; o++) ch->op[o].phase += (uint32_t)ch->op[o].inc;
    }
}

int s3k_ym_exact_idle(S3kYmExact *ym, uint32_t samples)   /* TONGARA-EXTRAS: Dreamcast (see s3k_ym2612_exact.h) */
{
    if (ym->dac_en || (ym->mode & 3) || (ym->mode & 0xC0) == 0x80 || ym->key_csm) return 0;
    for (int c = 0; c < 6; c++)
        for (int o = 0; o < 4; o++) {
            const S3kYmExactOp *op = &ym->ch[c].op[o];
            if (op->key || op->ssg || op->state > EG_RELEASE || op->volume < MAX_ATT) return 0;
        }
    if (ym->lfo_overflow) {                          /* the LFO's steps, as the clock counts them */
        uint32_t t = ym->lfo_timer + samples, steps = t / ym->lfo_overflow;
        ym->lfo_timer = t % ym->lfo_overflow;
        if (steps) {
            ym->lfo_cnt = (uint8_t)((ym->lfo_cnt + steps) & 127);
            ym->lfo_am = ym->lfo_cnt < 64 ? (uint32_t)(ym->lfo_cnt ^ 63) << 1 : (uint32_t)(ym->lfo_cnt & 63) << 1;
            ym->lfo_pm = ym->lfo_cnt >> 2;
        }
    }
    uint32_t t = ym->eg_timer + samples, steps = t / 3;   /* the envelopes' counter: 1 to 4095, on every third */
    ym->eg_timer = t % 3;
    if (steps) ym->eg_cnt = ((ym->eg_cnt ? ym->eg_cnt : 4095u) - 1u + steps) % 4095u + 1u;   /* (0 only before the first) */
    for (int c = 0; c < 6; c++) ym->ch[c].out = 0;
    ym->out_l = ym->out_r = 6 * (4 << 5);            /* the mix of six silent channels: the ladder's steps */
    ym->key_csm = 0;
    return 1;
}

void s3k_ym_exact_clock(S3kYmExact *ym)
{
    refresh(ym);
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: Dreamcast: only the channels keyed on since they were last silent are worked out. One
       that cannot sound (every operator off, nothing in its feedback or delay) does nothing in any step here:
       its SSG-EG and envelope steps do nothing, its output is 0, and its phases matter again only from a
       key-on, which starts them from 0 (and marks it again). */
    const unsigned act = ym->active;
    for (int c = 0; c < 6; c++)
        if (act & (1u << c))
            for (int o = 0; o < 4; o++) ssg_step(&ym->ch[c].op[o]);
    for (int c = 0; c < 6; c++) {
        if (c == 5 && ym->dac_en) { ym->ch[5].out = ym->dac_out; continue; }
        if (!(act & (1u << c))) { if (c == 5) ym->ch[5].out = 0; continue; }   /* (the others' is 0 already: they are silent) */
        channel(ym, c, !((s3k_stem_fm_mask >> c) & 1u));
    }
#else
    for (int c = 0; c < 6; c++)
        for (int o = 0; o < 4; o++) ssg_step(&ym->ch[c].op[o]);
    for (int c = 0; c < 6; c++) {
        if (c == 5 && ym->dac_en) { ym->ch[5].out = ym->dac_out; continue; }
        channel(ym, c, !((s3k_stem_fm_mask >> c) & 1u));
    }
#endif

    /* the LFO */
    if (ym->lfo_overflow && ++ym->lfo_timer >= ym->lfo_overflow) {
        ym->lfo_timer = 0;
        ym->lfo_cnt = (uint8_t)((ym->lfo_cnt + 1) & 127);
        ym->lfo_am = ym->lfo_cnt < 64 ? (uint32_t)(ym->lfo_cnt ^ 63) << 1 : (uint32_t)(ym->lfo_cnt & 63) << 1;
        ym->lfo_pm = ym->lfo_cnt >> 2;
    }

    /* the envelopes: a step every 3 samples, the counter 12 bits, skipping 0 */
    if (++ym->eg_timer >= 3) {
        ym->eg_timer = 0;
        if (++ym->eg_cnt == 4096) ym->eg_cnt = 1;
        for (int c = 0; c < 6; c++)
#if S3K_DC_MAIN_SOUND
            if (act & (1u << c))                     /* TONGARA-EXTRAS: Dreamcast (an off operator's step does nothing) */
#endif
            for (int o = 0; o < 4; o++) eg_step(&ym->ch[c].op[o], ym->eg_cnt);
#if S3K_DC_MAIN_SOUND
        for (int c = 0; c < 6; c++)                  /* TONGARA-EXTRAS: Dreamcast: a channel gone silent is left out from now */
            if ((act & (1u << c)) && !s3k_ym_exact_live(ym, c)) ym->active &= (uint8_t)~(1u << c);   /* (checked with the envelopes: worked out a sample or two more, a silent one gives the same) */
#endif
    }

    /* the mix: each channel clipped to 14 bits, panned, and the discrete
       chip's DAC "ladder effect": a non-negative output +4 steps of 9 bits,
       a negative one -3 (-4 on a side it is muted on) */
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: Dreamcast: a channel not worked out is silent: 0, which adds the ladder's 4 steps to
       each side; only the others are visited */
    const unsigned mixed = act | (ym->dac_en ? 32u : 0u);
    int32_t l = 0, r = 0;
    for (int c = 0; c < 6; c++) if (!(mixed & (1u << c))) { l += 4 << 5; r += 4 << 5; }
    for (int c = 0; c < 6; c++) {
        if (!(mixed & (1u << c))) continue;
#else
    int32_t l = 0, r = 0;
    for (int c = 0; c < 6; c++) {
#endif
        int32_t v = (s3k_stem_fm_mask >> c) & 1u ? ym->ch[c].out : 0;   /* a stem: one left out is a silent channel */
        if (v > 8191) v = 8191;
        else if (v < -8192) v = -8192;
        if (ym->ch[c].l) l += v;
        if (ym->ch[c].r) r += v;
        if (v < 0) {
            l -= (4 - ym->ch[c].l) << 5;
            r -= (4 - ym->ch[c].r) << 5;
        } else {
            l += 4 << 5;
            r += 4 << 5;
        }
    }
    ym->out_l = l;
    ym->out_r = r;

    /* the timers (timer A, in CSM mode, keys channel 3 on as it overflows) */
    ym->key_csm <<= 1;
    if (ym->mode & 1) {
        if (++ym->timer_a_cnt >= 1024) {
            ym->timer_a_cnt = ym->timer_a;
            if (ym->mode & 4) ym->status |= 1;
            if ((ym->mode & 0xC0) == 0x80) {
                for (int o = 0; o < 4; o++) key_on(ym, &ym->ch[2].op[o], 1);
                ym->key_csm = 1;
            }
        }
    }
    if (ym->key_csm & 2) {
        for (int o = 0; o < 4; o++) key_off(ym, &ym->ch[2].op[o], 1);
        ym->key_csm = 0;
    }
    if (ym->mode & 2) {
        if (++ym->timer_b_sub >= 16) {
            ym->timer_b_sub = 0;
            if (++ym->timer_b_cnt == 0) {
                ym->timer_b_cnt = ym->timer_b;
                if (ym->mode & 8) ym->status |= 2;
            }
        }
    }
}

#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: Dreamcast: n samples, exactly as n calls of s3k_ym_exact_clock give them (out_l[i] and
 * out_r[i] its out_l and out_r after the i-th), with nothing written between them (the caller ends a block
 * at a write). Worked out a channel at a time: the LFO's and the envelopes' steps for the block first, then
 * each channel through the block, its sums added to the mix. A channel is the same whichever order the
 * channels go in: each one's samples depend only on itself, the LFO and the envelopes' counter. Channels
 * that cannot sound cost a sum each, not a pass over all six every sample. */
#define RUN_BLOCK 64
/* TONGARA-EXTRAS: Dreamcast: one channel through a block, as run_block's loop has it, for the usual case: heard,
 * no SSG-EG on any operator (ssg_step then does nothing) and no pitch LFO (the phases go on by their steps). Its
 * phases, envelope outputs, feedback and delay are kept in the loop, and written back for the envelopes' steps
 * (every third sample) and at the end: channel()'s sums, in its order. */
#ifndef DC_CHIP_BY_ALG
#define DC_CHIP_BY_ALG 1   /* TONGARA-EXTRAS: the fast loop written out for each algorithm: 17% fewer SH4 instructions, the same output (0: one loop, the routing by pointers) */
#endif
#if DC_CHIP_BY_ALG
/* TONGARA-EXTRAS: Dreamcast: run_channel_fast's loop for one algorithm, its routing fixed (alg a constant in each
 * copy), so the operators' outputs stay in registers, not memory reached by pointers. channel()'s sums, in its
 * order: the delayed modulation back, S1 (with its feedback) set into its place, S3, S2 and S4 added into theirs. */
S3K_HOT static inline __attribute__((always_inline)) void run_channel_alg(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s,
                                                                         const uint16_t *eg_s, int32_t *out_l, int32_t *out_r,
                                                                         const int alg)
{
    S3kYmExactCh *ch = &ym->ch[c];
    const uint32_t cut = ~31u, whole = ~0u;
    const uint32_t mask1 = alg == 7 ? cut : whole, mask3 = alg >= 5 ? cut : whole, mask2 = alg >= 4 ? cut : whole;
    const uint32_t ams = ch->ams, fb = ch->fb;
    const int pl = ch->l, pr = ch->r;
    uint32_t ph0 = ch->op[S1].phase, ph1 = ch->op[S3].phase, ph2 = ch->op[S2].phase, ph3 = ch->op[S4].phase;
    const uint32_t in0 = (uint32_t)ch->op[S1].inc, in1 = (uint32_t)ch->op[S3].inc, in2 = (uint32_t)ch->op[S2].inc, in3 = (uint32_t)ch->op[S4].inc;
    const uint32_t ak0 = ch->op[S1].am_mask, ak1 = ch->op[S3].am_mask, ak2 = ch->op[S2].am_mask, ak3 = ch->op[S4].am_mask;
    uint32_t vo0 = ch->op[S1].vol_out, vo1 = ch->op[S3].vol_out, vo2 = ch->op[S2].vol_out, vo3 = ch->op[S4].vol_out;
    int32_t h0 = ch->op1_out[0], h1 = ch->op1_out[1], memv = ch->mem_value, out = ch->out;
    unsigned i = 0;
    while (i < n) {
        int32_t m2 = 0, c1 = 0, c2 = 0, mem = 0, carrier = 0;
        const uint32_t am = am_s[i] >> ams;
        if (alg == 3) c2 = memv;                     /* the delayed modulation, back (memc) */
        else if (alg == 4 || alg >= 6) mem = memv;
        else m2 = memv;
        int32_t o1 = 0;
        uint32_t env = vo0 + (am & ak0);
        if (env < ENV_QUIET)                         /* S1, with its feedback */
            o1 = op_out(ph0, env, fb < 10 ? (h0 + h1) >> fb : 0, mask1);
        h0 = h1;
        h1 = o1;
        if (alg == 5) mem = c1 = c2 = o1;            /* (con1: S1's place) */
        else if (alg == 1) mem = o1;
        else if (alg == 2) c2 = o1;
        else if (alg == 7) carrier = o1;
        else c1 = o1;
        env = vo1 + (am & ak1);                      /* S3, into con3 */
        if (env < ENV_QUIET) {
            const int32_t v = op_out(ph1, env, m2 >> 1, mask3);
            if (alg >= 5) carrier += v; else c2 += v;
        }
        env = vo2 + (am & ak2);                      /* S2, into con2 */
        if (env < ENV_QUIET) {
            const int32_t v = op_out(ph2, env, c1 >> 1, mask2);
            if (alg >= 4) carrier += v; else mem += v;
        }
        env = vo3 + (am & ak3);                      /* S4, the carrier */
        if (env < ENV_QUIET) carrier += op_out(ph3, env, c2 >> 1, cut);
        memv = mem;
        out = carrier;
        ph0 += in0; ph1 += in1; ph2 += in2; ph3 += in3;
        int gone = 0;
        if (eg_s[i]) {                               /* the envelopes' step: on the operators themselves */
            ch->op1_out[0] = h0; ch->op1_out[1] = h1; ch->mem_value = memv; ch->out = out;
            for (int o = 0; o < 4; o++) eg_step(&ch->op[o], eg_s[i]);
            vo0 = ch->op[S1].vol_out; vo1 = ch->op[S3].vol_out; vo2 = ch->op[S2].vol_out; vo3 = ch->op[S4].vol_out;
            gone = !s3k_ym_exact_live(ym, c);
        }
        int32_t v = out;                             /* the clock's mix, for this channel */
        if (v > 8191) v = 8191;
        else if (v < -8192) v = -8192;
        if (pl) out_l[i] += v;
        if (pr) out_r[i] += v;
        if (v < 0) {
            out_l[i] -= (4 - pl) << 5;
            out_r[i] -= (4 - pr) << 5;
        } else {
            out_l[i] += 4 << 5;
            out_r[i] += 4 << 5;
        }
        i++;
        if (gone) {                                  /* silent from here: left out, the ladder's steps only */
            ym->active &= (uint8_t)~(1u << c);
            for (; i < n; i++) {
                out_l[i] += 4 << 5;
                out_r[i] += 4 << 5;
            }
        }
    }
    ch->op[S1].phase = ph0; ch->op[S3].phase = ph1; ch->op[S2].phase = ph2; ch->op[S4].phase = ph3;
    ch->op1_out[0] = h0; ch->op1_out[1] = h1; ch->mem_value = memv; ch->out = out;
}
/* each algorithm's loop a function of its own, not in run_block: its few locals then sit near the stack pointer, where
   the SH4 reaches each in one instruction (run_block's arrays put them out of that reach) */
#if DC_CHIP_ASM
/* TONGARA-EXTRAS: Dreamcast: run_channel_alg's sample, written for the SH4 by hand. The compiler's version spends most
   of its time moving its many values to and from the stack; here they sit in one block (k below) reached in one
   instruction each. Every sum is run_channel_alg's:
   - op_out as it stands, but with no test for a quiet envelope: its attenuation is held at ENV_QUIET at most, and an
     operator at ENV_QUIET or more gives 0 either way (its p is TL_TAB_LEN or more, so tl_pow >> (p >> 9) is 0: the
     table's values are under 2^13 and p >> 9 is then 13 to 21);
   - the routing, the masks and the mix as run_channel_alg has them for each algorithm.
   The C side splits the samples into runs with the same AM and no envelope step but the last, and does the
   envelopes between runs, as run_channel_alg does. */
enum { K_PH = 0, K_IN = 16, K_E8 = 32, K_H0 = 48, K_H1 = 52, K_MEM = 56, K_OUT = 60,    /* k[], from r4 */
       T_POS = 0, T_NEG = 8, T_ML = 16, T_MR = 20, T_FB = 24, T_HI = 28, T_LO = 32,      /* from r14 = k + 64 bytes */
       T_SIN = 36, T_POW = 40, T_IDX = 44, T_FBM = 48 };
#define YS_(x) #x
#define YS(x) YS_(x)
#ifndef DC_OP_PAIRED
#define DC_OP_PAIRED 1   /* TONGARA-EXTRAS: the operator's sums ordered so the SH4 runs them in pairs and waits less on loads */
#endif
#if DC_OP_PAIRED
/* one operator: k's operator o, its modulation in r3; its output to r2 (r0, r1 used). The sums of the version below, in
   another order: the attenuation loaded while the step's load lands, and p's sign bit taken by the shift (shlr's T,
   which shlr8, neg and shad leave alone) */
#define YOP(o, CUT)                                                                                         \
    "mov.l @(" YS(o) "*4,r4),r0\n\t" "mov.l @(16+" YS(o) "*4,r4),r1\n\t" "mov.l @(32+" YS(o) "*4,r4),r2\n\t" \
    "add r0,r1\n\t" "shlr8 r0\n\t" "mov.l r1,@(" YS(o) "*4,r4)\n\t"   /* phase stepped on */              \
    "shlr2 r0\n\t" "add r3,r0\n\t" "shll r0\n\t" "and r12,r0\n\t"                                       \
    "mov.w @(r0,r10),r1\n\t"                                           /* sin_tab */                       \
    "add r2,r1\n\t"                                                    /* p */                             \
    "mov r1,r0\n\t" "shll r0\n\t" "and r12,r0\n\t"                                                       \
    "shlr r1\n\t" "mov.w @(r0,r11),r2\n\t"                             /* T = p & 1; tl_sgn */             \
    "shlr8 r1\n\t" "neg r1,r1\n\t" "shad r1,r2\n\t" "movt r0\n\t" "add r0,r2\n\t"                        \
    CUT
#else
/* one operator: k's operator o, its modulation in r3; its output to r2 (r0, r1 used) */
#define YOP(o, CUT)                                                                                         \
    "mov.l @(" YS(o) "*4,r4),r0\n\t" "mov.l @(16+" YS(o) "*4,r4),r1\n\t" "add r0,r1\n\t"               \
    "mov.l r1,@(" YS(o) "*4,r4)\n\t"                                   /* phase stepped on */              \
    "shlr8 r0\n\t" "shlr2 r0\n\t" "add r3,r0\n\t" "shll r0\n\t" "and r12,r0\n\t"                          \
    "mov.w @(r0,r10),r1\n\t"                                           /* sin_tab */                       \
    "mov.l @(32+" YS(o) "*4,r4),r0\n\t" "add r0,r1\n\t"               /* p */                             \
    "mov r1,r0\n\t" "shll r0\n\t" "and r12,r0\n\t" "mov.w @(r0,r11),r2\n\t"   /* tl_sgn */            \
    "mov r1,r0\n\t" "shlr8 r0\n\t" "shlr r0\n\t" "neg r0,r0\n\t" "shad r0,r2\n\t"                        \
    "mov r1,r0\n\t" "and #1,r0\n\t" "add r0,r2\n\t"                                                        \
    CUT
#endif
#define YCUT "mov #-32,r0\n\t" "and r0,r2\n\t"
#define YWHOLE ""
#define YMOD(r) "mov " r ",r3\n\t" "shar r3\n\t"
#define YMOD0 "mov #0,r3\n\t"
/* S1's feedback into r3, and h0, h1 moved on once its output is in r2 */
#define YFB "mov.l @(48,r4),r3\n\t" "mov.l @(52,r4),r0\n\t" "add r0,r3\n\t" "mov.l @(24,r14),r0\n\t" "shad r0,r3\n\t" \
            "mov.l @(48,r14),r0\n\t" "and r0,r3\n\t"
#define YHIST "mov.l @(52,r4),r0\n\t" "mov.l r0,@(48,r4)\n\t" "mov.l r2,@(52,r4)\n\t"
/* the end of a sample: the channel's output (r13) kept, clamped, mixed into out_l (r6) and out_r (r7) */
#define YMIX                                                                                                \
    "mov.l r13,@(60,r4)\n\t" "mov r13,r3\n\t"                                                              \
    "mov.l @(28,r14),r0\n\t" "cmp/gt r0,r3\n\t" "bf 2f\n\t" "mov r0,r3\n"                                  \
    "2:\n\t" "mov.l @(32,r14),r0\n\t" "cmp/ge r0,r3\n\t" "bt 3f\n\t" "mov r0,r3\n"                         \
    "3:\n\t" "mov r3,r0\n\t" "shll r0\n\t" "movt r0\n\t" "shll2 r0\n\t" "shll r0\n\t"                     \
    "mov.l @(r0,r14),r1\n\t" "add #4,r0\n\t" "mov.l @(r0,r14),r2\n\t"                                      \
    "mov.l @(16,r14),r0\n\t" "and r3,r0\n\t" "add r0,r1\n\t"                                               \
    "mov.l @(20,r14),r0\n\t" "and r3,r0\n\t" "add r0,r2\n\t"                                               \
    "mov.l @r6,r0\n\t" "add r1,r0\n\t" "mov.l r0,@r6\n\t" "add #4,r6\n\t"                                 \
    "mov.l @r7,r0\n\t" "add r2,r0\n\t" "mov.l r0,@r7\n\t" "add #4,r7\n\t"
#define YFUNC(name, BODY)                                                                                   \
    __asm__(".pushsection .text." name ",\"ax\"\n\t.align 2\n\t.global " name "\n" name ":\n\t"                                         \
            "mov.l r8,@-r15\n\t" "mov.l r9,@-r15\n\t" "mov.l r10,@-r15\n\t" "mov.l r11,@-r15\n\t"             \
            "mov.l r12,@-r15\n\t" "mov.l r13,@-r15\n\t" "mov.l r14,@-r15\n\t"                                 \
            "mov r4,r14\n\t" "add #64,r14\n\t"                                                             \
            "mov.l @(36,r14),r10\n\t" "mov.l @(40,r14),r11\n\t" "mov.l @(44,r14),r12\n"                       \
            "1:\n\t" BODY YMIX                                                                             \
            "dt r5\n\t" "bt 9f\n\t" "bra 1b\n\t" "nop\n"                                                   \
            "9:\n\t" "mov.l @r15+,r14\n\t" "mov.l @r15+,r13\n\t" "mov.l @r15+,r12\n\t" "mov.l @r15+,r11\n\t" \
            "mov.l @r15+,r10\n\t" "mov.l @r15+,r9\n\t" "rts\n\t" "mov.l @r15+,r8\n\t" ".popsection\n");
/* each algorithm: A = r8, B = r9, C = r13 (the carrier at the end), as run_channel_alg's m2, c1, c2, mem, carrier */
YFUNC("s3k_ym_kern0",   /* m2 = memv; c1 = S1; c2 = S3(m2); mem = S2(c1); carrier = S4(c2) */
      "mov.l @(56,r4),r8\n\t" YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD("r8") YOP(1, YWHOLE) "mov r2,r8\n\t" YMOD("r9") YOP(2, YWHOLE) "mov r2,r9\n\t"
      YMOD("r8") YOP(3, YCUT) "mov r2,r13\n\t" "mov.l r9,@(56,r4)\n\t")
YFUNC("s3k_ym_kern1",   /* m2 = memv; mem = S1; c2 = S3(m2); mem += S2(0); carrier = S4(c2) */
      "mov.l @(56,r4),r8\n\t" YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD("r8") YOP(1, YWHOLE) "mov r2,r8\n\t" YMOD0 YOP(2, YWHOLE) "add r2,r9\n\t"
      YMOD("r8") YOP(3, YCUT) "mov r2,r13\n\t" "mov.l r9,@(56,r4)\n\t")
YFUNC("s3k_ym_kern2",   /* m2 = memv; c2 = S1; c2 += S3(m2); mem = S2(0); carrier = S4(c2) */
      "mov.l @(56,r4),r8\n\t" YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD("r8") YOP(1, YWHOLE) "add r2,r9\n\t" YMOD0 YOP(2, YWHOLE) "mov r2,r8\n\t"
      YMOD("r9") YOP(3, YCUT) "mov r2,r13\n\t" "mov.l r8,@(56,r4)\n\t")
YFUNC("s3k_ym_kern3",   /* c2 = memv; c1 = S1; c2 += S3(0); mem = S2(c1); carrier = S4(c2) */
      "mov.l @(56,r4),r8\n\t" YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD0 YOP(1, YWHOLE) "add r2,r8\n\t" YMOD("r9") YOP(2, YWHOLE) "mov r2,r9\n\t"
      YMOD("r8") YOP(3, YCUT) "mov r2,r13\n\t" "mov.l r9,@(56,r4)\n\t")
YFUNC("s3k_ym_kern4",   /* mem = memv (kept); c1 = S1; c2 = S3(0); carrier = S2(c1) + S4(c2) */
      YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD0 YOP(1, YWHOLE) "mov r2,r8\n\t" YMOD("r9") YOP(2, YCUT) "mov r2,r13\n\t"
      YMOD("r8") YOP(3, YCUT) "add r2,r13\n\t")
YFUNC("s3k_ym_kern5",   /* m2 = memv; mem = c1 = c2 = S1; carrier = S3(m2) + S2(c1) + S4(c2) */
      "mov.l @(56,r4),r8\n\t" YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t" "mov.l r9,@(56,r4)\n\t"
      YMOD("r8") YOP(1, YCUT) "mov r2,r13\n\t" YMOD("r9") YOP(2, YCUT) "add r2,r13\n\t"
      YMOD("r9") YOP(3, YCUT) "add r2,r13\n\t")
YFUNC("s3k_ym_kern6",   /* mem = memv (kept); c1 = S1; carrier = S3(0) + S2(c1) + S4(0) */
      YFB YOP(0, YWHOLE) YHIST "mov r2,r9\n\t"
      YMOD0 YOP(1, YCUT) "mov r2,r13\n\t" YMOD("r9") YOP(2, YCUT) "add r2,r13\n\t"
      YMOD0 YOP(3, YCUT) "add r2,r13\n\t")
YFUNC("s3k_ym_kern7",   /* mem = memv (kept); carrier = S1 + S3(0) + S2(0) + S4(0) */
      YFB YOP(0, YCUT) YHIST "mov r2,r13\n\t"
      YMOD0 YOP(1, YCUT) "add r2,r13\n\t" YMOD0 YOP(2, YCUT) "add r2,r13\n\t"
      YMOD0 YOP(3, YCUT) "add r2,r13\n\t")
typedef void YmKern(int32_t *k, unsigned cnt, int32_t *out_l, int32_t *out_r);
extern YmKern s3k_ym_kern0 __asm__("s3k_ym_kern0"), s3k_ym_kern1 __asm__("s3k_ym_kern1"), s3k_ym_kern2 __asm__("s3k_ym_kern2"),
    s3k_ym_kern3 __asm__("s3k_ym_kern3"), s3k_ym_kern4 __asm__("s3k_ym_kern4"), s3k_ym_kern5 __asm__("s3k_ym_kern5"),
    s3k_ym_kern6 __asm__("s3k_ym_kern6"), s3k_ym_kern7 __asm__("s3k_ym_kern7");
static inline __attribute__((always_inline)) int32_t kern_env1(const S3kYmExactOp *op, uint32_t am)
{
    const uint32_t e = op->vol_out + (am & op->am_mask);
    return (int32_t)((e < ENV_QUIET ? e : ENV_QUIET) << 3);
}
static inline __attribute__((always_inline)) void kern_env(int32_t *k, const S3kYmExactCh *ch, uint32_t am)   /* each operator's attenuation, at most ENV_QUIET, x 8 */
{
    k[8] = kern_env1(&ch->op[S1], am); k[9] = kern_env1(&ch->op[S3], am);
    k[10] = kern_env1(&ch->op[S2], am); k[11] = kern_env1(&ch->op[S4], am);
}
/* TONGARA-EXTRAS: whether eg_step on this count changes anything: an operator whose rate's mask matches (eg_step does
   nothing to the others, and nothing to one that is off), or all four off (the silence test below can pass then) */
static inline __attribute__((always_inline)) int eg_acts(const S3kYmExactOp *op, uint32_t cnt)
{
    switch (op->state) {
    case EG_ATTACK: return !(cnt & ((1u << op->sh_ar) - 1));
    case EG_DECAY: return !(cnt & ((1u << op->sh_d1r) - 1));
    case EG_SUSTAIN: return !(cnt & ((1u << op->sh_d2r) - 1));
    case EG_RELEASE: return !(cnt & ((1u << op->sh_rr) - 1));
    default: return 0;
    }
}
static inline __attribute__((always_inline)) int eg_due(const S3kYmExactCh *ch, uint32_t cnt)
{
    return eg_acts(&ch->op[0], cnt) || eg_acts(&ch->op[1], cnt) || eg_acts(&ch->op[2], cnt) || eg_acts(&ch->op[3], cnt)
           || (ch->op[0].state == EG_OFF && ch->op[1].state == EG_OFF && ch->op[2].state == EG_OFF && ch->op[3].state == EG_OFF);
}
#ifndef DC_EG_MASK
#define DC_EG_MASK 1   /* TONGARA-EXTRAS: one test for the four envelopes (0: eg_due) */
#endif
#if DC_EG_MASK
/* TONGARA-EXTRAS: eg_due for every count at once. An operator acts when the count has none of its rate's low bits, and
   those bits are 0 to n for some n, so one acts exactly when the count has none of the shortest's; all four off: always
   (0). It holds until a step changes a state (a write starts a new run). An envelope that is off never acts (a step's
   count is never 0). */
static inline __attribute__((always_inline)) uint32_t eg_mask1(const S3kYmExactOp *op)
{
    switch (op->state) {
    case EG_ATTACK: return (1u << op->sh_ar) - 1;
    case EG_DECAY: return (1u << op->sh_d1r) - 1;
    case EG_SUSTAIN: return (1u << op->sh_d2r) - 1;
    case EG_RELEASE: return (1u << op->sh_rr) - 1;
    default: return 0xffffffffu;
    }
}
static inline __attribute__((always_inline)) uint32_t eg_mask(const S3kYmExactCh *ch)
{
    const uint32_t m = eg_mask1(&ch->op[0]) & eg_mask1(&ch->op[1]) & eg_mask1(&ch->op[2]) & eg_mask1(&ch->op[3]);
    return m == 0xffffffffu ? 0u : m;
}
#ifndef DC_EG_INLINE
#define DC_EG_INLINE 1   /* TONGARA-EXTRAS: run_channel_asm's envelope steps in place (0: eg_step for each) */
#endif
#ifndef DC_SSG_FAST
#define DC_SSG_FAST (DC_EG_MASK && DC_EG_INLINE)   /* TONGARA-EXTRAS: channels with SSG-EG in runs too (0: a sample at a time) */
#endif
#if DC_EG_INLINE
/* TONGARA-EXTRAS: what an operator's envelope steps by in the state it is in: taken again only when that changes */
typedef struct { uint32_t mask; const uint8_t *inc; uint32_t sh; } EgNow;
static inline __attribute__((always_inline)) void eg_now(EgNow *e, const S3kYmExactOp *op)
{
    unsigned sh, sel;
    switch (op->state) {
    case EG_ATTACK: sh = op->sh_ar; sel = op->sel_ar; break;
    case EG_DECAY: sh = op->sh_d1r; sel = op->sel_d1r; break;
    case EG_SUSTAIN: sh = op->sh_d2r; sel = op->sel_d2r; break;
    case EG_RELEASE: sh = op->sh_rr; sel = op->sel_rr; break;
    default: e->mask = 0xffffffffu; e->inc = eg_inc[0]; e->sh = 0; return;
    }
    e->mask = (1u << sh) - 1; e->inc = eg_inc[sel]; e->sh = sh;
}
#endif
#endif
/* TONGARA-EXTRAS: a muted channel: S3 and S4 reach only its output, and S2 too in algorithms 4 to 7 (channel()'s muted
   part): held quiet in the kernel's copy, so only what carries on is worked out */
static int kern_only;
#define KERN_MUTED() ((void)(kern_only && (k[9] = k[11] = (int32_t)(ENV_QUIET << 3), alg > 3 ? (k[10] = k[9]) : 0)))
S3K_HOT static void run_channel_asm(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s, const uint16_t *eg_s,
                                    int32_t *out_l, int32_t *out_r, int alg)
{
    static YmKern *const kern[8] = { s3k_ym_kern0, s3k_ym_kern1, s3k_ym_kern2, s3k_ym_kern3,
                                     s3k_ym_kern4, s3k_ym_kern5, s3k_ym_kern6, s3k_ym_kern7 };
    S3kYmExactCh *ch = &ym->ch[c];
    int32_t k[32] __attribute__((aligned(4)));
    const uint32_t ams = ch->ams;
    k[0] = (int32_t)ch->op[S1].phase; k[1] = (int32_t)ch->op[S3].phase; k[2] = (int32_t)ch->op[S2].phase; k[3] = (int32_t)ch->op[S4].phase;
    k[4] = ch->op[S1].inc; k[5] = ch->op[S3].inc; k[6] = ch->op[S2].inc; k[7] = ch->op[S4].inc;
    k[12] = ch->op1_out[0]; k[13] = ch->op1_out[1]; k[14] = ch->mem_value; k[15] = ch->out;
    k[16] = k[17] = 4 << 5;                                          /* the ladder: a sample 0 or more */
    k[18] = -((4 - ch->l) << 5); k[19] = -((4 - ch->r) << 5);        /* and under 0 */
    k[20] = ch->l ? -1 : 0; k[21] = ch->r ? -1 : 0;                  /* the panning */
    k[22] = -(int32_t)(ch->fb < 10 ? ch->fb : 0); k[28] = ch->fb < 10 ? -1 : 0;   /* the feedback's shift, and whether any */
    k[23] = 8191; k[24] = -8192;                                     /* the clamp */
    k[25] = (int32_t)(intptr_t)sin_tab; k[26] = (int32_t)(intptr_t)tl_sgn; k[27] = 1023 * 2;
    YmKern *const run = kern[alg];
    uint32_t amv = am_s[0] >> ams;
    kern_env(k, ch, amv); KERN_MUTED();
    int same = 1;                                                    /* the AM the same all through (the LFO still or off) */
    for (unsigned j = 1; j < n; j++) if ((am_s[j] >> ams) != amv) { same = 0; break; }
    unsigned i = 0;
#if DC_EG_MASK
    uint32_t egm = eg_mask(ch);
#if DC_EG_INLINE
    static const uint8_t at[4] = { S1 == 0 ? 8 : S3 == 0 ? 9 : S2 == 0 ? 10 : 11, S1 == 1 ? 8 : S3 == 1 ? 9 : S2 == 1 ? 10 : 11,
                                   S1 == 2 ? 8 : S3 == 2 ? 9 : S2 == 2 ? 10 : 11, S1 == 3 ? 8 : S3 == 3 ? 9 : S2 == 3 ? 10 : 11 };   /* each operator's place in k */
    EgNow now[4];
    for (int o = 0; o < 4; o++) eg_now(&now[o], &ch->op[o]);
#endif
#if DC_SSG_FAST
    /* TONGARA-EXTRAS: SSG-EG acts at a sample's start, on an operator keyed on whose level has reached $200 (ssg_step).
       The level moves only in an envelope step, so it is looked at after those; a held shape is then settled, but a
       looping one acts again every sample until its level is back under $200 (again: runs of one sample) */
    int look = ((ch->op[0].ssg | ch->op[1].ssg | ch->op[2].ssg | ch->op[3].ssg) & 8) != 0;
#endif
    unsigned step = 0;                                               /* the next sample with an envelope step: every third */
    while (step < n && !eg_s[step]) step++;
#endif
    while (i < n) {
        unsigned j = i;                                              /* a run: the same AM, an envelope step only last */
        int due = 0;                                                 /* (TONGARA-EXTRAS: only a step that changes something) */
#if DC_SSG_FAST
        int again = 0;
        const unsigned step0 = step;
        if (look) {
            if (!same) { const uint32_t am = am_s[i] >> ams; if (am != amv) { amv = am; kern_env(k, ch, amv); KERN_MUTED(); } }
            look = 0;
            for (int o = 0; o < 4; o++) {
                S3kYmExactOp *op = &ch->op[o];
                if (!(op->ssg & 8) || op->volume < 0x200 || op->state <= EG_RELEASE) continue;
                op->phase = (uint32_t)k[at[o] - 8];
                ssg_step(op);
                k[at[o] - 8] = (int32_t)op->phase;
                k[at[o]] = kern_env1(op, amv); KERN_MUTED();
                eg_now(&now[o], op);
                look = 1;
                if (!(op->ssg & 1) && op->volume >= 0x200 && op->state > EG_RELEASE) again = 1;
            }
            if (look) egm = eg_mask(ch);
            look = again;
        }
#endif
#if DC_EG_MASK
        if (same) {
            while (step < n && (eg_s[step] & egm)) step += 3;
            if (step < n) { due = 1; j = step + 1; step += 3; }
            else j = n;
        } else {
            const uint32_t am = am_s[i] >> ams;
            if (am != amv) { amv = am; kern_env(k, ch, amv); KERN_MUTED(); }
            while (j < n && (am_s[j] >> ams) == amv) { const unsigned eg = eg_s[j++]; if (eg && !(eg & egm)) { due = 1; break; } }
        }
#else
        if (same) {
            while (j < n) { const unsigned eg = eg_s[j++]; if (eg && eg_due(ch, eg)) { due = 1; break; } }
        } else {
            const uint32_t am = am_s[i] >> ams;
            if (am != amv) { amv = am; kern_env(k, ch, amv); KERN_MUTED(); }
            while (j < n && (am_s[j] >> ams) == amv) { const unsigned eg = eg_s[j++]; if (eg && eg_due(ch, eg)) { due = 1; break; } }
        }
#endif
#if DC_SSG_FAST
        if (again && j > i + 1) { j = i + 1; due = 0; step = step0 <= i ? step0 + 3 : step0; }
#endif
        run(k, j - i, out_l + i, out_r + i);
        i = j;
        if (due) {                                                   /* the envelopes' step, as run_channel_alg */
            const unsigned eg = eg_s[i - 1];
#if DC_EG_MASK && DC_EG_INLINE
            /* TONGARA-EXTRAS: eg_step, for operators without SSG-EG (run_block sends no others here): the same sums */
            int moved = 0;
            for (int o = 0; o < 4; o++) {
                if (eg & now[o].mask) continue;
                S3kYmExactOp *op = &ch->op[o];
                const int inc = now[o].inc[(eg >> now[o].sh) & 7];
                const int state = op->state;
#if DC_SSG_FAST
                if (op->ssg & 8) {                                   /* its own steps: eg_step's */
                    eg_step(op, eg);
                    k[at[o]] = kern_env1(op, amv); KERN_MUTED();
                    if (op->state != state) { eg_now(&now[o], op); moved = 1; }
                    if (op->volume >= 0x200) look = 1;
                    continue;
                }
#endif
                int32_t v = op->volume;
                int to = state;
                if (state == EG_SUSTAIN) { v += inc; if (v >= MAX_ATT) v = MAX_ATT; }
                else if (state == EG_DECAY) { v += inc; if (v >= (int32_t)op->sl) to = EG_SUSTAIN; }
                else if (state == EG_RELEASE) { v += inc; if (v >= MAX_ATT) { v = MAX_ATT; to = EG_OFF; } }
                else { v += (~v * inc) >> 4; if (v <= 0) { v = 0; to = op->sl == 0 ? EG_SUSTAIN : EG_DECAY; } }
                op->volume = v;
                op->vol_out = (uint32_t)v + op->tl;
                k[at[o]] = kern_env1(op, amv); KERN_MUTED();
                if (to != state) { op->state = to; eg_now(&now[o], op); moved = 1; }
            }
            if (moved) egm = eg_mask(ch);
#else
            eg_step(&ch->op[0], eg); eg_step(&ch->op[1], eg); eg_step(&ch->op[2], eg); eg_step(&ch->op[3], eg);
#if DC_EG_MASK
            egm = eg_mask(ch);
#endif
            kern_env(k, ch, amv); KERN_MUTED();
#endif
            /* (s3k_ym_exact_live's test, on k's values: they are the channel's until the end) */
            if (!(k[12] | k[13] | k[14] | k[15]) && ch->op[0].state == EG_OFF && !ch->op[0].key && ch->op[1].state == EG_OFF
                && !ch->op[1].key && ch->op[2].state == EG_OFF && !ch->op[2].key && ch->op[3].state == EG_OFF && !ch->op[3].key) {
                /* silent from here: the ladder's steps only */
                ym->active &= (uint8_t)~(1u << c);
                for (; i < n; i++) { out_l[i] += 4 << 5; out_r[i] += 4 << 5; }
            }
        }
    }
    ch->op[S1].phase = (uint32_t)k[0]; ch->op[S3].phase = (uint32_t)k[1]; ch->op[S2].phase = (uint32_t)k[2]; ch->op[S4].phase = (uint32_t)k[3];
    ch->op1_out[0] = k[12]; ch->op1_out[1] = k[13]; ch->mem_value = k[14]; ch->out = k[15];
}
#define ALG_RUN(k) static __attribute__((noinline)) void run_alg##k(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s, \
                                                                 const uint16_t *eg_s, int32_t *out_l, int32_t *out_r) \
    { run_channel_asm(ym, c, n, am_s, eg_s, out_l, out_r, k); }
#else
#define ALG_RUN(k) static __attribute__((noinline)) void run_alg##k(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s, \
                                                                 const uint16_t *eg_s, int32_t *out_l, int32_t *out_r) \
    { run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, k); }
#endif
ALG_RUN(0) ALG_RUN(1) ALG_RUN(2) ALG_RUN(3) ALG_RUN(4) ALG_RUN(5) ALG_RUN(6) ALG_RUN(7)
#undef ALG_RUN
S3K_HOT static void run_channel_fast(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s, const uint16_t *eg_s,
                                     int32_t *out_l, int32_t *out_r)
{
    switch (ym->ch[c].alg) {
    case 0: run_alg0(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 1: run_alg1(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 2: run_alg2(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 3: run_alg3(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 4: run_alg4(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 5: run_alg5(ym, c, n, am_s, eg_s, out_l, out_r); break;
    case 6: run_alg6(ym, c, n, am_s, eg_s, out_l, out_r); break;
    default: run_alg7(ym, c, n, am_s, eg_s, out_l, out_r); break;
    }
}
#if 0
{
    switch (ym->ch[c].alg) {
    case 0: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 0); break;
    case 1: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 1); break;
    case 2: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 2); break;
    case 3: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 3); break;
    case 4: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 4); break;
    case 5: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 5); break;
    case 6: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 6); break;
    default: run_channel_alg(ym, c, n, am_s, eg_s, out_l, out_r, 7); break;
    }
}
#endif
#else
S3K_HOT static void run_channel_fast(S3kYmExact *ym, int c, unsigned n, const uint32_t *am_s, const uint16_t *eg_s,
                                     int32_t *out_l, int32_t *out_r)
{
    S3kYmExactCh *ch = &ym->ch[c];
    int32_t m2, c1, c2, mem, carrier;
    int32_t *con1, *con2, *con3, *memc;
    switch (ch->alg) {                               /* where each operator's output goes (channel()'s) */
    case 0: con1 = &c1; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 1: con1 = &mem; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 2: con1 = &c2; con2 = &mem; con3 = &c2; memc = &m2; break;
    case 3: con1 = &c1; con2 = &mem; con3 = &c2; memc = &c2; break;
    case 4: con1 = &c1; con2 = &carrier; con3 = &c2; memc = &mem; break;
    case 5: con1 = 0; con2 = &carrier; con3 = &carrier; memc = &m2; break;
    case 6: con1 = &c1; con2 = &carrier; con3 = &carrier; memc = &mem; break;
    default: con1 = &carrier; con2 = &carrier; con3 = &carrier; memc = &mem; break;
    }
    const uint32_t cut = ~31u, whole = ~0u;
    const uint32_t mask1 = con1 == &carrier ? cut : whole, mask3 = con3 == &carrier ? cut : whole, mask2 = con2 == &carrier ? cut : whole;
    const uint32_t ams = ch->ams, fb = ch->fb;
    const int pl = ch->l, pr = ch->r;
    uint32_t ph[4], inc[4], vo[4], amk[4];
    for (int o = 0; o < 4; o++) {
        ph[o] = ch->op[o].phase;
        inc[o] = (uint32_t)ch->op[o].inc;
        vo[o] = ch->op[o].vol_out;
        amk[o] = ch->op[o].am_mask;
    }
    int32_t h0 = ch->op1_out[0], h1 = ch->op1_out[1], memv = ch->mem_value, out = ch->out;
    unsigned i = 0;
    while (i < n) {
        m2 = c1 = c2 = mem = carrier = 0;
        const uint32_t am = am_s[i] >> ams;
        *memc = memv;                                /* the delayed modulation, back */
        int32_t o1 = 0;
        uint32_t env = vo[S1] + (am & amk[S1]);
        if (env < ENV_QUIET)                         /* S1, with its feedback */
            o1 = op_out(ph[S1], env, fb < 10 ? (h0 + h1) >> fb : 0, mask1);
        h0 = h1;
        h1 = o1;
        if (!con1) mem = c1 = c2 = o1;
        else *con1 = o1;
        env = vo[S3] + (am & amk[S3]);
        if (env < ENV_QUIET) *con3 += op_out(ph[S3], env, m2 >> 1, mask3);
        env = vo[S2] + (am & amk[S2]);
        if (env < ENV_QUIET) *con2 += op_out(ph[S2], env, c1 >> 1, mask2);
        env = vo[S4] + (am & amk[S4]);
        if (env < ENV_QUIET) carrier += op_out(ph[S4], env, c2 >> 1, cut);
        memv = mem;
        out = carrier;
        for (int o = 0; o < 4; o++) ph[o] += inc[o];
        int gone = 0;
        if (eg_s[i]) {                               /* the envelopes' step: on the operators themselves */
            ch->op1_out[0] = h0; ch->op1_out[1] = h1; ch->mem_value = memv; ch->out = out;
            for (int o = 0; o < 4; o++) eg_step(&ch->op[o], eg_s[i]);
            for (int o = 0; o < 4; o++) vo[o] = ch->op[o].vol_out;
            gone = !s3k_ym_exact_live(ym, c);
        }
        int32_t v = out;                             /* the clock's mix, for this channel */
        if (v > 8191) v = 8191;
        else if (v < -8192) v = -8192;
        if (pl) out_l[i] += v;
        if (pr) out_r[i] += v;
        if (v < 0) {
            out_l[i] -= (4 - pl) << 5;
            out_r[i] -= (4 - pr) << 5;
        } else {
            out_l[i] += 4 << 5;
            out_r[i] += 4 << 5;
        }
        i++;
        if (gone) {                                  /* silent from here: left out, the ladder's steps only */
            ym->active &= (uint8_t)~(1u << c);
            for (; i < n; i++) {
                out_l[i] += 4 << 5;
                out_r[i] += 4 << 5;
            }
        }
    }
    for (int o = 0; o < 4; o++) ch->op[o].phase = ph[o];
    ch->op1_out[0] = h0; ch->op1_out[1] = h1; ch->mem_value = memv; ch->out = out;
}
#endif

#ifdef DC_LATE_LOG
__attribute__((used)) volatile uint32_t s3k_slow_n[5];
#endif
S3K_HOT_ENTRY static void run_block(S3kYmExact *ym, unsigned n, int32_t *out_l, int32_t *out_r)
{
    uint32_t am_s[RUN_BLOCK], pm_s[RUN_BLOCK];
    uint16_t eg_s[RUN_BLOCK];                        /* the envelopes' count on a sample they step, else 0 */
    refresh(ym);                                     /* (each sample's first step: only a write marks one) */
    for (unsigned i = 0; i < n; i++) {               /* the LFO and the envelopes' counter, as the clock steps them */
        am_s[i] = ym->lfo_am;
        pm_s[i] = ym->lfo_pm;
        if (ym->lfo_overflow && ++ym->lfo_timer >= ym->lfo_overflow) {
            ym->lfo_timer = 0;
            ym->lfo_cnt = (uint8_t)((ym->lfo_cnt + 1) & 127);
            ym->lfo_am = ym->lfo_cnt < 64 ? (uint32_t)(ym->lfo_cnt ^ 63) << 1 : (uint32_t)(ym->lfo_cnt & 63) << 1;
            ym->lfo_pm = ym->lfo_cnt >> 2;
        }
        eg_s[i] = 0;
        if (++ym->eg_timer >= 3) {
            ym->eg_timer = 0;
            if (++ym->eg_cnt == 4096) ym->eg_cnt = 1;
            eg_s[i] = (uint16_t)ym->eg_cnt;
        }
    }
    const uint32_t lfo_am = ym->lfo_am, lfo_pm = ym->lfo_pm;   /* (the block's last: put back after) */
    const unsigned stem = s3k_stem_fm_mask;
    int32_t idle = 0;                                /* the channels silent all through: the ladder's 4 steps each */
    for (int c = 0; c < 6; c++)                      /* (counted first, each sample started at their sum: the same */
        if (!(c == 5 && ym->dac_en) && !(ym->active & (1u << c))) idle += 4 << 5;   /* sums, one pass fewer) */
    for (unsigned i = 0; i < n; i++) out_l[i] = out_r[i] = idle;
    for (int c = 0; c < 6; c++) {
        S3kYmExactCh *ch = &ym->ch[c];
        const int dac = c == 5 && ym->dac_en;
        if (!dac && !(ym->active & (1u << c))) {     /* off, and only a write keys it */
            if (c == 5) ch->out = 0;
            continue;
        }
        const int muted = !((stem >> c) & 1u);
#ifdef DC_LATE_LOG
        {__attribute__((used)) extern volatile uint32_t s3k_slow_n[5];   /* TEST ONLY: chip samples by path: fast, dac, muted, vibrato, SSG-EG */
         s3k_slow_n[dac ? 1 : muted ? 2 : ch->pms ? 3 : ((ch->op[0].ssg | ch->op[1].ssg | ch->op[2].ssg | ch->op[3].ssg) & 8) ? 4 : 0] += n;}
#endif
#ifndef DC_MUTED_FAST
#define DC_MUTED_FAST DC_SSG_FAST   /* TONGARA-EXTRAS: a muted channel in runs too (0: a sample at a time) */
#endif
#if DC_MUTED_FAST
        if (!dac && muted && !ch->pms) {
            /* TONGARA-EXTRAS: a muted channel (the driver writes the music's notes to the chip too, and the music is a
               stream): its operators carried on as an open one's, so an effect that takes it finds it as it was; what it
               gives goes nowhere, and its place in the mix is a silent one's */
            static int32_t gone_l[RUN_BLOCK], gone_r[RUN_BLOCK];
            kern_only = 1;
            run_channel_fast(ym, c, n, am_s, eg_s, gone_l, gone_r);
            kern_only = 0;
            ch->out = 0;
            for (unsigned i = 0; i < n; i++) { out_l[i] += 4 << 5; out_r[i] += 4 << 5; }
            continue;
        }
#endif
#if DC_SSG_FAST
        if (!dac && !muted && !ch->pms) {
#else
        if (!dac && !muted && !ch->pms && !((ch->op[0].ssg | ch->op[1].ssg | ch->op[2].ssg | ch->op[3].ssg) & 8)) {
#endif
#ifdef DC_LATE_DEEP
            extern unsigned s3k_lt_fastus;uint64_t lt0=timer_us_gettime64();
#endif
            run_channel_fast(ym, c, n, am_s, eg_s, out_l, out_r);
#ifdef DC_LATE_DEEP
            s3k_lt_fastus+=(unsigned)(timer_us_gettime64()-lt0);
#endif
            continue;
        }
#ifdef DC_LATE_DEEP
        extern unsigned s3k_lt_slowus,s3k_lt_slowwhy;uint64_t lt1=timer_us_gettime64();
        s3k_lt_slowwhy|=(dac?1u:0u)|(muted?2u:0u)|(ch->pms?4u:0u)|(((ch->op[0].ssg | ch->op[1].ssg | ch->op[2].ssg | ch->op[3].ssg) & 8)?8u:0u);
#endif
        for (unsigned i = 0; i < n; i++) {
            const int on = (ym->active >> c) & 1u;   /* (as the clock's 'act', at the sample's start) */
            if (on)
                for (int o = 0; o < 4; o++) ssg_step(&ch->op[o]);
            if (dac) ch->out = ym->dac_out;
            else if (on) {
                ym->lfo_am = am_s[i];
                ym->lfo_pm = pm_s[i];
                channel(ym, c, muted);
            } else if (c == 5) ch->out = 0;
            if (on && eg_s[i]) {
                for (int o = 0; o < 4; o++) eg_step(&ch->op[o], eg_s[i]);
                if (!s3k_ym_exact_live(ym, c)) ym->active &= (uint8_t)~(1u << c);
            }
            if (on || dac) {                         /* the clock's mix, for this channel */
                int32_t v = (stem >> c) & 1u ? ch->out : 0;
                if (v > 8191) v = 8191;
                else if (v < -8192) v = -8192;
                if (ch->l) out_l[i] += v;
                if (ch->r) out_r[i] += v;
                if (v < 0) {
                    out_l[i] -= (4 - ch->l) << 5;
                    out_r[i] -= (4 - ch->r) << 5;
                } else {
                    out_l[i] += 4 << 5;
                    out_r[i] += 4 << 5;
                }
            } else {
                out_l[i] += 4 << 5;
                out_r[i] += 4 << 5;
            }
        }
#ifdef DC_LATE_DEEP
        s3k_lt_slowus+=(unsigned)(timer_us_gettime64()-lt1);
#endif
    }
    ym->lfo_am = lfo_am;
    ym->lfo_pm = lfo_pm;
    if (n) {
        ym->out_l = out_l[n - 1];
        ym->out_r = out_r[n - 1];
    }
}
S3K_HOT_ENTRY void s3k_ym_exact_run(S3kYmExact *ym, unsigned n, int32_t *out_l, int32_t *out_r)
{
#ifdef DC_LATE_DEEP
    {extern unsigned s3k_lt_calls;s3k_lt_calls++;}   /* TEST ONLY */
#endif
    if ((ym->mode & 3) || ym->key_csm) {             /* the timers count (and CSM keys): a sample at a time, as ever */
        for (unsigned i = 0; i < n; i++) {
            s3k_ym_exact_clock(ym);
            out_l[i] = ym->out_l;
            out_r[i] = ym->out_r;
        }
        return;
    }
    while (n) {
        unsigned k = n < RUN_BLOCK ? n : RUN_BLOCK;
        run_block(ym, k, out_l, out_r);
        out_l += k;
        out_r += k;
        n -= k;
    }
}
#endif

/* TONGARA-EXTRAS: Dreamcast: channel c (0 to 5) silent at once, as the port does to its own chip when a
 * recording takes a track over (sfx_bank.c retire_software, continuous_sfx.inc cont_stop): every operator
 * at full attenuation and off, and the feedback and output cleared. */
void s3k_ym_exact_silence(S3kYmExact *ym, int c)
{
    for (int o = 0; o < 4; o++) {
        S3kYmExactOp *op = &ym->ch[c].op[o];
        op->volume = MAX_ATT;
        op->state = EG_OFF;
        op_vol_out(op);
    }
    ym->ch[c].op1_out[0] = ym->ch[c].op1_out[1] = 0;
    ym->ch[c].mem_value = 0;
    ym->ch[c].out = 0;
}

/* TONGARA-EXTRAS: Dreamcast: whether channel c is keyed off with every operator releasing or off
 * (sfx_bank.c retire_tails). */
int s3k_ym_exact_releasing(const S3kYmExact *ym, int c)
{
    for (int o = 0; o < 4; o++)
        if (ym->ch[c].op[o].key || ym->ch[c].op[o].state > EG_RELEASE) return 0;
    return 1;
}

/* TONGARA-EXTRAS: Dreamcast: whether channel c can still make sound (live_audio.h). */
S3K_HOT int s3k_ym_exact_live(const S3kYmExact *ym, int c)
{
    if (ym->ch[c].op1_out[0] || ym->ch[c].op1_out[1] || ym->ch[c].mem_value || ym->ch[c].out) return 1;
    for (int o = 0; o < 4; o++)
        if (ym->ch[c].op[o].state != EG_OFF || ym->ch[c].op[o].key) return 1;
    return 0;
}
#endif                                                              /* TONGARA-EXTRAS: Dreamcast: S3K_DC_MAIN_SOUND */
