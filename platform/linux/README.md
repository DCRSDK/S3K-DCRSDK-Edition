# Linux

Sonic 3 & Knuckles: DCRSDK Edition for Linux, running at 60 frames a second. The game is native code, not an emulator. It
comes without a ROM: each player supplies their own.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | 64-bit (x86_64) PCs with glibc 2.27 or later, which means Ubuntu 18.04 or newer. Also WSL on Windows |
| **Picture** | A window from 1x to 4x, or full screen |
| **Sound** | Live, from the game's own sound driver, at 44.1 kHz |
| **Players** | 2 |
| **You get** | `S3K_DCRSDK_Edition-x86_64.AppImage`, one file with SDL2 inside |

## Playing

1. Extract `S3K_DCRSDK_Edition-linux-x86_64.tar.gz`.
2. Put your ROM in the same folder as the AppImage.
3. Open the AppImage, or run it from a terminal in that folder:

```sh
./S3K_DCRSDK_Edition-x86_64.AppImage
```

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

The game looks in its data folder ([below](#saves-and-options)), then beside the AppImage, then in the current folder. You
can also name the ROM, or both ROMs, yourself:

```sh
./S3K_DCRSDK_Edition-x86_64.AppImage '/path/to/rom.md'
```

### Controls

| Mega Drive | Keyboard | Controller |
|---|---|---|
| D-pad | Arrow keys | D-pad or left stick |
| A | Z or A | A |
| B | X or S | B |
| C | C or D | Right trigger |
| A+B+C | | Back |
| Start | Return | Start |

| Key | Action |
|---|---|
| F4 | Window size |
| F5 | Screen type: TV, BORDER or PIXEL |
| F11 or Alt+Return | Full screen |
| Esc | Quit |

Player 2 uses a second controller. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

### Saves and options

These are kept in `~/.local/share/S3K-C/` (or `$XDG_DATA_HOME/S3K-C/`), so replacing the AppImage with a newer one keeps
them:

| File | What it holds |
|---|---|
| `s3k-save.bin` | Saved games |
| `s3k-options.ini` | Your options |

`s3k-save.bin` also works on the Windows, macOS, 3DS and Switch versions, and on a GameCube's SD card.

### What's in it

The whole DCRSDK Edition, with every option on the options screen, and the [Sonic Jam layouts](../../JAM_LAYOUTS.md) built in.

### If something goes wrong

- **Permission denied:** run `chmod +x S3K_DCRSDK_Edition-x86_64.AppImage`.
- **An error about FUSE or `fusermount`:** run
  `./S3K_DCRSDK_Edition-x86_64.AppImage --appimage-extract-and-run`.
- **"No supported ROM found":** check the ROM against the list above.
- **Sound cuts out:** set a longer cushion, in milliseconds, before starting it:
  `PULSE_LATENCY_MSEC=150 ./S3K_DCRSDK_Edition-x86_64.AppImage`. If sound trails instead, try `30`.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file from the data folder.
- **Anything else:** run it from a terminal and note what it prints.

### Windows (WSL)

The same commands work in a WSL shell. The window needs WSLg, which comes with Windows 11 and with current WSL on Windows
10. From PowerShell, in the AppImage's folder:

```powershell
wsl ./S3K_DCRSDK_Edition-x86_64.AppImage
```

There's also a [Windows version](../win32/README.md).

## Building

Any x86_64 Linux will do, including WSL.

### 1. Install the tools

On Debian or Ubuntu:

```sh
sudo apt install git python3 squashfs-tools
```

### 2. Get the source

```sh
git clone https://github.com/press-enter-studios/Sonic3K-C-DCRSDK-Edition.git
cd Sonic3K-C-DCRSDK-Edition
```

### 3. Build the AppImage

```sh
sh platform/linux/build_appimage.sh
```

The script can be run from any folder. It writes two files to `build/linux/`:

| File | Use |
|---|---|
| `S3K_DCRSDK_Edition-x86_64.AppImage` | The game |
| `S3K_DCRSDK_Edition-linux-x86_64.tar.gz` | The same file, to share. A `.zip` made on Windows loses the permission to run |

**Never put a ROM in what you share.**

The first build needs the internet. It downloads fixed versions of these, checks them against the hashes in the script,
and keeps them in `~/.cache/s3k-appimage` for later builds:

- zig 0.17.1, the C compiler
- SDL2 2.32.10, the library and its headers
- the AppImage runtime, release 20251108

zig builds for glibc 2.27 whatever the build machine has, so a build made on a new distribution still runs on older ones.
To change a version, change its address and hash together in the script.

### A quick build for your own PC

`build.sh` compiles with the system's compiler and SDL2, which is handy while working on the code:

```sh
sudo apt install build-essential libsdl2-dev
sh platform/linux/build.sh
./build/linux/s3k-sdl '/path/to/rom.md'
```

It puts the Sonic Jam layouts in `build/linux/jam/`, beside the game. Don't share this one: it needs SDL2 installed and a glibc about as new as the build machine's. Set `CC` or `SDL2_CONFIG`
to use another compiler or SDL2.

### Settings for testing

| Setting | What it does |
|---|---|
| `--sonic`, `--tails`, `--knuckles` | Starts as that character |
| `--level` | Goes straight into a level: Angel Island Act 1, or the one in `S3K_ZONE` |
| `S3K_ZONE=0100` | Which level `--level` starts: zone, then act, in hex. This one is Hydrocity Act 1 |
| `S3K_STRICT_OBJECTS=0` | Skips an object that has no translation, where the game would stop |

The first two rows are arguments, and the others are environment variables. For example, in a terminal:

```sh
S3K_ZONE=0100 ./build/linux/s3k-sdl --level --knuckles '/path/to/rom.md'
```

## How it works

- **Picture.** The game's screen is drawn in software, a whole frame at a time, and SDL2 scales it to the window. See
  [Video on PC](../../docs/video.md).
- **Sound.** The game's own sound driver runs live, reading the music from your ROM, and an exact YM2612 and PSG play it.

To keep to 60 frames a second:

- **Sound never holds up the game.** Small differences between the sound device's clock and the computer's are taken up by
  stretching or shrinking the sound by up to 1.6%. Sound that falls too far behind is dropped, so it doesn't trail behind
  the picture.
- **The sound cushion grows only where it's needed.** PulseAudio (and PipeWire) is first asked to hold 40 ms of sound. If
  it keeps running dry, which a busy PC or a virtual machine can cause, the game asks for 80 ms, then 140 ms. Each step
  takes about 15 seconds of trouble. More cushion means fewer cut-outs but later sound.
- **Drawing never holds up the game.** When a frame is late, its logic and sound still run but it isn't drawn. At least
  one frame in six is drawn.

### Where things are

| Path | What it is |
|---|---|
| `build_appimage.sh` | Builds the AppImage |
| `build.sh` | The quick build |
| `../sdl/s3k_sdl.c` | The frontend, shared with macOS: window, sound, controllers, saves, finding the ROM |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Tested

On 24 December 2026, the AppImage's game and SDL2 started with the system libraries of Ubuntu 20.04, 22.04 and 24.04, and
its sound was measured on a PulseAudio server. Earlier builds that day ran at full speed for a player on Ubuntu 24.04 and
in WSL, but with sound trailing or cutting out. The rebuilt sound still needs checking on those machines.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The YM2612 comes from Genesis Plus GX and MAME. Its licence is **non-commercial**: see
  [`src/ym2612_exact-LICENSE.txt`](../../src/ym2612_exact-LICENSE.txt).
- SDL2 is under the zlib licence. The AppImage carries its licence, and the others, in `usr/share/licenses/`.
