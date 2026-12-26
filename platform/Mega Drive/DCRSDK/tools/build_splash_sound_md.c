/* Makes 'DCRSDK/Splash.pcm', the splash screen's sound, from assets/credits/splash.wav.
 *
 *     gcc -O2 build_splash_sound_md.c -o build_splash_sound_md -lm
 *     build_splash_sound_md ../../../../assets/credits/splash.wav "../Splash.pcm"
 *
 * It is one channel of 8-bit sound, 16000 a second, up to where only silence is left. Each
 * sample is a 4-bit step from the last. What the 16 steps are is chosen from 16 sets for
 * every 32 samples, so quiet parts are as fine as loud ones are quick: what is lost is about
 * 32 dB below the sound, as much as 8 bits lose anyway. The ways to put it are tried side by
 * side, and the closest kept.
 *
 * The file: the steps, two to a byte, then the 16 sets of 16, then which set each 32 samples
 * use, two to a byte. What is two to a byte has the first in the high half. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 16000
#define SAMPLES 33600
#define BLOCK 32
#define BLOCKS (SAMPLES / BLOCK)
#define SETS 16
#define STEPS 16
#define KEPT 24                          /* how many ways are kept at each sample */
#define SILENCE 128

typedef struct {
    double error;
    int level;
    unsigned char steps[BLOCK];
} Way;

static double sound[SAMPLES];
static int set[SETS][STEPS];
static unsigned char chosen[BLOCKS], packed[SAMPLES / 2];

static unsigned little(const unsigned char *p, unsigned bytes)
{
    return bytes ? p[0] | little(p + 1, bytes - 1) << 8 : 0;
}

/* The wav, 8 bits and two channels, as one at RATE, without what is too high for that */
static int load(const char *name)
{
    enum { HEADER = 44, REACH = 64 };
    static unsigned char file[1 << 20];
    FILE *f = fopen(name, "rb");
    if (!f)
        return 0;
    size_t size = fread(file, 1, sizeof file, f);
    fclose(f);
    if (size < HEADER || little(file + 22, 2) != 2 || little(file + 34, 2) != 8)
        return 0;
    const long count = (long)((size - HEADER) / 2);
    const double step = (double)little(file + 24, 4) / RATE, pi = acos(-1);
    for (long i = 0; i < SAMPLES; i++) {
        double sum = 0, weights = 0;
        for (long k = -REACH; k <= REACH; k++) {
            const long at = (long)floor(i * step) + k;
            const double x = (at - i * step) / step, window = 0.5 + 0.5 * cos(pi * x * step / (REACH + 1));
            const double weight = (fabs(x) < 1e-9 ? 1 : sin(pi * x) / (pi * x)) * window;
            const int value = at < 0 || at >= count ? 0 : file[HEADER + at * 2] + file[HEADER + at * 2 + 1] - 2 * SILENCE;
            sum += value / 2.0 * weight;
            weights += weight;
        }
        sound[i] = sum / weights;
    }
    return 1;
}

/* Every set has 0 and seven steps each way, wider apart the larger they are, and one more down */
static void make_sets(void)
{
    static const double place[8] = { 0, 1, 2, 3, 4, 5.5, 7, 9.2 };
    for (int s = 0; s < SETS; s++) {
        const double size = s ? 0.6 * pow(1.25, s - 1) : 0.5;
        int last = -1;
        for (int i = 0; i < 8; i++) {
            int step = (int)(size * place[i] + 0.5);
            last = step <= last ? last + 1 : step;
            set[s][i] = last > 127 ? 127 : last;
        }
        for (int i = 1; i < 8; i++)
            set[s][15 - i] = -set[s][i];
        set[s][15] = -2 * set[s][7] + set[s][6];
        if (set[s][15] < -128)
            set[s][15] = -128;
    }
}

static int by_error(const void *a, const void *b)
{
    const double d = ((const Way *)a)->error - ((const Way *)b)->error;
    return d < 0 ? -1 : d > 0;
}

/* A block with set s from a level: the closest way */
static Way try_set(const double *want, int s, int level)
{
    static Way ways[KEPT * STEPS], kept[KEPT];
    int count = 1;
    kept[0] = (Way){ 0, level, { 0 } };
    for (int i = 0; i < BLOCK; i++) {
        int found = 0, at[256];
        memset(at, -1, sizeof at);
        for (int w = 0; w < count; w++)
            for (int step = 0; step < STEPS; step++) {
                const int next = kept[w].level + set[s][step];
                if (next < 0 || next > 255)
                    continue;
                const double off = want[i] - (next - SILENCE), error = kept[w].error + off * off;
                if (at[next] < 0)
                    at[next] = found++;
                else if (ways[at[next]].error <= error)
                    continue;
                Way *way = &ways[at[next]];
                *way = kept[w];
                way->error = error;
                way->level = next;
                way->steps[i] = (unsigned char)step;
            }
        qsort(ways, (size_t)found, sizeof *ways, by_error);
        count = found < KEPT ? found : KEPT;
        memcpy(kept, ways, (size_t)count * sizeof *ways);
    }
    return kept[0];
}

int main(int count, char **names)
{
    if (count != 3 || !load(names[1])) {
        fprintf(stderr, "build_splash_sound_md splash.wav Splash.pcm\n");
        return 1;
    }
    make_sets();
    double error = 0, power = 0;
    int level = SILENCE;
    for (int b = 0; b < BLOCKS; b++) {
        Way best = { 1e30, 0, { 0 } };
        for (int s = 0; s < SETS; s++) {
            Way way = try_set(sound + b * BLOCK, s, level);
            if (way.error < best.error) {
                best = way;
                chosen[b] = (unsigned char)s;
            }
        }
        level = best.level;
        error += best.error;
        for (int i = 0; i < BLOCK; i++) {
            packed[(b * BLOCK + i) / 2] |= (unsigned char)(best.steps[i] << (i & 1 ? 0 : 4));
            power += sound[b * BLOCK + i] * sound[b * BLOCK + i];
        }
    }
    FILE *f = fopen(names[2], "wb");
    if (!f)
        return 1;
    fwrite(packed, 1, sizeof packed, f);
    for (int s = 0; s < SETS; s++)
        for (int i = 0; i < STEPS; i++)
            fputc(set[s][i] & 255, f);
    for (int b = 0; b < BLOCKS; b += 2)
        fputc(chosen[b] << 4 | chosen[b + 1], f);
    fclose(f);
    printf("error %.1f dB, ends at %d, %d bytes\n", 10 * log10(error / power), level - SILENCE, SETS * STEPS + BLOCKS / 2 + SAMPLES / 2);
    return 0;
}
