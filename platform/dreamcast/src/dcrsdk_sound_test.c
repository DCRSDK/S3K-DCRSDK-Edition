/* Tongara's DCRSDK Extras: the Sound Test, split into MUSIC and SOUNDS.
 *
 * The level select's last line, SOUND TEST, becomes MUSIC, and a new line,
 * SOUNDS, goes under it in the right hand column, beside SANDOPOLIS. Each has
 * its own number and only steps through what it says: MUSIC through the songs
 * ($01 to $32, which includes Sonic 3's credits at $26, and Sonic & Knuckles'
 * credits at $DC), SOUNDS through the sound effects ($33 to $DF, less $DC).
 *
 * Each number is the place in its list, from 00 up, not the sound's own
 * number: MUSIC 00 is song $01, SOUNDS 00 is sound $33. The MUSIC place is
 * kept where the original kept the sound number, which its code draws.
 *
 * Left and Right step through the list, A jumps 16 on, C plays, and B stops
 * all sound (the driver's $E2; the original's B sent $E3, which only silences
 * the PSG channels, so FM music played on). Whatever C plays still counts
 * towards the sound test codes.
 *
 * MUSIC and SOUNDS sit on consecutive rows, as a zone's two acts do, and two
 * more lines, ENDING and CREDITS, come after THE DOOMSDAY, where the ending
 * belongs, so BONUS, SPECIAL STAGE and the MUSIC and SOUNDS pair each move one
 * slot down the right hand column (beside SANDOPOLIS at the bottom). Up and Down
 * follow that order; Left and Right pair each line with the zone beside it.
 * Start on ENDING begins the ending zone, the falling scene and then the
 * credits; on CREDITS it begins the credits on their own, from the fade into
 * the plane scene (src/ending_ea_zone.c). Which ending plays is the game's
 * own choice, from the character picked with C (on these lines too, as on the
 * zones) and the emeralds (the CHAOS EMERALDS cheat). Knuckles has his own in
 * Sky Sanctuary's second act, from where Mecha Sonic is beaten.
 *
 * HALFWAY POINT, under LAUNCH BASE, plays the Death Egg coming down on Angel Island and goes on to
 * MUSHROOM HILL. It is there only while LAUNCH BASE ENDING is ORIGINS, the ending that has that scene.
 *
 * Only in the DCRSDK Edition; the Original Edition keeps the original line. */
#include "dcrsdk_internal.h"
#include "s3k_ending_eb.h"
#include "s3k_ending_ed.h"
#include "dcrsdk_lbz_escape.h"
#include <string.h>

#if S3K_TONGARA_EXTRAS

#define MUSIC_LINE 0x20u                 /* the original SOUND TEST line */
#define SOUNDS_LINE 0x21u
#define ENDING_LINE 0x22u
#define CREDITS_LINE 0x23u
#define LINE_COUNT 0x24u
#define HALFWAY_LINE DCRSDK_HALFWAY_LINE
#define HALFWAY_ROW 0x12u                /* the clear row under LAUNCH BASE; the zones below move a row down */
#define LEFT_COLUMN 3u                   /* where the left hand names start */
#define LEFT_MARK_COLUMN 6u              /* as MARK_COLUMN */
#define LEFT_LAST_ROW 0x1au              /* SANDOPOLIS 2 */
#define SOUND_TEST_ROW 0x16u             /* where the original draws SOUND TEST */
#if DCRSDK_BONUS_GUMBALL
#define BONUS_3_ROWS 1u                  /* BONUS has a third row: the lines under it a row lower still, clear of it */
#else
#define BONUS_3_ROWS 0u
#endif
#define SPECIAL_STAGE_ROW 0x13u          /* where the original draws SPECIAL STAGE */
#define MUSIC_ROW (0x19u + BONUS_3_ROWS)
#define SOUNDS_ROW (0x1au + BONUS_3_ROWS)
#define ENDING_ROW 0x10u
#define CREDITS_ROW 0x11u
#define SLOT_ROWS 3u                     /* a line's slot in a column is three rows */
#define LAUNCH_BASE_LINE 10u             /* beside ENDING; act 2 is beside CREDITS */
#define MUSHROOM_HILL_LINE 12u           /* beside BONUS */
#define FLYING_BATTERY_LINE 14u          /* beside SPECIAL STAGE */
#define SANDOPOLIS_LINE 16u              /* beside MUSIC and SOUNDS */
#define DOOMSDAY_LINE 27u                /* its act 2, the last line before ENDING */
#define BONUS_LINE 28u
#define SPECIAL_STAGE_LINE 30u
#define ENDING_ZONE 0x0d01u
#define PLAYER_OPTIONS 4u
#define LEVEL_SELECT_OPTION 0xffffff82u   /* the level select's line */
#define RIGHT_COLUMN 0x16u               /* where the right hand names start */
#define NUMBER_COLUMN 0x23u
#define MARK_COLUMN 0x2cu                /* byte offset of the highlight, as in LevSel_MarkTable */
#define MARK_CELLS 15u
#define ROW_CELLS 0x28u                  /* the level select's plane map is 40 cells wide */
#define PLANE_A 0xc000u
#define PLANE_ROW_BYTES 0x80u
#define LAST_MUSIC 0x32u
#define CREDITS_MUSIC 0xdcu              /* Sonic & Knuckles' credits */
#define FIRST_SOUND 0x33u
#define LAST_SOUND 0xdfu
#define STOP_ALL_SOUND 0xe2u
#define FONT_LETTER_A 0x1eu              /* the level select font's tiles */
#define FONT_DIGIT_0 0x10u
#define LABEL_WIDTH 10u
#define JUMP 16u                         /* places A moves on */

/* The songs $01 to $32 and the credits; the sounds less the credits. */
#define MUSIC_COUNT (LAST_MUSIC + 1u)
#define SOUND_COUNT (LAST_SOUND - FIRST_SOUND)

static uint8_t sound_place;             /* the SOUNDS line's place in its list */
static int credits_only;                /* CREDITS was chosen: the ending starts at the credits */
static int knuckles_scene;              /* Knuckles' own ending: KNUCKLES_ENDING or KNUCKLES_CREDITS */
static int from_level_select;           /* ENDING or CREDITS was chosen: the ending's art is put in first */
static uint8_t art_buffer[0x10000];      /* art unpacked from the ROM before it goes to VRAM */
#define ENDING_ZONE_ID 0x0du
#define KNUCKLES_ZONE 0x0a01u            /* Sky Sanctuary's second act */
#define KNUCKLES_ZONE_ID 0x0au
#define KNUCKLES_ENDING DCRSDK_KNUCKLES_SCENE_ENDING
#define KNUCKLES_CREDITS DCRSDK_KNUCKLES_SCENE_CREDITS
#define CREDITS_SONG 0xdcu
#define FIRST_COMMAND 0xe0u
#define STOP_ALL 0xe2u                    /* cmd_Stop: music and sound effects */
#define KOS_QUEUE_ENTRIES 4u
#define KOS_MODULE_SLOTS 4u

unsigned dcrsdk_level_select_lines(const S3kMemory *memory)
{
    return dcrsdk_edition_on(memory) ? LINE_COUNT : MUSIC_LINE + 1u;
}

/* The sound at a place in a line's list. */
static uint8_t sound_at(unsigned place, int music)
{
    if (music)
        return (uint8_t)(place < LAST_MUSIC ? place + 1u : CREDITS_MUSIC);
    return (uint8_t)(FIRST_SOUND + place < CREDITS_MUSIC ? FIRST_SOUND + place : FIRST_SOUND + place + 1u);
}

static void put_label(uint8_t *map, unsigned row, const char *text, unsigned width)
{
    for (unsigned i = 0; i < width; i++) {
        char c = *text ? *text++ : ' ';
        uint16_t tile = c == ' ' ? 0u : (uint16_t)(c - 'A' + FONT_LETTER_A);
        s3k_put16(map + (row * ROW_CELLS + RIGHT_COLUMN + i) * 2u, tile);
    }
}

/* HALFWAY POINT is listed */
int dcrsdk_level_select_halfway(const S3kMemory *memory)
{
#if DCRSDK_LBZ_ESCAPE
    return dcrsdk_feature_value(memory, DCRSDK_FEATURE_LBZ_ENDING) != 0
        && !s3k_be16(RAM(memory, S3K_RAM_SK_ALONE_FLAG));       /* (Sonic & Knuckles alone has no Launch Base) */
#else
    (void)memory;
    return 0;
#endif
}

/* MUSHROOM HILL, FLYING BATTERY and SANDOPOLIS a row down, HALFWAY POINT in the room made */
static void put_halfway(uint8_t *map)
{
    static const char name[] = "HALFWAY POINT";
    for (unsigned row = LEFT_LAST_ROW; row > HALFWAY_ROW; row--)
        memcpy(map + (row + 1u) * ROW_CELLS * 2u, map + row * ROW_CELLS * 2u, RIGHT_COLUMN * 2u);
    memset(map + (HALFWAY_ROW + 1u) * ROW_CELLS * 2u, 0, RIGHT_COLUMN * 2u);
    for (unsigned i = 0; name[i]; i++)
        s3k_put16(map + (HALFWAY_ROW * ROW_CELLS + LEFT_COLUMN + i) * 2u,
                  name[i] == ' ' ? 0u : (uint16_t)(name[i] - 'A' + FONT_LETTER_A));
}

static void copy_row(uint8_t *map, unsigned to, unsigned from)
{
    for (unsigned column = RIGHT_COLUMN; column < ROW_CELLS; column++)
        s3k_put16(map + (to * ROW_CELLS + column) * 2u, s3k_be16(map + (from * ROW_CELLS + column) * 2u));
}

/* Called once the level select has built its plane map in RAM (at map). */
void dcrsdk_sound_test_labels(S3kMemory *memory, uint8_t *map)
{
    if (!dcrsdk_edition_on(memory))
        return;
    /* SOUND TEST, SPECIAL STAGE and BONUS each move one slot down; MUSIC and SOUNDS both
       copy the SOUND TEST line, stars and all; ENDING and CREDITS take BONUS' rows. */
    copy_row(map, MUSIC_ROW, SOUND_TEST_ROW);
    copy_row(map, SOUNDS_ROW, SOUND_TEST_ROW);
    for (unsigned row = SOUND_TEST_ROW; row-- > ENDING_ROW;)
        copy_row(map, row + SLOT_ROWS + (row >= SPECIAL_STAGE_ROW ? BONUS_3_ROWS : 0u), row);
    if (BONUS_3_ROWS)                    /* the clear row between BONUS 3 and SPECIAL STAGE */
        for (unsigned column = RIGHT_COLUMN; column < ROW_CELLS; column++)
            s3k_put16(map + ((SPECIAL_STAGE_ROW + SLOT_ROWS) * ROW_CELLS + column) * 2u, 0);
    for (unsigned row = ENDING_ROW; row < ENDING_ROW + SLOT_ROWS; row++)
        for (unsigned column = RIGHT_COLUMN; column < ROW_CELLS; column++)
            s3k_put16(map + (row * ROW_CELLS + column) * 2u, 0);
    put_label(map, MUSIC_ROW, "MUSIC", LABEL_WIDTH);
    put_label(map, SOUNDS_ROW, "SOUNDS", LABEL_WIDTH);
    put_label(map, ENDING_ROW, "ENDING", LABEL_WIDTH);
    put_label(map, CREDITS_ROW, "CREDITS", LABEL_WIDTH);
    if (dcrsdk_level_select_halfway(memory))
        put_halfway(map);
    uint16_t music = s3k_be16(RAM(memory, S3K_LEVEL_SOUND_TEST_SOUND));
    if ((music & 255u) >= MUSIC_COUNT)
        s3k_put16(RAM(memory, S3K_LEVEL_SOUND_TEST_SOUND), (uint16_t)(music & 0xff00u));
}

static S3kResult vram_write(S3kVdp *vdp, unsigned address)
{
    TRY(s3k_vdp_control_write(vdp, (uint16_t)(0x4000u | (address & 0x3fffu))));
    return s3k_vdp_control_write(vdp, (uint16_t)(address >> 14));
}

static S3kResult draw_number(S3kVdp *vdp, unsigned row, uint8_t value, uint16_t palette)
{
    TRY(vram_write(vdp, PLANE_A + row * PLANE_ROW_BYTES + NUMBER_COLUMN * 2u));
    for (int shift = 4; shift >= 0; shift -= 4) {
        unsigned digit = (value >> shift) & 15u;
        if (digit >= 10u)
            digit += 4u;                 /* the font's letters come after a gap */
        TRY(s3k_vdp_data_write(vdp, (uint16_t)(digit + FONT_DIGIT_0 + palette)));
    }
    return S3K_OK;
}

/* Draws the SOUNDS, ENDING, CREDITS or HALFWAY POINT line, highlighted (palette $6000) or not, and
 * SOUNDS' number. MUSIC, BONUS and SPECIAL STAGE are drawn by the original's code,
 * three rows down, those under BONUS 3 four (dcrsdk_level_select_shift). */
S3kResult dcrsdk_level_select_mark(S3kVdp *vdp, unsigned line, uint16_t palette)
{
    S3kMemory *memory = vdp->memory;
    unsigned row = line == ENDING_LINE ? ENDING_ROW : line == CREDITS_LINE ? CREDITS_ROW : line == HALFWAY_LINE ? HALFWAY_ROW : SOUNDS_ROW;
    unsigned column = line == HALFWAY_LINE ? LEFT_MARK_COLUMN : MARK_COLUMN;
    const uint8_t *cells = memory->ram + row * ROW_CELLS * 2u + column;
    TRY(vram_write(vdp, PLANE_A + row * PLANE_ROW_BYTES + column));
    for (unsigned i = 0; i < MARK_CELLS; i++)
        TRY(s3k_vdp_data_write(vdp, (uint16_t)(s3k_be16(cells + i * 2u) + palette)));
    return row == SOUNDS_ROW ? draw_number(vdp, SOUNDS_ROW, sound_place, palette) : S3K_OK;
}

/* Draws the SOUNDS number as the screen is set up. */
S3kResult dcrsdk_sound_test_draw(S3kVdp *vdp)
{
    if (!dcrsdk_edition_on(vdp->memory))
        return S3K_OK;
    return dcrsdk_level_select_mark(vdp, SOUNDS_LINE, 0);
}

unsigned dcrsdk_sound_test_number(const S3kMemory *memory, int music)
{
    return music ? s3k_be16(RAM(memory, S3K_LEVEL_SOUND_TEST_SOUND)) & 255u : sound_place;
}

/* The MUSIC, SOUNDS, ENDING and CREDITS lines' buttons. */
S3kResult dcrsdk_sound_test_controls(S3kGameHost *host, unsigned line, uint8_t pressed)
{
    S3kMemory *memory = host->vdp->memory;
    if (line >= ENDING_LINE) {           /* across to SANDOPOLIS; C picks the character, as on the zones */
        if (pressed & (S3K_PAD_LEFT | S3K_PAD_RIGHT))
            s3k_put16(RAM(memory, LEVEL_SELECT_OPTION), (uint16_t)(LAUNCH_BASE_LINE + line - ENDING_LINE));
        if (pressed & S3K_PAD_C) {
            uint16_t player = (uint16_t)(s3k_be16(RAM(memory, S3K_RAM_PLAYER_OPTION)) + 1u);
            s3k_put16(RAM(memory, S3K_RAM_PLAYER_OPTION), player >= PLAYER_OPTIONS ? 0u : player);
        }
        return S3K_OK;
    }
    int music = line == MUSIC_LINE;
    uint16_t stored = s3k_be16(RAM(memory, S3K_LEVEL_SOUND_TEST_SOUND));
    unsigned length = music ? MUSIC_COUNT : SOUND_COUNT;
    unsigned place = (music ? (stored & 255u) : sound_place) % length;

    if (pressed & S3K_PAD_LEFT)
        place = (place + length - 1u) % length;
    if (pressed & S3K_PAD_RIGHT)
        place = (place + 1u) % length;
    if (pressed & S3K_PAD_A)
        place = (place + JUMP) % length;
    if (music)
        s3k_put16(RAM(memory, S3K_LEVEL_SOUND_TEST_SOUND), (uint16_t)((stored & 0xff00u) | place));
    else
        sound_place = (uint8_t)place;

    uint8_t value = sound_at(place, music);
    if (pressed & S3K_PAD_C) {
        TRY(s3k_play_music(memory, value, host->bus, host->bus_user));
        cpu_uncounted(1);                /* the S3 cheat check is not in the lock-on game */
        S3kResult cheat = s3k_level_select_sound_cheat(host, value);
        cpu_uncounted(0);
        TRY(cheat);
    }
    if (pressed & S3K_PAD_B)
        TRY(s3k_play_music(memory, STOP_ALL_SOUND, host->bus, host->bus_user));
    return S3K_OK;
}

/* How far down the original's lines that moved are drawn: BONUS, SPECIAL STAGE and MUSIC */
unsigned dcrsdk_level_select_shift(const S3kMemory *memory, unsigned line)
{
    if (line >= MUSHROOM_HILL_LINE && line < SANDOPOLIS_LINE + 2u)
        return dcrsdk_level_select_halfway(memory) ? 1u : 0u;
    if (!dcrsdk_edition_on(memory) || line < BONUS_LINE || line > MUSIC_LINE)
        return 0u;
    return SLOT_ROWS + (line >= SPECIAL_STAGE_LINE ? BONUS_3_ROWS : 0u);
}

/* Up and Down: the next line in the order the screen shows them, -1 for none (the original's order) */
int dcrsdk_level_select_step(const S3kMemory *memory, unsigned line, int up)
{
    static const uint8_t order[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, HALFWAY_LINE, 12, 13, 14, 15, 16, 17,
        18, 19, 20, 21, 22, 23, 24, 25, 26, DOOMSDAY_LINE, ENDING_LINE, CREDITS_LINE,
        BONUS_LINE, BONUS_LINE + 1, SPECIAL_STAGE_LINE, SPECIAL_STAGE_LINE + 1, MUSIC_LINE, SOUNDS_LINE,
    };
    const unsigned count = sizeof order / sizeof order[0];
    if (!dcrsdk_edition_on(memory))
        return -1;
    const unsigned by = up ? count - 1u : 1u;
    for (unsigned i = 0; i < count; i++)
        if (order[i] == line) {
            unsigned next = (i + by) % count;
            if (order[next] == HALFWAY_LINE && !dcrsdk_level_select_halfway(memory))
                next = (next + by) % count;
            return order[next];
        }
    return 0;
}

/* Left and Right from a zone: the line beside it, -1 for the original's */
int dcrsdk_level_select_across(const S3kMemory *memory, unsigned line)
{
    if (!dcrsdk_edition_on(memory))
        return -1;
    if (line >= LAUNCH_BASE_LINE && line < LAUNCH_BASE_LINE + 2u)
        return (int)(ENDING_LINE + line - LAUNCH_BASE_LINE);
    if (line >= MUSHROOM_HILL_LINE && line < MUSHROOM_HILL_LINE + 2u)
        return (int)(BONUS_LINE + line - MUSHROOM_HILL_LINE);
    if (line >= FLYING_BATTERY_LINE && line < FLYING_BATTERY_LINE + 2u)
        return (int)(SPECIAL_STAGE_LINE + line - FLYING_BATTERY_LINE);
    if (line >= SANDOPOLIS_LINE && line < SANDOPOLIS_LINE + 2u)
        return (int)(MUSIC_LINE + line - SANDOPOLIS_LINE);
    if (line >= BONUS_LINE && line < BONUS_LINE + 2u)
        return (int)(MUSHROOM_HILL_LINE + line - BONUS_LINE);
    if (line >= SPECIAL_STAGE_LINE && line < SPECIAL_STAGE_LINE + 2u)
        return (int)(FLYING_BATTERY_LINE + line - SPECIAL_STAGE_LINE);
    return -1;
}

/* Start on ENDING or CREDITS: the zone to start, the ending's; 0 for another line */
uint16_t dcrsdk_level_select_ending(const S3kMemory *memory, unsigned line)
{
    knuckles_scene = 0;
    if (!dcrsdk_edition_on(memory) || (line != ENDING_LINE && line != CREDITS_LINE))
        return 0;
    if (s3k_be16(RAM(memory, S3K_RAM_PLAYER_MODE)) == 3u) {
        knuckles_scene = line == CREDITS_LINE ? KNUCKLES_CREDITS : KNUCKLES_ENDING;
        credits_only = from_level_select = 0;
        return KNUCKLES_ZONE;
    }
    credits_only = line == CREDITS_LINE;
    from_level_select = 1;
    return ENDING_ZONE;
}

/* Asked by the ending's first screen set up: when the level select started it, the Master
 * Emerald's art is put in its tiles first. In the game the ending follows The Doomsday, whose
 * boss queues that same art into those same tiles (ArtKosM_EndingMasterEmerald at
 * ArtTile_Ending_MasterEmerald), so they hold the emerald when the ending queues it again.
 * From the level select they are empty, and would show garbage until the art had loaded. */
S3kResult dcrsdk_level_select_ending_art(S3kVdp *vdp)
{
    if (!from_level_select)
        return S3K_OK;
    from_level_select = 0;
    const S3kMemory *memory = vdp->memory;
    if (memory->rom.size <= S3K_ENDB_ARTKOSM_ENDINGMASTEREMERALD)
        return S3K_BAD_STREAM;
    size_t available = memory->rom.size - S3K_ENDB_ARTKOSM_ENDINGMASTEREMERALD, used, written;
    const uint8_t *packed;
    TRY(s3k_rom_slice(&memory->rom, S3K_ENDB_ARTKOSM_ENDINGMASTEREMERALD, available, &packed));
    TRY(s3k_kosinski_moduled(packed, available, art_buffer, sizeof art_buffer, &used, &written));
    return dcrsdk_vram_write_tiles(vdp, S3K_ENDB_ARTTILE_ENDING_MASTEREMERALD, art_buffer, (unsigned)(written / TILE_BYTES));
}

/* The level select's ENDING or CREDITS has started the ending, and its first screen is not set up yet */
int dcrsdk_level_select_started(void)
{
    return from_level_select;
}

/* While CREDITS is starting the ending, before its jump to the credits: the level start
 * fades the level select out to black, as for any level, not to the white the ending
 * comes out of after The Doomsday */
int dcrsdk_credits_pending(void)
{
    return credits_only;
}

/* A song asked for in that time (the falling scene's, at the level start) is asked as a
 * stop instead, so the credits song is the first heard, as the plane scene comes in */
uint8_t dcrsdk_credits_music(const S3kMemory *memory, uint8_t song)
{
    if (credits_only && *RAM(memory, S3K_RAM_CURRENT_ZONE) == ENDING_ZONE_ID && song != CREDITS_SONG && song < FIRST_COMMAND)
        return STOP_ALL;
    if (knuckles_scene && *RAM(memory, S3K_RAM_CURRENT_ZONE) == KNUCKLES_ZONE_ID && song != CREDITS_SONG && song < FIRST_COMMAND)
        return STOP_ALL;
    return song;
}

/* Knuckles' own ending or credits, from the level select until the scene has started; 0 otherwise */
int dcrsdk_knuckles_scene(void)
{
    return knuckles_scene;
}

/* Sky Sanctuary's second act as it is when Mecha Sonic has been beaten and the screen is white (his ending),
 * or as that ending leaves it (his credits). In place of the act's own start, SSZ2_ScreenInit. */
#define PALETTE_WORD 2u
#define PALETTE_CYCLE_COUNTERS 0xfffff650u
#define CAMERA_MIN_Y 0xffffee18u
#define UNK_EVENTS_CAMERA 0xfffffaa2u    /* the original's _unkFAA2, set as Mecha Sonic goes */
#define UNK_EMERALDS 0xfffffa88u         /* _unkFA88: 2 Super Emeralds, 0 Chaos Emeralds, -2 neither */
#define UNK_CLOUDS 0xfffffab9u
#define UNK_SCROLL 0xfffffac4u
#define EVENTS_ROUTINE_FG 0xffffeec0u
#define SCENE_OBJECT 0x5e6c0u
#define CAMERA_OBJECT 0x59078u
#define WHITE_FADE_OBJECT 0x85ee6u
#define CLOUD_OBJECT 0x5f94cu
#define SCENE_CAMERA_X 0x240u
#define SCENE_CAMERA_Y 0x400u
#define CREDITS_CAMERA_Y 0x2a0u
#define CREDITS_FALL_CAMERA_Y 0x600u
#define PLANE_COLOUR 0x00eeu
#define SUPER_COLOURS 0x08c00ce0u

static S3kResult scene_ending(S3kMemory *memory)
{
    uint32_t object;
    uint16_t counter;
    int found;
    TRY(s3k_load_palette(memory, S3K_START_PAL_KNUCKLES, 0));
    TRY(s3k_allocate_object(memory, &object, &counter, &found));
    if (!found)
        return S3K_OK;
    s3k_put32(RAM(memory, object), SCENE_OBJECT);
    TRY(s3k_create_new_sprite4(memory, &object, &counter, &found));
    if (!found)
        return S3K_OK;
    s3k_put32(RAM(memory, object), CAMERA_OBJECT);
    s3k_put16(RAM(memory, object + 0x30u), 1);
    TRY(s3k_create_new_sprite4(memory, &object, &counter, &found));
    if (found)
        s3k_put32(RAM(memory, object), WHITE_FADE_OBJECT);
    return S3K_OK;
}

static S3kResult scene_credits(S3kMemory *memory)
{
    uint32_t object;
    uint16_t counter, camera_y = CREDITS_CAMERA_Y, scroll = 0x80u;
    int found;
    s3k_ending_ed_sub_5fe82(memory);
    const int emeralds = (int8_t)*RAM(memory, UNK_EMERALDS);
    s3k_put16(RAM(memory, EVENTS_ROUTINE_FG), 4);
    *RAM(memory, UNK_CLOUDS) = 0x3f;
    if (emeralds < 0) {                   /* the island falls after the credits */
        camera_y = CREDITS_FALL_CAMERA_Y;
        scroll = (uint16_t)(0u - scroll);
        TRY(s3k_allocate_object(memory, &object, &counter, &found));
        if (found) {
            uint8_t *camera = RAM(memory, object);
            s3k_put32(camera, CAMERA_OBJECT);
            camera[5] = 8;
            s3k_put16(camera + 0x30, 0x2000);
            camera[0x38] = camera[0x39] = 0xff;
            s3k_put16(camera + 0x3c, 0x8000u);
        }
    }
    s3k_put16(RAM(memory, UNK_SCROLL), scroll);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_Y), camera_y);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_Y_COPY), camera_y);
    TRY(s3k_allocate_object(memory, &object, &counter, &found));
    if (found)
        s3k_put32(RAM(memory, object), CLOUD_OBJECT);
    const uint8_t *colours;
    TRY(s3k_rom_slice(&memory->rom, S3K_ENDED_PAL_FBZCLOUD, 0x10, &colours));
    memcpy(RAM(memory, S3K_RAM_TARGET_PALETTE), colours, 0x10);
    TRY(s3k_rom_slice(&memory->rom, S3K_ENDB_PAL_ENDINGSMALLPLANE, 0x20, &colours));
    memcpy(RAM(memory, S3K_RAM_TARGET_PALETTE_LINE_2), colours, 0x20);
    s3k_put16(RAM(memory, S3K_RAM_TARGET_PALETTE_LINE_2 + PALETTE_WORD), PLANE_COLOUR);
    if (emeralds > 0)
        s3k_put32(RAM(memory, S3K_RAM_TARGET_PALETTE_LINE_2 + 0x20u + 14u * PALETTE_WORD), SUPER_COLOURS);
    return S3K_OK;
}

S3kResult dcrsdk_knuckles_scene_start(S3kMemory *memory)
{
    static const uint32_t across[] = {S3K_RAM_CAMERA_X, S3K_RAM_CAMERA_COPY, S3K_RAM_CAMERA_MIN_X, S3K_RAM_CAMERA_MAX_X};
    static const uint32_t down[] = {S3K_RAM_CAMERA_Y, S3K_RAM_CAMERA_Y_COPY, CAMERA_MIN_Y, S3K_RAM_CAMERA_MAX_Y,
                                    S3K_RAM_CAMERA_TARGET_MAX_Y_POS};
    for (unsigned i = 0; i < sizeof across / sizeof across[0]; i++)
        s3k_put16(RAM(memory, across[i]), SCENE_CAMERA_X);
    for (unsigned i = 0; i < sizeof down / sizeof down[0]; i++)
        s3k_put16(RAM(memory, down[i]), SCENE_CAMERA_Y);
    *RAM(memory, S3K_RAM_SCROLL_LOCK) = 0xff;
    *RAM(memory, S3K_RAM_EVENTS_FG_4 + 1u) = 0xff;   /* the ground goes */
    *RAM(memory, UNK_EVENTS_CAMERA) = 0xff;
    if (knuckles_scene == KNUCKLES_CREDITS)
        return scene_credits(memory);
#if DCRSDK_CREDITS_SCREEN
    dcrsdk_completion_ending(memory, 1);
#endif
    return scene_ending(memory);
}

/* Where the island is as the scene starts (_unkEE9C) */
uint32_t dcrsdk_knuckles_scene_island(const S3kMemory *memory)
{
    if (knuckles_scene != KNUCKLES_CREDITS)
        return 0;
    return *RAM(memory, UNK_EMERALDS) & 0x80u ? 0x02180e15u : 0xfeb88e15u;
}

/* After each frame's screen events: 1 while the credits' planes are still to be drawn, all in one frame and in
 * black. The scene is no longer the level select's once it has faded in. */
int dcrsdk_knuckles_scene_drawing(S3kMemory *memory)
{
    if (knuckles_scene == KNUCKLES_CREDITS) {
        *RAM(memory, PALETTE_CYCLE_COUNTERS) = 0xff;   /* no colours change until then */
        const unsigned routine = s3k_be16(RAM(memory, EVENTS_ROUTINE_FG));
        if (routine < 0x10u) {
            if (routine == 8u)
                *RAM(memory, S3K_RAM_EVENTS_FG_4 + 1u) = 0xff;   /* the island has gone by */
            return 1;
        }
        if (s3k_be16(RAM(memory, S3K_RAM_PALETTE_FADE_TIMER)))
            return 0;
        *RAM(memory, PALETTE_CYCLE_COUNTERS) = 0;
    }
    knuckles_scene = 0;
    return 0;
}

/* For CREDITS: everything in the art queues unpacked at once, as a level's own art is before
 * it starts, rather than a piece a frame. Plain Kosinski entries go to their RAM, Kosinski
 * modules to their tiles, and the queues are left empty, as the console leaves them when it has
 * done. Only while nothing queued has been started on; otherwise the queue is left to itself. */
S3kResult dcrsdk_load_queued_art_now(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    unsigned count = s3k_be16(RAM(memory, S3K_RAM_KOS_COUNT));
    uint32_t first = s3k_be32(RAM(memory, S3K_RAM_KOS_MODULE_QUEUE));
    if (count & 0x8000u)
        return S3K_OK;                    /* a stream is part way through: left to the queue */
    if (first) {                          /* the first module untouched: its count still as its size word gives it */
        if (first < 2u || first - 2u >= memory->rom.size)
            return S3K_OK;
        unsigned size = s3k_be16(memory->rom.bytes + first - 2u), words, modules, last;
        if (size == 0xa000u)
            size = 0x8000u;
        words = size >> 1;
        last = words & 0x7ffu;
        modules = words >> 11;
        if (!last) {
            modules = (modules - 1u) & 255u;
            last = 0x800u;
        }
        if (*RAM(memory, S3K_RAM_KOS_MODULES_LEFT) != (uint8_t)(modules + 1u) ||
            s3k_be16(RAM(memory, S3K_RAM_KOS_LAST_SIZE)) != last)
            return S3K_OK;
    }
    for (unsigned i = 0; i < count && i < KOS_QUEUE_ENTRIES; i++) {
        const uint8_t *entry = RAM(memory, S3K_RAM_KOS_QUEUE) + i * 8u;
        uint32_t source = s3k_be32(entry), destination = s3k_be32(entry + 4) & 0xffffu;
        if (source >= memory->rom.size)
            return S3K_BAD_STREAM;
        size_t used, written;
        TRY(s3k_kosinski(memory->rom.bytes + source, memory->rom.size - source,
                         memory->ram + destination, 0x10000u - destination, &used, &written));
    }
    s3k_put16(RAM(memory, S3K_RAM_KOS_COUNT), 0);
    for (unsigned i = 0; i < KOS_MODULE_SLOTS; i++) {
        uint8_t *entry = RAM(memory, S3K_RAM_KOS_MODULE_QUEUE) + i * 6u;
        uint32_t source = s3k_be32(entry);
        if (!source)
            break;
        if (i == 0)
            source -= 2u;                 /* the first is kept past its size word (Queue_Kos_Module's init) */
        if (source >= memory->rom.size)
            return S3K_BAD_STREAM;
        size_t used, written;
        TRY(s3k_kosinski_moduled(memory->rom.bytes + source, memory->rom.size - source,
                                 art_buffer, sizeof art_buffer, &used, &written));
        TRY(dcrsdk_vram_write_tiles(vdp, s3k_be16(entry + 4) / TILE_BYTES, art_buffer, (unsigned)(written / TILE_BYTES)));
    }
    memset(RAM(memory, S3K_RAM_KOS_MODULES_LEFT), 0, S3K_RAM_KOS_MODULE_QUEUE - S3K_RAM_KOS_MODULES_LEFT + KOS_MODULE_SLOTS * 6u);
    return S3K_OK;
}

/* Asked by the ending as it starts: whether it starts at the credits (once) */
int dcrsdk_credits_only(void)
{
    int only = credits_only;
    credits_only = 0;
    return only;
}

#else
typedef int dcrsdk_sound_test_unused;
#endif
