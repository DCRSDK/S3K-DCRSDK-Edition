/*
 * pads_win32.h - every controller on Windows, read the same way in every port: XInput,
 * DirectInput laid out with the controller database (padmap.h), and Switch Pro
 * Controllers (or the Retro-Bit Saturn pad posing as one) started and read from their
 * own reports.  Part of the shared controller folder (host/pads/README.md): nothing in it
 * is any one game's.
 *
 * A host calls pads_init() once its window is open, pads_rescan() on WM_DEVICECHANGE, and
 * pads_read() each frame, then turns each pad's elements into its game's buttons with
 * padmap_pressed() / padmap_value().  A game with rumble calls pads_rumble() as its motor
 * changes.  The pad check (padcheck_win32.c) is in the folder too.  Link with -ldinput8
 * -ldxguid -lhid.
 */
#ifndef PADS_WIN32_H
#define PADS_WIN32_H

#include <stddef.h>
#include <windows.h>
#include "padmap.h"

#define PADS_MAX 12

typedef struct {
    char name[128];                 /* as Windows names it; an XInput pad "XInput controller
                                       N" or "Sega pad (XInput) N" */
    char how[200];                  /* how it is read and laid out, for logs and the pad check */
    int xinput;                     /* read through XInput: raw in XInput's own order */
    int sega;                       /* its name says it is a Sega pad (SATURN, SEGA, MEGA
                                       DRIVE, MEGADRIVE, GENESIS): its buttons can be named as
                                       the pad marks them (C, Z, L, R) */
    pad_layout_t layout;            /* its layout: the database's, or XInput's fixed one */
    pad_raw_t raw;                  /* its state at the last pads_read() */
} pad_t;

/* once the window is open: the database (with the player's gamecontrollerdb.txt, if the
   path is given and the file is there, searched first), and the log of what each pad
   sends (log_path NULL: none) */
void pads_init(HWND window, const char *user_db_path, const char *log_path);

/* the pads looked for again at the next pads_read() (on WM_DEVICECHANGE) */
void pads_rescan(void);

/* every pad as it is now; *pads points at them, the count is returned */
int pads_read(const pad_t **pads);

/* the pads let go, and the log closed */
void pads_shutdown(void);

/* every pad rumbles at a strength, 0 (stop) to 100; a game without rumble never calls it */
void pads_rumble(int percent);

/* a Pro Controller's lighter rumble, the motor switched on and off: its on-off cycle and the
   least gap between reports, in frames (2 and 1 unless changed: the Retro-Bit pad's best) */
void pads_pro_pulse(int cycle, int gap);

/* XInput's buttons by the names the pad check gives them (0-13: A B X Y Back Start LB
   RB LS RS Up Down Left Right) */
const char *pads_xinput_button_name(int button);

/* The pad check: asks for each button of a controller in turn, records what is read for
 * it (the raw button, hat or axis) and, through game_text, the game's buttons that gives
 * (game_text may be NULL), and saves "Pad check - DATE TIME.txt" in the current folder.
 * It runs in the window until the window is closed (closed() returns 1); its screen is
 * pads_check_text(), which the host's paint draws while it is not NULL.  With test_rumble
 * (a game with rumble) it then tries four strengths and asks whether each was felt. */
void pads_check(HWND window, const char *program,
                void (*game_text)(const pad_t *pad, char *out, size_t size), int (*closed)(void),
                int test_rumble);
const char *pads_check_text(void);

#endif
