/*
 * audio_mix.c - YM2612 + PSG mixer/resampler for s3k-c.
 *
 * The YM2612 runs at its native rate (clock/144, ~53,267 Hz); the host rate
 * is reached by linear interpolation between consecutive native samples.
 * The PSG is sampled directly at the host rate (it box-filters internally).
 *
 * Levels: full-scale FM channels peak at about +/-8191; the centered
 * PSG channel swing is +/-2048 at 0 dB. Dreamcast port (R57): the final gain
 * is 3/4 (was 3/8, +6 dB) - TVs found the port quiet. Measured: the loudest
 * song (0B) peaks at -3.0 dBFS, the loudest effect stem at -14.4 dBFS, so
 * music plus effects summed on the AICA stays below full scale. Music, effect
 * stems and live synthesis all come through here, so their balance is kept.
 * A final clamp protects against unexpected summed peaks.
 */
#include "s3k_audio_mix.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS: (DC_LIVE_SEPARATE) */

#include <string.h>
#include <math.h>   /* TONGARA-EXTRAS: anti-fold: the sinc's weights */
#if DC_SFX_WORKER
void (*s3k_audio_mix_yield)(void);   /* TONGARA-EXTRAS: called between s3k_audio_mix_add_frame's blocks (DC_SFX_WORKER: the effects' thread gives way) */
#endif
#ifdef DC_LATE_LOG
#include <arch/timer.h>
unsigned s3k_lt_ym,s3k_lt_psg,s3k_lt_ymsamples,s3k_lt_mix,s3k_lt_calls,s3k_lt_fastus,s3k_lt_slowus,s3k_lt_slowwhy;   /* TEST ONLY: the chip's and the PSG's time, and the chip's samples */
#endif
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

#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: main's sound path (src/audio_mix.c with FM MIX, and src/dcrsdk_fm_mix.c's output),
 * so live sound on the Dreamcast is what the recordings and the music were made with. */

/* A second order low-pass at 16 kHz on the YM2612's own rate (53,267 Hz): flat to 10 kHz, -17 dB
 * at 22,050 Hz, so what lies above the host rate's limit does not fold back down as hiss. */
/* TONGARA-EXTRAS: in double precision, exactly as SEPARATE's effects mixer has it (src/audio_mix.c),
 * so the Dreamcast's live sound is SEPARATE's sample for sample. */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_lowpass(s3k_mix_real *z, int32_t in)
{
    static const s3k_mix_real b0 = 0.392123, b1 = 0.784246, a1 = 0.372309, a2 = 0.196184;
    s3k_mix_real x = (s3k_mix_real)in;
    s3k_mix_real out = b0 * x + z[0];
    z[0] = b1 * x - a1 * out + z[1];
    z[1] = b0 * x - a2 * out;
    return (int32_t)out;
}

/* A short linear-phase filter, 3 samples' delay: taps[0] on the middle of its 7 samples, taps[1]
 * to taps[3] on each pair further out. */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_fir7(s3k_mix_real *z, int32_t in, const s3k_mix_real taps[4])
{
    int k;
    for (k = 6; k > 0; k--) z[k] = z[k - 1];
    z[0] = (s3k_mix_real)in;
    return (int32_t)(taps[0] * z[3] + taps[1] * (z[2] + z[4]) + taps[2] * (z[1] + z[5]) + taps[3] * (z[0] + z[6]));
}

/* The treble as Genesis Plus GX's band-limited synthesis takes it down, and the PSG's as it keeps
 * it (main's taps, fitted there by least squares). */
static const s3k_mix_real main_treble_as_gpgx[4] = { 0.96520, -0.04083, 0.04084, 0.01740 };
static const s3k_mix_real main_psg_as_gpgx[4] = { 1.27247, -0.19299, 0.07724, -0.02049 };
#if DC_FIR_WHOLE
/* TONGARA-EXTRAS: main_fir7 summed in whole numbers: the taps times 2^30, rounded (each off by at most 2^-31), on whole
   samples. That sum, over 2^30, is within 7 x most x 2^-31 of the double sum (its own rounding far under 2^-40 of it):
   in 2^30 units under 4 x most + 2. Further than that from a whole number, both truncate the same way; nearer, the
   double sum itself. */
/* TONGARA-EXTRAS: a tap (under 2^31) by a sum of two samples, one 32 x 32 multiply to 64 bits (the SH4's dmuls.l, where
   64 x 64 bits is a long library sum). The samples' sum is taken in 32 bits: whole where it is used (the samples under
   2^24 there), and where it wraps (larger samples) the double sum is used instead. */
#define MUL32(t, a) ((int64_t)(int32_t)(t) * (int64_t)(int32_t)(a))
#define SUM32(a, b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define Q30(t) ((int64_t)((t) * 1073741824.0 + ((t) < 0 ? -0.5 : 0.5)))
static const int64_t main_psg_q[4] = { Q30(1.27247), Q30(-0.19299), Q30(0.07724), Q30(-0.02049) };   /* main_psg_as_gpgx's */
#undef Q30
S3K_HOT static inline __attribute__((always_inline)) int32_t main_fir7_whole(s3k_mix_real *z, int32_t in, const int64_t q[4],
                                                                             const s3k_mix_real taps[4])
{
    int32_t k[7];
    uint32_t most = 0;
    for (int i = 6; i > 0; i--) z[i] = z[i - 1];
    z[0] = (s3k_mix_real)in;
    for (int i = 0; i < 7; i++) {
        k[i] = (int32_t)z[i];
        const uint32_t a = k[i] < 0 ? 0u - (uint32_t)k[i] : (uint32_t)k[i];
        if (a > most) most = a;
    }
    const int64_t sum = MUL32(q[0], k[3]) + MUL32(q[1], SUM32(k[2], k[4])) + MUL32(q[2], SUM32(k[1], k[5])) + MUL32(q[3], SUM32(k[0], k[6]));
    const uint32_t frac = (uint32_t)sum & 0x3fffffffu, edge = 4u * most + 2u;
    if (most < (1u << 24) && frac > edge && frac < 0x40000000u - edge)
        return (int32_t)((sum >> 30) + (sum < 0));   /* (truncated towards 0: a negative one up) */
    return (int32_t)(taps[0] * z[3] + taps[1] * (z[2] + z[4]) + taps[2] * (z[1] + z[5]) + taps[3] * (z[0] + z[6]));
}
#endif

S3K_HOT static int16_t main_clamp16(int64_t v)
{
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (int16_t)v;
}

/* The Dreamcast's processor has no 64-bit divide: each one is a slow library call. These give
 * exactly what C's 64-bit division gives (rounding towards zero), with shifts and 32-bit sums. */
S3K_HOT static int32_t main_times3_over8(int64_t s)                  /* s * 3 / 8 */
{
    if (s > 0x2aaaaaa0 || s < -0x2aaaaaa0) return (int32_t)(s * 3 / 8);   /* never in practice: kept exact */
    int32_t t = (int32_t)s * 3;
    return (t + ((t >> 31) & 7)) >> 3;
}
static int64_t main_over_leak(int64_t n, uint32_t leak)      /* n / leak, leak under 65536 */
{
    uint64_t u = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    if (u >> 47) return n / (int64_t)leak;                   /* never in practice: kept exact */
    uint32_t hi = (uint32_t)(u >> 16), q1 = hi / leak, r1 = hi % leak;
    uint32_t q2 = ((r1 << 16) | (uint32_t)(u & 0xffffu)) / leak;
    int64_t q = (int64_t)(((uint64_t)q1 << 16) + q2);
    return n < 0 ? -q : q;
}
/* TONGARA-EXTRAS: Dreamcast: x / d exactly, d 2 or more, with a multiply in place of the divide (about 50
 * cycles each on its processor). magic is 2^32 / d rounded down, so the first guess is the answer or one
 * under it, and the remainder says which. */
static uint32_t main_magic(uint32_t d) { return (uint32_t)(((uint64_t)1 << 32) / d); }
S3K_HOT static inline __attribute__((always_inline)) uint32_t main_div(uint32_t x, uint32_t d, uint32_t magic)
{
    uint32_t q = (uint32_t)(((uint64_t)x * magic) >> 32);
    if (x - q * d >= d) q++;
    return q;
}
S3K_HOT static inline __attribute__((always_inline)) int64_t main_over_leak_fast(int64_t n, uint32_t leak, uint32_t magic)   /* main_over_leak's, leak 2 or more */
{
    uint64_t u = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    if (u >> 47) return n / (int64_t)leak;                   /* never in practice: kept exact */
    uint32_t hi = (uint32_t)(u >> 16), q1 = main_div(hi, leak, magic), r1 = hi - q1 * leak;
    uint32_t q2 = main_div((r1 << 16) | (uint32_t)(u & 0xffffu), leak, magic);
    int64_t q = (int64_t)(((uint64_t)q1 << 16) + q2);
    return n < 0 ? -q : q;
}
S3K_HOT static int64_t main_over_65536(int64_t n)                    /* n / 65536 */
{
    return n < 0 ? -(int64_t)(((uint64_t)0 - (uint64_t)n) >> 16) : n >> 16;
}
/* TONGARA-EXTRAS: x / 3 exactly as C's (towards zero), every 32-bit x: by the reciprocal, one 32 x 32 multiply (the
   SH4 has no divide; the compiler's is a library call) */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_div3(int32_t x)
{
    return (int32_t)(((int64_t)x * 0x55555556) >> 32) + (x < 0);
}
#if DC_BLOCK32
/* TONGARA-EXTRAS: the DC blocker's running total in two 32-bit halves (the Dreamcast's processor has no 64-bit
   sums): total = hi x 65536 + lo, lo 0 to 65535. Each step gives exactly what the 64-bit one gives. The total
   over leak in one divide: 65536 is a x leak + b, so hi x 65536 + lo over leak is hi x a plus (hi x b + lo)
   over leak, whole parts. */
typedef struct { int32_t hi, lo; } main_dc32;
static int main_dc32_ok(uint32_t leak)                    /* the halves' sums stay in 32 bits for this leak */
{
    return leak > 256u && 65536u % leak <= 380u;   /* (over 256: main_host_run's 2^40 / leak is in 32 bits) */
}
static int main_dc32_load(main_dc32 *d, int64_t n)          /* 0: too far out for the halves (never in practice) */
{
    d->hi = d->lo = 0;
    if (n >= ((int64_t)1 << 38) || n <= -((int64_t)1 << 38)) return 0;   /* (a block's 32 steps stay under 2^40) */
    d->lo = (int32_t)((uint64_t)n & 0xffffu);
    d->hi = (int32_t)((n - d->lo) / 65536);
    return 1;
}
static int64_t main_dc32_total(const main_dc32 *d) { return (int64_t)d->hi * 65536 + d->lo; }
/* TONGARA-EXTRAS: main_dc32_step with 65536 = a x leak + b worked out by the caller, once (not a divide every step) */
S3K_HOT static inline __attribute__((always_inline)) int16_t main_dc32_step_ab(main_dc32 *d, int32_t dv, uint32_t leak, uint32_t magic,
                                                                               const uint32_t a, const uint32_t b)
{
    int32_t hi = d->hi, lo = d->lo;
    if (hi >= 0) {                                            /* total - total / leak + dv x 65536 */
        const uint32_t q = (uint32_t)hi * a + main_div((uint32_t)hi * b + (uint32_t)lo, leak, magic);
        hi += dv - (int32_t)(q >> 16); lo -= (int32_t)(q & 0xffffu);
        if (lo < 0) { lo += 65536; hi--; }
    } else {                                                  /* the same on the total's size, the sign put back */
        const uint32_t uh = lo ? (uint32_t)(-1 - hi) : 0u - (uint32_t)hi, ul = lo ? 65536u - (uint32_t)lo : 0u;
        const uint32_t q = uh * a + main_div(uh * b + ul, leak, magic);
        hi += dv + (int32_t)(q >> 16); lo += (int32_t)(q & 0xffffu);
        if (lo >= 65536) { lo -= 65536; hi++; }
    }
    d->hi = hi; d->lo = lo;
    const int32_t o = hi >= 0 || !lo ? hi : hi + 1;          /* total / 65536, towards zero */
    return (int16_t)(o > 32767 ? 32767 : o < -32768 ? -32768 : o);
}
S3K_HOT static inline __attribute__((always_inline)) int16_t main_dc32_step(main_dc32 *d, int32_t dv, uint32_t leak, uint32_t magic)
{
    const uint32_t a = 65536u / leak, b = 65536u - a * leak;  /* (constants: leak is the same every call) */
    return main_dc32_step_ab(d, dv, leak, magic, a, b);
}
#if DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
/* TONGARA-EXTRAS: Dreamcast: the tight host loop's samples (s3k_audio_mix_add_frame, DC_HOST_TIGHT) for one side in
   SH4 assembly, from sample i on, while each takes the common path: the sinc sum sure of its rounding (its tie
   outside the edge), its gain step in 32 bits (|s32| at most 0x2aaaaaa0). It stops at the first that doesn't (i
   left there, for the C to work out), or at n. Every step is the C's below, in its order: the 32 products summed by
   mac.l, the rounding, the gain and its clamp, the divide by 3, the DC blocker's step in halves (both signs), its
   clamp, and the mix into the output with its clamp (into the right too when twin). */
typedef struct {
    const int32_t *const *wr; const uint16_t *xo; int32_t edge; uint32_t leak, magic, a, b; const int32_t *x0;   /* 0 to 28 */
    uint32_t c40, lim, k3; int32_t max, min; uint32_t c65536, c65535, twin;                                    /* 32 to 60 */
    int32_t hi, lo, din; int16_t *o; uint32_t i, n;                                                             /* 64 to 84 */
    float low, high;                                                                                            /* 88, 92: a half less and more the float sum's largest error */
    int32_t whole; const int32_t *xw;                                                                          /* 96, 100: from a row of singles to its whole weights; the whole samples */
} main_host_run_t;
extern void main_host_run(main_host_run_t *p) __asm__("main_host_run");
#define HR_MAC4 "mac.l @r2+,@r3+\n\t" "mac.l @r2+,@r3+\n\t" "mac.l @r2+,@r3+\n\t" "mac.l @r2+,@r3+\n\t"
#define HR_EXACT \
        "clrs\n\t" "clrmac\n\t" HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 \
        "sts mach,r11\n\t" "sts macl,r12\n\t" \
        /* the tie: (ql & 0x7fffffff) - 2^30, outside the edge or not sure */ \
        "mov r12,r13\n\t" "shll r13\n\t" "shlr r13\n\t" "mov.l @(32,r4),r1\n\t" "sub r1,r13\n\t" \
        "mov.l @(8,r4),r2\n\t" "cmp/gt r2,r13\n\t" "bt 2f\n\t" "neg r2,r2\n\t" "cmp/gt r13,r2\n\t" "bt 2f\n\t" "bra 99f\n\t" "nop\n" \
        "2:\n\t" \
        /* s32 = (q + 2^30) >> 31 from the halves */ \
        "clrt\n\t" "addc r1,r12\n\t" "mov #0,r0\n\t" "addc r0,r11\n\t" "shll r11\n\t" "shll r12\n\t" "movt r0\n\t" "or r0,r11\n\t"
#ifndef DC_FOLD_FLOAT
#define DC_FOLD_FLOAT 1   /* TONGARA-EXTRAS: the 32 products in single precision where that rounds the same for sure (0: in whole numbers) */
#endif
#if DC_FOLD_FLOAT
#define HR_F4 "fmac fr0,fr1,fr4\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr1\n\t" "fmac fr0,fr2,fr5\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr2\n\t" \
              "fmac fr0,fr1,fr6\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr1\n\t" "fmac fr0,fr2,fr7\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr2\n\t"
#define HR_DOT \
        /* the weights wr[i] (r2) and the samples x0 + xo[i] (r3) */ \
        "mov.l @(0,r4),r1\n\t" "mov r5,r0\n\t" "shll2 r0\n\t" "mov.l @(r0,r1),r2\n\t" \
        "mov.l @(4,r4),r1\n\t" "mov r5,r0\n\t" "add r0,r0\n\t" "mov.w @(r0,r1),r3\n\t" "extu.w r3,r3\n\t" \
        "shll2 r3\n\t" "mov.l @(28,r4),r1\n\t" "add r1,r3\n\t" \
        /* the 32 products in single precision, four sums in turn; each load placed to land as it is needed */ \
        "fldi0 fr4\n\t" "fmov.s @r3+,fr1\n\t" "fldi0 fr5\n\t" "fmov.s @r2+,fr0\n\t" "fldi0 fr6\n\t" "fmov.s @r3+,fr2\n\t" "fldi0 fr7\n\t" \
        HR_F4 HR_F4 HR_F4 HR_F4 HR_F4 HR_F4 HR_F4 \
        "fmac fr0,fr1,fr4\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr1\n\t" "fmac fr0,fr2,fr5\n\t" "fmov.s @r2+,fr0\n\t" "fmov.s @r3+,fr2\n\t" \
        "fmac fr0,fr1,fr6\n\t" "fmov.s @r2+,fr0\n\t" "fadd fr5,fr4\n\t" "fmac fr0,fr2,fr7\n\t" "fadd fr7,fr6\n\t" "fadd fr6,fr4\n\t" \
        /* rounded to the nearest: its whole part (r11) and what is left; near a half (within the sum's largest error) not \
           sure: the C's exact sum */ \
        "ftrc fr4,fpul\n\t" "fcmp/gt fr4,fr10\n\t" "sts fpul,r11\n\t" "float fpul,fr3\n\t" "subc r0,r0\n\t" "fsub fr3,fr4\n\t" \
        "add r0,r0\n\t" "fabs fr4\n\t" "add #1,r0\n\t" "fcmp/gt fr4,fr8\n\t" "bt 3f\n\t" \
        "fcmp/gt fr9,fr4\n\t" "bt/s 3f\n\t" "add r0,r11\n\t" \
        /* the exact sum: the same row's whole weights (that far from the singles) by the whole samples */ \
        "mov r4,r1\n\t" "add #96,r1\n\t" "mov.l @r1+,r3\n\t" "mov.l @r1,r13\n\t" \
        "mov.l @(0,r4),r1\n\t" "mov r5,r0\n\t" "shll2 r0\n\t" "mov.l @(r0,r1),r2\n\t" "add r3,r2\n\t" \
        "mov.l @(4,r4),r1\n\t" "mov r5,r0\n\t" "add r0,r0\n\t" "mov.w @(r0,r1),r3\n\t" "extu.w r3,r3\n\t" \
        "shll2 r3\n\t" "add r13,r3\n\t" \
        HR_EXACT \
        "3:\n\t" \

#else
#define HR_DOT \
        /* the weights wr[i] (r2) and the samples x0 + xo[i] (r3) */ \
        "mov.l @(0,r4),r1\n\t" "mov r5,r0\n\t" "shll2 r0\n\t" "mov.l @(r0,r1),r2\n\t" \
        "mov.l @(4,r4),r1\n\t" "mov r5,r0\n\t" "add r0,r0\n\t" "mov.w @(r0,r1),r3\n\t" "extu.w r3,r3\n\t" \
        "shll2 r3\n\t" "mov.l @(28,r4),r1\n\t" "add r1,r3\n\t" \
        "clrs\n\t" "clrmac\n\t" HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 HR_MAC4 \
        "sts mach,r11\n\t" "sts macl,r12\n\t" \
        /* the tie: (ql & 0x7fffffff) - 2^30, outside the edge or not sure */ \
        "mov r12,r13\n\t" "shll r13\n\t" "shlr r13\n\t" "mov.l @(32,r4),r1\n\t" "sub r1,r13\n\t" \
        "mov.l @(8,r4),r2\n\t" "cmp/gt r2,r13\n\t" "bt 2f\n\t" "neg r2,r2\n\t" "cmp/gt r13,r2\n\t" "bt 2f\n\t" "bra 99f\n\t" "nop\n" \
        "2:\n\t" \
        /* s32 = (q + 2^30) >> 31 from the halves */ \
        "clrt\n\t" "addc r1,r12\n\t" "mov #0,r0\n\t" "addc r0,r11\n\t" "shll r11\n\t" "shll r12\n\t" "movt r0\n\t" "or r0,r11\n\t" \

#endif
/* TONGARA-EXTRAS: Dreamcast: the next sample's weights asked for ahead, their four lines spread over this one's sums, so that
   its products don't stand waiting for them (r12, then FPUL, holds the place; wr[n] is a row too). 0: not */
#ifndef DC_FOLD_AHEAD
#define DC_FOLD_AHEAD 1
#endif
#if DC_FOLD_AHEAD
#define HR_NEXT1 "mov.l @(0,r4),r1\n\t" "mov r5,r0\n\t" "shll2 r0\n\t" "add #4,r0\n\t" "mov.l @(r0,r1),r12\n\t" "pref @r12\n\t" "add #32,r12\n\t"
#define HR_NEXT2 "pref @r12\n\t" "add #32,r12\n\t"
#define HR_NEXT3 "pref @r12\n\t" "add #32,r12\n\t" "lds r12,fpul\n\t"
#define HR_NEXT4 "sts fpul,r0\n\t" "pref @r0\n\t"
#else
#define HR_NEXT1
#define HR_NEXT2
#define HR_NEXT3
#define HR_NEXT4
#endif
/* r held to 16 bits signed (r0 used): most are already */
#define HR_SAT(r) "exts.w " r ",r0\n\t" "cmp/eq " r ",r0\n\t" "bt 81f\n\t" "shll " r "\n\t" "subc " r "," r "\n\t" "mov.l @(44,r4),r0\n\t" "xor r0," r "\n" "81:\n\t"
__asm__(".pushsection .text.main_host_run,\"ax\"\n\t.align 2\n\t.global main_host_run\nmain_host_run:\n\t"
        "mov.l r8,@-r15\n\t" "mov.l r9,@-r15\n\t" "mov.l r10,@-r15\n\t" "mov.l r11,@-r15\n\t"
        "mov.l r12,@-r15\n\t" "mov.l r13,@-r15\n\t" "mov.l r14,@-r15\n\t"
        "sts fpscr,r0\n\t" "mov.l r0,@-r15\n\t" "mov #24,r1\n\t" "shll16 r1\n\t" "or r1,r0\n\t" "xor r1,r0\n\t" "lds r0,fpscr\n\t"   /* single precision, whatever it was */
        "mov r4,r1\n\t" "add #64,r1\n\t"
        "mov.l @(0,r1),r8\n\t" "mov.l @(4,r1),r9\n\t" "mov.l @(8,r1),r10\n\t" "mov.l @(12,r1),r7\n\t"
        "mov.l @(16,r1),r5\n\t" "mov.l @(20,r1),r6\n\t"
        "add #24,r1\n\t" "fmov.s @r1+,fr8\n\t" "fmov.s @r1+,fr9\n\t" "fldi0 fr10\n\t"
        "cmp/hs r6,r5\n\t" "bf 1f\n\t" "bra 99f\n\t" "nop\n"
        "1:\n\t"
HR_DOT
        HR_NEXT1
        /* g = (3 s32 + (negative ? 7 : 0)) >> 3, clamped (3 s32 is in 32 bits: the samples are under 2^26, their sum under
           2^27); v = (g x 8) / 3 */
        "mov r11,r13\n\t" "add r11,r13\n\t" "add r11,r13\n\t" "cmp/pz r13\n\t" "bt 5f\n\t" "add #7,r13\n"
        "5:\n\t" "shar r13\n\t" "shar r13\n\t" "shar r13\n\t"
        HR_SAT("r13")
        HR_NEXT2
        "shll2 r13\n\t" "mov.l @(40,r4),r1\n\t" "shll r13\n\t" "dmuls.l r13,r1\n\t" "mov.l @(20,r4),r2\n\t" "mov.l @(24,r4),r3\n\t"   /* a, b */
        "sts mach,r14\n\t" "shll r13\n\t" "mov #0,r0\n\t" "addc r0,r14\n\t"
        "mov r14,r11\n\t" "sub r10,r11\n\t" "mov r14,r10\n\t"          /* dv (r11), din = v */
        "mov.l @(16,r4),r1\n\t"                                          /* 2^40 / leak, rounded up: times n, over 2^40, n / leak exactly (n under 2^31) */
        HR_NEXT3
        "cmp/pz r8\n\t" "bf 20f\n\t"
        /* hi 0 or more: q = hi a + (hi b + lo) / leak */
        "mul.l r8,r3\n\t" "sts macl,r12\n\t" "add r9,r12\n\t"
        "dmulu.l r12,r1\n\t" "sts mach,r13\n\t" "mul.l r8,r2\n\t" "shlr8 r13\n\t" "sts macl,r0\n\t" "add r0,r13\n\t"
        "mov r13,r0\n\t" "shlr16 r0\n\t" "add r11,r8\n\t" "sub r0,r8\n\t"
        "extu.w r13,r0\n\t" "sub r0,r9\n\t"
        "cmp/pz r9\n\t" "bt 30f\n\t" "mov.l @(52,r4),r1\n\t" "add r1,r9\n\t" "bra 30f\n\t" "add #-1,r8\n"
        /* hi under 0: the same on the total's size, the sign put back */
        "20:\n\t" "tst r9,r9\n\t" "bt 21f\n\t"
        "mov #-1,r12\n\t" "sub r8,r12\n\t" "mov.l @(52,r4),r14\n\t" "bra 22f\n\t" "sub r9,r14\n"
        "21:\n\t" "neg r8,r12\n\t" "mov #0,r14\n"
        "22:\n\t" "mul.l r12,r3\n\t" "sts macl,r0\n\t" "add r0,r14\n\t"
        "dmulu.l r14,r1\n\t" "sts mach,r13\n\t" "mul.l r12,r2\n\t" "shlr8 r13\n\t" "sts macl,r0\n\t" "add r0,r13\n\t"
        "mov r13,r0\n\t" "shlr16 r0\n\t" "add r11,r8\n\t" "add r0,r8\n\t"
        "extu.w r13,r0\n\t" "add r0,r9\n\t"
        "mov.l @(56,r4),r1\n\t" "cmp/hi r1,r9\n\t" "bf 30f\n\t" "mov.l @(52,r4),r1\n\t" "sub r1,r9\n\t" "add #1,r8\n"
        /* total / 65536 towards zero, clamped: s (r13); into the output, clamped */
        "30:\n\t" "mov r8,r13\n\t" "cmp/pz r8\n\t" "bt 31f\n\t" "tst r9,r9\n\t" "bt 31f\n\t" "add #1,r13\n"
        "31:\n\t"
        HR_SAT("r13")
        HR_NEXT4
        "mov.w @r7,r3\n\t" "mov.l @(60,r4),r2\n\t" "add r13,r3\n\t" HR_SAT("r3") "tst r2,r2\n\t" "mov.w r3,@r7\n\t" "bt/s 32f\n\t" "add #2,r7\n\t"
        "mov.w @r7,r3\n\t" "add r13,r3\n\t" HR_SAT("r3") "mov.w r3,@r7\n"
        "32:\n\t" "add #1,r5\n\t" "cmp/hs r6,r5\n\t" "bt/s 99f\n\t" "add #2,r7\n\t" "bra 1b\n\t" "nop\n"
        "99:\n\t" "mov r4,r1\n\t" "add #64,r1\n\t"
        "mov.l r8,@(0,r1)\n\t" "mov.l r9,@(4,r1)\n\t" "mov.l r10,@(8,r1)\n\t" "mov.l r7,@(12,r1)\n\t" "mov.l r5,@(16,r1)\n\t"
        "mov.l @r15+,r0\n\t" "lds r0,fpscr\n\t"
        "mov.l @r15+,r14\n\t" "mov.l @r15+,r13\n\t" "mov.l @r15+,r12\n\t" "mov.l @r15+,r11\n\t"
        "mov.l @r15+,r10\n\t" "mov.l @r15+,r9\n\t" "rts\n\t" "mov.l @r15+,r8\n\t" ".popsection\n");
#undef HR_MAC4
#undef HR_SAT
#endif
#endif
#endif

#if S3K_DC_MAIN_SOUND && DC_ANTI_FOLD && DC_FOLD_WHOLE && DC_SIDE_STILL && DC_HOST_TIGHT
static void main_fold_sum_fill(void);   /* TONGARA-EXTRAS */
#endif
void s3k_audio_mix_init(S3kAudioMix *m, unsigned rate)
{
#if S3K_DC_MAIN_SOUND && DC_ANTI_FOLD && DC_FOLD_WHOLE && DC_SIDE_STILL && DC_HOST_TIGHT
    main_fold_sum_fill();   /* TONGARA-EXTRAS: DC_SIDE_STILL's weight totals here, not on a sound's first frame */
#endif
    memset(m, 0, sizeof(*m));
    if (rate == 0) rate = 44100;
    m->rate = rate;
    s3k_ym2612_reset(&m->ym);
    s3k_psg_reset(&m->psg);
    m->step = ((uint64_t)S3K_YM2612_CLOCK_NTSC << 32) / ((uint64_t)S3K_YM2612_CLOCKS_PER_SAMPLE * rate);
    m->pos = 0;
}

static int16_t mix_clamp(int32_t v)
{
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (int16_t)v;
}

void s3k_audio_mix_render(S3kAudioMix *m, int16_t *out, unsigned frames)
{
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: main's path. The PSG at the YM2612's own rate, added before the filters, so
     * both reach the host rate by one path; the mixer's 3/8 and FM MIX's 8/3 (the console's level,
     * Genesis Plus GX's); then its DC blocker (blip_buf's bass_shift 9: a leak of 1/512 a sample at
     * 44,100 Hz, scaled to the host rate, kept with 16 bits below the sample's). */
    int32_t leak = (int32_t)(512u * m->rate / 44100u);
    if (leak < 1) leak = 1;
    for (unsigned i = 0; i < frames; ++i) {
        int64_t frac, l, r;
        m->pos += m->step;
        while (m->pos >= ((uint64_t)1 << 32)) {
            m->pos -= (uint64_t)1 << 32;
            m->prev_l = m->cur_l;
            m->prev_r = m->cur_r;
            s3k_ym2612_clock(&m->ym, &m->cur_l, &m->cur_r);
            int32_t native_psg = main_fir7(m->ps, s3k_psg_sample_main(&m->psg, S3K_YM2612_CLOCK_NTSC / S3K_YM2612_CLOCKS_PER_SAMPLE),
                                           main_psg_as_gpgx);
            m->cur_l += native_psg;
            m->cur_r += native_psg;
            m->cur_l = main_lowpass(m->mlp_l, m->cur_l);
            m->cur_r = main_lowpass(m->mlp_r, m->cur_r);
            m->cur_l = main_fir7(m->tr_l, m->cur_l, main_treble_as_gpgx);
            m->cur_r = main_fir7(m->tr_r, m->cur_r, main_treble_as_gpgx);
        }
        frac = (int64_t)(m->pos >> 16); /* 0..65535 */
        l = m->prev_l + (((int64_t)(m->cur_l - m->prev_l) * frac) >> 16);
        r = m->prev_r + (((int64_t)(m->cur_r - m->prev_r) * frac) >> 16);
        int64_t side[2] = { l, r };
        for (unsigned k = 0; k < 2; k++) {   /* TONGARA-EXTRAS: Dreamcast: no 64-bit divides (same results) */
            int v = (int32_t)main_clamp16(main_times3_over8(side[k])) * 8 / 3;
            m->dc_out[k] += (int64_t)(v - m->dc_in[k]) * 65536 - main_over_leak(m->dc_out[k], (uint32_t)leak);
            m->dc_in[k] = v;
            out[2 * i + k] = main_clamp16(main_over_65536(m->dc_out[k]));
        }
    }
    return;
#endif
    unsigned i;
    for (i = 0; i < frames; ++i) {
        int32_t frac, l, r;
        int32_t psg;
        m->pos += m->step;
        while (m->pos >= ((uint64_t)1 << 32)) {
            m->pos -= (uint64_t)1 << 32;
            m->prev_l = m->cur_l;
            m->prev_r = m->cur_r;
            s3k_ym2612_clock(&m->ym, &m->cur_l, &m->cur_r);
        }
        frac = (int32_t)(m->pos >> 16); /* 0..65535 */
        l = m->prev_l + (((int64_t)(m->cur_l - m->prev_l) * frac) >> 16);
        r = m->prev_r + (((int64_t)(m->cur_r - m->prev_r) * frac) >> 16);
        psg = s3k_psg_sample(&m->psg, m->rate);
        out[2 * i] = mix_clamp(((l + psg) * 3) / 4);
        out[2 * i + 1] = mix_clamp(((r + psg) * 3) / 4);
    }
}

#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: main's timed mix (src/audio_mix.c, FM MIX's s3k_audio_mix_render_timed), then
 * main's gain and DC blocker as s3k_audio_mix_render's main path above. */
#define MAIN_YM_SAMPLE_MC 1008u                                    /* 7 master clocks x 144 */
void s3k_audio_mix_render_timed(S3kAudioMix *m, int16_t *out, uint64_t mc, S3kAudioMixDeliver deliver, void *user)
{
    if (!m->timed) {                       /* new chips: every sample and tick from their start (main's) */
        m->timed = 1;
        m->ym_mc = (m->origin_mc + MAIN_YM_SAMPLE_MC - 1u) / MAIN_YM_SAMPLE_MC * MAIN_YM_SAMPLE_MC;
        m->psg.tick_mc = (m->origin_mc + 239u) / 240u * 240u;
        m->held_l = m->held_r = 0;
    } else if (m->paused) {                /* back from silence: the chips' own grid, from this sample on */
        m->paused = 0;
        m->ym_mc = mc / MAIN_YM_SAMPLE_MC * MAIN_YM_SAMPLE_MC;
        m->psg.tick_mc = (m->ym_mc + 239u) / 240u * 240u;
    }
    while (m->ym_mc <= mc) {
        if (deliver)
            deliver(user, m->ym_mc);       /* every write at or before this sample */
        /* the PSG's ticks through the last sample's time, then the two together */
        int32_t psg = main_fir7(m->ps, s3k_psg_sample_to(&m->psg, m->ym_mc), main_psg_as_gpgx);
        m->prev_l = m->cur_l;
        m->prev_r = m->cur_r;
        m->cur_l = main_fir7(m->tr_l, main_lowpass(m->mlp_l, m->held_l + psg), main_treble_as_gpgx);
        m->cur_r = main_fir7(m->tr_r, main_lowpass(m->mlp_r, m->held_r + psg), main_treble_as_gpgx);
        s3k_ym2612_clock(&m->ym, &m->held_l, &m->held_r);
        m->ym_mc += MAIN_YM_SAMPLE_MC;
    }
    int32_t frac = (int32_t)((uint32_t)(mc + MAIN_YM_SAMPLE_MC - m->ym_mc) * 65536u / MAIN_YM_SAMPLE_MC);   /* 0..65535 (32-bit: no slow 64-bit divide) */
    int64_t side[2] = { m->prev_l + (((int64_t)(m->cur_l - m->prev_l) * (int64_t)frac) >> 16),      /* (32 x 32 bits: one instruction) */
                        m->prev_r + (((int64_t)(m->cur_r - m->prev_r) * (int64_t)frac) >> 16) };
    int32_t leak = (int32_t)(512u * m->rate / 44100u);
    if (leak < 1) leak = 1;
    static uint32_t magic_leak, magic;       /* TONGARA-EXTRAS: Dreamcast: worked out once for the rate */
    if (magic_leak != (uint32_t)leak && leak >= 2) { magic_leak = (uint32_t)leak; magic = main_magic(magic_leak); }
    for (unsigned k = 0; k < 2; k++) {
        int v = (int32_t)main_clamp16(main_times3_over8(side[k])) * 8 / 3;
        m->dc_out[k] += (int64_t)(v - m->dc_in[k]) * 65536 - (leak >= 2 ? main_over_leak_fast(m->dc_out[k], (uint32_t)leak, magic)
                                                                         : main_over_leak(m->dc_out[k], (uint32_t)leak));
        m->dc_in[k] = v;
        out[k] = main_clamp16(main_over_65536(m->dc_out[k]));
    }
}
#endif

#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: Dreamcast: s3k_audio_mix_render_timed for a whole frame, a block of host samples at a time:
 * the chip run straight through to each write (s3k_ym2612_run), then the filters over those samples, then the
 * host samples from them. Every sum is render_timed's, in its order. */
#ifndef DC_FRAME_BLOCK
#define DC_FRAME_BLOCK 128u  /* TONGARA-EXTRAS: was 32, then 64: each stage's code and history taken up a quarter as often */
#endif
#define FRAME_BLOCK DC_FRAME_BLOCK             /* host samples a block (32: at most 56 chip samples at 32,000 Hz) */
#define FRAME_CHIP (2u * FRAME_BLOCK)
#define FOLD_INT (DC_FOLD_INT && DC_ANTI_FOLD && DC_FOLD_WHOLE)   /* TONGARA-EXTRAS */
/* One side's filters over a run: its sample j is (j ? y[j - 1] : first) + psg[j], through main_lowpass then
 * main_fir7 (the treble's), their state held in the loop: their sums, in their order. */
#ifndef DC_FIR7_TIGHT
#define DC_FIR7_TIGHT 1   /* TONGARA-EXTRAS: the seven-sample sums' rounding in the fewest steps (0: as before) */
#endif
#if DC_FIR7_TIGHT && (defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__))
#define FIR7_SH4 1
/* TONGARA-EXTRAS: the sum of seven products as its whole part (q >> 30, from the return) and what is under it, times 4 (in
   the 32 bits of *under): its test for a sure rounding is then one subtraction and one comparison */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_fir7_sum(const int32_t *t, const int32_t *x, uint32_t *under)
{
    int32_t hi; uint32_t lo;
    __asm__ volatile("clrs\n\tclrmac\n\t"
                     "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                     "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                     "sts macl,%3\n\t" "sts mach,%2\n\t" "shll %3\n\t" "rotcl %2\n\t" "shll %3\n\t" "rotcl %2"
                     : "+r"(t), "+r"(x), "=&r"(hi), "=&r"(lo) : : "mach", "macl", "t", "memory");
    *under = lo;
    return hi;
}
#endif
S3K_HOT static void main_side_run(s3k_mix_real *lp, s3k_mix_real *z, int32_t first, const int32_t *y, const int32_t *psg,
                                  unsigned len, int32_t *out)
{
    static const s3k_mix_real b0 = 0.392123, b1 = 0.784246, a1 = 0.372309, a2 = 0.196184;   /* main_lowpass's */
    const s3k_mix_real t0 = main_treble_as_gpgx[0], t1 = main_treble_as_gpgx[1], t2 = main_treble_as_gpgx[2], t3 = main_treble_as_gpgx[3];
    s3k_mix_real s0 = lp[0], s1 = lp[1];
#if DC_FIR_WHOLE && DC_SIDE_MAC
    /* TONGARA-EXTRAS: two passes over the run. The low-pass first, its outputs (truncated) after the treble's last 6
       samples in one buffer; then the treble's sums over it, each the 7 samples up to its own, in whole numbers by the
       taps times 2^30 (main_side_run's below, the same products: their total exactly the same), with the same test
       against the largest sample (the run's: no smaller than each window's, so no less sure) and the same double sum
       where it can't say. */
#define Q30(t) ((int32_t)((t) * 1073741824.0 + ((t) < 0 ? -0.5 : 0.5)))
    static const int32_t tq[7] __attribute__((aligned(4))) = { Q30(0.01740), Q30(0.04084), Q30(-0.04083), Q30(0.96520),
                                                              Q30(-0.04083), Q30(0.04084), Q30(0.01740) };   /* main_treble_as_gpgx's, oldest first */
#undef Q30
#if DC_SIDE_STILL
    {   /* TONGARA-EXTRAS: every input the same value, the low-pass settled on it (one step leaves its state the same,
           bit for bit) and the treble's 7 samples all its output: each sample is that step and that sum again, so
           the run's samples are the first's and the state stays as it is */
        const int32_t xv = first + psg[0];
        unsigned j = 1;
        while (j < len && y[j - 1] + psg[j] == xv) j++;
        if (j == len) {
            const s3k_mix_real x = (s3k_mix_real)xv;
            const s3k_mix_real o = b0 * x + s0;
            const s3k_mix_real n[2] = { b1 * x - a1 * o + s1, b0 * x - a2 * o };
            const int32_t v = (int32_t)o;
            const s3k_mix_real vr = (s3k_mix_real)v;
            if (!memcmp(n, lp, sizeof n) && z[0] == vr && z[1] == vr && z[2] == vr && z[3] == vr && z[4] == vr && z[5] == vr && z[6] == vr) {
                const int32_t c = (int32_t)(t0 * vr + t1 * (vr + vr) + t2 * (vr + vr) + t3 * (vr + vr));   /* (the double sum below) */
                for (unsigned i = 0; i < len; i++) out[i] = c;
                return;
            }
        }
    }
#endif
    int32_t zb[6 + FRAME_CHIP] __attribute__((aligned(4)));
    zb[0] = (int32_t)z[5]; zb[1] = (int32_t)z[4]; zb[2] = (int32_t)z[3]; zb[3] = (int32_t)z[2]; zb[4] = (int32_t)z[1]; zb[5] = (int32_t)z[0];
    uint32_t most = 0;
    for (unsigned i = 0; i < 7u; i++) { const int32_t v = (int32_t)z[i]; const uint32_t a = v < 0 ? 0u - (uint32_t)v : (uint32_t)v; if (a > most) most = a; }
#if DC_SIDE_ASM && !S3K_DC_MIX_FLOAT && (defined(__SH4__) || defined(__SH4_SINGLE__))
    /* TONGARA-EXTRAS: the low-pass below in SH4 assembly: the FPU set to doubles once for the run, not per sample,
       the four constants held in the second register bank, and the same operations in the same order (each product,
       then the difference, then the sum), so the same doubles and the same truncated outputs */
    if (len) {
        static const double k[4] __attribute__((aligned(8))) = { 0.392123, 0.784246, 0.372309, 0.196184 };   /* b0 b1 a1 a2 */
        const double *kp = k;
        double *lpp = lp;
        const int32_t *yp = y, *pp = psg;
        int32_t *zp = zb + 6, prev = first;
        unsigned n = len, mostv = most, save, tmp, fz = 0x180000u, f0 = 0x100000u;
        __asm__ volatile(
            "sts fpscr,%[save]\n\t"
            "or %[save],%[fz]\n\t"           /* PR and SZ: doubles, 64-bit register moves */
            "xor %[fz],%[f0]\n\t"            /* PR alone: 32-bit loads, which need only 4-byte alignment (SZ is set by
                                                 loading FPSCR: fschg is not allowed with PR set) */
            "lds %[f0],fpscr\n\t"
            "fmov.s @%[kp]+,fr1\n\t" "fmov.s @%[kp]+,fr0\n\t"     /* b0 */
            "fmov.s @%[kp]+,fr3\n\t" "fmov.s @%[kp]+,fr2\n\t"     /* b1 */
            "fmov.s @%[kp]+,fr5\n\t" "fmov.s @%[kp]+,fr4\n\t"     /* a1 */
            "fmov.s @%[kp]+,fr7\n\t" "fmov.s @%[kp]+,fr6\n\t"     /* a2 */
            "fmov.s @%[lp]+,fr13\n\t" "fmov.s @%[lp]+,fr12\n\t"   /* s0 */
            "fmov.s @%[lp]+,fr15\n\t" "fmov.s @%[lp]+,fr14\n\t"   /* s1 */
            "lds %[fz],fpscr\n\t"             /* SZ on */
            "fmov dr0,xd4\n\t" "fmov dr2,xd6\n\t" "fmov dr4,xd8\n\t" "fmov dr6,xd10\n"
            "1:\n\t"
            "mov.l @%[pp]+,%[tmp]\n\t"
            "add %[prev],%[tmp]\n\t"          /* x: the previous chip sample plus this PSG sample */
            "mov.l @%[yp]+,%[prev]\n\t"
            "lds %[tmp],fpul\n\t"
            "float fpul,dr0\n\t"
            "fmov xd4,dr2\n\t" "fmul dr0,dr2\n\t" "fmov dr2,dr8\n\t" "fadd dr12,dr2\n\t"   /* b0 x (kept for s1), o = b0 x + s0 */
            "fmov xd6,dr4\n\t" "fmul dr0,dr4\n\t"                              /* b1 x */
            "fmov xd8,dr6\n\t" "fmul dr2,dr6\n\t"                              /* a1 o */
            "fsub dr6,dr4\n\t" "fadd dr14,dr4\n\t"                             /* s0 = b1 x - a1 o + s1 */
            "fmov xd10,dr10\n\t" "fmul dr2,dr10\n\t"                           /* a2 o */
            "fsub dr10,dr8\n\t"                                                   /* s1 = b0 x - a2 o */
            "fmov dr4,dr12\n\t" "fmov dr8,dr14\n\t"
            "ftrc dr2,fpul\n\t"
            "sts fpul,%[tmp]\n\t"
            "mov.l %[tmp],@%[zp]\n\t"
            "add #4,%[zp]\n\t"
            "cmp/pz %[tmp]\n\t"
            "bt 2f\n\t"
            "neg %[tmp],%[tmp]\n"
            "2:\n\t"
            "cmp/hi %[most],%[tmp]\n\t"
            "bf 3f\n\t"
            "mov %[tmp],%[most]\n"
            "3:\n\t"
            "dt %[n]\n\t"
            "bf 1b\n\t"
            "lds %[f0],fpscr\n\t"             /* SZ off */
            "add #-16,%[lp]\n\t"
            "fmov.s fr13,@%[lp]\n\t" "add #4,%[lp]\n\t" "fmov.s fr12,@%[lp]\n\t" "add #4,%[lp]\n\t"
            "fmov.s fr15,@%[lp]\n\t" "add #4,%[lp]\n\t" "fmov.s fr14,@%[lp]\n\t"
            "lds %[save],fpscr"
            : [kp] "+r"(kp), [lp] "+r"(lpp), [yp] "+r"(yp), [pp] "+r"(pp), [zp] "+r"(zp), [prev] "+r"(prev),
              [n] "+r"(n), [most] "+r"(mostv), [save] "=&r"(save), [tmp] "=&r"(tmp), [fz] "+r"(fz), [f0] "+r"(f0)
            :
            : "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7", "fr8", "fr9", "fr10", "fr11",
              "fr12", "fr13", "fr14", "fr15", "fpul", "t", "memory");
        most = mostv;
    }
    (void)s0; (void)s1;
#else
    for (unsigned j = 0; j < len; j++) {
        const s3k_mix_real x = (s3k_mix_real)((j ? y[j - 1] : first) + psg[j]);
        const s3k_mix_real o = b0 * x + s0;          /* main_lowpass */
        s0 = b1 * x - a1 * o + s1;
        s1 = b0 * x - a2 * o;
        const int32_t v = (int32_t)o;
        zb[6 + j] = v;
        const uint32_t a = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
        if (a > most) most = a;
    }
    lp[0] = s0; lp[1] = s1;
#endif
    const uint32_t edge = 4u * most + 2u;
    const int sure_ok = most < (1u << 24);
#ifdef FIR7_SH4
    /* (frac over edge and under 2^30 - edge, as below, both times 4: from 4 edge + 4, for 2^32 - 8 edge - 4) */
    const uint32_t least = 4u * edge + 4u, room = sure_ok ? 0u - 8u * edge - 4u : 0u;
#endif
    for (unsigned j = 0; j < len; j++) {
        const int32_t *w = zb + j;                   /* z6 .. z0 */
#ifdef FIR7_SH4
        {
            uint32_t under;
            const int32_t v = main_fir7_sum(tq, w, &under);
            if (under - least < room) { out[j] = v + (int32_t)((uint32_t)v >> 31); continue; }
        }
#endif
        int64_t q;
#if defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__)
        {
            const int32_t *t = tq;
            uint32_t hi, lo;
            __asm__ volatile("clrs\n\tclrmac\n\t"
                             "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                             "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                             "sts mach,%2\n\tsts macl,%3"
                             : "+r"(t), "+r"(w), "=r"(hi), "=r"(lo) : : "mach", "macl", "memory");
            q = (int64_t)(((uint64_t)hi << 32) | lo);
            w = zb + j;
        }
#else
        q = 0;
        for (unsigned i = 0; i < 7u; i++) q += (int64_t)tq[i] * w[i];
#endif
        const uint32_t frac = (uint32_t)q & 0x3fffffffu;
        if (sure_ok && frac > edge && frac < 0x40000000u - edge)
            out[j] = (int32_t)((q >> 30) + (q < 0));   /* (truncated towards 0: a negative one up) */
        else
            out[j] = (int32_t)(t0 * (s3k_mix_real)w[3] + t1 * ((s3k_mix_real)w[4] + (s3k_mix_real)w[2])
                               + t2 * ((s3k_mix_real)w[5] + (s3k_mix_real)w[1]) + t3 * ((s3k_mix_real)w[6] + (s3k_mix_real)w[0]));
    }
    for (unsigned i = 0; i < 7u; i++) z[i] = (s3k_mix_real)zb[5 + len - i];
#elif DC_FIR_WHOLE
    /* TONGARA-EXTRAS: the treble's taps times 2^30, rounded (each off by at most 2^-31), and its samples, all whole
       numbers (the low-pass's outputs, truncated), summed in whole numbers. That sum, over 2^30, is within
       7 x most x 2^-31 of the double sum (its own rounding far under 2^-40 of it): in 2^30 units under 4 x most + 2.
       Further than that from a whole number, both truncate the same way; nearer, the double sum itself. */
#define Q30(t) ((int64_t)((t) * 1073741824.0 + ((t) < 0 ? -0.5 : 0.5)))
    static const int64_t q0 = Q30(0.96520), q1 = Q30(-0.04083), q2 = Q30(0.04084), q3 = Q30(0.01740);   /* main_treble_as_gpgx's */
#undef Q30
    int32_t z0 = (int32_t)z[0], z1 = (int32_t)z[1], z2 = (int32_t)z[2], z3 = (int32_t)z[3], z4 = (int32_t)z[4], z5 = (int32_t)z[5], z6 = (int32_t)z[6];
    uint32_t most = 0;
    { const int32_t k[7] = { z0, z1, z2, z3, z4, z5, z6 };
      for (unsigned i = 0; i < 7u; i++) { const uint32_t a = k[i] < 0 ? 0u - (uint32_t)k[i] : (uint32_t)k[i]; if (a > most) most = a; } }
    for (unsigned j = 0; j < len; j++) {
        const s3k_mix_real x = (s3k_mix_real)((j ? y[j - 1] : first) + psg[j]);
        const s3k_mix_real o = b0 * x + s0;          /* main_lowpass */
        s0 = b1 * x - a1 * o + s1;
        s1 = b0 * x - a2 * o;
        z6 = z5; z5 = z4; z4 = z3; z3 = z2; z2 = z1; z1 = z0;   /* main_fir7 */
        z0 = (int32_t)o;
        const uint32_t a = z0 < 0 ? 0u - (uint32_t)z0 : (uint32_t)z0;
        if (a > most) most = a;                      /* (every sample in the window: each was a z0 or there at the start) */
        const int64_t q = MUL32(q0, z3) + MUL32(q1, SUM32(z2, z4)) + MUL32(q2, SUM32(z1, z5)) + MUL32(q3, SUM32(z0, z6));
        const uint32_t frac = (uint32_t)q & 0x3fffffffu, edge = 4u * most + 2u;
        if (most < (1u << 24) && frac > edge && frac < 0x40000000u - edge)
            out[j] = (int32_t)((q >> 30) + (q < 0));   /* (truncated towards 0: a negative one up) */
        else
            out[j] = (int32_t)(t0 * (s3k_mix_real)z3 + t1 * ((s3k_mix_real)z2 + (s3k_mix_real)z4) + t2 * ((s3k_mix_real)z1 + (s3k_mix_real)z5)
                               + t3 * ((s3k_mix_real)z0 + (s3k_mix_real)z6));
    }
    lp[0] = s0; lp[1] = s1;
    z[0] = (s3k_mix_real)z0; z[1] = (s3k_mix_real)z1; z[2] = (s3k_mix_real)z2; z[3] = (s3k_mix_real)z3;
    z[4] = (s3k_mix_real)z4; z[5] = (s3k_mix_real)z5; z[6] = (s3k_mix_real)z6;
#else
    s3k_mix_real z0 = z[0], z1 = z[1], z2 = z[2], z3 = z[3], z4 = z[4], z5 = z[5], z6 = z[6];
    for (unsigned j = 0; j < len; j++) {
        const s3k_mix_real x = (s3k_mix_real)((j ? y[j - 1] : first) + psg[j]);
        const s3k_mix_real o = b0 * x + s0;          /* main_lowpass */
        s0 = b1 * x - a1 * o + s1;
        s1 = b0 * x - a2 * o;
        z6 = z5; z5 = z4; z4 = z3; z3 = z2; z2 = z1; z1 = z0;   /* main_fir7 */
        z0 = (s3k_mix_real)(int32_t)o;
        out[j] = (int32_t)(t0 * z3 + t1 * (z2 + z4) + t2 * (z1 + z5) + t3 * (z0 + z6));
    }
    lp[0] = s0; lp[1] = s1;
    z[0] = z0; z[1] = z1; z[2] = z2; z[3] = z3; z[4] = z4; z[5] = z5; z[6] = z6;
#endif
}
#if DC_ANTI_FOLD
/* TONGARA-EXTRAS: the chip's samples (53,267 a second) taken to the host's by the windowed sinc the PC's SEPARATE mix
   uses when the music tools record the Dreamcast's music (src/audio_mix.c at the top, TOOLS_ANTI_FOLD), in place
   of the straight-line blend: at 32 kHz the blend folds tones above 16 kHz back down as false tones. Its sums
   exactly: 32 chip samples a host sample, the weights blended to the sample's time (fold_weights.h, written by
   tools/make_fold_weights.c from the PC's own sums), in double, in the PC's order, rounded as the PC rounds. */
#include "fold_weights.h"
#if DC_FOLD_WHOLE
/* TONGARA-EXTRAS: the 32 weights (times 2^31) by the 32 samples, summed exactly in 64 bits. On the SH4 by its
   multiply-accumulate (mac.l: two at a time from memory, 2 cycles each), elsewhere in C. */
S3K_HOT static inline __attribute__((always_inline)) int64_t main_fold_dot(const int32_t *w, const int32_t *x)
{
#if defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__)
    uint32_t hi, lo;
    /* (the 32 written out: the compiler sizes an asm by its lines, and places its constants by that size) */
#define MAC4 "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
    __asm__ volatile("clrs\n\tclrmac\n\t"
                     MAC4 MAC4 MAC4 MAC4 MAC4 MAC4 MAC4 MAC4
                     "sts mach,%2\n\tsts macl,%3"
                     : "+r"(w), "+r"(x), "=r"(hi), "=r"(lo) : : "mach", "macl", "memory");
#undef MAC4
    return (int64_t)(((uint64_t)hi << 32) | lo);
#else
    int64_t s = 0;
    for (unsigned k = 0; k < 32u; k++)
        s += (int64_t)w[k] * x[k];
    return s;
#endif
}
#if DC_SIDE_STILL && DC_HOST_TIGHT
static int64_t main_fold_sum[1008] __attribute__((unused));   /* TONGARA-EXTRAS: each row's weights summed (DC_SIDE_STILL), at first use */
static int main_fold_sum_ready __attribute__((unused));
#if DC_FOLD_FLOAT && DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
static float main_fold_f[1008][32] __attribute__((aligned(32)));   /* TONGARA-EXTRAS: the weights, each to the nearest single */
#endif
static void main_fold_sum_fill(void)
{
    if (main_fold_sum_ready) return;
#if DC_FOLD_FLOAT && DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
    for (unsigned r = 0; r < 1008u; r++) for (unsigned k = 0; k < 32u; k++) main_fold_f[r][k] = (float)main_fold_b[r][k];
#endif
    for (unsigned r = 0; r < 1008u; r++) { int64_t s = 0; for (unsigned k = 0; k < 32u; k++) s += main_fold_q[r][k]; main_fold_sum[r] = s; }
    main_fold_sum_ready = 1;
}
#endif
/* TONGARA-EXTRAS: main_fold_dot's sum as its two 32-bit halves */
S3K_HOT static inline __attribute__((always_inline)) void main_fold_dot2(const int32_t *w, const int32_t *x, uint32_t *hi, uint32_t *lo)
{
#if defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__)
#define MAC4 "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
    __asm__ volatile("clrs\n\tclrmac\n\t"
                     MAC4 MAC4 MAC4 MAC4 MAC4 MAC4 MAC4 MAC4
                     "sts mach,%2\n\tsts macl,%3"
                     : "+r"(w), "+r"(x), "=r"(*hi), "=r"(*lo) : : "mach", "macl", "memory");
#undef MAC4
#else
    const uint64_t s = (uint64_t)main_fold_dot(w, x);
    *hi = (uint32_t)(s >> 32); *lo = (uint32_t)s;
#endif
}
#endif
#endif
#ifndef DC_MIX_TIGHT
#define DC_MIX_TIGHT 1   /* TONGARA-EXTRAS: the PSG's filter, the host samples' places and the largest-sample test, tightened (0: as before) */
#endif
#if DC_MIX_TIGHT && DC_FIR_WHOLE && S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: the PSG's filter over a run, on its own so that its few values stay in registers: main_fir7_whole's sum
   over each window of seven samples, by mac.l on the SH4, with the same test for a sure rounding and the same double sum
   where it is not. A window all one sample gives that sample's sum, kept for the last two such samples. z: the seven
   samples before the run, newest first; left as the run's last seven. */
static __attribute__((noinline)) void main_psg_fir(s3k_mix_real *z, const int32_t *in, unsigned len, int32_t *out)
{
#define Q30(t) ((int32_t)((t) * 1073741824.0 + ((t) < 0 ? -0.5 : 0.5)))
    static const int32_t tq[7] __attribute__((aligned(4))) = { Q30(-0.02049), Q30(0.07724), Q30(-0.19299), Q30(1.27247),
                                                              Q30(-0.19299), Q30(0.07724), Q30(-0.02049) };   /* main_psg_as_gpgx's */
#undef Q30
    static int32_t flat_v[2], flat_o[2];
    static int flat_n;
    int32_t zb[7 + FRAME_CHIP] __attribute__((aligned(4)));
    uint32_t most = 0;
    unsigned same = 1;                                   /* samples in a row equal to the newest */
    for (unsigned i = 0; i < 7u; i++) {
        const int32_t v = (int32_t)z[6u - i];
        const uint32_t a = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
        if (a > most) most = a;
        same = i && v == zb[i - 1u] ? same + 1u : 1u;
        zb[i] = v;
    }
    for (unsigned j = 0; j < len; j++) {
        const int32_t v = in[j];
        const uint32_t a = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
        if (a > most) most = a;
        zb[7u + j] = v;
    }
    const uint32_t edge = 4u * most + 2u;                /* (the run's largest: no smaller than a window's, so no less sure) */
    const int sure_ok = most < (1u << 24);
#ifdef FIR7_SH4
    const uint32_t least = 4u * edge + 4u, room = sure_ok ? 0u - 8u * edge - 4u : 0u;   /* (as main_side_run's) */
#endif
    int32_t last = zb[6];
    for (unsigned j = 0; j < len; j++) {
        const int32_t v = zb[7u + j];
        same = v == last ? same + 1u : 1u;
        last = v;
        if (same >= 7u) {
            if (flat_n > 0 && flat_v[0] == v) { out[j] = flat_o[0]; continue; }
            if (flat_n > 1 && flat_v[1] == v) { out[j] = flat_o[1]; continue; }
        }
        const int32_t *w = zb + 1 + j;                   /* the window, oldest first */
#ifdef FIR7_SH4
        if (same < 7u) {
            uint32_t under;
            const int32_t s = main_fir7_sum(tq, w, &under);
            if (under - least < room) { out[j] = s + (int32_t)((uint32_t)s >> 31); continue; }
        }
#endif
        int64_t q;
#if defined(__SH4__) || defined(__SH4_SINGLE__) || defined(__SH4_SINGLE_ONLY__)
        {
            const int32_t *t = tq, *x = w;
            uint32_t hi, lo;
            __asm__ volatile("clrs\n\tclrmac\n\t"
                             "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                             "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t" "mac.l @%0+,@%1+\n\t"
                             "sts mach,%2\n\tsts macl,%3"
                             : "+r"(t), "+r"(x), "=r"(hi), "=r"(lo) : : "mach", "macl", "memory");
            q = (int64_t)(((uint64_t)hi << 32) | lo);
        }
#else
        q = 0;
        for (unsigned i = 0; i < 7u; i++) q += (int64_t)tq[i] * w[i];
#endif
        const uint32_t frac = (uint32_t)q & 0x3fffffffu;
        if (sure_ok && frac > edge && frac < 0x40000000u - edge)
            out[j] = (int32_t)((q >> 30) + (q < 0));
        else {
            const s3k_mix_real *t = main_psg_as_gpgx;
            out[j] = (int32_t)(t[0] * (s3k_mix_real)w[3] + t[1] * ((s3k_mix_real)w[4] + (s3k_mix_real)w[2])
                               + t[2] * ((s3k_mix_real)w[5] + (s3k_mix_real)w[1]) + t[3] * ((s3k_mix_real)w[6] + (s3k_mix_real)w[0]));
        }
        if (same >= 7u) {
            flat_v[1] = flat_v[0]; flat_o[1] = flat_o[0]; flat_v[0] = v; flat_o[0] = out[j];
            if (flat_n < 2) flat_n++;
        }
    }
    for (unsigned i = 0; i < 7u; i++) z[i] = (s3k_mix_real)zb[6u + len - i];
}
#endif
S3K_HOT_ENTRY void s3k_audio_mix_add_frame(S3kAudioMix *m, int16_t *out, unsigned n, uint64_t start, uint32_t total,
                                     S3kAudioMixDeliver deliver, S3kAudioMixNext next, void *user)
{
    int32_t yl[FRAME_CHIP], yr[FRAME_CHIP];     /* the chip's samples */
#if FOLD_INT
    /* TONGARA-EXTRAS: the sinc's 48 history samples, then the filters' outputs straight after them (buffer index 48 + k
       is chip sample k): no copies between them */
    int32_t il[48 + FRAME_CHIP] __attribute__((aligned(4))), ir[48 + FRAME_CHIP] __attribute__((aligned(4)));
    int32_t *const fl = il + 48, *const fr = ir + 48;
#else
    int32_t fl[FRAME_CHIP], fr[FRAME_CHIP];     /* the filters' outputs (render_timed's cur_l, cur_r) */
#endif
#if DC_MIX_TIGHT
    uint32_t at[FRAME_BLOCK];                   /* TONGARA-EXTRAS: each host sample's time from the frame's start (32 bits) */
#define MCS(i) (start + at[i])
#else
    uint64_t mcs[FRAME_BLOCK];
#define MCS(i) mcs[i]
#endif
    if (!n) return;
    const uint32_t whole = total / n, part = total % n;
    uint32_t q = 0, r = 0;
    int32_t leak = (int32_t)(512u * m->rate / 44100u);
    if (leak < 1) leak = 1;
    static uint32_t magic_leak, magic;
    if (magic_leak != (uint32_t)leak && leak >= 2) { magic_leak = (uint32_t)leak; magic = main_magic(magic_leak); }
    for (unsigned i0 = 0; i0 < n; i0 += FRAME_BLOCK) {
#if DC_SFX_WORKER
        if (i0 && s3k_audio_mix_yield)
            s3k_audio_mix_yield();   /* TONGARA-EXTRAS: (nothing here is read or changed by anything else) */
#endif
        const unsigned bn = n - i0 < FRAME_BLOCK ? n - i0 : FRAME_BLOCK;
        for (unsigned i = 0; i < bn; i++) {    /* each sample's time, as host_audio's live_frame steps them */
            q += whole;
            r += part;
            if (r >= n) { q++; r -= n; }
#if DC_MIX_TIGHT
            at[i] = q;
#else
            mcs[i] = start + q;
#endif
        }
        if (i0 == 0) {                         /* render_timed's start, at the first sample */
            if (!m->timed) {
                m->timed = 1;
                m->ym_mc = (m->origin_mc + MAIN_YM_SAMPLE_MC - 1u) / MAIN_YM_SAMPLE_MC * MAIN_YM_SAMPLE_MC;
                m->psg.tick_mc = (m->origin_mc + 239u) / 240u * 240u;
                m->held_l = m->held_r = 0;
            } else if (m->paused) {
                m->paused = 0;
                m->ym_mc = MCS(0) / MAIN_YM_SAMPLE_MC * MAIN_YM_SAMPLE_MC;
                m->psg.tick_mc = (m->ym_mc + 239u) / 240u * 240u;
            }
        }
#if FOLD_INT
        memcpy(il, m->fold_l, sizeof m->fold_l); memcpy(ir, m->fold_r, sizeof m->fold_r);   /* TONGARA-EXTRAS */
#endif
        /* the chip samples this block's host samples need */
        const uint64_t t0 = m->ym_mc;
        const unsigned chips = MCS(bn - 1) >= t0 ? (uint32_t)(MCS(bn - 1) - t0) / MAIN_YM_SAMPLE_MC + 1u : 0u;
        const int32_t prev0_l = m->prev_l, prev0_r = m->prev_r, cur0_l = m->cur_l, cur0_r = m->cur_r;
        for (unsigned k = 0; k < chips;) {
            const uint64_t t = m->ym_mc;
            if (deliver)
                deliver(user, t);              /* every write at or before this sample */
            unsigned len = chips - k;          /* on to the next write's sample */
            if (next) {
                const uint64_t w = next(user);
                if (w <= t) len = 1;
                else if (w - t < (uint64_t)len * MAIN_YM_SAMPLE_MC)
                    len = ((uint32_t)(w - t) + MAIN_YM_SAMPLE_MC - 1u) / MAIN_YM_SAMPLE_MC;
            }
#ifdef DC_LATE_DEEP
            {uint64_t lt0=timer_us_gettime64();
#endif
            s3k_ym2612_run(&m->ym, len, yl + k, yr + k);
#ifdef DC_LATE_DEEP
            s3k_lt_ym+=(unsigned)(timer_us_gettime64()-lt0);s3k_lt_ymsamples+=len;}
#endif
            /* the PSG silent with nothing to write (none comes in a run): its every sample is 0, so its ticks
               are counted to the run's last sample in one call (s3k_psg_sample_to's silent path counts them
               the same however many calls), and with its filter's samples all 0 too, its filter gives 0 */
            const S3kPsg *pg = &m->psg;
            const int psg_quiet = !pg->queued_count && pg->atten[0] == 15u && pg->atten[1] == 15u && pg->atten[2] == 15u && pg->atten[3] == 15u;
            const int fir_quiet = psg_quiet && m->ps[0] == 0 && m->ps[1] == 0 && m->ps[2] == 0 && m->ps[3] == 0 && m->ps[4] == 0 && m->ps[5] == 0 && m->ps[6] == 0;
            if (psg_quiet)
                (void)s3k_psg_sample_to(&m->psg, m->ym_mc + (uint64_t)(len - 1u) * MAIN_YM_SAMPLE_MC);
            int32_t pv[FRAME_CHIP];            /* each sample's PSG, through its filter */
#if DC_FIR_WHOLE
            if (fir_quiet) {
                for (unsigned j = 0; j < len; j++) pv[j] = 0;
            } else
#if DC_MIX_TIGHT
            {   /* TONGARA-EXTRAS: the run's PSG samples, then its filter (main_psg_fir) */
                int32_t pin[FRAME_CHIP];
                if (psg_quiet) memset(pin, 0, len * sizeof pin[0]);
                else if (!(DC_PSG_RUN && s3k_psg_run(&m->psg, m->ym_mc, MAIN_YM_SAMPLE_MC, len, pin)))
                    for (unsigned j = 0; j < len; j++) pin[j] = s3k_psg_sample_to(&m->psg, m->ym_mc + (uint64_t)j * MAIN_YM_SAMPLE_MC);
                main_psg_fir(m->ps, pin, len, pv);
            }
#else
            {
                /* TONGARA-EXTRAS: main_fir7_whole over the run, its 7 samples held as whole numbers (they are) from the
                   run's start to its end, not turned from doubles every sample. Its bound on the largest sample is
                   the largest since the run's start: no smaller than the window's, so no less sure (main_side_run's). */
                const int64_t *q = main_psg_q;
                const s3k_mix_real *t = main_psg_as_gpgx;
                int32_t w0 = (int32_t)m->ps[0], w1 = (int32_t)m->ps[1], w2 = (int32_t)m->ps[2], w3 = (int32_t)m->ps[3];
                int32_t w4 = (int32_t)m->ps[4], w5 = (int32_t)m->ps[5], w6 = (int32_t)m->ps[6];
                uint32_t most = 0;
                /* TONGARA-EXTRAS: a square wave's flat stretches put the sum on a whole number, where the whole-number
                   sum can't say which way the double one truncates: that double sum, kept for the window it was for
                   (all seven the same sample), is given again for the same window (the same sum of the same numbers) */
                static int flat_ok;
                static int32_t flat_in, flat_out;
                { const int32_t w[7] = { w0, w1, w2, w3, w4, w5, w6 };
                  for (unsigned i = 0; i < 7u; i++) { const uint32_t a = w[i] < 0 ? 0u - (uint32_t)w[i] : (uint32_t)w[i]; if (a > most) most = a; } }
                int32_t pin[FRAME_CHIP];   /* TONGARA-EXTRAS: the run's PSG samples in one call where it can */
#ifdef DC_LATE_DEEP
                uint64_t lp0=timer_us_gettime64();
#endif
                const int pre = DC_PSG_RUN && !psg_quiet && s3k_psg_run(&m->psg, m->ym_mc, MAIN_YM_SAMPLE_MC, len, pin);
#ifdef DC_LATE_DEEP
                s3k_lt_psg+=(unsigned)(timer_us_gettime64()-lp0);
#endif
#if DC_FLAT_FIRST
                /* TONGARA-EXTRAS: how many samples in a row end the window equal to its newest (7: all of it); a flat
                   window's sum depends only on its value, so the last two values' sums are kept and given again */
                static int32_t flat_v[2], flat_o[2];
                static int flat_n;
                unsigned same = 1;
                while (same < 7u && (same == 1 ? w1 : same == 2 ? w2 : same == 3 ? w3 : same == 4 ? w4 : same == 5 ? w5 : w6) == w0) same++;
#endif
                for (unsigned j = 0; j < len; j++) {
                    const int32_t in = psg_quiet ? 0 : pre ? pin[j] : s3k_psg_sample_to(&m->psg, m->ym_mc + (uint64_t)j * MAIN_YM_SAMPLE_MC);
#if DC_FLAT_FIRST
                    same = in == w0 ? same + 1u : 1u;
#endif
                    w6 = w5; w5 = w4; w4 = w3; w3 = w2; w2 = w1; w1 = w0; w0 = in;
                    const uint32_t a = in < 0 ? 0u - (uint32_t)in : (uint32_t)in;
                    if (a > most) most = a;
#if DC_FLAT_FIRST
                    if (same >= 7u) {
                        if (flat_n > 0 && flat_v[0] == in) { pv[j] = flat_o[0]; continue; }
                        if (flat_n > 1 && flat_v[1] == in) { pv[j] = flat_o[1]; continue; }
                    }
#endif
                    const int64_t sum = MUL32(q[0], w3) + MUL32(q[1], SUM32(w2, w4)) + MUL32(q[2], SUM32(w1, w5)) + MUL32(q[3], SUM32(w0, w6));
                    const uint32_t frac = (uint32_t)sum & 0x3fffffffu, edge = 4u * most + 2u;
                    if (most < (1u << 24) && frac > edge && frac < 0x40000000u - edge)
                        pv[j] = (int32_t)((sum >> 30) + (sum < 0));
                    else if (flat_ok && w0 == flat_in && w1 == w0 && w2 == w0 && w3 == w0 && w4 == w0 && w5 == w0 && w6 == w0)
                        pv[j] = flat_out;   /* TONGARA-EXTRAS: the same seven samples as the last flat window: the same double sum */
                    else {
                        pv[j] = (int32_t)(t[0] * (s3k_mix_real)w3 + t[1] * ((s3k_mix_real)w2 + (s3k_mix_real)w4)
                                          + t[2] * ((s3k_mix_real)w1 + (s3k_mix_real)w5) + t[3] * ((s3k_mix_real)w0 + (s3k_mix_real)w6));
                        if (w1 == w0 && w2 == w0 && w3 == w0 && w4 == w0 && w5 == w0 && w6 == w0) { flat_ok = 1; flat_in = w0; flat_out = pv[j]; }
                    }
#if DC_FLAT_FIRST
                    if (same >= 7u) {                    /* TONGARA-EXTRAS: this flat window's sum, kept */
                        flat_v[1] = flat_v[0]; flat_o[1] = flat_o[0]; flat_v[0] = in; flat_o[0] = pv[j];
                        if (flat_n < 2) flat_n++;
                    }
#endif
                }
                m->ps[0] = (s3k_mix_real)w0; m->ps[1] = (s3k_mix_real)w1; m->ps[2] = (s3k_mix_real)w2; m->ps[3] = (s3k_mix_real)w3;
                m->ps[4] = (s3k_mix_real)w4; m->ps[5] = (s3k_mix_real)w5; m->ps[6] = (s3k_mix_real)w6;
            }
#endif
#else
            for (unsigned j = 0; j < len; j++)
                pv[j] = fir_quiet ? 0 : main_fir7(m->ps, psg_quiet ? 0 : s3k_psg_sample_to(&m->psg, m->ym_mc + (uint64_t)j * MAIN_YM_SAMPLE_MC),
                                                  main_psg_as_gpgx);
#endif
            /* the filters: each sample's PSG with the chip's last sample, a side at a time */
#if DC_TWIN_SIDES
            /* TONGARA-EXTRAS: both sides with the same chip samples and the same filter state (a centred sound, as most
               are) give the same filtered samples and leave the same state: the left's worked out, copied to the right */
            if (m->held_l == m->held_r && !memcmp(m->mlp_l, m->mlp_r, sizeof m->mlp_l) && !memcmp(m->tr_l, m->tr_r, sizeof m->tr_l)
                && !memcmp(yl + k, yr + k, len * sizeof yl[0])) {
                main_side_run(m->mlp_l, m->tr_l, m->held_l, yl + k, pv, len, fl + k);
                memcpy(fr + k, fl + k, len * sizeof fl[0]);
                memcpy(m->mlp_r, m->mlp_l, sizeof m->mlp_l);
                memcpy(m->tr_r, m->tr_l, sizeof m->tr_l);
#if DC_MIX_TIGHT
                m->fold_twin = (uint16_t)(m->fold_twin + len > 1023u ? 1023u : m->fold_twin + len);
#endif
            } else
#endif
            {
#if DC_MIX_TIGHT
            m->fold_twin = 0;
#endif
            main_side_run(m->mlp_l, m->tr_l, m->held_l, yl + k, pv, len, fl + k);
            main_side_run(m->mlp_r, m->tr_r, m->held_r, yr + k, pv, len, fr + k);
            }
            m->ym_mc += (uint64_t)len * MAIN_YM_SAMPLE_MC;
            m->held_l = yl[k + len - 1];
            m->held_r = yr[k + len - 1];
            k += len;
        }
        if (chips >= 2) {
            m->prev_l = fl[chips - 2]; m->prev_r = fr[chips - 2];
            m->cur_l = fl[chips - 1]; m->cur_r = fr[chips - 1];
        } else if (chips == 1) {
            m->prev_l = cur0_l; m->prev_r = cur0_r;
            m->cur_l = fl[0]; m->cur_r = fr[0];
        }
#if DC_ANTI_FOLD
        /* TONGARA-EXTRAS: anti-fold: the last 48 filtered samples, then this block's (buffer index 48 + k is chip
           sample k, at t0 + k x 1008) */
#if DC_FOLD_WHOLE
        /* TONGARA-EXTRAS: the history straight to whole numbers (its values are: filter outputs), not through a
           double copy; the double sums below, where needed, take them from these */
#if FOLD_INT
        uint32_t most = 0;
        memcpy(m->fold_l, il + chips, sizeof m->fold_l); memcpy(m->fold_r, ir + chips, sizeof m->fold_r);   /* TONGARA-EXTRAS */
#else
        int32_t il[48 + FRAME_CHIP] __attribute__((aligned(4))), ir[48 + FRAME_CHIP] __attribute__((aligned(4)));
        uint32_t most = 0;
        for (unsigned k = 0; k < 48u; k++) { il[k] = (int32_t)m->fold_l[k]; ir[k] = (int32_t)m->fold_r[k]; }
        for (unsigned k = 0; k < chips; k++) { il[48u + k] = fl[k]; ir[48u + k] = fr[k]; }
        for (unsigned k = 0; k < 48u; k++) { m->fold_l[k] = (s3k_mix_real)il[chips + k]; m->fold_r[k] = (s3k_mix_real)ir[chips + k]; }
#endif
#if DC_MIX_TIGHT
        /* TONGARA-EXTRAS: the largest of the history's samples from the last two blocks' own (they hold it when they are 48
           samples or more together; else looked for): never smaller than the largest itself, so never less sure */
        unsigned from = 48u;
        if ((unsigned)m->fold_chips[0] + m->fold_chips[1] >= 48u) most = m->fold_most[0] > m->fold_most[1] ? m->fold_most[0] : m->fold_most[1];
        else from = 0;
        uint32_t fresh = 0;
        if (m->fold_twin >= 48u + chips)                 /* (both sides the same: one looked at) */
            for (unsigned k = from; k < 48u + chips; k++) { const int32_t v = il[k]; const uint32_t al = v < 0 ? 0u - (uint32_t)v : (uint32_t)v; if (al > fresh) fresh = al; }
        else
        for (unsigned k = from; k < 48u + chips; k++) {
            const uint32_t al = il[k] < 0 ? 0u - (uint32_t)il[k] : (uint32_t)il[k], ar = ir[k] < 0 ? 0u - (uint32_t)ir[k] : (uint32_t)ir[k];
            if (al > fresh) fresh = al;
            if (ar > fresh) fresh = ar;
        }
        if (fresh > most) most = fresh;
        m->fold_chips[1] = m->fold_chips[0]; m->fold_most[1] = m->fold_most[0];
        m->fold_chips[0] = (uint8_t)chips; m->fold_most[0] = fresh;
#else
        for (unsigned k = 0; k < 48u + chips; k++) {
            const uint32_t al = il[k] < 0 ? 0u - (uint32_t)il[k] : (uint32_t)il[k], ar = ir[k] < 0 ? 0u - (uint32_t)ir[k] : (uint32_t)ir[k];
            if (al > most) most = al;
            if (ar > most) most = ar;
        }
#endif
#else
        s3k_mix_real bl[48 + FRAME_CHIP], br[48 + FRAME_CHIP];
        for (unsigned k = 0; k < 48u; k++) { bl[k] = m->fold_l[k]; br[k] = m->fold_r[k]; }
        for (unsigned k = 0; k < chips; k++) { bl[48u + k] = (s3k_mix_real)fl[k]; br[48u + k] = (s3k_mix_real)fr[k]; }
        for (unsigned k = 0; k < 48u; k++) { m->fold_l[k] = bl[chips + k]; m->fold_r[k] = br[chips + k]; }
#endif
#if DC_FOLD_WHOLE
        /* the whole-number sum, over 2^31, is within 32 x most x (2^-32 + 2^-47) of the double sum (each weight
           rounded by at most 2^-32; the double sum's own rounding at most 32 x 2^-53 of the sum of |w x|, each |w|
           under 1): in 2^31 units, under 17 x most + 2. Further than that from a half, both round the same way. */
        const int64_t edge = most < (1u << 26) ? 17 * (int64_t)most + 2 : -1;   /* (-1: never sure, the double sums) */
#endif
#endif
        /* the host samples: render_timed's interpolation, gain and DC blocker */
        unsigned done = 0;
#if DC_BLOCK32
        main_dc32 dc[2];   /* TONGARA-EXTRAS: the DC blocker's totals in 32-bit halves for this block */
        const int dc_fast = main_dc32_ok((uint32_t)leak) && main_dc32_load(&dc[0], m->dc_out[0]) && main_dc32_load(&dc[1], m->dc_out[1]);
#endif
#if DC_HOST32 && DC_ANTI_FOLD && DC_FOLD_WHOLE
        /* TONGARA-EXTRAS: the samples' times from the block's first chip sample in 32 bits (they lie within a few
           thousand master clocks of it; checked here, the 64-bit times otherwise) */
        const int near = MCS(0) + 0x40000000u >= t0 && MCS(bn - 1) <= t0 + 0x40000000u;
        /* (edge under 2^31: 17 x most + 2, most under 2^26; -1, never sure, as a bound no tie passes: ties lie
           within 2^30 of 0) */
        const int32_t edge32 = edge >= 0 ? (int32_t)edge : 0x7fffffff;
#if DC_BLOCK32
        const uint32_t dc_a = 65536u / (uint32_t)leak, dc_b = 65536u - dc_a * (uint32_t)leak;   /* (main_dc32_step's, once a block) */
#endif
#if DC_TWIN_SIDES
        /* TONGARA-EXTRAS: both sides' samples and DC blockers the same: each host sample's left worked out, the right
           the same (the same sums of the same numbers) */
        const unsigned sides = (m->dc_in[0] == m->dc_in[1] && m->dc_out[0] == m->dc_out[1]
#if DC_MIX_TIGHT
                                && (m->fold_twin >= 48u + chips || !memcmp(il, ir, (48u + chips) * sizeof il[0]))   /* (known the same without looking) */
#else
                                && !memcmp(il, ir, (48u + chips) * sizeof il[0])
#endif
                                ) ? 1u : 2u;
#ifdef DC_IRQ_PROFILE
        {__attribute__((used)) extern volatile uint32_t s3k_twin[8]; /* TEST ONLY */
         s3k_twin[0]++; s3k_twin[1] += sides == 1u; const int eq = !memcmp(il, ir, (48u + chips) * sizeof il[0]);
         s3k_twin[2] += eq; s3k_twin[3] += eq && m->dc_in[0] == m->dc_in[1]; if (eq && sides == 2u) { int64_t d = m->dc_out[0] - m->dc_out[1]; s3k_twin[4] = (uint32_t)(int32_t)(d > 0x7fffffff ? 0x7fffffff : d < -0x7fffffff ? -0x7fffffff : d); }
        }
#endif
#else
        const unsigned sides = 2u;
#endif
#endif
#if DC_HOST_TIGHT && DC_HOST32 && DC_ANTI_FOLD && DC_FOLD_WHOLE && DC_BLOCK32 && FOLD_INT
        /* TONGARA-EXTRAS: the loop below's sums for a block in 32 bits with the DC blocker's halves, a side at a time:
           each host sample's weights and taps worked out once, then each side's samples with everything in registers.
           The same sums in the same order per side (the sides don't touch each other), so the same samples. */
        if (near && dc_fast) {
#if DC_FOLD_FLOAT && DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
#define HOST_ROW(r) (const int32_t *)(const void *)main_fold_f[r]
            /* TONGARA-EXTRAS: the singles' sum: its weights are off by at most 2^-25 of themselves, its eight steps a sum and
               two more each by 2^-24 of what they hold, and a row's weights total under 1.7: under 2^-24 x 18 x the largest
               sample from the true one. Its samples are exact (under 2^24). */
            const float off = most < (1u << 24) ? 1.2e-6f * (float)most + 1e-6f : 2.0f;
            float xf[48 + FRAME_CHIP];
#else
#define HOST_ROW(r) main_fold_q[r]
#endif
            const int32_t *wr[FRAME_BLOCK + 1u];
            uint16_t xo[FRAME_BLOCK], rw[FRAME_BLOCK];
#if DC_MIX_TIGHT
            /* TONGARA-EXTRAS: the same places stepped along: done, the chip samples at or before the host sample's time (up
               to chips), and the time of the next */
            const int32_t d0 = (int32_t)(uint32_t)(start - t0);
            int32_t after = 0;
            for (unsigned i = 0; i < bn; i++) {
                const int32_t d = d0 + (int32_t)at[i];
                while (after <= d && done < chips) { done++; after += (int32_t)MAIN_YM_SAMPLE_MC; }
                const uint32_t row = (uint32_t)(after - d) - 1u;
                wr[i] = HOST_ROW(row); rw[i] = (uint16_t)row; xo[i] = (uint16_t)(16u + done);
            }
#else
            for (unsigned i = 0; i < bn; i++) {
                const int32_t d = (int32_t)(MCS(i) - t0);
                const unsigned upto = d < 0 ? 0u : (uint32_t)d / MAIN_YM_SAMPLE_MC + 1u, want = upto < chips ? upto : chips;
                if (want > done) done = want;
                const uint32_t row = done * MAIN_YM_SAMPLE_MC - (uint32_t)d - 1u;
                wr[i] = HOST_ROW(row); rw[i] = (uint16_t)row; xo[i] = (uint16_t)(16u + done);
            }
#endif
            wr[bn] = wr[bn - 1];                             /* TONGARA-EXTRAS: (DC_FOLD_AHEAD reads one past) */
            for (unsigned c = 0; c < sides; c++) {
                const int32_t *const x0 = c ? ir : il;
#if DC_SIDE_STILL
                /* TONGARA-EXTRAS: the side's history all one value: each sinc sum is that value times its row's weight
                   total (the same whole numbers summed in another order: the same total) */
                int still = 1;
                for (unsigned k = 1; k < 48u + chips; k++) if (x0[k] != x0[0]) { still = 0; break; }
                if (still && !main_fold_sum_ready) main_fold_sum_fill();
#endif
                main_dc32 dd = dc[c];
                int32_t din = m->dc_in[c];
                int16_t *o = out + 2u * i0 + c;
#if DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
#if DC_FOLD_FLOAT
                if (!still) { const unsigned upto = 48u + chips; for (unsigned k = 0; k < upto; k++) xf[k] = (float)x0[k]; }
#define HOST_X (const int32_t *)(const void *)xf
#else
#define HOST_X x0
#endif
                main_host_run_t hr = { wr, xo, edge32, (uint32_t)leak, (uint32_t)((((uint64_t)1 << 40) + (uint32_t)leak - 1u) / (uint32_t)leak), dc_a, dc_b, HOST_X,
                                       0x40000000u, 0x2aaaaaa0u, 0x55555556u, 32767, -32768, 65536u, 65535u, sides == 1u,
                                       0, 0, 0, o, 0, bn
#if DC_FOLD_FLOAT
                                       , 0.5f - off, 0.5f + off, (int32_t)((intptr_t)main_fold_q - (intptr_t)main_fold_f), x0
#endif
                                       };
#endif
                for (unsigned i = 0; i < bn; i++, o += 2) {
#if DC_HOST_ASM && (defined(__SH4__) || defined(__SH4_SINGLE__))
                    if (!still) {                        /* TONGARA-EXTRAS: the common samples in assembly, from i on */
                        hr.hi = dd.hi; hr.lo = dd.lo; hr.din = din; hr.o = o; hr.i = i;
                        main_host_run(&hr);
                        dd.hi = hr.hi; dd.lo = hr.lo; din = hr.din; o = hr.o; i = hr.i;
                        if (i >= bn) break;
                    }
#endif
                    uint32_t qh, ql;
#if DC_SIDE_STILL
                    if (still) { const uint64_t q = (uint64_t)(main_fold_sum[rw[i]] * x0[0]); qh = (uint32_t)(q >> 32); ql = (uint32_t)q; }
                    else
#endif
                    main_fold_dot2(main_fold_q[rw[i]], x0 + xo[i], &qh, &ql);
                    const int32_t tie = (int32_t)(ql & 0x7fffffffu) - 0x40000000;
                    int32_t v;
                    if (tie > edge32 || tie < -edge32) {
                        const uint32_t l2 = ql + 0x40000000u;   /* (q + 2^30) >> 31: the sum is under 2^62, its result in 32 bits */
                        const int32_t s32 = (int32_t)(((qh + (l2 < ql)) << 1) | (l2 >> 31));
                        int32_t g;
                        if (s32 > 0x2aaaaaa0 || s32 < -0x2aaaaaa0) g = (int32_t)((int64_t)s32 * 3 / 8);
                        else { const int32_t t = s32 * 3; g = (t + ((t >> 31) & 7)) >> 3; }
                        v = main_div3((g > 32767 ? 32767 : g < -32768 ? -32768 : g) * 8);
                    } else {
                        const double *w = main_fold_b[rw[i]];
                        const int32_t *x = x0 + xo[i];
                        double sum = 0;
                        for (unsigned k = 0; k < 32u; k++)
                            sum += w[k] * (s3k_mix_real)x[k];
                        v = main_div3((int32_t)main_clamp16(main_times3_over8((int64_t)llround(sum))) * 8);
                    }
                    const int s = main_dc32_step_ab(&dd, v - din, (uint32_t)leak, magic, dc_a, dc_b);
                    din = v;
                    const int l = o[0] + s;
                    o[0] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
                    if (sides == 1u) {                   /* the right, the left's */
                        const int r2 = o[1] + s;
                        o[1] = (int16_t)(r2 > 32767 ? 32767 : r2 < -32768 ? -32768 : r2);
                    }
                }
                dc[c] = dd; m->dc_in[c] = din;
            }
            if (sides == 1u) { dc[1] = dc[0]; m->dc_in[1] = m->dc_in[0]; }
        } else
#endif
        for (unsigned i = 0; i < bn; i++) {
            const uint64_t mc = MCS(i);
#if DC_HOST32 && DC_ANTI_FOLD && DC_FOLD_WHOLE
            if (near) {                                  /* TONGARA-EXTRAS: the same sums as below, in 32 bits */
                const int32_t d = (int32_t)(mc - t0);
                {   /* TONGARA-EXTRAS: the loop's count in one step: the chip samples k with k x 1,008 at most d, up to chips
                       (d rises sample by sample, so done only rises, as the loop's) */
                    const unsigned upto = d < 0 ? 0u : (uint32_t)d / MAIN_YM_SAMPLE_MC + 1u, want = upto < chips ? upto : chips;
                    if (want > done) done = want;
                }
                const uint32_t row = done * MAIN_YM_SAMPLE_MC - (uint32_t)d - 1u;
                int64_t side[2];
                int sure[2] = { 0, 0 };                  /* (a whole-number sum: under 32 x 2^26 x 1, so in 32 bits) */
                int64_t q[2];
                q[0] = main_fold_dot(main_fold_q[row], il + 16 + done);
                if (sides == 2u) q[1] = main_fold_dot(main_fold_q[row], ir + 16 + done);
                for (unsigned c = 0; c < sides; c++) {
                    const int32_t tie = (int32_t)((uint32_t)q[c] & 0x7fffffffu) - 0x40000000;
                    if (tie > edge32 || tie < -edge32) {
                        side[c] = (q[c] + 0x40000000) >> 31;   /* (no half here: rounding to nearest, as llround) */
                        sure[c] = 1;
                        continue;
                    }
                    const double *w = main_fold_b[row];
                    const int32_t *x = (c ? ir : il) + 16 + done;
                    double sum = 0;
                    for (unsigned k = 0; k < 32u; k++)
                        sum += w[k] * (s3k_mix_real)x[k];
                    side[c] = (int64_t)llround(sum);
                }
                int16_t s[2];
                for (unsigned c = 0; c < sides; c++) {
                    int v;
                    if (sure[c]) {                       /* TONGARA-EXTRAS: main_times3_over8 and main_clamp16 in 32 bits */
                        const int32_t s32 = (int32_t)side[c];
                        int32_t g;
                        if (s32 > 0x2aaaaaa0 || s32 < -0x2aaaaaa0) g = (int32_t)((int64_t)s32 * 3 / 8);
                        else { const int32_t t = s32 * 3; g = (t + ((t >> 31) & 7)) >> 3; }
                        v = main_div3((g > 32767 ? 32767 : g < -32768 ? -32768 : g) * 8);
                    } else
                        v = main_div3((int32_t)main_clamp16(main_times3_over8(side[c])) * 8);
#if DC_BLOCK32
                    if (dc_fast) { s[c] = main_dc32_step_ab(&dc[c], v - m->dc_in[c], (uint32_t)leak, magic, dc_a, dc_b); m->dc_in[c] = v; continue; }
#endif
                    m->dc_out[c] += (int64_t)(v - m->dc_in[c]) * 65536 - (leak >= 2 ? main_over_leak_fast(m->dc_out[c], (uint32_t)leak, magic)
                                                                                     : main_over_leak(m->dc_out[c], (uint32_t)leak));
                    m->dc_in[c] = v;
                    s[c] = main_clamp16(main_over_65536(m->dc_out[c]));
                }
                if (sides == 1u) {                       /* TONGARA-EXTRAS: the right, the left's */
                    s[1] = s[0];
                    m->dc_in[1] = m->dc_in[0];
                    m->dc_out[1] = m->dc_out[0];
#if DC_BLOCK32
                    dc[1] = dc[0];
#endif
                }
                int16_t *o = out + 2u * (i0 + i);
                const int l = o[0] + s[0], rr = o[1] + s[1];
                o[0] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
                o[1] = (int16_t)(rr > 32767 ? 32767 : rr < -32768 ? -32768 : rr);
                continue;
            }
#endif
            while (done < chips && t0 + (uint64_t)done * MAIN_YM_SAMPLE_MC <= mc) done++;
            const int32_t cl = done ? fl[done - 1] : cur0_l, cr = done ? fr[done - 1] : cur0_r;
            const int32_t pl = done >= 2 ? fl[done - 2] : done ? cur0_l : prev0_l;
            const int32_t pr = done >= 2 ? fr[done - 2] : done ? cur0_r : prev0_r;
            const uint64_t ym_mc = t0 + (uint64_t)done * MAIN_YM_SAMPLE_MC;
            int32_t frac = (int32_t)((uint32_t)(mc + MAIN_YM_SAMPLE_MC - ym_mc) * 65536u / MAIN_YM_SAMPLE_MC);
#if DC_ANTI_FOLD
            (void)cl; (void)cr; (void)pl; (void)pr; (void)frac;
            /* TONGARA-EXTRAS: render_timed's: its newest chip sample is this block's done - 1 (buffer index 47 + done),
               its taps the 32 up to it, its weights those for m->ym_mc - mc (1 to 1,008 master clocks) */
            const uint32_t row = (uint32_t)(ym_mc - mc) - 1u;
            int64_t side[2];
#if DC_FOLD_WHOLE
            /* TONGARA-EXTRAS: each side's sum in whole numbers; where it is sure to round as the double sum does,
               that rounding, else the double sum itself */
            const int64_t q[2] = { main_fold_dot(main_fold_q[row], il + 16 + done), main_fold_dot(main_fold_q[row], ir + 16 + done) };
            for (unsigned c = 0; c < 2u; c++) {
                const int64_t tie = (q[c] & 0x7fffffff) - 0x40000000;   /* from the half between two whole numbers */
                if (edge >= 0 && (tie > edge || tie < -edge)) {
                    side[c] = q[c] >= 0 ? (q[c] + 0x40000000) >> 31 : -((-q[c] + 0x40000000) >> 31);   /* (llround's: halves away from 0) */
                    continue;
                }
                const double *w = main_fold_b[row];
                const int32_t *x = (c ? ir : il) + 16 + done;
                double sum = 0;
                for (unsigned k = 0; k < 32u; k++)
                    sum += w[k] * (s3k_mix_real)x[k];
                side[c] = (int64_t)llround(sum);
            }
#else
            const double *w = main_fold_b[row];
            const s3k_mix_real *xl = bl + 16 + done, *xr = br + 16 + done;
            double sl = 0, sr = 0;
            for (unsigned k = 0; k < 32u; k++) {
                sl += w[k] * xl[k];
                sr += w[k] * xr[k];
            }
            side[0] = (int64_t)llround(sl);
            side[1] = (int64_t)llround(sr);
#endif
#else
            int64_t side[2] = { pl + (((int64_t)(cl - pl) * (int64_t)frac) >> 16),
                                pr + (((int64_t)(cr - pr) * (int64_t)frac) >> 16) };
#endif
            int16_t s[2];
            for (unsigned c = 0; c < 2; c++) {
                int v = (int32_t)main_clamp16(main_times3_over8(side[c])) * 8 / 3;
#if DC_BLOCK32
                if (dc_fast) { s[c] = main_dc32_step(&dc[c], v - m->dc_in[c], (uint32_t)leak, magic); m->dc_in[c] = v; continue; }   /* TONGARA-EXTRAS */
#endif
                m->dc_out[c] += (int64_t)(v - m->dc_in[c]) * 65536 - (leak >= 2 ? main_over_leak_fast(m->dc_out[c], (uint32_t)leak, magic)
                                                                                 : main_over_leak(m->dc_out[c], (uint32_t)leak));
                m->dc_in[c] = v;
                s[c] = main_clamp16(main_over_65536(m->dc_out[c]));
            }
            int16_t *o = out + 2u * (i0 + i);
            const int l = o[0] + s[0], rr = o[1] + s[1];
            o[0] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            o[1] = (int16_t)(rr > 32767 ? 32767 : rr < -32768 ? -32768 : rr);
        }
#if DC_BLOCK32
        if (dc_fast) { m->dc_out[0] = main_dc32_total(&dc[0]); m->dc_out[1] = main_dc32_total(&dc[1]); }   /* TONGARA-EXTRAS */
#endif
    }
}

int s3k_audio_mix_idle_to(S3kAudioMix *m, uint64_t mc)
{
    if (!m->timed || m->paused) return 0;
    if (m->ym_mc > mc) return 1;
    uint32_t k = (uint32_t)((mc - m->ym_mc) / MAIN_YM_SAMPLE_MC) + 1u;   /* the chip's samples at or before 'mc' */
    uint64_t last = m->ym_mc + (uint64_t)(k - 1u) * MAIN_YM_SAMPLE_MC;
    S3kPsg psg_was = m->psg;
    if (!s3k_psg_idle_to(&m->psg, last)) return 0;        /* its ticks up to the last of them, as each sample runs them */
    if (!s3k_ym_exact_idle(&m->ym.exact_chip, k)) { m->psg = psg_was; return 0; }
    int32_t bias = m->ym.keep_bias ? 0 : 6 * (4 << 5);
    m->held_l = m->ym.exact_chip.out_l - bias;            /* (as s3k_ym2612_clock gives it) */
    m->held_r = m->ym.exact_chip.out_r - bias;
    m->ym_mc = last + MAIN_YM_SAMPLE_MC;
    return 1;
}
#endif

void s3k_audio_mix_ym_write(S3kAudioMix *m, unsigned part, uint8_t reg, uint8_t value)
{
    s3k_ym2612_write(&m->ym, part, reg, value);
}

uint8_t s3k_audio_mix_ym_status(const S3kAudioMix *m)
{
    return s3k_ym2612_status(&m->ym);
}

#if S3K_TONGARA_EXTRAS && (DCRSDK_FM_MIX || DC_LIVE_SEPARATE)
void s3k_audio_mix_psg_write_at(S3kAudioMix *m, uint8_t value, uint64_t mc)   /* TONGARA-EXTRAS: main's (src/audio_mix.c), for the live effects' engine */
{
    if (m->timed)
        s3k_psg_write_at(&m->psg, value, mc);
    else
        s3k_psg_write(&m->psg, value);
}
#endif
void s3k_audio_mix_psg_write(S3kAudioMix *m, uint8_t value)
{
    s3k_psg_write(&m->psg, value);
}
