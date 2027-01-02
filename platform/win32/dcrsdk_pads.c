/* Tongara's DCRSDK Extras: pads on Windows (DCRSDK_FIX_SEGA_PADS).
 *
 * Every pad is read by the shared controller folder, host/pads/ (its
 * README.md), as in the other ports. This file is S3K's own part: which of a
 * pad's elements are the Mega Drive's buttons.
 *
 * A Sega pad, or any pad the controller database knows, is read Sega-style:
 * its A, B and C are A, B and C (the database's a, b and righttrigger), and
 * Back is all three. Two kinds keep DCRSDK's own mapping: an XInput pad that
 * is not a Sega pad (X or Y A, B B, A C), and a DirectInput pad the database
 * does not know, or every DirectInput pad once gamepad.ini changes its
 * buttons (A 3, B 2, C 1, Start 8 unless changed). The d-pad and the left
 * stick are the directions on all of them. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "s3k.h"
#include "dcrsdk_extras.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SEGA_PADS
#include "pads_win32.h"

#define MOST_PADS 2

static pad_layout_t dcrsdk_layout;      /* DCRSDK's buttons (or gamepad.ini's) */
static int ini_changed;                 /* gamepad.ini changes them: every DirectInput pad has them */

/* DCRSDK's buttons as a layout, with the d-pad on the first hat and the first
 * two axes, as his own joystick reading has it. */
static void make_dcrsdk_layout(const unsigned buttons[4])
{
    static const int elements[4] = { PE_A, PE_B, PE_RIGHTTRIGGER, PE_START };
    static const struct { int element; uint8_t hat; } hat[4] = {
        { PE_DPUP, PAD_HAT_UP }, { PE_DPDOWN, PAD_HAT_DOWN }, { PE_DPLEFT, PAD_HAT_LEFT }, { PE_DPRIGHT, PAD_HAT_RIGHT },
    };
    memset(&dcrsdk_layout, 0, sizeof dcrsdk_layout);
    strcpy(dcrsdk_layout.name, "DCRSDK's buttons");
    dcrsdk_layout.found = 1;
    for (int i = 0; i < 4; i++) {
        dcrsdk_layout.src[elements[i]] = (pad_src_t){ .kind = 1, .index = (uint8_t)(buttons[i] - 1u) };
        dcrsdk_layout.src[hat[i].element] = (pad_src_t){ .kind = 3, .hatmask = hat[i].hat };
    }
    dcrsdk_layout.src[PE_LEFTX] = (pad_src_t){ .kind = 2, .index = 0 };
    dcrsdk_layout.src[PE_LEFTY] = (pad_src_t){ .kind = 2, .index = 1 };
}

static const pad_layout_t *layout_of(const pad_t *pad)
{
    return !pad->xinput && (ini_changed || !pad->layout.found) ? &dcrsdk_layout : &pad->layout;
}

/* TONGARA-EXTRAS: SUPER BUTTON: Y, or the C rule for a pad whose layout has none. */
static unsigned super_button_of(const pad_t *pad)
{
    const pad_layout_t *l = layout_of(pad);
    if (!pad->xinput && !l->src[PE_Y].kind)
        return DCRSDK_PAD_ONLY_ABC;
    return padmap_pressed(l, &pad->raw, PE_Y) ? DCRSDK_PAD_SUPER : 0u;
}

/* A pad's Mega Drive buttons now. */
static uint8_t buttons_of(const pad_t *pad)
{
    const pad_layout_t *l = layout_of(pad);
    const pad_raw_t *raw = &pad->raw;
    uint8_t m = 0;
    int x = padmap_value(l, raw, PE_LEFTX), y = padmap_value(l, raw, PE_LEFTY);
    if (padmap_pressed(l, raw, PE_DPUP) || y < -PAD_STICK_PRESSED) m |= S3K_PAD_UP;
    if (padmap_pressed(l, raw, PE_DPDOWN) || y > PAD_STICK_PRESSED) m |= S3K_PAD_DOWN;
    if (padmap_pressed(l, raw, PE_DPLEFT) || x < -PAD_STICK_PRESSED) m |= S3K_PAD_LEFT;
    if (padmap_pressed(l, raw, PE_DPRIGHT) || x > PAD_STICK_PRESSED) m |= S3K_PAD_RIGHT;
    if (padmap_pressed(l, raw, PE_START)) m |= S3K_PAD_START;
    if (padmap_pressed(l, raw, PE_B)) m |= S3K_PAD_B;
    if (pad->xinput && !pad->sega) {      /* DCRSDK's XInput mapping */
        if (padmap_pressed(l, raw, PE_X) || padmap_pressed(l, raw, PE_Y)) m |= S3K_PAD_A;
        if (padmap_pressed(l, raw, PE_A)) m |= S3K_PAD_C;
        return m;
    }
    if (padmap_pressed(l, raw, PE_A)) m |= S3K_PAD_A;
    if (padmap_pressed(l, raw, PE_RIGHTTRIGGER)) m |= S3K_PAD_C;
    if (padmap_pressed(l, raw, PE_BACK)) m |= S3K_PAD_A | S3K_PAD_B | S3K_PAD_C;
    return m;
}

/* A file beside the program; 0 if the path is too long. */
static int beside_program(char *path, size_t size, const char *name)
{
    DWORD n = GetModuleFileNameA(NULL, path, (DWORD)size);
    char *slash = n && n < size ? strrchr(path, '\\') : NULL;
    if (!slash || (size_t)(slash + 1 - path) + strlen(name) >= size)
        return 0;
    strcpy(slash + 1, name);
    return 1;
}

void dcrsdk_pads_open(void *window, const unsigned legacy_buttons[4])
{
    static const unsigned defaults[4] = { 3, 2, 1, 8 };
    char db[MAX_PATH];
    make_dcrsdk_layout(legacy_buttons);
    ini_changed = memcmp(legacy_buttons, defaults, sizeof defaults) != 0;
    pads_init((HWND)window, beside_program(db, sizeof db, "gamecontrollerdb.txt") ? db : NULL, NULL);
}

void dcrsdk_pads_rescan(void)
{
    pads_rescan();
}

static unsigned super_button;            /* TONGARA-EXTRAS: pad 1's, as last read */

unsigned dcrsdk_pads_super_button(void)
{
    return super_button;
}

int dcrsdk_pads_read(uint8_t out[2])
{
    const pad_t *pads;
    int n = pads_read(&pads);
    out[0] = out[1] = 0;
    for (int i = 0; i < n && i < MOST_PADS; i++)
        out[i] = buttons_of(&pads[i]);
    super_button = n > 0 ? super_button_of(&pads[0]) : 0u;
    return 1;
}

#else
typedef int dcrsdk_pads_unused;
#endif
