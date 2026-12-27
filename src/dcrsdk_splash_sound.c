/* TONGARA-EXTRAS: the sounds played as they were recorded, added to the sound drivers' frame at the host's rate: the
 * splash screen's (dcrsdk_splash_screen, src/dcrsdk_credits_screen.c), and the Death Egg's fall and landing in LAUNCH
 * BASE ENDING: ORIGINS (src/sk_title.c), which is Origins' own sounds for them. */
#include "dcrsdk_internal.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
#include "dcrsdk_splash_sound.inc"
#include "dcrsdk_fall_sound.inc"
#define COUNT (sizeof splash_sound / sizeof splash_sound[0])
#define FULL 4096                    /* full volume; stopped, it goes down to 0 in FULL samples */

static uint64_t place = (uint64_t)COUNT << 32;   /* the next sample, with 32 bits below it; the end: not playing */
static int volume;
static int stopping;
static uint64_t fall_place = (uint64_t)FALL_COUNT << 32;
static int fall_volume;
static int fall_stopping;
static int mixed;                    /* the host asks for these sounds */

void dcrsdk_splash_sound(int on)
{
    if (on) {
        place = 0;
        volume = FULL;
    }
    stopping = !on;
}

int dcrsdk_fall_sound(int on)
{
    if (on == 2)                     /* it is soon: the song's fade can go on under it */
        return mixed;
    if (on) {
        fall_place = 0;
        fall_volume = FULL;
    }
    fall_stopping = !on;
    return mixed;
}

static int16_t added(int16_t sample, int more)
{
    int v = sample + more;
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

static void fall_mix(int16_t *out, unsigned frames, unsigned rate)
{
    const uint64_t step = ((uint64_t)FALL_RATE << 32) / rate;
    for (unsigned i = 0; i < frames && fall_volume && fall_place >> 32 < FALL_COUNT; i++, fall_place += step) {
        const size_t at = (size_t)(fall_place >> 32), next = at + 1u < FALL_COUNT ? at + 1u : at;
        const int part = (int)((uint32_t)fall_place >> 24);
        for (unsigned side = 0; side < 2u; side++) {
            const int v = (fall_sound[at][side] * (256 - part) + fall_sound[next][side] * part) / 256;
            out[2u * i + side] = added(out[2u * i + side], v * fall_volume / FULL);
        }
        fall_volume -= fall_stopping;
    }
}

void dcrsdk_splash_sound_mix(int16_t *out, unsigned frames, unsigned rate)
{
    mixed = 1;
    fall_mix(out, frames, rate);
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
