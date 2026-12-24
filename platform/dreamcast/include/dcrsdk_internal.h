/* Tongara's DCRSDK Extras: helpers shared by the extras' own source files. The
 * game's files never include this; they use dcrsdk_extras.h. */
#ifndef DCRSDK_INTERNAL_H
#define DCRSDK_INTERNAL_H

#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS

#include "s3k_rom_symbols.h"

#define RAM(m, a) ((m)->ram + ((a) & 65535u))
#define TRY(call) do { S3kResult result_ = (call); if (result_ != S3K_OK) return result_; } while (0)

/* Object fields every object has. Fields from $2E on are each object's own. */
enum {
    OBJECT_RENDER = 0x04,
    OBJECT_ROUTINE = 0x05,
    OBJECT_HEIGHT = 0x06,             /* half height, for the screen check */
    OBJECT_WIDTH = 0x07,              /* half width */
    OBJECT_PRIORITY = 0x08,           /* sprite order: lower is drawn in front */
    OBJECT_ART_TILE = 0x0a,
    OBJECT_MAPPINGS = 0x0c,
    OBJECT_X = 0x10,
    OBJECT_Y = 0x14,
    OBJECT_X_SPEED = 0x18,
    OBJECT_Y_SPEED = 0x1a,
    OBJECT_GROUND_SPEED = 0x1c,
    OBJECT_ANIMATION = 0x20,
    OBJECT_FRAME = 0x22,
    OBJECT_ANIMATION_FRAME = 0x23,
    OBJECT_STATUS = 0x2a,
    OBJECT_SUBTYPE = 0x2c
};

/* The player object's own fields. */
enum {
    PLAYER_Y_RADIUS = 0x1e,
    PLAYER_PREVIOUS_ANIMATION = 0x21,
    PLAYER_ANIMATION_TIMER = 0x24,
    PLAYER_GLIDE_TURN = 0x25,
    PLAYER_ANGLE = 0x26,
    PLAYER_CONTROL = 0x2e,            /* $81 moved by an opening, $83 also hidden */
    PLAYER_GLIDE_STATE = 0x2f,        /* Knuckles: 1 gliding, 2 falling from a glide */
    PLAYER_MOVE_LOCK = 0x32
};

#define RENDER_FLIP_X 0x01u
#define RENDER_LEVEL_COORDINATES 0x04u
#define STATUS_FACING_LEFT 0x01u
#define STATUS_IN_AIR 0x02u
#define OBJECT_SLOT_SIZE ((uint32_t)sizeof(S3kObject))
#define TILE_BYTES 32u

static inline uint16_t ram_word(const S3kMemory *memory, uint32_t address)
{
    return s3k_be16(memory->ram + (address & 65535u));
}

/* The first dynamic object running this code, or 0 if none is. */
uint32_t dcrsdk_find_object(const S3kMemory *memory, uint32_t code);

/* Queues the art of a frame from its DPLC list, as Perform_DPLC does. */
S3kResult dcrsdk_load_dplc_frame(S3kMemory *memory, uint32_t list, uint32_t art, unsigned tile,
                                 unsigned frame);

/* Writes tiles into VRAM through the VDP's data port, as the game's own
 * loads do, so every frontend's renderer sees the change. */
/* Back to the title screen from the options screen (src/dcrsdk_title_menu.c). */
S3kResult dcrsdk_leave_options(S3kGameHost *host);

/* The options screen's font: the tile for a character (src/dcrsdk_options_menu.c). */
uint16_t dcrsdk_options_font_tile(char c);
S3kResult dcrsdk_options_load_font(S3kVdp *vdp);

/* The options screen's ticker (src/dcrsdk_ticker.c). */
S3kResult dcrsdk_ticker_start(S3kVdp *vdp, const char *text);
S3kResult dcrsdk_ticker_frame(S3kVdp *vdp, const char *text);
S3kResult dcrsdk_ticker_stop(S3kVdp *vdp);
S3kResult dcrsdk_ticker_notice(S3kVdp *vdp, const char *text);   /* Dreamcast port: NOW SAVING */

S3kResult dcrsdk_vram_write_tiles(S3kVdp *vdp, unsigned first_tile, const uint8_t *tiles,
                                  unsigned count);

#endif

#endif
