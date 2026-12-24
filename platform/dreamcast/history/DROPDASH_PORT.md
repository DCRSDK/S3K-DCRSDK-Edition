# Dreamcast port: drop dash, CD peel-out, Origins Super/Hyper art (10 November 2026)

Copied from `../dreamcast` (left untouched). Build outputs (obj*, *.elf, *.cdi, *.zip, dcload-r35-package) were not
copied; build as before: `source environ.sh && make -j4 cdi`.

## Source sync from `s3k-c-dropdash`

* `include/` is now local to this port (copied from `s3k-c-dropdash/include`: new `s3k.h`, `s3k_dropdash.h`,
  `s3k_origins.h`). The Makefile and `hosttest/Makefile` use `-Iinclude` / `-I../include` instead of `../../include`,
  so the shared s3k-c headers are no longer used by this port.
* New: `src/dropdash.c`, `src/peelout.c`, `src/origins_assets.c` (Origins sprite data, built into the executable).
* Replaced (no Dreamcast-local edits existed in these): `terrain.c`, `player_effects.c`, `knux_integration.c`,
  `knux_zc_hyper.c`, plus the custom title text (`title_screen.c`) and credits (`ending_ea_zone.c`).
* Merged: `src/core.c` = dropdash's version (Origins virtual-ROM window at $800000 in `s3k_rom_slice`/`s3k_read8`)
  plus the Dreamcast port's nibble-table CRC32.
* All other Dreamcast-local game files (vdp.c, preview.c, objects_common.c, audio, etc.) are unchanged.

## PVR and the new sprites

The Origins art is not in the cartridge: mappings and tiles live at virtual address $800000+. The PVR path needs no
renderer changes because every consumer reaches that data through the Origins-aware accessors:
mappings via `s3k_rom_slice` (src/sprite.c), tile DMA via `s3k_read8` (src/vdp.c `dma_memory`), and DMA writes go
through `put_word`, which marks VRAM dirty so `pvr_render.c` re-decodes the changed player tiles.

Verified on the host with `hosttest`:
* `make origins-pvr ROM=<lock-on ROM>`: all 502 Super/Hyper frames (all flip states), 16 peel-out frames, cartridge
  Sonic control frames and the restore-to-cartridge case, loaded through the game's PLC/DMA path into one persistent
  VDP (exercises the incremental tile cache) and compared pixel-for-pixel with `src/preview.c`:
  757 frames, 0 mismatches, no blank Origins frames.
* The dropdash regression suite (`origins_peelout_test.c`) builds and passes against this `src/` tree.

Not yet verified: SH-4 build, console/emulator playtest, and stack/RAM headroom on hardware (the Origins data adds
`sizeof s3k_origins_data` to the binary).

## Edition selector (11 November 2026)

Synced from `s3k-c-dropdash`: `src/edition_menu.c`, `src/title_user_logo.inc` (and the unused `title_logo_mask.inc`),
`src/game.c`, `src/title_screen.c`, `src/ending_ea_zone.c`, `src/dropdash.c`, `src/peelout.c`,
`src/knux_integration.c`, `src/knux_zc_hyper.c`, and `include/`. None of these had Dreamcast-local edits.
No frontend change: `s3k_dreamcast.c` already enters through `s3k_game()`, which runs the selector once before SEGA.
ORIGINAL EDITION sets `vanilla_mode` (original moves, cartridge Sonic/Super/Hyper art, original title and credits);
DCRSDK EDITION keeps every edit. The choice lives outside emulated RAM, so it persists across resets until power-off.

PVR: the menu is ordinary VDP output (H40 planes, logo sprites, palette-line fades). `hosttest/pvrtest.exe boot`
with `S3K_PAD="120:80"` (Original) and `S3K_PAD="110:02,150:80"` (DCRSDK): 700 frames each covering the fade-in,
selection, warp/fade-out, SEGA and title screens; 0 mismatches, 0 refusals. Frame dumps are in `hosttest/menu-shots/`.

AICA audio: no change needed. Menu music 0x28 is already pre-rendered (`disc/music/28-00.s3p`) and the confirmation
fade (0xE1) uses the existing stream fade. `make -C hosttest sfx-menu`: the ring cursor SFX (0x33) and the
sfx_EnterSS warp (0xAF) play from AICA samples in the start-up bank (before any zone bank is selected).

## LBZ2 Big Arm, AIZ1 tree and ICZ2 bungee fixes (11 November 2026)

Synced from `s3k-c-dropdash` (none had Dreamcast-local edits): `src/objects_lbz_final2.c`, `src/objects_lbz_final_boss.c`,
`include/s3k_lbz.h` (Sonic's DCRSDK Big Arm fight), `src/terrain.c`, `src/peelout.c` (AIZ1 hollow-tree mapping restore),
`src/objects_icz_tension_platform.c` (ICZ2 bungee height d3=$B, both editions).

**Not brought over: the expanded SFX channels** (`src/host_audio.c` / `include/s3k_host_audio.h` second SMPS driver
and YM2612/PSG bank). This port keeps its own AICA `host_audio.c` and header. Here music is a pre-rendered AICA stream
and effects are AICA samples on their own voices, so effects already cannot steal music channels; a second software
FM/PSG bank would add synthesis cost on the SH-4 and bypass the sample path.

Host verification against this `src/`: `setpiece_fixes_test`, `lbz_big_arm_test` and `origins_peelout_test` all pass;
`hosttest` `origins-pvr` (757 frames) and the DCRSDK `boot` run (700 frames) show 0 PVR mismatches. The Big Arm fight
and the ICZ2 platform have not been run through the PVR comparison in-level, and nothing is built for SH-4 yet.

## Cleanup (11 November 2026)

Removed (~456 MB): the r55 build (cdi/elf/bin/dcload zip and manifest); older revision .bin outputs (chaotix, hud-native
variants, r53, r54) and the r43-r54 dcload manifests; all `*.su` stack reports and `obj-lto/` (regenerated by `make`);
an empty stray `--mix` file; in `hosttest/`, all `.exe` binaries and stale `.o` files (rebuilt by its Makefile),
`obj-host/`, `obj-r34/`, `obj-prerender-probe/`, the r34-r46 source backup folders, `r40-reverted/`, `Makefile-r32`,
and the raw `menu-shots/*.ppm` dumps (the PNG contact sheet is kept).

Kept: r56-editions as the last console build (rollback); all source, docs, manifests and test logs; `disc/`;
`music_pcm/` and `hosttest/sfx_extra_work/` (audio-pipeline inputs); `experimental/` (used by `AUDIO=chaotix`);
`hosttest/music_codec.o` (prebuilt input to `musicstream.exe`).

## Big Arm final-boss music (11 November 2026)

Synced `src/objects_lbz_final2.c` from `s3k-c-dropdash`: in DCRSDK Sonic solo and Sonic & Tails, Big Arm requests
music $30 (S3 final boss) once on entrance and updates the current-music cache. On this port the request goes through
the existing AICA music stream (`music_control.c` accepts ids below $33); `disc/music/30-00.s3p` is already present,
so no audio or asset change is needed. The updated `lbz_big_arm_test` passes against this `src/`.

## FBZ2 grab frame and GOLD LIGHTNING credits (12 November 2026)

Synced from `s3k-c-dropdash`: `src/origins_assets.c` (Super/Hyper frame $C8, used by the FBZ2 spider-crane grab, now
uses sheet cell 171) and `src/ending_ea_zone.c` (GOLD LIGHTNING after TONGARA in DCRSDK credits; Original unchanged).
The Windows icon is win32-only and not applicable. No frontend, PVR or audio change.

Verified against this `src/`: origins_peelout, setpiece_fixes and lbz_big_arm tests pass; `credits_thanks_preview`
output is byte-identical to `s3k-c-dropdash/assets/testing-credits/gold-lightning.ppm`; `hosttest` `origins-pvr`
(all Super/Hyper frames incl. $C8) shows 0 PVR mismatches.
