# Windows

Sonic 3 & Knuckles: DCRSDK Edition for Windows, running at 60 frames a second. The game is native code, not an
emulator. It comes without a ROM: each player supplies their own.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | 64-bit Windows 10 or later |
| **Picture** | A window from 1x to 4x, or full screen |
| **Sound** | Live, from the game's own sound driver, at 44.1 kHz |
| **Players** | 2 |
| **You get** | A portable `.zip` with `s3k-win32.exe` in it, and nothing to install |

## Playing

1. Extract the `.zip` to a folder of its own. Don't play it from inside the `.zip`, or it can't save.
2. Put your ROM in that folder, beside `s3k-win32.exe`.
3. Open `s3k-win32.exe`.

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

You can also name the ROM, or both ROMs, when you start it from a command prompt:

```bat
s3k-win32.exe "C:\path\to\rom.md"
```

### Controls

| Mega Drive | Keyboard | Xbox controller | Sega-style controller |
|---|---|---|---|
| D-pad | Arrow keys | D-pad or left stick | D-pad or left stick |
| A | Z or A | X or Y | A |
| B | X or S | B | B |
| C | C or D | A | C, or right trigger |
| A+B+C | | | Back |
| Start | Enter | Start | Start |

| Key | Action |
|---|---|
| F4 | Window size |
| F5 | Screen type: TV, BORDER or PIXEL |
| Alt+Enter | Full screen |
| Esc | Quit |

Player 2 uses the second controller. Controllers can be plugged in at any time, and are only read while the game's
window is in front. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

**Other controllers.** Most are recognised from the community controller database and use the Sega-style column. One that
isn't known uses buttons 3, 2, 1 and 8 for A, B, C and Start. To change those, edit `gamepad.ini` beside the program and
start the game again. A newer `gamecontrollerdb.txt` in the same folder is read as well.

### Saves and options

These are kept beside the program:

| File | What it holds |
|---|---|
| `s3k-save.bin` | Saved games |
| `s3k-options.ini` | Your options |

To move to a newer version, replace `s3k-win32.exe` and leave the rest. `s3k-save.bin` also works on the macOS, Linux,
3DS and Switch versions, and on a GameCube's SD card.

### What's in it

The whole DCRSDK Edition, with every option on the options screen. **LEVEL LAYOUTS** needs the `jam` folder, with
`normal.lay` and `easy.lay` in it, beside the program. Without it, the original layouts are used. See
[the Sonic Jam layouts](../../JAM_LAYOUTS.md).

### If something goes wrong

- **"No supported ROM found":** check the ROM against the list above, and that it isn't still inside a `.zip`.
- **Saves or options are missing:** they are read from the folder the game is started in. If you use a shortcut, its
  **Start in** box has to be the program's folder.
- **A controller does nothing:** click the game's window first. If the buttons are in the wrong places, see
  *Other controllers* above.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file beside the program.

## Building

### 1. Install the tools

Install [MSYS2](https://www.msys2.org/), open its **UCRT64** shell, and run:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

### 2. Get the source

```sh
git clone https://github.com/press-enter-studios/Sonic3K-C-DCRSDK-Edition.git
cd Sonic3K-C-DCRSDK-Edition
```

### 3. Build

In PowerShell, from the repository's folder:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
powershell -ExecutionPolicy Bypass -File tools\build_win32.ps1
```

The game is `build\s3k-win32.exe`. The script also puts `gamepad.ini` in `build\`, where the `jam` folder already is.

**To share a build,** send `s3k-win32.exe`, `gamepad.ini` and the `jam` folder. **Never include a ROM.**

### Build settings

| Setting | What it does |
|---|---|
| `-Compiler C:\path\to\gcc.exe` | Uses another MinGW GCC |
| `-ResourceCompiler C:\path\to\windres.exe` | Uses another `windres`, which adds the icon |
| `-OutputPath C:\path\to\game.exe` | Writes the program somewhere else |

### Building with CMake

CMake makes the same game. Install it too, with `pacman -S --needed mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make`
in the UCRT64 shell. Then, in PowerShell, with the path set as above:

```powershell
cmake -S . -B build/cmake -G "MinGW Makefiles"
cmake --build build/cmake --parallel
```

The game is `build\cmake\s3k-win32.exe`, with `gamepad.ini` and the `jam` folder beside it.

### Settings for testing

| Setting | What it does |
|---|---|
| `--sonic`, `--tails`, `--knuckles` | Starts as that character |
| `--level` | Goes straight into a level: Angel Island Act 1, or the one in `S3K_ZONE` |
| `S3K_ZONE=0100` | Which level `--level` starts: zone, then act, in hex. This one is Hydrocity Act 1 |
| `S3K_STRICT_OBJECTS=0` | Skips an object that has no translation, where the game would stop |

The first two rows are arguments, and the others are environment variables. For example, in PowerShell:

```powershell
$env:S3K_ZONE = "0100"
.\build\s3k-win32.exe --level --knuckles
```

## How it works

- **Picture.** The game's screen is drawn in software, a whole frame at a time, and scaled to the window with GDI. See
  [Video on PC](../../docs/video.md).
- **Sound.** The game's own sound driver runs live, reading the music from your ROM, and an exact YM2612 and PSG play it.
- **Controllers** are read by the shared folder [`host/pads`](../../host/pads/README.md).

### Where things are

| Path | What it is |
|---|---|
| `s3k_win32.c` | The frontend: window, sound, keyboard, saves, finding the ROM |
| `dcrsdk_pads.c` | Which controller buttons are the Mega Drive's |
| `gamepad.ini` | Buttons for controllers that aren't recognised |
| `dcrsdk.rc`, `dcrsdk.ico`, `resource.h` | The program's icon |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Tested

Windows is where the DCRSDK Edition is developed and played most. The release build was made with the script above on
24 December 2026.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The YM2612 comes from Genesis Plus GX and MAME. Its licence is **non-commercial**: see
  [`src/ym2612_exact-LICENSE.txt`](../../src/ym2612_exact-LICENSE.txt).
- The controller database is under the zlib licence: see `third_party/gamecontrollerdb/LICENSE`.
