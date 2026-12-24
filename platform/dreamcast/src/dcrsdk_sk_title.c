/* Tongara's DCRSDK Extras: TITLE SCREEN's S&K choice. Peter O'Hanlon (Tongara).
 *
 * Sonic & Knuckles' own title screen (src/sk_title.c) shown in S3&K, with this
 * game's choices (1 PLAYER, COMPETITION, then OPTIONS and SOUND TEST, chosen as in
 * src/dcrsdk_title_menu.c) in place of its turning SONIC and KNUCKLES, the DCRSDK
 * credit line under the copyright, as on the S3&K title, and Start doing what
 * S3&K's title does.
 *
 * The menu is drawn in S&K's own style. Two pages: Sonic's (1 PLAYER, COMPETITION)
 * in blue and Knuckles' (OPTIONS, SOUND TEST) in red, each line centred, the chosen
 * one lit as S&K's front word and the other dim as its back word. The words are
 * made of S&K's own letters, the ones SONIC and KNUCKLES have, and the others
 * drawn to match, in the art's own colour numbers. S&K's own icon object stands by
 * the chosen line, with its own animation; it moves to a line in 4 frames, and a
 * change of page is S&K's turn: 16 frames, the old page going back and right and
 * the new one coming forward, the icon turning through its in-between picture.
 * The menu sits left of the middle, across from the copyright, the logo and TM LOGO_LIFT
 * lines higher to make room for it.
 *
 * The words go in tiles $37F on (TEXT_VRAM's tiles below them hold the credit's
 * letters): the art of Sonic and Knuckles' landing, which nothing shows once the
 * menu is up. Each word has room for one copy, lit or dim, put in when it changes.
 *
 * The credit's letters use palette lines 2 and 3, as on the S3&K title, where this
 * screen has its own colours. So a line interrupt just above the credit loads the
 * S3&K title's lines 2 and 3 for the lines below, as a Mega Drive game changes its
 * palette partway down the screen, and the next frame's vertical interrupt puts
 * this screen's own palette back for the top of the screen. Below that line only
 * the bushes at the screen's edges use lines 2 and 3, line 3's colours 4 to 8,
 * so those five are left as they are, and the letters, colour 7 in the art,
 * take colour 13 instead (free on both lines there), with S3&K's letter colours. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_sk_title_symbols.h"
#include <string.h>

#if S3K_TONGARA_EXTRAS

#define TRY(x) do { S3kResult e_ = (x); if (e_ != S3K_OK) return e_; } while (0)
#define TEXT_VRAM 0x67a0u                  /* tile $33D: S3&K's title text, the credit's glyphs, OPTIONS */
#define MENU_X 0xf0u                       /* as S3&K's title */
#define MENU_Y 0x140u
#define CREDIT_X 0x158u                    /* the credit line where S3&K's title has it (title_screen.c) */
#define CREDIT_Y 0x14cu                    /* its pieces are 8 lines below this */
#define CREDIT_ART 0xe000u                 /* palette line 3, in front, as on S3&K's title */
#define MOST_SPRITES 80u
#define COPYRIGHT_SLOT (S3K_RAM_DYNAMIC_OBJECTS + 370u)   /* Obj_SKTitle_Copyright, made as the banner lands */

/* The line interrupt (register 10 counts lines to it, less one). */
#define SPLIT_LINE 187u                    /* just below the logo, just above the menu */
#define LINE_INTERRUPTS 0x10u              /* register 0 bit 4 */
#define COUNTER 0x8a00u
#define COUNTER_OFF 0x8affu
#define REGISTER_0 0x8000u
#define CRAM_LINE_2 0xc040u                /* write CRAM from $40, palette line 2 */
#define PALETTE_LINE_2 0x40u
#define LETTERS 7u                         /* the letters' colour number in the art */
#define LETTERS_HERE 13u                   /* and on this screen */
#define BUSHES_FROM (16u + 4u)             /* line 3's colours 4 to 8, from line 2's start */
#define BUSHES_TO (16u + 8u)

static uint32_t old_handler;
static int splitting;
static uint16_t menu_colours[32];          /* lines 2 and 3 below the split, faded as the screen is left */

/* Pal_DecColor: a colour a level nearer black, red first, then green, then blue. */
static uint16_t towards_black(uint16_t colour)
{
    if (colour & 0x00eu) return (uint16_t)(colour - 0x002u);
    if (colour & 0x0e0u) return (uint16_t)(colour - 0x020u);
    if (colour & 0xe00u) return (uint16_t)(colour - 0x200u);
    return colour;
}

/* Leaving the screen, the next screen fades out: the line interrupt runs on through that
 * fade. The menu's colours take a step only on a frame the rest of the palette (lines 0
 * and 1, which the split leaves alone) has taken one, so they fade with the screen, not
 * before it; once they are black, or after LEAVING_FRAMES, it switches itself off. */
#define LEAVING_FRAMES 180u
static unsigned leaving;
static uint8_t palette_before[64];        /* lines 0 and 1 as the last frame showed them */

/* Whether lines 0 and 1 changed since the last frame (a fade step). */
static int palette_stepped(const S3kVdp *vdp)
{
    int changed = memcmp(palette_before, vdp->cram, sizeof palette_before) != 0;
    memcpy(palette_before, vdp->cram, sizeof palette_before);
    return changed;
}

static int menu_black(void)
{
    for (unsigned i = 0; i < 32u; i++)
        if (menu_colours[i] & 0x0eeeu)
            return 0;
    return 1;
}

/* The fade out waits with VInt_12, which loads register 10 from H_int_counter_command each
 * frame: while leaving, that holds the split's line, and the game's value is put back after. */
static uint16_t old_counter_command;
#define SPLIT_COUNTER ((uint16_t)(COUNTER | (SPLIT_LINE - 1u)))

static S3kResult split_off(S3kVdp *vdp)
{
    uint8_t *command = vdp->memory->ram + (S3K_RAM_H_INT_COUNTER_COMMAND & 0xffffu);
    if (s3k_be16(command) == SPLIT_COUNTER)   /* (unless the next screen has set its own) */
        s3k_put16(command, old_counter_command);
    s3k_put32(vdp->memory->ram + (S3K_RAM_H_INT_ADDRESS & 0xffffu), old_handler);
    TRY(s3k_vdp_control_write(vdp, COUNTER_OFF));
    return s3k_vdp_control_write(vdp, (uint16_t)(REGISTER_0 | (vdp->registers[0] & ~LINE_INTERRUPTS)));
}


int dcrsdk_sk_title_on(const S3kMemory *memory)
{
    return DCRSDK_TITLE_SCREEN(memory) == DCRSDK_TITLE_SK &&
           !s3k_be16(memory->ram + (S3K_RAM_SK_ALONE_FLAG & 0xffffu));
}

#define LOGO_LIFT 5
int dcrsdk_sk_title_logo_lift(const S3kMemory *memory)
{
    return dcrsdk_sk_title_on(memory) ? LOGO_LIFT : 0;
}

/* ---- the menu in S&K's style ------------------------------------------------------------ */

#define WORDS_TILE 0x37fu                  /* after TEXT_VRAM's 66 tiles; up to $3F4 */
#define FIRST_LINE 195                     /* each line's top, on the screen */
#define SECOND_LINE 210
#define MENU_MIDDLE 130                    /* Sonic's page centred here, left of the copyright */
#define PRESS_START_MIDDLE MENU_MIDDLE     /* PRESS START, over the menu's place and between its lines */
#define PRESS_START_LINE 202
#define LETTER_ROWS 11u
#define SPACE_WIDTH 5u
#define SCREEN 128                         /* sprite co-ordinates are the screen's plus 128 */
#define ICON_TO_WORD 19                    /* the icon's middle, left of the line it stands by */
#define KNUCKLES_FURTHER 3                 /* Knuckles' fist is wider than Sonic's finger */
#define ICON_Y_FIRST 197                   /* the icon's middle by each line, on the screen */
#define ICON_Y_SECOND 211
#define SLIDE_FRAMES 4u
#define TURN_FRAMES 16u
#define PRIORITY 0x8000u
#define LINE_1 0x2000u                     /* Knuckles' page: palette line 1, as KNUCKLES */

/* The letters: S&K's own (S, O, N, I, C, K, U, L, E, from SONIC and KNUCKLES) and the
 * others drawn to match. W the white line, g its grey (on S), B the plate, D its
 * outline, ? clear. */
typedef struct { char letter; uint8_t width; const char *rows[LETTER_ROWS]; } Letter;
static const Letter letters[] = {
#include "dcrsdk_sk_letters.h"
};

/* Each part's colour number in S&K's art: its front word's (lit) and back word's (dim),
 * SONIC's on palette line 0 and KNUCKLES' on line 1, which keeps its reds elsewhere. Line 1
 * has no grey, and KNUCKLES' S has none: there the grey is the white. */
static unsigned colour_number(char part, int lit, int knuckles)
{
    if (knuckles) {
        switch (part) {
        case 'W': case 'g': return lit ? 11u : 9u;
        case 'B': return lit ? 8u : 6u;
        case 'D': return lit ? 6u : 2u;
        default: return 0;
        }
    }
    switch (part) {
    case 'W': return lit ? 11u : 9u;
    case 'g': return lit ? 10u : 5u;
    case 'B': return lit ? 7u : 5u;
    case 'D': return lit ? 5u : 4u;
    default: return 0;
    }
}

static const Letter *letter(char c)
{
    for (size_t i = 0; i < sizeof letters / sizeof letters[0]; i++)
        if (letters[i].letter == c)
            return &letters[i];
    return NULL;
}

/* (PRESS START, before the menu, in COMPETITION's tiles: the two never show together) */
enum { WORD_ONE_PLAYER, WORD_COMPETITION, WORD_OPTIONS, WORD_SOUND_TEST, WORD_PRESS_START, WORDS };
static const char *const word_text[WORDS] = { "1 PLAYER", "COMPETITION", "OPTIONS", "SOUND TEST", "PRESS START" };
static int knuckles_word(unsigned w) { return w == WORD_OPTIONS || w == WORD_SOUND_TEST; }
static uint16_t word_tile[WORDS];
static int word_copy[WORDS];               /* the copy in video memory: -1 none, 0 dim, 1 lit */

static unsigned word_width(unsigned w)
{
    unsigned width = 0;
    for (const char *c = word_text[w]; *c; c++)
        width += *c == ' ' ? SPACE_WIDTH : letter(*c)->width;
    return width;
}

static unsigned word_columns(unsigned w) { return (word_width(w) + 7u) / 8u; }
/* Each line centred on its page's middle: Sonic's at MENU_MIDDLE, Knuckles' so that its longer
 * line, SOUND TEST, ends where COMPETITION does. */
static int word_x(unsigned w)
{
    int middle = w == WORD_PRESS_START ? PRESS_START_MIDDLE : MENU_MIDDLE;
    if (knuckles_word(w))
        middle += ((int)word_width(WORD_COMPETITION) - (int)word_width(WORD_SOUND_TEST)) / 2;
    return middle - (int)word_width(w) / 2;
}
static int line_y(unsigned n) { return n ? SECOND_LINE : FIRST_LINE; }

/* A word's tiles, two rows of them, a column at a time, as a sprite piece takes them. */
static S3kResult word_put(S3kVdp *vdp, unsigned w, int lit)
{
    static uint8_t pixels[16][8u * 20u];
    unsigned columns = word_columns(w), x = 0;
    memset(pixels, 0, sizeof pixels);
    for (const char *c = word_text[w]; *c; c++) {
        if (*c == ' ') {
            x += SPACE_WIDTH;
            continue;
        }
        const Letter *l = letter(*c);
        for (unsigned row = 0; row < LETTER_ROWS; row++)
            for (unsigned i = 0; i < l->width; i++)
                pixels[row][x + i] = (uint8_t)colour_number(l->rows[row][i], lit, knuckles_word(w));
        x += l->width;
    }
    uint16_t address = (uint16_t)(word_tile[w] * 32u);
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(address >> 14)));
    for (unsigned column = 0; column < columns; column++)
        for (unsigned row = 0; row < 16u; row++)
            for (unsigned half = 0; half < 8u; half += 4u) {
                const uint8_t *p = &pixels[row][column * 8u + half];
                TRY(s3k_vdp_data_write(vdp, (uint16_t)(p[0] << 12 | p[1] << 8 | p[2] << 4 | p[3])));
            }
    word_copy[w] = lit;
    return S3K_OK;
}

/* The pages: their words, and the choice (Title_screen_option) each line is. */
enum { CHOICE_ONE_PLAYER, CHOICE_COMPETITION, CHOICE_SOUND_TEST, CHOICE_OPTIONS };
static unsigned page_words(const S3kMemory *memory, unsigned page, unsigned words[2])
{
    if (page == 0) {
        words[0] = WORD_ONE_PLAYER;
        words[1] = WORD_COMPETITION;
        return 2;
    }
    words[0] = WORD_OPTIONS;
    words[1] = WORD_SOUND_TEST;
    return memory->ram[S3K_RAM_LEVEL_SELECT & 0xffffu] || memory->ram[(S3K_RAM_LEVEL_SELECT + 1u) & 0xffffu] ? 2u : 1u;
}

static void choice_place(uint8_t choice, unsigned *page, unsigned *line)
{
    *page = choice == CHOICE_OPTIONS || choice == CHOICE_SOUND_TEST;
    *line = choice == CHOICE_COMPETITION || choice == CHOICE_SOUND_TEST;
}

/* What the menu shows: the page and line now, and while it moves, where from. */
enum { STILL, SLIDE, TURN };
static int shown_page = -1, shown_line, from_page, from_line;
static unsigned motion = STILL, motion_step, motion_steps;

/* The icon's middle by a line, in sprite co-ordinates: the same gap before the line's
 * first letter on either line, Knuckles a little further for his wider fist. */
static void icon_place(const S3kMemory *memory, int page, int line, int *x, int *y)
{
    unsigned words[2];
    page_words(memory, (unsigned)page, words);
    *x = SCREEN + word_x(words[line]) - ICON_TO_WORD - (page ? KNUCKLES_FURTHER : 0);
    *y = SCREEN + (line ? ICON_Y_SECOND : ICON_Y_FIRST);
}

/* Each frame, after the choice has moved: start a slide or a turn, or step one on. */
static void menu_follow(const S3kMemory *memory)
{
    unsigned page, line;
    choice_place(memory->ram[S3K_RAM_TITLE_OPTION & 0xffffu], &page, &line);
    if (shown_page < 0) {
        shown_page = (int)page;
        shown_line = (int)line;
        return;
    }
    if ((int)page != shown_page || (int)line != shown_line) {
        from_page = shown_page;
        from_line = shown_line;
        shown_page = (int)page;
        shown_line = (int)line;
        motion = from_page == shown_page ? SLIDE : TURN;
        motion_steps = motion == SLIDE ? SLIDE_FRAMES : TURN_FRAMES;
        motion_step = 0;
    }
    if (motion != STILL && ++motion_step >= motion_steps)
        motion = STILL;
}

static S3kResult word_draw(S3kVdp *vdp, unsigned w, int lit, uint16_t line, int x, int y)
{
    S3kMemory *memory = vdp->memory;
    unsigned columns = word_columns(w);
    if (word_copy[w] != lit)
        TRY(word_put(vdp, w, lit));
    uint8_t pieces[5 * 6];
    unsigned count_pieces = 0;
    for (unsigned c = 0; c < columns; c += 4u, count_pieces++) {
        unsigned wide = columns - c < 4u ? columns - c : 4u;
        uint8_t *p = pieces + 6u * count_pieces;
        p[0] = 0;
        p[1] = (uint8_t)((wide - 1u) << 2 | 1u);
        p[2] = (uint8_t)((c * 2u) >> 8);
        p[3] = (uint8_t)(c * 2u);
        p[4] = (uint8_t)((uint16_t)(c * 8u) >> 8);
        p[5] = (uint8_t)(c * 8u);
    }
    unsigned drawn = memory->ram[S3K_RAM_SPRITES_DRAWN & 0xffffu];
    if (drawn + count_pieces > MOST_SPRITES)
        return S3K_OK;
    TRY(s3k_render_sprite_pieces(memory, pieces, 6u * count_pieces, count_pieces, (uint16_t)(PRIORITY | line | word_tile[w]),
                                 (uint16_t)(SCREEN + x), (uint16_t)(SCREEN + y), 0, &drawn));
    memory->ram[S3K_RAM_SPRITES_DRAWN & 0xffffu] = (uint8_t)drawn;
    return S3K_OK;
}

/* A page's words, moved (dx, dy); lit_line the lit one, or -1 for none. */
static S3kResult page_draw(S3kVdp *vdp, int page, int lit_line, int dx, int dy)
{
    unsigned words[2], count = page_words(vdp->memory, (unsigned)page, words);
    for (unsigned n = 0; n < count; n++)
        TRY(word_draw(vdp, words[n], (int)n == lit_line, page ? LINE_1 : 0u, word_x(words[n]) + dx, line_y(n) + dy));
    return S3K_OK;
}

/* S&K's turn, as its words move: the front one out (right, a little up, then back), the
 * back one in; they change places in depth on the 4th frame. */
static const int8_t turn_out_x[TURN_FRAMES + 1u] = { 0, 2, 3, 4, 5, 5, 6, 7, 8, 9, 9, 9, 9, 9, 9, 9, 9 };

static S3kResult menu_draw(S3kVdp *vdp)
{
#if DCRSDK_PRESS_START
    if (dcrsdk_press_start_waiting())
        return dcrsdk_press_start_flash() ? word_draw(vdp, WORD_PRESS_START, 1, 0, word_x(WORD_PRESS_START), PRESS_START_LINE) : S3K_OK;
#endif
    if (shown_page < 0)
        return S3K_OK;
    if (motion != TURN)
        return page_draw(vdp, shown_page, shown_line, 0, 0);
    int t = (int)motion_step;
    int out_x = turn_out_x[t], out_y = t >= 1 && t <= 8 ? -2 : 0;
    int in_x = 9 - t * 9 / (int)TURN_FRAMES, in_y = t >= 2 && t <= 10 ? -2 : 0;
    if (t < 4) {                           /* in front first: the old page, still lit */
        TRY(page_draw(vdp, from_page, from_line, out_x, out_y));
        return page_draw(vdp, shown_page, -1, in_x, in_y);
    }
    TRY(page_draw(vdp, shown_page, shown_line, in_x, in_y));
    return t < 15 ? page_draw(vdp, from_page, -1, out_x, out_y) : S3K_OK;
}

/* Obj_SKTitle_Icon2, S&K's own icon: its own animation (Sonic's for the first page,
 * Knuckles' for the second), by the chosen line, moving with the menu. */
S3kResult dcrsdk_sk_title_icon(S3kGameHost *host, uint32_t object)
{
    S3kMemory *memory = host->vdp->memory;
    uint8_t *o = memory->ram + (object & 0xffffu);
    if (shown_page < 0)
        return S3K_OK;
    int x, y;
    icon_place(memory, shown_page, shown_line, &x, &y);
    if (motion != STILL) {
        int x0, y0;
        icon_place(memory, from_page, from_line, &x0, &y0);
        x = x0 + (x - x0) * (int)motion_step / (int)motion_steps;
        y = y0 + (y - y0) * (int)motion_step / (int)motion_steps;
    }
    o[0x20] = (uint8_t)shown_page;
    TRY(s3k_animate_sprite(&memory->rom, (S3kObject *)(void *)o, SKT_Ani_SKTitle_Icon, 0));
    s3k_put16(o + 16, (uint16_t)x);
    s3k_put16(o + 20, (uint16_t)y);
    return s3k_draw_sprite(memory, object);
}

/* The S3&K title's palette lines 2 and 3, from line SPLIT_LINE down. */
S3kResult dcrsdk_sk_title_menu_line(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    if (!splitting && !leaving)
        return s3k_vdp_control_write(vdp, COUNTER_OFF);
    if (splitting) {
        const uint8_t *palette;
        TRY(s3k_rom_slice(&memory->rom, S3K_ROM_TITLE_FINAL_PAL + PALETTE_LINE_2, 64, &palette));
        for (unsigned i = 0; i < 32u; i++)
            menu_colours[i] = s3k_be16(palette + 2u * i);
        menu_colours[LETTERS_HERE] = menu_colours[LETTERS];
        menu_colours[16u + LETTERS_HERE] = menu_colours[16u + LETTERS];
        palette_stepped(vdp);
    } else if (palette_stepped(vdp)) {
        for (unsigned i = 0; i < 32u; i++)
            menu_colours[i] = towards_black(menu_colours[i]);
    }
    uint16_t colours[32];
    memcpy(colours, menu_colours, sizeof colours);
    for (unsigned i = BUSHES_FROM; i <= BUSHES_TO; i++)
        colours[i] = s3k_be16(vdp->cram + PALETTE_LINE_2 + 2u * i);
    TRY(s3k_vdp_control_write(vdp, CRAM_LINE_2));
    TRY(s3k_vdp_control_write(vdp, 0));
    for (unsigned i = 0; i < 32u; i++)
        TRY(s3k_vdp_data_write(vdp, colours[i]));
    if (leaving && (--leaving == 0 || menu_black()))
        return split_off(vdp);
    return s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (SPLIT_LINE - 1u)));   /* again next frame */
}

static S3kResult split_on(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    uint8_t *handler = memory->ram + (S3K_RAM_H_INT_ADDRESS & 0xffffu);
    if (!splitting && !leaving)
        old_handler = s3k_be32(handler);
    splitting = 1;
    leaving = 0;
    s3k_put32(handler, DCRSDK_SK_TITLE_MENU_LINE);
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (SPLIT_LINE - 1u))));
    return s3k_vdp_control_write(vdp, (uint16_t)(REGISTER_0 | vdp->registers[0] | LINE_INTERRUPTS));
}

/* Leaving the screen: the line interrupt off and the old handler back. */
S3kResult dcrsdk_sk_title_leave(S3kVdp *vdp)
{
    if (!splitting)
        return S3K_OK;
    splitting = 0;
    leaving = LEAVING_FRAMES;              /* the line interrupt fades the menu out with the screen */
    uint8_t *command = vdp->memory->ram + (S3K_RAM_H_INT_COUNTER_COMMAND & 0xffffu);
    old_counter_command = s3k_be16(command);
    s3k_put16(command, SPLIT_COUNTER);     /* the fade's V-int keeps the split's line */
    return S3K_OK;
}

S3kResult dcrsdk_sk_title_menu_load(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    static uint8_t art[0x1000];
    const uint8_t *packed;
    size_t used, bytes;
    TRY(s3k_rom_slice(&memory->rom, S3K_ROM_TITLE_TEXT_ART, memory->rom.size - S3K_ROM_TITLE_TEXT_ART, &packed));
    TRY(s3k_nemesis(packed, memory->rom.size - S3K_ROM_TITLE_TEXT_ART, art, sizeof art, &used, &bytes));
    for (size_t i = 0; i < bytes; i++) {
        if ((art[i] >> 4) == LETTERS)
            art[i] = (uint8_t)((LETTERS_HERE << 4) | (art[i] & 15u));
        if ((art[i] & 15u) == LETTERS)
            art[i] = (uint8_t)((art[i] & 0xf0u) | LETTERS_HERE);
    }
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (TEXT_VRAM & 0x3fffu))));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(TEXT_VRAM >> 14)));
    for (size_t i = 0; i < bytes; i += 2)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(art + i)));
    if (!memory->vanilla_mode)
        TRY(dcrsdk_title_credit_load(vdp, TEXT_VRAM));
    dcrsdk_title_menu_place(TEXT_VRAM, MENU_X, MENU_Y);
    dcrsdk_title_menu_letters(LETTERS_HERE);
    TRY(dcrsdk_title_screen_setup(vdp));   /* the unlocks (and S3&K's OPTIONS word, unused here) */
    uint16_t tile = WORDS_TILE;
    for (unsigned w = 0; w < WORDS; w++) {
        word_tile[w] = tile;
        word_copy[w] = -1;
        if (w != WORD_PRESS_START)
            tile = (uint16_t)(tile + 2u * word_columns(w));
    }
    word_tile[WORD_PRESS_START] = word_tile[WORD_COMPETITION];
    shown_page = -1;
    motion = STILL;
    return split_on(vdp);
}

typedef struct { S3kGameHost *host; uint32_t object; } Selection;

/* The menu draws itself (menu_draw), so the choosing step draws nothing. */
static S3kResult no_draw(void *user, S3kObject *object)
{
    (void)user;
    (void)object;
    return S3K_OK;
}

static S3kResult sound(void *user, uint8_t value)
{
    Selection *s = user;
    return s3k_play_sfx(s->host->vdp->memory, value, s->host->bus, s->host->bus_user);
}

/* In the S&K screen's icon slot, which the screen's loop checks for before it takes
 * Start: the choice moved as on S3&K's title, and the menu following it. */
S3kResult dcrsdk_sk_title_selection(S3kGameHost *host, uint32_t object)
{
    S3kMemory *memory = host->vdp->memory;
    S3kObject o;
    memcpy(o.bytes, memory->ram + (object & 0xffffu), sizeof o.bytes);
    Selection s = { host, object };
    TRY(dcrsdk_title_selection_step(memory, &o, no_draw, sound, &s));
    memcpy(memory->ram + (object & 0xffffu), o.bytes, sizeof o.bytes);
#if DCRSDK_PRESS_START
    if (dcrsdk_press_start_waiting())
        return S3K_OK;                     /* no menu yet */
#endif
    menu_follow(memory);
    return S3K_OK;
}

/* Each frame once the menu is up: S3&K's title codes, as its title runs them,
 * the menu's second page and the credit line. */
static S3kResult code_sound(void *user, uint8_t value)
{
    S3kGameHost *host = user;
    return s3k_play_sfx(host->vdp->memory, value, host->bus, host->bus_user);
}

S3kResult dcrsdk_sk_title_frame(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    TRY(s3k_title_level_select_code(memory, code_sound, host));
#if DCRSDK_CHEATS_NEED_CODE
    TRY(dcrsdk_cheats_code_frame(host));
#endif
    if (!s3k_be32(memory->ram + (COPYRIGHT_SLOT & 0xffffu)))
        return S3K_OK;                     /* the banner has not landed yet */
    if (!memory->vanilla_mode)
        TRY(dcrsdk_title_credit_draw(memory, (uint16_t)(CREDIT_ART | (TEXT_VRAM / 32u)), CREDIT_X, CREDIT_Y));
    return menu_draw(host->vdp);
}

#else
typedef int dcrsdk_sk_title_unused;
#endif
