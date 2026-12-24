/*
 * psg.c - project-written SN76489-compatible PSG (Mega Drive VDP variant).
 *
 * Hardware model:
 *  - Input clock 3,579,545 Hz is divided by 16; each resulting tick
 *    decrements the four 10-bit counters. When a tone counter reaches zero
 *    it reloads with its period and its output flips, so a square wave of
 *    clock / (32 * N) Hz results. On the integrated Mega Drive PSG, period 0 behaves as 1.
 *  - Noise: control bits 0-1 select the rate (N = 0x10, 0x20, 0x40 or the
 *    tone 2 period), bit 2 selects white (1) or periodic (0) noise. The
 *    16-bit LFSR shifts each time the noise toggle goes high; feedback for
 *    white noise is bit0 XOR bit3 (Sega tap pattern), for periodic noise
 *    bit0 only (a 1/16 duty pulse). Writing the noise register resets it.
 *  - Attenuation: 4 bits, 2 dB per step, 15 = silent.
 *  - Writes: bit 7 set = latch/data byte (bits 6-4 select register, bits
 *    3-0 low data); bit 7 clear = data byte (6 high bits for tone periods,
 *    otherwise low 4 bits) to the latched register.
 *  - s3k_psg_sample() box-filters (averages) all ticks within one output
 *    sample period, which suppresses most aliasing of high tones.
 */
#include "s3k_psg.h"
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS */

#include <math.h>
#include <string.h>

#define PSG_TICK_RATE (S3K_PSG_CLOCK_NTSC / 16u) /* 223,721 Hz (truncated) */

#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: stems */
unsigned s3k_stem_psg_mask = 15u;                                   /* TONGARA-EXTRAS: stems: every channel heard */
#endif                                                              /* TONGARA-EXTRAS: stems */

void s3k_psg_reset(S3kPsg *p)
{
    int i;
    memset(p, 0, sizeof(*p));
    for (i = 0; i < 4; ++i) p->atten[i] = 15;
    p->lfsr = 0x8000;
    /* Center the unipolar PSG output before mixing. A +/-2048 swing
       approximates the VA4 MD1 balance used by Genesis Plus GX: its
       2800 peak-to-peak channel scale at 150% preamp gives +/-2100.
       This is a reference-based default, not a hardware calibration. */
    for (i = 0; i < 15; ++i)
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
        p->vol[i] = (int32_t)(2100.0 * pow(10.0, -2.0 * i / 20.0) + 0.5);   /* TONGARA-EXTRAS: Genesis Plus GX's: 2800 at 150%, halved */
#else                                                               /* TONGARA-EXTRAS: FM MIX */
        p->vol[i] = (int32_t)(2048.0 * pow(10.0, -2.0 * i / 20.0) + 0.5);
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
    p->vol[15] = 0;
}

void s3k_psg_write(S3kPsg *p, uint8_t v)
{
    unsigned r;
    if (v & 0x80) {
        p->latch = (v >> 4) & 7;
        r = p->latch;
        if (r & 1) p->atten[r >> 1] = v & 15;
        else if (r == 6) { p->period[3] = v & 7; p->lfsr = 0x8000; }
        else p->period[r >> 1] = (uint16_t)((p->period[r >> 1] & 0x3F0) | (v & 15));
    } else {
        r = p->latch;
        if (r & 1) p->atten[r >> 1] = v & 15;
        else if (r == 6) { p->period[3] = v & 7; p->lfsr = 0x8000; }
        else p->period[r >> 1] = (uint16_t)((p->period[r >> 1] & 15) | ((unsigned)(v & 0x3F) << 4));
    }
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: stems */
    for (r = 0; r < 4; ++r)                                         /* TONGARA-EXTRAS: stems: one left out is silent */
        if (!(s3k_stem_psg_mask >> r & 1u)) p->atten[r] = 15;       /* TONGARA-EXTRAS: stems */
#endif                                                              /* TONGARA-EXTRAS: stems */
}

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX                             /* TONGARA-EXTRAS: FM MIX */
/* TONGARA-EXTRAS: FM MIX. At rate 3 the chip clocks the noise with tone 2's own flips, */
/* TONGARA-EXTRAS: so the two stay in step (Genesis Plus GX starts the noise on tone 2's counter). */
static void tone2_noise(S3kPsg *p)                                  /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    p->output[3] ^= 1;                                              /* TONGARA-EXTRAS: FM MIX */
    if (p->output[3]) {                                             /* TONGARA-EXTRAS: FM MIX */
        unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1);   /* TONGARA-EXTRAS: FM MIX */
        p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15));          /* TONGARA-EXTRAS: FM MIX */
    }                                                               /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */

static void psg_tick(S3kPsg *p)
{
    int i;
    for (i = 0; i < 3; ++i) {
        if (p->counter[i] == 0 || --p->counter[i] == 0) {
            p->counter[i] = p->period[i] ? p->period[i] : 1;
            p->output[i] ^= 1;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX                             /* TONGARA-EXTRAS: FM MIX */
            if (i == 2 && (p->period[3] & 3) == 3) tone2_noise(p);   /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
        }
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX                             /* TONGARA-EXTRAS: FM MIX */
    if ((p->period[3] & 3) == 3) return;                            /* TONGARA-EXTRAS: FM MIX: clocked above */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
    if (p->counter[3] == 0 || --p->counter[3] == 0) {
        unsigned rate = p->period[3] & 3;
        p->counter[3] = rate == 3 ? (p->period[2] ? p->period[2] : 1) : (uint16_t)(0x10u << rate);
        p->output[3] ^= 1; /* noise toggle; LFSR shifts on the rising edge */
        if (p->output[3]) {
            unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1);
            p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15));
        }
    }
}

#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
/* TONGARA-EXTRAS: FM MIX's level: each channel 0 or the full swing, */
/* TONGARA-EXTRAS: as the chip's own output (the DC blocker follows). */
static int32_t one_sided_level(const S3kPsg *p)                     /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    int i;                                                          /* TONGARA-EXTRAS: FM MIX */
    int32_t s = 0;                                                  /* TONGARA-EXTRAS: FM MIX */
    for (i = 0; i < 3; ++i) s += p->output[i] ? 2 * p->vol[p->atten[i]] : 0;   /* TONGARA-EXTRAS: FM MIX */
    s += (p->lfsr & 1) ? 2 * p->vol[p->atten[3]] : 0;               /* TONGARA-EXTRAS: FM MIX */
    return s;                                                       /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX                             /* TONGARA-EXTRAS: FM MIX */
#define PSG_TICK_MC 240u                                            /* TONGARA-EXTRAS: FM MIX: 15 x 16 */
static int32_t level_now(const S3kPsg *p)                           /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    int i;                                                          /* TONGARA-EXTRAS: FM MIX */
    int32_t s = 0;                                                  /* TONGARA-EXTRAS: FM MIX */
    if (p->one_sided) return one_sided_level(p);                    /* TONGARA-EXTRAS: FM MIX */
    for (i = 0; i < 3; ++i) s += p->output[i] ? p->vol[p->atten[i]] : -p->vol[p->atten[i]];   /* TONGARA-EXTRAS: FM MIX */
    s += (p->lfsr & 1) ? p->vol[p->atten[3]] : -p->vol[p->atten[3]];   /* TONGARA-EXTRAS: FM MIX */
    return s;                                                       /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */

static void apply_oldest(S3kPsg *p)                                 /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    s3k_psg_write(p, p->queued_value[p->queued_from]);              /* TONGARA-EXTRAS: FM MIX */
    p->queued_from = (uint8_t)((p->queued_from + 1u) & 63u);        /* TONGARA-EXTRAS: FM MIX */
    p->queued_count--;                                              /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */

void s3k_psg_write_at(S3kPsg *p, uint8_t v, uint64_t mc)            /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    if (!p->queued_count && mc <= p->tick_mc) {                     /* TONGARA-EXTRAS: FM MIX: before the next tick */
        s3k_psg_write(p, v);                                        /* TONGARA-EXTRAS: FM MIX */
        return;                                                     /* TONGARA-EXTRAS: FM MIX */
    }                                                               /* TONGARA-EXTRAS: FM MIX */
    if (p->queued_count == 64u) apply_oldest(p);                    /* TONGARA-EXTRAS: FM MIX: (no room: the oldest now) */
    unsigned k = (p->queued_from + p->queued_count++) & 63u;        /* TONGARA-EXTRAS: FM MIX */
    p->queued_mc[k] = mc;                                           /* TONGARA-EXTRAS: FM MIX */
    p->queued_value[k] = v;                                         /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */

int32_t s3k_psg_sample_to(S3kPsg *p, uint64_t until_mc)             /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    int64_t acc = 0;                                                /* TONGARA-EXTRAS: FM MIX */
    unsigned n = 0;                                                 /* TONGARA-EXTRAS: FM MIX */
    for (; p->tick_mc < until_mc; p->tick_mc += PSG_TICK_MC, n++) { /* TONGARA-EXTRAS: FM MIX */
        while (p->queued_count && p->queued_mc[p->queued_from] <= p->tick_mc) apply_oldest(p);   /* TONGARA-EXTRAS: FM MIX */
        psg_tick(p);                                                /* TONGARA-EXTRAS: FM MIX */
        acc += level_now(p);                                        /* TONGARA-EXTRAS: FM MIX */
    }                                                               /* TONGARA-EXTRAS: FM MIX */
    return n ? (int32_t)(acc / (int64_t)n) : level_now(p);          /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */

void s3k_psg_untimed(S3kPsg *p)                                     /* TONGARA-EXTRAS: FM MIX */
{                                                                   /* TONGARA-EXTRAS: FM MIX */
    while (p->queued_count) apply_oldest(p);                        /* TONGARA-EXTRAS: FM MIX */
}                                                                   /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */

int32_t s3k_psg_sample(S3kPsg *p, unsigned output_rate)
{
    int64_t acc = 0;
    unsigned n = 0;
    if (output_rate == 0) return 0;
    /* fractional tick accumulator: add PSG_TICK_RATE per sample,
       run one tick per output_rate units */
    p->frac += PSG_TICK_RATE;
    while (p->frac >= output_rate) {
        int i;
        int32_t s = 0;
        p->frac -= output_rate;
        psg_tick(p);
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
        if (p->one_sided) {                                         /* TONGARA-EXTRAS: FM MIX */
            s = one_sided_level(p);                                 /* TONGARA-EXTRAS: FM MIX */
        } else {                                                    /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
        for (i = 0; i < 3; ++i) s += p->output[i] ? p->vol[p->atten[i]] : -p->vol[p->atten[i]];
        s += (p->lfsr & 1) ? p->vol[p->atten[3]] : -p->vol[p->atten[3]];
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
        }                                                           /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
        acc += s;
        ++n;
    }
    if (n == 0) {
        int i;
        int32_t s = 0;
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
        if (p->one_sided) {                                         /* TONGARA-EXTRAS: FM MIX */
            s = one_sided_level(p);                                 /* TONGARA-EXTRAS: FM MIX */
        } else {                                                    /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
        for (i = 0; i < 3; ++i) s += p->output[i] ? p->vol[p->atten[i]] : -p->vol[p->atten[i]];
        s += (p->lfsr & 1) ? p->vol[p->atten[3]] : -p->vol[p->atten[3]];
#if S3K_TONGARA_EXTRAS                                              /* TONGARA-EXTRAS: FM MIX */
        }                                                           /* TONGARA-EXTRAS: FM MIX */
#endif                                                              /* TONGARA-EXTRAS: FM MIX */
        return s;
    }
    return (int32_t)(acc / (int64_t)n);
}
