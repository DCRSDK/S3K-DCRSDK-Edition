/*
 * ym2612.c - project-written Yamaha YM2612 (OPN2) core for s3k-c.
 *
 * Hardware model summary (from the documented chip behaviour):
 *
 *  - 6 channels x 4 operators. Each operator = phase generator (PG),
 *    envelope generator (EG) and a log-sine/exponent lookup output stage.
 *  - PG: 20-bit accumulator. Per-sample increment =
 *        ((fnum << block) >> 1) + detune, times MUL (MUL 0 = x0.5).
 *    So f_out = fnum * 2^(block-1) * fs / 2^20 * mul, fs = clock/144.
 *  - Output stage: phase upper 10 bits (+ modulation) index a quarter-wave
 *    -log2(sin) table; the envelope attenuation (10 bit, 0.09375 dB/unit,
 *    shifted to the same 1/256-octave scale) is added in the log domain and
 *    converted back with a 2^-x table, giving a 14-bit signed result.
 *  - EG: clocked every 3 samples. A 12-bit counter selects, for each
 *    effective rate (0..63 = 2*R + key scale), whether this EG cycle updates
 *    and by how much. Attack is exponential (att -= (att*inc)/16), the
 *    decay/sustain/release phases are linear in dB.
 *  - Modulation: a modulator's output is halved before being added to the
 *    carrier's 10-bit phase. S1 feedback adds (last two S1 outputs) >> (10-FB).
 *  - Channel output = sum of carriers clipped to 14 bits, then optionally
 *    truncated to the 9-bit DAC resolution (quantize9).
 *
 * Simplifications (documented, intentional): the per-operator pipeline
 * delays of the real chip are not modelled (all operators of a channel are
 * evaluated in algorithm order within the same sample); the busy flag is
 * always 0; the SSG-EG model follows the documented mode semantics but not
 * every edge case; the LFO PM waveform is a symmetrical triangle.
 */
#include "s3k_ym2612.h"

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Detune amounts (phase increment units) per DT1 magnitude and key code,
   transcribed from the published datasheet table. */
static const uint8_t ym_detune[4][32] = {
    {0},
    {0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,2,3,3,3,4,4,4,5,5,6,6,7,8,8,8,8},
    {1,1,1,1,2,2,2,2,2,3,3,3,4,4,4,5,5,6,6,7,8,8,9,10,11,12,13,14,16,16,16,16},
    {2,2,2,2,2,3,3,3,4,4,4,5,5,6,6,7,8,8,9,10,11,12,13,14,16,17,19,20,22,22,22,22},
};

/* LFO: samples per LFO step (128 steps per cycle) for $22 frequency 0..7,
   giving ~3.9, 5.4, 5.9, 6.2, 6.7, 9.5, 52, 83 Hz. */
static const uint8_t ym_lfo_div[8] = {108, 77, 71, 67, 62, 44, 8, 5};

/* LFO PM depth per PMS in cents (datasheet). */
static const double ym_pms_cents[8] = {0.0, 3.4, 6.7, 10.0, 14.0, 20.0, 40.0, 80.0};

/* AMS: right shift applied to the 0..126 AM triangle (126 units = 11.8 dB). */
static const uint8_t ym_ams_shift[4] = {8, 3, 1, 0};

static void ym_build_tables(S3kYm2612 *c)
{
    int i;
    for (i = 0; i < 256; ++i) {
        double s = sin(((double)i + 0.5) * M_PI / 512.0);
        double l = -log2(s) * 256.0;
        c->logsin[i] = (uint16_t)(l + 0.5);
        {
            double e = 8192.0 * pow(2.0, -(double)i / 256.0);
            int v = (int)(e + 0.5);
            if (v > 8191) v = 8191;
            c->exptab[i] = (uint16_t)v;
        }
    }
    for (i = 0; i < 8; ++i)
        c->pm_depth[i] = (uint32_t)((pow(2.0, ym_pms_cents[i] / 1200.0) - 1.0) * 65536.0 + 0.5);
}

void s3k_ym2612_reset(S3kYm2612 *c)
{
    int ch, s;
    memset(c, 0, sizeof(*c));
    ym_build_tables(c);
#if S3K_TONGARA_EXTRAS
    c->exact = DCRSDK_YM_EXACT;                                     /* TONGARA-EXTRAS */
    if (c->exact)
        s3k_ym_exact_reset(&c->exact_chip);
#endif
    for (ch = 0; ch < 6; ++ch) {
        c->ch[ch].left = c->ch[ch].right = 1; /* both outputs enabled */
        for (s = 0; s < 4; ++s) {
            c->op[ch][s].att = 1023;
            c->op[ch][s].state = S3K_YM_EG_RELEASE;
            c->op[ch][s].tl = 127;
        }
    }
    c->dac_data = 0x80;
    c->quantize9 = 1;
    c->ladder = 1;       /* discrete YM2612 (model 1) crossover: lifts quiet channels as on hardware */
    c->timer_a_cnt = 1024;
    c->timer_b_cnt = 256;
}

/* 5-bit key code: block (3 bits) + 2 bits derived from F-number bits 11..8 */
static unsigned ym_keycode(unsigned fnum, unsigned block)
{
    unsigned f11 = (fnum >> 10) & 1, f10 = (fnum >> 9) & 1;
    unsigned f9 = (fnum >> 8) & 1, f8 = (fnum >> 7) & 1;
    unsigned n3 = (f11 & (f10 | f9 | f8)) | ((f11 ^ 1) & f10 & f9 & f8);
    return (block << 2) | (f11 << 1) | n3;
}

static void ym_op_keyon(S3kYm2612 *c, S3kYmOperator *o, unsigned kc)
{
    unsigned rate;
    (void)c;
    if (o->key) return;
    o->key = 1;
    o->phase = 0;
    o->ssg &= 15; /* clear internal 'hold already inverted' flag */
    o->ssg_inv = (o->ssg & 8) ? ((o->ssg >> 2) & 1) : 0;
    o->state = S3K_YM_EG_ATTACK;
    rate = o->ar ? 2u * o->ar + (kc >> (3 - o->ks)) : 0;
    if (rate >= 62) {
        o->att = 0;
        o->state = S3K_YM_EG_DECAY;
    }
}

static void ym_op_keyoff(S3kYmOperator *o)
{
    if (!o->key) return;
    o->key = 0;
    if ((o->ssg & 8) && o->ssg_inv) {
        /* freeze the currently audible (inverted) level as the release start */
        o->att = (uint16_t)((0x200 - o->att) & 0x3FF);
    }
    o->ssg_inv = 0;
    o->state = S3K_YM_EG_RELEASE;
}

static unsigned ym_chan_kc(const S3kYm2612 *c, unsigned ch)
{
    return ym_keycode(c->ch[ch].fnum, c->ch[ch].block);
}

static void ym_key(S3kYm2612 *c, uint8_t v)
{
    unsigned sel = v & 7, ch, s;
    static const unsigned bitslot[4] = {0, 2, 1, 3}; /* $28 bits 4..7 = S1,S2,S3,S4 */
    if ((sel & 3) == 3) return;
    ch = (sel & 3) + ((sel & 4) ? 3 : 0);
    for (s = 0; s < 4; ++s) {
        S3kYmOperator *o = &c->op[ch][bitslot[s]];
        if (v & (0x10 << s)) ym_op_keyon(c, o, ym_chan_kc(c, ch));
        else ym_op_keyoff(o);
    }
}

static void ym_write_mode(S3kYm2612 *c, uint8_t reg, uint8_t v)
{
    switch (reg) {
    case 0x22:
        c->lfo_enable = (v >> 3) & 1;
        c->lfo_freq = v & 7;
        if (!c->lfo_enable) { c->lfo_step = 0; c->lfo_div = 0; }
        break;
    case 0x24: c->timer_a_reg = (uint16_t)((c->timer_a_reg & 3) | ((unsigned)v << 2)); break;
    case 0x25: c->timer_a_reg = (uint16_t)((c->timer_a_reg & 0x3FC) | (v & 3)); break;
    case 0x26: c->timer_b_reg = v; break;
    case 0x27:
        if ((v & 1) && !(c->mode27 & 1)) c->timer_a_cnt = (uint16_t)(1024 - c->timer_a_reg);
        if ((v & 2) && !(c->mode27 & 2)) { c->timer_b_cnt = (uint16_t)(256 - c->timer_b_reg); c->timer_b_pre = 0; }
        if (v & 0x10) c->status &= (uint8_t)~1;
        if (v & 0x20) c->status &= (uint8_t)~2;
        c->mode27 = v;
        break;
    case 0x28: ym_key(c, v); break;
    case 0x2A: c->dac_data = v; break;
    case 0x2B: c->dac_enable = (v >> 7) & 1; break;
    default: break;
    }
}

void s3k_ym2612_write(S3kYm2612 *c, unsigned part, uint8_t reg, uint8_t v)
{
    unsigned chn = reg & 3, ch;
    part &= 1;
#if S3K_TONGARA_EXTRAS
    if (c->exact) {                                                 /* TONGARA-EXTRAS: the address, then the data */
        s3k_ym_exact_write(&c->exact_chip, part ? 2 : 0, reg);
        s3k_ym_exact_write(&c->exact_chip, part ? 3 : 1, v);
    }
#endif
    if (reg < 0x30) {
        if (part == 0) ym_write_mode(c, reg, v);
        return;
    }
    if (chn == 3) return;
    ch = chn + part * 3;
    if (reg < 0xA0) {
        S3kYmOperator *o = &c->op[ch][(reg >> 2) & 3];
        switch (reg & 0xF0) {
        case 0x30: o->dt = (v >> 4) & 7; o->mul = v & 15; break;
        case 0x40: o->tl = v & 0x7F; break;
        case 0x50: o->ks = v >> 6; o->ar = v & 31; break;
        case 0x60: o->am = v >> 7; o->d1r = v & 31; break;
        case 0x70: o->d2r = v & 31; break;
        case 0x80: o->sl = v >> 4; o->rr = v & 15; break;
        case 0x90: o->ssg = v & 15; break;
        default: break;
        }
        return;
    }
    switch (reg & 0xFC) {
    case 0xA0:
        c->ch[ch].fnum = (uint16_t)(((c->ch[ch].latch & 7u) << 8) | v);
        c->ch[ch].block = (c->ch[ch].latch >> 3) & 7;
        break;
    case 0xA4: c->ch[ch].latch = v & 0x3F; break;
    case 0xA8:
        if (part == 0) {
            c->ch3_fnum[chn] = (uint16_t)(((c->ch3_latch & 7u) << 8) | v);
            c->ch3_block[chn] = (c->ch3_latch >> 3) & 7;
        }
        break;
    case 0xAC: if (part == 0) c->ch3_latch = v & 0x3F; break;
    case 0xB0: c->ch[ch].fb = (v >> 3) & 7; c->ch[ch].alg = v & 7; break;
    case 0xB4:
        c->ch[ch].left = v >> 7; c->ch[ch].right = (v >> 6) & 1;
        c->ch[ch].ams = (v >> 4) & 3; c->ch[ch].pms = v & 7;
        break;
    default: break;
    }
}

uint8_t s3k_ym2612_status(const S3kYm2612 *c)
{
#if S3K_TONGARA_EXTRAS
    if (c->exact)                                                   /* TONGARA-EXTRAS */
        return (uint8_t)(c->exact_chip.status & 3);
#endif
    return c->status & 3;
}

/* ---- envelope generator -------------------------------------------- */

/* Increment for one EG cycle at effective rate r and global counter cnt.
   Rates < 48: update every 2^(11 - r/4) cycles, with 4..7 of every 8
   updates adding 1 (low two rate bits select how many). Rates >= 48:
   update every cycle by 2^(r/4-12), with 2*(r&3) of each 8 doubled.
   Rates 60-63: 8 every cycle. */
static unsigned ym_eg_inc(unsigned r, unsigned cnt)
{
    unsigned n = r & 3, i;
    if (r < 2) return 0;
    if (r >= 60) return 8;
    if (r < 48) {
        unsigned shift = 11 - (r >> 2);
        if (cnt & ((1u << shift) - 1)) return 0;
        i = (cnt >> shift) & 7;
        return ((i & 1) || (i >> 1) < n) ? 1u : 0u;
    }
    i = cnt & 7;
    {
        unsigned base = 1u << ((r >> 2) - 12);
        return ((i >> 1) < n) ? base * 2 : base; /* 2n of 8 doubled */
    }
}

static void ym_eg_step(S3kYm2612 *c, S3kYmOperator *o, unsigned kc)
{
    unsigned ksr = kc >> (3 - o->ks), r, inc;
    unsigned sl = (o->sl == 15) ? 0x3E0u : (unsigned)o->sl << 5;
    int att = o->att;
    int ssg = (o->ssg & 8) != 0;

    /* SSG-EG: at or past the halfway attenuation (0x200) the cycle repeats,
       holds, and/or inverts according to bits 0 (hold) and 1 (alternate). */
    if (ssg && att >= 0x200 && o->key && o->state != S3K_YM_EG_ATTACK) {
        if (o->ssg & 1) { /* hold */
            if ((o->ssg & 2) && !(o->ssg & 0x10)) { o->ssg_inv ^= 1; o->ssg |= 0x10; }
            att = 0x3FF; /* audible level is either full (inverted) or silent */
            if (o->ssg_inv) att = 0x200; /* inverted 0x200 reads back as 0x000 */
            o->att = (uint16_t)att;
            return;
        }
        if (o->ssg & 2) o->ssg_inv ^= 1;
        else o->phase = 0;
        o->state = S3K_YM_EG_ATTACK;
        att = 0x3FF;
    }

    switch (o->state) {
    case S3K_YM_EG_ATTACK:  r = o->ar ? 2u * o->ar + ksr : 0; break;
    case S3K_YM_EG_DECAY:   r = o->d1r ? 2u * o->d1r + ksr : 0; break;
    case S3K_YM_EG_SUSTAIN: r = o->d2r ? 2u * o->d2r + ksr : 0; break;
    default:                r = 4u * o->rr + 2 + ksr; break;
    }
    if (r > 63) r = 63;
    inc = ym_eg_inc(r, c->eg_cnt);

    if (o->state == S3K_YM_EG_ATTACK) {
        if (r >= 62) att = 0;
        else if (inc) att -= (int)(((unsigned)(att + 1) * inc + 15) >> 4);
        if (att <= 0) { att = 0; o->state = S3K_YM_EG_DECAY; }
    } else {
        if (ssg) {
            if (att < 0x200) att += (int)inc * 4;
        } else {
            att += (int)inc;
        }
        if (o->state == S3K_YM_EG_DECAY && (unsigned)att >= sl) o->state = S3K_YM_EG_SUSTAIN;
        if (att > 0x3FF) att = 0x3FF;
    }
    o->att = (uint16_t)att;
}

/* ---- operators ------------------------------------------------------ */

/* Operator output: 14-bit signed. phase10 = 10-bit phase incl. modulation,
   att = total attenuation in 10-bit EG units. */
static int32_t ym_op_out(const S3kYm2612 *c, unsigned phase10, unsigned att)
{
    unsigned q = phase10 & 0xFF, total;
    int32_t v;
    if (phase10 & 0x100) q = 255 - q;
    total = c->logsin[q] + (att << 2);
    if (total >= 13 * 256) return 0;
    v = c->exptab[total & 0xFF] >> (total >> 8);
    return (phase10 & 0x200) ? -v : v;
}

static unsigned ym_op_att(const S3kYm2612 *c, const S3kYmOperator *o, unsigned am)
{
    unsigned a = o->att;
    if ((o->ssg & 8) && o->ssg_inv && o->state != S3K_YM_EG_RELEASE)
        a = (0x200 - a) & 0x3FF;
    a += (unsigned)o->tl << 3;
    if (o->am) a += am;
    (void)c;
    return a > 1023 ? 1023 : a;
}

static void ym_phase_advance(const S3kYm2612 *c, S3kYmOperator *o, unsigned fnum,
                             unsigned block, unsigned pms, int pm_wave)
{
    unsigned kc = ym_keycode(fnum, block);
    uint32_t f8 = (uint32_t)fnum << 8; /* 8 fractional bits for PM precision */
    uint32_t inc;
    unsigned d;
    if (pms && pm_wave) {
        /* pm_wave in -32..32; full deflection = PMS depth */
        int64_t delta = ((int64_t)f8 * c->pm_depth[pms] * pm_wave) / (65536LL * 32);
        f8 = (uint32_t)((int64_t)f8 + delta);
    }
    inc = ((f8 << block) >> 9) & 0x1FFFF;
    d = ym_detune[o->dt & 3][kc];
    if (o->dt & 4) inc = (inc - d) & 0x1FFFF;
    else inc = (inc + d) & 0x1FFFF;
    inc = o->mul ? inc * o->mul : inc >> 1;
    o->phase = (o->phase + inc) & 0xFFFFF;
}

void s3k_ym2612_clock(S3kYm2612 *c, int32_t *left, int32_t *right)
{
    unsigned ch, s, am_tri = 0;
    int pm_wave = 0;
    int32_t outl = 0, outr = 0;
    int csm_keyon = 0;
#if S3K_TONGARA_EXTRAS
    if (c->exact) {                                                 /* TONGARA-EXTRAS */
        s3k_ym_exact_clock(&c->exact_chip);
        *left = c->exact_chip.out_l;
        *right = c->exact_chip.out_r;
        return;
    }
#endif

    /* Timer A: counts once per sample, overflow after 1024 - NA samples. */
    if (c->mode27 & 1) {
        if (--c->timer_a_cnt == 0) {
            c->timer_a_cnt = (uint16_t)(1024 - c->timer_a_reg);
            if (c->mode27 & 4) c->status |= 1;
            if ((c->mode27 & 0xC0) == 0x80) csm_keyon = 1;
        }
    }
    /* Timer B: 1/16 prescaler, overflow after (256 - NB) * 16 samples. */
    if (c->mode27 & 2) {
        if (++c->timer_b_pre >= 16) {
            c->timer_b_pre = 0;
            if (--c->timer_b_cnt == 0) {
                c->timer_b_cnt = (uint16_t)(256 - c->timer_b_reg);
                if (c->mode27 & 8) c->status |= 2;
            }
        }
    }
    if (csm_keyon) {
        /* CSM: timer A overflow keys channel 3 operators on, then off */
        for (s = 0; s < 4; ++s) {
            ym_op_keyon(c, &c->op[2][s], ym_chan_kc(c, 2));
            ym_op_keyoff(&c->op[2][s]);
            c->op[2][s].key = 0;
            c->op[2][s].state = S3K_YM_EG_ATTACK;
        }
    }

    /* LFO */
    if (c->lfo_enable) {
        if (++c->lfo_div >= ym_lfo_div[c->lfo_freq]) {
            c->lfo_div = 0;
            c->lfo_step = (c->lfo_step + 1) & 127;
        }
        am_tri = c->lfo_step < 64 ? (unsigned)c->lfo_step * 2 : (unsigned)(127 - c->lfo_step) * 2;
        /* bipolar triangle -32..32 over 128 steps */
        {
            int st = c->lfo_step;
            if (st < 32) pm_wave = st;
            else if (st < 96) pm_wave = 64 - st;
            else pm_wave = st - 128;
        }
    }

    /* Envelope generator: one EG cycle every 3 samples. */
    if (++c->eg_div >= 3) {
        c->eg_div = 0;
        c->eg_cnt = (uint16_t)((c->eg_cnt + 1) & 0xFFF);
        if (c->eg_cnt == 0) c->eg_cnt = 1;
        for (ch = 0; ch < 6; ++ch) {
            for (s = 0; s < 4; ++s) {
                unsigned kc;
                if (ch == 2 && (c->mode27 & 0xC0) && s != 3) {
                    static const unsigned idx[3] = {1, 0, 2}; /* S1->$A9, S3->$A8, S2->$AA */
                    kc = ym_keycode(c->ch3_fnum[idx[s]], c->ch3_block[idx[s]]);
                } else {
                    kc = ym_chan_kc(c, ch);
                }
                ym_eg_step(c, &c->op[ch][s], kc);
            }
        }
    }

    for (ch = 0; ch < 6; ++ch) {
        S3kYmChannel *cc = &c->ch[ch];
        S3kYmOperator *o = c->op[ch];
        unsigned am = am_tri >> ym_ams_shift[cc->ams];
        int32_t s1, s2, s3, s4, fbin, sum;
        unsigned a1 = ym_op_att(c, &o[0], am), a2 = ym_op_att(c, &o[2], am);
        unsigned a3 = ym_op_att(c, &o[1], am), a4 = ym_op_att(c, &o[3], am);
        unsigned p1 = o[0].phase >> 10, p2 = o[2].phase >> 10;
        unsigned p3 = o[1].phase >> 10, p4 = o[3].phase >> 10;

        fbin = cc->fb ? (cc->fb_hist[0] + cc->fb_hist[1]) >> (10 - cc->fb) : 0;
        s1 = ym_op_out(c, (p1 + (unsigned)fbin) & 0x3FF, a1);
        cc->fb_hist[1] = cc->fb_hist[0];
        cc->fb_hist[0] = s1;

        switch (cc->alg) {
        case 0:
            s2 = ym_op_out(c, (p2 + (unsigned)(s1 >> 1)) & 0x3FF, a2);
            s3 = ym_op_out(c, (p3 + (unsigned)(s2 >> 1)) & 0x3FF, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)(s3 >> 1)) & 0x3FF, a4);
            sum = s4; break;
        case 1:
            s2 = ym_op_out(c, p2, a2);
            s3 = ym_op_out(c, (p3 + (unsigned)((s1 + s2) >> 1)) & 0x3FF, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)(s3 >> 1)) & 0x3FF, a4);
            sum = s4; break;
        case 2:
            s2 = ym_op_out(c, p2, a2);
            s3 = ym_op_out(c, (p3 + (unsigned)(s2 >> 1)) & 0x3FF, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)((s1 + s3) >> 1)) & 0x3FF, a4);
            sum = s4; break;
        case 3:
            s2 = ym_op_out(c, (p2 + (unsigned)(s1 >> 1)) & 0x3FF, a2);
            s3 = ym_op_out(c, p3, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)((s2 + s3) >> 1)) & 0x3FF, a4);
            sum = s4; break;
        case 4:
            s2 = ym_op_out(c, (p2 + (unsigned)(s1 >> 1)) & 0x3FF, a2);
            s3 = ym_op_out(c, p3, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)(s3 >> 1)) & 0x3FF, a4);
            sum = s2 + s4; break;
        case 5:
            s2 = ym_op_out(c, (p2 + (unsigned)(s1 >> 1)) & 0x3FF, a2);
            s3 = ym_op_out(c, (p3 + (unsigned)(s1 >> 1)) & 0x3FF, a3);
            s4 = ym_op_out(c, (p4 + (unsigned)(s1 >> 1)) & 0x3FF, a4);
            sum = s2 + s3 + s4; break;
        case 6:
            s2 = ym_op_out(c, (p2 + (unsigned)(s1 >> 1)) & 0x3FF, a2);
            s3 = ym_op_out(c, p3, a3);
            s4 = ym_op_out(c, p4, a4);
            sum = s2 + s3 + s4; break;
        default:
            s2 = ym_op_out(c, p2, a2);
            s3 = ym_op_out(c, p3, a3);
            s4 = ym_op_out(c, p4, a4);
            sum = s1 + s2 + s3 + s4; break;
        }
        if (sum > 8191) sum = 8191;
        if (sum < -8192) sum = -8192;

        if (ch == 5 && c->dac_enable)
            sum = ((int32_t)c->dac_data - 128) << 6; /* 8-bit DAC into 14-bit path */

        if (c->quantize9) sum &= ~31; /* keep the top 9 bits (DAC resolution) */
        if (c->ladder) sum += (sum >= 0) ? 128 : -96; /* approx. crossover step */

        c->chan_out[ch] = sum;
        if (cc->left) outl += sum;
        if (cc->right) outr += sum;

        /* Advance phase generators for the next sample. */
        if (ch == 2 && (c->mode27 & 0xC0)) {
            ym_phase_advance(c, &o[0], c->ch3_fnum[1], c->ch3_block[1], cc->pms, pm_wave);
            ym_phase_advance(c, &o[1], c->ch3_fnum[0], c->ch3_block[0], cc->pms, pm_wave);
            ym_phase_advance(c, &o[2], c->ch3_fnum[2], c->ch3_block[2], cc->pms, pm_wave);
            ym_phase_advance(c, &o[3], cc->fnum, cc->block, cc->pms, pm_wave);
        } else {
            for (s = 0; s < 4; ++s)
                ym_phase_advance(c, &o[s], cc->fnum, cc->block, cc->pms, pm_wave);
        }
    }
    *left = outl;
    *right = outr;
}
