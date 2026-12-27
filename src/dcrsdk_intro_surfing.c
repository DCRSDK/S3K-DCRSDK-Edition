/* Tongara's DCRSDK Extras: Sonic's surfboard opening, from the Sonic 3
 * prototype (INTRO SONIC: SURF (S2) or SURF (S3)).
 *
 * The final Sonic 3 still holds the prototype's surfboard opening, unused, in
 * the Sonic 3 half of the lock-on ROM (from $200000). These are its objects
 * in C: Sonic on the board, the splash, the waves and the board, after Sonic
 * Retro's guide "Restore Surfboard Intro to Sonic 3 Alone" by Inferno Gear,
 * from Fred Bronze's Sonic 3 Unlocked.
 *
 * It joins the Tornado opening: Sonic jumps off the Tornado as usual
 * (src/dcrsdk_intro_sonic.c keeps him from turning Super), surfs back in from
 * the left past the Tornado, rides to the beach, jumps off as the board flies
 * away, and runs into the jungle, where Sonic's usual opening goes on as
 * normal Sonic: Knuckles, the punch and the emeralds.
 *
 * SURF (S3) draws Sonic and the board with iCloudius's "S3 Surfboard Sprites"
 * (assets/surfboard, built by tools/build_intro_assets.py); SURF (S2) uses the
 * prototype's own art and mappings. The splash, waves and animations are the
 * ROM's. Sonic, the board and each splash piece have their own tiles, which
 * their current frame is copied into when it changes. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_INTRO_SURFING

#include <string.h>

/* These objects' own fields. */
enum {
    SURF_WAVES_TIMER = 0x2e,             /* Sonic: frames to the next waves */
    PART_PARENT = 0x30,                  /* waves and splash: the board's object */
    SPLASH_OFFSET_X = 0x32,
    SPLASH_OFFSET_Y = 0x34,
    SPLASH_SHOW_TIMER = 0x36,
    SPLASH_FIRST_TILE = 0x38,            /* the tiles of its current frame */
    SPLASH_TILE_COUNT = 0x39
};

/* Sonic on the board (Obj_AIZSurfboardIntro, Sonic 3 $20B0E). */
#define SURF_SONIC_MAPPINGS 0x220e34u    /* SURF (S2) */
#define SURF_SONIC_DPLC 0x220f10u
#define SURF_SONIC_ART 0x2a05c2u
#define SURF_SONIC_JUMP_ANIMATION 0x220c8cu
#define SURF_DOWN_FRAMES 0x220dccu
#define SURF_UP_FRAMES 0x220dd6u
#define SURF_CLIMB_FRAME 5u              /* frames from here on are climbing a wave */
#define SURF_JUMP_FRAME 7u
#define SURF_SONIC_HALF_WIDTH 0x20u
#define SURF_PRIORITY 0x100u             /* in front of the Tornado */
#define PIECE_BYTES 6u

/* The splash at the front and back of the board (Sonic 3 $20FFC). */
#define SPLASH_MAPPINGS 0x221242u
#define SPLASH_ANIMATION 0x221188u
#define SPLASH_FRONT_OFFSETS 0x2210d2u   /* an offset to ease to for each of Sonic's frames */
#define SPLASH_BACK_OFFSETS 0x221144u
#define SPLASH_ART 0x3486e0u             /* Nemesis */
#define SPLASH_ART_BYTES 664u
#define SPLASH_TILES 92u
#define SPLASH_FRONT_TILE 0x694u         /* 17 tiles each, free in the opening */
#define SPLASH_BACK_TILE 0x6a5u
#define SPLASH_FRONT_PRIORITY 0x180u
#define SPLASH_BACK_PRIORITY 0x80u
#define SPLASH_HALF_WIDTH 0x1cu
#define SPLASH_SHOWS_ON 3u               /* frames after its side of the wave */

/* The waves left behind (Obj_SurfboardWaves, Sonic 3 $20F74). */
#define WAVES_MAPPINGS 0x22119au
#define WAVES_ANIMATION 0x220fecu
#define WAVES_TILE 0x3d1u                /* in the opening's own sprites */
#define WAVES_PRIORITY 0x100u
#define WAVES_BEHIND_BOARD 0x28u
#define WAVES_BELOW_BOARD 0x18u
#define WAVES_EVERY 6u

/* The board after Sonic jumps off (Obj_Surfboard, Sonic 3 $212B2). */
#define BOARD_MAPPINGS 0x22135eu         /* SURF (S2) */
#define BOARD_ART 0x348978u              /* Nemesis, SURF (S2) */
#define BOARD_ANIMATION 0x221342u
#define BOARD_TILE 0x529u                /* the Tornado's tiles, once it has gone */
#define BOARD_PRIORITY 0x80u
#define BOARD_HALF_WIDTH 0x20u
#define BOARD_LAUNCH_Y_SPEED (-0x300)
#define BOARD_SLOWS_FROM 3u              /* animation frame */
#define BOARD_SLOW_DOWN 0x10u
#define BOARD_BELOW_SONIC 0x0cu
#define BOARD_TURNED_OVER 3u             /* status: flipped across and up */
#define PARKED_OFF_SCREEN 0x7fffu        /* where finished waves and board wait to be deleted */

/* Coming back in: Sonic eases in from off the left (ENTER_FROM, from the
 * hidden player at the middle of the screen), past the Tornado, and once it
 * has gone, to the player's point, where the prototype's bob takes over.
 * While the Tornado shows he rides RIDE_LOWER pixels lower, so he passes
 * under it, then rises half a pixel a frame. */
#define ENTER_FROM (-0x120)
#define VIEW_MIDDLE 0xa0u
#define PAST_TORNADO 0x40
#define EASE_SHARE 12                    /* each frame closes a twelfth of the gap */
#define RIDE_LOWER 32u
#define RIDE_ABOVE_PLAYER 0x10u

/* The ride and the run. */
#define RIDE_SPEED 8u                    /* pixels a frame */
#define JUMP_OFF_X 0x0900u
#define JUMP_BACK 5u
#define JUMP_X_SPEED 0x800u
#define JUMP_Y_SPEED (-0x400)
#define JUMP_GRAVITY 0x20u
#define LAND_Y 0x0440u
#define RUN_SPEED 0x800u
#define SLOPE_FROM_X 0x1170u             /* the rise to the cave, as the original runs it */
#define SLOPE_TO_X 0x1270u
#define SLOPE_Y_SPEED (-0x138)
#define FLOOR_REACH 16
#define PUFF_EVERY_FRAMES 8u             /* half Super Sonic's speed: half as often */
#define SPRITE_OFFSET 128u
#define HIDDEN_PLAYER_CONTROL 0x03u

/* The rest of Sonic's opening, as normal Sonic (s3k_aiz_plane_knuckles_trigger
 * and s3k_aiz_plane_punch). Knuckles' scene and music start 185 frames of
 * running before the punch, as they do 185 frames before it for Super Sonic.
 * The emeralds' art goes where the board's was, once it is long gone. */
#define PUNCH_X 0x13d0u
#define KNUCKLES_FROM_X (PUNCH_X - 185u * RIDE_SPEED)
#define EMERALD_ART_FROM_X 0x1100u
#define PLAYER_ROUTINE_HURT 4u
#define PUNCH_X_SPEED 0xfe00u
#define PUNCH_Y_SPEED 0xfc00u
#define ANIMATION_HURT 0x1au
#define EMERALD_PALETTE (S3K_RAM_NORMAL_PALETTE + 96u)
#define PALETTE_LINE_BYTES 32u

#define NEM_QUEUE_SLOTS 16u
#define NEM_QUEUE_ENTRY_BYTES 6u

enum { STEP_RIDE, STEP_JUMP, STEP_RUN };

static struct {
    uint32_t tornado_opening;            /* the Tornado opening's object, until the beach */
    uint32_t tornado;                    /* the Tornado's own object */
    uint32_t sonic, board, splash[2];
    int prototype_art;                   /* SURF (S2) */
    int easing;
    int16_t ease_to;                     /* from the player */
    unsigned lower_by;                   /* in half pixels */
    uint16_t last_player_x, last_sea;
    int16_t sea_moved;
    int knuckles_started, emerald_art_loaded, board_art_loaded;
    unsigned puff_clock;
    uint8_t sonic_art_frame, board_art_frame, splash_art_frame[2];   /* the frames in VRAM */
} surf;

static uint8_t splash_tiles[SPLASH_TILES * TILE_BYTES];
static int splash_decoded;

/* Whose Sonic opens Angel Island: the prototype's demo always has its own */
static int intro_choice(void)
{
    return dcrsdk_prototype_demo ? DCRSDK_INTRO_SONIC_SURF_S2 : dcrsdk_option_get(DCRSDK_FEATURE_INTRO_SONIC);
}

int dcrsdk_surfing_opening(void)
{
    int choice = intro_choice();
    return choice == DCRSDK_INTRO_SONIC_SURF_S2 || choice == DCRSDK_INTRO_SONIC_SURF_S3;
}

/* Writing 1 to the animation word restarts animation 0. */
static void restart_animation(uint8_t *object)
{
    s3k_put16(object + OBJECT_ANIMATION, 1);
}

static S3kResult new_object(S3kMemory *memory, uint32_t after, uint32_t code, uint32_t *address)
{
    uint16_t counter;
    int found;
    TRY(s3k_allocate_object_after(memory, after, address, &counter, &found));
    if (!found)
        *address = 0;
    else
        s3k_put32(RAM(memory, *address), code);
    return S3K_OK;
}

static int object_runs(const S3kMemory *memory, uint32_t address, uint32_t code)
{
    return address && s3k_be32(RAM(memory, address)) == code;
}

/* The Sonic 3 style frame an object shows, or NULL for none (frame 0). */
static const DcrsdkArtFrame *art_frame(const uint8_t *object, const DcrsdkArtFrame *frames, unsigned count)
{
    unsigned frame = object[OBJECT_FRAME];
    return frame && frame <= count ? &frames[frame - 1u] : NULL;
}

int dcrsdk_surf_sprite_pieces(const uint8_t *object, const uint8_t **pieces, unsigned *count)
{
    const DcrsdkArtFrame *frame;
    const uint8_t *all;
    uint32_t mappings = s3k_be32(object + OBJECT_MAPPINGS);
    if (mappings == DCRSDK_MAPPINGS_SURF_SONIC) {
        frame = art_frame(object, dcrsdk_surf_sonic_frames, DCRSDK_SURF_SONIC_FRAMES);
        all = dcrsdk_surf_sonic_pieces;
    } else if (mappings == DCRSDK_MAPPINGS_SURF_BOARD) {
        frame = art_frame(object, dcrsdk_surf_board_frames, DCRSDK_SURF_BOARD_FRAMES);
        all = dcrsdk_surf_board_pieces;
    } else {
        return 0;
    }
    *pieces = frame ? all + frame->first_piece * PIECE_BYTES : all;
    *count = frame ? frame->piece_count : 0u;
    return 1;
}

/* ---- art ---------------------------------------------------------------- */

static S3kResult queue_nemesis(S3kMemory *memory, uint32_t source, unsigned tile)
{
    for (unsigned slot = 0; slot < NEM_QUEUE_SLOTS; slot++) {
        uint8_t *entry = RAM(memory, S3K_RAM_NEM_QUEUE + slot * NEM_QUEUE_ENTRY_BYTES);
        if (s3k_be32(entry))
            continue;
        s3k_put32(entry, source);
        s3k_put16(entry + 4, (uint16_t)(tile * TILE_BYTES));
        return S3K_OK;
    }
    return S3K_OUTPUT_FULL;
}

/* SURF (S2): the prototype's art for Sonic's frame, as SurfboardIntro_LoadPLC. */
static S3kResult load_prototype_sonic_art(S3kMemory *memory, const uint8_t *sonic)
{
    uint8_t frame = sonic[OBJECT_FRAME];
    if (!surf.prototype_art || frame == surf.sonic_art_frame)
        return S3K_OK;
    surf.sonic_art_frame = frame;
    return dcrsdk_load_dplc_frame(memory, SURF_SONIC_DPLC, SURF_SONIC_ART, DCRSDK_TILE_SURF_SONIC, frame);
}

/* SURF (S3): copies a Sonic 3 style frame into its tiles when it changes. */
static S3kResult copy_art_frame(S3kVdp *vdp, const uint8_t *object, uint8_t *in_vram, unsigned tile,
                                const DcrsdkArtFrame *frames, unsigned count, const uint8_t *tiles)
{
    const DcrsdkArtFrame *frame = art_frame(object, frames, count);
    if (!frame || object[OBJECT_FRAME] == *in_vram)
        return S3K_OK;
    *in_vram = object[OBJECT_FRAME];
    return dcrsdk_vram_write_tiles(vdp, tile, tiles + frame->first_tile * TILE_BYTES, frame->tile_count);
}

static S3kResult decode_splash(const S3kMemory *memory)
{
    const uint8_t *art;
    size_t used, written;
    TRY(s3k_rom_slice(&memory->rom, SPLASH_ART, SPLASH_ART_BYTES, &art));
    dcrsdk_cpu_uncounted(1);             /* all at once, which the console never does: not counted as its time */
    S3kResult result = s3k_nemesis(art, SPLASH_ART_BYTES, splash_tiles, sizeof splash_tiles, &used, &written);
    dcrsdk_cpu_uncounted(0);
    TRY(result);
    splash_decoded = 1;
    return S3K_OK;
}

S3kResult dcrsdk_surf_art_upload(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    if (object_runs(memory, surf.sonic, DCRSDK_OBJECT_SURF_SONIC)) {
        const uint8_t *sonic = RAM(memory, surf.sonic);
        if (s3k_be32(sonic + OBJECT_MAPPINGS) == DCRSDK_MAPPINGS_SURF_SONIC && sonic[OBJECT_ROUTINE] != STEP_RUN)
            TRY(copy_art_frame(vdp, sonic, &surf.sonic_art_frame, DCRSDK_TILE_SURF_SONIC,
                               dcrsdk_surf_sonic_frames, DCRSDK_SURF_SONIC_FRAMES, dcrsdk_surf_sonic_tiles));
    }
    if (object_runs(memory, surf.board, DCRSDK_OBJECT_SURF_BOARD) &&
        s3k_be32(RAM(memory, surf.board) + OBJECT_MAPPINGS) == DCRSDK_MAPPINGS_SURF_BOARD)
        TRY(copy_art_frame(vdp, RAM(memory, surf.board), &surf.board_art_frame, BOARD_TILE,
                           dcrsdk_surf_board_frames, DCRSDK_SURF_BOARD_FRAMES, dcrsdk_surf_board_tiles));
    for (unsigned back = 0; back < 2u; back++) {
        if (!object_runs(memory, surf.splash[back], DCRSDK_OBJECT_SURF_SPLASH))
            continue;
        const uint8_t *splash = RAM(memory, surf.splash[back]);
        if (splash[OBJECT_FRAME] == surf.splash_art_frame[back] || !splash[SPLASH_TILE_COUNT])
            continue;
        if (!splash_decoded)
            TRY(decode_splash(memory));
        surf.splash_art_frame[back] = splash[OBJECT_FRAME];
        TRY(dcrsdk_vram_write_tiles(vdp, back ? SPLASH_BACK_TILE : SPLASH_FRONT_TILE,
                                    splash_tiles + splash[SPLASH_FIRST_TILE] * TILE_BYTES,
                                    splash[SPLASH_TILE_COUNT]));
    }
    return S3K_OK;
}

/* ---- the waves ---------------------------------------------------------- */

S3kResult dcrsdk_surf_waves(S3kMemory *memory, uint32_t address)
{
    uint8_t *waves = RAM(memory, address);
    if (!s3k_be32(waves + OBJECT_MAPPINGS)) {
        const uint8_t *board = RAM(memory, s3k_be16(waves + PART_PARENT));
        s3k_put32(waves + OBJECT_MAPPINGS, WAVES_MAPPINGS);
        s3k_put16(waves + OBJECT_PRIORITY, WAVES_PRIORITY);
        waves[OBJECT_RENDER] = RENDER_LEVEL_COORDINATES;
        s3k_put16(waves + OBJECT_ART_TILE, WAVES_TILE);
        restart_animation(waves);
        waves[OBJECT_STATUS] |= STATUS_FACING_LEFT;
        s3k_put16(waves + OBJECT_X, (uint16_t)(s3k_be16(board + OBJECT_X) - WAVES_BEHIND_BOARD));
        s3k_put16(waves + OBJECT_Y, (uint16_t)(s3k_be16(board + OBJECT_Y) + WAVES_BELOW_BOARD));
    }
    s3k_put16(waves + OBJECT_X, (uint16_t)(s3k_be16(waves + OBJECT_X) - surf.sea_moved));
    TRY(s3k_animate_sprite(&memory->rom, (S3kObject *)waves, WAVES_ANIMATION, 1));
    if (waves[OBJECT_ROUTINE])           /* the animation has ended */
        s3k_put16(waves + OBJECT_X, PARKED_OFF_SCREEN);
    return s3k_sprite_onscreen_test(memory, address);
}

/* ---- the splash: two pieces, at the front and back of the board --------- */

static S3kResult start_splash_piece(S3kMemory *memory, uint32_t after, uint32_t board, int back)
{
    uint32_t address;
    TRY(new_object(memory, after, DCRSDK_OBJECT_SURF_SPLASH, &address));
    surf.splash[back] = address;
    surf.splash_art_frame[back] = 0xff;
    if (!address)
        return S3K_OK;
    uint8_t *splash = RAM(memory, address);
    s3k_put32(splash + OBJECT_MAPPINGS, SPLASH_MAPPINGS);
    s3k_put16(splash + OBJECT_PRIORITY, back ? SPLASH_BACK_PRIORITY : SPLASH_FRONT_PRIORITY);
    splash[OBJECT_WIDTH] = SPLASH_HALF_WIDTH;
    splash[OBJECT_RENDER] = RENDER_LEVEL_COORDINATES;
    restart_animation(splash);
    splash[OBJECT_STATUS] |= STATUS_FACING_LEFT;
    splash[OBJECT_SUBTYPE] = (uint8_t)back;
    s3k_put16(splash + SPLASH_OFFSET_X, (uint16_t)(back ? -0x14 : 8));
    s3k_put16(splash + SPLASH_OFFSET_Y, back ? 0x10u : 0x18u);
    s3k_put16(splash + PART_PARENT, (uint16_t)board);
    return S3K_OK;
}

/* The tiles a splash frame uses run on from its lowest. */
static S3kResult splash_frame_tiles(const S3kRom *rom, uint8_t frame, unsigned *first, unsigned *count)
{
    const uint8_t *p;
    TRY(s3k_rom_slice(rom, SPLASH_MAPPINGS + 2u * frame, 2, &p));
    uint32_t pieces = SPLASH_MAPPINGS + s3k_be16(p);
    TRY(s3k_rom_slice(rom, pieces, 2, &p));
    unsigned n = s3k_be16(p), low = 0xffffu, high = 0;
    TRY(s3k_rom_slice(rom, pieces + 2u, PIECE_BYTES * n, &p));
    for (unsigned i = 0; i < n; i++, p += PIECE_BYTES) {
        unsigned size = p[1], tile = s3k_be16(p + 2) & 0x7ffu;
        unsigned tiles = (((size >> 2) & 3u) + 1u) * ((size & 3u) + 1u);
        if (tile < low)
            low = tile;
        if (tile + tiles > high)
            high = tile + tiles;
    }
    *first = n ? low : 0;
    *count = n ? high - low : 0;
    return S3K_OK;
}

/* Moves a word one step a frame towards a target, as sub_21152 does. */
static void ease(uint8_t *field, int target)
{
    int now = s3k_signed16(s3k_be16(field));
    if (now != target)
        s3k_put16(field, (uint16_t)(now + (target > now ? 1 : -1)));
}

/* The front piece shows while the board rides down a wave and the back one
 * while it climbs, each a few frames more; both go when Sonic jumps off. */
S3kResult dcrsdk_surf_splash(S3kMemory *memory, uint32_t address)
{
    uint8_t *splash = RAM(memory, address);
    const uint8_t *board = RAM(memory, s3k_be16(splash + PART_PARENT));
    int back = splash[OBJECT_SUBTYPE] != 0;
    uint8_t frame = board[OBJECT_FRAME];
    const uint8_t *target;
    TRY(s3k_rom_slice(&memory->rom, (back ? SPLASH_BACK_OFFSETS : SPLASH_FRONT_OFFSETS) + 2u * frame, 2, &target));
    ease(splash + SPLASH_OFFSET_X, (int8_t)target[0]);
    ease(splash + SPLASH_OFFSET_Y, (int8_t)target[1]);
    s3k_put16(splash + OBJECT_X, (uint16_t)(s3k_be16(board + OBJECT_X) + s3k_be16(splash + SPLASH_OFFSET_X)));
    s3k_put16(splash + OBJECT_Y, (uint16_t)(s3k_be16(board + OBJECT_Y) + s3k_be16(splash + SPLASH_OFFSET_Y)));
    if (frame >= SURF_JUMP_FRAME)
        return s3k_delete_sprite(memory, address);
    if ((frame >= SURF_CLIMB_FRAME) != back) {
        uint16_t left = s3k_be16(splash + SPLASH_SHOW_TIMER);
        if (!left)
            return S3K_OK;               /* hidden */
        s3k_put16(splash + SPLASH_SHOW_TIMER, (uint16_t)(left - 1u));
    } else {
        s3k_put16(splash + SPLASH_SHOW_TIMER, SPLASH_SHOWS_ON);
    }
    TRY(s3k_animate_sprite(&memory->rom, (S3kObject *)splash, SPLASH_ANIMATION, 1));
    unsigned first, count;
    TRY(splash_frame_tiles(&memory->rom, splash[OBJECT_FRAME], &first, &count));
    if (first + count > SPLASH_TILES)
        count = 0;
    splash[SPLASH_FIRST_TILE] = (uint8_t)first;
    splash[SPLASH_TILE_COUNT] = (uint8_t)count;
    s3k_put16(splash + OBJECT_ART_TILE, (uint16_t)((back ? SPLASH_BACK_TILE : SPLASH_FRONT_TILE) - first));
    return s3k_sprite_onscreen_test(memory, address);
}

/* ---- the board after Sonic jumps off: it flies on, slows and tumbles ---- */

S3kResult dcrsdk_surf_board(S3kMemory *memory, uint32_t address)
{
    uint8_t *board = RAM(memory, address);
    if (!s3k_be32(board + OBJECT_MAPPINGS)) {
        s3k_put32(board + OBJECT_MAPPINGS, surf.prototype_art ? BOARD_MAPPINGS : DCRSDK_MAPPINGS_SURF_BOARD);
        s3k_put16(board + OBJECT_PRIORITY, BOARD_PRIORITY);
        board[OBJECT_WIDTH] = BOARD_HALF_WIDTH;
        board[OBJECT_RENDER] = RENDER_LEVEL_COORDINATES;
        s3k_put16(board + OBJECT_ART_TILE, BOARD_TILE);
        restart_animation(board);
        s3k_put16(board + OBJECT_X_SPEED, JUMP_X_SPEED);
        s3k_put16(board + OBJECT_Y_SPEED, (uint16_t)BOARD_LAUNCH_Y_SPEED);
    }
    if (board[OBJECT_ANIMATION_FRAME] >= BOARD_SLOWS_FROM && s3k_be16(board + OBJECT_X_SPEED))
        s3k_put16(board + OBJECT_X_SPEED, (uint16_t)(s3k_be16(board + OBJECT_X_SPEED) - BOARD_SLOW_DOWN));
    s3k_move_sprite2((S3kObject *)board);
    s3k_put16(board + OBJECT_Y_SPEED, (uint16_t)(s3k_be16(board + OBJECT_Y_SPEED) + JUMP_GRAVITY));
    TRY(s3k_animate_sprite(&memory->rom, (S3kObject *)board, BOARD_ANIMATION, 1));
    board[OBJECT_STATUS] = (board[OBJECT_ANIMATION_FRAME] & 7u) >= 4u ? BOARD_TURNED_OVER : 0u;
    if (board[OBJECT_ROUTINE])
        s3k_put16(board + OBJECT_X, PARKED_OFF_SCREEN);
    return s3k_sprite_onscreen_test(memory, address);
}

/* ---- Sonic -------------------------------------------------------------- */

/* SurfboardIntro_Move: the board bobs after the point that leads it, and
 * Sonic's frame follows its rise and fall. Without follow_x it only bobs. */
static S3kResult ride(S3kMemory *memory, uint32_t address, uint8_t *sonic, int follow_x, uint16_t to_x)
{
    uint16_t to_y = (uint16_t)(ram_word(memory, S3K_RAM_PLAYER_1 + OBJECT_Y) + surf.lower_by / 2u);
    if (follow_x)
        s3k_put16(sonic + OBJECT_X_SPEED,
                  (uint16_t)(s3k_be16(sonic + OBJECT_X_SPEED) + (to_x >= s3k_be16(sonic + OBJECT_X) ? 2 : -2)));
    int rising = to_y < s3k_be16(sonic + OBJECT_Y);
    s3k_put16(sonic + OBJECT_Y_SPEED, (uint16_t)(s3k_be16(sonic + OBJECT_Y_SPEED) + (rising ? -4 : 3)));
    s3k_move_sprite2((S3kObject *)sonic);

    int speed = s3k_signed16(s3k_be16(sonic + OBJECT_Y_SPEED));
    unsigned index = (unsigned)(uint16_t)((rising ? speed : -speed) + 0x80);
    if (index > 0x100u)
        index = 0x100u;
    const uint8_t *frame;
    TRY(s3k_rom_slice(&memory->rom, (rising ? SURF_UP_FRAMES : SURF_DOWN_FRAMES) + (index >> 5), 1, &frame));
    sonic[OBJECT_FRAME] = (uint8_t)(*frame + 1u);
    TRY(load_prototype_sonic_art(memory, sonic));

    uint16_t timer = (uint16_t)(s3k_be16(sonic + SURF_WAVES_TIMER) - 1u);
    s3k_put16(sonic + SURF_WAVES_TIMER, timer);
    if (timer & 0x8000u) {
        uint32_t waves;
        s3k_put16(sonic + SURF_WAVES_TIMER, WAVES_EVERY - 1u);
        TRY(new_object(memory, address, DCRSDK_OBJECT_SURF_WAVES, &waves));
        if (waves)
            s3k_put16(RAM(memory, waves) + PART_PARENT, (uint16_t)address);
    }
    return S3K_OK;
}

/* The hit, as s3k_aiz_plane_punch, for normal Sonic: no Super state to clear. */
static S3kResult punch(S3kMemory *memory, uint32_t address)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    const uint8_t *palette;
    *RAM(memory, S3K_RAM_PALETTE_CYCLE_COUNTERS) = 0xff;
    player[OBJECT_ROUTINE] = PLAYER_ROUTINE_HURT;
    player[OBJECT_STATUS] |= STATUS_IN_AIR;
    s3k_put16(player + OBJECT_Y_SPEED, PUNCH_Y_SPEED);
    s3k_put16(player + OBJECT_X_SPEED, PUNCH_X_SPEED);
    s3k_put16(player + OBJECT_GROUND_SPEED, 0);
    player[OBJECT_ANIMATION] = ANIMATION_HURT;
    player[PLAYER_CONTROL] = 0;
    s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), 0);
    *RAM(memory, S3K_RAM_CTRL_1_LOCKED) = 0xff;
    TRY(s3k_rom_slice(&memory->rom, S3K_ROM_AIZ_INTRO_EMERALD_PALETTE, PALETTE_LINE_BYTES, &palette));
    memcpy(RAM(memory, EMERALD_PALETTE), palette, PALETTE_LINE_BYTES);
    uint32_t table = S3K_ROM_AIZ_PLANE_EMERALD_CHILDREN;
    unsigned created;
    TRY(s3k_create_child6_simple(memory, address, &table, &created));
    return s3k_go_delete_sprite(memory, address);
}

/* Runs Sonic from the beach to the punch, starting Knuckles' scene on the way. */
static S3kResult run(S3kMemory *memory, uint32_t address, uint8_t *sonic)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    uint16_t x = s3k_be16(player + OBJECT_X);
    s3k_put16(player + OBJECT_Y_SPEED, (uint16_t)(x >= SLOPE_FROM_X && x < SLOPE_TO_X ? SLOPE_Y_SPEED : 0));
    s3k_move_sprite2((S3kObject *)player);
    x = s3k_be16(player + OBJECT_X);
    /* The jungle floor is scenery; where there is real ground he keeps to it. */
    int16_t distance;
    uint8_t angle;
    TRY(s3k_object_floor_distance(memory, S3K_RAM_PLAYER_1, 0, 0, &distance, &angle));
    if (distance > -FLOOR_REACH && distance < FLOOR_REACH)
        s3k_put16(player + OBJECT_Y, (uint16_t)(s3k_be16(player + OBJECT_Y) + distance));

    if (!surf.knuckles_started && x >= KNUCKLES_FROM_X) {
        uint32_t table = S3K_ROM_AIZ_PLANE_KNUCKLES_CHILDREN;
        unsigned created;
        surf.knuckles_started = 1;
        TRY(s3k_create_child6_simple(memory, address, &table, &created));
    }
    if (!surf.emerald_art_loaded && x >= EMERALD_ART_FROM_X) {
        surf.emerald_art_loaded = 1;
        TRY(s3k_queue_kos_module(memory, S3K_ROM_AIZ_INTRO_EMERALD_ART,
                                 (uint16_t)(S3K_TILE_AIZ_INTRO_EMERALDS * TILE_BYTES)));
    }
    if (x >= PUNCH_X)
        return punch(memory, address);

    uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
    if (view_x >= DCRSDK_BEACH_VIEW_START && view_x < DCRSDK_BEACH_VIEW_END &&
        !(surf.puff_clock++ % PUFF_EVERY_FRAMES))
        TRY(dcrsdk_sand_puff_spawn(memory, (uint16_t)(x - view_x + SPRITE_OFFSET - DCRSDK_PUFF_BEHIND),
                                   (uint16_t)(s3k_be16(player + OBJECT_Y) - ram_word(memory, S3K_RAM_CAMERA_Y) +
                                              SPRITE_OFFSET + DCRSDK_PUFF_BELOW)));
    TRY(s3k_sonic_animate(memory, S3K_RAM_PLAYER_1));
    TRY(s3k_sonic_load_plc(memory, S3K_RAM_PLAYER_1));
    s3k_put16(sonic + OBJECT_X, (uint16_t)(s3k_be16(sonic + OBJECT_X) + RIDE_SPEED));
    sonic[OBJECT_FRAME] = 0;             /* the player is drawn now */
    if (dcrsdk_extended_intros(memory))
        dcrsdk_take_over_knuckles(memory);
    return s3k_sprite_onscreen_test(memory, address);
}

static uint32_t find_tornado(const S3kMemory *memory)
{
    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE) {
        const uint8_t *object = RAM(memory, address);
        if (s3k_be32(object) && s3k_be32(object + OBJECT_MAPPINGS) == S3K_ROM_AIZ_INTRO_PLANE_MAP)
            return address;
    }
    return 0;
}

static int tornado_showing(const S3kMemory *memory)
{
    const uint8_t *tornado = RAM(memory, surf.tornado);
    return surf.tornado && s3k_be32(tornado) && s3k_be32(tornado + OBJECT_MAPPINGS) == S3K_ROM_AIZ_INTRO_PLANE_MAP;
}

/* Starts Sonic surfing back in, off the left of the screen, when Super Sonic
 * would fly back in. */
S3kResult dcrsdk_surf_return(S3kMemory *memory, uint32_t tornado_opening)
{
    uint32_t address;
    TRY(new_object(memory, tornado_opening, DCRSDK_OBJECT_SURF_SONIC, &address));
    if (!address)
        return S3K_OK;
    uint8_t *sonic = RAM(memory, address);
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    uint16_t player_x = (uint16_t)(ram_word(memory, S3K_RAM_CAMERA_X) + VIEW_MIDDLE);
    s3k_put16(player + OBJECT_X, player_x);

    memset(&surf, 0, sizeof surf);
    surf.tornado_opening = tornado_opening;
    surf.tornado = find_tornado(memory);
    surf.sonic = address;
    surf.prototype_art = intro_choice() == DCRSDK_INTRO_SONIC_SURF_S2;
    surf.sonic_art_frame = surf.board_art_frame = 0xff;
    surf.lower_by = 2u * RIDE_LOWER;
    surf.easing = 1;
    surf.ease_to = PAST_TORNADO;
    surf.last_player_x = player_x;
    surf.last_sea = ram_word(memory, S3K_RAM_AIZ_FG_1);

    s3k_put32(sonic + OBJECT_MAPPINGS, surf.prototype_art ? SURF_SONIC_MAPPINGS : DCRSDK_MAPPINGS_SURF_SONIC);
    s3k_put16(sonic + OBJECT_PRIORITY, SURF_PRIORITY);
    sonic[OBJECT_WIDTH] = SURF_SONIC_HALF_WIDTH;
    sonic[OBJECT_RENDER] = RENDER_LEVEL_COORDINATES;
    s3k_put16(sonic + OBJECT_ART_TILE, DCRSDK_TILE_SURF_SONIC);
    s3k_put16(sonic + OBJECT_X, (uint16_t)(player_x + ENTER_FROM));
    s3k_put16(sonic + OBJECT_Y, (uint16_t)(s3k_be16(player + OBJECT_Y) - RIDE_ABOVE_PLAYER + RIDE_LOWER));
    sonic[OBJECT_ROUTINE] = STEP_RIDE;
    TRY(start_splash_piece(memory, address, address, 0));
    return start_splash_piece(memory, surf.splash[0] ? surf.splash[0] : address, address, 1);
}

/* At the beach Sonic leaves the board, which flies off on its own. */
static S3kResult jump_off(S3kMemory *memory, uint32_t address, uint8_t *sonic)
{
    TRY(new_object(memory, address, DCRSDK_OBJECT_SURF_BOARD, &surf.board));
    if (surf.board) {
        s3k_put16(RAM(memory, surf.board) + OBJECT_X, s3k_be16(sonic + OBJECT_X));
        s3k_put16(RAM(memory, surf.board) + OBJECT_Y, (uint16_t)(s3k_be16(sonic + OBJECT_Y) + BOARD_BELOW_SONIC));
    }
    s3k_put16(sonic + OBJECT_X_SPEED, JUMP_X_SPEED);
    s3k_put16(sonic + OBJECT_Y_SPEED, (uint16_t)JUMP_Y_SPEED);
    restart_animation(sonic);
    s3k_put16(sonic + OBJECT_X, (uint16_t)(s3k_be16(sonic + OBJECT_X) - JUMP_BACK));
    sonic[OBJECT_FRAME] = SURF_JUMP_FRAME;
    sonic[OBJECT_ROUTINE] = STEP_JUMP;
    return load_prototype_sonic_art(memory, sonic);
}

/* Obj_AIZSurfboardIntro_Jump: towards the player, then lands and runs. */
static S3kResult jump(S3kMemory *memory, uint32_t address, uint8_t *sonic)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    s3k_put16(player + OBJECT_X, (uint16_t)(s3k_be16(player + OBJECT_X) + RIDE_SPEED));
    s3k_move_sprite2((S3kObject *)sonic);
    s3k_put16(sonic + OBJECT_Y_SPEED, (uint16_t)(s3k_be16(sonic + OBJECT_Y_SPEED) + JUMP_GRAVITY));
    uint16_t x = s3k_be16(sonic + OBJECT_X), towards = s3k_be16(player + OBJECT_X);
    if (x != towards)
        s3k_put16(sonic + OBJECT_X, (uint16_t)(x + (x < towards ? 1 : -1)));
    if (!(s3k_be16(sonic + OBJECT_Y_SPEED) & 0x8000u) && s3k_be16(sonic + OBJECT_Y) >= LAND_Y) {
        s3k_put16(sonic + OBJECT_Y, LAND_Y);
        s3k_put16(sonic + OBJECT_Y_SPEED, 0);
        s3k_put16(player + OBJECT_X, s3k_be16(sonic + OBJECT_X));
        s3k_put16(player + OBJECT_Y, LAND_Y);
        restart_animation(player);
        s3k_put16(player + OBJECT_GROUND_SPEED, RUN_SPEED);
        s3k_put16(player + OBJECT_X_SPEED, RUN_SPEED);
        s3k_put16(player + OBJECT_Y_SPEED, 0);
        *RAM(memory, S3K_RAM_PLAYER_PREV_FRAME) = 0xff;   /* his own art again */
        sonic[OBJECT_ROUTINE] = STEP_RUN;
    }
    TRY(s3k_animate_sprite(&memory->rom, (S3kObject *)sonic, SURF_SONIC_JUMP_ANIMATION, 0));
    TRY(load_prototype_sonic_art(memory, sonic));
    return s3k_sprite_onscreen_test(memory, address);
}

/* The bob after the player, easing in past the Tornado first. */
static S3kResult ride_in(S3kMemory *memory, uint32_t address, uint8_t *sonic, uint16_t player_x, int tornado)
{
    if (surf.easing) {
        int gap = surf.ease_to - s3k_signed16((uint16_t)(s3k_be16(sonic + OBJECT_X) - player_x));
        int step = gap / EASE_SHARE;
        if (!step && gap)
            step = gap > 0 ? 1 : -1;
        s3k_put16(sonic + OBJECT_X, (uint16_t)(s3k_be16(sonic + OBJECT_X) + step));
        s3k_put16(sonic + OBJECT_X_SPEED, 0);
        if (surf.ease_to == PAST_TORNADO && !tornado)
            surf.ease_to = 0;            /* the Tornado has gone: back to the player */
        else if (!surf.ease_to && !gap)
            surf.easing = 0;
    }
    TRY(ride(memory, address, sonic, !surf.easing, player_x));
    return s3k_sprite_onscreen_test(memory, address);
}

S3kResult dcrsdk_surf_intro(S3kMemory *memory, uint32_t address)
{
    uint8_t *sonic = RAM(memory, address);
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    uint16_t player_x = s3k_be16(player + OBJECT_X);
    uint16_t sea = ram_word(memory, S3K_RAM_AIZ_FG_1);

    /* The board moves with the player. While open sea is left (the foreground
     * offset is negative) the sea scrolls under the view, the waves with it. */
    if (sonic[OBJECT_ROUTINE] == STEP_RIDE)
        s3k_put16(sonic + OBJECT_X, (uint16_t)(s3k_be16(sonic + OBJECT_X) + (uint16_t)(player_x - surf.last_player_x)));
    surf.sea_moved = (surf.last_sea & 0x8000u) ? s3k_signed16((uint16_t)(sea - surf.last_sea)) : 0;
    surf.last_player_x = player_x;
    surf.last_sea = sea;

    int tornado = tornado_showing(memory);
    if (surf.prototype_art && !surf.board_art_loaded && !tornado) {
        surf.board_art_loaded = 1;       /* SURF (S2): into the Tornado's tiles, now free */
        TRY(queue_nemesis(memory, BOARD_ART, BOARD_TILE));
    }
    if (!tornado && surf.lower_by)
        surf.lower_by--;

    switch (sonic[OBJECT_ROUTINE]) {
    case STEP_RIDE:
        if (player_x < JUMP_OFF_X)
            return ride_in(memory, address, sonic, player_x, tornado);
        TRY(s3k_delete_sprite(memory, surf.tornado_opening));   /* the beach: on its own from here */
        player[PLAYER_CONTROL] = HIDDEN_PLAYER_CONTROL;
        TRY(jump_off(memory, address, sonic));
        return s3k_sprite_onscreen_test(memory, address);
    case STEP_JUMP:
        return jump(memory, address, sonic);
    case STEP_RUN:
        return run(memory, address, sonic);
    default:
        return S3K_UNMAPPED;
    }
}

#else
typedef int dcrsdk_intro_surfing_unused;
#endif
