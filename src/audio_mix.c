/*
 * audio_mix.c - YM2612 + PSG mixer/resampler for s3k-c.
 *
 * The YM2612 runs at its native rate (clock/144, ~53,267 Hz); the host rate
 * is reached by linear interpolation between consecutive native samples.
 * The PSG is sampled directly at the host rate (it box-filters internally).
 *
 * Levels: full-scale FM channels peak at about +/-8191; the centered
 * PSG channel swing is +/-2048 at 0 dB. The final 3/8 gain preserves
 * headroom; a final clamp protects against unexpected summed peaks.
 */
#include <math.h>   /* TONGARA-EXTRAS: the tools' anti-fold sinc */
#include "s3k_audio_mix.h"
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS */

#include <string.h>

void s3k_audio_mix_init(S3kAudioMix *m, unsigned rate)
{
    memset(m, 0, sizeof(*m));
    if (rate == 0) rate = 44100;
    m->rate = rate;
    s3k_ym2612_reset(&m->ym);
    s3k_psg_reset(&m->psg);
    m->step = ((uint64_t)S3K_YM2612_CLOCK_NTSC << 32) / ((uint64_t)S3K_YM2612_CLOCKS_PER_SAMPLE * rate);
    m->pos = 0;
}

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX: a second order low-pass at 16 kHz on the YM2612's own rate
 * (53,267 Hz): flat to 10 kHz, -17 dB at 22,050 Hz, so what lies above the host rate's
 * limit does not fold back down as hiss when the stream is brought to 44,100 Hz. */
static int32_t lowpass(double *z, int32_t in)
{
    static const double b0 = 0.392123, b1 = 0.784246, a1 = 0.372309, a2 = 0.196184;
    double out = b0 * in + z[0];
    z[0] = b1 * in - a1 * out + z[1];
    z[1] = b0 * in - a2 * out;
    return (int32_t)out;
}

/* TONGARA-EXTRAS: FM MIX: a short linear-phase filter, 3 samples' delay: taps[0] on the
 * middle of its 7 samples, taps[1] to taps[3] on each pair further out. */
static int32_t fir7(double *z, int32_t in, const double taps[4])
{
    int k;
    for (k = 6; k > 0; k--) z[k] = z[k - 1];
    z[0] = in;
    return (int32_t)(taps[0] * z[3] + taps[1] * (z[2] + z[4]) + taps[2] * (z[1] + z[5]) + taps[3] * (z[0] + z[6]));
}

/* TONGARA-EXTRAS: FM MIX: Genesis Plus GX brings the YM2612 to the host rate by band-limited
 * synthesis (blip_buf), which takes the treble down gently; the low-pass and the linear
 * interpolation here take less off. White noise through blip_buf (as its libretro core uses
 * it) and through this path, 44,100 Hz: this path was 0.6 dB brighter at 4 kHz, 1.0 at 6,
 * 1.3 at 8, 1.5 at 10 and 12, 0.9 at 14. This short filter on the YM2612's own samples (linear
 * phase, 3 samples' delay; its taps fitted by least squares to that difference) brings the
 * whole path to within 0.3 dB of Genesis Plus GX's up to 14 kHz. */
static const double treble_as_gpgx[4] = { 0.96520, -0.04083, 0.04084, 0.01740 };

/* TONGARA-EXTRAS: FM MIX: Genesis Plus GX puts each PSG step into blip_buf at its own time;
 * here the PSG is averaged over each YM2612 sample, which takes its treble down more. White
 * noise at the PSG's tick rate through both, 44,100 Hz: this path was 0.5 dB duller at 10 kHz,
 * 1.3 at 14 and 1.9 at 16. This filter on the PSG alone (taps fitted by least squares, to
 * 15 kHz) brings it within 0.15 dB on average. */
static const double psg_as_gpgx[4] = { 1.27247, -0.19299, 0.07724, -0.02049 };
#endif

static int16_t mix_clamp(int64_t v)
{
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (int16_t)v;
}

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX: with 'tick' set, it is called before each of the YM2612's own
 * samples, and once more before the PSG is sampled, with how far through the host frame
 * that comes (0 to 65536), so a timed write can land on the chip's sample it belongs to. */
void s3k_audio_mix_render_ticks(S3kAudioMix *m, int16_t *out, unsigned frames, S3kAudioMixTick tick, void *user)
#else
void s3k_audio_mix_render(S3kAudioMix *m, int16_t *out, unsigned frames)
#endif
{
    unsigned i;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    m->untimed_ran = 1;                 /* TONGARA-EXTRAS: FM MIX */
#endif
    for (i = 0; i < frames; ++i) {
        int64_t frac, l, r;
        int32_t psg;
        m->pos += m->step;
        while (m->pos >= ((uint64_t)1 << 32)) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
            if (tick)                   /* TONGARA-EXTRAS: FM MIX: the step's share before this sample */
                tick(user, (uint32_t)(((m->step - (m->pos - ((uint64_t)1 << 32))) << 16) / m->step));
#endif
            m->pos -= (uint64_t)1 << 32;
            m->prev_l = m->cur_l;
            m->prev_r = m->cur_r;
            s3k_ym2612_clock(&m->ym, &m->cur_l, &m->cur_r);
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
            if (m->lowpass) {           /* TONGARA-EXTRAS: FM MIX */
                /* The PSG at the YM2612's own rate, added before the filters, so it is
                 * brought to the host rate by the same path as the FM, as Genesis Plus GX
                 * brings both through one blip_buf. Averaged at the host rate (below), its
                 * square waves' harmonics folded back down as treble: 1.4 dB too much at 10
                 * to 16 kHz and 5.7 dB above 16 kHz against Genesis Plus GX. */
                m->psg.one_sided = 1;
                int32_t native_psg = fir7(m->ps, s3k_psg_sample(&m->psg, S3K_YM2612_CLOCK_NTSC / S3K_YM2612_CLOCKS_PER_SAMPLE),
                                          psg_as_gpgx);
                m->cur_l += native_psg;
                m->cur_r += native_psg;
                m->cur_l = lowpass(m->lp_l, m->cur_l);
                m->cur_r = lowpass(m->lp_r, m->cur_r);
                m->cur_l = fir7(m->tr_l, m->cur_l, treble_as_gpgx);   /* TONGARA-EXTRAS: FM MIX */
                m->cur_r = fir7(m->tr_r, m->cur_r, treble_as_gpgx);
            }
#endif
        }
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        if (tick)                       /* TONGARA-EXTRAS: FM MIX: the rest, before the PSG */
            tick(user, 65536u);
#endif
        frac = (int64_t)(m->pos >> 16); /* 0..65535 */
        l = m->prev_l + (((int64_t)(m->cur_l - m->prev_l) * frac) >> 16);
        r = m->prev_r + (((int64_t)(m->cur_r - m->prev_r) * frac) >> 16);
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        psg = m->lowpass ? 0 : s3k_psg_sample(&m->psg, m->rate);   /* TONGARA-EXTRAS: FM MIX: added above */
#else
        psg = s3k_psg_sample(&m->psg, m->rate);
#endif
        out[2 * i] = mix_clamp(((l + psg) * 3) / 8);
        out[2 * i + 1] = mix_clamp(((r + psg) * 3) / 8);
    }
}

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
void s3k_audio_mix_render(S3kAudioMix *m, int16_t *out, unsigned frames)
{
    s3k_audio_mix_render_ticks(m, out, frames, NULL, NULL);   /* TONGARA-EXTRAS: FM MIX: the same loop */
}
#endif

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
#define YM_SAMPLE_MC 1008u   /* TONGARA-EXTRAS: FM MIX: 7 master clocks x 144 */
#if TOOLS_ANTI_FOLD
/* TONGARA-EXTRAS: the Dreamcast's music tools (build_music.c and the rest, built with DCRSDK_MAIN_SOUND): the chip's
   samples (53,267 a second) taken to the host rate by a windowed sinc in place of the straight-line blend. At the
   Dreamcast's 32 kHz a tone above 16 kHz comes back folded below it as a false tone, and the blend makes mirror
   tones of its own: a harsh edge on the recordings (the emerald jingle the worst). As the Dreamcast's live path
   (platform/dreamcast/src/audio_mix.c, DC_ANTI_FOLD): 32 chip samples a host sample, cut at 13.5 kHz, Kaiser
   window (beta 8), each sample 16 chip samples (0.3 ms) late; weights for 1024 steps between two chip samples,
   the step's weights blended to the exact time. */
#define TOOLS_FOLD_STEPS 1024u
static double tools_fold_w[TOOLS_FOLD_STEPS + 1u][32];
static double tools_fold_i0(double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= x * x / (4.0 * k * k); s += t; } return s; }
static void tools_fold_init(void)
{
    static int ready;
    if (ready) return;
    ready = 1;
    const double pi = 3.14159265358979323846, fc = 13500.0 / (53693175.0 / 1008.0), beta = 8.0;
    for (unsigned p = 0; p <= TOOLS_FOLD_STEPS; p++) {
        double sum = 0;
        for (unsigned k = 0; k < 32u; k++) {
            const double d = (double)k - 15.0 - (double)p / TOOLS_FOLD_STEPS, r = d / 16.0;
            const double win = r * r < 1.0 ? tools_fold_i0(beta * sqrt(1.0 - r * r)) / tools_fold_i0(beta) : 0.0;
            const double x = 2.0 * fc * d;
            tools_fold_w[p][k] = 2.0 * fc * (x == 0.0 ? 1.0 : sin(pi * x) / (pi * x)) * win;
            sum += tools_fold_w[p][k];
        }
        for (unsigned k = 0; k < 32u; k++) tools_fold_w[p][k] /= sum;
    }
}
#endif
/* TONGARA-EXTRAS: FM MIX: see s3k_audio_mix.h. */
void s3k_audio_mix_render_timed(S3kAudioMix *m, int16_t *out, uint64_t mc, S3kAudioMixDeliver deliver, void *user)
{
    if (!m->timed && !m->untimed_ran) {   /* new chips: every sample and tick from their start */
        m->timed = 1;
        m->psg.one_sided = 1;
        m->ym_mc = (m->origin_mc + YM_SAMPLE_MC - 1u) / YM_SAMPLE_MC * YM_SAMPLE_MC;
        m->psg.tick_mc = (m->origin_mc + 239u) / 240u * 240u;
        m->held_l = m->held_r = 0;
    } else if (!m->timed || mc > m->ym_mc + 2u * 896040u) {   /* from the untimed path, or after */
        m->timed = 1;                                        /* two frames or more unheard: the */
        m->psg.one_sided = 1;                                /* grid from here, the sample before */
        s3k_psg_untimed(&m->psg);                            /* now the last made */
        m->ym_mc = (mc / YM_SAMPLE_MC + 1u) * YM_SAMPLE_MC;
        m->psg.tick_mc = (m->ym_mc - YM_SAMPLE_MC + 239u) / 240u * 240u;
        s3k_ym2612_clock(&m->ym, &m->held_l, &m->held_r);
    }
    while (m->ym_mc <= mc) {
        if (deliver)
            deliver(user, m->ym_mc);       /* every write at or before this sample */
        /* the PSG's ticks through the last sample's time, then the two together, as before */
        int32_t psg = fir7(m->ps, s3k_psg_sample_to(&m->psg, m->ym_mc), psg_as_gpgx);
        m->prev_l = m->cur_l;
        m->prev_r = m->cur_r;
        m->cur_l = fir7(m->tr_l, lowpass(m->lp_l, m->held_l + psg), treble_as_gpgx);
        m->cur_r = fir7(m->tr_r, lowpass(m->lp_r, m->held_r + psg), treble_as_gpgx);
        s3k_ym2612_clock(&m->ym, &m->held_l, &m->held_r);
        m->ym_mc += YM_SAMPLE_MC;
#if TOOLS_ANTI_FOLD
        m->fold_l[m->fold_n & 63u] = m->cur_l;   /* TONGARA-EXTRAS: the sample, its time m->ym_mc as the blend takes it */
        m->fold_r[m->fold_n & 63u] = m->cur_r;
        m->fold_n++;
#endif
    }
#if TOOLS_ANTI_FOLD
    /* TONGARA-EXTRAS: the time 16 chip samples back: between the samples 17 and 16 back from the newest (whose time
       is m->ym_mc), 'frac' of the way from the older; taps from 32 back to 1 back */
    tools_fold_init();
    const double frac = 1.0 - (double)(m->ym_mc - mc) / YM_SAMPLE_MC, pos = frac * TOOLS_FOLD_STEPS;
    unsigned step = (unsigned)pos;
    if (step >= TOOLS_FOLD_STEPS) step = TOOLS_FOLD_STEPS - 1u;
    const double g = pos - step;
    double sl = 0, sr = 0;
    for (unsigned k = 0; k < 32u; k++) {
        const double w = tools_fold_w[step][k] + (tools_fold_w[step + 1u][k] - tools_fold_w[step][k]) * g;
        const unsigned at = (m->fold_n - 32u + k) & 63u;   /* 32 - k back from the newest */
        sl += w * m->fold_l[at];
        sr += w * m->fold_r[at];
    }
    int64_t l = (int64_t)llround(sl);
    int64_t r = (int64_t)llround(sr);
#else
    int64_t frac = (int64_t)((mc + YM_SAMPLE_MC - m->ym_mc) * 65536u / YM_SAMPLE_MC);   /* 0..65535 */
    int64_t l = m->prev_l + (((int64_t)(m->cur_l - m->prev_l) * frac) >> 16);
    int64_t r = m->prev_r + (((int64_t)(m->cur_r - m->prev_r) * frac) >> 16);
#endif
    out[0] = mix_clamp((l * 3) / 8);
    out[1] = mix_clamp((r * 3) / 8);
}

void s3k_audio_mix_psg_write_at(S3kAudioMix *m, uint8_t value, uint64_t mc)
{
    if (m->timed)
        s3k_psg_write_at(&m->psg, value, mc);
    else
        s3k_psg_write(&m->psg, value);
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

void s3k_audio_mix_psg_write(S3kAudioMix *m, uint8_t value)
{
    s3k_psg_write(&m->psg, value);
}
