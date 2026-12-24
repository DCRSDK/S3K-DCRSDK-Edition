/* Tongara's DCRSDK Extras: Sonic's opening in Angel Island, with the Origins
 * touches.
 *
 * The original opening (s3k_aiz_plane_intro in aiz.c) still does the flying,
 * the view and the Knuckles meeting. This object runs it each frame and, with
 * EXPANDED INTROS on, adds the Origins timing and scroll speeds, the jump and
 * transformation sounds, sand puffs on the beach, Knuckles' fighting stance
 * and Tails walking in. INTRO SONIC picks Super or Hyper Sonic (with his
 * afterimage), or the surfboard opening (src/dcrsdk_intro_surfing.c).
 *
 * The original's routine (byte 5) says where it is: 6 on the wing, 8 jumping
 * off, $A falling behind, $C off screen, $E on Super Sonic, $16 Knuckles. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

#include <string.h>

#if DCRSDK_INTRO_SURFING
#define surfing_opening() dcrsdk_surfing_opening()
#else
#define surfing_opening() 0
#endif

enum {
    ROUTINE_START = 0x00,
    ROUTINE_WAIT_TO_LAUNCH = 0x02,
    ROUTINE_ON_WING = 0x06,
    ROUTINE_JUMPED = 0x08,
    ROUTINE_RUN_BEHIND = 0x0a,
    ROUTINE_OFF_SCREEN = 0x0c,
    ROUTINE_SUPER_FIRST = 0x0e,
    ROUTINE_SUPER_PAUSE = 0x10,
    ROUTINE_KNUCKLES_TRIGGER = 0x16
};

/* The opening object's own fields. */
enum {
    INTRO_TIMER = 0x2e,
    INTRO_FLAGS = 0x38,
    INTRO_TRANSFORM_TIMER = 0x3a,
    TRAIL_PARENT = 0x46
};
#define FLAG_TORNADO_LEAVES 0x04u

#define SUPER_FLAG_HYPER 0xffu
#define SONIC_PALETTE (S3K_RAM_NORMAL_PALETTE + 4u)
#define SONIC_PALETTE_BYTES 6u           /* the colours Super and Hyper Sonic change */

/* Origins timing against the original's, in frames. */
#define ORIGINS_WAIT_TO_LAUNCH 1u        /* the Tornado is coming in as the screen fades in */
#define ORIGINS_ON_WING_SOONER 11u
#define ORIGINS_TRANSFORM_LATER 17u
#define ORIGINS_PAUSE_LONGER 6u
#define ORIGINS_TORNADO_LEAVES_SOONER 25u

/* The Origins scroll, measured from its video, in 8.8 fixed point pixels a
 * frame by frame of the opening: 12 over the sea, 19.5 over the rocks from
 * frame 420, 16 on the beach from 498, slowing from 15.5 to 11.5 between 633
 * and 711. The original's own speed is also the bob's acceleration, so each
 * frame's scroll is corrected afterwards. The sea starts further along so
 * Knuckles' scene, at a set place, comes at the Origins time. */
#define ORIGINS_SEA_SPEED 0x0c00
#define ORIGINS_ROCKS_FROM 420u
#define ORIGINS_ROCKS_SPEED 0x1380
#define ORIGINS_BEACH_FROM 498u
#define ORIGINS_BEACH_SPEED 0x1000
#define ORIGINS_SLOWING_FROM 633u
#define ORIGINS_SLOWING_TO 711u
#define ORIGINS_SLOWING_START 0x0f80
#define ORIGINS_SLOWING_END 0x0b80
#define ORIGINS_SEA_HEAD_START 0x053eu
#define FOREGROUND_ON_SEA 0x8000u        /* while set, the scroll moves the sea */

/* Origins leaves a sand puff about every 70 pixels of beach: every 4 frames
 * at 16 pixels a frame. */
#define PUFF_EVERY_FRAMES 4u

/* The game's Hyper Sonic palette cycle: a 6 byte step every 5 frames. */
#define HYPER_PALETTE_DELAY 4u
#define HYPER_PALETTE_END 0x48u

/* ---- Hyper Sonic's afterimage -----------------------------------------
 * As Obj_HyperSonicKnux_Trail draws it in play: his current frame where he
 * was 3 frames ago on even frames and 5 on odd ones. The opening's Sonic sits
 * on the screen while the scenery moves, so positions are kept against the
 * ground: screen x plus how far the scenery has moved. */
#define HISTORY_LENGTH 8u

static struct {
    uint16_t x[HISTORY_LENGTH], y[HISTORY_LENGTH];
    unsigned next, clock;
    uint16_t scrolled, view_x, foreground_x;
} trail;

static void remember_position(const S3kMemory *memory, const uint8_t *sonic)
{
    trail.scrolled = (uint16_t)(trail.scrolled +
                                dcrsdk_scenery_moved(memory, &trail.view_x, &trail.foreground_x));
    trail.x[trail.next] = (uint16_t)(s3k_be16(sonic + OBJECT_X) + trail.scrolled);
    trail.y[trail.next] = s3k_be16(sonic + OBJECT_Y);
    trail.next = (trail.next + 1u) % HISTORY_LENGTH;
}

static S3kResult spawn_trail(S3kMemory *memory, uint32_t sonic_address)
{
    uint32_t address;
    uint16_t counter;
    int found;
    TRY(s3k_allocate_object(memory, &address, &counter, &found));
    if (!found)
        return S3K_OK;
    s3k_put32(RAM(memory, address), DCRSDK_OBJECT_HYPER_TRAIL);
    s3k_put16(RAM(memory, address) + TRAIL_PARENT, (uint16_t)sonic_address);
    const uint8_t *sonic = RAM(memory, sonic_address);
    memset(&trail, 0, sizeof trail);
    dcrsdk_scenery_moved(memory, &trail.view_x, &trail.foreground_x);
    for (unsigned i = 0; i < HISTORY_LENGTH; i++) {
        trail.x[i] = s3k_be16(sonic + OBJECT_X);
        trail.y[i] = s3k_be16(sonic + OBJECT_Y);
    }
    return S3K_OK;
}

S3kResult dcrsdk_hyper_trail(S3kMemory *memory, uint32_t address)
{
    uint8_t *copy = RAM(memory, address);
    const uint8_t *sonic = RAM(memory, s3k_be16(copy + TRAIL_PARENT));
    if (s3k_be32(sonic) != DCRSDK_OBJECT_SONIC_INTRO || *RAM(memory, S3K_RAM_SUPER_FLAG) != SUPER_FLAG_HYPER)
        return s3k_delete_sprite(memory, address);
    unsigned frames_back = (trail.clock++ & 1u) ? 5u : 3u;
    unsigned slot = (trail.next + HISTORY_LENGTH - frames_back) % HISTORY_LENGTH;
    s3k_put16(copy + OBJECT_X, (uint16_t)(trail.x[slot] - trail.scrolled));
    s3k_put16(copy + OBJECT_Y, trail.y[slot]);
    memcpy(copy + OBJECT_PRIORITY, sonic + OBJECT_PRIORITY, 8u);   /* priority, art tile, mappings */
    copy[OBJECT_RENDER] = sonic[OBJECT_RENDER];
    copy[OBJECT_FRAME] = sonic[OBJECT_FRAME];
    return s3k_draw_sprite(memory, address);
}

/* ---- Knuckles' scene: his fighting stance, and Tails walking in --------
 * The cutscene Knuckles (s3k_cutscene_knuckles_aiz1) stands still for 128
 * frames (his routine 6) before he runs at Sonic. Here he shows his Hidden
 * Palace stance instead, frames $D8-$DB of his normal mappings, 5 frames
 * each, loading their art as the Hidden Palace cutscene does. Those face
 * right and his cutscene art faces left, so they are drawn flipped; the flip
 * is undone before the original runs, as it flips him itself for his run.
 *
 * In Sonic & Tails, the level parks Tails' AI on routine 2, which flies him
 * down once Sonic has control. In Origins he walks in from the left as
 * Knuckles turns back from his dash, so his AI is held on routine 10 (idle)
 * until Knuckles moves, then he is walked in at the Origins pace and handed
 * to the follow AI a little behind Sonic, as routine 4 would leave him. */
#define KNUCKLES_ROUTINE_WAIT 0x06u
#define KNUCKLES_ROUTINE_RUN 0x08u
#define KNUCKLES_ROUTINE_DEPART 0x0cu
#define KNUCKLES_MAPPINGS 0x14a8d6u      /* Map_Knuckles */
#define STANCE_FIRST_FRAME 0xd8u
#define STANCE_FRAME_COUNT 4u
#define STANCE_FRAME_LENGTH 5u
#define RENDER_ON_SCREEN 0x80u
#define ORIGINS_TITLE_CARD_LATER 8u      /* after Knuckles has run off the screen */

#define PLAYER_MODE_SONIC_AND_TAILS 0u
#define TAILS_AI_CATCH_UP 2u
#define TAILS_AI_FLY_IN 4u
#define TAILS_AI_FOLLOW 6u
#define TAILS_AI_PARKED 10u
#define TAILS_START_LEFT_OF_SCREEN 0x58u
#define TAILS_WALK_SPEED 0x01c0u         /* 8.8 fixed point pixels a frame */
#define TAILS_STOP_BEHIND_SONIC 0x18u
#define TAILS_BELOW_SONIC 4u             /* his centre: 15 pixels above his feet to Sonic's 19 */
#define TAILS_PRIORITY 0x100u
#define ANIMATION_WALK 0u
#define CONTROL_MOVED_HERE 0x81u
#define ART_HIGH_PRIORITY 0x8000u

static struct {
    int taken_over;
    uint32_t cutscene_mappings;
    unsigned stance_clock;
    int stance_flipped;
    int tails_walked_in, tails_walking;
    unsigned tails_walk_fraction;
    unsigned title_card_wait;
} scene;

static int sonic_and_tails(const S3kMemory *memory)
{
    return ram_word(memory, S3K_RAM_PLAYER_MODE) == PLAYER_MODE_SONIC_AND_TAILS;
}

static void park_tails(S3kMemory *memory)
{
    if (sonic_and_tails(memory) && !scene.tails_walked_in &&
        ram_word(memory, S3K_RAM_TAILS_CPU_ROUTINE) == TAILS_AI_CATCH_UP)
        s3k_put16(RAM(memory, S3K_RAM_TAILS_CPU_ROUTINE), TAILS_AI_PARKED);
}

static void start_tails_walk(S3kMemory *memory)
{
    uint16_t routine = ram_word(memory, S3K_RAM_TAILS_CPU_ROUTINE);
    if (!sonic_and_tails(memory) || scene.tails_walked_in ||
        (routine != TAILS_AI_CATCH_UP && routine != TAILS_AI_PARKED))
        return;
    uint8_t *tails = RAM(memory, S3K_RAM_PLAYER_2);
    const uint8_t *sonic = RAM(memory, S3K_RAM_PLAYER_1);
    s3k_put16(tails + OBJECT_X, (uint16_t)(ram_word(memory, S3K_RAM_CAMERA_X) - TAILS_START_LEFT_OF_SCREEN));
    s3k_put16(tails + OBJECT_Y, (uint16_t)(s3k_be16(sonic + OBJECT_Y) + TAILS_BELOW_SONIC));
    s3k_put16(tails + OBJECT_X_SPEED, TAILS_WALK_SPEED);
    s3k_put16(tails + OBJECT_Y_SPEED, 0);
    s3k_put16(tails + OBJECT_GROUND_SPEED, TAILS_WALK_SPEED);   /* for the walking animation */
    tails[OBJECT_ANIMATION] = ANIMATION_WALK;
    tails[PLAYER_ANGLE] = 0;
    tails[OBJECT_STATUS] = 0;            /* on the ground, facing right */
    tails[PLAYER_CONTROL] = CONTROL_MOVED_HERE;
    s3k_put16(tails + OBJECT_PRIORITY, TAILS_PRIORITY);
    s3k_put16(tails + OBJECT_ART_TILE, (uint16_t)(s3k_be16(tails + OBJECT_ART_TILE) | ART_HIGH_PRIORITY));
    s3k_put16(RAM(memory, S3K_RAM_TAILS_CPU_FLIGHT), 0);
    s3k_put16(RAM(memory, S3K_RAM_TAILS_CPU_ROUTINE), TAILS_AI_PARKED);
    scene.tails_walked_in = scene.tails_walking = 1;
    scene.tails_walk_fraction = 0;
}

static void walk_tails(S3kMemory *memory, int knuckles_leaving)
{
    if (!scene.tails_walking)
        return;
    uint8_t *tails = RAM(memory, S3K_RAM_PLAYER_2);
    scene.tails_walk_fraction += TAILS_WALK_SPEED;
    uint16_t x = (uint16_t)(s3k_be16(tails + OBJECT_X) + (scene.tails_walk_fraction >> 8));
    scene.tails_walk_fraction &= 255u;
    s3k_put16(tails + OBJECT_X, x);
    uint16_t stop_x = (uint16_t)(ram_word(memory, S3K_RAM_PLAYER_1 + OBJECT_X) - TAILS_STOP_BEHIND_SONIC);
    if (x < stop_x && !knuckles_leaving)
        return;
    scene.tails_walking = 0;
    s3k_put16(tails + OBJECT_X_SPEED, 0);
    s3k_put16(tails + OBJECT_GROUND_SPEED, 0);
    tails[PLAYER_CONTROL] = 0;
    s3k_put16(RAM(memory, S3K_RAM_TAILS_CPU_ROUTINE), TAILS_AI_FOLLOW);
}

/* In the surfboard opening Tails flies down from the top, as in the original;
 * here he faces right all the way, as he lands. */
static void face_tails_right_flying_in(S3kMemory *memory)
{
    if (!sonic_and_tails(memory) || ram_word(memory, S3K_RAM_TAILS_CPU_ROUTINE) != TAILS_AI_FLY_IN)
        return;
    uint8_t *tails = RAM(memory, S3K_RAM_PLAYER_2);
    tails[OBJECT_STATUS] &= (uint8_t)~STATUS_FACING_LEFT;
    tails[OBJECT_RENDER] &= (uint8_t)~RENDER_FLIP_X;
}

/* Gives the cutscene Knuckles the extras' code, once the original has
 * started him. Also used by the surfboard opening. */
void dcrsdk_take_over_knuckles(S3kMemory *memory)
{
    if (scene.taken_over)
        return;
    uint32_t address = dcrsdk_find_object(memory, S3K_ROM_CUTSCENE_KNUCKLES_AIZ1);
    if (!address)
        return;
    memset(&scene, 0, sizeof scene);
    scene.taken_over = 1;
    scene.cutscene_mappings = s3k_be32(RAM(memory, address) + OBJECT_MAPPINGS);
    s3k_put32(RAM(memory, address), DCRSDK_OBJECT_KNUCKLES_INTRO);
}

static S3kResult show_stance(S3kMemory *memory, uint32_t address)
{
    uint8_t *knuckles = RAM(memory, address);
    if (scene.stance_flipped) {
        knuckles[OBJECT_RENDER] ^= RENDER_FLIP_X;
        scene.stance_flipped = 0;
    }
    TRY(s3k_cutscene_knuckles_aiz1_run(memory, address, KNUCKLES_ROUTINE_WAIT));   /* the original's wait */
    if (knuckles[OBJECT_ROUTINE] == KNUCKLES_ROUTINE_WAIT) {
        knuckles[OBJECT_RENDER] ^= RENDER_FLIP_X;
        scene.stance_flipped = 1;
        s3k_put32(knuckles + OBJECT_MAPPINGS, KNUCKLES_MAPPINGS);
        knuckles[OBJECT_FRAME] = (uint8_t)(STANCE_FIRST_FRAME +
                                           (scene.stance_clock++ / STANCE_FRAME_LENGTH) % STANCE_FRAME_COUNT);
        TRY(s3k_cutscene_knuckles_load_plc(memory, address));
    } else {
        uint32_t table = S3K_ROM_CUTSCENE_KNUCKLES_DPLC_DESCRIPTOR;   /* back to his cutscene art */
        s3k_put32(knuckles + OBJECT_MAPPINGS, scene.cutscene_mappings);
        TRY(s3k_perform_dplc(memory, address, &table));
    }
    return s3k_draw_sprite(memory, address);
}

S3kResult dcrsdk_knuckles_in_sonic_intro(S3kMemory *memory, uint32_t address)
{
    const uint8_t *knuckles = RAM(memory, address);
    uint8_t routine = knuckles[OBJECT_ROUTINE];
    if (surfing_opening()) {
        face_tails_right_flying_in(memory);
    } else {
        if (routine > KNUCKLES_ROUTINE_RUN ||
            (routine == KNUCKLES_ROUTINE_RUN && s3k_be16(knuckles + OBJECT_X_SPEED)))
            start_tails_walk(memory);
        else
            park_tails(memory);
        walk_tails(memory, routine >= KNUCKLES_ROUTINE_DEPART);
    }
    if (routine == KNUCKLES_ROUTINE_DEPART && !(knuckles[OBJECT_RENDER] & RENDER_ON_SCREEN) &&
        scene.title_card_wait < ORIGINS_TITLE_CARD_LATER) {
        scene.title_card_wait++;
        return S3K_OK;
    }
    if (routine != KNUCKLES_ROUTINE_WAIT)
        return s3k_cutscene_knuckles_aiz1(memory, address);
    return show_stance(memory, address);
}

/* ---- Sonic's opening ---------------------------------------------------- */

static struct {
    int hyper;
    unsigned hyper_timer, hyper_frame;
    unsigned puff_clock;
    int scroll_correction;               /* 256ths of a pixel not yet applied */
    unsigned frame;
} opening;

int dcrsdk_extended_intros(const S3kMemory *memory)
{
    return dcrsdk_feature(memory, DCRSDK_FEATURE_EXTENDED_INTROS);
}

int dcrsdk_sonic_intro_wanted(const S3kMemory *memory)
{
    if (dcrsdk_prototype_demo)           /* TONGARA-EXTRAS: DEMOS: S3 1103, its own opening and no buttons */
        return 1;
    /* The title screen's demo keeps the original opening: its recorded
     * buttons start where that opening ends. */
    if (!dcrsdk_edition_on(memory) || ram_word(memory, S3K_RAM_DEMO_MODE_FLAG))
        return 0;
    return dcrsdk_extended_intros(memory) ||
           dcrsdk_option_get(DCRSDK_FEATURE_INTRO_SONIC) != DCRSDK_INTRO_SONIC_SUPER;
}

static int hyper_chosen(const S3kMemory *memory)
{
    switch (dcrsdk_option_get(DCRSDK_FEATURE_INTRO_SONIC)) {
    case DCRSDK_INTRO_SONIC_HYPER:   return 1;
    case DCRSDK_INTRO_SONIC_ORIGINS: return *RAM(memory, S3K_RAM_SUPER_EMERALDS) >= 7u;
    default:                         return 0;
    }
}

/* The original writes Super colours on its own timer, so the Hyper colours
 * are written every frame to stay on top. */
static S3kResult show_hyper_palette(S3kMemory *memory)
{
    if (opening.hyper_timer == 0) {
        opening.hyper_timer = HYPER_PALETTE_DELAY;
        opening.hyper_frame += SONIC_PALETTE_BYTES;
        if (opening.hyper_frame >= HYPER_PALETTE_END)
            opening.hyper_frame = 0;
    } else {
        opening.hyper_timer--;
    }
    const uint8_t *colours;
    TRY(s3k_rom_slice(&memory->rom, S3K_ROM_PAL_HYPER_SONIC + opening.hyper_frame, SONIC_PALETTE_BYTES, &colours));
    memcpy(RAM(memory, SONIC_PALETTE), colours, SONIC_PALETTE_BYTES);
    return S3K_OK;
}

static S3kResult kick_up_sand(S3kMemory *memory, const uint8_t *sonic)
{
    uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
    if (view_x < DCRSDK_BEACH_VIEW_START || view_x >= DCRSDK_BEACH_VIEW_END ||
        opening.puff_clock++ % PUFF_EVERY_FRAMES)
        return S3K_OK;
    return dcrsdk_sand_puff_spawn(memory, (uint16_t)(s3k_be16(sonic + OBJECT_X) - DCRSDK_PUFF_BEHIND),
                                  (uint16_t)(s3k_be16(sonic + OBJECT_Y) + DCRSDK_PUFF_BELOW));
}

static int origins_scroll_speed(unsigned frame)
{
    if (frame < ORIGINS_ROCKS_FROM)
        return ORIGINS_SEA_SPEED;
    if (frame < ORIGINS_BEACH_FROM)
        return ORIGINS_ROCKS_SPEED;
    if (frame < ORIGINS_SLOWING_FROM)
        return ORIGINS_BEACH_SPEED;
    if (frame >= ORIGINS_SLOWING_TO)
        return ORIGINS_SLOWING_END;
    return ORIGINS_SLOWING_START + (ORIGINS_SLOWING_END - ORIGINS_SLOWING_START) *
           (int)(frame - ORIGINS_SLOWING_FROM) / (int)(ORIGINS_SLOWING_TO - ORIGINS_SLOWING_FROM);
}

/* Corrects the scroll the original just made. The fly-in keeps its own. */
static void match_origins_scroll(S3kMemory *memory, uint8_t routine, uint32_t target, uint16_t from)
{
    opening.frame++;
    int moved = s3k_signed16((uint16_t)(ram_word(memory, target) - from));
    if (routine < ROUTINE_ON_WING || !moved)
        return;                          /* not moving yet, or stopped for the punch */
    opening.scroll_correction += origins_scroll_speed(opening.frame) - moved * 256;
    int whole = opening.scroll_correction / 256;
    opening.scroll_correction -= whole * 256;
    s3k_put16(RAM(memory, target), (uint16_t)(ram_word(memory, target) + whole));
}

static void add_to_word(uint8_t *word, int amount)
{
    s3k_put16(word, (uint16_t)(s3k_be16(word) + amount));
}

static void match_origins_timing(S3kMemory *memory, uint8_t *object, uint8_t before, uint8_t after,
                                 uint32_t scroll_target, uint16_t scroll_from)
{
    if (before == ROUTINE_START && after == ROUTINE_WAIT_TO_LAUNCH) {
        s3k_put16(object + INTRO_TIMER, ORIGINS_WAIT_TO_LAUNCH);
        add_to_word(RAM(memory, S3K_RAM_AIZ_FG_1), ORIGINS_SEA_HEAD_START);
        memset(&opening, 0, sizeof opening);
        return;
    }
    match_origins_scroll(memory, before, scroll_target, scroll_from);
    if (before != ROUTINE_ON_WING && after == ROUTINE_ON_WING)
        add_to_word(object + INTRO_TIMER, -(int)ORIGINS_ON_WING_SOONER);
    if (before != ROUTINE_OFF_SCREEN && after == ROUTINE_OFF_SCREEN)
        add_to_word(object + INTRO_TRANSFORM_TIMER, ORIGINS_TRANSFORM_LATER);
    if (before != ROUTINE_SUPER_PAUSE && after == ROUTINE_SUPER_PAUSE)
        add_to_word(object + INTRO_TRANSFORM_TIMER, ORIGINS_PAUSE_LONGER);
    if (after == ROUTINE_SUPER_PAUSE && s3k_be16(object + INTRO_TRANSFORM_TIMER) <= ORIGINS_TORNADO_LEAVES_SOONER)
        object[INTRO_FLAGS] |= FLAG_TORNADO_LEAVES;
}

static S3kResult start_transformation(S3kMemory *memory, uint32_t address, int extended,
                                      S3kZ80Bus bus, void *user)
{
    opening.hyper = hyper_chosen(memory);
    opening.hyper_timer = 0;
    opening.hyper_frame = HYPER_PALETTE_END - SONIC_PALETTE_BYTES;
    if (opening.hyper)
        TRY(spawn_trail(memory, address));
    return extended ? s3k_play_sfx(memory, S3K_SOUND_SUPER_TRANSFORM, bus, user) : S3K_OK;
}

#if DCRSDK_INTRO_SURFING
/* The surfboard opening shares this one until Sonic is off the left of the
 * screen. From there this still scrolls the view and sends the Tornado off,
 * but Sonic stays himself: nothing is drawn, no afterimages are left and his
 * colours are put back each frame. Where Super Sonic would fly back in, he
 * surfs in, the view moves at the board's speed, and the surfboard opening
 * takes over and removes this object at the beach. */
#define SURF_SCROLL 8u                   /* pixels a frame */
#define SURF_SEA_SHORTER 0x0206u         /* 344 frames on the board, as in the prototype */
#define AFTERIMAGE_WAIT_HELD 0x7fffu
static uint8_t sonic_colours[SONIC_PALETTE_BYTES];

static S3kResult stay_normal_sonic(S3kMemory *memory, uint8_t *object, uint32_t address,
                                   uint8_t before, uint8_t after)
{
    if (before == ROUTINE_RUN_BEHIND && after == ROUTINE_OFF_SCREEN)
        memcpy(sonic_colours, RAM(memory, SONIC_PALETTE), SONIC_PALETTE_BYTES);
    if (after < ROUTINE_OFF_SCREEN)
        return S3K_OK;
    object[OBJECT_FRAME] = 0;            /* nothing drawn */
    s3k_put16(object + INTRO_TIMER, AFTERIMAGE_WAIT_HELD);
    *RAM(memory, S3K_RAM_SUPER_FLAG) = 0;
    memcpy(RAM(memory, SONIC_PALETTE), sonic_colours, SONIC_PALETTE_BYTES);
    if (before == ROUTINE_OFF_SCREEN && after == ROUTINE_SUPER_FIRST)
        return dcrsdk_surf_return(memory, address);
    return S3K_OK;
}

static S3kResult surf_frame(S3kMemory *memory, uint8_t *object, uint32_t address,
                            uint32_t scroll_target, uint16_t scroll_from)
{
    uint8_t before = object[OBJECT_ROUTINE];
    int at_trigger = before == ROUTINE_KNUCKLES_TRIGGER;   /* waits there for the surfboard */
    if (!at_trigger)
        TRY(s3k_aiz_plane_intro(memory, address));
    s3k_put16(RAM(memory, scroll_target), (uint16_t)(scroll_from + SURF_SCROLL));
    return at_trigger ? S3K_OK : stay_normal_sonic(memory, object, address, before, object[OBJECT_ROUTINE]);
}
#endif

S3kResult dcrsdk_sonic_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    uint8_t *object = RAM(memory, address);
    uint8_t before = object[OBJECT_ROUTINE];
    int extended = dcrsdk_extended_intros(memory);
    uint32_t scroll_target = (ram_word(memory, S3K_RAM_AIZ_FG_1) & FOREGROUND_ON_SEA) ?
                             S3K_RAM_AIZ_FG_1 : S3K_RAM_PLAYER_1 + OBJECT_X;
    uint16_t scroll_from = ram_word(memory, scroll_target);
    if (before == ROUTINE_START)
        scene.taken_over = 0;

#if DCRSDK_INTRO_SURFING
    if (surfing_opening() && before >= ROUTINE_SUPER_FIRST)
        return surf_frame(memory, object, address, scroll_target, scroll_from);
#endif
    TRY(s3k_aiz_plane_intro(memory, address));
    uint8_t after = object[OBJECT_ROUTINE];

    if (extended) {
        match_origins_timing(memory, object, before, after, scroll_target, scroll_from);
#if DCRSDK_INTRO_SURFING
        if (before == ROUTINE_START && after == ROUTINE_WAIT_TO_LAUNCH && surfing_opening())
            add_to_word(RAM(memory, S3K_RAM_AIZ_FG_1), SURF_SEA_SHORTER);
#endif
        if (before == ROUTINE_ON_WING && after == ROUTINE_JUMPED)
            TRY(s3k_play_sfx(memory, S3K_SOUND_JUMP, bus, user));
    }
#if DCRSDK_INTRO_SURFING
    if (surfing_opening())
        return stay_normal_sonic(memory, object, address, before, after);
#endif
    if (before == ROUTINE_RUN_BEHIND && after == ROUTINE_OFF_SCREEN)
        TRY(start_transformation(memory, address, extended, bus, user));

    /* The original sets the Super flag from when he flies back in until the
     * hit. Hyper Sonic is Hyper from the off-screen wait until the hit. */
    int still_super = after == ROUTINE_OFF_SCREEN || *RAM(memory, S3K_RAM_SUPER_FLAG);
    if (opening.hyper && after >= ROUTINE_OFF_SCREEN && still_super) {
        *RAM(memory, S3K_RAM_SUPER_FLAG) = SUPER_FLAG_HYPER;
        TRY(show_hyper_palette(memory));
        remember_position(memory, object);
    }
    if (extended && after >= ROUTINE_SUPER_FIRST && still_super)
        TRY(kick_up_sand(memory, object));
    if (extended && after >= ROUTINE_KNUCKLES_TRIGGER)
        dcrsdk_take_over_knuckles(memory);
    return S3K_OK;
}

#else
typedef int dcrsdk_intro_sonic_unused;
#endif
