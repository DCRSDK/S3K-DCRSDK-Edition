/* Tongara's DCRSDK Extras: Tails' opening in Angel Island, after the Origins
 * one.
 *
 * Tails alone has no opening in the original: Angel Island starts after the
 * beach. With EXPANDED INTROS on he gets Sonic's opening layout (through
 * dcrsdk_intro_player_mode) and this object, which flies the Tornado in over
 * the sea, lands it on the beach and brakes into the jungle, where Tails
 * jumps out and runs on into the level as the title card comes up.
 *
 * The Tornado and its parts are the original opening's objects, which follow
 * their parent; this object is that parent, an invisible point where Sonic
 * would stand. Its position is on the screen (with the 128 pixel sprite
 * offset), and s3k_aiz_intro_advance moves the view by its scroll speed. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

#include <string.h>

/* The anchor's own fields. */
enum {
    ANCHOR_TIMER = 0x2e,
    ANCHOR_SCROLL_SPEED = 0x40,          /* also the bob's acceleration */
    ANCHOR_CHILD_PARENT = 0x46           /* in its children: this object */
};
#define X_SUBPIXEL 0x12
#define Y_SUBPIXEL 0x16

enum { STEP_START, STEP_WAIT_TO_LAUNCH, STEP_FLY_IN, STEP_OVER_THE_SEA, STEP_DESCEND, STEP_TAXI, STEP_TAILS_RUNS };

#define PLAYER_MODE_TAILS 2u
#define SPRITE_OFFSET 128u
#define VIEW_X_NEGATIVE 0x8000u          /* the view is still left of the level over the sea */

/* The flight, after Sonic's (s3k_aiz_plane_intro_init on). Origins flies
 * Tails' Tornado 48 pixels further left over the sea; it drifts back right by
 * as much as it comes down and lands. The sea starts further along than in
 * Sonic's opening, so the beach comes at the Origins time. */
#define SONIC_START_X 0x60u
#define FURTHER_LEFT 48u
#define START_X (SONIC_START_X - FURTHER_LEFT)
#define START_Y 0x30u
#define SONIC_SEA_START 0xe918u
#define TAILS_SEA_AHEAD 0x0e64u
#define WAIT_BEFORE_LAUNCH 1u
#define LAUNCH_X_SPEED 0x300u
#define LAUNCH_Y_SPEED 0x600u
#define FLY_IN_BRAKING 0x18u
#define HIDDEN_PLAYER_CONTROL 0x53u

/* The view's speed, from the Origins video, 8.8 fixed point pixels a frame:
 * 8 as the Tornado flies in, 12 over the sea. On the sand it brakes steadily;
 * Tails jumps out while it still rolls, and it rolls on behind him. */
#define FLY_IN_SCROLL 0x0800u
#define SEA_SCROLL 0x0c00u
#define BRAKING 14u
#define JUMP_OUT_SPEED 0x029cu

/* The beach and the jungle, by the view's x. The Tornado lands lower on the
 * sand than it stands in the jungle, and climbs behind the beach bushes. */
#define DESCEND_FROM_VIEW 0x03d8u
#define DESCEND_FRAMES 54u
#define DRIFT_SPEED ((FURTHER_LEFT << 8) / 84u)   /* 8.8 fixed point, over 84 frames */
#define BRAKE_FROM_VIEW 0x09c0u
#define SAND_FROM_VIEW 0x0a00u
#define SAND_TO_VIEW 0x0c80u
#define BEACH_Y 0x118u
#define JUNGLE_Y 0x0f8u
#define CLIMB_FROM_VIEW 0x0b60u
#define CLIMB_TO_VIEW 0x0df0u
#define PUFF_EVERY_FRAMES 4u
#define WHEELS_BEHIND 16u                /* the main wheels, from the anchor */
#define WHEELS_BELOW 0x4cu

/* Tails jumping out and running to his start. The jungle in this layout is
 * scenery he would fall through, so he is steered with his object control at
 * $81 (drawn and animated, moved here): out of the cockpit, off the top of
 * the screen, down behind the leaves level with the real ground, along it,
 * and back to his own physics still running, a little past his usual start,
 * as the title card comes up 6 frames before. */
#define COCKPIT_X (-34)                  /* from the anchor */
#define COCKPIT_Y 24
#define STEERED_CONTROL 0x81u
#define TAILS_JUMP_SPEED (-0x680)
#define TAILS_RUN_SPEED 0x0600u
#define TAILS_RELEASE_X 0x13d0u          /* his usual start is $13A0 */
#define TITLE_CARD_X (TAILS_RELEASE_X - 6u * (TAILS_RUN_SPEED >> 8))
#define REAL_GROUND_X 0x1290u
#define REAL_GROUND_Y 0x041fu            /* his centre, standing on it */
#define FLOOR_REACH 16
#define ANIMATION_RUN 1u
#define ANIMATION_ROLL 2u
#define STATUS_ROLLING 0x04u
/* His lives icon and name, picked as level.c picks them for Tails alone; the
 * opening loaded Sonic's. */
#define PLC_TAILS_FLAG_SET 7u
#define PLC_TAILS_FLAG_CLEAR 82u
#define GRAPHICS_FLAG_BIT_7 0x80u

static struct {
    uint32_t anchor;                     /* this object, while the opening plays */
    int playing;                         /* until the title card */
    unsigned scroll_speed, scroll_fraction;
    uint16_t landed_x, last_view_x;
    uint16_t saved_view_min_x, saved_view_min_y;
    int tails_on_ground, tails_released, cockpit_empty;
} tails;

int dcrsdk_tails_intro_wanted(const S3kMemory *memory)
{
    return dcrsdk_extended_intros(memory) && ram_word(memory, S3K_RAM_PLAYER_MODE) == PLAYER_MODE_TAILS &&
           ram_word(memory, S3K_RAM_CURRENT_ZONE) == 0u && !*RAM(memory, S3K_RAM_LAST_STAR_POST) &&
           !ram_word(memory, S3K_RAM_COMPETITION) && !ram_word(memory, S3K_RAM_DEMO_MODE_FLAG);
}

uint16_t dcrsdk_intro_player_mode(const S3kMemory *memory)
{
    return dcrsdk_tails_intro_wanted(memory) ? 0u : ram_word(memory, S3K_RAM_PLAYER_MODE);
}

int dcrsdk_tails_intro_playing(void)
{
    return tails.playing;
}

/* Deletes every object whose parent is this one, and their children. */
static S3kResult delete_children(S3kMemory *memory, uint32_t parent)
{
    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE) {
        const uint8_t *object = RAM(memory, address);
        if (!s3k_be32(object) || s3k_be16(object + ANCHOR_CHILD_PARENT) != (uint16_t)parent)
            continue;
        TRY(delete_children(memory, address));
        TRY(s3k_delete_sprite(memory, address));
    }
    return S3K_OK;
}

static unsigned whole_pixels(unsigned speed, unsigned *fraction)
{
    *fraction += speed;
    unsigned pixels = *fraction >> 8;
    *fraction &= 255u;
    return pixels;
}

static void brake(void)
{
    tails.scroll_speed = tails.scroll_speed > BRAKING ? tails.scroll_speed - BRAKING : 0;
}

/* Moves by the anchor's speeds from whole pixels, as the drift and descent do. */
static void start_moving(uint8_t *object, uint16_t x_speed, uint16_t y_speed)
{
    s3k_put16(object + OBJECT_X_SPEED, x_speed);
    s3k_put16(object + OBJECT_Y_SPEED, y_speed);
    s3k_put16(object + X_SUBPIXEL, 0);
    s3k_put16(object + Y_SUBPIXEL, 0);
}

/* The Tornado drifts right as it lands, until it has made up FURTHER_LEFT. */
static void drift(uint8_t *anchor)
{
    s3k_move_sprite2((S3kObject *)anchor);
    if (s3k_be16(anchor + OBJECT_X) > tails.landed_x)
        s3k_put16(anchor + OBJECT_X, tails.landed_x);
}

static uint16_t ground_height(uint16_t view_x)
{
    if (view_x <= CLIMB_FROM_VIEW)
        return BEACH_Y;
    if (view_x >= CLIMB_TO_VIEW)
        return JUNGLE_Y;
    return (uint16_t)(BEACH_Y - (BEACH_Y - JUNGLE_Y) * (unsigned)(view_x - CLIMB_FROM_VIEW) /
                                (CLIMB_TO_VIEW - CLIMB_FROM_VIEW));
}

/* s3k_aiz_intro_advance takes the view's speed from the anchor, where it is
 * also the bob's acceleration, so it is put there only for the call. */
static S3kResult advance_view(S3kMemory *memory, uint32_t address)
{
    uint8_t *anchor = RAM(memory, address);
    uint16_t bob = s3k_be16(anchor + ANCHOR_SCROLL_SPEED);
    s3k_put16(anchor + ANCHOR_SCROLL_SPEED, (uint16_t)whole_pixels(tails.scroll_speed, &tails.scroll_fraction));
    TRY(s3k_aiz_intro_advance(memory, address));
    s3k_put16(anchor + ANCHOR_SCROLL_SPEED, bob);
    return S3K_OK;
}

/* Tails appears in the cockpit and jumps out to the right. The view follows
 * him from here, kept from scrolling back left or rising with the jump. */
static S3kResult tails_jumps_out(S3kMemory *memory, const uint8_t *anchor, S3kZ80Bus bus, void *user)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
    uint16_t view_y = ram_word(memory, S3K_RAM_CAMERA_Y);
    s3k_put16(player + OBJECT_X, (uint16_t)(view_x + s3k_be16(anchor + OBJECT_X) + COCKPIT_X - SPRITE_OFFSET));
    s3k_put16(player + OBJECT_Y, (uint16_t)(view_y + s3k_be16(anchor + OBJECT_Y) + COCKPIT_Y - SPRITE_OFFSET));
    start_moving(player, TAILS_RUN_SPEED, (uint16_t)TAILS_JUMP_SPEED);
    s3k_put16(player + OBJECT_GROUND_SPEED, TAILS_RUN_SPEED);
    player[PLAYER_ANGLE] = 0;
    player[OBJECT_ANIMATION] = ANIMATION_ROLL;
    player[OBJECT_STATUS] = STATUS_IN_AIR | STATUS_ROLLING;
    player[PLAYER_CONTROL] = STEERED_CONTROL;
    *RAM(memory, S3K_RAM_CTRL_1_LOCKED) = 0xff;
    tails.saved_view_min_x = ram_word(memory, S3K_RAM_CAMERA_MIN_X);
    tails.saved_view_min_y = ram_word(memory, S3K_RAM_CAMERA_MIN_Y);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_MIN_X), view_x);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_MIN_Y), view_y);
    tails.cockpit_empty = 1;
    TRY(s3k_play_sfx(memory, S3K_SOUND_JUMP, bus, user));
    return s3k_load_plc(memory, (*RAM(memory, S3K_RAM_GRAPHICS_FLAGS) & GRAPHICS_FLAG_BIT_7) ?
                                PLC_TAILS_FLAG_SET : PLC_TAILS_FLAG_CLEAR, 0);
}

/* One frame of his jump and run, until he is back on his own physics. */
static S3kResult steer_tails(S3kMemory *memory)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    if (!tails.tails_on_ground) {
        s3k_move_sprite((S3kObject *)player);   /* the game's gravity */
        s3k_put16(player + OBJECT_GROUND_SPEED, TAILS_RUN_SPEED);
        player[PLAYER_ANGLE] = 0;
        if (s3k_signed16(s3k_be16(player + OBJECT_Y_SPEED)) > 0 && s3k_be16(player + OBJECT_Y) >= REAL_GROUND_Y) {
            s3k_put16(player + OBJECT_Y, REAL_GROUND_Y);
            s3k_put16(player + OBJECT_Y_SPEED, 0);
            player[OBJECT_ANIMATION] = ANIMATION_RUN;
            player[OBJECT_STATUS] = 0;
            tails.tails_on_ground = 1;
        }
        return S3K_OK;
    }
    s3k_move_sprite2((S3kObject *)player);
    if (s3k_be16(player + OBJECT_X) >= REAL_GROUND_X) {
        int16_t distance;
        uint8_t angle;
        TRY(s3k_object_floor_distance(memory, S3K_RAM_PLAYER_1, 0, 0, &distance, &angle));
        if (distance > -FLOOR_REACH && distance < FLOOR_REACH)
            s3k_put16(player + OBJECT_Y, (uint16_t)(s3k_be16(player + OBJECT_Y) + distance));
    }
    if (s3k_be16(player + OBJECT_X) >= TAILS_RELEASE_X) {
        player[PLAYER_CONTROL] = 0;
        tails.tails_released = 1;
    }
    return S3K_OK;
}

static S3kResult start_play(S3kMemory *memory)
{
    tails.playing = 0;
    *RAM(memory, S3K_RAM_CTRL_1_LOCKED) = 0;
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_MIN_X), tails.saved_view_min_x);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_MIN_Y), tails.saved_view_min_y);
    *RAM(memory, S3K_RAM_PALETTE_CYCLE_COUNTERS) = 0;
    TRY(s3k_after_boss_cleanup(memory));
    return dcrsdk_start_title_card(memory);
}

static S3kResult taxi(S3kMemory *memory, uint32_t address, uint16_t view_x, S3kZ80Bus bus, void *user)
{
    uint8_t *anchor = RAM(memory, address);
    drift(anchor);
    s3k_put16(anchor + OBJECT_Y, ground_height(view_x));
    uint16_t time = (uint16_t)(s3k_be16(anchor + ANCHOR_TIMER) + 1u);
    s3k_put16(anchor + ANCHOR_TIMER, time);
    if (view_x >= SAND_FROM_VIEW && view_x < SAND_TO_VIEW && !(time % PUFF_EVERY_FRAMES))
        TRY(dcrsdk_sand_puff_spawn(memory, (uint16_t)(s3k_be16(anchor + OBJECT_X) - WHEELS_BEHIND),
                                   (uint16_t)(s3k_be16(anchor + OBJECT_Y) + WHEELS_BELOW)));
    if (view_x >= BRAKE_FROM_VIEW)
        brake();
    if (tails.scroll_speed > JUMP_OUT_SPEED)
        return advance_view(memory, address);
    TRY(tails_jumps_out(memory, anchor, bus, user));
    tails.last_view_x = view_x;
    anchor[OBJECT_ROUTINE] = STEP_TAILS_RUNS;
    return S3K_OK;
}

/* The Tornado rolls on to a stop while the view follows Tails. */
static S3kResult tails_runs(S3kMemory *memory, uint32_t address, uint16_t view_x)
{
    uint8_t *anchor = RAM(memory, address);
    brake();
    uint16_t rolled = (uint16_t)whole_pixels(tails.scroll_speed, &tails.scroll_fraction);
    s3k_put16(anchor + OBJECT_X, (uint16_t)(s3k_be16(anchor + OBJECT_X) + rolled - (uint16_t)(view_x - tails.last_view_x)));
    tails.last_view_x = view_x;
    if (!tails.tails_released) {
        TRY(steer_tails(memory));
        if (tails.playing && ram_word(memory, S3K_RAM_PLAYER_1 + OBJECT_X) >= TITLE_CARD_X)
            TRY(start_play(memory));
    }
    if (s3k_signed16(s3k_be16(anchor + OBJECT_X)) < 0 && tails.cockpit_empty) {
        tails.cockpit_empty = 0;         /* the Tornado is off the left: done with */
        TRY(delete_children(memory, address));
    }
    if (!tails.cockpit_empty && tails.tails_released) {
        tails.anchor = 0;
        return s3k_delete_sprite(memory, address);
    }
    return S3K_OK;
}

S3kResult dcrsdk_tails_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    uint8_t *anchor = RAM(memory, address);
    uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
    int turned;

    switch (anchor[OBJECT_ROUTINE]) {
    case STEP_START:
        memset(&tails, 0, sizeof tails);
        tails.anchor = address;
        tails.playing = 1;
        tails.scroll_speed = FLY_IN_SCROLL;
        s3k_put16(anchor + OBJECT_X, START_X);
        s3k_put16(anchor + OBJECT_Y, START_Y);
        s3k_put16(anchor + ANCHOR_TIMER, WAIT_BEFORE_LAUNCH);
        s3k_put16(RAM(memory, S3K_RAM_AIZ_FG_1), (uint16_t)(SONIC_SEA_START + TAILS_SEA_AHEAD));
        RAM(memory, S3K_RAM_PLAYER_1)[OBJECT_FRAME] = 0;   /* Tails hidden */
        RAM(memory, S3K_RAM_PLAYER_1)[PLAYER_CONTROL] = HIDDEN_PLAYER_CONTROL;
        anchor[OBJECT_ROUTINE] = STEP_WAIT_TO_LAUNCH;
        break;

    case STEP_WAIT_TO_LAUNCH: {
        uint16_t timer = (uint16_t)(s3k_be16(anchor + ANCHOR_TIMER) - 1u);
        s3k_put16(anchor + ANCHOR_TIMER, timer);
        if (timer)
            break;
        TRY(s3k_aiz_plane_launch(memory, address));   /* the Tornado; it sets its own routine */
        s3k_put16(anchor + OBJECT_X_SPEED, LAUNCH_X_SPEED);
        s3k_put16(anchor + OBJECT_Y_SPEED, LAUNCH_Y_SPEED);
        anchor[OBJECT_ROUTINE] = STEP_FLY_IN;
        break;
    }

    case STEP_FLY_IN: {
        uint16_t y_speed = (uint16_t)(s3k_be16(anchor + OBJECT_Y_SPEED) - FLY_IN_BRAKING);
        s3k_put16(anchor + OBJECT_Y_SPEED, y_speed);
        if (y_speed) {
            s3k_move_sprite2((S3kObject *)anchor);
            break;
        }
        s3k_put16(anchor + OBJECT_X_SPEED, 0);   /* the bob starts, and the faster scroll */
        TRY(s3k_swing_setup1(memory, address));
        tails.scroll_speed = SEA_SCROLL;
        anchor[OBJECT_ROUTINE] = STEP_OVER_THE_SEA;
        break;
    }

    case STEP_OVER_THE_SEA: {
        TRY(s3k_swing(memory, address, 0, &turned));
        s3k_move_sprite2((S3kObject *)anchor);
        if (view_x >= DESCEND_FROM_VIEW && !(view_x & VIEW_X_NEGATIVE)) {
            uint16_t y = s3k_be16(anchor + OBJECT_Y);
            start_moving(anchor, DRIFT_SPEED, y < BEACH_Y ? (uint16_t)(((BEACH_Y - y) << 8) / DESCEND_FRAMES) : 0u);
            tails.landed_x = (uint16_t)(s3k_be16(anchor + OBJECT_X) + FURTHER_LEFT);
            anchor[OBJECT_ROUTINE] = STEP_DESCEND;
        }
        break;
    }

    case STEP_DESCEND:
        drift(anchor);
        if (s3k_be16(anchor + OBJECT_Y) >= BEACH_Y || view_x >= BRAKE_FROM_VIEW) {
            s3k_put16(anchor + OBJECT_Y, BEACH_Y);
            s3k_put16(anchor + OBJECT_Y_SPEED, 0);
            s3k_put16(anchor + ANCHOR_TIMER, 0);
            anchor[OBJECT_ROUTINE] = STEP_TAXI;
        }
        break;

    case STEP_TAXI:
        return taxi(memory, address, view_x, bus, user);

    case STEP_TAILS_RUNS:
        return tails_runs(memory, address, view_x);
    }
    return advance_view(memory, address);
}

/* The Tornado's cockpit without Tails, while his opening runs: written when
 * the plane's tiles there differ from it. */
S3kResult dcrsdk_tornado_cockpit_upload(S3kVdp *vdp)
{
    if (!tails.cockpit_empty || !tails.anchor ||
        s3k_be32(RAM(vdp->memory, tails.anchor)) != DCRSDK_OBJECT_TAILS_INTRO)
        return S3K_OK;
    for (unsigned i = 0; i < DCRSDK_TORNADO_COCKPIT_TILES; i++) {
        unsigned tile = S3K_TILE_AIZ_INTRO_PLANE + dcrsdk_tornado_cockpit_tile[i];
        const uint8_t *art = dcrsdk_tornado_empty_cockpit + i * TILE_BYTES;
        if (memcmp(vdp->vram + tile * TILE_BYTES, art, TILE_BYTES))
            TRY(dcrsdk_vram_write_tiles(vdp, tile, art, 1));
    }
    return S3K_OK;
}

#else
typedef int dcrsdk_intro_tails_unused;
#endif
