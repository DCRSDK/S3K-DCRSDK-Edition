/* TONGARA-EXTRAS: TITLE SCREEN: S3 1103, the title of the Sonic 3 prototype of 3 November 1993, with its own SEGA
 * screen before it: Sonic runs across at twice his size and the logo turns blue behind him. The title is one still
 * picture, and the banner rises over it and settles. Written from the prototype's code, with its own art
 * (assets/title_1103, tools/build_title_1103_art.py). The menu, PRESS START, B, the demos and the title song's
 * length are the ones the other titles have. */
#include "dcrsdk_internal.h"
#include <string.h>

#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_1103
#include "dcrsdk_art_title_1103.inc"

#define PLANE_A 0xc000u
#define WORK 0x8000u                     /* where a map is unpacked in the RAM */
#define VINT_FRAME 2u
#define VINT_SEGA 0x14u
#define CMD_STOP 0xe2u                   /* cmd_Stop */

int dcrsdk_title_1103_on(const S3kMemory *memory)
{
    return DCRSDK_TITLE_SCREEN(memory) == DCRSDK_TITLE_S3_1103;
}

static S3kResult frame(S3kGameHost *host, uint8_t routine)
{
    *RAM(host->vdp->memory, S3K_RAM_VINT_ROUTINE) = routine;
    return s3k_game_wait_vsync(host, host->vdp->memory);
}

static S3kResult vram_at(S3kVdp *vdp, unsigned address)
{
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    return s3k_vdp_control_write(vdp, (uint16_t)(address >> 14));
}

static S3kResult to_vram(S3kVdp *vdp, unsigned address, const uint8_t *data, size_t bytes)
{
    TRY(vram_at(vdp, address));
    for (size_t i = 0; i < bytes; i += 2u)
        TRY(s3k_vdp_data_write(vdp, s3k_be16(data + i)));
    return S3K_OK;
}

/* A 40 x 28 map to a plane whose rows are 'row_bytes' apart */
static S3kResult map_to_plane(S3kVdp *vdp, const uint8_t *packed, size_t size, uint16_t first_tile, unsigned plane, unsigned row_bytes)
{
    uint8_t *map = vdp->memory->ram + WORK;
    size_t used, bytes;
    TRY(s3k_enigma(packed, size, first_tile, map, 0x4000, &used, &bytes));
    for (unsigned row = 0; row < 28u; row++)
        TRY(to_vram(vdp, plane + row * row_bytes, map + row * 80u, 80u));
    return S3K_OK;
}

/* Palette lines, now and in the set the game's own title keeps for its flash (s3k_title_flip_buffer takes them from it) */
static void palette(S3kMemory *memory, unsigned line, const uint8_t *colours, unsigned lines)
{
    memcpy(RAM(memory, S3K_RAM_NORMAL_PALETTE) + line * 32u, colours, lines * 32u);
    memcpy(RAM(memory, S3K_RAM_TARGET_PALETTE) + line * 32u, colours, lines * 32u);
}

static S3kResult display(S3kVdp *vdp, int on)
{
    return s3k_vdp_control_write(vdp, (uint16_t)(0x8100u | (vdp->registers[1] & 0xbfu) | (on ? 0x40u : 0u)));
}

/* The screen off and everything cleared, then the registers in 'setup' */
static S3kResult begin(S3kGameHost *host, const uint16_t *setup, unsigned count)
{
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    TRY(display(vdp, 0));
    TRY(s3k_clear_display_data(vdp, host->bus, host->bus_user));
    for (unsigned i = 0; i < count; i++)
        TRY(s3k_vdp_control_write(vdp, setup[i]));
    memset(RAM(memory, S3K_RAM_SPRITE_TABLE), 0, 80u * 8u);
    memset(RAM(memory, S3K_RAM_HSCROLL_TABLE), 0, 224u * 4u);
    memset(RAM(memory, S3K_RAM_NORMAL_PALETTE), 0, 128u);
    memset(RAM(memory, S3K_RAM_TARGET_PALETTE), 0, 128u);
    s3k_put32(RAM(memory, S3K_RAM_V_SCROLL_VALUE), 0);
    s3k_dma_queue_init(memory);
    return S3K_OK;
}

/* ---- The SEGA screen ------------------------------------------------------------------------------------ */
#define SONIC_TILE 0x88u
#define SONIC_ART 0xc000u                /* in front, palette line 2 */
#define STREAK_FIRST_LINE 78u            /* the streaks: every second line from here, */
#define STREAKS 35u                      /* so many */
#define RUN_STEP 0x20

/* Each streak's start, behind the one it is level with */
static const uint8_t streak_start[STREAKS] = {
    0x12, 4, 4, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 6, 10, 8, 6, 4, 4, 4, 4, 6, 6, 8, 8, 10, 10, 12, 14, 16, 0x16
};
/* The logo's colours as the light passes: 7 steps of 8 colours, 4 frames each, for the left pass and the right */
static const uint16_t left_pass[7][8] = {
    { 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xeee }, { 0xe62, 0xeee, 0xeee, 0xeee, 0xeee, 0xeee, 0xeee, 0xeee },
    { 0xe84, 0xe62, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xeee }, { 0xea6, 0xe84, 0xe62, 0xe60, 0xe60, 0xe60, 0xe60, 0xeee },
    { 0xec8, 0xea6, 0xe84, 0xe62, 0xe60, 0xe60, 0xe60, 0xeee }, { 0xeec, 0xec8, 0xea6, 0xe84, 0xe62, 0xe60, 0xe60, 0xeee },
    { 0xeee, 0xeec, 0xec8, 0xea6, 0xe84, 0xe62, 0xe60, 0xeee },
};
static const uint16_t right_pass[7][8] = {
    { 0xeee, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60 }, { 0xeee, 0xe62, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60 },
    { 0xeee, 0xe84, 0xe62, 0xe60, 0xe60, 0xe60, 0xe60, 0xe60 }, { 0xeee, 0xea6, 0xe84, 0xe62, 0xe60, 0xe60, 0xe60, 0xe60 },
    { 0xeee, 0xec8, 0xea6, 0xe84, 0xe62, 0xe60, 0xe60, 0xe60 }, { 0xeee, 0xeec, 0xec8, 0xea6, 0xe84, 0xe62, 0xe60, 0xe60 },
    { 0xeee, 0xeee, 0xeec, 0xec8, 0xea6, 0xe84, 0xe62, 0xe60 },
};

/* A piece of Sonic at twice its size: 'wide' by 'high' tiles in, as sprites of up to 4 by 4 out (each sprite's tiles
 * down its columns, the sprites down, then across). Returns the end of what it wrote. */
static uint8_t *doubled(uint8_t *out, const uint8_t *in, unsigned wide, unsigned high)
{
    for (unsigned left = 0; left < 2u * wide; left += 4u)
        for (unsigned top = 0; top < 2u * high; top += 4u)
            for (unsigned x = left; x < left + 4u && x < 2u * wide; x++)
                for (unsigned y = top; y < top + 4u && y < 2u * high; y++)
                    for (unsigned line = 0; line < 8u; line++) {
                        const uint8_t *row = in + (x / 2u * high + y / 2u) * 32u + ((y & 1u) * 4u + line / 2u) * 4u + (x & 1u) * 2u;
                        for (unsigned b = 0; b < 2u; b++) {
                            *out++ = (uint8_t)((row[b] >> 4) * 0x11u);
                            *out++ = (uint8_t)((row[b] & 15u) * 0x11u);
                        }
                    }
    return out;
}

static S3kResult sonic_to_vram(S3kVdp *vdp)
{
    uint8_t *start = vdp->memory->ram, *out = start;
    const uint8_t *in = sega_sonic;
    for (unsigned pose = 0; pose < 4u; pose++) {
        out = doubled(out, in, 3, 2);
        out = doubled(out, in + 6u * 32u, 4, 4);
        in += 22u * 32u;
    }
    return to_vram(vdp, SONIC_TILE * 32u, start, (size_t)(out - start));
}

/* Sonic's six sprites (0: none), facing left or right */
static void sonic_draw(S3kMemory *memory, int shown, int x, int left, unsigned pose)
{
    static const struct { int8_t y, x; uint8_t size, tile; } piece[6] = {
        { -40, -16, 15, 0 }, { -40, 16, 7, 0x10 }, { -8, -32, 15, 0x18 }, { 24, -32, 15, 0x28 }, { -8, 0, 15, 0x38 }, { 24, 0, 15, 0x48 },
    };
    uint8_t *sprite = RAM(memory, S3K_RAM_SPRITE_TABLE);
    memset(sprite, 0, 6u * 8u);
    for (unsigned i = 0; shown && i < 6u; i++, sprite += 8) {
        const int width = ((piece[i].size >> 2) + 1) * 8;
        const int at = x + (left ? -piece[i].x - width : piece[i].x);
        if (at <= 0 || at >= 0x200)
            s3k_put16(sprite, 0);
        else
            s3k_put16(sprite, (uint16_t)(0xf0 + piece[i].y));
        sprite[2] = piece[i].size;
        sprite[3] = (uint8_t)(i < 5u ? i + 1u : 0u);
        s3k_put16(sprite + 4, (uint16_t)(SONIC_ART | (left ? 0x800u : 0u) | (SONIC_TILE + pose * 0x58u + piece[i].tile)));
        s3k_put16(sprite + 6, (uint16_t)(at <= 0 || at >= 0x200 ? 1 : at));
    }
}

/* The streaks on plane A: eight shades, the solid one carried on for 41 tiles more, ten rows down */
static S3kResult streaks_to_plane(S3kVdp *vdp, unsigned column, int solid_first)
{
    for (unsigned row = 9; row < 19u; row++) {
        TRY(vram_at(vdp, PLANE_A + row * 256u + column * 2u));
        for (unsigned i = 0; i < 8u; i++) {
            const uint16_t tile = (uint16_t)(0xa080u + (solid_first ? 7u - i : i));
            for (unsigned n = 0; n < (tile == 0xa087u ? 42u : 1u); n++)
                TRY(s3k_vdp_data_write(vdp, tile));
        }
    }
    return S3K_OK;
}

static void streaks_move(S3kMemory *memory, unsigned odd, int by, const uint8_t *start, int sign)
{
    for (unsigned i = 0; i < STREAKS; i++) {
        uint8_t *line = RAM(memory, S3K_RAM_HSCROLL_TABLE) + (STREAK_FIRST_LINE + odd + 2u * i) * 4u;
        s3k_put16(line, (uint16_t)(s3k_be16(line) + by + (start ? sign * start[i] : 0)));
    }
}

/* One of the two passes: Sonic's 12 steps across, then the light through the logo, the streaks going on for 12 more */
static S3kResult pass(S3kGameHost *host, int *x, int left)
{
    S3kMemory *memory = host->vdp->memory;
    const unsigned odd = left ? 0u : 1u;
    const int step = left ? -RUN_STEP : RUN_STEP;
    unsigned pose = 0;
    for (unsigned n = 0; n < 12u; n++) {
        *x += step;
        if (n < 11u || !left)
            streaks_move(memory, odd, step, NULL, 0);
        sonic_draw(memory, 1, *x, left, pose++ & 3u);
        TRY(frame(host, VINT_FRAME));
    }
    for (unsigned n = 0; n < 7u * 4u; n++) {
        if (n < 12u)
            streaks_move(memory, odd, step, NULL, 0);
        if (!(n & 3u))
            for (unsigned i = 0; i < 8u; i++)
                s3k_put16(RAM(memory, S3K_RAM_NORMAL_PALETTE) + (left ? 16u : 0u) + 2u * i, (left ? left_pass : right_pass)[n / 4u][i]);
        sonic_draw(memory, 0, 0, 0, 0);
        TRY(frame(host, VINT_FRAME));
    }
    return S3K_OK;
}

static S3kResult plane_a_clear(S3kVdp *vdp)
{
    for (unsigned line = 0; line < 32u; line++) {
        TRY(vram_at(vdp, PLANE_A + line * 256u));
        for (unsigned i = 0; i < 128u; i++)
            TRY(s3k_vdp_data_write(vdp, 0));
    }
    return S3K_OK;
}

static S3kResult sega_screen(S3kGameHost *host)
{
    static const uint16_t setup[] = { 0x8004, 0x8230, 0x8405, 0x8700, 0x8b03, 0x8c81, 0x9003, 0x9200 };
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    size_t used, bytes;
    int x = 0x1e8;
    TRY(s3k_play_music(memory, CMD_STOP, host->bus, host->bus_user));   /* a menu's song, still fading: this screen is up too soon for it */
    TRY(begin(host, setup, sizeof setup / sizeof *setup));
    TRY(s3k_nemesis(sega_art, sizeof sega_art, memory->ram, 0x8000, &used, &bytes));
    TRY(to_vram(vdp, 0x20, memory->ram, bytes));
    TRY(s3k_nemesis(sega_side_art, sizeof sega_side_art, memory->ram, 0x8000, &used, &bytes));
    TRY(to_vram(vdp, 0x1000, memory->ram, bytes));
    TRY(sonic_to_vram(vdp));
    TRY(map_to_plane(vdp, sega_map, sizeof sega_map, 0, 0xa000, 256));
    memcpy(RAM(memory, S3K_RAM_NORMAL_PALETTE), sega_palette, sizeof sega_palette);
    TRY(plane_a_clear(vdp));                           /* what a demo or a menu left there: begin clears only its first half */
    TRY(streaks_to_plane(vdp, 40, 0));
    streaks_move(memory, 0, 0, streak_start, 1);
    TRY(display(vdp, 1));
    TRY(frame(host, VINT_FRAME));
    TRY(pass(host, &x, 1));
    TRY(plane_a_clear(vdp));                           /* and its streaks on the other side */
    TRY(streaks_to_plane(vdp, 80, 1));
    memset(RAM(memory, S3K_RAM_HSCROLL_TABLE), 0, 224u * 4u);
    streaks_move(memory, 1, 0, streak_start, -1);
    x -= 0x28;
    TRY(pass(host, &x, 0));
    TRY(s3k_play_music(memory, 0xff, host->bus, host->bus_user));   /* cmd_SEGA */
    for (unsigned n = 0; n < 3u * 60u; n++) {
        TRY(frame(host, VINT_SEGA));
        if ((*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED)) & S3K_PAD_START)
            break;
    }
    return s3k_play_music(memory, 0xfe, host->bus, host->bus_user);   /* cmd_StopSEGA */
}

/* ---- The title ------------------------------------------------------------------------------------------ */
#define BANNER_ART 0x8000u
#define TEXT_ART 0xd000u                 /* the menu's words, once the banner is still: its plane is there until then */

/* The banner's rise (TitleBanner_Raise): it falls towards its place faster and faster, and at each turn at half the speed */
typedef struct { int32_t place; int16_t speed; int side; } Banner;

static int banner_step(Banner *banner)
{
    const int before = banner->side;
    if (before == 1)
        return 1;
    banner->place += (int32_t)banner->speed * 256;
    const int16_t at = (int16_t)(banner->place >> 16);
    banner->side = 0;
    if (at == 0 && banner->speed == (int16_t)0xffa5) {
        banner->side = 1;
        return 1;
    }
    if (at >= 0)
        banner->side = -1;
    banner->speed = (int16_t)(banner->speed + (at >= 0 ? -0x40 : 0x40));
    if (banner->side != before)
        banner->speed = (int16_t)(banner->speed < 0 ? ~(~banner->speed >> 1) : banner->speed >> 1);   /* asr */
    return 0;
}

static S3kResult sound(void *user, uint8_t value)
{
    S3kGameHost *host = user;
    return s3k_play_sfx(host->vdp->memory, value, host->bus, host->bus_user);
}

typedef struct { S3kMemory *memory; uint32_t address; } Drawn;
static S3kResult draw(void *user, S3kObject *object)
{
    const Drawn *drawn = user;
    memcpy(RAM(drawn->memory, drawn->address), object->bytes, sizeof object->bytes);
    return s3k_draw_sprite(drawn->memory, drawn->address);
}
typedef struct { Drawn drawn; S3kGameHost *host; } Menu;
static S3kResult menu_draw(void *user, S3kObject *object) { return draw(&((Menu *)user)->drawn, object); }
static S3kResult menu_sound(void *user, uint8_t value) { return sound(((Menu *)user)->host, value); }

/* (C) 1994 SEGA and 2026 DCRSDK, where the game's own title has them. The prototype has neither. */
#define CREDIT_VRAM 0x4000u              /* letters of its own, clear of the pictures: it is there from the first frame */
#define CREDIT_ART (0xa000u | CREDIT_VRAM / 32u)   /* in front, palette line 1: the game's title's line 3 */
#define CREDIT_X 0x158u
#define CREDIT_Y 0x14cu
static S3kResult no_draw(void *user, S3kObject *object) { (void)user;(void)object;return S3K_OK; }

/* The game's title's letters to 'vram' */
static S3kResult letters_to_vram(S3kVdp *vdp, unsigned vram)
{
    S3kMemory *memory = vdp->memory;
    const uint8_t *data;
    size_t used, bytes;
    TRY(s3k_rom_slice(&memory->rom, S3K_ROM_TITLE_TEXT_ART, memory->rom.size - S3K_ROM_TITLE_TEXT_ART, &data));
    TRY(s3k_nemesis(data, memory->rom.size - S3K_ROM_TITLE_TEXT_ART, memory->ram, 0x8000, &used, &bytes));
    return to_vram(vdp, vram, memory->ram, bytes);
}

/* The credit's letters, and the menu's and its colours: the lines the picture leaves free have our title's own */
static S3kResult credit_begin(S3kVdp *vdp)
{
    const uint8_t *data;
    TRY(s3k_rom_slice(&vdp->memory->rom, S3K_ROM_TITLE_FINAL_PAL + 64u, 64, &data));
    palette(vdp->memory, 0, data, 2);
    TRY(letters_to_vram(vdp, CREDIT_VRAM));
    return dcrsdk_title_credit_load(vdp, CREDIT_VRAM);
}

static S3kResult credit_step(S3kMemory *memory)
{
    Drawn drawn = { memory, S3K_RAM_DYNAMIC_OBJECTS };
    S3kObject object;
    memset(object.bytes, 0, sizeof object.bytes);
    TRY(s3k_title_label_init(memory, &object, 2, no_draw, NULL));
    s3k_put16(object.bytes + 10, CREDIT_ART);
    return draw(&drawn, &object);
}

/* The menu's words in video memory */
static S3kResult menu_begin(S3kGameHost *host)
{
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    TRY(letters_to_vram(vdp, TEXT_ART));
    TRY(dcrsdk_title_screen_setup(vdp));
    dcrsdk_title_menu_line(0);
    s3k_put32(RAM(memory, S3K_RAM_RESERVED_3), 1);     /* the banner is still (dcrsdk_title_menu_draw) */
    return S3K_OK;
}

static S3kResult menu_step(S3kGameHost *host, int first)
{
    S3kMemory *memory = host->vdp->memory;
    Menu menu = { { memory, S3K_RAM_PLAYER_2 }, host };
    S3kObject object;
    memcpy(object.bytes, RAM(memory, S3K_RAM_PLAYER_2), sizeof object.bytes);
    if (first) {
        memset(object.bytes, 0, sizeof object.bytes);
        TRY(s3k_title_selection_init(memory, &object, menu_draw, menu_sound, &menu));
        s3k_put16(object.bytes + 10, 0x8000u | TEXT_ART / 32u);
    } else
        TRY(s3k_title_selection_step(memory, &object, menu_draw, menu_sound, &menu));
    memcpy(RAM(memory, S3K_RAM_PLAYER_2), object.bytes, sizeof object.bytes);
    return S3K_OK;
}

S3kResult dcrsdk_title_1103_screen(S3kGameHost *host)
{
    static const uint16_t setup[] = { 0x8004, 0x8230, 0x8407, 0x9011, 0x9200, 0x8b03, 0x8720, 0x8c81 };
    S3kVdp *vdp = host->vdp;
    S3kMemory *memory = vdp->memory;
    Banner banner = { -96 * 65536, 0x400, 0 };
    size_t used, bytes;
    int still = 0;
    TRY(sega_screen(host));
    TRY(s3k_pal_fade_out(memory, S3K_FADE_TO_BLACK, s3k_game_wait_vsync, host));
    TRY(begin(host, setup, sizeof setup / sizeof *setup));
    memset(RAM(memory, S3K_RAM_SPRITE_INPUT), 0, 1024);
    memset(RAM(memory, S3K_RAM_OBJECTS), 0, S3K_RAM_OBJECTS_END - S3K_RAM_OBJECTS);
    TRY(s3k_init_sprite_table(memory));
    s3k_put32(RAM(memory, S3K_RAM_RESERVED_3), 0);
    TRY(s3k_kosinski(banner_art, sizeof banner_art, memory->ram, 0x8000, &used, &bytes));
    TRY(to_vram(vdp, BANNER_ART, memory->ram, bytes));
    TRY(s3k_kosinski(sonic_art, sizeof sonic_art, memory->ram, 0x8000, &used, &bytes));
    TRY(to_vram(vdp, 0, memory->ram, bytes));
    TRY(map_to_plane(vdp, banner_map, sizeof banner_map, 0x6400, PLANE_A, 128));
    TRY(map_to_plane(vdp, sonic_map, sizeof sonic_map, 0x4000, 0xe000, 128));
    palette(memory, 2, sonic_palette, 1);
    palette(memory, 3, banner_palette, 1);
    TRY(credit_begin(vdp));
    s3k_put16(RAM(memory, S3K_RAM_TITLE_FRAME), 12);   /* past the game's own title's pictures: the planes stay as set above */
    s3k_put16(RAM(memory, S3K_RAM_V_SCROLL_VALUE), (uint16_t)-96);
#if DCRSDK_TITLE_BACK
    TRY(dcrsdk_title_back_load(vdp));
#endif
    TRY(frame(host, VINT_FRAME));
    TRY(display(vdp, 1));
    s3k_put16(RAM(memory, S3K_RAM_DEMO_TIMER), 15u * 60u);
    TRY(s3k_play_music(memory, 0x25, host->bus, host->bus_user));   /* mus_TitleScreen */
#if DCRSDK_TITLE_WAITS_FOR_MUSIC
    dcrsdk_title_song_started(memory);
#endif
    for (;;) {
        TRY(frame(host, VINT_FRAME));
        TRY(s3k_title_level_select_code(memory, sound, host));
#if DCRSDK_CHEATS_NEED_CODE
        TRY(dcrsdk_cheats_code_frame(host));
#endif
        if (!still) {
            still = banner_step(&banner);
            s3k_put16(RAM(memory, S3K_RAM_V_SCROLL_VALUE), (uint16_t)(banner.place >> 16));
            if (still) {
                TRY(menu_begin(host));
                TRY(menu_step(host, 1));
            }
        } else
            TRY(menu_step(host, 0));
        TRY(credit_step(memory));
        TRY(s3k_render_sprite_queue(memory));
        TRY(dcrsdk_title_credit_draw(memory, CREDIT_ART, CREDIT_X, CREDIT_Y));
#if DCRSDK_TITLE_BACK
        TRY(dcrsdk_title_back_draw(memory, 0));
        if (s3k_title_back_pressed(memory))
            return s3k_title_back_chosen(host);
#endif
        if (!still)
            continue;
        TRY(dcrsdk_title_menu_draw(memory));           /* not before: back from the options, its words are not loaded yet */
#if DCRSDK_TITLE_WAITS_FOR_MUSIC
        TRY(dcrsdk_title_wait_for_music(host));
#endif
        if (!s3k_be16(RAM(memory, S3K_RAM_DEMO_TIMER)))
            return s3k_title_demo_start(host);
        if ((*RAM(memory, S3K_RAM_CTRL_1_PRESSED) | *RAM(memory, S3K_RAM_CTRL_2_PRESSED)) & S3K_PAD_START)
            return s3k_title_start_chosen(host);
    }
}
#else
typedef int dcrsdk_title_1103_unused;
#endif
