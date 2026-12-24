/* TONGARA-EXTRAS: writes src/fold_weights.h, the Dreamcast live sound's sinc weights (src/audio_mix.c, DC_ANTI_FOLD).
 *
 * The PC's SEPARATE mix as the music tools run it (src/audio_mix.c at the top of the repository, TOOLS_ANTI_FOLD)
 * works out 1,025 steps of weights with sin and sqrt, then for each host sample blends two steps to the sample's
 * time. A host sample's time is a whole number of master clocks, so there are only 1,008 times a sample can fall
 * at between two chip samples: this writes the blended weights for each of them, made by the PC's own sums in the
 * PC's own order, so the Dreamcast needs no sin or sqrt of its own (its maths library may round them another way)
 * and no blend.
 *
 *   gcc -O2 -fno-builtin-sincos -o make_fold_weights.exe make_fold_weights.c -lm
 *   make_fold_weights.exe > ../src/fold_weights.h
 *
 * It also writes the same weights times 2^31, rounded to whole numbers, for the SH4's multiply-accumulate.
 *
 * Build it with the music tools' compiler and flags (build_tools_main_sound.sh), so its sin and sqrt are theirs. */
#include <math.h>
#include <stdio.h>

#define YM_SAMPLE_MC 1008u          /* src/audio_mix.c's */
#define TOOLS_FOLD_STEPS 1024u      /* src/audio_mix.c's */

static double tools_fold_w[TOOLS_FOLD_STEPS + 1u][32];
static double tools_fold_i0(double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= x * x / (4.0 * k * k); s += t; } return s; }
static void tools_fold_init(void)   /* src/audio_mix.c's, line for line */
{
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

int main(void)
{
    tools_fold_init();
    printf("/* TONGARA-EXTRAS: written by tools/make_fold_weights.c: do not edit. The PC SEPARATE mix's sinc weights,\n"
           "   blended for each time a host sample can fall at: row d - 1 for a sample d master clocks before the next\n"
           "   chip sample (render_timed's m->ym_mc - mc, 1 to 1,008). */\n");
    printf("static const double main_fold_b[%u][32] __attribute__((aligned(32))) = {\n", YM_SAMPLE_MC);
    for (unsigned d = 1; d <= YM_SAMPLE_MC; d++) {
        /* render_timed's, in its order and types */
        const double frac = 1.0 - (double)(unsigned long long)d / YM_SAMPLE_MC, pos = frac * TOOLS_FOLD_STEPS;
        unsigned step = (unsigned)pos;
        if (step >= TOOLS_FOLD_STEPS) step = TOOLS_FOLD_STEPS - 1u;
        const double g = pos - step;
        printf("    {");
        for (unsigned k = 0; k < 32u; k++) {
            const double w = tools_fold_w[step][k] + (tools_fold_w[step + 1u][k] - tools_fold_w[step][k]) * g;
            printf("%s%a", k ? "," : "", w);
        }
        printf("},\n");
    }
    printf("};\n");
    /* the same weights times 2^31, rounded: the SH4 sums them in whole numbers (multiply-accumulate) and takes the
       double sums above only where that sum is too near a rounding edge to be sure (src/audio_mix.c) */
    printf("static const int32_t main_fold_q[%u][32] __attribute__((aligned(32))) = {\n", YM_SAMPLE_MC);
    for (unsigned d = 1; d <= YM_SAMPLE_MC; d++) {
        const double frac = 1.0 - (double)(unsigned long long)d / YM_SAMPLE_MC, pos = frac * TOOLS_FOLD_STEPS;
        unsigned step = (unsigned)pos;
        if (step >= TOOLS_FOLD_STEPS) step = TOOLS_FOLD_STEPS - 1u;
        const double g = pos - step;
        printf("    {");
        for (unsigned k = 0; k < 32u; k++) {
            const double w = tools_fold_w[step][k] + (tools_fold_w[step + 1u][k] - tools_fold_w[step][k]) * g;
            if (!(w > -1.0 && w < 1.0)) { fprintf(stderr, "a weight of 1 or more\n"); return 1; }
            printf("%s%lld", k ? "," : "", llround(w * 2147483648.0));
        }
        printf("},\n");
    }
    printf("};\n");
    return 0;
}
