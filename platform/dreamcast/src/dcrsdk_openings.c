/* Tongara's DCRSDK Extras: rules for every Angel Island opening, run at the
 * top of each level frame.
 *
 * Debug mode is held off while an opening plays, so B cannot turn the hidden
 * player into the debug cursor, and put back once the player has control.
 *
 * With SKIPPABLE INTROS on, Start, A, B or C skips an opening once the screen
 * has faded in. The skip saves the checkpoint the game saves when an opening
 * ends (star post 1 at $13A0,$41A, timer 0, as s3k_aiz1_resize does) and
 * restarts the level from it, as Sonic & Knuckles' own skip does in Mushroom
 * Hill. If Angel Island's music is playing, the level load leaves it playing
 * rather than fading it and starting it over. The title screen's demo is
 * never skipped; Start already ends it. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

#define OBJECT_CODE 0xffffffu            /* an object's code, less its flag byte */
#define SKIP_BUTTONS (S3K_PAD_START | S3K_PAD_A | S3K_PAD_B | S3K_PAD_C)
#define FADE_STEPS_LEFT 0x7fffu          /* Palette_fade_timer, less its hold bit */
#define ANGEL_ISLAND_1 0x0000u

/* The checkpoint, view and level events the game saves after an opening. */
#define START_X 0x13a0u
#define START_Y 0x041au
#define START_VIEW_X 0x1300u
#define START_VIEW_Y 0x0390u
#define START_EVENTS 2u                  /* s3k_aiz1_resize's step when it saves */
#define FIRST_STAR_POST 1u

/* The object that plays the opening for the player mode, in place of the
 * game's; 0 to keep the game's. */
uint32_t dcrsdk_opening_object(const S3kMemory *memory, uint16_t mode)
{
    if (dcrsdk_knuckles_intro_wanted(memory))
        return DCRSDK_OBJECT_KNUCKLES_AIZ_INTRO;
    if (dcrsdk_tails_intro_wanted(memory))
        return DCRSDK_OBJECT_TAILS_INTRO;
    if (mode < 2u && dcrsdk_sonic_intro_wanted(memory))
        return DCRSDK_OBJECT_SONIC_INTRO;
    return 0;
}

static int debug_held;
static uint16_t saved_debug_mode;
#define FIRST_MUSIC_AFTER_SOUNDS 0xdcu   /* Sonic & Knuckles' credits, then the commands */
static uint8_t last_music;               /* the last music asked of the sound driver */
static int keep_music;

static int opening_object(uint32_t code)
{
    switch (code) {
    case DCRSDK_OBJECT_TAILS_INTRO:          /* stays until the Tornado has gone */
        return dcrsdk_tails_intro_playing();
    case S3K_ROM_AIZ_PLANE_INTRO_OBJECT:     /* Sonic's opening */
    case S3K_ROM_CUTSCENE_KNUCKLES_AIZ1:     /* Knuckles' scene in it */
    case DCRSDK_OBJECT_SONIC_INTRO:
    case DCRSDK_OBJECT_KNUCKLES_INTRO:
    case DCRSDK_OBJECT_KNUCKLES_AIZ_INTRO:
#if DCRSDK_INTRO_SURFING
    case DCRSDK_OBJECT_SURF_SONIC:
#endif
        return 1;
    default:
        return 0;
    }
}

static int opening_playing(const S3kMemory *memory)
{
    if (!dcrsdk_edition_on(memory) || ram_word(memory, S3K_RAM_ZONE_ACT) != ANGEL_ISLAND_1)
        return 0;
    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE)
        if (opening_object(s3k_be32(RAM(memory, address)) & OBJECT_CODE))
            return 1;
    return 0;
}

static void hold_debug(S3kMemory *memory, int playing)
{
    uint8_t *flag = RAM(memory, S3K_RAM_DEBUG_MODE);
    if (playing && !debug_held) {
        saved_debug_mode = s3k_be16(flag);
        debug_held = 1;
    }
    if (debug_held)
        s3k_put16(flag, playing ? 0u : saved_debug_mode);
    if (!playing)
        debug_held = 0;
}

static S3kResult skip(S3kMemory *memory)
{
    *RAM(memory, S3K_RAM_LAST_STAR_POST) = FIRST_STAR_POST;
    s3k_put16(RAM(memory, S3K_RAM_SAVED_X), START_X);
    s3k_put16(RAM(memory, S3K_RAM_SAVED_Y), START_Y);
    TRY(s3k_save_level_data(memory));
    /* The view and events of the game's own save, so the scene stays on the
     * screen as it fades out. */
    s3k_put16(RAM(memory, S3K_RAM_SAVED_CAMERA_X_POS), START_VIEW_X);
    s3k_put16(RAM(memory, S3K_RAM_SAVED_CAMERA_Y_POS), START_VIEW_Y);
    s3k_put16(RAM(memory, S3K_RAM_SAVED_CAMERA_MAX_Y_POS), START_VIEW_Y);
    *RAM(memory, S3K_RAM_SAVED_DYNAMIC_RESIZE_ROUTINE) = START_EVENTS;
    s3k_put16(RAM(memory, S3K_RAM_SAVED_RING_COUNT), 0);
    s3k_put32(RAM(memory, S3K_RAM_SAVED_TIMER), 0);
    keep_music = last_music == S3K_MUSIC_AIZ1;
    *RAM(memory, S3K_RAM_CTRL_1_PRESSED) &= (uint8_t)~SKIP_BUTTONS;   /* no pause, no jump */
    s3k_put16(RAM(memory, S3K_RAM_RESTART_LEVEL), 1);
    return S3K_OK;
}

S3kResult dcrsdk_skip_opening(S3kMemory *memory)
{
    int playing = opening_playing(memory);
    hold_debug(memory, playing);
    if (!playing || !(*RAM(memory, S3K_RAM_CTRL_1_PRESSED) & SKIP_BUTTONS) ||
        !dcrsdk_feature(memory, DCRSDK_FEATURE_SKIP_INTROS) ||
        ram_word(memory, S3K_RAM_DEMO_MODE_FLAG) ||
        (ram_word(memory, S3K_RAM_PALETTE_FADE_TIMER) & FADE_STEPS_LEFT))
        return S3K_OK;
    return skip(memory);
}

void dcrsdk_note_music(uint8_t music)
{
    /* The monitors' ring and shield sounds are asked for as music */
    int sound = music >= S3K_SOUND_RING_RIGHT && music < FIRST_MUSIC_AFTER_SOUNDS;
    if (music != S3K_MUSIC_EXTRA_LIFE && !sound)   /* the 1-up hands back to the song before it */
        last_music = music;
}

uint8_t dcrsdk_last_music(void)
{
    return last_music;
}

int dcrsdk_skip_keeps_music(void)
{
    return keep_music;
}

void dcrsdk_skip_done(void)
{
    keep_music = 0;
}

/* TONGARA-EXTRAS: a reset clears the game's RAM but not these. A skip seen just before it (the
 * Dreamcast's reset buttons include the skip's) would otherwise keep the next new game's
 * level music from starting, and the song before the reset would play on. */
void dcrsdk_openings_reset(void)
{
    keep_music = 0;
    last_music = 0;
}

#else
typedef int dcrsdk_openings_unused;
#endif
