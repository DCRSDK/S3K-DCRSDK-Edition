/* Makes the recorded sounds: 'DCRSDK/Splash.pcm', the splash screen's, and 'DCRSDK/Landing.pcm', the Death Egg
 * landing on the volcano.
 *
 *     gcc -O2 build_sound_md.c -o build_sound_md -lm
 *     build_sound_md ../../../../assets/credits/splash.wav ../Splash.pcm 1050 1.5
 *     build_sound_md ../../../../assets/origins/death-egg-landing.wav ../Landing.pcm 1600 5.2 fast
 *
 * The numbers are how long it is, in 32 samples, and how much louder than the recording. "fast" is for 22 kHz.
 *
 * It is one channel of 8-bit sound, RATE a second, up to where only silence is left: what the
 * console's Z80 does with the player's 442 cycles for two samples, and 3 more to read the
 * cartridge. The player loses some of the treble, as it puts one sample halfway between each
 * two, so it is given that much more here. The Death Egg's landing has far more treble than the
 * splash: it has FAST_RATE and nothing between two samples. The splash is louder than the recording, since the
 * console's samples are quieter than the other versions', and only turned down for the few
 * thousandths of a second around a peak that would not fit. Each
 * sample is a 4-bit step from the last. What the 16 steps are is chosen from 16 sets for
 * every 32 samples, so quiet parts are as fine as loud ones are quick: what is lost is about
 * 32 dB below the sound, as much as 8 bits lose anyway. The ways to put it are tried side by
 * side, and the closest kept.
 *
 * The file: the steps, two to a byte, then the 16 sets of 16, then which set each 32 samples
 * use, two to a byte. What is two to a byte has the first in the high half. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 16077.0
#define FAST_RATE 21490.0                /* and without what is halfway between two */
#define AROUND 32                        /* samples each side of a peak */
#define LOUDEST 126.0
#define BLOCK 32
#define BLOCKS 1700                      /* the most the Z80 has room for */
#define SAMPLES (BLOCKS * BLOCK)
#define SETS 16
#define STEPS 16
#define KEPT 24                          /* how many ways are kept at each sample */
#define SILENCE 128

typedef struct {
    double error;
    int level;
    unsigned char steps[BLOCK];
} Way;

static double recorded[1 << 19], recorded_rate, sound[SAMPLES];
static long recorded_count;
static int fast;
static int set[SETS][STEPS];
static unsigned char chosen[BLOCKS], packed[SAMPLES / 2];

static unsigned little(const unsigned char *p, unsigned bytes)
{
    return bytes ? p[0] | little(p + 1, bytes - 1) << 8 : 0;
}

/* The wav, 8 or 16 bits and one or two channels, as one: as it is, and at RATE, without what is too high for that */
static int load(const char *name)
{
    enum { HEADER = 44, REACH = 64 };
    static unsigned char file[sizeof recorded / sizeof *recorded * 2];
    FILE *f = fopen(name, "rb");
    if (!f)
        return 0;
    size_t size = fread(file, 1, sizeof file, f);
    fclose(f);
    const unsigned channels = little(file + 22, 2), bytes = little(file + 34, 2) / 8;
    if (size < HEADER || channels < 1 || channels > 2 || bytes < 1 || bytes > 2)
        return 0;
    const long count = (long)((size - HEADER) / (channels * bytes));
    for (long i = 0; i < count; i++)
        for (unsigned c = 0; c < channels; c++) {
            const unsigned char *p = file + HEADER + ((size_t)i * channels + c) * bytes;
            recorded[i] += (bytes == 1 ? p[0] - SILENCE : (int16_t)little(p, 2) / 256.0) / channels;
        }
    recorded_count = count;
    recorded_rate = little(file + 24, 4);
    const double step = recorded_rate / (fast ? FAST_RATE : RATE), pi = acos(-1);
    for (long i = 0; i < SAMPLES; i++) {
        double sum = 0, weights = 0;
        for (long k = -REACH; k <= REACH; k++) {
            const long at = (long)floor(i * step) + k;
            const double x = (at - i * step) / step, window = 0.5 + 0.5 * cos(pi * x * step / (REACH + 1));
            const double weight = (fabs(x) < 1e-9 ? 1 : sin(pi * x) / (pi * x)) * window;
            if (at >= 0 && at < count)
                sum += recorded[at] * weight;
            weights += weight;
        }
        sound[i] = sum / weights;
    }
    return 1;
}

/* What the player takes from the treble, put back first */
static void add_treble(void)
{
    enum { REACH = 32, PARTS = 512 };
    static double in[SAMPLES];
    const double pi = acos(-1);
    double filter[REACH + 1];
    for (int k = 0; k <= REACH; k++) {
        double sum = 0;
        for (int p = 0; p < PARTS; p++) {
            const double turn = pi * (p + 0.5) / PARTS;          /* the pitch: pi is half of RATE */
            const double half = turn / (fast ? 2 : 4);           /* each value stays for a sample, or half of one */
            const double held = sin(half) / half, kept = fast ? held : (1 + cos(turn / 2)) / 2 * held;
            sum += cos(turn * k) / kept / PARTS;
        }
        filter[k] = sum * (0.5 + 0.5 * cos(pi * k / (REACH + 1)));
    }
    memcpy(in, sound, sizeof in);
    for (int i = 0; i < SAMPLES; i++) {
        sound[i] = in[i] * filter[0];
        for (int k = 1; k <= REACH; k++)
            sound[i] += ((i >= k ? in[i - k] : 0) + (i + k < SAMPLES ? in[i + k] : 0)) * filter[k];
    }
}

static void make_louder(double louder)
{
    static double fits[SAMPLES], lowest[SAMPLES];
    const double pi = acos(-1);
    for (int i = 0; i < SAMPLES; i++) {
        sound[i] *= louder;
        fits[i] = fabs(sound[i]) > LOUDEST ? LOUDEST / fabs(sound[i]) : 1;
    }
    for (int i = 0; i < SAMPLES; i++) {
        lowest[i] = 1;
        for (int k = i - AROUND; k <= i + AROUND; k++)
            if (k >= 0 && k < SAMPLES && fits[k] < lowest[i])
                lowest[i] = fits[k];
    }
    for (int i = 0; i < SAMPLES; i++) {
        double sum = 0, weights = 0;
        for (int k = -AROUND; k <= AROUND; k++) {
            const double weight = 0.5 + 0.5 * cos(pi * k / (AROUND + 1));
            sum += (i + k >= 0 && i + k < SAMPLES ? lowest[i + k] : 1) * weight;
            weights += weight;
        }
        sound[i] *= sum / weights;
    }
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
    fast = count == 6 && !strcmp(names[5], "fast");
    const int blocks = count == 5 || count == 6 ? atoi(names[3]) : 0;
    if (blocks < 2 || blocks > BLOCKS || blocks % 2 || !load(names[1])) {
        fprintf(stderr, "build_sound_md sound.wav sound.pcm BLOCKS LOUDER [fast] (BLOCKS is even, %d at most)\n", BLOCKS);
        return 1;
    }
    add_treble();
    make_louder(atof(names[4]));
    make_sets();
    double error = 0, power = 0;
    int level = SILENCE;
    for (int b = 0; b < blocks; b++) {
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
    fwrite(packed, 1, (size_t)blocks * BLOCK / 2, f);
    for (int s = 0; s < SETS; s++)
        for (int i = 0; i < STEPS; i++)
            fputc(set[s][i] & 255, f);
    for (int b = 0; b < blocks; b += 2)
        fputc(chosen[b] << 4 | chosen[b + 1], f);
    fclose(f);
    printf("error %.1f dB, ends at %d, %d bytes\n", 10 * log10(error / power), level - SILENCE, SETS * STEPS + blocks / 2 + blocks * BLOCK / 2);
    return 0;
}
