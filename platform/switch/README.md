# Nintendo Switch

Sonic 3 & Knuckles: DCRSDK Edition for the Nintendo Switch, running at 60 frames a second. The game is native code, not an
emulator. It comes without a ROM: each player supplies their own.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | A Switch that can run homebrew |
| **Picture** | 720p, with every pixel exactly 3x3, handheld or docked |
| **Sound** | Live, from the game's own sound driver, at 48 kHz |
| **Players** | 2 |
| **You get** | `s3k-switch.nro`, for the Homebrew Menu |

## Playing

1. On the SD card, make a folder called `s3k-c-dcrsdk` inside the `switch` folder.
2. Put `s3k-switch.nro` and your ROM in it, so that the card has:

   ```
   /switch/s3k-c-dcrsdk/s3k-switch.nro
   /switch/s3k-c-dcrsdk/your ROM.md
   ```

3. Open it from the Homebrew Menu.

**Open the Homebrew Menu by holding R while you start a game,** rather than from the Album. The Album gives homebrew less
memory and more restrictions.

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

### Controls

| Mega Drive | Switch |
|---|---|
| D-pad | D-pad or left stick |
| A | Y or X |
| B | B |
| C | A |
| Start | + |

| Buttons | Action |
|---|---|
| + and - | Quit |
| X in a jump | Turn Super, and back, with SUPER BUTTON on |

Player 1 is the handheld controls or controller 1, and player 2 is controller 2. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

### Saves and options

These are kept beside the ROM:

| File | What it holds |
|---|---|
| `s3k-save.bin` | Saved games |
| `s3k-options.ini` | Your options |

`s3k-save.bin` also works on the Windows, macOS, Linux and 3DS versions, and on a GameCube's SD card.

### What's in it

The whole DCRSDK Edition, with the same sound as on a PC and the [Sonic Jam layouts](../../JAM_LAYOUTS.md) built in. One
thing differs from the Windows version:

- There's no SCREEN TYPE option. Pixels are always square.

### If something goes wrong

- **It doesn't start, or closes at once:** open the Homebrew Menu by holding R while you start a game, as above.
- **"No supported ROM found":** check the ROM against the list above, and that it's in the same folder as the `.nro`.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file beside the ROM.

## Building

### 1. Install the tools

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with its Switch packages. On Windows, choose them in the
installer, then use the **MSYS2** shell that it adds to the Start menu. To add them later, in that shell:

```sh
pacman -S --needed switch-dev
```

On Linux and macOS the command is `sudo dkp-pacman -S --needed switch-dev`. The package brings devkitA64, libnx and the Switch tools.

### 2. Get the source

```sh
git clone https://github.com/DCRSDK/S3K-DCRSDK-Edition.git
cd S3K-DCRSDK-Edition
```

### 3. Build

```sh
cd platform/switch
make -j4
```

The game is `build/s3k-switch.nro`. **Never put a ROM in what you share.**

Run `make clean` first after changing a build setting.

### Build settings

The defaults are the release's. These are for testing:

| Setting | What it does |
|---|---|
| `START_LEVEL=0x0000` | Goes straight into a level: zone, then act, in hex. `0x0000` is Angel Island Act 1 |
| `LENIENT=1` | Skips an object that has no translation, where the game would stop |
| `PROFILE=1` | Sends timings to a PC. Start it with `nxlink -s build/s3k-switch.nro` |
| `RENDER=pc` | Draws with the reference renderer, `src/preview.c`: the same picture, about 10 times slower |
| `APP_TITLE`, `APP_AUTHOR`, `APP_VERSION` | What the Homebrew Menu shows |

## Changing the code

The game is compiled straight from the main `src/`. To replace one of its files for the Switch only, put a file of the
same name in a `src/` folder here.

After changing the renderer, compare it with the reference one. This needs only a C compiler on a PC, and your ROM:

```sh
cd platform/switch
mkdir -p build
gcc -O2 -w -I../../include -I. $(ls ../../src/*.c | grep -v /main.c) switch_render.c tools/compare.c -lm -o build/compare
./build/compare '/path/to/lock-on rom.md' 0000 900
```

The last two are the zone and act, in hex, and how many frames to check. In place of the zone and act, `boot` starts from
power-on, and `m34` goes to a special stage.

## How it works

- **Picture.** `switch_render.c` draws the game's screen in software, 3 to 14 times faster than the reference renderer.
  Each frame is scaled into a 1280x720 picture, and the console scales that when docked.
- **Sound.** The game's own sound driver runs live, reading the music from your ROM, and an exact YM2612 and PSG play it.
- **Saves.** The game writes its save a byte at a time, so the file is written once the game has left it alone for 30
  frames.

### Where things are

| Path | What it is |
|---|---|
| `s3k_switch.c` | The frontend: screen, sound, controllers, saves, finding the ROM |
| `switch_render.c` | The renderer |
| `tools/compare.c` | Compares the renderer with the reference one |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Known limits

- When docked, the picture is 720p scaled up by the console, not drawn at 1080p.
- There's no layout for a single Joy-Con held sideways.

## Tested

It has been played on an original (v1) Switch, where it runs at full speed. The renderer was compared with the reference
one on a PC, frame by frame, across 26 zones and acts, the menus and a special stage, with no differences. The release
build was made on 24 December 2026.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The YM2612 comes from Genesis Plus GX and MAME. Its licence is **non-commercial**: see
  [`src/ym2612_exact-LICENSE.txt`](../../src/ym2612_exact-LICENSE.txt).
