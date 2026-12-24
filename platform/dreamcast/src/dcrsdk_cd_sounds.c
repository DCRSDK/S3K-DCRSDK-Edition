/* TONGARA-EXTRAS: Sonic CD's Spin Dash and Peel Out sounds, played by the game's own sound driver.
 *
 * The Mega CD game's FM sounds $9C (the charge), $91 (the launch) and $AB (the charge stopped), from the Sonic CD
 * disassembly (src/Sound Drivers/FM/SFX). Its driver and this one read the same notes, instruments and commands, but
 * for "no more pitch slide", $F1 there and $FA here. There they play on FM1 and FM2, free while the music comes off
 * the disc; here on FM5 and FM4, as the game's own effects do.
 *
 * They have the sound numbers $DD to $DF, which the game never uses, and stand at the start of the effects' bank,
 * over the SEGA voice, which nothing else reads and which stops every other sound (src/smps.c). */
#include "dcrsdk_extras.h"
#include "dcrsdk_internal.h"
#include "s3k_rom_symbols.h"
#if DCRSDK_CD_MOVES
#define AT(place) (uint8_t)((0x8000u + (place)) & 255u), (uint8_t)((0x8000u + (place)) >> 8)
enum { CHARGE = 0, CHARGE_TRACK = CHARGE + 10, CHARGE_HOLD = CHARGE_TRACK + 14, STOP = CHARGE_HOLD + 6, STOP_TRACK = STOP + 10,
       LAUNCH = STOP_TRACK + 1, LAUNCH_LOW = LAUNCH + 16, LAUNCH_LOW_1 = LAUNCH_LOW + 9, LAUNCH_LOW_2 = LAUNCH_LOW_1 + 7,
       LAUNCH_HIGH = LAUNCH_LOW_2 + 10, LAUNCH_FADE = LAUNCH_HIGH + 27, VOICES = LAUNCH_FADE + 11, NOTE = VOICES + 75, NOTE_LEFT = NOTE + 16, NOTE_RIGHT = NOTE_LEFT + 14,
       NOTE_VOICE = NOTE_RIGHT + 16, WHOLE = NOTE_VOICE + 25 };
#define VOICE_REV 0x3c, 0x00,0x44,0x02,0x02, 0x1f,0x1f,0x1f,0x15, 0x00,0x1f,0x00,0x00, 0x00,0x00,0x00,0x00, 0x0f,0x0f,0x0f,0x0f, \
                  0x0d,0x80,0x28,0x80
static const uint8_t sounds[WHOLE] = {
    /* the charge: up a slide, then held until it is stopped */
    AT(VOICES + 50), 1, 1, 0x80, 5, AT(CHARGE_TRACK), 0x00, 0x05,
    0xef, 0, 0x80, 0x01, 0xf0, 0x01, 0x01, 0x09, 0xff, 0xca, 0x22, 0xfa, 0xe6, 0x02,
    0xe7, 0xd1, 0x02, 0xf6, AT(CHARGE_HOLD),
    /* the charge stopped */
    AT(VOICES), 1, 1, 0x80, 5, AT(STOP_TRACK), 0x00, 0x00,
    0xf2,
    /* the launch: a low roar and the rev dying away */
    AT(VOICES), 1, 2, 0x80, 5, AT(LAUNCH_LOW), 0x00, 0x0a, 0x80, 4, AT(LAUNCH_HIGH), 0x00, 0x00,
    0xef, 0, 0xf0, 0x01, 0x01, 0x20, 0x08, 0x80, 0x0a,
    0x88, 0x0f, 0xf7, 0, 3, AT(LAUNCH_LOW_1),
    0x88, 0x0a, 0xe6, 0x05, 0xf7, 0, 6, AT(LAUNCH_LOW_2), 0xf2,
    0xef, 1, 0xf0, 0x01, 0x01, 0xc5, 0x1a, 0xcd, 0x07, 0xfb, 0x0c, 0xe6, 0x09, 0xef, 2, 0xf0, 0x03, 0x01, 0x09, 0xff,
    0xca, 0x25, 0xf0, 0x00, 0x01, 0x00, 0x00,
    0xe7, 0xe6, 0x01, 0xcb, 0x02, 0xf7, 0, 0x2a, AT(LAUNCH_FADE), 0xf2,
    /* the instruments */
    0xfa, 0x21,0x30,0x10,0x32, 0x1f,0x1f,0x1f,0x1f, 0x05,0x18,0x09,0x02, 0x06,0x0f,0x06,0x02, 0x1f,0x2f,0x4f,0x2f, 0x0f,0x1a,0x0e,0x80,
    0xfd, 0x09,0x03,0x00,0x00, 0x1f,0x1f,0x1f,0x1f, 0x10,0x0c,0x0c,0x0c, 0x0b,0x1f,0x10,0x05, 0x1f,0x2f,0x4f,0x2f, 0x09,0x80,0x8e,0x88,
    VOICE_REV,
    /* the Death Egg coming down (LAUNCH BASE ENDING: ORIGINS): the long note, sliding up, that Sonic & Knuckles' title song opens
     * with, from its FM5 and FM4 parts, without the rest of the song */
    AT(NOTE_VOICE), 1, 2, 0x80, 5, AT(NOTE_LEFT), 0x00, 0x05, 0x80, 4, AT(NOTE_RIGHT), 0x00, 0x05,
    0xe0, 0x80, 0xef, 0, 0xf0, 0x01, 0x01, 0x06, 0x00, 0xac, 0x60, 0xe7, 0xac, 0xf2,
    0xe0, 0x40, 0xe1, 0xfc, 0xef, 0, 0xf0, 0x01, 0x01, 0x06, 0x00, 0xac, 0x60, 0xe7, 0xac, 0xf2,
    0x3d, 0x51, 0x21, 0x30, 0x10, 0x1f, 0x1f, 0x1f, 0x1f, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x4f, 0x4f, 0x4f, 0x10, 0x8e, 0x8e, 0x8e
};

/* where a sound number's data is in the driver's ROM window, or 0 for the game's own sounds */
static int falling;                                                          /* the ending's scene: its note has the charge's number */
void dcrsdk_death_egg_note(int on) { falling = on; }
uint16_t dcrsdk_cd_sound_place(uint8_t sound)
{
    if (falling && sound == DCRSDK_SOUND_DEATH_EGG_NOTE)
        return 0x8000u + NOTE;
    return sound == DCRSDK_SOUND_CD_CHARGE ? 0x8000u + CHARGE : sound == DCRSDK_SOUND_CD_LAUNCH ? 0x8000u + LAUNCH
         : sound == DCRSDK_SOUND_CD_STOP ? 0x8000u + STOP : 0u;
}

/* the byte there, or -1 past the end of them */
int dcrsdk_cd_sound_byte(uint16_t address)
{
    return address >= 0x8000u && address < 0x8000u + WHOLE ? sounds[address - 0x8000u] : -1;
}

static int charging;                                                         /* the charge sound is going */

uint8_t dcrsdk_charge_sound(const S3kMemory *m)
{
    if (!dcrsdk_feature_value(m, DCRSDK_FEATURE_CD_MOVE_SOUNDS))
        return S3K_SOUND_SPINDASH;
    charging = 1;
    return DCRSDK_SOUND_CD_CHARGE;
}

uint8_t dcrsdk_launch_sound(const S3kMemory *m)
{
    if (!dcrsdk_feature_value(m, DCRSDK_FEATURE_CD_MOVE_SOUNDS))
        return S3K_SOUND_DASH;
    charging = 0;
    return DCRSDK_SOUND_CD_LAUNCH;
}

/* Each frame of a level: once nobody is charging (let go too soon, or hit), the charge sound stops. */
S3kResult dcrsdk_cd_sounds_frame(S3kMemory *m, S3kZ80Bus bus, void *user)
{
    if (!charging || RAM(m, S3K_RAM_PLAYER_1)[61] || RAM(m, S3K_RAM_PLAYER_2)[61] || m->peelout_active)
        return S3K_OK;
    charging = 0;
    return s3k_play_sfx(m, DCRSDK_SOUND_CD_STOP, bus, user);
}
#endif
