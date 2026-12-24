/* Tongara's DCRSDK Extras: the options screen's ticker (DCRSDK_OPTIONS_TICKER).
 *
 * As Atomic Runner 35 and Blue Sphere 32Y have it: a line about the option the
 * cursor is on, running right to left a pixel a frame along a band across the
 * bottom of the screen, and coming round again after a gap. A new option's
 * line starts from the right edge.
 *
 * The band is lines 204 to 219, with the letters on row 26 in its middle,
 * darkened by the console's own shadow: a line interrupt turns shadow and
 * highlight on at line 204 and off again at 220 (dcrsdk_ticker_band_line),
 * four lines above the bottom so that interrupt still comes inside the frame.
 * Everything there that is not in front is shadowed. src/dcrsdk_line_shadow.c lets the port show that.
 *
 * The letters are sprites, in front, so they are not darkened: tiles nothing
 * on this screen uses (LETTER_TILE on, between the two planes), shown by
 * sprites of four tiles across the whole width: ten at 4:3, fourteen when
 * WIDESCREEN widens the picture to 424 (dcrsdk_view_margin), so the line runs
 * from edge to edge either way. Each frame the part of the line on the screen
 * is drawn into those tiles in the screen's own font, read from VRAM. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_OPTIONS_TICKER

#include <string.h>

#define BAND_TOP 204u                    /* half a row above row 26 */
#define BAND_LINES 16u
#define LETTERS_TOP (BAND_TOP + 4u)
#define LETTER_TILE 0x680u               /* VRAM $D000, between the planes */
#define SPRITE_TILES 4u                  /* each sprite four tiles wide */
#define SPRITE_PIXELS (SPRITE_TILES * 8u)
#define SPRITE_MOST 14u                  /* across 424 pixels, WIDESCREEN's width */
#define LETTER_TILES (SPRITE_MOST * SPRITE_TILES)
#define SPRITE_FOUR_WIDE 0x0cu
#define SPRITE_IN_FRONT 0x8000u
#define SPRITE_OFFSET 128u               /* sprite coordinates start 128 pixels off the screen */
#define SCREEN_PIXELS 320
#define SCROLL_GAP 96                    /* pixels from the line's end to its return */

#define LINE_INTERRUPTS_ON 0x8014u       /* register 0, as the options screen sets it, with bit 4 */
#define LINE_INTERRUPTS_OFF 0x8004u
#define COUNTER 0x8a00u                  /* register 10: lines to the next line interrupt, less one */
#define COUNTER_OFF 0x8affu
#define MODE_4 0x8c00u                   /* register 12 */
#define SHADOW_MODE 0x08u

static struct {
    const char *text;
    int x;                               /* where the line starts, from the screen's left */
    uint32_t old_handler;
    uint16_t old_counter;
} ticker;

/* The band's line interrupt: shadow on at its top, off again at its bottom. */
S3kResult dcrsdk_ticker_band_line(S3kVdp *vdp)
{
    uint8_t mode = vdp->registers[12];
    if (!(mode & SHADOW_MODE)) {
        TRY(s3k_vdp_control_write(vdp, (uint16_t)(MODE_4 | mode | SHADOW_MODE)));
        return s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (BAND_LINES - 1u)));
    }
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(MODE_4 | (mode & ~SHADOW_MODE))));
    /* Ready for the next frame's band: the counter starts again from this
     * between frames, whichever vertical interrupt the screen runs. */
    return s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (BAND_TOP - 1u)));
}

/* Called as each page is drawn, with the selected option's line. Its first
 * frame is drawn at once, so the letters' tiles never show what VRAM held
 * there before, while the screen fades in. A line already running carries on
 * from where it was (the screen redrawn for SCREEN TYPE or WIDESCREEN); a new
 * line starts from the right edge (dcrsdk_ticker_frame). */
S3kResult dcrsdk_ticker_start(S3kVdp *vdp, const char *text)
{
    S3kMemory *memory = vdp->memory;
    if (s3k_be32(RAM(memory, S3K_RAM_H_INT_ADDRESS)) != DCRSDK_TICKER_BAND_LINE) {
        ticker.old_handler = s3k_be32(RAM(memory, S3K_RAM_H_INT_ADDRESS));   /* again on each page: kept once */
        ticker.old_counter = ram_word(memory, S3K_RAM_H_INT_COUNTER_COMMAND);
    }
    s3k_put32(RAM(memory, S3K_RAM_H_INT_ADDRESS), DCRSDK_TICKER_BAND_LINE);
    s3k_put16(RAM(memory, S3K_RAM_H_INT_COUNTER_COMMAND), (uint16_t)(COUNTER | (BAND_TOP - 1u)));
    TRY(dcrsdk_ticker_frame(vdp, text));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (BAND_TOP - 1u))));
    return s3k_vdp_control_write(vdp, LINE_INTERRUPTS_ON);
}

/* A pixel of a character, from the screen's font in VRAM. */
static unsigned glyph_pixel(const S3kVdp *vdp, char c, unsigned row, unsigned column)
{
    const uint8_t *glyph = vdp->vram + dcrsdk_options_font_tile(c) * TILE_BYTES;
    return (glyph[row * 4u + column / 2u] >> (column & 1u ? 0 : 4)) & 15u;
}

/* The letters' sprites, from the picture's left edge (left of the screen's 320
 * by the margin) across its whole width; the rest of the most are hidden. */
static unsigned place_sprites(S3kMemory *memory, int margin)
{
    uint8_t *sprite = RAM(memory, S3K_RAM_SPRITE_TABLE);
    unsigned count = (SCREEN_PIXELS + 2u * (unsigned)margin + SPRITE_PIXELS - 1u) / SPRITE_PIXELS;
    memset(sprite, 0, SPRITE_MOST * 8u);
    for (unsigned i = 0; i < count; i++, sprite += 8) {
        s3k_put16(sprite, (uint16_t)(SPRITE_OFFSET + LETTERS_TOP));
        sprite[2] = SPRITE_FOUR_WIDE;
        sprite[3] = (uint8_t)(i + 1u < count ? i + 1u : 0u);   /* the link to the next */
        s3k_put16(sprite + 4, (uint16_t)(SPRITE_IN_FRONT | (LETTER_TILE + i * SPRITE_TILES)));
        s3k_put16(sprite + 6, (uint16_t)((int)SPRITE_OFFSET - margin + (int)(i * SPRITE_PIXELS)));
    }
    return count;
}

/* The part of the line now on the screen, into the letters' tiles. Each frame,
 * so turning WIDESCREEN on or off on the options screen takes effect at once. */
S3kResult dcrsdk_ticker_frame(S3kVdp *vdp, const char *text)
{
    static uint8_t tiles[LETTER_TILES * TILE_BYTES];
    int margin = (int)dcrsdk_view_margin(vdp->memory);
    unsigned count = place_sprites(vdp->memory, margin);
    if (!text)
        text = "";
    if (text != ticker.text) {
        ticker.text = text;
        ticker.x = SCREEN_PIXELS + margin;           /* a new line starts from the right edge */
    }
    int width = (int)strlen(text) * 8, period = width + SCROLL_GAP;
    if (--ticker.x <= -period - margin)
        ticker.x += period;
    memset(tiles, 0, sizeof tiles);
    for (int x = -margin; x < SCREEN_PIXELS + margin; x++) {
        int along = x - ticker.x;
        if (along < 0 || along % period >= width)
            continue;
        along %= period;
        unsigned across = (unsigned)(x + margin);   /* from the picture's left edge, never negative */
        uint8_t *out = tiles + across / 8u * TILE_BYTES;
        for (unsigned row = 0; row < 8; row++) {
            unsigned pixel = glyph_pixel(vdp, text[along / 8], row, (unsigned)along % 8u);
            out[row * 4u + across % 8u / 2u] |= (uint8_t)(pixel << ((across & 1u) ? 0 : 4));
        }
    }
    return dcrsdk_vram_write_tiles(vdp, LETTER_TILE, tiles, count * SPRITE_TILES);
}

/* Dreamcast port: a still line in the middle of the band, NOW SAVING while the
 * options are written to the VMU, in the same letters as the running line. */
S3kResult dcrsdk_ticker_notice(S3kVdp *vdp, const char *text)
{
    static uint8_t tiles[LETTER_TILES * TILE_BYTES];
    int margin = (int)dcrsdk_view_margin(vdp->memory);
    unsigned count = place_sprites(vdp->memory, margin);
    int width = (int)strlen(text) * 8, start = (SCREEN_PIXELS - width) / 2;
    memset(tiles, 0, sizeof tiles);
    for (int along = 0; along < width; along++) {
        unsigned across = (unsigned)(start + along + margin);
        uint8_t *out = tiles + across / 8u * TILE_BYTES;
        for (unsigned row = 0; row < 8; row++) {
            unsigned pixel = glyph_pixel(vdp, text[along / 8], row, (unsigned)along % 8u);
            out[row * 4u + across % 8u / 2u] |= (uint8_t)(pixel << ((across & 1u) ? 0 : 4));
        }
    }
    ticker.text = NULL;                  /* whatever runs next starts afresh */
    return dcrsdk_vram_write_tiles(vdp, LETTER_TILE, tiles, count * SPRITE_TILES);
}

S3kResult dcrsdk_ticker_stop(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    memset(RAM(memory, S3K_RAM_SPRITE_TABLE), 0, SPRITE_MOST * 8u);
    ticker.text = NULL;                  /* the next time, the line starts afresh */
    s3k_put32(RAM(memory, S3K_RAM_H_INT_ADDRESS), ticker.old_handler);
    s3k_put16(RAM(memory, S3K_RAM_H_INT_COUNTER_COMMAND), ticker.old_counter);
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(MODE_4 | (vdp->registers[12] & ~SHADOW_MODE))));
    TRY(s3k_vdp_control_write(vdp, COUNTER_OFF));
    return s3k_vdp_control_write(vdp, LINE_INTERRUPTS_OFF);
}

#else
typedef int dcrsdk_ticker_unused;
#endif
