# Nintendo GameCube

Sonic 3 & Knuckles: DCRSDK Edition for the Nintendo GameCube, running at 60 frames a second. The game is native code, not
an emulator. It comes without a ROM: each player supplies their own, and the disc is made with it.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | [Dolphin](https://dolphin-emu.org/). It should also run on a GameCube: see [Known limits](#known-limits) |
| **Picture** | 480p where the cable allows, otherwise 240p |
| **Sound** | Live, from the game's own sound driver, at 32 kHz |
| **Players** | 2 |
| **You get** | `s3k-gc.iso`, a disc you build with your ROM on it, or `s3k-gc.dol`, the program alone, for an SD card |

**The disc has your ROM on it, so please don't share it.** What can be shared is `s3k-gc.dol`, the program alone, which
reads the ROM from an SD card.

## Playing

There are two ways to play: a **disc image** with your ROM built into it, or the **program alone** (`s3k-gc.dol`) with
your ROM beside it on an SD card. They play the same.

- **Dolphin:** [build the disc](#building) and open `s3k-gc.iso`. The picture is small at first: raise
  **Graphics > Enhancements > Internal Resolution**, or press Alt+Enter for full screen.
- **GameCube, from a disc image:** start `s3k-gc.iso` with Swiss or an optical drive emulator.
- **Wii or Wii U, with Nintendont:** put `s3k-gc.iso` in Nintendont's games folder and start it from there. See
  [Known limits](#known-limits).
- **GameCube, from an SD card:** see below.

### From an SD card

The program reads the ROM from the SD card instead of from a disc, so nothing has your ROM built into it. It's also the
way to share the game: `s3k-gc.dol` has no ROM in it.

1. Build the program with `make` (see [Building](#building)). It makes `build/s3k-gc.dol`.
2. On the SD card, make a folder called `s3k-c` at the top level, and put your ROM in it, under any file name.
3. For the [Sonic Jam layouts](../../JAM_LAYOUTS.md), put `normal.lay` and `easy.lay` in `s3k-c/jam/`. They can be left out.
4. Copy `s3k-gc.dol` anywhere Swiss can see it, such as the top of the same card.
5. Start `s3k-gc.dol` with Swiss.

The card can be in an SD Gecko in memory card slot A or B, or in an SD2SP2 in the serial port. If the ROM isn't in
`s3k-c`, the top level of the card is searched too. With a card in, saves, options and `s3k-unmapped.txt` are kept in
`s3k-c` as well.

The card layout:

```
SD card
├── s3k-gc.dol
└── s3k-c/
    ├── <your ROM>
    ├── jam/                 (optional)
    │   ├── normal.lay
    │   └── easy.lay
    ├── s3k-save.bin         (made by the game)
    └── s3k-options.ini      (made by the game)
```

A disc image also uses an SD card if one is in, for saves, and for the ROM if the disc has none it can use.

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

### Controls

| Mega Drive | GameCube |
|---|---|
| D-pad | D-pad or stick |
| A | B or Y |
| B | A |
| C | X |
| Start | Start |

| Buttons | Action |
|---|---|
| Z | Show or hide the speed readout |
| Y in a jump | Turn Super, and back, with SUPER BUTTON on |
| Z+Start | Save anything waiting, and quit |

Player 2 uses the second controller. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

### Saves and options

These are written in the background while you play:

| Where | What it holds |
|---|---|
| SD card, if there is one | `s3k-save.bin` and `s3k-options.ini`, in the `s3k-c` folder |
| Otherwise, a memory card | One file, `S3K-C DCRSDK`, of 1 block, with both in it |

Slot A is used first, then slot B. Dolphin has a memory card in slot A to begin with. On an SD card, `s3k-save.bin` also
works on the Windows, macOS, Linux, 3DS and Switch versions.

### What's in it

The whole DCRSDK Edition, with the [Sonic Jam layouts](../../JAM_LAYOUTS.md) if you put them on the disc. A few things
differ from the Windows version:

- Sound effects share the music's sound chip, as on a Mega Drive, to keep the speed up. There are no FM MIX or SPEED
  options, and **EXPANDED SOUND** changes nothing here.
- The Mega Drive's slowdown isn't reproduced, in either edition.
- There's no SCREEN TYPE option. The picture is 4:3.

### If something goes wrong

- **"No supported ROM found":** the disc was made without a ROM it can use, or, from an SD card, the ROM isn't in `s3k-c`.
  Check it against the list above, and build the disc again or move the ROM.
- **It stops at the start-up text:** the text says how far it got (`SD card: ...`, `Disc: reading header...`,
  `Disc: mounting...`). If the drive doesn't answer, the game gives up on the disc after a few seconds and looks on the SD
  card instead. Please report where it stopped, and try the [SD card](#from-an-sd-card) way meanwhile.
- **It runs slowly in Dolphin:** check that **Config > Advanced > Enable Write-Back Cache** and **Enable MMU** are off,
  and **Config > General > Enable Dual Core** is on.
- **An occasional hitch in Dolphin:** the GameCube's picture runs at 59.82 or 59.94 frames a second, and a 60 Hz monitor
  has to show one twice now and then. A variable refresh rate monitor, or a faster one, avoids it.
- **The TV won't show the picture:** build with `VIDEO=480i`.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file, which is only
  written if there's an SD card.

## Building

### 1. Install the tools

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with its GameCube packages. On Windows, choose them in the
installer, then use the **MSYS2** shell that it adds to the Start menu. To add them later, in that shell:

```sh
pacman -S --needed gamecube-dev python
```

On Linux and macOS the command is `sudo dkp-pacman -S --needed gamecube-dev`. The package brings devkitPPC, libogc, libfat and the GameCube tools.

Python 3 makes the disc. On Linux and macOS, use the system's own.

### 2. Get the source

```sh
git clone https://github.com/DCRSDK/S3K-DCRSDK-Edition.git
cd S3K-DCRSDK-Edition
```

### 3. Build the disc

Put your ROM in `platform/gamecube/`. Then, from the repository's folder:

```sh
cd platform/gamecube
mkdir -p jam
cp ../../build/jam/*.lay jam/
make disc
```

The disc is `build/s3k-gc.iso`, about 8 MB. The two lines before `make disc` add the Sonic Jam layouts, and can be left
out. The build says what it found, and stops if there's no ROM it can use. Git ignores your ROM and the disc.

To build only the program, for an SD card, run `make`. It makes `build/s3k-gc.dol`, which has no ROM in it.

Run `make clean` first after changing a build setting.

### Build settings

The defaults are the release's. These are for testing, or for a TV that needs them:

| Setting | What it does |
|---|---|
| `VIDEO=480i` | Uses 480i. Movement is less even than in 240p |
| `REGION=pal` | Marks the disc as PAL. The game still runs at 60 Hz |
| `PROF=0` | Leaves out the timings |
| `START_LEVEL=0x0000` | Goes straight into a level: zone, then act, in hex. `0x0000` is Angel Island Act 1 |
| `LENIENT=1` | Skips an object that has no translation, where the game would stop |
| `RENDER=oracle` | Draws with the reference renderer, `src/preview.c`: much slower |
| `PYTHON=py` | Uses Windows' own Python to make the disc |

## Changing the code

- The game is compiled straight from the main `src/`. A file in this folder's `src/` replaces the main one of the same
  name, for the GameCube only.
- `src/host_audio.c` is a copy of the 3DS's. When that changes, make the same change here.
- The processor is big-endian, like the Mega Drive's, and most of the other ports aren't. Read RAM and the ROM through
  `s3k_be16` and `s3k_be32`, so that the code works on both.
- Dolphin forgives a missing cache flush, and a GameCube doesn't. Keep `DCFlushRange` before the graphics chip, the sound
  or the memory card reads anything from memory.

### The speed readout

Times are in microseconds a frame, averaged over 60 frames. A frame has 16,667.

| On screen | What it is |
|---|---|
| `L`, `H`, `A`, `R`, `C`, `G` | Game, palette changes, sound, drawing, colours, and the graphics chip |
| `V` | Waiting for the screen: time to spare |
| `W` | All the work, which is everything but `V` |
| `M` | How many of the last 60 frames came late |
| `U` | How many times the sound has run dry |
| `D` | Of the last 60 frames, how many had the same sprites as the one before |
| `P` | On the title screen, frames where Tails' plane didn't move exactly one pixel |
| `S` | Frames that weren't shown for exactly one refresh |

While things are moving, `M`, `D`, `P` and `S` should stay at 0.

## How it works

- **Picture.** The game's screen is drawn in software, by the 3DS's renderer, then sent to the graphics chip as one
  texture.
- **Sound.** The game's own sound driver runs live, reading the music from your ROM. It keeps about four frames ahead, and
  drops or repeats a sample now and then to stay in step with the picture.
- **The disc.** The ROM is a file on it, never part of the program. It's read into memory once, at the start, and found by
  its size and checksum.

### Where things are

| Path | What it is |
|---|---|
| `s3k_gc.c` | The frontend: video, sound, controllers, saves, finding the ROM |
| `src/host_audio.c` | The GameCube's own copy of one of the game's files |
| `apploader/` | Starts the program from the disc. It's open source, with no Nintendo code |
| `tools/mkgcm.py` | Makes the disc |
| `../3ds/fast_render.c` | The renderer, shared with the 3DS |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Known limits

- **It hasn't been tested on a real GameCube or Wii yet.** If you try one, reports are welcome, with the speed readout's
  numbers.
- **Nintendont is untested since its fix.** Earlier discs stopped at "looking for ROMs" there
  ([issue #1](https://github.com/DCRSDK/S3K-DCRSDK-Edition/issues/1)). Starting through the GameCube's own menu (the
  IPL) works in Dolphin, with **Skip Main Menu** off, but hasn't been tried on a console. If either fails, start
  `s3k-gc.dol` from an SD card with Swiss.

## Tested

It has been played in Dolphin, where it runs at full speed, including saving to a memory card. The release build was made
on 24 December 2026.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.
