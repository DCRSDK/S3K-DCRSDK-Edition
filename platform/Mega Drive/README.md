# Sega Mega Drive / Genesis

Sonic 3 & Knuckles: DCRSDK Edition for the original hardware. This one is a ROM hack: 68000 code on top of
[skdisasm](https://github.com/sonicretro/skdisasm), Sonic Retro's disassembly, and not the C code that the other platforms
use. It comes as a patch: each player supplies their own ROM.

[All platforms](../../README.md#platforms)

| | |
|---|---|
| **Runs on** | A Mega Drive or Genesis with a flash cart, or an emulator |
| **Needs** | A cart or emulator that takes a 4 MB ROM and saves to SRAM |
| **Players** | 2 |
| **You get** | A `.bps` patch for your ROM |

**Please don't share the patched ROM.** It has Sega's game in it. Share the patch instead.

## Playing

1. Get [Floating IPS](https://github.com/Alcaro/Flips/releases) (Flips), or another BPS patcher.
2. Apply the `.bps` patch in this folder to your ROM.
3. Copy the result to your flash cart, or open it in an emulator.

Always patch the original ROM, not an earlier version of this hack.

### ROMs

The locked-on ROM, unmodified, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination: 4,194,304 bytes, CRC32 `63522553`

If you have the two 2 MB files, join them, Sonic & Knuckles first. On Windows, in a command prompt:

```bat
copy /b "Sonic & Knuckles.md" + "Sonic 3.md" "Sonic 3 & Knuckles.md"
```

On Linux and macOS:

```sh
cat "Sonic & Knuckles.md" "Sonic 3.md" > "Sonic 3 & Knuckles.md"
```

### Controls

The same as the original game's, on a 3-button or 6-button pad. Sonic's new moves are in the [main README](../../README.md#sonics-new-moves).

### Saves and options

Saved games and options are kept in the cartridge's SRAM. If they're gone after switching off, check that your cart is set
to save SRAM for this ROM.

At startup, choose the DCRSDK Edition, or the Original Edition for the game without the additions. To choose again, press
B on the title screen, or the console's reset button.

**PRESS START** shows on the title screen the first time. Start then opens the menu, with **OPTIONS** on it. In OPTIONS, a
line along the bottom explains each choice.

### What's in it

- **Moves:** the Drop Dash, the Super Peel Out, and the Insta-Shield, which can be turned off.
- **Tails:** he can carry Sonic without a second player, and turn Super and Hyper when he plays alone.
- **Sonic Origins' sprites** for Super and Hyper Sonic, the Eggrobos and the sand puffs, and a glow for the giant rings.
- **Longer openings** for Sonic, Tails and Knuckles, which can be skipped, and two with Sonic on his surfboard.
- **Big Arm** for Sonic, Tails and Knuckles, in Sonic 3's version or Sonic & Knuckles'.
- **Sonic Jam's** Normal and Easy layouts, and its shorter route through the game.
- **Five title screens:** Sonic 3 & Knuckles, Sonic 3, Sonic & Knuckles, Blue Sphere, and the Sonic 3 prototype 1103's,
  with its own SEGA screen.
- **Four sets of demos:** Sonic 3 & Knuckles', Sonic 3's, Sonic & Knuckles', and the prototype 1103's surfboard demo.
- **The soundtrack**, song by song: Sonic 3's, Sonic & Knuckles' or the prototypes'.
- **Sonic CD's moves:** its Spin Dash, Super Peel Out, sounds and camera, if you prefer them.
- **Sonic Origins' ending** for Launch Base, with the Death Egg falling onto Angel Island.
- **A level select** with every song and sound, the endings, the credits and a HALFWAY POINT.
- **DCRSDK's own lines in the staff roll**, as on the other versions, with the scrolling timed to each credits song.
- **27 bug fixes**, each of which can be put back.
- **The DARE splash screen**, with its sound, a **CREDITS** screen with its own song, and a screen for finishing the game
  with all 14 Emeralds.

### How it differs from the other versions

The others are the C version, for PCs and newer consoles. This one has everything that is in their version 1.0.1. Some things
are different because this is the real hardware:

- **Sound:** effects share the sound chip with the music and can cut into it, as in the original. There's no FM MIX or
  EXPANDED SOUND.
- **Speed:** it slows down when there's too much to do, as in the original. There are no SPEED, TITLE SCREEN TIMING or
  SPECIAL STAGE LOADING options.
- **Picture:** it's whatever your TV shows, so there's no SCREEN TYPE.

And two smaller things:

- A code for **MY CODES** is typed a digit at a time, not on a keyboard.
- With **LEVEL ORDER** on JAM EASY, an act 1 picked on the level select stays act 1 after losing a life. The other versions
  go on to act 2.

### If something goes wrong

- **The patcher says it's the wrong ROM:** check its size and CRC32 against the ones above.
- **It doesn't start:** check that the cart or emulator can run a 4 MB ROM with SRAM.

## Building

This folder holds only what is added to or changed in skdisasm, so it can't be built where it is. No ROM is needed:
skdisasm has the game's data in it.

### 1. Get skdisasm

```sh
git clone https://github.com/sonicretro/skdisasm.git S3KDCRSDKMD
cd S3KDCRSDKMD
git checkout 044fa46725c71187399e13f5ddb70e11d32dc024
```

**Use this exact version.** Later ones may have changed the files that this replaces.

On Windows, the assembler and Lua are included. On Linux and macOS the assembler is, and you need to install Lua: on
Debian or Ubuntu, `sudo apt install lua5.4`.

### 2. Copy these files over it

Copy everything **inside** this folder, not the folder itself, into the skdisasm folder.

| Item | |
|---|---|
| `DCRSDK/` | New |
| `buildDCRSDK.bat`, `buildDCRSDK.lua` | New |
| `sonic3k.asm`, `sonic3k.constants.asm`, `.gitignore`, `Lockon S3/LockOn Data.asm` | Replace skdisasm's |
| `README.md` (this file) | Skip it, to keep skdisasm's own |
| The `.bps` patch | Not used by the build |

If you aren't asked about replacing any files, they've gone in the wrong place.

### 3. Build the ROM

On Windows, run `buildDCRSDK.bat`. On Linux and macOS, in the skdisasm folder:

```sh
lua5.4 buildDCRSDK.lua
```

The ROM is `s3kdcrsdk.bin`, in the same folder. For this version it's 4,048,288 bytes, with CRC32 `1d007e4f`.

If it fails:

- The errors are in `sonic3k.log`, in that folder.
- Check that the commit is the one above, and that `DCRSDK/` is next to `sonic3k.asm`.
- Files that can't be found usually mean that only some were copied.

### 4. Make the patch

The patch holds only the differences between the original ROM and the built one, so make it again after every build you want
to share.

1. Build first, and check that `s3kdcrsdk.bin` has just been updated. An old one makes an old patch, with no warning.
2. Open Flips and choose **Create Patch**.
3. **Select ORIGINAL UNMODIFIED File to Use**: the original locked-on ROM.
4. **Select NEW MODIFIED File to Use**: `s3kdcrsdk.bin`. Flips doesn't list `.bin` files until the file type is changed to
   **All Files**.
5. Save it as a **BPS Patch File**, not IPS, with a new name.

Flips then warns that the input ROM is larger than the output ROM. That's expected, as the built ROM is under 4 MB. If
there's no warning, the two files may be the wrong way round.

To do the same from a command prompt:

```sh
flips --create --bps "original.md" "s3kdcrsdk.bin" "S3K DCRSDK Edition MD.bps"
```

To check it, apply it to the original ROM, play the result, and compare it with the build. On Windows, this should find no
differences:

```bat
fc /b "patched.md" "s3kdcrsdk.bin"
```

Then put the new `.bps` in this folder in place of the old one.

## Changing the code

- Everything new is inside `if DCRSDK_Edition` in the assembly. skdisasm's own `buildSK`, `buildS3` and `buildS3Complete`
  still make the original ROMs.
- Make changes in the skdisasm folder, then copy the changed files back here.
- Some files are generated from the C version, by the scripts in `DCRSDK/tools`, which need Python 3. The top of each says
  what it makes and how to run it. For example, in the skdisasm folder, this makes the title screen's words again:

```sh
python3 DCRSDK/tools/build_sk_title_md.py /path/to/S3K-DCRSDK-Edition
```

- About 142 KB of the ROM is free at its end, and more in the gaps between its banks: see `DCRSDK/README.md`.

### Where things are

| Path | What it is |
|---|---|
| `sonic3k.asm`, `sonic3k.constants.asm`, `Lockon S3/LockOn Data.asm` | skdisasm's files, with the DCRSDK Edition's changes |
| `DCRSDK/` | Everything new: code, art and music |
| `DCRSDK/tools/` | The scripts that make files from the C version |
| `buildDCRSDK.bat`, `buildDCRSDK.lua` | The build |
| `S3K DCRSDK Edition MD v1.0.1.bps` | The patch |

## Tested

Version 1.0 has been played on a real Mega Drive, from a Mega EverDrive X3. What is new since then has been compared with
the PC version in an emulator, Genesis Plus GX, but not played on the console yet. On 26 December 2026, skdisasm with
these files copied over it built exactly the ROM that the 1.0.1 patch makes, on Windows.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The disassembly is by Sonic Retro, Stealth and the community. Its terms don't allow commercial use.
