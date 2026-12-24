/* Tongara's DCRSDK Extras: WIDESCREEN.
 *
 * In the DCRSDK Edition's levels the picture is drawn DCRSDK_WIDE_MARGIN
 * pixels further on each side: 424 by 224, which shown at the 4:3 television
 * shape of the 320 pixel picture comes out 16:9. Nothing the game decides
 * changes: the camera, the objects and their timing are those of the 4:3 game.
 * The hooks, each marked TONGARA-EXTRAS, only reach further:
 *
 *   src/tiles.c          the planes are filled DCRSDK_WIDE_PLANE pixels
 *                        further each way as the camera moves
 *   src/rings_manager.c  rings in the margins are kept on the list to draw
 *   src/sprite.c         objects in the margins count as on screen
 *   src/hud.c            the HUD and lives counter keep to the picture's left
 *   src/preview.c        the picture itself, 424 wide
 *
 * The title, options and data select are widened too. Their backgrounds are
 * 40 by 28 cell maps in a 64 cell plane, so dcrsdk_widen_background fills the
 * other 24 columns with the map wrapped round: each margin carries on with
 * what lies at the opposite edge, as the plane itself would.
 *
 * Only a frontend that can show 16:9 offers it (dcrsdk_widescreen_offer); the
 * Dreamcast does not, so it stays 4:3 there whatever the INI file says. The
 * Original Edition is never widened, nor are the title, menus, special stages
 * and competition, which are drawn for 320 pixels. */
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <stddef.h>

#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN

int dcrsdk_widescreen_saved(void);
void dcrsdk_widescreen_save_choice(int on);

#define GAME_MODE_LEVEL 0x0cu
#define CHECK(x) do { S3kResult result_ = (x); if (result_ != S3K_OK) return result_; } while (0)

static int widescreen_offered;
static int edition_menu_shown;    /* TONGARA-EXTRAS: the edition selector is up (before any game mode) */
static int classic_chosen;        /* TONGARA-EXTRAS: the Original Edition is being played */

void dcrsdk_widescreen_offer(void)
{
    widescreen_offered = 1;
}

int dcrsdk_widescreen_offered(void)
{
    return widescreen_offered;
}

int dcrsdk_widescreen(void)
{
    return widescreen_offered && dcrsdk_widescreen_saved();
}

void dcrsdk_widescreen_set(int on)
{
    dcrsdk_widescreen_save_choice(on);
}

/* TONGARA-EXTRAS: whether the wide picture is shown: WIDESCREEN on, and not the Original
 * Edition, which stays 4:3, its window too. The window and the picture's box follow this,
 * not the setting, so the classic game is not shown in a 16:9 window. */
int dcrsdk_widescreen_shown(void)
{
    return dcrsdk_widescreen() && !classic_chosen;
}

void dcrsdk_widescreen_classic(int chosen)
{
    classic_chosen = chosen;
}

/* TONGARA-EXTRAS: the edition selector is shown before the game starts (Game_mode is still the
 * SEGA screen's), with the options screen's background filled out to 424, so it is wide too. */
void dcrsdk_widescreen_edition_menu(int shown)
{
    edition_menu_shown = shown;
}

unsigned dcrsdk_view_margin(const S3kMemory *memory)
{
    if (!memory || memory->vanilla_mode || !dcrsdk_widescreen())
        return 0u;
    if (edition_menu_shown)                                                 /* TONGARA-EXTRAS */
        return DCRSDK_WIDE_MARGIN;
    unsigned mode = memory->ram[S3K_RAM_GAME_MODE & 65535u] & 0x7fu;
    if (mode == GAME_MODE_LEVEL || mode == S3K_MODE_DEMO)
        return s3k_be16(memory->ram + (S3K_RAM_COMPETITION & 65535u)) ? 0u : DCRSDK_WIDE_MARGIN;
    /* The title (with the options screen), the data select and the
     * competition menus: their backgrounds are filled out to 424. */
    if (mode != S3K_MODE_TITLE_SCREEN && mode != S3K_MODE_SAVE_SCREEN && mode != S3K_MODE_COMPETITION_MENU && mode != 0x34u && mode != 0x48u && mode != S3K_MODE_LEVEL_SELECT &&
        mode != 0x3cu && mode != 0x40u && mode != 0x44u && mode != 0x50u)
        return 0u;
    return DCRSDK_WIDE_MARGIN;
}

/* The shortest repeat in a row of 40 cells: p where every cell matches the
 * one p further on, seen at least twice over. 0 if the row does not repeat
 * (a row that only matches at its ends, sky either side of an island, is not
 * a repeat). */
static unsigned row_period(const uint8_t *row)
{
    for (unsigned period = 1u; period <= 20u; period++) {
        unsigned c = 0u;
        while (c + period < 40u && s3k_be16(row + 2u * c) == s3k_be16(row + 2u * (c + period)))
            c++;
        if (c + period == 40u)
            return period;
    }
    return 0u;
}

/* map: the 40 by 28 cell map just written to the plane at base, as Enigma
 * left it (big-endian words, 40 to a row). Columns 40 to 47 are the right
 * margin and 48 to 63 the left (screen columns -16 to -1). A row that repeats
 * carries its repeat on into both (the options screen's SONIC and MILES
 * lettering). Any other row is mirrored out from each edge, its cells flipped
 * left to right, so the picture meets itself exactly where the 320 ends (the
 * title's clouds). */
S3kResult dcrsdk_widen_background(S3kVdp *vdp, const uint8_t *map, unsigned base)
{
    if (!vdp || !map)
        return S3K_BAD_ARGUMENT;
    if (!dcrsdk_widescreen_offered())
        return S3K_OK;
    for (unsigned row = 0; row < 28u; row++) {
        const uint8_t *cells = map + 2u * row * 40u;
        unsigned period = row_period(cells);
        unsigned address = (base + row * 128u + 40u * 2u) & 0xffffu;
        CHECK(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
        CHECK(s3k_vdp_control_write(vdp, (uint16_t)(address >> 14)));
        for (unsigned column = 40u; column < 64u; column++) {
            int screen = column < 48u ? (int)column : (int)column - 64;   /* -16 to 47 */
            uint16_t cell;
            if (period) {
                int from = screen % (int)period;
                if (from < 0)
                    from += (int)period;
                cell = s3k_be16(cells + 2u * (unsigned)from);
            } else {
                int from = screen < 0 ? -1 - screen : 79 - screen;     /* the mirror image */
                cell = (uint16_t)(s3k_be16(cells + 2u * (unsigned)from) ^ 0x0800u);
            }
            CHECK(s3k_vdp_data_write(vdp, cell));
        }
    }
    return S3K_OK;
}

/* Death Egg's backgrounds hold still (no horizontal scroll) and are only
 * drawn for the 320 the console shows: past that is filler. Its margins show
 * the background mirrored from the edge instead (src/preview.c). */
int dcrsdk_mirror_background(const S3kMemory *memory)
{
    /* Acts 1 and 2 draw the Origins pictures instead (below). */
    return dcrsdk_view_margin(memory) && memory->ram[S3K_RAM_CURRENT_ZONE & 65535u] == 0x0bu &&
           memory->ram[(S3K_RAM_CURRENT_ZONE + 1u) & 65535u] > 1u;
}

/* With the camera held at one place (minimum and maximum X the same:
 * miniboss and boss arenas, the end of an act, set pieces) the players, the
 * signpost they bounce about and the floating animal capsule may go out to
 * the edges of the wider picture rather than stop at the 320 (src/terrain.c,
 * src/objects_endsign.c, src/objects_aiz2boss.c).
 * The camera, the other objects and the bosses keep their places. The
 * distance further each way; 0 otherwise. */
uint16_t dcrsdk_locked_view_reach(const S3kMemory *memory)
{
    unsigned margin = dcrsdk_view_margin(memory);
    if (!margin)
        return 0;
    uint16_t minimum = s3k_be16(memory->ram + (S3K_RAM_CAMERA_MIN_X & 65535u));
    if (minimum != s3k_be16(memory->ram + (S3K_RAM_CAMERA_MAX_X & 65535u)) || minimum < margin)
        return 0;
    return (uint16_t)margin;
}

/* The players' own bound on one side (right nonzero: the right) of a camera
 * held at one place, as dcrsdk_locked_view_reach (src/terrain.c), with
 * Lava Reef's boss act (zone $16) set to its own places:
 * - its opening, the camera held at the layout's left edge: both sides reach
 *   the wider picture's edges (left of x 0, the platform src/tiles.c and
 *   src/terrain.c's s3k_find_tile put there);
 * - the lava pit, held at $A00: the boss's lava (src/lrz3_lava.c) is solid
 *   only from $A00 to $B40, so the players go as far each way as stays on it
 *   ($A00 and $B3F), not on to the margins, where they would sink through. */
uint16_t dcrsdk_locked_view_reach_side(const S3kMemory *memory, int right)
{
    unsigned margin = dcrsdk_view_margin(memory);
    if (!margin)
        return 0;
    uint16_t minimum = s3k_be16(memory->ram + (S3K_RAM_CAMERA_MIN_X & 65535u));
    if (minimum != s3k_be16(memory->ram + (S3K_RAM_CAMERA_MAX_X & 65535u)))
        return 0;
    if (s3k_be16(memory->ram + (S3K_RAM_CURRENT_ZONE & 65535u)) == 0x1600u) {   /* not Hidden Palace ($16 act 2) */
        if (minimum == 0xa00u)
            return right ? 0x17u : 0x10u;
        if (minimum < margin)
            return (uint16_t)margin;
    }
    return dcrsdk_locked_view_reach(memory);
}

/* Angel Island 1's wall of fire (AIZTrans_WavyFlame) moves each 2 cell column
 * by a step of a table read every second entry of 16: the steps repeat every
 * 8 columns. The 20 the console scrolls are carried on that way into the
 * margins (src/preview.c). 0 when nothing repeats. */
unsigned dcrsdk_column_scroll_period(const S3kMemory *memory)
{
    if (!dcrsdk_view_margin(memory))
        return 0;
    const uint8_t *zone = memory->ram + (S3K_RAM_CURRENT_ZONE & 65535u);
    return zone[0] == 0 && zone[1] == 0 ? 8u : 0u;
}

/* Apply_FGVScroll's foreground column scrolls for the four columns either
 * side of the 20 the console has (Marble Garden's collapsing floor), noted
 * each frame by src/tiles.c and drawn by src/preview.c. */
static uint16_t fg_vscroll_left[4], fg_vscroll_right[4], fg_vscroll_frame;
static int fg_vscroll_noted;

void dcrsdk_note_fg_vscroll(const S3kMemory *memory, const uint16_t left[4], const uint16_t right[4])
{
    for (unsigned i = 0; i < 4u; i++) {
        fg_vscroll_left[i] = left[i];
        fg_vscroll_right[i] = right[i];
    }
    fg_vscroll_frame = s3k_be16(memory->ram + (S3K_RAM_LEVEL_FRAME_COUNTER & 65535u));
    fg_vscroll_noted = 1;
}

/* column: screen column of 16 pixels, -4 to -1 or 20 to 23. Only this
 * frame's or the last's. */
int dcrsdk_fg_vscroll_margin(const S3kMemory *memory, int column, uint16_t *value)
{
    if (!fg_vscroll_noted || !dcrsdk_view_margin(memory))
        return 0;
    uint16_t now = s3k_be16(memory->ram + (S3K_RAM_LEVEL_FRAME_COUNTER & 65535u));
    if ((uint16_t)(now - fg_vscroll_frame) > 1u)
        return 0;
    if (column >= -4 && column < 0)
        *value = fg_vscroll_left[column + 4];
    else if (column >= 20 && column < 24)
        *value = fg_vscroll_right[column - 20];
    else
        return 0;
    return 1;
}

/* An object kept from being drawn this frame with every object made by it
 * (their parent, at $46, it or its parent): src/sprite.c leaves them out.
 * Marble Garden 2's Robotnik while he waits off the 320. 0 for none. */
static uint16_t hidden_group;

void dcrsdk_hide_object_group(const S3kMemory *memory, uint32_t object)
{
    (void)memory;
    hidden_group = (uint16_t)object;
}

int dcrsdk_object_hidden(const S3kMemory *memory, uint16_t object)
{
    if (!hidden_group || !dcrsdk_view_margin(memory))
        return 0;
    uint16_t up = object;
    for (unsigned depth = 0; depth < 3u; depth++) {
        if (up == hidden_group)
            return 1;
        if (up < 0xb000u || up > 0xcfb6u)                 /* the object table */
            return 0;
        up = s3k_be16(memory->ram + up + 0x46u);
    }
    return 0;
}

/* The endings ($D) park the Tornado, Sonic and others just off the 4:3 view
 * while a scene plays (the Tornado through Sonic's fall from space, Sonic as
 * the plane comes round), which the wider picture would show standing in its
 * margins. An ending object wholly outside the 320 that has not moved across
 * the screen for a few frames is not drawn. */
int dcrsdk_ending_parked(const S3kMemory *memory, uint16_t object, int screen_x, unsigned half_width)
{
    /* x: this frame's screen x, last: the frame before's, still: frames in a row it has not moved. An object
     * moving under a pixel a frame (the far plane, half a pixel) keeps a frame or two unmoved, so it takes
     * a few still frames to count as parked. */
    static struct { uint32_t code; uint16_t frame; int16_t x, last; uint8_t still; } seen[0x6e];
    if (!dcrsdk_view_margin(memory) || memory->ram[S3K_RAM_CURRENT_ZONE & 65535u] != 0x0du)
        return 0;
    if (object < 0xb000u || object > 0xcfb6u)
        return 0;
    unsigned slot = (object - 0xb000u) / 0x4au;
    uint32_t code = s3k_be32(memory->ram + object) & 0xffffffu;
    uint16_t frame = s3k_be16(memory->ram + (S3K_RAM_LEVEL_FRAME_COUNTER & 65535u));
    if (seen[slot].code != code) {                        /* a new object in the slot */
        seen[slot].code = code;
        seen[slot].frame = frame;
        seen[slot].x = seen[slot].last = (int16_t)screen_x;
        seen[slot].still = 0;
        return 0;
    }
    if (seen[slot].frame != frame) {
        seen[slot].still = seen[slot].x == seen[slot].last ? (uint8_t)(seen[slot].still < 255u ? seen[slot].still + 1u : 255u) : 0u;
        seen[slot].last = seen[slot].x;
        seen[slot].frame = frame;
    }
    seen[slot].x = (int16_t)screen_x;
    int outside = screen_x + (int)half_width <= 0 || screen_x - (int)half_width >= 320;
    return outside && screen_x == seen[slot].last && seen[slot].still >= 3u;
}

/* Icecap 2 outdoors: the lake's rows of ice floes scroll by 0 to 127 pixels
 * (Camera_X_pos_BG_copy masked to $7F), so their art repeats every 128 and only
 * plane columns 0 to 446 are ever seen. src/preview.c reads the wider
 * picture's columns past that 128 to the left, on those rows. */
int dcrsdk_icz2_floes(const S3kMemory *memory)
{
    if (!dcrsdk_view_margin(memory))
        return 0;
    const uint8_t *zone = memory->ram + (S3K_RAM_CURRENT_ZONE & 65535u);
    return zone[0] == 0x05u && zone[1] == 0x01u && !memory->ram[0xeee8u];   /* not indoors */
}

/* Death Egg 1 and 2 (src/dcrsdk_wide_level_backgrounds.c): the Sonic Origins
 * pictures, drawn by src/preview.c in place of plane B. WIDESCREEN only. */
extern const DcrsdkWideBackground dcrsdk_wide_bg_dez1, dcrsdk_wide_bg_dez2;
const DcrsdkWideBackground *dcrsdk_wide_level_background(const S3kMemory *memory)
{
    if (!memory || !dcrsdk_view_margin(memory))
        return NULL;
    unsigned mode = memory->ram[S3K_RAM_GAME_MODE & 65535u] & 0x7fu;
    if (mode != GAME_MODE_LEVEL && mode != S3K_MODE_DEMO)
        return NULL;
    const uint8_t *zone = memory->ram + (S3K_RAM_CURRENT_ZONE & 65535u);
    /* The final boss's arena (zone $17 act 1) has Death Egg 2's Earth behind
     * it, held still and 32 lines higher; its floor, at plane rows 224 down,
     * is its own. The background does not scroll here, so the picture is
     * placed to fit the 424 exactly between its dark edges (columns 4 to
     * 427). Its palette line has the clouds at entries 3 and 12 where Death
     * Egg 2's has 11 and 13 (the same colours there, not here): a copy of the
     * picture is made once with those entries changed. */
    if (zone[0] == 0x17u && zone[1] == 0) {
        static uint8_t final_pixels[432u / 2u * 256u];
        static DcrsdkWideBackground final_arena;
        if (!final_arena.pixels && dcrsdk_wide_bg_dez2.width == 432 && dcrsdk_wide_bg_dez2.height == 256) {
            const unsigned stride = 432u / 2u;
            for (unsigned y = 0; y < 256u; y++) {
                for (unsigned x = 0; x < 432u; x++) {
                    uint8_t two = dcrsdk_wide_bg_dez2.pixels[y * stride + x / 2u];
                    unsigned entry = (x & 1u) ? (two & 15u) : (two >> 4);
                    if (entry == 11u)
                        entry = 3u;
                    else if (entry == 13u)
                        entry = 12u;
                    uint8_t *to = &final_pixels[y * stride + x / 2u];
                    *to = (x & 1u) ? (uint8_t)((*to & 0xf0u) | entry) : (uint8_t)((*to & 0x0fu) | (entry << 4));
                }
            }
            final_arena = dcrsdk_wide_bg_dez2;
            final_arena.pixels = final_pixels;
            final_arena.ox = 4 + (int)DCRSDK_WIDE_MARGIN;   /* the left edge at column 4 */
            final_arena.oy = -32;
            final_arena.bottom = 224u;
        }
        return final_arena.pixels ? &final_arena : NULL;
    }
    if (zone[0] != 0x0bu)
        return NULL;
    return zone[1] == 0 ? &dcrsdk_wide_bg_dez1 : zone[1] == 1 ? &dcrsdk_wide_bg_dez2 : NULL;
}

/* The Sonic Origins backgrounds for the data select and the competition
 * screens (src/dcrsdk_wide_backgrounds.c), used only with WIDESCREEN on in
 * the DCRSDK Edition; otherwise those screens load their own art as always. */
extern const unsigned dcrsdk_wide_background_tile_count;
extern const uint8_t dcrsdk_wide_background_tiles[];
extern const uint16_t dcrsdk_wide_background_map[64 * 28];
extern const uint16_t dcrsdk_wide_background_palette[2][11];

int dcrsdk_wide_background_on(const S3kMemory *memory)
{
    return memory && !memory->vanilla_mode && dcrsdk_widescreen();
}

/* The tiles from tile 1 and the map into the 64 cell plane (or window) at
 * 0xe000, on the given palette line. */
S3kResult dcrsdk_wide_background_draw(S3kVdp *vdp, unsigned palette_line)
{
    if (!vdp)
        return S3K_BAD_ARGUMENT;
    CHECK(s3k_vdp_control_write(vdp, 0x4020u));          /* VRAM 0x0020, tile 1 */
    CHECK(s3k_vdp_control_write(vdp, 0x0000u));
    for (unsigned i = 0; i < dcrsdk_wide_background_tile_count * 32u; i += 2u)
        CHECK(s3k_vdp_data_write(vdp, (uint16_t)(dcrsdk_wide_background_tiles[i] << 8 | dcrsdk_wide_background_tiles[i + 1u])));
    CHECK(s3k_vdp_control_write(vdp, 0x6000u));          /* VRAM 0xe000 */
    CHECK(s3k_vdp_control_write(vdp, 0x0003u));
    uint16_t line = (uint16_t)((palette_line & 3u) << 13);
    for (unsigned i = 0; i < 64u * 28u; i++) {
        uint16_t cell = dcrsdk_wide_background_map[i];
        CHECK(s3k_vdp_data_write(vdp, cell ? (uint16_t)(cell | line) : 0u));
    }
    return S3K_OK;
}

/* Palette entries 1 to 11 of a 16 colour line in RAM. */
void dcrsdk_wide_background_colours(uint8_t *line, int competition)
{
    for (unsigned i = 0; i < 11u; i++)
        s3k_put16(line + 2u * (i + 1u), dcrsdk_wide_background_palette[competition ? 1 : 0][i]);
}


/* Blue Sphere: whether the stage's own display is up. The game mode changes
 * before the picture does on the way in (the level fades out under mode $34)
 * and on the way out (the stage fades out under the results' mode $48). */
static int ss_display;
void dcrsdk_ss_display_set(int on) { ss_display = on; }
int dcrsdk_ss_display(const S3kMemory *memory)
{
    unsigned mode = memory->ram[S3K_RAM_GAME_MODE & 65535u] & 0x7fu;
    return ss_display && (mode == 0x34u || mode == 0x48u) && dcrsdk_view_margin(memory);
}

/* Blue Sphere special stage: the per-frame cell tables (Kos-decompressed to
 * RAM_start, pointer list at RAM_start, 6-byte entries: size word, X+128,
 * Y+128, 16 rows of 15 cells) already hold screen positions for cells just
 * outside the 4:3 view, with a size word of 0 so Draw_SSSprites skips them.
 * In widescreen, each row's run of drawn cells is continued outward with the
 * same per-cell size step, for cells whose centre falls in the 16:9 view.
 * Called before each Draw_SSSprites pass; a second pass finds nothing left
 * to extend, so it is safe to repeat. */
extern const int16_t dcrsdk_ss_grid_shift[15][29][2];
void dcrsdk_ss_widen_grid(S3kMemory *memory) {
    uint8_t *ram=memory->ram;
    int lo=-(int)DCRSDK_WIDE_MARGIN-24,hi=383;          /* 383: X+128 stays inside 9 bits */
    if (!dcrsdk_view_margin(memory)) return;
    for (unsigned f=0;f<0x17u;f++)                        /* tables built yet? */
        if ((s3k_be32(ram+4u*f)&0xff0000u)!=0xff0000u || (s3k_be32(ram+4u*f)&65535u)<0x5cu) return;
    uint8_t *mark=ram+((s3k_be32(ram)+6u*15u*15u+4u)&65535u);   /* frame 0, row 15: never drawn */
    if (s3k_be16(mark)==0x5a5au) return;                  /* this load is done */
    for (unsigned f=0;f<0x17u;f++) {
        uint32_t t=s3k_be32(ram+4u*f);
        if ((t&0xff0000u)!=0xff0000u) continue;
        for (unsigned r=0;r<16u;r++) {
            uint8_t *row=ram+((t+6u*15u*r)&65535u);
            int first=-1,last=-1;
            for (int c=0;c<15;c++) if (s3k_be16(row+6*c)) {if (first<0) first=c;last=c;}
            if (first<0) continue;
            for (int dir=-1;dir<=1;dir+=2) {
                int c=dir<0?first:last;
                int w=s3k_be16(row+6*c);
                int prev=(c-dir>=0 && c-dir<15 && s3k_be16(row+6*(c-dir)))?s3k_be16(row+6*(c-dir)):w;
                int step=w-prev;
                if (step<-2 || step>2) step=0;
                for (c+=dir;c>=0 && c<15;c+=dir) {
                    uint8_t *e=row+6*c;
                    int x=(int)(int16_t)s3k_be16(e+2)-128,y=(int)(int16_t)s3k_be16(e+4)-128;
                    if (s3k_be16(e)) break;
                    if (x<lo || x>hi || y<-32 || y>240) break;
                    if (x>=0 && x<320) break;                 /* the 4:3 view keeps the game's own choice */
                    w+=step;
                    if (w<=0 || w>0x7f) break;
                    s3k_put16(e,(uint16_t)w);
                }
            }
        }
    }
    /* Once per load of the tables: move each cell by the smooth difference
     * between the two floors at its place (dcrsdk_ss_grid.c), so it sits on
     * the widescreen floor's corner as it sat on the Mega Drive floor's. */
    s3k_put16(mark,0x5a5au);
    for (unsigned n=0;n<15u;n++) {
        unsigned f=n<8u?n:n+8u;
        uint8_t *table=ram+(s3k_be32(ram+4u*f)&65535u);
        for (unsigned c=0;c<240u;c++) {
            uint8_t *e=table+6u*c;
            if (!s3k_be16(e) || (f==0u && c==225u)) continue;
            int x=(int)(int16_t)s3k_be16(e+2)-128,y=(int)(int16_t)s3k_be16(e+4)-128;
            int gx=x+64,gy=y;
            if (gx<0) gx=0;
            if (gx>447) gx=447;
            if (gy<0) gy=0;
            if (gy>223) gy=223;
            int cx=gx>>4,cy=gy>>4,fx=gx&15,fy=gy&15;
            for (int k=0;k<2;k++) {
                int a=dcrsdk_ss_grid_shift[cy][cx][k],b=dcrsdk_ss_grid_shift[cy][cx+1][k],
                    c2=dcrsdk_ss_grid_shift[cy+1][cx][k],d=dcrsdk_ss_grid_shift[cy+1][cx+1][k];
                int value=((a*(16-fx)+b*fx)*(16-fy)+(c2*(16-fx)+d*fx)*fy);        /* 1/4096 pixel */
                int shift=(value+(value>=0?2048:-2048))/4096;
                s3k_put16(e+2+2*k,(uint16_t)(s3k_be16(e+2+2*k)+shift));
            }
        }
    }
}

#else
typedef int dcrsdk_widescreen_unused;
#endif
