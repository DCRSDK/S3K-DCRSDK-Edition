/*
 * padmap.h - game controller layouts, independent of the platform and of the game: part
 * of the shared controller folder (host/pads/README.md).
 *
 * A native frontend reads a controller's raw state (numbered buttons, axes and hats) and
 * identifies it by a GUID built from its bus type, USB vendor/product and version, the
 * same identification the community controller database uses (SDL_GameControllerDB,
 * "gamecontrollerdb.txt").  padmap looks the controller up in that database (built in,
 * plus an optional gamecontrollerdb.txt next to the program) and says which of the
 * standard elements (PE_*) are pressed.  Which element is which of the game's buttons is
 * the game's own part (Pulseman+: host/pm_pad_buttons.c).
 *
 * Sega style: a six-button Sega or Saturn pad has A and B as "a" and "b", and C as
 * "righttrigger"; X, Y, Z as "x", "y", "lefttrigger"; L and R as the shoulders.
 */
#ifndef PADMAP_H
#define PADMAP_H

#include <stdint.h>

#define PAD_MAX_BUTTONS 64
#define PAD_MAX_AXES 16
#define PAD_MAX_HATS 4

/* hat bits, as in the database (h0.1 = up, h0.2 = right, h0.4 = down, h0.8 = left) */
enum { PAD_HAT_UP = 1, PAD_HAT_RIGHT = 2, PAD_HAT_DOWN = 4, PAD_HAT_LEFT = 8 };

/* a controller's state as the platform reads it */
typedef struct {
    int nbuttons;
    int naxes;
    int nhats;
    uint8_t buttons[PAD_MAX_BUTTONS];   /* 1 pressed */
    int16_t axes[PAD_MAX_AXES];         /* -32768 .. 32767 */
    uint8_t hats[PAD_MAX_HATS];         /* as the database: 1 up, 2 right, 4 down, 8 left */
} pad_raw_t;

/* the standard controller elements the database names */
enum {
    PE_A, PE_B, PE_X, PE_Y, PE_BACK, PE_GUIDE, PE_START, PE_LEFTSTICK, PE_RIGHTSTICK,
    PE_LEFTSHOULDER, PE_RIGHTSHOULDER, PE_DPUP, PE_DPDOWN, PE_DPLEFT, PE_DPRIGHT,
    PE_LEFTX, PE_LEFTY, PE_RIGHTX, PE_RIGHTY, PE_LEFTTRIGGER, PE_RIGHTTRIGGER,
    PE_COUNT
};

/* where an element comes from */
typedef struct {
    uint8_t kind;                   /* 0 none, 1 button, 2 axis, 3 hat */
    uint8_t index;
    uint8_t hatmask;                /* a hat's direction */
    int8_t half;                    /* an axis: 0 whole, +1 its positive half, -1 its negative */
    uint8_t invert;                 /* an axis turned round */
} pad_src_t;

typedef struct {
    char name[128];
    int found;                      /* 0: no entry, a guessed layout */
    pad_src_t src[PE_COUNT];
} pad_layout_t;

#define PAD_STICK_PRESSED 16000         /* a stick or trigger past this counts as pressed */

/* platform names used in the database: "Windows", "Mac OS X", "Linux" */
void padmap_init(const char *platform, const char *user_db_path);

/* Look up a controller by its 32-hex-digit GUID; name is used when there is no
   entry.  Fills layout (a guessed layout if unknown). */
void padmap_lookup(const char *guid, const char *name, pad_layout_t *layout);

/* standard element value: buttons 0/1, sticks -32768..32767, triggers 0..32767 */
int padmap_value(const pad_layout_t *l, const pad_raw_t *raw, int element);

/* an element pressed: a button, or a trigger or stick past half way */
int padmap_pressed(const pad_layout_t *l, const pad_raw_t *raw, int element);

/* an element's name on the screen (A, B, X, Y, BACK, START, LB, RT ...), or NULL for one
   that cannot be mapped (the d-pad, the sticks' directions) */
const char *padmap_element_label(int element);

/* GUID text as the database writes it: 16 bytes, lower-case hex */
void padmap_guid(char out[33], uint16_t bus, uint16_t vendor, uint16_t product, uint16_t version);

#endif
