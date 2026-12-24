/* TONGARA-EXTRAS: the splash screen's sound (dcrsdk_splash_screen, src/dcrsdk_credits_screen.c), played as it was
 * recorded: added to the sound drivers' frame at the host's rate. */
#include "dcrsdk_internal.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
#include "dcrsdk_splash_sound.inc"
#define COUNT (sizeof splash_sound / sizeof splash_sound[0])
#define FULL 4096                    /* full volume; stopped, it goes down to 0 in FULL samples */

static uint64_t place = (uint64_t)COUNT << 32;   /* the next sample, with 32 bits below it; the end: not playing */
static int volume;
static int stopping;

void dcrsdk_splash_sound(int on)
{
    if (on) {
        place = 0;
        volume = FULL;
    }
    stopping = !on;
}

static int16_t added(int16_t sample, int more)
{
    int v = sample + more;
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

void dcrsdk_splash_sound_mix(int16_t *out, unsigned frames, unsigned rate)
{
    const uint64_t step = ((uint64_t)SPLASH_RATE << 32) / rate;
    for (unsigned i = 0; i < frames && volume && place >> 32 < COUNT; i++, place += step) {
        const size_t at = (size_t)(place >> 32), next = at + 1u < COUNT ? at + 1u : at;
        const int part = (int)((uint32_t)place >> 24);   /* between two samples, of 256 */
        for (unsigned side = 0; side < 2u; side++) {
            const int v = (splash_sound[at][side] - 128) * (256 - part) + (splash_sound[next][side] - 128) * part;
            out[2u * i + side] = added(out[2u * i + side], v * volume / FULL);
        }
        volume -= stopping;
    }
}
#else
typedef int dcrsdk_splash_sound_unused;
#endif
