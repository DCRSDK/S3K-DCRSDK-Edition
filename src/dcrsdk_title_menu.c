/* Tongara's DCRSDK Extras: the OPTIONS entry on the title screen menu.
 *
 * The original menu shows "1 PLAYER" and "COMPETITION" together. Once the level
 * select code is entered, a third entry, "SOUND TEST", appears on its own line
 * in place of the pair. Here the menu has a second page in the same style:
 * OPTIONS on its own line, or OPTIONS above SOUND TEST once that is unlocked.
 *
 * Cursor order: 1 PLAYER, COMPETITION, OPTIONS, then SOUND TEST if unlocked.
 *
 * PRESS START: each title shows it first, flashing, as the Sonic 3 prototype's does, and the menu comes up
 * once Start is pressed, with the sound Blue Sphere's title makes as its menu opens. Back from the options
 * screen or the Sound Test, the menu is up at once. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS

/* Title_Option values. 0-2 are the original game's; 3 is new. */
enum {
    CHOICE_ONE_PLAYER = 0,
    CHOICE_COMPETITION = 1,
    CHOICE_SOUND_TEST = 2,
    CHOICE_OPTIONS = 3
};

/* The title text art is loaded at $D000 (tile $680). Its 47 tiles are followed
 * by the 7 DCRSDK credit glyphs, so the OPTIONS word goes after those. */
#define TITLE_TEXT_VRAM 0xd000u
#define OPTIONS_FIRST_TILE 0x36u
#define OPTIONS_TILE_COUNT 12u
#define ARROW_TILE 0x24u                   /* the ROM's own menu arrow */
#define SOUND_TEST_FIRST_TILE 0x18u        /* the ROM's own SOUND TEST word */
#define HIGHLIGHT 0x2000u                  /* palette line one higher, as in the ROM frames */
#define TITLE_MENU_X 0xf0u                 /* the original selection object's place */
#define TITLE_MENU_Y 0x140u
#define TITLE_LETTER_COLOUR 7u

/* Same art setting and position as the original selection object. TITLE SCREEN's S&K
 * screen keeps the menu words elsewhere in video memory and draws them lower down
 * (dcrsdk_title_menu_place), so these are set for each title screen. */
static uint16_t text_vram = TITLE_TEXT_VRAM;
static uint16_t menu_art = 0xc680u;
static uint16_t menu_x = TITLE_MENU_X, menu_y = TITLE_MENU_Y;
static unsigned letter_colour = TITLE_LETTER_COLOUR;   /* the colour number of the OPTIONS word's letters */
#define MOST_SPRITES 80u

#define SFX_ENTER_SS 0xafu                 /* the data select's start sound */

/* "OPTIONS" drawn in the style of the ROM's menu words: a 96x8 strip of twelve
 * tiles, with the yellow underline bar running through it.
 * '.' transparent, 'f' outline (colour 15), '7' letter fill, 'a' bar fill. */
static const char *const options_word[8] = {
    "......................fffff..ffffff..ffffffffffff..fffff..ffff.ffff.ffffff......................",
    ".....................f77777f.f77777f.f777777ff77f.f77777f.f77f.f77f.f77777f.....................",
    "....................f77fff77ff77ff77ffff77ffff77ff77fff77ff777ff77ff77fff7f.....................",
    "....................f77f.f77ff77ff77f..f77f..f77ff77f.f77ff7777f77ff7777fff.....................",
    "....................f77f.f77ff77777f...f77f..f77ff77f.f77ff77f7777ffff7777f.....................",
    "fffffffffffffffffffff77fff77ff77ffffffff77ffff77ff77fff77ff77ff777ff7fff77ffffffffffffffffffff..",
    ".faaaaaaaaaaaaaaaaaaff77777fff77ffffffff77ffff77fff77777fff77fff77ff77777ffaaaaaaaaaaaaaaaaaaaf.",
    "..ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
};

#if DCRSDK_PRESS_START
/* PRESS START, the Sonic 3 prototype's own, in the same lettering */
static const char *const press_start_word[8] = {
    "....ffffff..fffffff.ffffffff..ffffff..ffffff..........ffffffffffffff.fffff..fffffff.ffffffff....",
    "....f77777f.f77777f.f777777f.f77777f.f77777f.........f77777ff777777f.f777f..f77777f.f777777f....",
    "....f77ff77ff77ff77ff77ffffff77fff7ff77fff7f........f77fff7ffff77fff.f777f..f77ff77ffff77fff....",
    "....f77ff77ff77ff77ff777777ff7777ffff7777fff........f7777fff..f77f..f77f77f.f77ff77f..f77f......",
    "....f77777f.f77777f.f77fffff.ff7777f.ff7777f.........ff7777f..f77f..f77f77f.f77777ff..f77f......",
    "fffff77ffffff77f777ff77ffffff7fff77ff7fff77ffffffffff7fff77ffff77fff7777777ff77f777ffff77fffff..",
    ".faaf77ffffff77ff77ff777777ff77777fff77777fffffffffff77777fffff77fff77fff77ff77ff77ffff77faaaaf.",
    "..ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
};
#define PRESS_START_FIRST_TILE (OPTIONS_FIRST_TILE + OPTIONS_TILE_COUNT)
#define PRESS_START_FLASH 32u              /* frames shown, then as many not */
#define SFX_MENU_OPENS 0x63u               /* sfx_Starpost: Blue Sphere's, as its menu opens */
static int press_start;                    /* waiting for Start */
static unsigned press_start_frame;
#endif

/* Sprite pieces are (y, size, tile word, x word), the ROM mapping format.
 * A menu word is three 32x8 pieces; the arrow is one 16x8 piece to its left. */
#define PIECE_BYTES 6u
#define PIECE_32X8 0x0cu
#define PIECE_16X8 0x04u
#define ARROW_X (-20)

static uint8_t *put_piece(uint8_t *out, int y, uint8_t size, uint16_t tile, int x)
{
    out[0] = (uint8_t)y;
    out[1] = size;
    out[2] = (uint8_t)(tile >> 8);
    out[3] = (uint8_t)tile;
    out[4] = (uint8_t)((uint16_t)x >> 8);
    out[5] = (uint8_t)x;
    return out + PIECE_BYTES;
}

static uint8_t *put_word(uint8_t *out, int y, uint16_t first_tile, int selected)
{
    uint16_t palette = selected ? HIGHLIGHT : 0u;
    for (unsigned i = 0; i < 3; i++)
        out = put_piece(out, y, PIECE_32X8, (uint16_t)(palette | (first_tile + i * 4u)), (int)(i * 32u));
    return out;
}

static uint8_t *put_arrow(uint8_t *out, int y)
{
    return put_piece(out, y, PIECE_16X8, HIGHLIGHT | ARROW_TILE, ARROW_X);
}

static unsigned colour_of(char c)
{
    switch (c) {
    case 'f': return 15;
    case '7': return letter_colour;
    case 'a': return 10;
    default: return 0;
    }
}

static S3kResult load_word(S3kVdp *vdp, const char *const word_rows[8], unsigned first_tile)
{
    uint16_t address = (uint16_t)(text_vram + first_tile * TILE_BYTES);
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(address >> 14)));

    /* Each tile is 8 rows of 8 pixels, two pixels per byte, written a word at a time. */
    for (unsigned tile = 0; tile < OPTIONS_TILE_COUNT; tile++) {
        for (unsigned row = 0; row < 8; row++) {
            const char *pixels = word_rows[row] + tile * 8u;
            for (unsigned half = 0; half < 8; half += 4) {
                uint16_t word = 0;
                for (unsigned i = 0; i < 4; i++)
                    word = (uint16_t)((word << 4) | colour_of(pixels[half + i]));
                TRY(s3k_vdp_data_write(vdp, word));
            }
        }
    }
    return S3K_OK;
}

static S3kResult load_options_art(S3kVdp *vdp)
{
#if DCRSDK_PRESS_START
    if (!dcrsdk_sk_title_on(vdp->memory))      /* (that screen has its own) */
        TRY(load_word(vdp, press_start_word, PRESS_START_FIRST_TILE));
#endif
    return load_word(vdp, options_word, OPTIONS_FIRST_TILE);
}

/* The cheat options set the same flags as the button codes: the title code
 * for the level select and Sound Test, the level select code for debug mode.
 * When an option is off, the flag is left alone so the codes still work. */
#define CHEAT_UNLOCKED 0x101u

void dcrsdk_title_menu_letters(unsigned colour)
{
    letter_colour = colour;
}

void dcrsdk_title_menu_place(uint16_t vram, uint16_t x, uint16_t y)
{
    text_vram = vram;
    menu_art = (uint16_t)(0xc000u | (vram / TILE_BYTES));
    menu_x = x;
    menu_y = y;
}

/* The words' palette line, and one more for the chosen one; after dcrsdk_title_screen_setup, which puts them on line 2 */
void dcrsdk_title_menu_line(unsigned line)
{
    menu_art = (uint16_t)((menu_art & 0x9fffu) | line << 13);
}

static uint16_t text_place(const S3kMemory *memory)
{
#if DCRSDK_TITLE_1103
    if (dcrsdk_title_1103_on(memory))
        return DCRSDK_TITLE_1103_TEXT;
#endif
    (void)memory;
    return TITLE_TEXT_VRAM;
}

S3kResult dcrsdk_title_screen_setup(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
#if DCRSDK_PRESS_START
    dcrsdk_press_start_begin(memory);
#endif
    if (!dcrsdk_sk_title_on(memory)) {
        dcrsdk_title_menu_place(text_place(memory), TITLE_MENU_X, TITLE_MENU_Y);
        dcrsdk_title_menu_letters(TITLE_LETTER_COLOUR);
    }
    if (!dcrsdk_edition_on(memory))
        return S3K_OK;
    if (dcrsdk_feature(memory, DCRSDK_FEATURE_SOUND_TEST))
        s3k_put16(RAM(memory, S3K_RAM_LEVEL_SELECT), CHEAT_UNLOCKED);
    if (dcrsdk_feature(memory, DCRSDK_FEATURE_DEBUG_MODE)) {
        s3k_put16(RAM(memory, S3K_START_DEBUG_CHEAT), CHEAT_UNLOCKED);
        /* In the original, debug mode is only reached through the level
         * select code, which also sets the pause cheats (A to the title,
         * B and C for slow motion). Debug mode keeps them without it. */
        *RAM(memory, S3K_PAUSE_SLOW_MOTION) = 1;
    }
    if (dcrsdk_feature(memory, DCRSDK_FEATURE_PAUSE_CONTROLS))
        *RAM(memory, S3K_PAUSE_SLOW_MOTION) = 1;
    return load_options_art(vdp);
}

static int returning_to;
static uint8_t pressed_now(const S3kMemory *memory)
{
    return (uint8_t)(*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED));
}

#if DCRSDK_CHEATS_NEED_CODE
/* The CHEATS code: Up, Down, Left, Right, pressed on the title screen, in the
 * DCRSDK Edition. Any other button starts it again. It unlocks the options
 * screen's CHEATS page for good, and the ring sound plays, as for the game's
 * own codes. */
#define SFX_CODE_ENTERED 0x33u
static const uint8_t cheats_code[] = { S3K_PAD_UP, S3K_PAD_DOWN, S3K_PAD_LEFT, S3K_PAD_RIGHT };
static unsigned cheats_code_place;

S3kResult dcrsdk_cheats_code_frame(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    uint8_t pressed = pressed_now(memory);
    if (!pressed || dcrsdk_cheats_unlocked() || !dcrsdk_edition_on(memory))
        return S3K_OK;
    if (pressed == cheats_code[cheats_code_place])
        cheats_code_place++;
    else
        cheats_code_place = pressed == cheats_code[0] ? 1u : 0u;
    if (cheats_code_place < sizeof cheats_code)
        return S3K_OK;
    cheats_code_place = 0;
    dcrsdk_unlock_cheats();
    return s3k_play_sfx(memory, SFX_CODE_ENTERED, host->bus, host->bus_user);
}
#endif

/* Set when the options screen or the Sound Test closes. The title's menu setup
 * keeps only the low bit of Title_Option, which would turn OPTIONS into
 * COMPETITION, so the first menu step afterwards puts the cursor back. */
static int returning_to = -1;

/* Back to the title screen with the data select's start sound, fading the
 * music and the picture. */
static S3kResult back_to_title(S3kGameHost *host, int choice)
{
    S3kMemory *memory = host->vdp->memory;
    TRY(s3k_play_sfx(memory, SFX_ENTER_SS, host->bus, host->bus_user));
    TRY(s3k_play_music(memory, S3K_SOUND_CMD_FADE_OUT, host->bus, host->bus_user));
    TRY(s3k_pal_fade_out(memory, S3K_FADE_TO_BLACK, s3k_game_wait_vsync, host));
    *RAM(memory, S3K_RAM_GAME_MODE) = S3K_MODE_TITLE_SCREEN;
    returning_to = choice;
    return S3K_OK;
}

S3kResult dcrsdk_leave_options(S3kGameHost *host)
{
    return back_to_title(host, CHOICE_OPTIONS);
}

S3kResult dcrsdk_leave_sound_test(S3kGameHost *host)
{
    return back_to_title(host, CHOICE_SOUND_TEST);
}

/* Next entry when moving down (step = +1) or up (step = -1). SOUND TEST is
 * left out until it is unlocked. */
static uint8_t next_choice(uint8_t choice, int step, int sound_test_unlocked)
{
    uint8_t shown[4];
    unsigned count = 0, position = 0;
    shown[count++] = CHOICE_ONE_PLAYER;
    shown[count++] = CHOICE_COMPETITION;
    shown[count++] = CHOICE_OPTIONS;
    if (sound_test_unlocked)
        shown[count++] = CHOICE_SOUND_TEST;
    for (unsigned i = 0; i < count; i++)
        if (shown[i] == choice)
            position = i;
    return shown[(position + count + (unsigned)step) % count];
}

#if DCRSDK_PRESS_START
/* A title begins: PRESS START, unless Start has been pressed at it since the first menu, or it is come back to from
 * the options screen or the Sound Test */
static int start_pressed;

void dcrsdk_press_start_begin(const S3kMemory *memory)
{
    press_start = dcrsdk_edition_on(memory) && returning_to < 0 && !start_pressed;
    press_start_frame = 0;
}

int dcrsdk_press_start_waiting(void)
{
    return press_start;
}

void dcrsdk_press_start_end(void)
{
    press_start = 0;
    start_pressed = 1;
}

/* The first menu (src/edition_menu.c): from there the title asks for Start again */
void dcrsdk_press_start_again(void)
{
    start_pressed = 0;
}

/* Whether the words show this frame: once each frame */
int dcrsdk_press_start_flash(void)
{
    return press_start && !(press_start_frame++ / PRESS_START_FLASH & 1u);
}

/* Start: the menu comes up, and the title does not take that press as a choice */
static S3kResult press_start_step(S3kMemory *memory, S3kPlaySfx sound, void *user)
{
    if (!(pressed_now(memory) & S3K_PAD_START))
        return S3K_OK;
    dcrsdk_press_start_end();
    *RAM(memory, S3K_RAM_CTRL_1_PRESSED) &= (uint8_t)~S3K_PAD_START;
    *RAM(memory, S3K_RAM_CTRL_2_PRESSED) &= (uint8_t)~S3K_PAD_START;
    return sound(user, SFX_MENU_OPENS);
}
#endif

/* Replaces the original Obj_TitleSelection step while the DCRSDK Edition runs. */
S3kResult dcrsdk_title_selection_step(S3kMemory *memory, S3kObject *object,
                                      S3kDrawSprite draw, S3kPlaySfx sound, void *user)
{
    uint8_t *choice = RAM(memory, S3K_RAM_TITLE_OPTION);
    uint8_t pressed = pressed_now(memory);
    int sound_test_unlocked = *RAM(memory, S3K_RAM_LEVEL_SELECT) != 0;

#if DCRSDK_PRESS_START
    if (press_start)
        return press_start_step(memory, sound, user);
#endif
    if (returning_to >= 0) {
        *choice = (uint8_t)returning_to;
        returning_to = -1;
    }
    if (*choice > CHOICE_OPTIONS || (*choice == CHOICE_SOUND_TEST && !sound_test_unlocked))
        *choice = CHOICE_ONE_PLAYER;
    if (pressed & S3K_PAD_UP)
        *choice = next_choice(*choice, -1, sound_test_unlocked);
    if (pressed & S3K_PAD_DOWN)
        *choice = next_choice(*choice, +1, sound_test_unlocked);
    if (pressed & (S3K_PAD_UP | S3K_PAD_DOWN))
        TRY(sound(user, S3K_SOUND_SWITCH));

    /* The second page has no ROM frame; dcrsdk_title_menu_draw draws it instead. */
    if (*choice == CHOICE_OPTIONS || *choice == CHOICE_SOUND_TEST)
        return S3K_OK;
    object->bytes[OBJECT_FRAME] = *choice;
    return draw(user, object);
}

/* Draws the second page: OPTIONS on its own line, laid out like the ROM's
 * SOUND TEST frame, or OPTIONS above SOUND TEST, laid out like the first page. */
S3kResult dcrsdk_title_menu_draw(S3kMemory *memory)
{
    uint8_t choice = *RAM(memory, S3K_RAM_TITLE_OPTION);
    uint8_t pieces[7 * PIECE_BYTES];
    uint8_t *end = pieces;
#if DCRSDK_PRESS_START
    if (press_start) {                     /* once the banner has landed, where the menu will be */
        if (!s3k_be32(RAM(memory, S3K_RAM_RESERVED_3)) || !dcrsdk_press_start_flash())
            return S3K_OK;
        end = put_word(end, 0, PRESS_START_FIRST_TILE, 1);
    } else
#endif
    if (choice != CHOICE_OPTIONS && choice != CHOICE_SOUND_TEST) {
        return S3K_OK;
    } else if (*RAM(memory, S3K_RAM_LEVEL_SELECT)) {
        int on_sound_test = choice == CHOICE_SOUND_TEST;
        end = put_word(end, 0, OPTIONS_FIRST_TILE, !on_sound_test);
        end = put_word(end, 16, SOUND_TEST_FIRST_TILE, on_sound_test);
        end = put_arrow(end, on_sound_test ? 16 : 0);
    } else {
        end = put_word(end, 8, OPTIONS_FIRST_TILE, 1);
        end = put_arrow(end, 8);
    }
    unsigned count = (unsigned)((end - pieces) / PIECE_BYTES);
    unsigned drawn = *RAM(memory, S3K_RAM_SPRITES_DRAWN);
    if (drawn + count > MOST_SPRITES)
        return S3K_OK;
    TRY(s3k_render_sprite_pieces(memory, pieces, (size_t)(end - pieces), count,
                                 menu_art, menu_x, menu_y, 0, &drawn));
    *RAM(memory, S3K_RAM_SPRITES_DRAWN) = (uint8_t)drawn;
    return S3K_OK;
}

int dcrsdk_title_options_chosen(const S3kMemory *memory)
{
    return dcrsdk_edition_on(memory) && *RAM(memory, S3K_RAM_TITLE_OPTION) == CHOICE_OPTIONS;
}

/* A, B and C held together on the Sound Test screen go back to the title.
 * Each button keeps its own job on that screen, so it takes all three at
 * once. It counts on the frame the last of the three goes down. */
#define BACK_BUTTONS (S3K_PAD_A | S3K_PAD_B | S3K_PAD_C)

static int back_buttons(const S3kMemory *memory, uint32_t held, uint32_t pressed)
{
    return (*RAM(memory, held) & BACK_BUTTONS) == BACK_BUTTONS && (*RAM(memory, pressed) & BACK_BUTTONS);
}

int dcrsdk_sound_test_back_pressed(const S3kMemory *memory)
{
    return dcrsdk_edition_on(memory) &&
           (back_buttons(memory, S3K_RAM_CTRL_1, S3K_RAM_CTRL_1_PRESSED) ||
            back_buttons(memory, S3K_RAM_CTRL_2, S3K_RAM_CTRL_2_PRESSED));
}

#else
typedef int dcrsdk_title_menu_unused;
#endif
