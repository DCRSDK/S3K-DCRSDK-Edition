# Sonic 3 & Knuckles: DCRSDK Edition

**Sonic 3 & Knuckles as native code, for eight platforms, with new moves, restored content and a lot of options.**

This is a C translation of the original game, made from Sonic Retro's disassembly. It isn't an emulator, and it runs at 60
frames a second on everything from a PC to a Dreamcast. You can play it as Sega made it, or as the DCRSDK Edition, with
everything below. The Mega Drive version brings the same edition back to the original hardware, as a ROM hack.

**It comes without a ROM. You need your own copy of the game.**

## AI Disclosure

This project was made with the help of AI. The original game was translated to C from Sonic Retro's disassembly, and brought
to each platform, using Claude (mostly Opus 5.5, with some Opus 5.6 towards the end) and a little Sol 6.2. Tongara's
additions, which include the options screen, the longer openings, the bug fixes, the sound work, the console timing and
several other extras, were made with the help of Claude Code (using Opus 5.5 and Opus 5.6). The options screen is based on
Tongara's own code from earlier projects.

The console timing was checked on the PC version, against the original game running in Genesis Plus GX, a Mega Drive
emulator. The Dreamcast version has the same timing, carried over from the PC version. The game has also been played by
people throughout, on PC and on real consoles. The table below says how each platform has been tested.

If this use of AI is in conflict with your personal beliefs or values, please leave this page now. Thanks.

## Platforms

Each page has everything for that platform: how to play, the controls, and how to build it.

| Platform | What you run | How it's been tested |
|---|---|---|
| **[Windows](platform/win32/README.md)** | `.exe` | The main version, played throughout |
| **[macOS](platform/sdl/README.md)** | `.app`, for Apple silicon and Intel | Builds, but not played on a Mac yet: [testers wanted](platform/sdl/README.md#testers-wanted) |
| **[Linux](platform/linux/README.md)** | AppImage | Played on Ubuntu and WSL |
| **[Sega Dreamcast](platform/dreamcast/README.md)** | A disc made with your ROM | Played on a real console |
| **[Sega Mega Drive / Genesis](platform/Mega%20Drive/README.md)** | A patch for your ROM | Played on a real console |
| **[Nintendo 3DS](platform/3ds/README.md)** | `.3dsx`, in stereoscopic 3D | Played on a New 3DS |
| **[Nintendo Switch](platform/switch/README.md)** | `.nro` | Played on a v1 Switch |
| **[Nintendo GameCube](platform/gamecube/README.md)** | A disc made with your ROM | Played in Dolphin, not on a console yet |

## Download

These are ready to play, on the **[releases page](https://github.com/DCRSDK/S3K-DCRSDK-Edition/releases)**. None of them includes a ROM.

| Platform | Download |
|---|---|
| Windows | A portable `.zip`: extract it and play, with nothing to install |
| Linux | A `.tar.gz` with the AppImage in it |
| Nintendo 3DS | `s3k-3ds.3dsx`: put it in `/3ds/s3k-c-dcrsdk/` on the SD card, with your ROM beside it |
| Nintendo Switch | `s3k-switch.nro`: put it in `/switch/s3k-c-dcrsdk/` on the SD card, with your ROM beside it |
| Sega Mega Drive / Genesis | A `.bps` patch for your ROM |

The Dreamcast and GameCube discs have your ROM on them, so they can't be shared and you make your own:

<!-- Replace AUTOBUILDER_LINK_HERE with the real address (also in platform/dreamcast/README.md) -->
- **Dreamcast:** use the **[online disc builder](https://colab.research.google.com/drive/1g0d2M3d1r5fLLA4CSCnpzs5f-lfobivL?usp=sharing)**. It runs in your browser, with nothing to install.
- **GameCube:** [build the disc](platform/gamecube/README.md#building) on your PC.

There's no macOS download yet, as nobody has tested it on a Mac. You can
[build it yourself](platform/sdl/README.md#building), and we'd like to hear how it goes.

## Getting started

1. [Download](#download) the game for your platform, or build it.
2. Put your ROM where its page says. On most platforms that's the same folder as the game.
3. Start it, and choose the **DCRSDK Edition** or the **Original Edition**.

### ROMs

Unmodified USA/World dumps, under any file name:

| ROM | Size | CRC32 |
|---|---|---|
| Sonic 3 & Knuckles, the lock-on combination | 4 MB | `63522553` |
| *or* Sonic & Knuckles | 2 MB | `0658F691` |
| *with* Sonic 3 | 2 MB | `9BC192CE` |

On most platforms Sonic & Knuckles also works alone, and plays as Sonic & Knuckles. The Dreamcast needs Sonic 3 too, and
the Mega Drive patch needs the 4 MB ROM. ROM hacks and `.smd` files won't work.

## What's new

### In v1.0.1

- **Super Sonic's sprites** now have three choices, in **SUPER SONIC SPRITES**: the original's (HARDWARE), the original's
  with the mistakes fixed (FIXED), and Sonic Origins' (ORIGINS). The Origins ones no longer shake or lose their edges.
- **Sonic CD's Spin Dash** now stays on the ground and spins properly as it charges, and works for Tails too. Set
  **SPIN DASH** to SONIC CD.
- **Sonic CD's camera**, which moves ahead at top speed to show what's coming. Set **CAMERA** to SONIC CD.
- **Speed shoes** keep their speed when you come out of the water, which they lost in the original game. For the original
  way, set **SPEED SHOES IN WATER** to HARDWARE.
- **The level select** is spaced out better. With **LAUNCH BASE ENDING** set to ORIGINS, it also has a HALFWAY POINT, which
  plays the Death Egg falling onto Angel Island and then starts Mushroom Hill.
- **The Super Peel Out's** pictures stay steady.
- **The ROM from Steam's** SEGA Mega Drive and Genesis Classics now works.
- **Knuckles has his own ending** on the level select's ENDING, and his own scene on CREDITS, with the song starting
  straight away.
- **With all 14 Emeralds**, the level select's ENDING and CREDITS now finish with the CONGRATULATIONS screen, as finishing
  the game does.
- **Tails can carry you out of water** with TAILS ASSIST on.
- **Two more bug fixes** you can switch off: Lava Reef's falling rocks, which could leave Tails inside the wall, and the
  pillar in Sandopolis that could stop you dead on the wall in front of it.
- **Launch Base act 1** no longer plays the jingle meant for the end of act 2.
- **Changing an option** makes a click, the same one on every version.
- **LEVEL LAYOUTS and LEVEL ORDER** have shorter, clearer help in OPTIONS.
- **The Death Egg falling on Angel Island** has Sonic Origins' own sounds, on the way down and as it lands.
- **The prototype's title screen** has its menu as soon as Sonic is there, as the Sonic 3 & Knuckles title does, and its
  demo now plays all the way through, as the prototype's does.
- **CREDITS on the first menu** starts its song straight away, with the warp sound playing on over it.
- **At the Mega Drive's speed** (the Original Edition, or **SPEED** set to HARDWARE), a song now fades for as long as it does
  on the console before the next one starts, and on the Dreamcast the data select's warp sound plays once.
- **Knuckles' story at the Mega Drive's speed** starts cleanly: nothing left over from the data select, or of the level,
  shows before his opening, and the opening no longer pauses as he jumps and glides.

On the **Dreamcast**:

- **A level's music** could sometimes fail to start. It now always looks for the song again.
- **The big ring's sound** no longer stutters as the screen goes white, and sounds carry on from one level to the next.
- **Sound effects** play after you go from the Original Edition to the DCRSDK Edition.
- **The speed shoes' music** stays fast when you're hit.

The **Mega Drive version** now has everything the others have, where the console can do it. New there are all the changes
above that suit it, and:

- **Sonic CD's** Spin Dash, Super Peel Out, dash sounds and camera.
- **Sonic Origins' Launch Base ending**, with the Death Egg falling onto Angel Island.
- **The level select's** extra lines: ENDING, CREDITS, and every song and sound.
- **TIME OVER, IDLE ANIMATIONS, DEMO END SOUND** and **PRESS B TO EXIT** in OPTIONS.
- **OPTIONS looks like the other versions'**, with the same pages and spacing, and the help text scrolling along a shaded band
  at the bottom. Pages turn cleanly, all at once. Settings from v1.0 carry over.
- **The DARE splash screen** with its sound, the **CREDITS** screen with its song, and the CONGRATULATIONS screen.
- **The staff roll** has DCRSDK's own lines, and keeps time with the song you choose.
- **The Original Edition** runs at the original's speed.
- **The first menu** keeps its colours after a reset in the emerald room or an ending, and the title comes up sooner after it.
- **On a real console**, the title screens have no stray dots, the shaded band in OPTIONS is steady from edge to edge, and
  the splash screen's sound is louder and clearer.

### In v1.0

- **More moves for Sonic:** the Drop Dash and the Super Peel Out, alongside the Insta-Shield and Spin Dash.
- **Sonic CD's moves:** its own Spin Dash and Super Peel Out, and their sounds, if you prefer them.
- **More for Tails:** Super and Hyper Tails when he plays alone, and Tails can carry Sonic without a second player.
- **Sonic Origins' sprites** for Super and Hyper Sonic, the Eggrobos and more.
- **Longer openings** for Sonic, Tails and Knuckles, which can be skipped, including two with Sonic on his surfboard.
- **Big Arm** at the end of Launch Base for Sonic and Tails as well as Knuckles, in Sonic 3's version or Sonic & Knuckles'.
- **Sonic Origins' Launch Base ending:** Robotnik flies up to the Death Egg, and it comes down on Angel Island.
- **Sonic Jam's Normal and Easy modes:** its layouts, and its shorter route through the game.
- **No Time Over:** the 10 minute limit can be turned off.
- **Five title screens:** Sonic 3 & Knuckles, Sonic 3, Sonic & Knuckles, Blue Sphere, and the Sonic 3 prototype's.
- **Four sets of demos:** each game's own, and the prototype's, with Sonic arriving on his surfboard.
- **A choice of soundtrack:** Sonic 3's, Sonic & Knuckles' or the prototypes', song by song. That includes the prototype's
  own music for Carnival Night, IceCap and Launch Base, later heard in the PC Collection.
- **Unused content brought back:** Sonic falls asleep if you leave him alone, and the sealed rooms in Lava Reef and Death Egg
  are open. The giant rings can also glow with a colour cycle the game never used.
- **Bug fixes:** 25 of the original game's own bugs, each of which can be put back. The Super theme no longer plays on after
  Super runs out in a boss fight, and Egg Robo never shows up with Robotnik's head.
- **Full speed or the Mega Drive's:** play without slowdown, or with it just as the console has it.
- **Clearer sound:** effects no longer cut into the music, on platforms with the power for it.
- **And there's possibly more to unlock too,** if you work hard enough.

Everything is set in **OPTIONS**, on the title screen, and a line along the bottom explains each choice. Some options depend
on the platform, and each platform's page says what differs.

### Sonic's new moves

| Move | How |
|---|---|
| **Drop Dash** | In a jump, let go, then press jump again and hold it until you land. Sonic dashes off |
| **Super Peel Out** | Standing still, hold Up and press jump. Keep holding Up to rev up, then let go to run |
| **Insta-Shield** | In a jump, with no shield, press jump again |

### Tails carrying Sonic

Turn on **TAILS ASSIST** in OPTIONS. With Tails nearby, hold Up and press jump in the air. He flies over and picks Sonic up,
and Left and Right steer.

### The Original Edition

This is the game as it was, without the additions. To change edition, press B on the title screen to go back to the first
menu.

## Building

Every platform's page has its own build instructions. Get the source first:

```sh
git clone https://github.com/DCRSDK/S3K-DCRSDK-Edition.git
cd S3K-DCRSDK-Edition
```

| Platform | Tools | Command |
|---|---|---|
| [Windows](platform/win32/README.md#building) | MSYS2 with MinGW GCC | `tools\build_win32.ps1` |
| [macOS](platform/sdl/README.md#building) | Xcode's command line tools, SDL2 | `sh platform/sdl/build_macos.sh` |
| [Linux](platform/linux/README.md#building) | Python 3, squashfs-tools | `sh platform/linux/build_appimage.sh` |
| [Dreamcast](platform/dreamcast/README.md#building) | KallistiOS | `make cdi`, after making the music |
| [Mega Drive](platform/Mega%20Drive/README.md#building) | skdisasm, Lua | `lua buildDCRSDK.lua`, in skdisasm |
| [3DS](platform/3ds/README.md#building) | devkitPro, `3ds-dev` | `make` |
| [Switch](platform/switch/README.md#building) | devkitPro, `switch-dev` | `make` |
| [GameCube](platform/gamecube/README.md#building) | devkitPro, `gamecube-dev` | `make disc` |

### The inspector

This is a command-line tool for developers, which checks a ROM and draws parts of the game to files:

```sh
cmake -S . -B build/cmake
cmake --build build/cmake --target s3k-inspect
```

On Windows, add `-G "MinGW Makefiles"` to the first line, or run `tools\build.ps1` instead. Without `--target s3k-inspect`,
CMake builds the Windows game as well.

### Checks

These run on Windows, and need your own 4 MB ROM:

```powershell
.\tools\test_setpiece_fixes.ps1 -RomPath 'C:\path\to\rom.md'
.\tools\test_expanded_audio.ps1 -RomPath 'C:\path\to\rom.md'
```

## How it's made

The game's code is plain C, with the disassembly's names kept as comments beside it. It knows nothing about the machine
that it's on. Each platform adds a frontend, which shows the picture, plays the sound, reads the controllers, stores the
saves and finds the ROM. Porting it to something new means writing one of those.

| Path | What it is |
|---|---|
| `src/`, `include/` | The game, shared by Windows, macOS, Linux, 3DS, Switch and GameCube |
| `platform/` | The frontends, one folder for each. `platform/sdl` is macOS and Linux |
| `host/pads/` | Controller support for PCs |
| `assets/` | Artwork and music added by this edition |
| `tools/`, `tests/` | Build scripts, asset tools and checks |
| `docs/` | Development notes |
| `third_party/` | Other people's work, with its licences |

The Dreamcast has its own copy of the game, tuned for the console, and the Mega Drive version is 68000 assembly. A change to
`src/` reaches neither until it's made there too.

## Reporting a problem

[Open an issue](https://github.com/DCRSDK/S3K-DCRSDK-Edition/issues) with your platform, the edition and character, the zone and act, and what happened. If the
game stopped with a message, include it, and the `s3k-unmapped.txt` file if there is one. **Please don't attach a ROM.**

## Credits and licences

The DCRSDK Edition is by **DCRSDK** and **Tongara** (Peter O'Hanlon).

It's built on the [Sonic 3 & Knuckles disassembly](https://github.com/sonicretro/skdisasm) by Sonic Retro, Stealth and the
community. Sprite sheets are by Dolphman (Super Sonic, Eggrobo), Louplayer (Sonic) and iCloudius (surfboard). The sound chip
comes from Genesis Plus GX, by Charles MacDonald and Eke-Eke, and MAME.

[NOTICE.md](NOTICE.md) has the full credits and terms. **No part of this may be used commercially.** Keep the credits with
the work if you pass it on, and never share a ROM, or a disc or patched ROM made from one.

This is a fan project. It isn't connected with or endorsed by Sega. Sonic the Hedgehog and its characters belong to Sega.
