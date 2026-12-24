/* Tongara's DCRSDK Extras: the Sonic Origins sand puff, kicked up on the beach
 * in the openings (ORIGINS SAND PUFFS).
 *
 * A puff is placed on the screen at Sonic's feet, moves back as the scenery
 * moves so it stays on its spot of ground, plays its eight frames and goes.
 * The frames go into four gaps in VRAM that the beach does not use, two
 * frames to a gap, found by dumping VRAM through the whole beach run. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

enum {
    PUFF_TIMER = 0x24,
    PUFF_LAST_VIEW_X = 0x30,
    PUFF_LAST_FOREGROUND_X = 0x32
};

#define PUFF_PRIORITY 0x300u             /* behind Sonic */
#define PUFF_HALF_WIDTH 16u
#define PUFF_HEIGHT 32u

/* Each frame's tiles in VRAM, set as the puff's art tile, and the one piece
 * every frame draws: 4x4 tiles on palette line 1, in the ROM's mappings
 * layout (y, size, tile word, x word), the puff's bottom centre at the
 * object's position. */
static const uint16_t frame_tile[DCRSDK_SAND_PUFF_FRAMES] = {
    0x5b8, 0x5c8, 0x694, 0x6a4, 0x79c, 0x7ac, 0x7df, 0x7ef
};
static const uint8_t puff_piece[6] = { 0xe0, 0x0f, 0x20, 0x00, 0xff, 0xf0 };

static int puff_ran;                     /* a puff ran this frame */
static int art_written;                  /* the frames are in VRAM */

int dcrsdk_sand_puff_pieces(const uint8_t *object, const uint8_t **pieces, unsigned *count)
{
    unsigned frame = object[OBJECT_FRAME];
    if (s3k_be32(object + OBJECT_MAPPINGS) != DCRSDK_MAPPINGS_SAND_PUFF || frame >= DCRSDK_SAND_PUFF_FRAMES)
        return 0;
    *pieces = puff_piece;
    *count = 1;
    return 1;
}

S3kResult dcrsdk_sand_puff_spawn(S3kMemory *memory, uint16_t x, uint16_t y)
{
    uint32_t address;
    uint16_t counter;
    int found;
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_SAND_PUFFS))
        return S3K_OK;
    TRY(s3k_allocate_object(memory, &address, &counter, &found));
    if (!found)
        return S3K_OK;
    uint8_t *puff = RAM(memory, address);
    s3k_put32(puff, DCRSDK_OBJECT_SAND_PUFF);
    s3k_put32(puff + OBJECT_MAPPINGS, DCRSDK_MAPPINGS_SAND_PUFF);
    s3k_put16(puff + OBJECT_PRIORITY, PUFF_PRIORITY);
    puff[OBJECT_WIDTH] = PUFF_HALF_WIDTH;
    puff[OBJECT_HEIGHT] = PUFF_HEIGHT;
    s3k_put16(puff + OBJECT_X, x);
    s3k_put16(puff + OBJECT_Y, y);
    s3k_put16(puff + OBJECT_ART_TILE, frame_tile[0]);
    puff[PUFF_TIMER] = dcrsdk_sand_puff_frame_lengths[0];
    s3k_put16(puff + PUFF_LAST_VIEW_X, ram_word(memory, S3K_RAM_CAMERA_X));
    s3k_put16(puff + PUFF_LAST_FOREGROUND_X, ram_word(memory, S3K_RAM_AIZ_FG_1));
    return S3K_OK;
}

S3kResult dcrsdk_sand_puff(S3kMemory *memory, uint32_t address)
{
    uint8_t *puff = RAM(memory, address);
    uint16_t view_x = s3k_be16(puff + PUFF_LAST_VIEW_X);
    uint16_t foreground_x = s3k_be16(puff + PUFF_LAST_FOREGROUND_X);
    int moved = dcrsdk_scenery_moved(memory, &view_x, &foreground_x);
    s3k_put16(puff + PUFF_LAST_VIEW_X, view_x);
    s3k_put16(puff + PUFF_LAST_FOREGROUND_X, foreground_x);
    s3k_put16(puff + OBJECT_X, (uint16_t)(s3k_be16(puff + OBJECT_X) - moved));

    if (--puff[PUFF_TIMER] == 0) {
        if (++puff[OBJECT_FRAME] >= DCRSDK_SAND_PUFF_FRAMES)
            return s3k_delete_sprite(memory, address);
        s3k_put16(puff + OBJECT_ART_TILE, frame_tile[puff[OBJECT_FRAME]]);
        puff[PUFF_TIMER] = dcrsdk_sand_puff_frame_lengths[puff[OBJECT_FRAME]];
    }
    puff_ran = 1;
    return s3k_draw_sprite(memory, address);
}

S3kResult dcrsdk_sand_puff_upload(S3kVdp *vdp)
{
    if (!puff_ran) {
        art_written = 0;                 /* the gaps may be used again until the next puff */
        return S3K_OK;
    }
    puff_ran = 0;
    if (art_written)
        return S3K_OK;
    for (unsigned i = 0; i < DCRSDK_SAND_PUFF_FRAMES; i++)
        TRY(dcrsdk_vram_write_tiles(vdp, frame_tile[i], dcrsdk_sand_puff_tiles[i], DCRSDK_SAND_PUFF_TILES));
    art_written = 1;
    return S3K_OK;
}

#else
typedef int dcrsdk_sand_puff_unused;
#endif
