# macOS

Sonic 3 & Knuckles: DCRSDK Edition for the Mac, running at 60 frames a second. The game is native code, not an emulator.
It comes without a ROM: each player supplies their own.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | macOS 11 or later, on Apple silicon and Intel |
| **Picture** | A window from 1x to 4x, or full screen |
| **Sound** | Live, from the game's own sound driver, at 44.1 kHz |
| **Players** | 2 |
| **You get** | The source to build it from. There's no download yet |

This folder's frontend, `s3k_sdl.c`, is shared with Linux, which has [its own page](../linux/README.md).

## Testers wanted

This version builds, but nobody has played it on a Mac yet, so there's no ready-made app to download. If you have a Mac,
please [build it](#building) and [tell us how it goes](https://github.com/DCRSDK/S3K-DCRSDK-Edition/issues), good or bad. It helps to know:

- your Mac and its macOS version
- whether it starts, finds your ROM, and runs at full speed
- whether the sound, controllers, full screen and saving work

## Playing

The quick build runs from Terminal, as [Building](#building) shows. If you built the app instead:

1. Put `S3K-C.app` in your Applications folder, or anywhere you like.
2. Put your ROM in `~/Library/Application Support/S3K-C/`. In Finder, choose **Go > Go to Folder** and paste that in. If
   the folder isn't there, open the game once and it makes it.
3. Open `S3K-C.app`.

The app isn't signed by Apple. If macOS stops it the first time, as it does when it came from another computer, open **System Settings > Privacy & Security** and choose
**Open Anyway**, or run this in Terminal:

```sh
xattr -dr com.apple.quarantine /Applications/S3K-C.app
```

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files; or
- Sonic & Knuckles alone, which plays as Sonic & Knuckles.

Sonic 3 alone isn't enough, and ROM hacks and `.smd` files won't work.

The ROM can also go beside the app, but macOS may hide that folder from an app you have just downloaded. The folder in
step 2 always works.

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
| Cmd+F or F11 | Full screen |
| Cmd+Q or Esc | Quit |

On most Mac keyboards, hold **fn** for the F keys. Player 2 uses a second controller. With SUPER BUTTON on in the options, press Y in a jump to turn Super, and again to turn back; on the keyboard, jump with A or B's key and press C's. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

### Saves and options

These are kept in `~/Library/Application Support/S3K-C/`, so replacing the app with a newer one keeps them:

| File | What it holds |
|---|---|
| `s3k-save.bin` | Saved games |
| `s3k-options.ini` | Your options |

`s3k-save.bin` also works on the Windows, Linux, 3DS and Switch versions, and on a GameCube's SD card.

### What's in it

The whole DCRSDK Edition, with every option on the options screen, and the [Sonic Jam layouts](../../JAM_LAYOUTS.md) built in.

### If something goes wrong

- **macOS says the app is damaged or can't be opened:** see the note under [Playing](#playing).
- **"No supported ROM found":** check the ROM against the list above, and that it's in the folder in step 2.
- **"The translated game stopped":** please report it, with what you were doing and the `s3k-unmapped.txt` file from the folder in step 2.

## Building

### 1. Install the tools

Install Apple's command line tools and, with [Homebrew](https://brew.sh/), SDL2:

```sh
xcode-select --install
brew install sdl2
```

### 2. Get the source

```sh
git clone https://github.com/DCRSDK/S3K-DCRSDK-Edition.git
cd S3K-DCRSDK-Edition
```

### 3. Build

For your own Mac:

```sh
mkdir -p build
(
  set --
  for source in src/*.c; do
    [ "$source" = src/main.c ] || set -- "$@" "$source"
  done
  clang -O2 -std=gnu11 -Iinclude $(sdl2-config --cflags) \
    "$@" platform/sdl/s3k_sdl.c -o build/s3k-sdl $(sdl2-config --libs) -lm
)
./build/s3k-sdl '/path/to/rom.md'
```

It reads the Sonic Jam layouts from `build/jam/`, which is in the repository. It needs SDL2 installed to run, so don't share this one.

### Building the app

`build_macos.sh` makes the app for sharing, with SDL2 inside, for both kinds of Mac. It also needs:

- Python 3 with [zig](https://pypi.org/project/ziglang/), which does the compiling: `python3 -m pip install ziglang`
- `SDL2.framework`, from the `.dmg` on [SDL's releases page](https://github.com/libsdl-org/SDL/releases). Choose a
  version 2 release, such as 2.32.10.

From the repository's folder:

```sh
export SDL2_FRAMEWORK=/path/to/SDL2.framework
export SDL2_HEADERS="$SDL2_FRAMEWORK/Headers"
LIPO=lipo sh platform/sdl/build_macos.sh
```

The app is `build/macos/S3K-C.app`. The script clears `build/macos/` each time it runs, and it doesn't sign the app. To
give it a signature of its own, without an Apple developer account:

```sh
codesign --force --deep --sign - build/macos/S3K-C.app
```

It works on Linux too, with `llvm-lipo` in place of `LIPO=lipo`. **Never put a ROM in what you share.**

### Settings for testing

| Setting | What it does |
|---|---|
| `--sonic`, `--tails`, `--knuckles` | Starts as that character |
| `--level` | Goes straight into a level: Angel Island Act 1, or the one in `S3K_ZONE` |
| `S3K_ZONE=0100` | Which level `--level` starts: zone, then act, in hex. This one is Hydrocity Act 1 |
| `S3K_STRICT_OBJECTS=0` | Skips an object that has no translation, where the game would stop |

The first two rows are arguments, and the others are environment variables. For example, in Terminal:

```sh
S3K_ZONE=0100 ./build/s3k-sdl --level --knuckles '/path/to/rom.md'
```

## How it works

- **Picture.** The game's screen is drawn in software, a whole frame at a time, and SDL2 scales it to the window. See
  [Video on PC](../../docs/video.md).
- **Sound.** The game's own sound driver runs live, reading the music from your ROM, and an exact YM2612 and PSG play it.
- **Keeping time.** Neither sound nor drawing can hold up the game. See
  [how it keeps to 60 frames a second](../linux/README.md#how-it-works).

### Where things are

| Path | What it is |
|---|---|
| `s3k_sdl.c` | The frontend, for macOS and Linux: window, sound, controllers, saves, finding the ROM |
| `build_macos.sh` | Builds the app |
| `../../src/`, `../../include/` | The game, shared with every platform except the Dreamcast and Mega Drive |

## Tested

On 24 December 2026, `build_macos.sh` built the app for both kinds of Mac, on Linux with zig 0.17.1 and SDL2 2.32.10.
**That build hasn't been played on a Mac yet**, so reports are welcome.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The YM2612 comes from Genesis Plus GX and MAME. Its licence is **non-commercial**: see
  [`src/ym2612_exact-LICENSE.txt`](../../src/ym2612_exact-LICENSE.txt).
- SDL2 is under the zlib licence.
