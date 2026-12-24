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
#include <string.h>
#include <math.h>
#include "s3k_ym2612_exact.h"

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

static int32_t tl_tab[TL_TAB_LEN];          /* power: index 2n + sign, then the shifted copies */
static uint32_t sin_tab[1024];              /* log-sine: 2 * attenuation + sign */
static int32_t lfo_pm_table[128 * 8 * 32];  /* fnum's top 7 bits, depth, LFO step */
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
        tl_tab[x * 2] = n;
        tl_tab[x * 2 + 1] = -n;
        for (int i = 1; i < 13; i++) {
            tl_tab[x * 2 + i * 2 * TL_RES] = n >> i;
            tl_tab[x * 2 + 1 + i * 2 * TL_RES] = -(n >> i);
        }
    }
    for (int i = 0; i < 1024; i++) {
        double m = sin(((i * 2) + 1) * M_PI / 1024);
        double o = 8 * log(1.0 / fabs(m)) / log(2);
        o = o / (128.0 / 1024 / 4);
        int n = (int)(2.0 * o);
        n = (n & 1) ? (n >> 1) + 1 : n >> 1;
        sin_tab[i] = (uint32_t)(n * 2 + (m >= 0.0 ? 0 : 1));
    }
    for (int depth = 0; depth < 8; depth++)
        for (int fnum = 0; fnum < 128; fnum++)
            for (int step = 0; step < 8; step++) {
                int value = 0;
                for (int bit = 0; bit < 7; bit++)
                    if (fnum & (1 << bit))
                        value += lfo_pm_output[bit * 8 + depth][step];
                int32_t *t = &lfo_pm_table[fnum * 32 * 8 + depth * 32];
                t[step] = value;
                t[(step ^ 7) + 8] = value;
                t[step + 16] = -value;
                t[(step ^ 7) + 24] = -value;
            }
    for (int d = 0; d < 4; d++)
        for (int i = 0; i < 32; i++) {
            dt_table[d][i] = dt_base[d][i];
            dt_table[d + 4][i] = -dt_base[d][i];
        }
    tables_ready = 1;
}

/* ---- the envelope ------------------------------------------------------------ */
static void op_vol_out(S3kYmExactOp *op)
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

static void op_restart(S3kYmExactOp *op)                  /* key on, and SSG-EG's loops: attack, or straight to the top */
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

static void ssg_step(S3kYmExactOp *op)                    /* every sample */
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

static void eg_step(S3kYmExactOp *op, uint32_t cnt)       /* every third sample */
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

static void refresh(S3kYmExact *ym)                  /* the phase steps, where a write changed them */
{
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

static uint32_t lfo_phase_step(const S3kYmExactOp *op, uint32_t pm, uint8_t kc, uint32_t block_fnum)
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
            ym->ch[2].op[S1].inc = -1;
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
        ch->op[S1].inc = -1;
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
        if (op->ks_shift != old) ch->op[S1].inc = -1;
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
            ch->op[S1].inc = -1;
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
                ym->ch[2].op[S1].inc = -1;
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
            op->inc = -1;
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
static int32_t op_out(uint32_t phase, uint32_t env, int32_t mod, uint32_t mask)
{
    uint32_t p = (env << 3) + sin_tab[((phase >> 10) + (uint32_t)mod) & 1023];
    return p >= TL_TAB_LEN ? 0 : (int32_t)((uint32_t)tl_tab[p] & mask);
}

static void channel(S3kYmExact *ym, int c)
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
    env = ch->op[S3].vol_out + (am & ch->op[S3].am_mask);
    if (env < ENV_QUIET) *con3 += op_out(ch->op[S3].phase, env, m2 >> 1, mask3);
    env = ch->op[S2].vol_out + (am & ch->op[S2].am_mask);
    if (env < ENV_QUIET) *con2 += op_out(ch->op[S2].phase, env, c1 >> 1, mask2);
    env = ch->op[S4].vol_out + (am & ch->op[S4].am_mask);
    if (env < ENV_QUIET) carrier += op_out(ch->op[S4].phase, env, c2 >> 1, cut);
    ch->mem_value = mem;
    ch->out = carrier;

    /* the phases on, with the LFO's pitch modulation */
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

void s3k_ym_exact_clock(S3kYmExact *ym)
{
    refresh(ym);
    for (int c = 0; c < 6; c++)
        for (int o = 0; o < 4; o++) ssg_step(&ym->ch[c].op[o]);
    for (int c = 0; c < 6; c++) {
        if (c == 5 && ym->dac_en) { ym->ch[5].out = ym->dac_out; continue; }
        channel(ym, c);
    }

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
            for (int o = 0; o < 4; o++) eg_step(&ym->ch[c].op[o], ym->eg_cnt);
    }

    /* the mix: each channel clipped to 14 bits, panned, and the discrete
       chip's DAC "ladder effect": a non-negative output +4 steps of 9 bits,
       a negative one -3 (-4 on a side it is muted on) */
    int32_t l = 0, r = 0;
    for (int c = 0; c < 6; c++) {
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
