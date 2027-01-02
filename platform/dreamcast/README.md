# Sega Dreamcast

Sonic 3 & Knuckles: DCRSDK Edition for the Dreamcast, running at 60 frames a second. The game is native
code, not an emulator. It comes with no game data: each player supplies their own ROM, and the disc is
made from it.

## Make your disc

**The easy way is the autobuilder.** It runs in your browser, on Google Colab, with nothing to install:

<!-- Replace AUTOBUILDER_LINK_HERE with the real address -->
### [Open the Dreamcast disc builder](https://colab.research.google.com/drive/1g0d2M3d1r5fLLA4CSCnpzs5f-lfobivL?usp=sharing)

Choose **Runtime > Run all**, give it your ROM, and leave the tab open. It takes about an hour, most
of it recording the music from your ROM. The disc image (a `.cdi`, about 295 MB) downloads at the end.

To build it yourself, see [Building](#building).

**The disc has your ROM on it, so please don't share it.**

### ROMs

Unmodified USA/World dumps, under any file name:

- Sonic 3 & Knuckles, the 4 MB lock-on combination; or
- Sonic & Knuckles and Sonic 3, as two 2 MB files.

ROM hacks and `.smd` files won't work.

## Playing

Burn the `.cdi` to a CD-R, or copy it to the SD card of a GDEMU or similar. It also runs in Flycast.

### Controls

| Mega Drive | Dreamcast |
|---|---|
| D-pad | D-pad or analogue stick |
| A | A |
| B | B |
| C | X |
| Start | Start |

| Buttons | Action |
|---|---|
| A+B+X+Y+Start | Reset (Ctrl+Alt+Delete on a keyboard) |
| Y | Show or hide the speed readout. With SUPER BUTTON on, Y in a jump turns you Super, and back |

A reset takes you back one stage at a time: from a game to the SEGA screen, from a title screen to the first
menu, and from the first menu out to the Dreamcast's own menu (or to dcload, if you started it from there). If a
save is being written, it waits for that to finish. Opening the lid also goes to the Dreamcast's menu.

Player 2 uses the second controller.

### Saves and options

These go on a memory card (VMU), written in the background while you play:

| File | What it holds | Size |
|---|---|---|
| `S3KC.SAV` | Saved games | 4 blocks |
| `S3KC.OPT` | Your options | up to 10 blocks |

The game looks in this order: controller A's first slot, controller B's first slot, then the second slot of
each. If it finds a save it can't read, it leaves it alone and turns saving off, so nothing is lost.

### What's in it

The whole DCRSDK Edition, with every option that makes sense on a Dreamcast. See
[the options in full](../../docs/README-TONGARA-EXTRAS.md). A few things differ from the PC version:

- The picture is always 4:3, with no screen type option.
- There's no FM MIX option. Sound effects always have a sound chip of their own, so they never cut into the
  music.
- The Original Edition slows down where a Mega Drive does. That's deliberate. The DCRSDK Edition runs
  at full speed, unless you set **SPEED** to HARDWARE.

### If something goes wrong

- **A plain dark blue screen:** the game found no ROM it can use. Check it against the list above.
- **It runs slowly, and some SOUNDTRACK choices are silent:** the disc was made without its music, so the game is
  making it live, which is a lot more work. See [the music](#2-make-the-music).
- **It isn't saving:** check that the memory card has free blocks. If there's an old `S3KC.SAV` on it that the
  game can't read, copy it somewhere safe and delete it from the card.

## Building

Any 64-bit Linux will do, including WSL on Windows.

### 1. Install the toolchain

| Tool | Version |
|---|---|
| sh-elf GCC | 15.2.0 |
| binutils | 2.45.1 |
| KallistiOS | commit `804b3195ebd1a06a27cc2b3a5eacf7a2429040a3` |
| Python | 3.10 or later |

**Use these exact versions.** The busiest code is placed at fixed addresses, and that only holds for this
compiler. Another version should still build and run, but it can be slower.

Install the build tools:

```sh
sudo apt install make gcc gawk python3
```

Then set up [KallistiOS](https://github.com/KallistiOS/KallistiOS) and its compiler, at the versions above, by its own
instructions. Load its settings in each new terminal:

```sh
source /opt/toolchains/dc/kos/environ.sh
```

### 2. Make the music

Put your ROM at `platform/dreamcast/disc/Sonic3K.md`. This step needs the 4 MB one. If you have the two
2 MB files, join them, Sonic & Knuckles first:

```sh
cat "Sonic & Knuckles.md" "Sonic 3.md" > platform/dreamcast/disc/Sonic3K.md
```

Then:

```sh
cd platform/dreamcast
python3 tools/make_music.py
```

It records every song from your ROM, in every version the SOUNDTRACK options offer, and checks each file. It
ends with `GOOD: all 120 music files match`. On two processors it takes about 20 minutes. If you stop it, run it
again and it carries on.

It works on Windows too, with MSYS2's GCC. There, tell it where KallistiOS is:
`python tools/make_music.py --kos PATH_TO_KALLISTIOS`

### 3. Build the disc

```sh
rm -rf obj-lto
make -j1 TARGET=s3k-dc.elf BOOTBIN=s3k-dc.bin CDI=s3k-dc.cdi cdi
```

The disc is `s3k-dc.cdi`. Check that:

- it prints `Disc verified: 120 audio files, every header and sample byte matches`
- there's no warning that the object lists are out of date
- `disc/` holds only `Sonic3K.md`, `music` and `jam`. An old `disc/sfx` folder is no longer used, so delete it.

The disc maker in `tools/` is a Windows program, which WSL can run. On other Linux systems, add
`MKDCDISC=mkdcdisc` to use your own.

### Running it from a PC, without a disc

With a broadband adapter, the game can run straight from your PC through dcload. You need:

- **A broadband adapter.** A serial cable is too slow for the music.
- **dcload-ip** running on the Dreamcast, and **dc-tool-ip** on the PC. Use the same version of both, 2.0 or later.
  2.0.3 is the one it was tested with.
- **The KallistiOS version listed above.** Older ones, including the one in DreamSDK, are missing something this build
  needs, so it won't compile. They can still build the disc.

Make the music first, as in step 2. Then:

```sh
make DCLOAD=1 TARGET=s3k-dc-dcload.elf
python3 tools/package_dcload.py s3k-dc-dcload.elf s3k-dc-dcload.zip
```

Unzip `s3k-dc-dcload.zip` somewhere, and run this from that folder, with the address dcload shows on the TV:

```sh
dc-tool-ip -f -t ADDRESS -m "$PWD" -x s3k-dc-dcload.elf
```

- **The zip has your ROM in it, so please don't share it.**
- Keep dc-tool-ip running while you play. If you close it, the music stops and then the game freezes.
- Don't leave out `-f`. Without it every read is slower, and levels start about a second late.
- The game takes about 15 seconds to start, most of it setting up the network.
- If the network cable comes out, the game carries on without music. The song picks up where it stopped once the cable
  is back.
- dc-tool-ip on Windows may not have `-m`. The `README.txt` in the zip says what to do instead.

This is a separate program. The disc's build doesn't change.

### Build settings

The defaults are the release's. These are for testing:

| Setting | What it does |
|---|---|
| `MODE=480`, `240` or `auto` | Another video mode. The default, `native`, is 320x240 on every cable |
| `DCLOAD=1` | The version that [runs from a PC](#running-it-from-a-pc-without-a-disc) |
| `HUD=0` | Leaves out the speed readout |
| `CPU_CLOCK=0` | Leaves out the Mega Drive's timing |
| `LAYOUT=0 TAIL_PAD=0` | Lets the linker place the code |
| `LTO=0` | No optimising across files: slower, but easier to debug |
| `RENDER=fast PVR_OPERATORS=0 HUD=0` | Draws everything in software |
| `MUSIC=0 SFX=live CONT_SFX=0` | Makes the music live too, with no recordings |
| `PRODUCT`, `DISC_TITLE`, `DISC_AUTHOR`, `DISC_DATE`, `DISC_VERSION` | The disc's details. Keep `PRODUCT` the same in every version |

## Changing the code

**The Dreamcast has its own copy of the game**, in `src/` and `include/` here. A change to the main `src/` doesn't
reach it until you make the same change here.

After a change:

1. **Object lists.** Each object is only offered to the code that can use it. If you changed any object's code,
   rebuild the lists with `bash tools/make_dispatch_lists.sh`. If you only changed something else, such as a menu,
   run `python3 tools/check_dispatch_lists.py --stamp`. If you're not sure, rebuild: stamping lists that needed
   rebuilding makes objects misbehave.
2. **Padding.** New code pushes KallistiOS's code along in memory, which can slow it down. Run
   `sh-elf-nm -n s3k-dc.elf` before and after your change and compare the address of `_irq_save_regs`. If it went
   up, take that many bytes off `TAIL_PAD` in the Makefile. If it went down, add them.
3. **New pictures.** A big new set of character art needs a line in `cold_art.h` and in the two `cold_art.h` lines of
   the Makefile, so it goes after everything else in memory.
4. **New songs.** Run `python3 tools/make_music.py --checksums` to update the expected values.
5. **Speed.** Measure it on a Dreamcast, or in [AccuCast](https://github.com/beigeceleron/accucast), which
   runs at the console's true speed. Flycast runs faster than a real one, so it can't tell you.

### The speed readout

| On screen | What it is |
|---|---|
| `FPS`, `FRAME` | Frames a second, and how long a frame takes (16.7 ms is full speed) |
| `LOG`, `AUD`, `GPU` | Time spent on the game, the sound, and drawing by the graphics chip |
| `DRAW`, `UP`, `WAIT` | Time spent preparing the picture, sending it, and waiting for the screen |
| `HIDDEN`, `LATE`, `WORST` | While the readout was hidden: frames shown, how many were over 20 ms, and the longest |

### Checks on a PC

These need only a C compiler:

| Command, in `hosttest/` | What it checks |
|---|---|
| `make fuzz` | The software renderer against the reference one, on made-up scenes |
| `make pvrtest.exe && ./pvrtest.exe level ../disc/Sonic3K.md 900` | The Dreamcast's renderer against the reference, on 900 frames of Angel Island |
| `make twiddle` | The texture layout |
| `make upload-check` | Which parts of the picture are sent |

The other tests there are from earlier versions, and some no longer build.

## How it works

- **Picture.** The graphics chip draws the Mega Drive's layers and sprites itself, from textures of their tiles. Only
  what has changed is redrawn. The few things it can't express that way are drawn in software for that frame.
- **Music** is recorded from the ROM when the disc is made, then streamed. The recorder finds each song's loop from
  the song's own data. Songs that speed up have a second recording at the faster tempo.
- **Sound effects** are live. The game's own sound driver reads them from the ROM, and an exact YM2612 and PSG
  play them, on a thread of their own while the game waits for the screen.
- **Timing.** The time a Mega Drive's processor would take is counted as the game runs. The Original Edition and
  SPEED: HARDWARE follow it.

### Where things are

| Path | What it is |
|---|---|
| `s3k_dreamcast.c` | The frontend: video, controllers, saves, resets, finding the ROM |
| `pvr_render.c`, `pvr_present.c` | The renderer, and sending its work to the graphics chip |
| `fast_render.c` | The software renderer, for what the other can't draw |
| `music_stream.c`, `music_control.c` | Playing the music |
| `src/dcrsdk_fm_mix.c`, `src/ym2612_exact.c` | The live sound effects |
| `dcload_net.h` | Reading the files from a PC, in the dcload build |
| `layout.ld`, `tail_pad.s`, `cold_art.h` | Where code, tables and pictures go in memory |
| `perf_hud.c` | The speed readout |
| `src/`, `include/` | This port's copy of the game |
| `tools/`, `hosttest/` | Making the music and the disc, and the checks |
| `experimental/` | Ideas that were tried and aren't in the game |

`history/` is the development diary: dated and numbered notes that describe the port as it was then, not as it
is now.

## Known limits

- Running it from a PC needs the dcload build. The disc's program can be sent over dcload too, but it won't find its
  recorded music.
- The dcload build hasn't been speed-tested. Measure speed with the disc.
- The Data Select and competition screens haven't been compared with the reference renderer automatically.

## Tested

On 24 December 2026, the disc was measured in AccuCast v0.6.0: every line of the level select, in the Original
Edition, the DCRSDK Edition and the DCRSDK Edition at SPEED: HARDWARE. No frame was lost during play in any of
them. Tongara has played it on a real Dreamcast, including saving, the special stages and the music.

One fix went in after that measurement: ring sounds could be weak and cut short after a new song started. Tongara
checked it on a real Dreamcast, where the heaviest levels ran as well as before.

He also tested the dcload build on a real Dreamcast with a broadband adapter: the menus, levels, music, sound effects,
going back to dcload, and pulling the network cable out during a level.

## Credits and licences

The DCRSDK Edition is by DCRSDK and Tongara. See [NOTICE.md](../../NOTICE.md) for everyone else's work and terms.

- The YM2612 comes from Genesis Plus GX and MAME. Its licence is **non-commercial**: see
  `src/ym2612_exact-LICENSE.txt`.
- The music streamer is based on KallistiOS's: see `KOS_STREAM_LICENSE`.
- The disc maker is a corrected build of mkdcdisc: see `hosttest/mkdcdisc-source/LICENSE`.
