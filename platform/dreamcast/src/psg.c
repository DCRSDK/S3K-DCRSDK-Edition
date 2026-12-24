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

#include "audio_tables.h"
#include <string.h>
#if S3K_DC_MAIN_SOUND
#include <math.h>                                                   /* TONGARA-EXTRAS */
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
#endif

#define PSG_TICK_RATE (S3K_PSG_CLOCK_NTSC / 16u) /* 223,721 Hz (truncated) */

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
    memcpy(p->vol,dc_psg_vol,sizeof p->vol);
#if S3K_DC_MAIN_SOUND
    for (i = 0; i < 15; ++i)                                        /* TONGARA-EXTRAS: main's: Genesis Plus GX's 2800 at 150%, halved */
        p->vol[i] = (int32_t)(2100.0 * pow(10.0, -2.0 * i / 20.0) + 0.5);
    p->vol[15] = 0;
#endif
}

#if S3K_DC_MAIN_SOUND
static void main_flush(S3kPsg *p);
#endif
void s3k_psg_write(S3kPsg *p, uint8_t v)
{
    unsigned r;
#if S3K_DC_MAIN_SOUND
    if (p->lazy) main_flush(p);                     /* TONGARA-EXTRAS: the silent ticks run before it changes anything */
#endif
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
}

int32_t s3k_psg_sample(S3kPsg *p, unsigned output_rate)
{
    int32_t acc = 0;
    unsigned n = 0;
    if (output_rate == 0) return 0;
    int32_t vol[4];
    int32_t current=0;
    for (unsigned i=0;i<4u;i++) {
        vol[i]=p->vol[p->atten[i]];
        current+=(i==3u?(p->lfsr&1u):p->output[i])?vol[i]:-vol[i];
    }
    p->frac += PSG_TICK_RATE;
    while (p->frac >= output_rate) {
        p->frac -= output_rate;
        /* The held level changes only on tone edges or a changed noise bit.
           Keep it between ticks instead of expanding four volumes every tick. */
        for (unsigned i=0;i<3u;i++) {
            if (p->counter[i]==0 || --p->counter[i]==0) {
                p->counter[i]=p->period[i]?p->period[i]:1;
                p->output[i]^=1;
                current+=p->output[i]?2*vol[i]:-2*vol[i];
            }
        }
        if (p->counter[3]==0 || --p->counter[3]==0) {
            unsigned rate=p->period[3]&3u;
            p->counter[3]=rate==3u?(p->period[2]?p->period[2]:1):(uint16_t)(0x10u<<rate);
            p->output[3]^=1;
            if (p->output[3]) {
                unsigned old=p->lfsr&1u;
                unsigned fb=(p->period[3]&4u)?((p->lfsr^(p->lfsr>>3))&1u):old;
                p->lfsr=(uint16_t)((p->lfsr>>1)|(fb<<15));
                if (old!=(p->lfsr&1u)) current+=(p->lfsr&1u)?2*vol[3]:-2*vol[3];
            }
        }
        acc+=current;n++;
    }
    /* Even at rate=1, 223721 ticks * maximum 8192 level fits int32. */
    return n?acc/(int32_t)n:current;
}

#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: main's PSG (src/psg.c, FM MIX on), for S3K_DC_MAIN_SOUND's mixer. At rate 3 the
 * chip clocks the noise with tone 2's own flips, so the two stay in step (Genesis Plus GX starts
 * the noise on tone 2's counter). */
static void main_tone2_noise(S3kPsg *p)
{
    p->output[3] ^= 1;
    if (p->output[3]) {
        unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1);
        p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15));
    }
}
S3K_HOT static void main_tick(S3kPsg *p)
{
    for (int i = 0; i < 3; ++i) {
        if (p->counter[i] == 0 || --p->counter[i] == 0) {
            p->counter[i] = p->period[i] ? p->period[i] : 1;
            p->output[i] ^= 1;
            if (i == 2 && (p->period[3] & 3) == 3) main_tone2_noise(p);
        }
    }
    if ((p->period[3] & 3) == 3) return;   /* clocked above */
    if (p->counter[3] == 0 || --p->counter[3] == 0) {
        unsigned rate = p->period[3] & 3;
        p->counter[3] = rate == 3 ? (p->period[2] ? p->period[2] : 1) : (uint16_t)(0x10u << rate);
        p->output[3] ^= 1;
        if (p->output[3]) {
            unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1);
            p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15));
        }
    }
}
/* Each channel 0 or the full swing, as the chip's own output (the DC blocker follows). */
S3K_HOT static int32_t main_one_sided(const S3kPsg *p)
{
    int32_t s = 0;
    for (int i = 0; i < 3; ++i) s += p->output[i] ? 2 * p->vol[p->atten[i]] : 0;
    s += (p->lfsr & 1) ? 2 * p->vol[p->atten[3]] : 0;
    return s;
}
int32_t s3k_psg_sample_main(S3kPsg *p, unsigned output_rate)
{
    int32_t acc = 0;   /* TONGARA-EXTRAS: Dreamcast: 32-bit (at most 5 ticks of 4 x 4,200), no 64-bit divide */
    unsigned n = 0;
    if (output_rate == 0) return 0;
    p->frac += PSG_TICK_RATE;
    while (p->frac >= output_rate) {
        p->frac -= output_rate;
        main_tick(p);
        acc += main_one_sided(p);
        ++n;
    }
    if (n == 4) return acc >> 2;                                    /* acc is never negative */
    if (n == 5) return acc / 5;                                     /* a multiply: the divisor is fixed */
    return n ? acc / (int32_t)n : main_one_sided(p);
}

/* TONGARA-EXTRAS: main's timed PSG (src/psg.c, FM MIX): writes at their own tick. */
#define MAIN_PSG_TICK_MC 240u                                       /* 15 x 16 */
S3K_HOT static void main_apply_oldest(S3kPsg *p)
{
    s3k_psg_write(p, p->queued_value[p->queued_from]);
    p->queued_from = (uint8_t)((p->queued_from + 1u) & 63u);
    p->queued_count--;
}
void s3k_psg_write_at(S3kPsg *p, uint8_t v, uint64_t mc)
{
    if (!p->queued_count && mc <= p->tick_mc) {                     /* before the next tick */
        s3k_psg_write(p, v);
        return;
    }
    if (p->queued_count == 64u) main_apply_oldest(p);               /* (no room: the oldest now) */
    unsigned k = (p->queued_from + p->queued_count++) & 63u;
    p->queued_mc[k] = mc;
    p->queued_value[k] = v;
}
#ifndef PSG_FAST_SAMPLE
#define PSG_FAST_SAMPLE 1   /* TONGARA-EXTRAS: a sample's ticks worked out per channel (0: tick by tick, as before) */
#endif
#if PSG_FAST_SAMPLE
/* TONGARA-EXTRAS: one tone channel over 'r' ticks as main_tick runs it, its output bit after each tick counted:
   it flips on its counter's tick (the first at counter, or at once when 0), then every period. Returns how many of
   the ticks it was on; its counter and bit left as main_tick leaves them. */
S3K_HOT static inline __attribute__((always_inline)) unsigned main_tone_on(uint16_t *counter, uint8_t *out, uint16_t period, unsigned r)
{
    unsigned c = *counter ? *counter : 1u, per = period ? period : 1u, o = *out, on = 0;
#if DC_PSG_RUN
    if (per == 1u && c <= r) {   /* TONGARA-EXTRAS: a flip every tick from tick c on (period 0 or 1), in one step */
        const unsigned flips = r - c + 1u;           /* bits after the flips: o^1, o, o^1, ... */
        on = o * (c - 1u) + (o ? flips / 2u : (flips + 1u) / 2u);
        *out = (uint8_t)(o ^ (flips & 1u));
        *counter = 1u;
        return on;
    }
#endif
    while (c <= r) { on += o * (c - 1u); o ^= 1u; on += o; r -= c; c = per; }
    on += o * r;
    *counter = (uint16_t)(c - r);
    *out = (uint8_t)o;
    return on;
}
/* TONGARA-EXTRAS: s3k_psg_sample_to's sample with no write in its ticks, worked out per channel: the same sum of
   each tick's one-sided level (main_one_sided), the same divide. */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_fast_sample_live(S3kPsg *p, uint64_t until_mc, unsigned live);
S3K_HOT static int32_t main_fast_sample(S3kPsg *p, uint64_t until_mc) { return main_fast_sample_live(p, until_mc, 7u); }
/* TONGARA-EXTRAS: live: the tone channels (bits 0-2) worked out here; a channel left out is one at level 0 whose
   counter and bit the caller moves on itself (tone 2 only when the noise doesn't follow it) */
S3K_HOT static inline __attribute__((always_inline)) int32_t main_fast_sample_live(S3kPsg *p, uint64_t until_mc, unsigned live)
{
    /* (a sample is a few ticks: the gap in 32 bits, so a multiply by the divisor's reciprocal, not a 64-bit divide,
       which the Dreamcast's CPU only has as a slow library call) */
    unsigned k = ((uint32_t)(until_mc - p->tick_mc) + MAIN_PSG_TICK_MC - 1u) / MAIN_PSG_TICK_MC;
    p->tick_mc += (uint64_t)k * MAIN_PSG_TICK_MC;
    int32_t acc = ((live & 1u) ? 2 * p->vol[p->atten[0]] * (int32_t)main_tone_on(&p->counter[0], &p->output[0], p->period[0], k) : 0)
                + ((live & 2u) ? 2 * p->vol[p->atten[1]] * (int32_t)main_tone_on(&p->counter[1], &p->output[1], p->period[1], k) : 0);
    unsigned on2 = 0, onn = 0, b = p->lfsr & 1u;
    if ((p->period[3] & 3u) == 3u) {   /* the noise flips with tone 2 (main_tone2_noise), at the same tick */
        unsigned c = p->counter[2] ? p->counter[2] : 1u, per = p->period[2] ? p->period[2] : 1u, o = p->output[2], r = k;
        while (c <= r) {
            on2 += o * (c - 1u); onn += b * (c - 1u);
            o ^= 1u; main_tone2_noise(p); b = p->lfsr & 1u;
            on2 += o; onn += b; r -= c; c = per;
        }
        on2 += o * r; onn += b * r;
        p->counter[2] = (uint16_t)(c - r); p->output[2] = (uint8_t)o;
    } else {
        on2 = (live & 4u) ? main_tone_on(&p->counter[2], &p->output[2], p->period[2], k) : 0u;
        unsigned c = p->counter[3] ? p->counter[3] : 1u, per = 0x10u << (p->period[3] & 3u), o = p->output[3], r = k;
        while (c <= r) {
            onn += b * (c - 1u);
            o ^= 1u;
            if (o) { unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1); p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15)); b = p->lfsr & 1u; }
            onn += b; r -= c; c = per;
        }
        onn += b * r;
        p->counter[3] = (uint16_t)(c - r); p->output[3] = (uint8_t)o;
    }
    acc += 2 * p->vol[p->atten[2]] * (int32_t)on2 + 2 * p->vol[p->atten[3]] * (int32_t)onn;
    if (k == 4) return acc >> 2;
    if (k == 5) return acc / 5;
    return acc / (int32_t)k;
}
#endif
#if PSG_FAST_SAMPLE && DC_PSG_RUN
/* TONGARA-EXTRAS: s3k_psg_sample_to over a run: with no write in the run's ticks, each of its calls takes the fast
   path (main_fast_sample) after the first's flush, so the run is those calls without the per-call tests */
__attribute__((noinline)) int s3k_psg_run(S3kPsg *p, uint64_t first_mc, uint32_t step_mc, unsigned n, int32_t *out)
{
    if (!n || step_mc < MAIN_PSG_TICK_MC) return 0;
    const uint64_t last = first_mc + (uint64_t)(n - 1u) * step_mc;
    if (p->queued_count && p->queued_mc[p->queued_from] <= last + MAIN_PSG_TICK_MC) return 0;
    if (p->atten[0] == 15u && p->atten[1] == 15u && p->atten[2] == 15u && p->atten[3] == 15u) return 0;   /* (the silent path's) */
    if (!(p->tick_mc < first_mc && first_mc - p->tick_mc < (1u << 20))) return 0;
    if (p->lazy) main_flush(p);
    /* tone channels at level 0 (their part of each sample is 0 x their count) moved on over all the run's ticks at
       the end, in one step: the same counter and bit as tick by tick (tone 2 not when the noise follows it) */
    unsigned live = 7u;
    for (unsigned i = 0; i < 3u; i++)
        if (p->atten[i] == 15u && !(i == 2u && (p->period[3] & 3u) == 3u)) live &= ~(1u << i);
    const uint64_t tick0 = p->tick_mc;
    uint64_t t = first_mc;
#ifndef DC_PSG_STILL
#define DC_PSG_STILL 1   /* TONGARA-EXTRAS: the samples up to the next flip filled in one go (0: each worked out) */
#endif
#if DC_PSG_STILL
    /* TONGARA-EXTRAS: a sample whose ticks hold no flip is the same level at each, and so is their mean: the samples up
       to the next counter's flip are all that level. The sample with a flip in it is worked out as before. */
    const int follows = (p->period[3] & 3u) == 3u;
    const unsigned c_all = 0xffffu;                      /* (a counter that is not heard: never first) */
    for (unsigned j = 0; j < n;) {
        const unsigned c0 = (live & 1u) ? p->counter[0] : c_all, c1 = (live & 2u) ? p->counter[1] : c_all;
        const unsigned c2 = (live & 4u) ? p->counter[2] : c_all, c3 = follows ? c_all : p->counter[3];
        unsigned c = c0 < c1 ? c0 : c1, d = c2 < c3 ? c2 : c3;   /* ticks to the first flip of what is heard (and of the noise) */
        if (d < c) c = d;
        uint32_t gap = (uint32_t)(t - p->tick_mc), k = (gap + MAIN_PSG_TICK_MC - 1u) / MAIN_PSG_TICK_MC;
        if (k < c) {
            int32_t level = p->lfsr & 1u ? 2 * p->vol[p->atten[3]] : 0;
            if ((live & 1u) && p->output[0]) level += 2 * p->vol[p->atten[0]];
            if ((live & 2u) && p->output[1]) level += 2 * p->vol[p->atten[1]];
            if ((live & 4u) && p->output[2]) level += 2 * p->vol[p->atten[2]];
            uint32_t used = 0;
            const unsigned from = j;
            do {
                out[j++] = level;
                used += k;
                gap += step_mc - k * MAIN_PSG_TICK_MC;       /* (the next sample's, from the last tick run) */
                k = gap - 721u < 240u ? 4u : gap - 961u < 240u ? 5u : (gap + MAIN_PSG_TICK_MC - 1u) / MAIN_PSG_TICK_MC;
            } while (j < n && used + k < c);
            t += (uint64_t)(j - from) * step_mc;
            p->tick_mc += (uint64_t)used * MAIN_PSG_TICK_MC;
            if (live & 1u) p->counter[0] = (uint16_t)(c0 - used);
            if (live & 2u) p->counter[1] = (uint16_t)(c1 - used);
            if (live & 4u) p->counter[2] = (uint16_t)(c2 - used);
            if (!follows) p->counter[3] = (uint16_t)(c3 - used);
            continue;
        }
        out[j++] = main_fast_sample_live(p, t, live);
        t += step_mc;
    }
#else
    if (live == 7u) for (unsigned j = 0; j < n; j++, t += step_mc) out[j] = main_fast_sample_live(p, t, 7u);
    else for (unsigned j = 0; j < n; j++, t += step_mc) out[j] = main_fast_sample_live(p, t, live);
#endif
    if (live != 7u) {
        const uint32_t ticks = (uint32_t)(p->tick_mc - tick0) / MAIN_PSG_TICK_MC;
        for (unsigned i = 0; i < 3u; i++) {
            if (live & (1u << i)) continue;
            const uint32_t c = p->counter[i] ? p->counter[i] : 1u, per = p->period[i] ? p->period[i] : 1u;
            if (ticks < c) { p->counter[i] = (uint16_t)(c - ticks); continue; }
            const uint32_t after = ticks - c;
            p->output[i] ^= (uint8_t)((1u + after / per) & 1u);
            p->counter[i] = (uint16_t)(per - after % per);
        }
    }
    return 1;
}
#else
int s3k_psg_run(S3kPsg *p, uint64_t first_mc, uint32_t step_mc, unsigned n, int32_t *out)
{
    (void)p; (void)first_mc; (void)step_mc; (void)n; (void)out;
    return 0;
}
#endif
S3K_HOT int32_t s3k_psg_sample_to(S3kPsg *p, uint64_t until_mc)
{
    int32_t acc = 0;   /* Dreamcast: 32-bit (at most 5 ticks of 4 x 4,200), as s3k_psg_sample_main */
    unsigned n = 0;
    if (!p->queued_count && p->atten[0] == 15u && p->atten[1] == 15u && p->atten[2] == 15u && p->atten[3] == 15u) {
        /* TONGARA-EXTRAS: silent (every channel at level 0) and nothing to write: its ticks are only counted,
           and run in one step when it is next needed (s3k_psg_idle_to's, the same counters and noise) */
        if (p->tick_mc < until_mc && until_mc - p->tick_mc < (1u << 30)) {   /* TONGARA-EXTRAS: the loop's count in one step */
            const uint32_t k = ((uint32_t)(until_mc - p->tick_mc) + MAIN_PSG_TICK_MC - 1u) / MAIN_PSG_TICK_MC;
            p->tick_mc += (uint64_t)k * MAIN_PSG_TICK_MC;
            p->lazy += k;
        }
        for (; p->tick_mc < until_mc; p->tick_mc += MAIN_PSG_TICK_MC) p->lazy++;
        return 0;
    }
    if (p->lazy) main_flush(p);
#if PSG_FAST_SAMPLE
    if (p->tick_mc < until_mc && until_mc - p->tick_mc < (1u << 20) && (!p->queued_count || p->queued_mc[p->queued_from] > until_mc + MAIN_PSG_TICK_MC))
        return main_fast_sample(p, until_mc);   /* TONGARA-EXTRAS: no write in its ticks */
#endif
    for (; p->tick_mc < until_mc; p->tick_mc += MAIN_PSG_TICK_MC, n++) {
        while (p->queued_count && p->queued_mc[p->queued_from] <= p->tick_mc) main_apply_oldest(p);
        main_tick(p);
        acc += main_one_sided(p);
    }
    if (n == 4) return acc >> 2;                                    /* acc is never negative */
    if (n == 5) return acc / 5;
    return n ? acc / (int32_t)n : main_one_sided(p);
}
/* one tone counter run 'k' ticks as main_tick runs it: how many times it flipped */
static uint32_t main_count_on(uint16_t *counter, uint16_t period, uint32_t k)
{
    uint32_t first = *counter ? *counter : 1u, p = period ? period : 1u;   /* the first flip's tick */
    if (k < first) { *counter = (uint16_t)(*counter ? *counter - k : 0u); return 0; }
    uint32_t after = k - first;
    *counter = (uint16_t)(p - after % p);
    return 1u + after / p;
}
static int main_skip(S3kPsg *p, uint32_t k);
static void main_flush(S3kPsg *p)
{
    uint32_t k = p->lazy;
    p->lazy = 0;
    (void)main_skip(p, k);
}
int s3k_psg_idle_to(S3kPsg *p, uint64_t until_mc)
{
    if (p->queued_count || p->atten[0] != 15u || p->atten[1] != 15u || p->atten[2] != 15u || p->atten[3] != 15u) return 0;
    uint32_t k = p->lazy;
    p->lazy = 0;
    if (p->tick_mc < until_mc) {
        uint32_t more = (uint32_t)((until_mc - p->tick_mc + MAIN_PSG_TICK_MC - 1u) / MAIN_PSG_TICK_MC);
        p->tick_mc += (uint64_t)more * MAIN_PSG_TICK_MC;
        k += more;
    }
    return main_skip(p, k);
}
/* every channel's counter, output and the noise run 'k' ticks in one step, as main_tick runs them */
static int main_skip(S3kPsg *p, uint32_t k)
{
    if (!k) return 1;
    for (int i = 0; i < 2; ++i) p->output[i] ^= (uint8_t)(main_count_on(&p->counter[i], p->period[i], k) & 1u);
    uint32_t flips = main_count_on(&p->counter[2], p->period[2], k);
    p->output[2] ^= (uint8_t)(flips & 1u);
    if ((p->period[3] & 3) == 3) {                   /* the noise flips with tone 2 */
        while (flips--) main_tone2_noise(p);
        return 1;
    }
    uint32_t rate = p->period[3] & 3, np = 0x10u << rate;
    uint32_t first = p->counter[3] ? p->counter[3] : 1u;
    if (k < first) { p->counter[3] = (uint16_t)(p->counter[3] ? p->counter[3] - k : 0u); return 1; }
    uint32_t after = k - first, nflips = 1u + after / np;
    p->counter[3] = (uint16_t)(np - after % np);
    while (nflips--) {                               /* (at most a frame's ticks over 16) */
        p->output[3] ^= 1;
        if (p->output[3]) {
            unsigned fb = (p->period[3] & 4) ? ((p->lfsr ^ (p->lfsr >> 3)) & 1) : (p->lfsr & 1);
            p->lfsr = (uint16_t)((p->lfsr >> 1) | (fb << 15));
        }
    }
    return 1;
}
void s3k_psg_untimed(S3kPsg *p)
{
    while (p->queued_count) main_apply_oldest(p);
}
#endif                                                              /* TONGARA-EXTRAS: S3K_DC_MAIN_SOUND */
