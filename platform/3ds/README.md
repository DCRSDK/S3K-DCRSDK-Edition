# Nintendo 3DS

Sonic 3 & Knuckles: DCRSDK Edition for the Nintendo 3DS, running at 60 frames a second, in stereoscopic 3D. The game is
native code, not an emulator. It comes without a ROM: each player supplies their own.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | A 3DS or 2DS that can run homebrew. A **New** model is recommended: see [Known limits](#known-limits) |
| **Picture** | The top screen, pixel for pixel, with 3D depth |
| **Sound** | Live, from the game's own sound driver, at 32.7 kHz |
| **Players** | 1 |
| **You get** | `s3k-3ds.3dsx`, for the Homebrew Launcher |

## Playing

1. On the SD card, make a folder called `s3k-c-dcrsdk` inside the `3ds` folder.
2. Put `s3k-3ds.3dsx` and your ROM in it, so that the card has:

   ```
   /3ds/s3k-c-dcrsdk/s3k-3ds.3dsx
   /3ds/s3k-c-dcrsdk/your ROM.md
   ```

3. Open it from the Homebrew Launcher.

**For sound,** the console's DSP firmware has to be on the card, at `/3ds/dspfirm.cdc`. Most homebrew consoles have it
already. If yours doesn't, make it with the DSP1 homebrew app. Without it, the game is silent.

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

### Controls

| Mega Drive | 3DS |
|---|---|
| D-pad | D-pad or Circle Pad |
| A | Y or X |
| B | B |
| C | A |
| Start | Start |

| Buttons | Action |
|---|---|
| 3D slider | Depth, or none |
| Select | Bottom screen: your picture, or the speed readout |
| Start+Select | Quit |

Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

**The bottom screen** shows a speed readout. To have a picture there instead, put your own `bottom.png` or `bottom.jpg`,
of any size, beside the ROM.

### Saves and options

These are kept beside the ROM, and written in the background while you play:

| File | What it holds |
|---|---|
| `s3k-save.bin` | Saved games |
| `s3k-options.ini` | Your options |

`s3k-save.bin` also works on the Windows, macOS, Linux and Switch versions, and on a GameCube's SD card.

### What's in it

The whole DCRSDK Edition, with the [Sonic Jam layouts](../../JAM_LAYOUTS.md) built in, plus depth made for the 3DS:

- **Levels:** each band of the background sits as far back as its scrolling says it is, and the score and lives stand just
  in front of the screen.
- **Blue Sphere:** the floor runs from Sonic's feet back to the horizon, with the spheres and rings standing on it.

A few things differ from the Windows version:

- Sound effects share the music's sound chip, as on a Mega Drive, to keep the speed up. There are no FM MIX or SPEED
  options, and **EXPANDED SOUND** changes nothing here.
- The Mega Drive's slowdown isn't reproduced, in either edition.
- The picture shown at start-up is silent.
- There's no SCREEN TYPE option, and no second player.

### If something goes wrong

- **No sound:** see the note about `dspfirm.cdc` above.
- **"No supported ROM found":** check the ROM against the list above, and that it's in the same folder as the `.3dsx`.
- **"NO FRAME FOR ..." on the bottom screen:** the game has stopped drawing. Please report it, with a photo of the lines
  under it.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file beside the ROM.

## Building

### 1. Install the tools

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with its 3DS packages. On Windows, choose them in the
installer, then use the **MSYS2** shell that it adds to the Start menu. To add them later, in that shell:

```sh
pacman -S --needed 3ds-dev
```

On Linux and macOS the command is `sudo dkp-pacman -S --needed 3ds-dev`. The package brings devkitARM, libctru and the 3DS tools.

### 2. Get the source

```sh
git clone https://github.com/press-enter-studios/Sonic3K-C-DCRSDK-Edition.git
cd Sonic3K-C-DCRSDK-Edition
```

### 3. Build

```sh
cd platform/3ds
make -j4
```

The game is `build/s3k-3ds.3dsx`. **Never put a ROM in what you share.**

Run `make clean` first after changing a build setting.

### Build settings

The defaults are the release's. These are for testing:

| Setting | What it does |
|---|---|
| `START_LEVEL=0x0000` | Goes straight into a level: zone, then act, in hex. `0x0000` is Angel Island Act 1 |
| `LENIENT=1` | Skips an object that has no translation, where the game would stop |
| `RENDER=oracle` | Draws with the reference renderer, `src/preview.c`: slow, and with no 3D |
| `AUDIO_THREAD=0` | Makes the sound on the main core |

## Changing the code

- The game is compiled straight from the main `src/`. A file in this folder's `src/` replaces the main one of the same
  name, for the 3DS only.
- Those copies have to be kept in step by hand: when the main `host_audio.c` or `dcrsdk_options_menu.c` changes, make the
  same change here.
- The depths are the `STEREO_` values at the top of `s3k_3ds.c`, in pixels for each eye with the slider all the way up.

### The speed readout

Times are in milliseconds a frame, averaged over 60 frames. A frame has 16.7.

| On screen | What it is |
|---|---|
| `fps`, `missed` | Frames a second, and how many of the last 60 came late |
| `work` | The main core's work: `lg` game, `rd` drawing, `bl` copying to the screen |
| `eyeR` | The right eye: time on core 1 (`c1`) and core 2 (`c2`), the row they share it at (`r`), and the main core's wait (`w`) |
| `audio` | The sound: its time, its core, and the main core's wait |
| `hblank`, `flush`, `idle` | Palette changes and depth, sending the picture, and time to spare |

If `idle` is near 0 and frames are missed, the main core has too much to do.

## How it works

The work is shared between the cores. On a New 3DS:

| Core | Work | Time a frame |
|---|---|---|
| 0 | The game, and the left eye | 7 to 9 ms |
| 1 | The top of the right eye | 6 to 8.5 ms, for the whole eye |
| 2 | The sound, then the rest of the right eye | About 6.5 ms, for the sound |

- **Picture.** The renderer began as the Dreamcast's software one, reworked for the 3DS. It writes the screen in aligned
  32-byte bursts, as the processor is slow at single writes.
- **3D.** The whole picture is drawn once for each eye, with its own shift for every line of each layer and for each
  sprite. The renderer is compiled three times, so the cores never share its buffers. The row where cores 1 and 2 split
  the right eye moves towards whichever finished first. With the slider down, only one eye is drawn.
- **Saves.** The game writes its save a byte at a time, so the file is written once the game has left it alone for 30
  frames, on a thread of its own.

### Where things are

| Path | What it is |
|---|---|
| `s3k_3ds.c` | The frontend: screens, 3D, sound, buttons, saves, finding the ROM |
| `fast_render.c`, `wide_render.c` | The renderers. The GameCube uses `fast_render.c` too |
| `src/` | The 3DS's own copies of three of the game's files |
| `stb_image.h` | Reads the bottom screen's picture |
| `tools/headless_check.c` | Runs the game and the renderer on a PC, with no console |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Known limits

- **The original 3DS and 2DS haven't been tested.** They have a slower processor and no third core, so the sound and the
  right eye have to share one. If it slows down, turn the 3D slider down first.
- There's no `.cia`, so it needs the Homebrew Launcher.

## Tested

It has been played on a New 3DS, where it runs at full speed with the 3D on. It also did with the New 3DS's faster
processor speed turned off. The renderer was compared with the reference one on a PC, frame by frame, with no
differences. The release build was made on 24 December 2026.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The bottom screen's picture is read by [stb_image](https://github.com/nothings/stb), by Sean Barrett and contributors, which is in the public domain.
