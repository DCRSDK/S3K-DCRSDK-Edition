/* Tongara's DCRSDK Extras: the extras' objects, called from the game's object
 * loop and sprite renderer, and helpers the extras share. */
#include "dcrsdk_intro.h"

#include <string.h>

#if S3K_TONGARA_EXTRAS

int dcrsdk_object_code(uint32_t code)
{
    return (code & DCRSDK_OBJECT_MASK) == DCRSDK_OBJECT_BASE;
}

S3kResult dcrsdk_object_call(S3kMemory *memory, uint32_t code, uint32_t address,
                             S3kZ80Bus bus, void *user)
{
    switch (code) {
    case DCRSDK_OBJECT_SONIC_INTRO:        return dcrsdk_sonic_intro(memory, address, bus, user);
    case DCRSDK_OBJECT_HYPER_TRAIL:        return dcrsdk_hyper_trail(memory, address);
    case DCRSDK_OBJECT_SAND_PUFF:          return dcrsdk_sand_puff(memory, address);
    case DCRSDK_OBJECT_KNUCKLES_INTRO:     return dcrsdk_knuckles_in_sonic_intro(memory, address);
    case DCRSDK_OBJECT_TAILS_INTRO:        return dcrsdk_tails_intro(memory, address, bus, user);
    case DCRSDK_OBJECT_KNUCKLES_AIZ_INTRO: return dcrsdk_knuckles_aiz_intro(memory, address, bus, user);
    case DCRSDK_OBJECT_KNUCKLES_ANIMAL:    return dcrsdk_knuckles_animal(memory, address, bus, user);
#if DCRSDK_KNUCKLES_SHIP_SCENE
    case DCRSDK_OBJECT_EGGROBO_AHEAD:      return dcrsdk_eggrobo_ahead(memory, address, bus, user);
    case DCRSDK_OBJECT_EGG_MOBILE:         return dcrsdk_egg_mobile(memory, address, bus, user);
    case DCRSDK_OBJECT_EGG_MOBILE_PART:    return dcrsdk_egg_mobile_part(memory, address);
#endif
#if DCRSDK_INTRO_SURFING
    case DCRSDK_OBJECT_SURF_SONIC:         return dcrsdk_surf_intro(memory, address);
    case DCRSDK_OBJECT_SURF_SPLASH:        return dcrsdk_surf_splash(memory, address);
    case DCRSDK_OBJECT_SURF_WAVES:         return dcrsdk_surf_waves(memory, address);
    case DCRSDK_OBJECT_SURF_BOARD:         return dcrsdk_surf_board(memory, address);
#endif
    default:                               return S3K_UNMAPPED;
    }
}

#if DCRSDK_FIX_LRZ_BOSS_PLATFORM
/* The lavafall platform's frames 4 and 5 (Map_LRZ3Platform) for ORIGINS: the object is on palette
 * line 2 and every piece below the top row adds one line, back to the rocks' line 3. */
#define LRZ_PLATFORM_RUNNING 0x79d08u
static const uint8_t lrz_platform_pieces[2][6 * 6] = {
    { 0xe8, 0x0d, 0x00, 0x00, 0xff, 0xe0,  0xe8, 0x0d, 0x08, 0x00, 0x00, 0x00,
      0xf8, 0x0d, 0x20, 0x26, 0xff, 0xe0,  0xf8, 0x0d, 0x28, 0x26, 0x00, 0x00,
      0x08, 0x0d, 0x20, 0x2e, 0xff, 0xe0,  0x08, 0x0d, 0x20, 0x36, 0x00, 0x00 },
    { 0xe8, 0x0d, 0x00, 0x00, 0xff, 0xe0,  0xe8, 0x0d, 0x08, 0x00, 0x00, 0x00,
      0xf8, 0x0d, 0x20, 0x26, 0xff, 0xe0,  0xf8, 0x0d, 0x28, 0x26, 0x00, 0x00,
      0x08, 0x0d, 0x28, 0x36, 0xff, 0xe0,  0x08, 0x0d, 0x28, 0x2e, 0x00, 0x00 },
};

static int lrz_platform_pieces_for(const S3kMemory *memory, const uint8_t *object,
                                   const uint8_t **pieces, unsigned *count)
{
    unsigned frame = object[OBJECT_FRAME];
    if (s3k_be32(object) != LRZ_PLATFORM_RUNNING || (frame != 4u && frame != 5u) ||
        dcrsdk_feature_value(memory, DCRSDK_FEATURE_FIX_LRZ_BOSS_PLATFORM) != 2)
        return 0;
    *pieces = lrz_platform_pieces[frame - 4u];
    *count = 6;
    return 1;
}
#endif

#if DCRSDK_FIX_ENDING_SONIC_POSE
/* Map_SonicTailsEndPoses frame 0 with each piece moved to centre Sonic, as the fix codes for the
 * ending do; the tiles are the original ones. */
#define MAP_SONIC_TAILS_END_POSES 0x607e6u
static const uint8_t ending_sonic_pose_pieces[6 * 6] = {
    0xdc, 0x0f, 0x00, 0x00, 0xff, 0xf0,  0xe4, 0x01, 0x00, 0x10, 0x00, 0x10,
    0xe4, 0x02, 0x00, 0x12, 0xff, 0xe8,  0xfc, 0x0e, 0x00, 0x15, 0xff, 0xe8,
    0xfc, 0x01, 0x00, 0x21, 0x00, 0x08,  0x14, 0x05, 0x00, 0x23, 0xff, 0xf0,
};
#endif

#if DCRSDK_FIX_SUPER_SONIC_SPRITES
/* Map_SuperSonic frames with pieces out of line: frame, piece, pixels to the right. Each moved
 * frame matches the intended sprite pixel for pixel; the rest of the frame is read from the ROM. */
#define MAP_SUPER_SONIC 0x146816u
static const struct { uint8_t frame, piece; int8_t move; } super_sonic_moves[] = {
    { 0xa1, 2, -2 }, { 0xa2, 2, -2 },  /* balancing, the top of the head */
    { 0xba, 1, 1 }, { 0xba, 2, 1 }, { 0xbb, 1, 1 }, { 0xbb, 2, 1 }, { 0xbc, 1, 1 },   /* standing, the head */
    { 0xd5, 0, 2 }, { 0xd6, 0, 2 },    /* transforming, the head and the top of the body */
};

static int super_sonic_pieces_for(const S3kMemory *memory, const uint8_t *object,
                                  const uint8_t **pieces, unsigned *count)
{
    static uint8_t moved[4 * 6];
    const uint8_t *p;
    unsigned n = 0;
    if (s3k_be32(object + OBJECT_MAPPINGS) != MAP_SUPER_SONIC ||
        !dcrsdk_feature(memory, DCRSDK_FEATURE_SUPER_SPRITES))
        return 0;
    for (unsigned i = 0; i < sizeof super_sonic_moves / sizeof super_sonic_moves[0]; i++) {
        if (super_sonic_moves[i].frame != object[OBJECT_FRAME])
            continue;
        if (!n) {
            if (s3k_rom_slice(&memory->rom, MAP_SUPER_SONIC + 2u * object[OBJECT_FRAME], 2, &p) != S3K_OK)
                return 0;
            uint32_t frame = MAP_SUPER_SONIC + (uint32_t)s3k_signed16(s3k_be16(p));
            if (s3k_rom_slice(&memory->rom, frame, 2, &p) != S3K_OK)
                return 0;
            n = s3k_be16(p);
            if (n > 4u || s3k_rom_slice(&memory->rom, frame + 2u, 6u * n, &p) != S3K_OK)
                return 0;
            memcpy(moved, p, 6u * n);
        }
        uint8_t *x = moved + 6u * super_sonic_moves[i].piece + 4u;
        s3k_put16(x, (uint16_t)(s3k_be16(x) + super_sonic_moves[i].move));
    }
    if (!n)
        return 0;
    *pieces = moved;
    *count = n;
    return 1;
}
#endif

#if DCRSDK_GIANT_RING_GLOW
/* The unused second halves of PalSPtr_SSEntry and PalSPtr_SSEntry2, eight steps of two frames:
 * two colours and a delay a step for the ring, one colour and a delay for its edge. */
#define RING_GLOW_RING 0x61c72u
#define RING_GLOW_EDGE 0x61cdau

void dcrsdk_giant_ring_glow(S3kMemory *memory)
{
    unsigned step = (ram_word(memory, S3K_RAM_LEVEL_FRAME_COUNTER) >> 1) & 7u;
    const uint8_t *ring, *edge;
    if (s3k_rom_slice(&memory->rom, RING_GLOW_RING + 6u * step, 4, &ring) != S3K_OK ||
        s3k_rom_slice(&memory->rom, RING_GLOW_EDGE + 4u * step, 2, &edge) != S3K_OK)
        return;
    memcpy(memory->ram + ((S3K_RAM_NORMAL_PALETTE_LINE_2 + 0x0au) & 0xffffu), ring, 4);
    memcpy(memory->ram + ((S3K_RAM_NORMAL_PALETTE_LINE_2 + 0x1eu) & 0xffffu), edge, 2);
}
#endif

int dcrsdk_sprite_pieces(const S3kMemory *memory, const uint8_t *object,
                         const uint8_t **pieces, unsigned *count)
{
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    if (super_sonic_pieces_for(memory, object, pieces, count))
        return 1;
#endif
#if DCRSDK_FIX_ENDING_SONIC_POSE
    if (s3k_be32(object + OBJECT_MAPPINGS) == MAP_SONIC_TAILS_END_POSES && object[OBJECT_FRAME] == 0 &&
        dcrsdk_feature(memory, DCRSDK_FEATURE_FIX_ENDING_SONIC_POSE)) {
        *pieces = ending_sonic_pose_pieces;
        *count = 6;
        return 1;
    }
#endif
    (void)memory;
    if (dcrsdk_sand_puff_pieces(object, pieces, count))
        return 1;
#if DCRSDK_FIX_LRZ_BOSS_PLATFORM
    if (lrz_platform_pieces_for(memory, object, pieces, count))
        return 1;
#endif
#if DCRSDK_INTRO_SURFING
    if (dcrsdk_surf_sprite_pieces(object, pieces, count))
        return 1;
#endif
    return 0;
}

int dcrsdk_scenery_moved(const S3kMemory *memory, uint16_t *last_view_x, uint16_t *last_foreground_x)
{
    uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
    uint16_t foreground_x = ram_word(memory, S3K_RAM_AIZ_FG_1);
    uint16_t moved = (uint16_t)((view_x - *last_view_x) + (foreground_x - *last_foreground_x));
    *last_view_x = view_x;
    *last_foreground_x = foreground_x;
    return s3k_signed16(moved);
}

S3kResult dcrsdk_load_dplc_frame(S3kMemory *memory, uint32_t list, uint32_t art, unsigned tile,
                                 unsigned frame)
{
    const uint8_t *p;
    TRY(s3k_rom_slice(&memory->rom, list + 2u * frame, 2, &p));
    uint32_t entry = list + (uint32_t)s3k_signed16(s3k_be16(p));
    TRY(s3k_rom_slice(&memory->rom, entry, 2, &p));
    unsigned count = s3k_be16(p);
    TRY(s3k_rom_slice(&memory->rom, entry + 2u, 2u * count, &p));
    uint16_t destination = (uint16_t)(tile * TILE_BYTES);
    for (unsigned i = 0; i < count; i++) {
        uint16_t piece = s3k_be16(p + 2u * i);
        uint16_t words = (uint16_t)(((piece >> 8) & 0xf0u) + 16u);   /* tiles less one, in the top nibble */
        int queued;
        TRY(s3k_dma_queue_add(memory, art + TILE_BYTES * (piece & 0x0fffu), destination, words, &queued));
        destination = (uint16_t)(destination + 2u * words);
    }
    return S3K_OK;
}

/* As the end of Knuckles' scene in Sonic's opening starts play
 * (s3k_cutscene_knuckles_aiz1_depart): the title card, and the HUD and timer. */
#define TITLE_CARD_LEVEL_STARTED 0x91u
#define HUD_TIMER_RESET 0x80u

S3kResult dcrsdk_start_title_card(S3kMemory *memory)
{
    uint32_t card;
    uint16_t counter;
    int found;
    TRY(s3k_allocate_object(memory, &card, &counter, &found));
    if (found)
        s3k_put32(RAM(memory, card), S3K_ROM_TITLE_CARD_OBJECT);
    *RAM(memory, S3K_RAM_LEVEL_STARTED) = TITLE_CARD_LEVEL_STARTED;
    *RAM(memory, S3K_RAM_HUD_TIMER_UPDATE) = HUD_TIMER_RESET;
    s3k_put32(RAM(memory, S3K_RAM_TIMER), 0);
    *RAM(memory, S3K_RAM_HUD_LIFE_UPDATE) = 1;
    return S3K_OK;
}

uint32_t dcrsdk_find_object(const S3kMemory *memory, uint32_t code)
{
    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE)
        if (s3k_be32(memory->ram + (address & 65535u)) == code)
            return address;
    return 0;
}

S3kResult dcrsdk_vram_write_tiles(S3kVdp *vdp, unsigned first_tile, const uint8_t *tiles,
                                  unsigned count)
{
    unsigned address = first_tile * TILE_BYTES;
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(address >> 14)));
    for (unsigned i = 0; i < count * TILE_BYTES; i += 2u)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(tiles + i)));
    return S3K_OK;
}

#if DCRSDK_SECRET_ROOMS
/* SECRET ROOMS: the layout objects that seal the rooms, which the object
 * manager skips when the line is on. Zone and act, x, y, object ID. Lava
 * Reef Act 1's third room, under the crushers, is sealed by the level itself,
 * so dcrsdk_secret_room_layout opens that one instead. */
static const struct { uint16_t zone, x, y; uint8_t id; } secret_room_walls[] = {
    { 0x0900, 0x08d8, 0x05c8, 0x28 },   /* LRZ 1, right of the first Spin Dash elevator */
    { 0x0900, 0x12d8, 0x0748, 0x28 },   /* LRZ 1, right of the elevator after the driller */
    { 0x0b00, 0x15b1, 0x0790, 0x08 },   /* DEZ 1, the spikes at the top of the first wide elevator */
    { 0x0b00, 0x15d0, 0x0800, 0x28 },   /* DEZ 1, the block behind them */
};

int dcrsdk_secret_room_wall(const S3kMemory *memory, uint16_t x, uint16_t y, uint8_t id)
{
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_SECRET_ROOMS))
        return 0;
    uint16_t zone = s3k_be16(memory->ram + (S3K_RAM_CURRENT_ZONE & 0xffffu));
    for (size_t i = 0; i < sizeof secret_room_walls / sizeof secret_room_walls[0]; i++)
        if (secret_room_walls[i].zone == zone && secret_room_walls[i].x == x &&
            secret_room_walls[i].y == y && secret_room_walls[i].id == id)
            return 1;
    return 0;
}

/* Lava Reef Act 1's third room sits on solid chunks over the open shaft
 * below it, with no elevator. Called once the layout is loaded, this swaps
 * those chunks, in chunk column $42, for the shaft's own open chunk ($31),
 * so the room can be climbed or flown into from below. Row, chunk there. */
static const uint8_t secret_room_floor[][2] = { { 0x0b, 0x08 }, { 0x0c, 0x03 }, { 0x0d, 0x30 } };

void dcrsdk_secret_room_layout(S3kMemory *memory)
{
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_SECRET_ROOMS) ||
        s3k_be16(memory->ram + (S3K_RAM_CURRENT_ZONE & 0xffffu)) != 0x0900u)
        return;
    for (size_t i = 0; i < sizeof secret_room_floor / sizeof secret_room_floor[0]; i++) {
        uint16_t row = s3k_be16(memory->ram + (S3K_RAM_LAYOUT_HEADER & 0xffffu) + 8u +
                                secret_room_floor[i][0] * 4u);
        uint8_t *chunk = memory->ram + (uint16_t)(row + 0x42u);
        if (*chunk == secret_room_floor[i][1])
            *chunk = 0x31u;
    }
}
#endif

#else
typedef int dcrsdk_objects_unused;
#endif

#if DCRSDK_FIX_SHOES_IN_WATER
/* SPEED SHOES IN WATER. Out of the water the game gives him his running speed back (Sonic_Water, Tails_Water, Knuckles_Water),
 * and asks only if he is Super, not if the shoes are still on. The SPEED SHOES cheat's never run out, so it has this too. */
void dcrsdk_shoes_out_of_water(S3kMemory *memory, uint32_t object, uint32_t speeds)
{
    enum { SHOES_ON = 4, SHOES_TOP_SPEED = 0xc00, SHOES_ACCELERATION = 0x18, SHOES_DECELERATION = 0x80 };   /* the monitor's */
    const uint8_t *player = memory->ram + (object & 65535u);
    if (!(player[43] & SHOES_ON) || !player[54] || s3k_be16(memory->ram + (S3K_RAM_DEMO_MODE_FLAG & 65535u))   /* demos play as recorded */
        || !(dcrsdk_feature(memory, DCRSDK_FEATURE_FIX_SHOES_IN_WATER) || dcrsdk_feature(memory, DCRSDK_FEATURE_SPEED_SHOES)))
        return;
    uint8_t *speed = memory->ram + (speeds & 65535u);
    s3k_put16(speed, SHOES_TOP_SPEED);
    s3k_put16(speed + 2, SHOES_ACCELERATION);
    s3k_put16(speed + 4, SHOES_DECELERATION);
}
#endif
