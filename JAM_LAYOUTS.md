# LEVEL LAYOUTS: Sonic Jam's Normal and Easy modes

The DCRSDK Edition's options screen has a **LEVELS** page, opened from its line in
**SETTINGS → GAMEPLAY**, with two lines that can be mixed:

**LEVEL LAYOUTS**

| Value | What it does |
|---|---|
| ORIGINAL | The ROM's object and ring layouts (the default). |
| JAM NORMAL | Sonic Jam's Normal-mode object and ring layouts. |
| JAM EASY | Sonic Jam's Easy-mode object and ring layouts. |

**LEVEL ORDER**

| Value | What it does |
|---|---|
| ORIGINAL | Every act, as in the game (the default). |
| JAM EASY | Sonic Jam's Easy mode: one act of each two-act zone (below). |

INI settings: `LEVEL_LAYOUTS=ORIGINAL`, `JAM_NORMAL` or `JAM_EASY`, and
`LEVEL_ORDER=ORIGINAL` or `JAM_EASY`. The Original Edition always uses the ROM's
layouts and every act. A change applies from the next level load.

Built with `DCRSDK_LEVEL_ORDER=0`, there is no LEVELS page: LEVEL LAYOUTS is on
GAMEPLAY, and its JAM EASY leaves the acts out too.

## The packs it needs

The layouts are two pack files made from Sonic Jam (Saturn). They aren't compiled
in; they're in the repo, where each build reads them:

| File | Made from |
|---|---|
| `jam/normal.lay` | the *Sonic & Knuckles (Normal)* layouts |
| `jam/easy.lay` | the *Sonic & Knuckles (Easy)* layouts |

**The packs are needed on every platform.** Without them JAM NORMAL and JAM EASY
quietly keep the ROM's layouts; LEVEL ORDER's act skips use no layout data, so they
still work. A copy of each is kept in the repo where each build looks:

| Platform | Where the packs go |
|---|---|
| Dreamcast | `platform/dreamcast/disc/jam/`, in the repo. `make cdi` copies all of `disc/` onto the disc as it is, the same way as the ROM. |
| Windows | `build/jam/`, in the repo: a `jam` folder in the folder the game is started from, next to `s3k-win32.exe` when it is double-clicked. A shortcut with another "Start in" folder won't find them (the same is true of `s3k-options.ini`). Copy the `jam` folder with the exe when you share a build. |
| Linux | Built in: `build_appimage.sh` puts them inside the AppImage, and `build.sh` puts them beside the game, in `build/linux/jam/`. |
| macOS | Built in: `build_macos.sh` puts them inside the app, in `Contents/Resources/jam/`. The quick build reads `build/jam/`. |
| Nintendo 3DS | Built in: `make` puts them inside the `.3dsx`. |
| GameCube | `platform/gamecube/jam/`: copy them there from `build/jam/`, and `make disc` puts them on the disc. |
| Nintendo Switch | Built in: `make` puts them inside the `.nro`. |

Linux, macOS, the 3DS and the Switch take theirs from `build/jam/`. To use other packs without building again, put a `jam` folder with
both files in it in the game's data folder or beside the AppImage (Linux), in the data folder (macOS), or beside the ROM
(3DS and Switch).

Both folders are otherwise ignored by git; only the `.lay` files in them are tracked.

## Making the .lay files again

Only needed to remake the packs, since they're already in the repo.

1. Get the layouts out of your Sonic Jam disc. Devon's extraction ("Sonic Jam Object
   Layouts (Sonic 3 & Knuckles)", posted in the SSRG thread *Hacking the ports of the
   Genesis games in Sonic Jam*) gives one folder per mode, with files named
   `AIZ1.bin`, `AIZ1_Rings.bin` and so on.
2. Use the **Sonic & Knuckles (…)** folders, not **Sonic 3 (…)**: the lock-on game
   loads Sonic & Knuckles' layouts for every zone, the Sonic 3 zones included.
3. From `platform/dreamcast` (where the tool is), run:

   ```
   python tools/pack_jam_layouts.py "<extraction>/Sonic & Knuckles (Normal)" disc/jam/normal.lay
   python tools/pack_jam_layouts.py "<extraction>/Sonic & Knuckles (Easy)"   disc/jam/easy.lay
   ```

   Then copy `normal.lay` and `easy.lay` to each platform's place in the table above.
   Each run prints how many layouts it packed (94) and lists any missing file. A
   missing level keeps the ROM's layout. The tool stops if a file isn't whole 6-byte
   object records or 4-byte ring records.

The tool only rearranges the files; it contains no layout data. Pachinko (Glowing
Spheres) rings are left out on purpose: they aren't in the usual ring format, and
Jam leaves them unchanged in every mode.

### Pack format (src/dcrsdk_jam_layouts.c)

All big-endian. Header `"S3KJAMLY"`, u16 version 1, u16 entry count. Entries of 12
bytes: zone, act, kind (0 objects, 1 rings), 0, u32 offset, u32 size. Object
layouts are stored after the 6-byte `$FFFF,0,0` record the backward object scan
reads; the offset points past it. Ring layouts are as the ROM has them. At run time
the packs are read through a window at `$900000` (Normal) and `$980000` (Easy),
above the ROM, so the game's own object and ring code runs them unchanged.

## LEVEL ORDER's JAM EASY: the shorter playthrough

As in Sonic Jam's Easy mode, each two-act zone plays one act, with any LEVEL LAYOUTS:

- **Act 1 skipped:** HCZ, MGZ, CNZ, FBZ, ICZ, LBZ, SOZ, DEZ. Any fresh load of act 1
  (next zone, Data Select, continue) loads act 2 instead.
- **Act 2 skipped:** AIZ, MHZ, LRZ. Where act 1 runs on into act 2 without a reload,
  the game fades out and loads the next zone instead:
  AIZ → HCZ (act 2), MHZ → FBZ (act 2), LRZ → the Lava Reef boss stage for Sonic and
  Tails, Hidden Palace for Knuckles.
- Single-act stages (HPZ, SSZ, DEZ's final stage, DDZ) and each character's route are
  unchanged.
- Not applied to stages picked in the level select, competition mode or the demos.

Code: `dcrsdk_jam_easy_level_start` (level_run.c, each level load),
`dcrsdk_jam_easy_frame` (level_run.c's level loop and level.c's frame), and
`dcrsdk_jam_level_select_start` (level_select.c).

## Status

Tested on Windows: the layouts in both modes, AIZ1 → HCZ2, Data Select. Not yet
checked in play: MHZ1 → FBZ2, LRZ1 → boss stage, and the objects Jam places with
settings the original layouts don't use: DEZ1/DEZ2 torpedo launcher timings, FBZ1
platform blocks `$10`, LRZ1 (Easy) fireball launchers `$40`/`$50`. AIZ's floating
platform `$20` is confirmed fine.
