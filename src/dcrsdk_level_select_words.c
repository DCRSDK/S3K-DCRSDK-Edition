/* TONGARA-EXTRAS: the DCRSDK Edition's level select, each line at a height of its own.
 *
 * The original's words are tiles of a font on the plane's rows, 8 dots apart, and with HALFWAY POINT, BONUS 3, ENDING, CREDITS
 * and SOUNDS added there are not rows enough to keep every line clear of the next. So here the words are drawn, a dot at a time,
 * into tiles of their own that cover both columns, each line where `lines` puts it, with as much room above the first as under
 * the last. The words still come from the map the level select builds (level_select.c, dcrsdk_sound_test.c); only where they are
 * shown is decided here.
 *
 * HALFWAY POINT is listed only while LAUNCH BASE ENDING is ORIGINS: there are then 7 dots between a line and the next, not 8.
 * Without it all is as on the rows, half a row up, but for CREDITS, BONUS and SPECIAL STAGE, 6 dots apart from ENDING down.
 *
 * The highlight is colours 9, 14 and 15 of the words' own palette line, unused before, given the original's highlight's colours. */
#include "dcrsdk_internal.h"
#include "s3k_rom_symbols.h"
#include <string.h>

#if DCRSDK_LEVEL_SELECT_WORDS

enum {
    ROW_CELLS = 40, ROWS = 28,
    LEFT = 3, RIGHT = 22, COLUMNS = 38 - LEFT,   /* the columns' first cells, and the cells covered */
    NAME_CELLS = 15,                             /* a name; its act number, or MUSIC's second star, is the cell after */
    NUMBER_AT = 13,                              /* MUSIC's and SOUNDS' number, from the name's start */
    CHARACTER_CELL = 14, CHARACTER_Y = 20,       /* the character's number, under ANGEL ISLAND */
    FIRST_TILE = 0x100, PLANE_A = 0xc000, DIGIT_0 = 0x10,
    HIGHLIGHT = 8,                               /* added to a colour */
    HALFWAY = DCRSDK_HALFWAY_LINE, BONUS = 28, BONUS_3 = 0x30, MUSIC = 0x20, SOUNDS = 0x21,
#if DCRSDK_BONUS_GUMBALL
    BONUS_ROWS = 3,
#else
    BONUS_ROWS = 2,
#endif
    MUSHROOM_HILL = 12, SANDOPOLIS = 16
};

/* A name and the rows with it: the level select's number for the first, how many, where they are in the map with HALFWAY POINT
 * listed, and their height with it and without it (0: not listed) */
typedef struct { uint8_t line, rows, column, map_row, y, y_without; } Line;
static const Line lines[] = {
    {  0, 2, LEFT,   1,   4,   4 }, {  2, 2, LEFT,   4,  27,  28 }, {  4, 2, LEFT,   7,  50,  52 },
    {  6, 2, LEFT,  10,  73,  76 }, {  8, 2, LEFT,  13,  96, 100 }, { 10, 2, LEFT,  16, 119, 124 },
    { HALFWAY, 1, LEFT, 18, 138, 0 },
    { MUSHROOM_HILL, 2, LEFT, 20, 157, 148 }, { 14, 2, LEFT, 23, 180, 172 }, { SANDOPOLIS, 2, LEFT, 26, 203, 196 },
    { 18, 2, RIGHT,  1,   4,   4 }, { 20, 2, RIGHT,  4,  27,  28 }, { 22, 2, RIGHT,  7,  50,  52 },
    { 24, 2, RIGHT, 10,  73,  76 }, { 26, 2, RIGHT, 13,  96, 100 },
    { 0x22, 1, RIGHT, 16, 119, 124 }, { 0x23, 1, RIGHT, 17, 134, 138 },                    /* ENDING, CREDITS */
    { BONUS, BONUS_ROWS, RIGHT, 19, 149, 152 }, { 30, 2, RIGHT, 20 + BONUS_ROWS, 180, 182 },   /* BONUS, SPECIAL STAGE */
    { MUSIC, 1, RIGHT, 23 + BONUS_ROWS, 203, 204 }, { SOUNDS, 1, RIGHT, 24 + BONUS_ROWS, 211, 212 },
};
enum { LINE_COUNT = sizeof lines / sizeof lines[0] };

static uint8_t words[ROWS * COLUMNS][TILE_BYTES];
static uint8_t changed[ROWS * COLUMNS];
static int shown, halfway;                       /* the level select on the screen is this one; HALFWAY POINT is listed */

/* A line as it is now: 0 if it is not listed */
static int find(unsigned index, Line *line)
{
    *line = lines[index];
    if (!halfway) {
        line->y = line->y_without;
        if (line->line >= MUSHROOM_HILL && line->line <= SANDOPOLIS)
            line->map_row--;
    }
    return line->y != 0;
}

/* One of the font's tiles, at a cell across and a dot down */
static void put(const S3kVdp *vdp, unsigned column, unsigned y, unsigned font_tile, unsigned highlight)
{
    const uint8_t *from = vdp->vram + (font_tile & 0x7ffu) * TILE_BYTES;
    for (unsigned dot = 0; dot < 8u; dot++) {
        const unsigned tile = (y + dot) / 8u * COLUMNS + column - LEFT;
        uint8_t *to = words[tile] + (y + dot) % 8u * 4u;
        for (unsigned i = 0; i < 4u; i++) {
            const unsigned pair = font_tile ? from[dot * 4u + i] : 0u;
            to[i] = (uint8_t)(pair | (pair & 0xf0u ? highlight << 4 : 0u) | (pair & 0x0fu ? highlight : 0u));
        }
        changed[tile] = 1;
    }
}

static void put_number(const S3kVdp *vdp, unsigned column, unsigned y, unsigned value, unsigned highlight)
{
    for (unsigned i = 0; i < 2u; i++) {
        const unsigned digit = i ? value & 15u : value >> 4 & 15u;
        put(vdp, column + i, y, DIGIT_0 + digit + (digit >= 10u ? 4u : 0u), highlight);   /* the letters come after a gap */
    }
}

/* cells of a row of a line, from the map */
static void put_cells(const S3kVdp *vdp, const Line *line, unsigned row, unsigned from, unsigned count, unsigned highlight)
{
    const uint8_t *map = vdp->memory->ram + ((line->map_row + row) * ROW_CELLS + line->column) * 2u;
    for (unsigned i = from; i < from + count; i++)
        put(vdp, line->column + i, line->y + row * 8u, s3k_be16(map + i * 2u), highlight);
    if (line->line == MUSIC || line->line == SOUNDS)
        put_number(vdp, line->column + NUMBER_AT, line->y, dcrsdk_sound_test_number(vdp->memory, line->line == MUSIC), highlight);
}

/* The tiles drawn on since last time go to video memory */
static S3kResult show(S3kVdp *vdp)
{
    for (unsigned tile = 0; tile < ROWS * COLUMNS; tile++) {
        if (changed[tile] && memcmp(vdp->vram + (FIRST_TILE + tile) * TILE_BYTES, words[tile], TILE_BYTES))
            TRY(dcrsdk_vram_write_tiles(vdp, FIRST_TILE + tile, words[tile], 1u));
        changed[tile] = 0;
    }
    return S3K_OK;
}

/* As the screen is set up, once its map is built and its palette loaded: every line, and the plane's cells for them */
S3kResult dcrsdk_level_select_words(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    Line line;
    shown = dcrsdk_edition_on(memory);
    halfway = dcrsdk_level_select_halfway(memory);
    if (!shown)
        return S3K_OK;
    memset(words, 0, sizeof words);
    memset(changed, 1, sizeof changed);
    for (unsigned i = 0; i < LINE_COUNT; i++)
        if (find(i, &line))
            for (unsigned row = 0; row < line.rows; row++)
                put_cells(vdp, &line, row, 0, NAME_CELLS + 1u, 0);
    TRY(show(vdp));
    for (unsigned row = 0; row < ROWS; row++) {
        const unsigned address = PLANE_A + row * 128u;
        TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
        TRY(s3k_vdp_control_write(vdp, (uint16_t)(address >> 14)));
        for (unsigned column = 0; column < ROW_CELLS; column++)
            TRY(s3k_vdp_data_write(vdp, (uint16_t)(column < LEFT || column >= LEFT + COLUMNS ? 0u
                                                   : FIRST_TILE + row * COLUMNS + column - LEFT)));
    }
    uint8_t *palette = RAM(memory, S3K_RAM_TARGET_PALETTE);
    static const uint8_t colours[] = { 1, 6, 7 };                /* the font's */
    for (unsigned i = 0; i < sizeof colours; i++)
        memcpy(palette + (colours[i] + HIGHLIGHT) * 2u, palette + 0x60u + colours[i] * 2u, 2u);
    return S3K_OK;
}

int dcrsdk_level_select_words_shown(void)
{
    return shown;
}

/* A line, highlighted or not, and the character's number, highlighted on the lines where C changes it */
S3kResult dcrsdk_level_select_words_mark(S3kVdp *vdp, unsigned chosen, unsigned character, int highlighted)
{
    const unsigned highlight = highlighted ? HIGHLIGHT : 0u;
    put_number(vdp, CHARACTER_CELL, CHARACTER_Y, character, chosen == MUSIC || chosen == SOUNDS ? 0u : highlight);
    for (unsigned i = 0; i < LINE_COUNT; i++) {
        Line line;
        if (!find(i, &line))
            continue;
        const int bonus_3 = chosen == BONUS_3 && line.line == BONUS;
        const unsigned row = bonus_3 ? 2u : chosen - line.line;
        if (row >= line.rows || (row == 2u && !bonus_3))        /* (the line numbered after BONUS 2 is SPECIAL STAGE) */
            continue;
        put_cells(vdp, &line, 0, 0, NAME_CELLS, highlight);
        put_cells(vdp, &line, row, NAME_CELLS, 1u, highlight);
    }
    return highlighted ? show(vdp) : S3K_OK;
}
#endif
