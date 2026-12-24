/* Tongara's DCRSDK Extras: TITLE SCREEN's BLUE SPHERE choice. Peter O'Hanlon (Tongara).
 *
 * The opening: Sonic & Knuckles' SEGA screen (src/sk_title.c, the start of
 * SK_Alone_Title_Screen) on a black page instead of a white one, faded in the
 * way Blue Sphere 32Y fades (each colour's red, green and blue a level nearer
 * together, a step every three frames), with S&K's SEGA voice and wait. Where
 * S&K stops the voice, the title music starts and Blue Sphere's own title comes
 * up from black behind the logo, the same way, already running. 72 frames
 * later the logo goes and this game's menu opens as Blue Sphere's own does when
 * A, B and C are held: the Starpost sound, then the screen scrolling up into
 * place over 16 frames, the NO WAY line and the characters with it
 * (menu_rise, as loc_4CF82).
 * Start before then skips to the finished title, as S&K's Start skips its
 * intro. Left alone until the demo, it goes the way into a special stage (Blue
 * Sphere 32Y's title goes to its special stage demos that way): the warp sound,
 * the fade to white and the white held as a stage loads, then the demo plays.
 *
 * The title is BlueSpheresTitle in Sonic & Knuckles ($04C8E4 to $04CEA6, its
 * objects $04CEAA to $04DA62, its line of big text $05B318 to $05B426), shown
 * as it is with Sonic 1 locked on before its menu opens: the full game, bright
 * colours and the four characters moving, with its heading, NO WAY!,
 * scrolling along the top. As A, B and C do there, the heading becomes GET BLUE
 * SPHERES ! as the menu opens; the menu is this game's choices (1 PLAYER,
 * COMPETITION, then OPTIONS and SOUND TEST, chosen as in src/dcrsdk_title_menu.c)
 * in Blue Sphere's own style (see "the menu, in Blue Sphere's own style" below),
 * with the copyright and the DCRSDK credit line where S3&K's title has them.
 * Start does what S3&K's title does, and when
 * the song has played twice through with nothing chosen ($4F7 frames, $424 on
 * PAL, as the 32X version's title waits), the next demo plays.
 *
 * The lock-on check is left out: its outcome with Sonic 1 is taken as given
 * (Blue_spheres_mode set, the menu not yet open, no progress), and Blue
 * Sphere's own RAM is not written, since S3&K keeps other things there. The
 * same goes for Player_option, which the NO WAY screen sets for Blue Sphere's
 * own character choice.
 *
 * The logo and the title on one screen: the title keeps its own video memory,
 * planes and palette lines 0 to 2. The logo's tiles are copied to tile $1E0,
 * free on this screen, and its map goes on plane B with the priority bit and
 * palette line 3 (unused by the title once its own menu's icons are left out),
 * a row up, as plane B is scrolled 8 lines down here: so it shows in front of
 * everything at the very place S&K draws it, in its own colours. The title is
 * set up in the frame S&K stops the voice; as that is all this game's own
 * arrangement, its 68000 time is not counted, so the title's first frame comes
 * straight after the SEGA screen's last.
 *
 * The credit's letters are S3&K's title text art, at $D000 as on the S3&K title:
 * this screen leaves $D000 to $DFFF free. They use palette line 3, where this
 * screen has its own colours, so a line interrupt below the menu's bumpers
 * loads the S3&K title's lines 2 and 3 for the lines below, and the next
 * frame's vertical interrupt puts this screen's own palette back for the top.
 * Below that line nothing of this screen uses lines 2 and 3 but the backdrop,
 * line 2's colour 0, which is left as it is. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_sk_title_symbols.h"
#include <string.h>

#if S3K_TONGARA_EXTRAS

#define TRY(x) do { S3kResult e_ = (x); if (e_ != S3K_OK) return e_; } while (0)
#define RAM_AT(m, a) ((m)->ram + ((a) & 0xffffu))

/* Sonic & Knuckles' ROM: Blue Sphere's title (sonic3k.asm names). */
#define PAL_SPHERES_TITLE_1        0x04cb36u   /* the bright palette: no progress */
#define NO_WAY_TEXT                0x04cc36u   /* aNoWayNoWayNoWa */
#define GET_TEXT                   0x04cc62u   /* aGetBlueSpheres */
#define MAP_BUMPER                 0x04d926u   /* Map_BlueSpheresIcon */
#define CHARACTER_PLACES           0x04d976u   /* word_4D976 */
#define ANI_CHARACTER_SPRITE       0x04da04u
#define MAP_COPYRIGHT              0x04da68u
#define CREDITS_TEXT_MAP           0x05b566u   /* CreditsText_PlaneMap */
#define CREDITS_TEXT_LETTER_I      0x05b5a6u
#define CREDITS_TEXT_PERIOD        0x05b636u
#define CREDITS_TEXT_LEFT_BRACKET  0x05b63au
#define CREDITS_TEXT_RIGHT_BRACKET 0x05b63eu
#define CREDITS_TEXT_AMPERSAND     0x05b642u
#define CREDITS_TEXT_EXCLAMATION   0x05b64au
#define CREDITS_TEXT_QUESTION      0x05b64eu
#define ART_NEM_CREDITS_TEXT       0x0dde34u
#define MAP_ENI_TITLE_FG           0x187cb0u
#define ART_KOS_CHARACTERS         0x187d1cu
#define MAP_CHARACTER_SPRITE       0x188e7cu
#define ART_KOS_CHARACTER_SPRITE   0x188f1eu
#define ART_KOS_NORMAL_TEXT        0x1897deu
#define MAP_ENI_TITLE_BG           0x189c4eu
#define ART_NEM_SK_LOGO            0x189c7cu

/* The objects' routines, by their address in the ROM. */
#define OBJ_TITLE                  0x04ceaau   /* Obj_SpheresTitle_4CEAA: here, the menu */
#define OBJ_MENU                   0x04cf82u   /* loc_4CF82, the open menu's routine */
#define OBJ_CHARACTERS             0x04d986u
#define OBJ_CHARACTER              0x04d9ecu
#define OBJ_COPYRIGHT              0x04da30u
#define OBJ_COPYRIGHT_DRAW         0x04da62u

/* Video memory and tiles. */
#define VRAM_TITLE_TEXT            0xb7e0u     /* ArtTile_BlueSphere_TitleText */
#define VRAM_SK_LOGO               0x32e0u     /* ArtTile_BlueSphere_BG */
#define VRAM_MISC                  0xa9c0u     /* ArtTile_BlueSphere_Misc */
#define MISC_WORDS                 0x6d0u
#define ART_TITLE_TEXT             0x05bfu
#define ART_TITLE_FG               0x2000u
#define ART_TITLE_BG               0x4197u
#define ART_CHARACTER_SPRITE       0x20feu
#define ART_COPYRIGHT              0x85b2u
#define PLANE_A                    0xc000u
#define PLANE_B                    0xe000u
#define PLANE_BYTES                0x1000u     /* 64 by 32 cells */
#define PLANE_ROW_BYTES            0x80u
#define FG_COMMAND                 0x43800003u /* plane A + $380 */
#define BG_COMMAND                 0x609c0003u /* plane B + $09C */
#define HEADING_PLACE              0x100u
#define NO_WAY_SCROLL_FG           0xfff0u     /* the NO WAY screen's planes, moved down */
#define NO_WAY_SCROLL_BG           0xfff8u
#define TEXT_TOP_ROW               0xff7000u
#define TEXT_BOTTOM_ROW            0xff7080u
#define LAYOUT                     0xff8000u   /* Level_layout_header */
#define OBJECT_BYTES               0x4au

/* The SEGA logo: S&K's tiles and map, and where it goes here. */
#define LOGO_FROM                  (SKT_ArtTile_SKTitle_Sega * 32u)
#define LOGO_TILE_COUNT            0x164u      /* the 0x1640 words S&K uploads */
#define LOGO_TILE                  0x1e0u      /* after the emblem, free on this screen */
#define LOGO_COLUMNS               40u
#define LOGO_ROWS                  28u
#define LOGO_BLANK                 0x2000u     /* the map's empty cell: tile 0, line 1 */
#define LOGO_CELL                  0xe000u     /* in front, palette line 3 */
#define OVERSEAS                   0x80u       /* Graphics_flags bit 7: the TM shows */
#define PAL_LINE_3                 0x60u       /* bytes into a palette */

/* The 32X version's wait before a demo: the song twice through. */
#define DEMO_WAIT                  0x4f7u
#define DEMO_WAIT_PAL              0x424u
#define PAL_CONSOLE                0x40u       /* Graphics_flags bit 6 */

/* The opening, in frames from the music's start. */
#define FADE_FRAMES                21u         /* Pal_Fade32Y: seven steps, one every three frames */
#define WARP_AT                    72u
#define VINT_FADE                  0x12u
#define SFX_ENTER_SS               0xafu
#define SFX_FLASH                  0x63u       /* sfx_Starpost, Blue Sphere's own sound as its menu opens */

/* This game's menu, as on the S3&K title. */
#define MENU_VRAM                  0xd000u
#define MENU_X                     0xf0u
#define MENU_Y                     0x140u      /* as on S3&K's title, once the screen has risen */
#define CREDIT_X                   0x158u      /* the credit line where S3&K's title has it (title_screen.c) */
#define CREDIT_Y                   0x14cu
#define CREDIT_ART                 0xe000u     /* palette line 3, in front */
#define LETTERS                    7u
#define MOST_SPRITES               80u
#define TITLE_SONG                 0x25u       /* TITLE MUSIC picks the song */

/* The line interrupt (register 10 counts lines to it, less one). */
#define SPLIT_LINE                 202u        /* below the menu's bumpers, above the credit */
#define LINE_INTERRUPTS            0x10u
#define COUNTER                    0x8a00u
#define COUNTER_OFF                0x8affu
#define REGISTER_0                 0x8000u
#define CRAM_LINE_2                0xc040u
#define PALETTE_LINE_2             0x40u

static uint32_t old_handler;
static int splitting;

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
static uint16_t menu_colours[32];          /* lines 2 and 3 below the split */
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
    uint8_t *command = RAM_AT(vdp->memory, S3K_RAM_H_INT_COUNTER_COMMAND);
    if (s3k_be16(command) == SPLIT_COUNTER)   /* (unless the next screen has set its own) */
        s3k_put16(command, old_counter_command);
    s3k_put32(RAM_AT(vdp->memory, S3K_RAM_H_INT_ADDRESS), old_handler);
    TRY(s3k_vdp_control_write(vdp, COUNTER_OFF));
    return s3k_vdp_control_write(vdp, (uint16_t)(REGISTER_0 | (vdp->registers[0] & ~LINE_INTERRUPTS)));
}

static int menu_up;                        /* the menu shown and taking input */
static int pressing;                       /* PRESS START shown: the logo gone, the menu not open yet */
static int skip_opening;                   /* Start pressed during the SEGA screen's fade */

static uint16_t word_at(const S3kMemory *m, uint32_t address)
{
    return s3k_be16(RAM_AT(m, address));
}

static void put_word(S3kMemory *m, uint32_t address, uint16_t value)
{
    s3k_put16(RAM_AT(m, address), value);
}

static S3kResult rom_byte(S3kMemory *m, uint32_t address, uint8_t *value)
{
    const uint8_t *p;
    TRY(s3k_rom_slice(&m->rom, address, 1, &p));
    *value = *p;
    return S3K_OK;
}

static S3kResult rom_word(S3kMemory *m, uint32_t address, uint16_t *value)
{
    const uint8_t *p;
    TRY(s3k_rom_slice(&m->rom, address, 2, &p));
    *value = s3k_be16(p);
    return S3K_OK;
}

static S3kResult rom_palette(S3kMemory *m, uint32_t source, uint32_t destination, size_t bytes)
{
    const uint8_t *p;
    TRY(s3k_rom_slice(&m->rom, source, bytes, &p));
    memcpy(RAM_AT(m, destination), p, bytes);
    return S3K_OK;
}

static S3kResult vram_command(S3kVdp *vdp, uint32_t command)
{
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(command >> 16)));
    return s3k_vdp_control_write(vdp, (uint16_t)command);
}

static uint32_t vram_write(uint16_t address)
{
    return ((uint32_t)(0x4000u | (address & 0x3fffu)) << 16) | (uint32_t)(address >> 14);
}

int dcrsdk_bs_title_on(const S3kMemory *memory)
{
    return DCRSDK_TITLE_SCREEN(memory) == DCRSDK_TITLE_BLUE_SPHERE &&
           !word_at(memory, S3K_RAM_SK_ALONE_FLAG);
}

/* ---- Blue Sphere 32Y's fade (Pal_FadeIn32Y, Pal_Fade32Y, Pal_Step32Y) ------------- */

/* One level ($2) of one of a colour's components nearer the target's. */
static uint16_t step_component(uint16_t colour, uint16_t target, uint16_t mask)
{
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s .component */
    uint16_t level = (uint16_t)(mask & (0u - mask));
    cpu_time(4, 4, 4, 4, 4, 4, 4);                                                  /* TONGARA-EXTRAS: 68000 time: the masks and the compare */
    uint16_t now = colour & mask, wanted = target & mask;
    if (now == wanted) {
        cpu_time(10, 16);                                                           /* TONGARA-EXTRAS: 68000 time: beq.s, rts */
        return colour;
    }
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (now > wanted) {
        cpu_time(10, 4, 16);                                                        /* TONGARA-EXTRAS: 68000 time: bhi.s, sub.w, rts */
        return (uint16_t)(colour - level);
    }
    cpu_time(8, 4, 16);                                                             /* TONGARA-EXTRAS: 68000 time: bhi.s, add.w, rts */
    return (uint16_t)(colour + level);
}

/* Pal_Step32Y: each component of each colour of Normal_palette a level nearer Target_palette's. */
static void palette_step(S3kMemory *m)
{
    cpu_time(8, 8, 4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i = 0; i < 64u; i++) {
        cpu_time(8, 8);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        uint16_t colour = word_at(m, SKT_Normal_palette + 2u * i);
        uint16_t target = word_at(m, SKT_Target_palette + 2u * i);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        colour = step_component(colour, target, 0x00eu);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        colour = step_component(colour, target, 0x0e0u);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        colour = step_component(colour, target, 0xe00u);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        put_word(m, SKT_Normal_palette + 2u * i, colour);
        cpu_time(i < 63u ? 10 : 14);                                                /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}

/* A frame of Pal_Fade32Y, after its Wait_VSync: a step every three frames, the first at once. */
static void fade_tick(S3kMemory *m)
{
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: subq.w */
    int16_t timer = (int16_t)(word_at(m, SKT_Palette_fade_timer) - 1u);
    put_word(m, SKT_Palette_fade_timer, (uint16_t)timer);
    if (timer >= 0) {
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bpl.s */
        return;
    }
    cpu_time(8, 16);                                                                /* TONGARA-EXTRAS: 68000 time: bpl.s, move.w */
    put_word(m, SKT_Palette_fade_timer, 3u - 1u);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_Step32Y */
    palette_step(m);
#if DCRSDK_TITLE_BACK
    dcrsdk_title_back_black_step();        /* TONGARA-EXTRAS: the B label comes in with the rest */
#endif
}

/* The SEGA screen's fade in, from src/sk_title.c in place of Pal_FadeFromBlack's loop (the
 * palette is already filled black there): Pal_Fade32Y, 21 frames, then one frame more so it
 * takes Pal_FadeFromBlack's 22 and the SEGA voice comes on S&K's frame. That last frame runs
 * Pal_Step32Y once more, in the place of S&K's last Pal_FromBlack: the palette is whole by
 * then, so it changes nothing, but it takes its time, and the voice is asked for as late in
 * its frame as S&K asks for it. Asked for at the frame's very start instead, the sound
 * driver did not start the voice until about 90 frames later. Start skips the fade. */
S3kResult dcrsdk_bs_title_sega_fade(S3kGameHost *h)
{
    S3kMemory *m = h->vdp->memory;
    skip_opening = 0;
    cpu_time(8, 16);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, clr.w */
    put_word(m, SKT_Palette_fade_timer, 0);
    for (unsigned frame = 0; frame < FADE_FRAMES + 1u; frame++) {
        cpu_time(16, 20);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
        *RAM_AT(m, S3K_RAM_VINT_ROUTINE) = VINT_FADE;
        TRY(s3k_game_wait_vsync(h, m));
        if (*RAM_AT(m, S3K_RAM_CTRL_1_PRESSED) & S3K_PAD_START) {
            skip_opening = 1;              /* to the finished title: S&K's wait ends on its next frame */
            put_word(m, S3K_RAM_DEMO_TIMER, 0);
            memcpy(RAM_AT(m, SKT_Normal_palette), RAM_AT(m, SKT_Target_palette), 128);
            return S3K_OK;
        }
        if (frame < FADE_FRAMES) {
            fade_tick(m);
        } else {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_Step32Y */
            palette_step(m);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(frame < FADE_FRAMES ? 10 : 14);                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    return S3K_OK;                         /* (S&K's rts after its loop is counted there) */
}

/* `levels` levels towards white, each component, white staying white: the warp's lift. */
static uint16_t lifted(uint16_t colour, unsigned levels)
{
    uint16_t out = 0;
    for (unsigned shift = 1; shift < 12u; shift += 4u) {
        unsigned level = ((colour >> shift) & 7u) + levels;
        out = (uint16_t)(out | ((level < 7u ? level : 7u) << shift));
    }
    return out;
}

/* ---- the menu's colours and the line interrupt -------------------------------------- */

static S3kResult menu_colours_set(S3kMemory *m, int lift)
{
    const uint8_t *palette;
    TRY(s3k_rom_slice(&m->rom, S3K_ROM_TITLE_FINAL_PAL + PALETTE_LINE_2, 64, &palette));
    for (unsigned i = 0; i < 32u; i++) {
        uint16_t colour = s3k_be16(palette + 2u * i);
        menu_colours[i] = lifted(colour, (unsigned)lift);
    }
    return S3K_OK;
}

/* The menu's lines 2 and 3, from line SPLIT_LINE down. */
S3kResult dcrsdk_bs_title_menu_line(S3kVdp *vdp)
{
    if (!splitting && !leaving)
        return s3k_vdp_control_write(vdp, COUNTER_OFF);
    int stepped = palette_stepped(vdp);   /* kept up to date while splitting, used once leaving */
    if (!splitting && stepped)
        for (unsigned i = 0; i < 32u; i++)
            menu_colours[i] = towards_black(menu_colours[i]);
    uint16_t colours[32];
    memcpy(colours, menu_colours, sizeof colours);
    colours[0] = s3k_be16(vdp->cram + PALETTE_LINE_2);   /* the backdrop */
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
    uint8_t *handler = RAM_AT(vdp->memory, S3K_RAM_H_INT_ADDRESS);
    if (!splitting && !leaving)
        old_handler = s3k_be32(handler);
    splitting = 1;
    leaving = 0;
    s3k_put32(handler, DCRSDK_BS_TITLE_MENU_LINE);
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(COUNTER | (SPLIT_LINE - 1u))));
    return s3k_vdp_control_write(vdp, (uint16_t)(REGISTER_0 | vdp->registers[0] | LINE_INTERRUPTS));
}

/* Leaving the screen: the line interrupt fades the menu out with the screen, then puts the
 * old handler back. */
static void leave(S3kMemory *m)
{
    if (!splitting)
        return;
    splitting = 0;
    leaving = LEAVING_FRAMES;
    uint8_t *command = RAM_AT(m, S3K_RAM_H_INT_COUNTER_COMMAND);
    old_counter_command = s3k_be16(command);
    s3k_put16(command, SPLIT_COUNTER);     /* the fade's V-int keeps the split's line */
}

/* S3&K's title text art at $D000, the credit's glyphs and the OPTIONS word after it. */
static S3kResult menu_load(S3kVdp *vdp, int lift)
{
    S3kMemory *m = vdp->memory;
    static uint8_t art[0x1000];
    const uint8_t *packed;
    size_t used, bytes;
    TRY(s3k_rom_slice(&m->rom, S3K_ROM_TITLE_TEXT_ART, m->rom.size - S3K_ROM_TITLE_TEXT_ART, &packed));
    TRY(s3k_nemesis(packed, m->rom.size - S3K_ROM_TITLE_TEXT_ART, art, sizeof art, &used, &bytes));
    TRY(vram_command(vdp, vram_write(MENU_VRAM)));
    for (size_t i = 0; i < bytes; i += 2)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(art + i)));
    if (!m->vanilla_mode)
        TRY(dcrsdk_title_credit_load(vdp, MENU_VRAM));
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    TRY(dcrsdk_title_back_load(vdp));   /* TONGARA-EXTRAS: the B label's tiles */
#endif
    dcrsdk_title_menu_place(MENU_VRAM, MENU_X, MENU_Y);
    dcrsdk_title_menu_letters(LETTERS);
    TRY(dcrsdk_title_screen_setup(vdp));   /* the OPTIONS word, and the unlocks */
    TRY(menu_colours_set(m, lift));
    return split_on(vdp);
}

/* ---- the SEGA logo on the title ------------------------------------------------------ */

static uint16_t logo_map[LOGO_COLUMNS * LOGO_ROWS];

static int logo_row_used(unsigned row)
{
    for (unsigned c = 0; c < LOGO_COLUMNS; c++)
        if (logo_map[row * LOGO_COLUMNS + c] != LOGO_BLANK)
            return 1;
    return 0;
}

/* The rows of plane B that show the logo: a row up, plane B being 8 lines down. show: 0 empty, 1 in front of the
 * characters, LOGO_BEHIND behind them. */
#define LOGO_BEHIND                2
static S3kResult logo_rows(S3kVdp *v, int show)
{
    for (unsigned row = 1; row < LOGO_ROWS; row++) {
        if (!logo_row_used(row))
            continue;
        TRY(vram_command(v, vram_write((uint16_t)(PLANE_B + (row - 1u) * PLANE_ROW_BYTES))));
        for (unsigned c = 0; c < LOGO_COLUMNS; c++) {
            uint16_t cell = logo_map[row * LOGO_COLUMNS + c], out = 0;
            if (show && cell != LOGO_BLANK)
                out = (uint16_t)((show == LOGO_BEHIND ? LOGO_CELL & 0x7fffu : LOGO_CELL) | (cell & 0x1800u) | ((cell & 0x7ffu) + LOGO_TILE));
            TRY(s3k_vdp_data_write(v, out));
        }
    }
    return S3K_OK;
}

/* The logo's tiles moved to LOGO_TILE, its map read again from the ROM (with S&K's TM cells
 * left empty on a Japanese console), and its colours, S&K's line 1, put in line 3. */
static S3kResult logo_move(S3kVdp *v)
{
    S3kMemory *m = v->memory;
    static uint8_t tiles[LOGO_TILE_COUNT * 32u];
    static const uint16_t tm_cells[] = { 0x35c, 0x35e, 0x360, 0x3ac, 0x3ae, 0x3b0 };   /* S&K's offsets, in bytes */
    memcpy(tiles, v->vram + LOGO_FROM, sizeof tiles);
    TRY(vram_command(v, vram_write((uint16_t)(LOGO_TILE * 32u))));
    for (size_t i = 0; i < sizeof tiles; i += 2)
        TRY(s3k_vdp_data_write(v, s3k_be16(tiles + i)));
    const uint8_t *packed;
    uint8_t decoded[sizeof logo_map];
    size_t used, bytes;
    TRY(s3k_rom_slice(&m->rom, SKT_MapEni_SKTitle_Sega, m->rom.size - SKT_MapEni_SKTitle_Sega, &packed));
    TRY(s3k_enigma(packed, m->rom.size - SKT_MapEni_SKTitle_Sega, 0, decoded, sizeof decoded, &used, &bytes));
    for (unsigned i = 0; i < LOGO_COLUMNS * LOGO_ROWS; i++)
        logo_map[i] = s3k_be16(decoded + 2u * i);
    if (!(*RAM_AT(m, S3K_RAM_GRAPHICS_FLAGS) & OVERSEAS))
        for (unsigned i = 0; i < sizeof tm_cells / sizeof tm_cells[0]; i++)
            logo_map[tm_cells[i] / 2u] = LOGO_BLANK;
    TRY(rom_palette(m, SKT_Pal_SKTitle_SegaBG, SKT_Target_palette + PAL_LINE_3, 32));
    TRY(rom_palette(m, SKT_Pal_SKTitle_SegaBG, SKT_Normal_palette + PAL_LINE_3, 32));
    return logo_rows(v, 1);
}

/* The logo gone: its rows of plane B empty, and line 3 the title's own again. */
static S3kResult logo_remove(S3kVdp *v)
{
    TRY(logo_rows(v, 0));
    return rom_palette(v->memory, PAL_SPHERES_TITLE_1 + PAL_LINE_3, SKT_Target_palette + PAL_LINE_3, 32);
}

#if DCRSDK_PRESS_START
/* The SEGA logo fades away as the title fades in: only its own palette line goes down, an even part of the way to
 * black each frame. It starts in front of the characters, while they are the dark ones, and goes behind them half
 * way, so it fades into the black background and never stands dark over them. */
#define LOGO_GOES_BEHIND           (FADE_FRAMES / 2u)
static S3kResult logo_fade(S3kVdp *v, unsigned frame)
{
    static uint16_t colours[16];
    S3kMemory *m = v->memory;
    for (unsigned i = 0; i < 16u; i++) {
        const uint32_t at = SKT_Normal_palette + PAL_LINE_3 + 2u * i;
        uint16_t colour = 0;
        if (frame == 1u)
            colours[i] = word_at(m, at);
        for (unsigned shift = 1; shift <= 9u; shift += 4u)
            colour |= (uint16_t)(((colours[i] >> shift & 7u) * (FADE_FRAMES - frame) + FADE_FRAMES / 2u) / FADE_FRAMES << shift);
        put_word(m, at, colour);
    }
    if (frame == LOGO_GOES_BEHIND)
        return logo_rows(v, LOGO_BEHIND);
    return frame == FADE_FRAMES ? logo_remove(v) : S3K_OK;
}
#endif

/* ---- the screen's routines, from Sonic & Knuckles --------------------------------- */

/* clearRAM: `longs` long words from `address`. */
static void clear_longs(S3kMemory *m, uint32_t address, unsigned longs)
{
    cpu_time(8, 4, 8);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i = 0; i < longs; i++)
        cpu_time(12, i + 1u < longs ? 10 : 14);                                     /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    memset(RAM_AT(m, address), 0, 4u * longs);
}

/* sub_4C8E4, on the SEGA screen: the queues and objects cleared and the video chip set up
 * for the title, but the screen kept (no Clear_DisplayData), only its two planes emptied
 * (the logo goes back on plane B after), and the palette left to the fade. */
static S3kResult set_up_screen(S3kGameHost *h)
{
    S3kVdp *v = h->vdp;
    S3kMemory *m = v->memory;
    static const uint16_t setup[] = { 0x8004, 0x8230, 0x8407, 0x9001, 0x9200, 0x8b03, 0x8720 };
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    put_word(m, S3K_RAM_KOS_COUNT, 0);
    clear_longs(m, S3K_LEVEL_KOS_STORED_REGISTERS, 0x1b);
    memset(&h->kos, 0, sizeof h->kos);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Clear_Nem_Queue */
    s3k_nem_queue_clear(m);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    for (unsigned i = 0; i < sizeof setup / sizeof setup[0]; i++) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        TRY(s3k_vdp_control_write(v, setup[i]));
    }
    cpu_time(16, 16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
    *RAM_AT(m, S3K_RAM_FULL_WATER) = 0;
    *RAM_AT(m, S3K_RAM_WATER_FLAG) = 0;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
    TRY(s3k_vdp_control_write(v, 0x8c81));
    for (unsigned plane = 0; plane < 2u; plane++) {
        TRY(vram_command(v, vram_write(plane ? PLANE_B : PLANE_A)));
        for (unsigned i = 0; i < PLANE_BYTES; i += 2)
            TRY(s3k_vdp_data_write(v, 0));
    }
    clear_longs(m, S3K_RAM_SPRITE_INPUT, 0x100);
    clear_longs(m, S3K_RAM_OBJECTS, 0x800);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    TRY(s3k_init_sprite_table(m));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    put_word(m, S3K_RAM_ZONE_ACT, 0);
    cpu_time(16, 24, 16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, rts */
    s3k_dma_queue_init(m);
    return S3K_OK;
}

/* Nem_Decomp to video memory. */
static S3kResult nemesis_to_vram(S3kVdp *v, uint32_t source, uint16_t address)
{
    S3kMemory *m = v->memory;
    static uint8_t art[0x2000];
    const uint8_t *packed;
    size_t used, bytes;
    cpu_time(28, 12, 20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, lea, jsr Nem_Decomp */
    TRY(s3k_rom_slice(&m->rom, source, m->rom.size - source, &packed));
    TRY(s3k_nemesis_shared(m, packed, m->rom.size - source, art, sizeof art, &used, &bytes));
    TRY(vram_command(v, vram_write(address)));
    cpu_nemesis_rows(1);
    for (size_t i = 0; i < bytes; i += 2)
        TRY(s3k_vdp_data_write(v, s3k_be16(art + i)));
    cpu_nemesis_rows(0);
    return S3K_OK;
}

static S3kResult kosinski(S3kMemory *m, uint32_t source, uint32_t *destination)
{
    const uint8_t *packed;
    size_t used, bytes;
    TRY(s3k_rom_slice(&m->rom, source, m->rom.size - source, &packed));
    TRY(s3k_kosinski(packed, m->rom.size - source, RAM_AT(m, *destination),
                     0x10000u - (*destination & 0xffffu), &used, &bytes));
    *destination += (uint32_t)bytes;
    return S3K_OK;
}

static S3kResult enigma(S3kMemory *m, uint32_t source, uint16_t tile)
{
    const uint8_t *packed;
    size_t used, bytes;
    TRY(s3k_rom_slice(&m->rom, source, m->rom.size - source, &packed));
    return s3k_enigma(packed, m->rom.size - source, tile, RAM_AT(m, LAYOUT), 0x4000u, &used, &bytes);
}

static S3kResult dma(S3kMemory *m, uint32_t source, uint16_t destination, uint16_t words)
{
    int queued;
    TRY(s3k_dma_queue_add(m, source, destination, words, &queued));
    return queued ? S3K_OK : S3K_OUTPUT_FULL;
}

/* sub_5B36C: a line of text in the credits font laid out as two rows of tiles.
 * Letters are two tiles wide; I and the punctuation one wide, the question mark two. */
typedef struct { uint8_t character; uint32_t tiles; uint8_t width, not_taken, to_copy; } Special;
static const Special specials[] = {
    { ' ', 0,                          1, 12, 0 },
    { '?', CREDITS_TEXT_QUESTION,      2, 12, 10 },
    { '!', CREDITS_TEXT_EXCLAMATION,   1, 8,  10 },
    { '&', CREDITS_TEXT_AMPERSAND,     2, 8,  10 },
    { ')', CREDITS_TEXT_RIGHT_BRACKET, 1, 8,  10 },
    { '(', CREDITS_TEXT_LEFT_BRACKET,  1, 8,  10 },
    { '.', CREDITS_TEXT_PERIOD,        1, 8,  10 },
    { 'I', CREDITS_TEXT_LETTER_I,      1, 8,  0 },
};

static S3kResult lay_out_text(S3kMemory *m, uint32_t text, uint16_t first_tile, uint16_t *width)
{
    cpu_time(12, 12, 4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    uint32_t top = TEXT_TOP_ROW, bottom = TEXT_BOTTOM_ROW;
    *width = 0;
    for (;;) {
        uint8_t c;
        TRY(rom_byte(m, text++, &c));
        cpu_time(4, 8);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
        if (c == 0) {
            cpu_time(10, 16);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s, rts */
            return S3K_OK;
        }
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
        const Special *special = NULL;
        for (unsigned i = 0; i < sizeof specials / sizeof specials[0]; i++) {
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b */
            if (c == specials[i].character) {
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: beq taken */
                special = &specials[i];
                break;
            }
            cpu_time(specials[i].not_taken);                                        /* TONGARA-EXTRAS: 68000 time: beq not taken */
        }
        uint32_t tiles;
        uint8_t tile_width;
        if (!special) {
            cpu_time(4, 8, 12, 8, 8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, subi.b, lea, lsl.w, adda.w */
            tiles = CREDITS_TEXT_MAP + ((uint32_t)(uint8_t)(c - 'A') << 3);
            tile_width = 2;
        } else if (!special->tiles) {
            cpu_time(4, 12, 12, 10);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, clr.w, clr.w, bra.s */
            *width = (uint16_t)(*width + 1u);
            put_word(m, top, 0);
            top += 2;
            put_word(m, bottom, 0);
            bottom += 2;
            continue;
        } else {
            cpu_time(4, 8);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, lea */
            if (special->to_copy)
                cpu_time(special->to_copy);                                         /* TONGARA-EXTRAS: 68000 time: bra.s */
            tiles = special->tiles;
            tile_width = special->width;
        }
        *width = (uint16_t)(*width + tile_width);
        for (unsigned row = 0; row < 2u; row++) {
            uint32_t *out = row ? &bottom : &top;
            for (unsigned i = 0; i < tile_width; i++) {
                uint16_t tile;
                cpu_time(8, 4, 8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w */
                TRY(rom_word(m, tiles, &tile));
                put_word(m, *out, (uint16_t)(tile + first_tile));
                tiles += 2;
                *out += 2;
            }
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
}

static S3kResult text_row(S3kVdp *v, uint32_t command, uint32_t row, uint16_t tiles_less_one)
{
    S3kMemory *m = v->memory;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    TRY(vram_command(v, command));
    for (uint16_t more = tiles_less_one;; more--) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        TRY(s3k_vdp_data_write(v, word_at(m, row)));
        row += 2;
        cpu_time(more ? 10 : 14);                                                   /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!more)
            return S3K_OK;
    }
}

/* sub_5B318: a line of big text on plane A, `place` bytes into it. */
static S3kResult draw_text(S3kVdp *v, uint32_t text, uint16_t place, uint16_t first_tile)
{
    uint16_t width;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5B36C */
    TRY(lay_out_text(v->memory, text, first_tile, &width));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(12, 8, 4, 4, 4, 12, 10, 8, 4, 4, 16, 12);                              /* TONGARA-EXTRAS: 68000 time: the plane address and its VDP commands */
    uint32_t top = vram_write((uint16_t)(place + PLANE_A));
    cpu_time(4, 4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subq.w */
    uint16_t less_one = (uint16_t)(width - 1u);
    TRY(text_row(v, top, TEXT_TOP_ROW, less_one));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    TRY(text_row(v, top + 0x800000u, TEXT_BOTTOM_ROW, less_one));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* sub_4CC96: the top 64 lines of plane A, the heading, scroll left. */
static void scroll_heading(S3kMemory *m)
{
    cpu_time(8, 4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned line = 0; line < 64u; line++) {
        uint32_t scroll = SKT_H_scroll_buffer + 4u * line;
        cpu_time(12, 8, line < 63u ? 10 : 14);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, dbf */
        put_word(m, scroll, (uint16_t)(word_at(m, scroll) - 2u));
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}

/* ---- the menu, in Blue Sphere's own style ----------------------------------------------- *
 *
 * Two pages of this game's choices, each line centred, in Blue Sphere's menu letters (its
 * START and CODE font, already in video memory with its art; P, N and a thicker 1, which it
 * lacks, drawn to match). Blue Sphere's two bumpers stand either side of the chosen line,
 * spinning and moving there as its own do (loc_4D6B8). Their stars take the line's
 * character's colours: Sonic's blue and Knuckles' red, Blue Sphere's own, on the first page,
 * and on the second Tails' oranges, as Blue Sphere 32Y has them, and a near black for
 * Robotnik. The colours go in palette line 3's entries 2, 3, 6 and 7, where Blue Sphere keeps
 * the stars' (the title uses line 3 for nothing else once the logo has gone). */
#define FONT_TILE                  0x54eu      /* ArtTile_BlueSphere_Misc: two tiles a letter */
#define DRAWN_TILE                 (MENU_VRAM / 32u + 66u)   /* after the credit and OPTIONS */
#define TEXT_ART                   0x8000u     /* in front, line 0: its 1 white, its 14 the edge */
#define MENU_TOP                   168         /* the first line's top; the second 16 lower */
#define MENU_GAP                   16
#define BUMPER_ART                 0xe598u     /* Blue Sphere's: in front, line 3, Misc+$4A */
#define BUMPER_OUT                 12          /* the bumpers' middles from the line's ends */
#define BUMPER_DOWN                5           /* and below its top */
#define SCREEN                     128
#define STARS_AT                   (PAL_LINE_3 + 2u * 2u)

/* The letters Blue Sphere lacks, drawn as its own are: 1 its white, e its grey-blue edge. */
static const char *const drawn_letters[3][12] = {
    { "........", "11111e..", "111111e.", "11ee11e.", "11e.11e.", "111111e.", "11111e..",
      "11eeee..", "11e.....", "11e.....", "11e.....", "eee....." },                      /* P */
    { "........", "11e.11e.", "111.11e.", "111111e.", "111111e.", "11e111e.", "11ee11e.",
      "11e.11e.", "11e.11e.", "11e.11e.", "11e.11e.", "eee.eee." },                      /* N */
    { "........", "..11e...", ".111e...", "1111e...", "ee11e...", "..11e...", "..11e...",
      "..11e...", "..11e...", "..11e...", "..11e...", "..eee..." },                      /* 1, as thick as I */
};

static uint16_t letter_tile(char c)
{
    static const char font[] = "LEVCOD:";
    static const char more[] = "IFUTYMAXSGR";
    if (c == 'P') return DRAWN_TILE;
    if (c == 'N') return DRAWN_TILE + 2u;
    if (c == '1') return DRAWN_TILE + 4u;
    for (unsigned i = 0; font[i]; i++)
        if (font[i] == c) return (uint16_t)(FONT_TILE + 2u * (2u + i));
    for (unsigned i = 0; more[i]; i++)
        if (more[i] == c) return (uint16_t)(FONT_TILE + 2u * (29u + i));
    return 0;
}

static S3kResult drawn_letters_load(S3kVdp *v)
{
    TRY(vram_command(v, vram_write((uint16_t)(DRAWN_TILE * 32u))));
    for (unsigned g = 0; g < 3u; g++)
        for (unsigned row = 0; row < 16u; row++)
            for (unsigned half = 0; half < 8u; half += 4u) {
                uint16_t word = 0;
                for (unsigned i = 0; i < 4u; i++) {
                    char c = row < 12u ? drawn_letters[g][row][half + i] : '.';
                    word = (uint16_t)(word << 4 | (c == '1' ? 1u : c == 'e' ? 14u : 0u));
                }
                TRY(s3k_vdp_data_write(v, word));
            }
    return S3K_OK;
}

static const char *const page_text[2][2] = { { "1 PLAYER", "COMPETITION" }, { "OPTIONS", "SOUND TEST" } };
enum { CHOICE_ONE_PLAYER, CHOICE_COMPETITION, CHOICE_SOUND_TEST, CHOICE_OPTIONS };

static unsigned page_lines(const S3kMemory *m, unsigned page)
{
    return page == 0 || *RAM_AT(m, S3K_RAM_LEVEL_SELECT) || *RAM_AT(m, S3K_RAM_LEVEL_SELECT + 1u) ? 2u : 1u;
}

static int text_x(const char *text) { return 160 - 4 * (int)strlen(text); }

/* The stars' colours for each line: Sonic, Knuckles; Tails, Robotnik. */
static const uint16_t star_colours[2][2][4] = {
    { { 0x0e48, 0x0c04, 0x0e00, 0x0800 }, { 0x084e, 0x040c, 0x000e, 0x0008 } },
    { { 0x048e, 0x004a, 0x006e, 0x0048 }, { 0x0666, 0x0222, 0x0444, 0x0000 } },
};

typedef struct { int32_t x, y; int16_t x_vel, y_vel; } Bumper;
static Bumper bumpers[2];
static unsigned menu_page, menu_line, bumper_frame, bumper_timer;
static int stars_shown;
#if DCRSDK_PRESS_START
/* PRESS START's: green, in the steps the others have */
static const uint16_t press_start_stars[4] = { 0x06a6, 0x0040, 0x0080, 0x0020 };
#define STARS_PRESS_START          4
#endif

static void bumper_targets(unsigned page, unsigned line, int16_t x[2], int16_t *y)
{
    const char *text = page_text[page][line];
    int left = text_x(text);
    x[0] = (int16_t)(SCREEN + left - BUMPER_OUT);
    x[1] = (int16_t)(SCREEN + left + 8 * (int)strlen(text) + BUMPER_OUT);
    *y = (int16_t)(SCREEN + MENU_TOP + MENU_GAP * (int)line + BUMPER_DOWN);
}

/* loc_4D6B8's step along one axis: towards the place, four times as hard heading away,
 * stopping on it once slow enough. */
static int16_t bumper_axis(int32_t position, int16_t velocity, int16_t target, int16_t push, int16_t slow)
{
    int16_t at = (int16_t)(position >> 16);
    if (at == target && (uint16_t)(velocity + slow / 2) <= (uint16_t)slow)
        return 0;
    int16_t d = push;
    if (target >= at) {
        if (velocity < 0)
            d = (int16_t)(d * 4);
    } else {
        d = (int16_t)-push;
        if (velocity >= 0)
            d = (int16_t)(d * 4);
    }
    return (int16_t)(velocity + d);
}

static void stars_set(S3kMemory *m)
{
    int shown = (int)(menu_page * 2u + menu_line);
    const uint16_t *c = star_colours[menu_page][menu_line];
#if DCRSDK_PRESS_START
    if (pressing) {
        shown = STARS_PRESS_START;
        c = press_start_stars;
    }
#endif
    if (shown == stars_shown)
        return;
    stars_shown = shown;
    static const unsigned entries[4] = { 0, 1, 4, 5 };   /* 2, 3, 6 and 7, from STARS_AT */
    for (unsigned i = 0; i < 4u; i++) {
        put_word(m, SKT_Normal_palette + STARS_AT + 2u * entries[i], c[i]);
        put_word(m, SKT_Target_palette + STARS_AT + 2u * entries[i], c[i]);
    }
}

static void choice_place(uint8_t choice, unsigned *page, unsigned *line)
{
    *page = choice == CHOICE_OPTIONS || choice == CHOICE_SOUND_TEST;
    *line = choice == CHOICE_COMPETITION || choice == CHOICE_SOUND_TEST;
}

/* The menu set up as it opens: the bumpers at the chosen line, still. */
static void menu_start(S3kMemory *m)
{
    int16_t x[2], y;
    choice_place(*RAM_AT(m, S3K_RAM_TITLE_OPTION), &menu_page, &menu_line);
    bumper_targets(menu_page, menu_line, x, &y);
    for (unsigned b = 0; b < 2u; b++) {
        bumpers[b].x = (int32_t)x[b] << 16;
        bumpers[b].y = (int32_t)y << 16;
        bumpers[b].x_vel = bumpers[b].y_vel = 0;
    }
    bumper_frame = 0;
    bumper_timer = 2;
    stars_shown = -1;
    stars_set(m);
}

static void bumpers_spin(void)
{
    if (bumper_timer-- == 0) {
        bumper_timer = 2;
        bumper_frame = (bumper_frame + 1u) & 7u;
    }
}

#if DCRSDK_PRESS_START
/* PRESS START, flashing where the menu will be, a bumper spinning at each side */
static const char press_start_text[] = "PRESS START";
#define PRESS_START_TOP MENU_TOP           /* the menu's first line: the bumpers are there already as it opens */

static void press_start_place(S3kMemory *m)
{
    int left = text_x(press_start_text);
    menu_page = menu_line = 0;             /* Sonic's colours on the stars */
    for (unsigned b = 0; b < 2u; b++) {
        int x = SCREEN + (b ? left + 8 * (int)strlen(press_start_text) + BUMPER_OUT : left - BUMPER_OUT);
        bumpers[b].x = (int32_t)x << 16;
        bumpers[b].y = (int32_t)(SCREEN + PRESS_START_TOP + BUMPER_DOWN) << 16;
        bumpers[b].x_vel = bumpers[b].y_vel = 0;
    }
    bumper_frame = 0;
    bumper_timer = 2;
    stars_shown = -1;
    stars_set(m);
}
#endif

/* Each frame: the choice's line, the bumpers moving to it and spinning (loc_4D6B8, then
 * MoveSprite2, then the frame every 3), the stars' colours. */
static void menu_step(S3kMemory *m)
{
    int16_t x[2], y;
    choice_place(*RAM_AT(m, S3K_RAM_TITLE_OPTION), &menu_page, &menu_line);
    bumper_targets(menu_page, menu_line, x, &y);
    for (unsigned b = 0; b < 2u; b++) {
        Bumper *p = &bumpers[b];
        p->x_vel = bumper_axis(p->x, p->x_vel, x[b], 0x40, 0x100);
        p->y_vel = bumper_axis(p->y, p->y_vel, y, 0x80, 0x200);
        p->x += (int32_t)p->x_vel * 256;
        p->y += (int32_t)p->y_vel * 256;
    }
    bumpers_spin();
    stars_set(m);
}

/* A line of words: a sprite piece for each letter, two tiles tall. */
static S3kResult line_draw(S3kMemory *m, const char *text, int y)
{
    {
        uint8_t pieces[11 * 6];
        unsigned count = 0;
        for (unsigned i = 0; text[i]; i++) {
            if (text[i] == ' ')
                continue;
            uint8_t *p = pieces + 6u * count++;
            uint16_t tile = letter_tile(text[i]);
            p[0] = 0;
            p[1] = 1;                      /* one tile wide, two tall */
            p[2] = (uint8_t)(tile >> 8);
            p[3] = (uint8_t)tile;
            p[4] = 0;
            p[5] = (uint8_t)(8u * i);
        }
        unsigned drawn = *RAM_AT(m, S3K_RAM_SPRITES_DRAWN);
        if (drawn + count > MOST_SPRITES)
            return S3K_OK;
        TRY(s3k_render_sprite_pieces(m, pieces, 6u * count, count, TEXT_ART,
                                     (uint16_t)(SCREEN + text_x(text)), (uint16_t)(SCREEN + y), 0, &drawn));
        *RAM_AT(m, S3K_RAM_SPRITES_DRAWN) = (uint8_t)drawn;
    }
    return S3K_OK;
}

/* The page's words. */
static S3kResult words_draw(S3kMemory *m)
{
    for (unsigned n = 0; n < page_lines(m, menu_page); n++)
        TRY(line_draw(m, page_text[menu_page][n], MENU_TOP + MENU_GAP * (int)n));
    return S3K_OK;
}

/* The bumpers at the front of the sprite table, in front of the characters, as Blue Sphere's
 * (priority 0) are: their frame from Map_BlueSpheresIcon, the right one mirrored. */
static S3kResult bumpers_draw(S3kMemory *m)
{
    unsigned drawn = *RAM_AT(m, S3K_RAM_SPRITES_DRAWN);
    if (drawn + 2u > MOST_SPRITES)
        return S3K_OK;
    uint16_t offset;
    TRY(rom_word(m, MAP_BUMPER + 2u * bumper_frame, &offset));
    const uint8_t *piece;
    TRY(s3k_rom_slice(&m->rom, MAP_BUMPER + offset + 2u, 6, &piece));
    int dy = (int8_t)piece[0], dx = (int16_t)s3k_be16(piece + 4);
    unsigned width = 8u * (((unsigned)piece[1] >> 2) + 1u);
    uint8_t *table = RAM_AT(m, S3K_RAM_SPRITE_TABLE);
    memmove(table + 16, table, 8u * drawn);
    for (unsigned b = 0; b < 2u; b++) {
        uint8_t *e = table + 8u * b;
        uint16_t tile = (uint16_t)(BUMPER_ART + s3k_be16(piece + 2));
        int x = dx;
        if (b) {
            tile ^= 0x0800u;
            x = -dx - (int)width;
        }
        s3k_put16(e, (uint16_t)((bumpers[b].y >> 16) + dy));
        e[2] = piece[1];
        s3k_put16(e + 4, tile);
        s3k_put16(e + 6, (uint16_t)((bumpers[b].x >> 16) + x));
    }
    drawn += 2u;
    for (unsigned i = 0; i < drawn; i++)
        table[8u * i + 3u] = (uint8_t)(i + 1u < drawn ? i + 1u : 0u);
    *RAM_AT(m, S3K_RAM_SPRITES_DRAWN) = (uint8_t)drawn;
    return S3K_OK;
}

typedef struct { S3kGameHost *host; uint32_t object; } Selection;

/* The menu draws itself (words_draw, bumpers_draw), so the choosing step draws nothing. */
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

/* The choice moved as on S3&K's title, where Blue Sphere's menu would be; once it is shown. */
static S3kResult selection(S3kGameHost *h, uint32_t object)
{
    S3kMemory *m = h->vdp->memory;
    if (!menu_up)
        return S3K_OK;
    S3kObject o;
    memcpy(o.bytes, RAM_AT(m, object), sizeof o.bytes);
    Selection s = { h, object };
    TRY(dcrsdk_title_selection_step(m, &o, no_draw, sound, &s));
    memcpy(RAM_AT(m, object), o.bytes, sizeof o.bytes);
    menu_step(m);
    return S3K_OK;
}

/* ---- the objects ------------------------------------------------------------------ */

/* loc_4D9EC: a character, animating as in the full game. */
static S3kResult character(S3kMemory *m, uint32_t a)
{
    cpu_time(12, 8, 12, 20);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, lea, jsr Animate_SpriteIrregularDelay */
    TRY(s3k_animate_sprite(&m->rom, (S3kObject *)(void *)RAM_AT(m, a), ANI_CHARACTER_SPRITE, 1));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m, a);
}

/* Obj_SpheresTitle_4D986: the four characters, in this slot and the three after it. */
static S3kResult characters(S3kMemory *m, uint32_t first)
{
    cpu_time(8, 4, 4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, movea.l, moveq */
    uint32_t place = CHARACTER_PLACES, a = first;
    for (int n = 3; n >= 0; n--, a += OBJECT_BYTES, place += 4) {
        uint8_t *o = RAM_AT(m, a);
        uint16_t x, y, offset;
        uint8_t frame;
        TRY(rom_word(m, place, &x));
        TRY(rom_word(m, place + 2u, &y));
        cpu_time(24, 16, 16, 16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
        s3k_put32(o + 12, MAP_CHARACTER_SPRITE);
        s3k_put16(o + 10, ART_CHARACTER_SPRITE);
        s3k_put16(o + 16, x);
        s3k_put16(o + 20, y);
        cpu_time(12, 10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s (the menu not open: not raised) */
        cpu_time(16, 16, 16, 20, 12, 4, 4, 12, 18, 16, 8);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.l, move.b, move.w, add.w, lea, adda.w, move.b, lea */
        s3k_put16(o + 8, 0x180);
        o[7] = 0x10;
        o[6] = 0x10;
        s3k_put32(o, OBJ_CHARACTER);
        o[32] = (uint8_t)n;
        TRY(rom_word(m, ANI_CHARACTER_SPRITE + 2u * (unsigned)n, &offset));
        TRY(rom_byte(m, ANI_CHARACTER_SPRITE + (uint32_t)(int32_t)(int16_t)offset, &frame));
        o[34] = frame;
        cpu_time(n == 0 ? 14 : 10);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    return character(m, first);
}

static S3kResult object_step(S3kGameHost *h, uint32_t code, uint32_t a, int *handled)
{
    S3kMemory *m = h->vdp->memory;
    uint8_t *o = RAM_AT(m, a);
    *handled = 1;
    switch (code) {
    case OBJ_TITLE:
        cpu_time(12, 8);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        s3k_put32(o, OBJ_MENU);            /* this game's menu in place of the wait for A, B and C */
        return selection(h, a);
    case OBJ_MENU:
        return selection(h, a);
    case OBJ_CHARACTERS:
        return characters(m, a);
    case OBJ_CHARACTER:
        return character(m, a);
    case OBJ_COPYRIGHT:
        cpu_time(24, 16, 16, 16, 16, 16, 16, 20);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.b, move.b, move.l */
        s3k_put32(o + 12, MAP_COPYRIGHT);
        s3k_put16(o + 10, ART_COPYRIGHT);
        s3k_put16(o + 16, 0x180);
        s3k_put16(o + 20, 0x150);                                                   /* 2 higher than Blue Sphere's: where S3&K's title has its copyright */
        s3k_put16(o + 8, 0x80);
        o[7] = 0x2c;
        o[6] = 4;
        s3k_put32(o, OBJ_COPYRIGHT_DRAW);
        /* fall through */
    case OBJ_COPYRIGHT_DRAW:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m, a);
    default:
        *handled = 0;
        return S3K_OK;
    }
}

static S3kResult object(void *user, S3kMemory *m, uint32_t code, uint32_t *a, uint16_t *n)
{
    S3kGameHost *h = user;
    int handled;
    TRY(object_step(h, code, *a, &handled));
    if (handled)
        return S3K_OK;
    return h->object ? h->object(h->object_user, m, code, a, n) : S3K_UNMAPPED;
}

static S3kResult sprites(S3kGameHost *h)
{
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
    TRY(s3k_process_sprites(h->vdp->memory, object, h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    return s3k_render_sprite_queue(h->vdp->memory);
}

static S3kResult code_sound(void *user, uint8_t value)
{
    S3kGameHost *host = user;
    return s3k_play_sfx(host->vdp->memory, value, host->bus, host->bus_user);
}

/* Each frame once the menu is up: S3&K's title codes, as its title runs them, the credit
 * line and the menu's second page. */
static S3kResult menu_extras(S3kGameHost *h)
{
    S3kMemory *m = h->vdp->memory;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    TRY(dcrsdk_title_back_draw(m, 1));   /* TONGARA-EXTRAS: the B label, bottom left: the heading runs along the top */
#endif
#if DCRSDK_PRESS_START
    if (pressing) {
        bumpers_spin();
        stars_set(m);
        if (!dcrsdk_press_start_flash())
            return S3K_OK;                 /* the bumpers go on and off with the words */
        TRY(line_draw(m, press_start_text, PRESS_START_TOP));
        return bumpers_draw(m);
    }
#endif
    if (!menu_up)
        return S3K_OK;
    TRY(s3k_title_level_select_code(m, code_sound, h));
#if DCRSDK_CHEATS_NEED_CODE
    TRY(dcrsdk_cheats_code_frame(h));
#endif
    if (!m->vanilla_mode)
        TRY(dcrsdk_title_credit_draw(m, (uint16_t)(CREDIT_ART | (MENU_VRAM / 32u)), CREDIT_X, CREDIT_Y));
    TRY(words_draw(m));
    return bumpers_draw(m);
}

/* Pal_AddColor2: a colour a level nearer white, red first, then green, then blue. */
static uint16_t towards_white(uint16_t colour)
{
    if ((colour & 0x00eu) != 0x00eu)
        return (uint16_t)(colour + 0x002u);
    if ((colour & 0x0e0u) != 0x0e0u)
        return (uint16_t)(colour + 0x020u);
    if ((colour & 0xe00u) != 0xe00u)
        return (uint16_t)(colour + 0x200u);
    return colour;
}

/* Each frame of the fade: the menu's colours, set by the line interrupt, step with the rest. */
static S3kResult to_white_frame(void *user, S3kMemory *m)
{
    for (unsigned i = 0; i < 32u; i++)
        menu_colours[i] = towards_white(menu_colours[i]);
    return s3k_game_wait_vsync(user, m);
}

/* When nothing has been pressed, the way into a special stage, as Blue Sphere 32Y's title
 * goes to its special stage demos: the music stopped (cmd_Stop), the warp sound
 * (sfx_EnterSS, as the giant ring's SSEntryFlash_GoSS plays it), the screen faded to white
 * (Pal_FadeToWhite, 22 frames), the menu with it, and the white held while the stage would
 * load (about 118 frames on the console, as measured for SPECIAL STAGE LOADING). */
#define CMD_STOP 0xe2u
#define WHITE_HOLD_FRAMES 118u
static S3kResult to_white(S3kGameHost *h)
{
    S3kMemory *m = h->vdp->memory;
    cpu_time(4, 18);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m, CMD_STOP, h->bus, h->bus_user));
    cpu_time(4, 20);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m, SFX_ENTER_SS, h->bus, h->bus_user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToWhite */
    TRY(s3k_pal_fade_out(m, S3K_FADE_TO_WHITE, to_white_frame, h));
    for (unsigned frame = 0; frame < WHITE_HOLD_FRAMES; frame++) {
        *RAM_AT(m, S3K_RAM_VINT_ROUTINE) = VINT_FADE;
        TRY(s3k_game_wait_vsync(h, m));
    }
    /* TONGARA-EXTRAS: the title's sprites out of the table while all is white. The demo's
     * first frames send the table before they draw their own sprites, and the label and
     * credit showed there as the white faded. */
    memset(RAM_AT(m, S3K_RAM_SPRITE_TABLE), 0, S3K_RAM_SPRITE_END - S3K_RAM_SPRITE_TABLE);   /* TONGARA-EXTRAS */
    return S3K_OK;
}

/* loc_4CF82's rise as the menu opens: while V_scroll_value is not 0 the planes rise a line
 * a frame (the NO WAY line with them), the background every other frame, and the four
 * characters a line a frame. */
static void menu_rise(S3kMemory *m)
{
    cpu_time(12, 12);                                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    uint16_t fg = word_at(m, SKT_V_scroll_value);
    if (!fg) {
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: (taken) */
        return;
    }
    cpu_time(8, 16);                                                                /* TONGARA-EXTRAS: 68000 time: (not taken), addq.w */
    fg = (uint16_t)(fg + 1u);
    put_word(m, SKT_V_scroll_value, fg);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: btst */
    if (fg & 1u) {
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: (taken) */
    } else {
        cpu_time(8, 16);                                                            /* TONGARA-EXTRAS: 68000 time: (not taken), addq.w */
        put_word(m, SKT_V_scroll_value + 2u, (uint16_t)(word_at(m, SKT_V_scroll_value + 2u) + 1u));
    }
    cpu_time(8, 4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned n = 0; n < 4u; n++) {
        uint8_t *y = RAM_AT(m, SKT_Reserved_object_3 + n * OBJECT_BYTES + 20u);
        cpu_time(16, 8, n == 3u ? 14 : 10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, lea, dbf */
        s3k_put16(y, (uint16_t)(s3k_be16(y) - 1u));
    }
}

static int start_pressed(const S3kMemory *m)
{
    return ((*RAM_AT(m, S3K_RAM_CTRL_1_PRESSED) | *RAM_AT(m, S3K_RAM_CTRL_2_PRESSED)) & S3K_PAD_START) != 0;
}

/* The finished title: the logo gone, the palette whole and the menu up. `lift`: levels
 * towards white, for the warp. */
static S3kResult menu_appears(S3kVdp *v, int lift)
{
    S3kMemory *m = v->memory;
    TRY(logo_remove(v));
    TRY(menu_load(v, lift));
    TRY(drawn_letters_load(v));
    /* As A, B and C do on Blue Sphere's own title (loc_4CEC8): the heading becomes GET BLUE SPHERES ! */
    TRY(draw_text(v, GET_TEXT, HEADING_PLACE, ART_TITLE_TEXT));
    for (unsigned i = 0; i < 64u; i++) {
        uint16_t colour = word_at(m, SKT_Target_palette + 2u * i);
        put_word(m, SKT_Normal_palette + 2u * i, lifted(colour, (unsigned)lift));
    }
    menu_start(m);
    menu_up = 1;
    return S3K_OK;
}

#if DCRSDK_PRESS_START
/* The logo gone and PRESS START up, over the title as it runs before its menu: the planes still down, NO WAY!
 * still going by. */
static S3kResult press_start_appears(S3kVdp *v)
{
    S3kMemory *m = v->memory;
    TRY(logo_remove(v));
    TRY(menu_load(v, 0));
    TRY(drawn_letters_load(v));
    memcpy(RAM_AT(m, SKT_Normal_palette), RAM_AT(m, SKT_Target_palette), 128);
    press_start_place(m);
    pressing = 1;
    return S3K_OK;
}
#endif

/* The opening over: PRESS START, or the menu at once where the title goes without it */
static S3kResult opening_over(S3kGameHost *h, int noise)
{
#if DCRSDK_PRESS_START
    if (dcrsdk_press_start_waiting())
        return press_start_appears(h->vdp);
#endif
    if (noise)
        TRY(s3k_play_sfx(h->vdp->memory, SFX_FLASH, h->bus, h->bus_user));
    return menu_appears(h->vdp, 0);
}

/* The title does not take this press again */
static void start_taken(S3kMemory *m)
{
    *RAM_AT(m, S3K_RAM_CTRL_1_PRESSED) &= (uint8_t)~S3K_PAD_START;
    *RAM_AT(m, S3K_RAM_CTRL_2_PRESSED) &= (uint8_t)~S3K_PAD_START;
}

/* BlueSpheresTitle's setting up, done in the frame the SEGA voice stops (see the top). */
static S3kResult title_set_up(S3kGameHost *h)
{
    S3kVdp *v = h->vdp;
    S3kMemory *m = v->memory;
    TRY(set_up_screen(h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4CCA6 (the lock-on check: Sonic 1) */

    /* sub_4CB1A: the bright palette, there being no progress. */
    cpu_time(8, 18, 12, 12, 8, 12, 4);                                              /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_4CB1A, lea, tst.b, bne.s, lea, moveq */
    for (unsigned i = 0; i < 64u; i++)
        cpu_time(12, i < 63u ? 10 : 14);                                            /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    TRY(rom_palette(m, PAL_SPHERES_TITLE_1, SKT_Target_palette, 128));
    memset(RAM_AT(m, SKT_Normal_palette), 0, 128);   /* the title from black (Pal_FadeIn32Y's fill) */

    TRY(logo_move(v));                     /* before the title's art takes the logo's old tiles */
    TRY(nemesis_to_vram(v, ART_NEM_CREDITS_TEXT, VRAM_TITLE_TEXT));
    TRY(nemesis_to_vram(v, ART_NEM_SK_LOGO, VRAM_SK_LOGO));
    uint32_t end = 0xff0000u;
    cpu_time(12, 12, 20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
    TRY(kosinski(m, ART_KOS_CHARACTERS, &end));
    cpu_time(12, 20);                                                               /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
    TRY(kosinski(m, ART_KOS_CHARACTER_SPRITE, &end));
    cpu_time(4, 8, 12, 8, 20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, move.l, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m, 0xff0000u, 0, (uint16_t)((end & 0xffffu) >> 1)));
    end = 0xff4000u;
    cpu_time(12, 12, 20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
    TRY(kosinski(m, ART_KOS_NORMAL_TEXT, &end));
    cpu_time(12, 8, 8, 20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m, 0xff4000u, VRAM_MISC, MISC_WORDS));

    size_t used;
    cpu_time(8, 12, 8, 20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
    TRY(enigma(m, MAP_ENI_TITLE_FG, ART_TITLE_FG));
    cpu_time(8, 12, 4, 4, 20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    TRY(s3k_plane_map_to_vram(v, RAM_AT(m, LAYOUT), 0x4000u, FG_COMMAND, 39, 15, &used));
    cpu_time(8, 12, 8, 20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
    TRY(enigma(m, MAP_ENI_TITLE_BG, ART_TITLE_BG));
    cpu_time(8, 12, 4, 4, 20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    TRY(s3k_plane_map_to_vram(v, RAM_AT(m, LAYOUT), 0x4000u, BG_COMMAND, 11, 7, &used));

    /* The menu not open yet: NO WAY!, with the planes moved down. (Player_option is left alone.) */
    cpu_time(8, 12, 8, 8, 16, 24);                                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s, lea, move.w, move.l */
    put_word(m, SKT_V_scroll_value, NO_WAY_SCROLL_FG);
    put_word(m, SKT_V_scroll_value + 2u, NO_WAY_SCROLL_BG);
    cpu_time(8, 8, 20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr sub_5B318 */
    TRY(draw_text(v, NO_WAY_TEXT, HEADING_PLACE, ART_TITLE_TEXT));
    cpu_time(12, 10);                                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s (the full game) */

    cpu_time(24, 24, 24);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l */
    s3k_put32(RAM_AT(m, SKT_Player_1), OBJ_TITLE);
    s3k_put32(RAM_AT(m, SKT_Player_2), OBJ_COPYRIGHT);
    s3k_put32(RAM_AT(m, SKT_Reserved_object_3), OBJ_CHARACTERS);
#if DCRSDK_TITLE_BACK
    TRY(dcrsdk_title_back_load(v));        /* TONGARA-EXTRAS: the B label from the title's first frame, */
    dcrsdk_title_back_blacken(7);          /* TONGARA-EXTRAS: black with the rest */
#endif
    TRY(sprites(h));
    cpu_time(12, 8, 16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
    return s3k_vdp_control_write(v, (uint16_t)(word_at(m, SKT_VDP_reg_1_command) | 0x40u));
}

/* ---- the screen -------------------------------------------------------------------- */

/* From src/sk_title.c, where S&K stops the SEGA voice. */
S3kResult dcrsdk_bs_title_screen(S3kGameHost *h)
{
    S3kVdp *v = h->vdp;
    S3kMemory *m = v->memory;
    int skip = skip_opening || (*RAM_AT(m, S3K_RAM_CTRL_1_PRESSED) & S3K_PAD_START);
    skip_opening = 0;
    menu_up = 0;
    pressing = 0;
#if DCRSDK_PRESS_START
    dcrsdk_press_start_begin(m);
#endif
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: this game's own arrangement (see the top) */
    S3kResult e = title_set_up(h);
    cpu_uncounted(0);
    TRY(e);

    cpu_time(4, 20);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(s3k_play_music(m, TITLE_SONG, h->bus, h->bus_user));
    /* The 32X version's wait before a demo, from the music's start (Title32Y_Music). */
    int pal = (*RAM_AT(m, S3K_RAM_GRAPHICS_FLAGS) & PAL_CONSOLE) != 0;
    cpu_time(16, 16, pal ? 8 : 10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (pal)
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
    put_word(m, S3K_RAM_DEMO_TIMER, pal ? DEMO_WAIT_PAL : DEMO_WAIT);
#if DCRSDK_TITLE_WAITS_FOR_MUSIC   /* TONGARA-EXTRAS */
    dcrsdk_title_song_started(m);   /* TONGARA-EXTRAS: TITLE MUSIC: the title lasts as long as its song */
#endif   /* TONGARA-EXTRAS */

    /* Pal_FadeIn32Y, with the title running: its steps after each Wait_VSync, as Pal_Fade32Y. */
    cpu_time(16, 20, 8, 16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr Pal_FillBlack, moveq, clr.w */
    put_word(m, SKT_Palette_fade_info, 63);
    put_word(m, SKT_Palette_fade_timer, 0);
    unsigned frame = 0;                    /* frames since the music started */
    if (skip) {
        TRY(opening_over(h, 0));
        start_taken(m);
    }

    for (;;) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM_AT(m, S3K_RAM_VINT_ROUTINE) = 0x1a;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
        TRY(s3k_game_process_kos(h, m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Wait_VSync */
        *RAM_AT(m, S3K_RAM_VINT_ROUTINE) = 0x1a;
        TRY(s3k_game_wait_vsync(h, m));
        frame++;

        /* The opening: the fade, the warp and the menu appearing. */
        if (pressing) {                    /* PRESS START: the noise, the screen moves and the menu opens */
            if (start_pressed(m)) {
                pressing = 0;
                dcrsdk_press_start_end();
                TRY(s3k_play_sfx(m, SFX_FLASH, h->bus, h->bus_user));
                TRY(menu_appears(v, 0));
                start_taken(m);
            }
        } else if (!menu_up) {
            if (start_pressed(m)) {
                TRY(opening_over(h, 0));   /* Start skips to the finished title */
                start_taken(m);
            } else if (frame <= FADE_FRAMES) {
                fade_tick(m);
#if DCRSDK_PRESS_START
                TRY(logo_fade(v, frame));
#endif
            } else if (frame == WARP_AT) {
                cpu_time(4, 20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
                TRY(opening_over(h, 1));   /* the logo goes, and PRESS START or the menu, which opens as A, B and C open Blue Sphere's */
            }
        } else {
            menu_rise(m);                  /* the screen rises into place, as Blue Sphere's does */
        }

        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4CC96 */
        scroll_heading(m);
        TRY(sprites(h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        TRY(menu_extras(h));
#if DCRSDK_TITLE_WAITS_FOR_MUSIC   /* TONGARA-EXTRAS */
        TRY(dcrsdk_title_song_wait(h));   /* TONGARA-EXTRAS: the song's own time */
#endif   /* TONGARA-EXTRAS */
        cpu_time(16, 10);                                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (!word_at(m, S3K_RAM_DEMO_TIMER)) {
            TRY(to_white(h));               /* as the special stage starts, as Blue Sphere 32Y's demos do */
            leave(m);
            return s3k_title_demo_start(h);
        }
#if DCRSDK_TITLE_BACK   /* TONGARA-EXTRAS */
        if (s3k_title_back_pressed(m)) {   /* TONGARA-EXTRAS: B: the edition selection, from the title's first frame */
            leave(m);   /* TONGARA-EXTRAS */
            return s3k_title_back_chosen(h);   /* TONGARA-EXTRAS */
        }   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
        if (menu_up && start_pressed(m)) {
            leave(m);
            return s3k_title_start_chosen(h);
        }
    }
}

#else
typedef int dcrsdk_bs_title_unused;
#endif
