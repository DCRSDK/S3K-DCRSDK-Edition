/* Tongara's DCRSDK Extras: what the expanded openings share among themselves. */
#ifndef DCRSDK_INTRO_H
#define DCRSDK_INTRO_H

#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS

/* The extras' object codes and mappings sit above the ROM's address range,
 * so they never clash with the game's own. */
#define DCRSDK_OBJECT_MASK 0xfff00000u
#define DCRSDK_OBJECT_BASE 0x00e00000u
enum {
    DCRSDK_OBJECT_SONIC_INTRO = DCRSDK_OBJECT_BASE + 1u,
    DCRSDK_OBJECT_HYPER_TRAIL,
    DCRSDK_OBJECT_SAND_PUFF,
    DCRSDK_OBJECT_KNUCKLES_INTRO,       /* Knuckles' scene in Sonic's opening */
    DCRSDK_OBJECT_TAILS_INTRO,
    DCRSDK_OBJECT_KNUCKLES_AIZ_INTRO,   /* Knuckles' own opening */
    DCRSDK_OBJECT_KNUCKLES_ANIMAL,
    DCRSDK_OBJECT_SURF_SONIC,
    DCRSDK_OBJECT_SURF_SPLASH,
    DCRSDK_OBJECT_SURF_WAVES,
    DCRSDK_OBJECT_SURF_BOARD,
    DCRSDK_OBJECT_EGGROBO_AHEAD,
    DCRSDK_OBJECT_EGG_MOBILE,
    DCRSDK_OBJECT_EGG_MOBILE_PART
};
#define DCRSDK_MAPPINGS_SAND_PUFF (DCRSDK_OBJECT_BASE + 0x10001u)
#define DCRSDK_MAPPINGS_SURF_SONIC (DCRSDK_OBJECT_BASE + 0x10002u)
#define DCRSDK_MAPPINGS_SURF_BOARD (DCRSDK_OBJECT_BASE + 0x10003u)

/* Art made by tools/build_intro_assets.py (src/dcrsdk_intro_assets.c). */
#define DCRSDK_SAND_PUFF_FRAMES 8u
#define DCRSDK_SAND_PUFF_TILES 16u             /* a 4x4 tile sprite a frame */
extern const uint8_t dcrsdk_sand_puff_frame_lengths[DCRSDK_SAND_PUFF_FRAMES];
extern const uint8_t dcrsdk_sand_puff_tiles[DCRSDK_SAND_PUFF_FRAMES][DCRSDK_SAND_PUFF_TILES * TILE_BYTES];

#define DCRSDK_TORNADO_COCKPIT_TILES 6u        /* the Tornado's cockpit without Tails */
extern const uint8_t dcrsdk_tornado_cockpit_tile[DCRSDK_TORNADO_COCKPIT_TILES];
extern const uint8_t dcrsdk_tornado_empty_cockpit[DCRSDK_TORNADO_COCKPIT_TILES * TILE_BYTES];

/* A frame of art drawn from the extras' own pieces: its tiles and its pieces
 * in their arrays. Pieces are laid out as in the ROM's mappings, with tile
 * numbers counted from the frame's first tile. */
typedef struct {
    uint16_t first_tile;
    uint8_t tile_count;
    uint8_t first_piece;
    uint8_t piece_count;
} DcrsdkArtFrame;

#if DCRSDK_INTRO_SURFING
#define DCRSDK_SURF_SONIC_FRAMES 9u            /* Sonic 3 style, by iCloudius */
#define DCRSDK_SURF_BOARD_FRAMES 4u
extern const DcrsdkArtFrame dcrsdk_surf_sonic_frames[DCRSDK_SURF_SONIC_FRAMES];
extern const uint8_t dcrsdk_surf_sonic_pieces[];
extern const uint8_t dcrsdk_surf_sonic_tiles[];
extern const DcrsdkArtFrame dcrsdk_surf_board_frames[DCRSDK_SURF_BOARD_FRAMES];
extern const uint8_t dcrsdk_surf_board_pieces[];
extern const uint8_t dcrsdk_surf_board_tiles[];
#endif

/* The beach in Sonic's opening: the view positions where sand is under
 * Sonic, and where a puff starts from his centre. */
#define DCRSDK_BEACH_VIEW_START 0x0a80u
#define DCRSDK_BEACH_VIEW_END 0x0c80u
#define DCRSDK_PUFF_BEHIND 8u
#define DCRSDK_PUFF_BELOW 0x14u                /* his feet */

/* Video memory the openings borrow, named once because some share it. The
 * sand puffs and the surfboard Sonic never show at the same time. */
#define DCRSDK_TILE_SAND_PUFF 0x5b8u           /* 8 frames' worth, also the surf Sonic's slot */
#define DCRSDK_TILE_SURF_SONIC 0x5b8u

/* The title card and HUD that end an opening (src/dcrsdk_objects.c). */
S3kResult dcrsdk_start_title_card(S3kMemory *memory);

/* Sonic's opening (src/dcrsdk_intro_sonic.c). */
S3kResult dcrsdk_sonic_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);
S3kResult dcrsdk_hyper_trail(S3kMemory *memory, uint32_t address);
S3kResult dcrsdk_knuckles_in_sonic_intro(S3kMemory *memory, uint32_t address);
int dcrsdk_extended_intros(const S3kMemory *memory);
void dcrsdk_take_over_knuckles(S3kMemory *memory);
/* How far the scenery moved this frame: the view, plus the Angel Island
 * opening's scrolling foreground. */
int dcrsdk_scenery_moved(const S3kMemory *memory, uint16_t *last_view_x, uint16_t *last_foreground_x);

/* Sand puffs (src/dcrsdk_sand_puff.c). A puff starts at a screen position
 * (with the 128 pixel sprite offset) and stays on that spot of ground. */
S3kResult dcrsdk_sand_puff_spawn(S3kMemory *memory, uint16_t x, uint16_t y);
S3kResult dcrsdk_sand_puff(S3kMemory *memory, uint32_t address);
int dcrsdk_sand_puff_pieces(const uint8_t *object, const uint8_t **pieces, unsigned *count);
S3kResult dcrsdk_sand_puff_upload(S3kVdp *vdp);

/* Tails' opening (src/dcrsdk_intro_tails.c). */
S3kResult dcrsdk_tails_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);
int dcrsdk_tails_intro_playing(void);
S3kResult dcrsdk_tornado_cockpit_upload(S3kVdp *vdp);

/* Knuckles' opening (src/dcrsdk_intro_knuckles.c). */
S3kResult dcrsdk_knuckles_aiz_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);
S3kResult dcrsdk_knuckles_animal(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);

/* The end of Knuckles' opening (src/dcrsdk_knuckles_ship.c). The opening
 * tells it what Knuckles does and asks whether the ship has gone. */
#if DCRSDK_KNUCKLES_SHIP_SCENE
void dcrsdk_ship_scene_reset(void);
S3kResult dcrsdk_ship_scene_glide(S3kMemory *memory, uint16_t knuckles_x);
void dcrsdk_ship_scene_knuckles_up(void);
void dcrsdk_ship_scene_knuckles_punched(void);
int dcrsdk_ship_scene_ship_leaving(void);
int dcrsdk_ship_scene_ship_gone(void);
S3kResult dcrsdk_eggrobo_ahead(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);
S3kResult dcrsdk_egg_mobile(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user);
S3kResult dcrsdk_egg_mobile_part(S3kMemory *memory, uint32_t address);
S3kResult dcrsdk_ship_scene_art_upload(S3kVdp *vdp);
#endif

/* Sonic's surfboard opening (src/dcrsdk_intro_surfing.c). Sonic's opening
 * starts it where Super Sonic would fly in. */
#if DCRSDK_INTRO_SURFING
int dcrsdk_surfing_opening(void);
S3kResult dcrsdk_surf_return(S3kMemory *memory, uint32_t tornado_opening);
S3kResult dcrsdk_surf_intro(S3kMemory *memory, uint32_t address);
S3kResult dcrsdk_surf_splash(S3kMemory *memory, uint32_t address);
S3kResult dcrsdk_surf_waves(S3kMemory *memory, uint32_t address);
S3kResult dcrsdk_surf_board(S3kMemory *memory, uint32_t address);
int dcrsdk_surf_sprite_pieces(const uint8_t *object, const uint8_t **pieces, unsigned *count);
S3kResult dcrsdk_surf_art_upload(S3kVdp *vdp);
#endif

/* The Egg Robo head fix (src/dcrsdk_bugfixes.c). */
#if DCRSDK_FIX_EGG_ROBO_HEAD
S3kResult dcrsdk_fix_egg_robo_head(S3kVdp *vdp);
#endif

#endif

#endif
