# The shared controller folder

Every controller, read the same way in every port (Pulseman+, Atomic Runner 35, Blue
Sphere 32Y, Drill Dozer Plus and any to come). Drop the whole folder into a project's
`host/` as `host/pads/`. Nothing in it belongs to any one game, so it is never edited for
one: a fix made here is copied whole to every port.

| File | What it does | Platforms |
|---|---|---|
| `padmap.h`, `padmap.c` | each pad looked up in the controller database by its USB IDs (and by its name, for pads that share IDs), and which standard elements are pressed: `padmap_pressed()`, `padmap_value()` | all |
| `padmap_db.c` | the built-in database, each platform's lines only (made by `tools/gen_padmap_db.py` from SDL_GameControllerDB, zlib licence) | all |
| `pads_win32.h`, `pads_win32.c` | every pad on Windows: XInput, DirectInput, and Switch Pro Controllers started and read from their own reports; Sega pads told apart by name | Windows |

## What a port writes itself

Only its own buttons: which standard element is which of its game's buttons. For a Mega
Drive game that is A = `PE_A`, B = `PE_B`, C = `PE_RIGHTTRIGGER` (a Sega pad's C in the
database), Start = `PE_START`, and the d-pad and left stick for the directions; for the
GBA, A and B, `PE_LEFTSHOULDER` and `PE_RIGHTSHOULDER` for L and R. Pulseman+'s is
`host/pm_pad_buttons.c` (72 lines, with the CONTROLS page's remapping); a port can start
from it.

## Windows: the few lines in the host

```c
#include "pads_win32.h"

/* once the window is open (the program's folder the current one) */
pads_init(wnd, "gamecontrollerdb.txt", log ? "controller_log.txt" : NULL);

/* in the window procedure */
case WM_DEVICECHANGE: pads_rescan(); break;

/* each frame */
const pad_t *pads;
int n = pads_read(&pads);
for (int i = 0; i < n; i++)
    buttons |= my_game_buttons(&pads[i].layout, &pads[i].raw);   /* the port's own */

/* at the end */
pads_shutdown();
```

`pad_t` also has the pad's `name` (as Windows names it), `how` it is read, `xinput`, and
`sega` (its name says Sega: its buttons can be shown as the pad marks them, C, Z, L, R).

Build with `-Ihost/pads` and link with `-ldinput8 -ldxguid -lhid`.

## Linux and macOS

Only `padmap.c` and `padmap_db.c`: each host reads its pads its own way (evdev, IOKit
HID) and looks them up with `padmap_guid()` and `padmap_lookup()`, as Pulseman+'s
host_x11.c and host_macos.c do.

## The Retro-Bit Saturn pad

Checked with Pulseman+'s pad check on the owner's pad, 16 December 2026: A, B and C are right in
all six modes.

| Mode | How | Windows sees | Read by |
|---|---|---|---|
| X-Input, on a cable | switched off and unplugged, hold Home + X, then plug it in | an XInput pad (Xbox 360's IDs) | XInput; its name says Sega |
| Switch, on a cable | switched off, plug it in with nothing held | Nintendo Switch Pro Controller | started and read from its own reports, then the database's line |
| D-Input, on a cable | hold B while plugging it in | Retro Bit Bluetooth Controller | the line in `padmap.c` matched by that name (C on b7) |
| A held, on a cable | hold A while plugging it in | STK-7024X | the database's own line |
| Bluetooth, Switch | switched off, hold Home + Y, let go of Home and keep holding Y, then pair it | Nintendo Switch Pro Controller | started (with subcommand 0x48 too) and read from its own reports |
| Bluetooth, other | pair it | GameSir T4 Pro | the database's own line |

D-Input's raw buttons: A b0, B b1, X b2, Y b3, L b4, R b5, Z b6, C b7, Select b8,
Start b9. `padmap.c` also puts C right on the Mayflash Saturn adapter, the Mega Drive
controller and the Retrolink Saturn pad, whose database lines name C the right shoulder.
