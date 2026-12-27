/* TONGARA-EXTRAS: CREDITS, the third choice on the first menu (src/edition_menu.c): who made the
 * DCRSDK Edition, over the DARE logo, with its own song.
 *
 * It is drawn as the console would: the picture on the planes in shadow (half brightness), the
 * words as sprites of high priority, which shadow leaves alone, so the picture stays evenly dark
 * behind them. The words are in the options screen's font. The picture is made by
 * tools/build_credits_art.py from assets/credits.
 *
 * And the screen for finishing the game with all 14 Emeralds, over the team's picture, which says the
 * cheats are unlocked and unlocks them. It is in the special stage results' letters, with the sound
 * of their "now can be Super" message; it comes once, after the ending, before the Sega screen, or as
 * the game next starts if it was switched off in between. */
#include "dcrsdk_internal.h"
#include <string.h>

#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
#include "dcrsdk_art_dare.inc"
#include "dcrsdk_art_team.inc"
#if DCRSDK_SPLASH_SCREEN
#include "dcrsdk_art_splash.inc"
#endif
#include "s3k_ss_e.h"

#define PLANE_A 0xc000u
#define PLANE_B 0xe000u
#define PLANE_ROW_BYTES 128u
#define TEXT_TILES 0x2c0u                /* after either picture's tiles */
#define TEXT_LINE 3u                     /* the words' palette line */
#define TEXT_PRIORITY 0x8000u
#define FONT_SHADOW 1u                   /* the font's own colour for its letters' shadow; the rest are the letters */
#define SPRITE_CELLS 4u
#define SPRITES 80u
#define SCREEN_WIDTH 320u

#if defined(_arch_dreamcast)
#define PORT_NAME "DC"
#elif defined(__3DS__)
#define PORT_NAME "3DS"
#elif defined(__SWITCH__)
#define PORT_NAME "SWITCH"
#elif defined(GEKKO)
#define PORT_NAME "GC"
#else
#define PORT_NAME "PC"
#endif

enum { WHITE = 1, YELLOW = 3, BLUE = 5 };   /* each two colours of the words' line: letters, then shadow */
static const uint16_t text_palette[16] = { 0, 0xeee, 0x444, 0x0ee, 0x046, 0xea6, 0x620 };

typedef struct { uint8_t y, colour; const char *text; } CreditLine;
static const CreditLine credit_lines[] = {
    { 8, WHITE, "SONIC THE HEDGEHOG 3 & KNUCKLES" },
    { 16, WHITE, "DCRSDK EDITION V1.0.1 (2026.12.27)" },
    { 36, BLUE, PORT_NAME " PORT CREDITS" },
    { 56, YELLOW, "PROJECT LEAD" },
    { 64, WHITE, "DCRSDK" },
    { 84, YELLOW, "EXTRAS/CLEANUP/CREDITS BGM" },
    { 92, WHITE, "PETER O'HANLON (TONGARA)" },
    { 112, YELLOW, "D.A.R.E CHAIRMAN" },
    { 120, WHITE, "JNMARTIN84" },
    { 140, YELLOW, "SPECIAL THANKS" },
    { 148, WHITE, "AEROSOL" },
    { 156, WHITE, "GOLD LIGHTNING" },
    { 164, WHITE, "ICLOUDIUS (S3 STYLE SURF SPRITES)" },
    { 172, WHITE, "SONIC RETRO" },
    { 180, WHITE, "SPRITER'S RESOURCE" },
    { 200, YELLOW, "AND MOST IMPORTANTLY" },
    { 208, WHITE, "YOU, THE PLAYER!" },
};

static S3kResult vram_at(S3kVdp *vdp, unsigned address)
{
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    return s3k_vdp_control_write(vdp, (uint16_t)(address >> 14));
}

/* A character of the font in VRAM as a tile of its own at to, in colours colour and colour + 1 */
static S3kResult put_character(S3kVdp *vdp, char c, unsigned to, unsigned colour)
{
    uint8_t tile[TILE_BYTES];
    if (c == ' ')
        memset(tile, 0, sizeof tile);
    else
        memcpy(tile, vdp->vram + dcrsdk_options_font_tile(c) * TILE_BYTES, sizeof tile);
    for (unsigned i = 0; i < TILE_BYTES; i++) {
        unsigned high = tile[i] >> 4, low = tile[i] & 15u;
        high = high == FONT_SHADOW ? colour + 1u : high ? colour : 0u;
        low = low == FONT_SHADOW ? colour + 1u : low ? colour : 0u;
        tile[i] = (uint8_t)(high << 4 | low);
    }
    TRY(vram_at(vdp, to * TILE_BYTES));
    for (unsigned i = 0; i < TILE_BYTES; i += 2u)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(tile + i)));
    return S3K_OK;
}

/* A line's character so many places from the left of the line it is drawn with: a space where it has none */
static char character_at(const char *text, unsigned indent, unsigned at)
{
    return text && at >= indent && at - indent < strlen(text) ? text[at - indent] : ' ';
}

/* The line right under this one, if the same sprites can hold it: one row down, in the same colour, no longer, and its
 * characters centred straight under this one's */
static const char *line_under(const CreditLine *line, const CreditLine *next)
{
    size_t length = strlen(line->text), under = strlen(next->text);
    int fits = next->y == line->y + 8u && next->colour == line->colour && under <= length && !((length - under) & 1u);
    return fits ? next->text : NULL;
}

/* A line's words, centred, as sprites up to four characters wide, and two high where there are words of the line under
 * it (NULL: none). A space between two words in the same sprite is an empty tile (fewer sprites: the table holds 80);
 * others are left out */
static S3kResult put_line(S3kVdp *vdp, const CreditLine *line, const char *under, unsigned *tile, unsigned *sprites)
{
    unsigned length = (unsigned)strlen(line->text), left = (SCREEN_WIDTH - 8u * length) / 2u;
    unsigned indent = under ? (length - (unsigned)strlen(under)) / 2u : 0;
    for (unsigned at = 0; at < length;) {
        if (line->text[at] == ' ' && character_at(under, indent, at) == ' ') {
            at++;
            continue;
        }
        unsigned cells = 0, rows = 1;
        for (unsigned i = 0; i < SPRITE_CELLS && at + i < length; i++) {
            int below = character_at(under, indent, at + i) != ' ';
            if (below)
                rows = 2;
            if (below || line->text[at + i] != ' ')
                cells = i + 1u;
        }
        for (unsigned i = 0; i < cells; i++) {       /* a sprite's tiles go down, then across */
            TRY(put_character(vdp, line->text[at + i], *tile + i * rows, line->colour));
            if (rows == 2)
                TRY(put_character(vdp, character_at(under, indent, at + i), *tile + i * rows + 1u, line->colour));
        }
        if (*sprites == SPRITES)
            return S3K_BAD_ARGUMENT;
        uint8_t *sprite = RAM(vdp->memory, S3K_RAM_SPRITE_TABLE) + 8u * *sprites;
        s3k_put16(sprite, (uint16_t)(line->y + 128u));
        sprite[2] = (uint8_t)((cells - 1u) << 2 | (rows - 1u));
        sprite[3] = (uint8_t)(++*sprites);
        s3k_put16(sprite + 4, (uint16_t)(TEXT_PRIORITY | TEXT_LINE << 13 | *tile));
        s3k_put16(sprite + 6, (uint16_t)(left + 8u * at + 128u));
        *tile += cells * rows;
        at += cells;
    }
    return S3K_OK;
}

static S3kResult put_map(S3kVdp *vdp, unsigned plane, const uint16_t *map)
{
    for (unsigned row = 0; row < 28u; row++) {
        TRY(vram_at(vdp, plane + row * PLANE_ROW_BYTES));
        for (unsigned column = 0; column < 40u; column++)
            TRY(s3k_vdp_data_write(vdp, *map++));
    }
    return S3K_OK;
}

/* The display off, everything cleared, 320 across with shadow on */
static S3kResult begin(S3kGameHost *host)
{
    S3kVdp *vdp = host->vdp;
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x8100u | (vdp->registers[1] & 0xbfu))));
    TRY(s3k_clear_display_data(vdp, host->bus, host->bus_user));
    static const uint16_t setup[] = { 0x8004, 0x8230, 0x8407, 0x8700, 0x8c89, 0x9001, 0x8b00 };
    for (unsigned i = 0; i < sizeof setup / sizeof *setup; i++)
        TRY(s3k_vdp_control_write(vdp, setup[i]));
    s3k_dma_queue_init(vdp->memory);
    memset(RAM(vdp->memory, S3K_RAM_SPRITE_TABLE), 0, SPRITES * 8u);
    return S3K_OK;
}

typedef struct {
    const uint8_t *tiles;
    unsigned size;
    const uint16_t *map_b, *map_a, (*palette)[16];
} Picture;

/* The sprites' end, the picture and the palettes: after the words, which may be made from what it covers */
static S3kResult finish(S3kVdp *vdp, unsigned sprites, const Picture *picture, const uint16_t *words)
{
    S3kMemory *memory = vdp->memory;
    RAM(memory, S3K_RAM_SPRITE_TABLE)[8u * (sprites - 1u) + 3u] = 0;   /* the last ends the list */
    *RAM(memory, S3K_RAM_SPRITES_DRAWN) = (uint8_t)sprites;
    TRY(vram_at(vdp, 0));
    for (unsigned i = 0; i < picture->size; i += 2u)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(picture->tiles + i)));
    TRY(put_map(vdp, PLANE_B, picture->map_b));
    TRY(put_map(vdp, PLANE_A, picture->map_a));
    uint8_t *palette = RAM(memory, S3K_RAM_NORMAL_PALETTE);
    for (unsigned line = 0; line < 4u; line++)
        for (unsigned i = 0; i < 16u; i++)
            s3k_put16(palette + (line * 16u + i) * 2u, line == TEXT_LINE ? words[i] : picture->palette[line][i]);
    return S3K_OK;
}

static S3kResult draw_credits(S3kGameHost *host)
{
    static const Picture dare = { dare_tiles, sizeof dare_tiles, dare_map_b, dare_map_a, dare_palette };
    S3kVdp *vdp = host->vdp;
    TRY(begin(host));
    TRY(dcrsdk_options_load_font(vdp));
    unsigned tile = TEXT_TILES, sprites = 0;
    const unsigned lines = sizeof credit_lines / sizeof *credit_lines;
    for (unsigned i = 0; i < lines; i++) {
        const char *under = i + 1u < lines ? line_under(&credit_lines[i], &credit_lines[i + 1u]) : NULL;
        TRY(put_line(vdp, &credit_lines[i], under, &tile, &sprites));
        if (under)
            i++;                         /* drawn with the line over it */
    }
    return finish(vdp, sprites, &dare, text_palette);
}

#define WARP_OVER 60u                    /* frames after the fade in: the first menu's warp has ended by then */

/* Shows the credits until a button is pressed. Comes with the screen black, and leaves it black. */
S3kResult dcrsdk_credits_screen(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    int released = 0;
    TRY(draw_credits(host));
    TRY(dcrsdk_play_credits_screen_song(host));
    TRY(dcrsdk_fade_from_black(host, 0));
    for (unsigned frame = 0;; frame++) {
        if (frame == WARP_OVER)
            dcrsdk_warp_under_load = 0;
        *RAM(memory, S3K_RAM_VINT_ROUTINE) = 2;
        TRY(s3k_game_wait_vsync(host, memory));
        uint8_t held = (uint8_t)(*RAM(memory, S3K_RAM_CTRL_1) | *RAM(memory, S3K_RAM_CTRL_2));
        uint8_t pressed = (uint8_t)(*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED));
        if (!held)
            released = 1;                /* the press that opened it, let go */
        if (released && (pressed & (S3K_PAD_A | S3K_PAD_B | S3K_PAD_C | S3K_PAD_START)))
            break;
    }
    dcrsdk_warp_under_load = 0;
    TRY(s3k_play_music(memory, S3K_SOUND_CMD_FADE_OUT, host->bus, host->bus_user));
    return s3k_pal_fade_out(memory, S3K_FADE_TO_BLACK, s3k_game_wait_vsync, host);
}

#if DCRSDK_SPLASH_SCREEN
/* ---- the splash screen --------------------------------------------------------------------------- */
#define SPLASH_BLACK 21u                 /* black first, while a window opens */
#define SPLASH_FADE 22u                  /* the game's own fade's steps, */
#define SPLASH_IN 1u                     /* and the frames each takes, in */
#define SPLASH_OUT 1u                    /* and out */
#define SPLASH_FRAMES 205u               /* from the start of the sound to where it ends, and the fade out begins */

/* A frame of it: *skip set by a button pressed */
static S3kResult splash_frame(S3kGameHost *host, int *skip)
{
    S3kMemory *memory = host->vdp->memory;
    *RAM(memory, S3K_RAM_VINT_ROUTINE) = 2;
    TRY(s3k_game_wait_vsync(host, memory));
    uint8_t pressed = (uint8_t)(*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED));
    if (pressed & (S3K_PAD_A | S3K_PAD_B | S3K_PAD_C | S3K_PAD_START))
        *skip = 1;
    return S3K_OK;
}

/* The DARE picture: it fades in with its sound, stays while that plays, and fades out as it ends. A button
 * goes straight to the fade out. Only as the game starts, not when the first menu comes again. */
S3kResult dcrsdk_splash_screen(S3kGameHost *host)
{
    static const Picture picture = { splash_tiles, sizeof splash_tiles, splash_map_b, splash_map_a, splash_palette };
    static int shown;
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    int skip = 0;
    if (shown)
        return S3K_OK;
    shown = 1;
    dcrsdk_widescreen_edition_menu(1);
    TRY(begin(host));
    TRY(s3k_vdp_control_write(vdp, 0x8c81));       /* not in shadow, as the CREDITS screen's is */
    TRY(finish(vdp, 1, &picture, splash_palette[TEXT_LINE]));
    memcpy(RAM(memory, S3K_RAM_TARGET_PALETTE), RAM(memory, S3K_RAM_NORMAL_PALETTE), 128);
    s3k_put16(RAM(memory, S3K_RAM_FADE_INFO), 0x3fu);
    TRY(s3k_pal_fill_black(memory));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x8100u | vdp->registers[1] | 0x40u)));
    for (unsigned frame = 0; frame < SPLASH_BLACK; frame++)
        TRY(splash_frame(host, &skip));
    dcrsdk_splash_sound(1);
    for (unsigned frame = 0; frame < SPLASH_FRAMES && !skip; frame++) {
        TRY(splash_frame(host, &skip));
        if (frame < SPLASH_IN * SPLASH_FADE && !(frame % SPLASH_IN))
            TRY(s3k_pal_step(memory, S3K_FADE_FROM_BLACK));
    }
    dcrsdk_splash_sound(0);
    s3k_put16(RAM(memory, S3K_RAM_FADE_INFO), 0x3fu);
    for (unsigned frame = 0; frame < SPLASH_OUT * SPLASH_FADE; frame++) {
        TRY(splash_frame(host, &skip));
        if (!(frame % SPLASH_OUT))
            TRY(s3k_pal_step(memory, S3K_FADE_TO_BLACK));
    }
    return S3K_OK;
}
#endif

/* ---- all 14 Emeralds --------------------------------------------------------------------------- */
#define JINGLE 0x68u                     /* sfx_Perfect, as the "now can be Super" message comes in */
#define HOLD_FRAMES (10u * 60u)
#define SKIP_AFTER 60u                   /* Start ends it from here on */
#define LETTERS 0x523u                   /* the results' letters' first tile there */
#define LETTER_ROWS 16u
#define MADE_WIDTH 24u
#define WIDE_SPRITE 32u

/* Where each letter is in the results screen's art, 16 lines high and two tiles wide, but for I (one)
 * and W (three). It has no F, K, V or Y, no digits and no marks. */
static const struct { char c; uint16_t tile; } results_letters[] = {
    { 'A', 0x523 }, { 'B', 0x527 }, { 'C', 0x52b }, { 'D', 0x52f }, { 'E', 0x533 }, { 'G', 0x537 }, { 'H', 0x53b },
    { 'I', 0x53f }, { 'L', 0x541 }, { 'M', 0x545 }, { 'N', 0x549 }, { 'O', 0x54d }, { 'P', 0x551 }, { 'R', 0x555 },
    { 'S', 0x559 }, { 'T', 0x55d }, { 'U', 0x561 }, { 'W', 0x565 }, { '0', 0x54d },
};
/* The others, made to match: K and Y in the shapes the game gives them in KNUCKLES and HYPER, F from
 * its E, all shaded line by line as its letters are. Colours as in letter_colours. */
static const struct { char c; uint8_t width; const char *rows[LETTER_ROWS]; } made_letters[] = {
    { 'F', 16, {
        "001111111111140000000000",
        "001111111111140000000000",
        "001111111111140000000000",
        "001111400000000000000000",
        "001111400000000000000000",
        "001111400000000000000000",
        "001111111111140000000000",
        "002121212121240000000000",
        "001212121212140000000000",
        "002222400000000000000000",
        "003333400000000000000000",
        "003333400000000000000000",
        "002222400000000000000000",
        "001212400000000000000000",
        "002121400000000000000000",
        "001212400000000000000000" } },
    { 'K', 16, {
        "011114000011113400000000",
        "011114000111134000000000",
        "011114001111340000000000",
        "011114011113400000000000",
        "011113111134000000000000",
        "011111111340000000000000",
        "011111113400000000000000",
        "012121213400000000000000",
        "021212121340000000000000",
        "022223222234000000000000",
        "033334033333400000000000",
        "033334003333340000000000",
        "022224000222234000000000",
        "021214000012123400000000",
        "012124000001212400000000",
        "021214000002121400000000" } },
    { 'Y', 16, {
        "011114000001111400000000",
        "011113400001111400000000",
        "001111340011113400000000",
        "001111340011113400000000",
        "000111134111134000000000",
        "000111134111134000000000",
        "000011111111340000000000",
        "000001212123400000000000",
        "000000121234000000000000",
        "000000222240000000000000",
        "000000333340000000000000",
        "000000333340000000000000",
        "000000222240000000000000",
        "000000121240000000000000",
        "000000212140000000000000",
        "000000121240000000000000" } },
    { 'V', 16, {
        "011114000001111400000000",
        "011113400001111400000000",
        "001111340011113400000000",
        "001111400011114000000000",
        "001111340011113400000000",
        "000111134111134000000000",
        "000111140111140000000000",
        "000121234121234000000000",
        "000012121212340000000000",
        "000022222222340000000000",
        "000003333333400000000000",
        "000003333333400000000000",
        "000000222234000000000000",
        "000000121234000000000000",
        "000000012340000000000000",
        "000000021400000000000000" } },
    { '\'', 8, {
        "001111400000000000000000",
        "001111400000000000000000",
        "001111400000000000000000",
        "000111400000000000000000",
        "000114000000000000000000",
        "001140000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000",
        "000000000000000000000000" } },
    { '1', 10, {
        "000011114000000000000000",
        "000111114000000000000000",
        "001111114000000000000000",
        "011111114000000000000000",
        "000011114000000000000000",
        "000011114000000000000000",
        "000011114000000000000000",
        "000021214000000000000000",
        "000012124000000000000000",
        "000022224000000000000000",
        "000033334000000000000000",
        "000033334000000000000000",
        "000022224000000000000000",
        "000012124000000000000000",
        "000021214000000000000000",
        "000012124000000000000000" } },
    { '%', 22, {
        "003111340000001111400000",
        "031111134000011114000000",
        "011343114000011114000000",
        "011400114000111140000000",
        "011343114001111400000000",
        "031111134001111400000000",
        "003111340011114000000000",
        "000000000121240000000000",
        "000000000212140000000000",
        "000000002222400322234000",
        "000000033334003333333400",
        "000000033334003334333400",
        "000000222240002240022400",
        "000002121400001234321400",
        "000001212400003121213400",
        "000012124000000312134000" } },
};
/* The letters' colours in the results' palette, put at 1 to 4: 14 and 15 would shade, not draw, in shadow */
static const uint8_t letter_colours[] = { 0, 1, 12, 13, 15 };

typedef struct { uint8_t y; const char *text; } CompletionLine;
static const CompletionLine completion_lines[] = {
    { 21, "CONGRATULATIONS" },
    { 51, "YOU'VE COMPLETED" },
    { 70, "100% OF THE GAME" },
    { 100, "THE SECRET" },
    { 119, "CHEAT MENU IS" },
    { 138, "NOW UNLOCKED" },
    { 168, "PLEASE VISIT THE" },
    { 187, "OPTIONS SCREEN" },
};

/* A letter into a line of pixels at x (none if line is NULL); its width */
static unsigned put_letter(uint8_t (*line)[SCREEN_WIDTH], const uint8_t *art, char c, unsigned x)
{
    for (unsigned i = 0; i < sizeof made_letters / sizeof *made_letters; i++)
        if (made_letters[i].c == c) {
            for (unsigned y = 0; line && y < LETTER_ROWS; y++)
                for (unsigned p = 0; p < MADE_WIDTH && x + p < SCREEN_WIDTH; p++)
                    if (made_letters[i].rows[y][p] != '0')
                        line[y][x + p] = (uint8_t)(made_letters[i].rows[y][p] - '0');
            return made_letters[i].width;
        }
    for (unsigned i = 0; i < sizeof results_letters / sizeof *results_letters; i++)
        if (results_letters[i].c == c) {
            unsigned width = c == 'I' ? 8u : c == 'W' ? 24u : 16u;
            for (unsigned y = 0; line && y < LETTER_ROWS; y++)
                for (unsigned p = 0; p < width && x + p < SCREEN_WIDTH; p++) {
                    unsigned tile = results_letters[i].tile - LETTERS + p / 8u * 2u + y / 8u;
                    uint8_t pair = art[tile * TILE_BYTES + y % 8u * 4u + p % 8u / 2u];
                    unsigned colour = p & 1u ? pair & 15u : pair >> 4;
                    for (unsigned k = 1; k < sizeof letter_colours; k++)
                        if (letter_colours[k] == colour)
                            line[y][x + p] = (uint8_t)k;
                }
            return width;
        }
    return 8u;                           /* a space */
}

/* A line's letters, centred, as sprites 32 across and 16 down */
static S3kResult put_letters(S3kVdp *vdp, const uint8_t *art, const CompletionLine *words, unsigned *tile, unsigned *sprites)
{
    static uint8_t line[LETTER_ROWS][SCREEN_WIDTH];
    memset(line, 0, sizeof line);
    unsigned width = 0;
    for (const char *c = words->text; *c; c++)
        width += put_letter(NULL, art, *c, 0);
    unsigned x = (SCREEN_WIDTH - width) / 2u, left = x;
    for (const char *c = words->text; *c; c++)
        x += put_letter(line, art, *c, x);
    for (unsigned at = left; at < x; at += WIDE_SPRITE) {
        if (*sprites == SPRITES)
            return S3K_BAD_ARGUMENT;
        TRY(vram_at(vdp, *tile * TILE_BYTES));
        for (unsigned column = 0; column < WIDE_SPRITE; column += 8u)
            for (unsigned y = 0; y < LETTER_ROWS; y++)
                for (unsigned half = 0; half < 8u; half += 4u) {
                    unsigned word = 0;
                    for (unsigned p = 0; p < 4u; p++) {
                        unsigned place = at + column + half + p;
                        word = word << 4 | (place < SCREEN_WIDTH ? line[y][place] : 0u);
                    }
                    TRY(s3k_vdp_data_write(vdp, (uint16_t)word));
                }
        uint8_t *sprite = RAM(vdp->memory, S3K_RAM_SPRITE_TABLE) + 8u * *sprites;
        s3k_put16(sprite, (uint16_t)(words->y + 128u));
        sprite[2] = 3u << 2 | 1u;
        sprite[3] = (uint8_t)(++*sprites);
        s3k_put16(sprite + 4, (uint16_t)(TEXT_PRIORITY | TEXT_LINE << 13 | *tile));
        s3k_put16(sprite + 6, (uint16_t)(at + 128u));
        *tile += 8u;
    }
    return S3K_OK;
}

static S3kResult draw_completion(S3kGameHost *host)
{
    static const Picture team = { team_tiles, sizeof team_tiles, team_map_b, team_map_a, team_palette };
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    const uint8_t *data;
    size_t used, size;
    TRY(begin(host));
    TRY(s3k_rom_slice(&memory->rom, S3K_SSE_ROM_ARTKOSM_SSRESULTS, memory->rom.size - S3K_SSE_ROM_ARTKOSM_SSRESULTS, &data));
    TRY(s3k_kosinski_moduled(data, memory->rom.size - S3K_SSE_ROM_ARTKOSM_SSRESULTS, memory->ram, 0x4000, &used, &size));
    unsigned tile = TEXT_TILES, sprites = 0;
    for (unsigned i = 0; i < sizeof completion_lines / sizeof *completion_lines; i++)
        TRY(put_letters(vdp, memory->ram, &completion_lines[i], &tile, &sprites));
    uint16_t words[16] = { 0 };
    TRY(s3k_rom_slice(&memory->rom, S3K_SSE_ROM_PAL_RESULTS, 32, &data));
    for (unsigned k = 1; k < sizeof letter_colours; k++)
        words[k] = s3k_be16(data + letter_colours[k] * 2u);
    return finish(vdp, sprites, &team, words);
}

/* The ending has begun: with all 14 Emeralds the screen is due, once, or each time it is the level select's ENDING or CREDITS */
void dcrsdk_completion_ending(const S3kMemory *memory, int chosen)
{
    if (dcrsdk_edition_on(memory) && *RAM(memory, S3K_RAM_CHAOS_EMERALDS) >= 7u && *RAM(memory, S3K_RAM_SUPER_EMERALDS) >= 7u)
        dcrsdk_completion_due(chosen);
}

/* At the Sega screen: shows it if it is due, and unlocks the cheats */
S3kResult dcrsdk_completion_screen(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    if (!dcrsdk_edition_on(memory) || !dcrsdk_completion_is_due())
        return S3K_OK;
    TRY(s3k_play_music(memory, S3K_SOUND_CMD_FADE_OUT, host->bus, host->bus_user));
    TRY(s3k_pal_fade_out(memory, S3K_FADE_TO_BLACK, s3k_game_wait_vsync, host));
    TRY(draw_completion(host));
    dcrsdk_completion_shown();           /* seen, and the cheats unlocked: both saved */
    /* The zone is still the ending's, where the game's fades start from white (s3k_pal_fill_black): not for this one */
    s3k_put16(RAM(memory, S3K_RAM_ZONE_ACT), 0);
    TRY(dcrsdk_fade_from_black(host, 0));
    TRY(s3k_play_sfx(memory, JINGLE, host->bus, host->bus_user));
    for (unsigned frame = 0; frame < HOLD_FRAMES; frame++) {
        *RAM(memory, S3K_RAM_VINT_ROUTINE) = 2;
        TRY(s3k_game_wait_vsync(host, memory));
        uint8_t pressed = (uint8_t)(*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED));
        if (frame >= SKIP_AFTER && (pressed & S3K_PAD_START))
            break;
    }
    return s3k_pal_fade_out(memory, S3K_FADE_TO_BLACK, s3k_game_wait_vsync, host);
}
#else
typedef int dcrsdk_credits_screen_unused;
#endif
