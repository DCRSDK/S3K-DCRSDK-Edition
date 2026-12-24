# DCRSDK Edition extras sync (17 November 2026)

Brought the shared tree's DCRSDK Edition work (Tongara's extras and everything since the first commit, up to
1e2c7c4) into this port's own `src/` and `include/`.

## How
* Base for the merge: commit 8a0e901, where this port's `src/` matched the shared `src/` in all but 17 files.
* 295 unforked files: taken from the shared tree as they are. 32 new files added (the `dcrsdk_*.c` extras,
  `eggrobo.c`, `eggrobo_assets.c`).
* Forks, three-way merged: `core.c`, `host_io.c`, `objects_common.c`, `vdp.c` merged cleanly. `smps.c` and
  `preview.c` keep the port's code where they clashed. `competition_menu.c` takes the shared file with the port's
  static Nemesis buffer put back. `sprite.c` and `frame.c` take the shared files (the port's only change there
  had been leaving out Eggrobo).
* Audio core kept as the port's: `audio_mix.c`, `host_audio.c`, `psg.c`, `ym2612.c`, `include/s3k_host_audio.h`.
  Everything new in them was FM MIX, which is off here.
* `objects_common_shared.inc` and `hosttest/dispatch_shared.json` regenerated with `tools/audit_dispatch_shared.py`,
  as DISPATCH_R39.md asks after a sync. It now lists 2,109 shared codes: more full scans, never a wrong skip.

## Port settings (`include/dcrsdk_extras.h`)
* `DCRSDK_FM_MIX 0` (with FM MIX off, `cpu_time` and the console-speed counting compile
  to nothing, and the SPEED line goes).
* `DCRSDK_SYSTEM_LINES 0`: the options screen's SYSTEM heading, EXPANDED SOUND and SCREEN TYPE are left out (the
  AICA always plays effects apart from the prerendered music).
* The edition selector's F4/F5 line only shows when a frontend offers SCREEN; this one doesn't.

## Fixes the port needed
* `src/eggrobo.c`: the Origins Eggrobo tiles are now written through the dirty-tile tracking. A direct VRAM copy
  is invisible to the PVR renderer (the hosttest VRAM audit trapped on it).
* Options screen ticker band (`DCRSDK_LINE_SHADOW`, shadow switched on at line 204 by a line interrupt, off at 220):
  the PVR renderer's palette banks now take the S/H state each side of the raster split (`split_shadow` in
  `pvr_render.c`; the split falls on the band's top line), so the band is darkened on the PVR path, sprites in
  front (the letters) are not, and priority plane tiles are not. The one approximation: lines 220-223, below
  the band, stay dark too. A change above the split still goes to the software renderer, and `fast_render.c`
  takes shadow line by line for that. `hosttest/pvr_test.c` counts those 4 lines apart ("line-shadow
  approximation") and everything else matches the reference.

## Options on the VMU
`s3k_dreamcast.c` attaches an options store: the same INI text as the PC's `s3k-options.ini`, in its own VMU
file `S3KC.OPT` (beside `S3KC.SAV` when there is one, else the first VMU that takes it). The first boot writes it
when the edition is chosen. After that it's written on leaving the options screen and on choosing another
edition.
* NOW SAVING, top right of the edition selector, in its own letters, while the file is written
  (`src/edition_menu.c`).
* NOW SAVING, still in the middle of the options ticker, while the options are written on leaving the screen
  (`src/dcrsdk_options_menu.c`, `dcrsdk_ticker_notice` in `src/dcrsdk_ticker.c`).
* `dcrsdk_options_stored()` / `dcrsdk_options_can_save()` added to `src/dcrsdk_options.c` for these.

## Audio
* KNUCKLES THEME: Sonic 3's version of song $1F is a new asset, `disc/music/1f-s3-00.s3p`. `music_control.c`
  plays it when the driver's entry for $1F points at bank $5B (as `src/dcrsdk_knuckles_theme.c` sets it), and
  falls back to `1f-00` if the asset is missing. `tools/build_music.c` takes `s3knuckles` as a fifth argument,
  and `tools/build_music_bank.py` builds it. Header id is $33, so `prepare_music.py` pads it to its own size.
  It was converted with KOS master's `wav2adpcm` (which reproduces the shipped `1f-00.s3p` byte for byte).
* Sound effects the extras use are in the AIZ and start-up banks, except $60 (Eggrobo's ship leaving, in
  Knuckles' longer opening). The SFX store already plays it as a sample: AIZ borrows its rows from Marble Garden's
  bank and copies the stem in from main RAM on first request (sfx_store.inc). Preloading it with the AIZ bank
  doesn't fit: its 32,128-byte stem is more than the 23,328 bytes left in AIZ's stage region (the region is
  624,320 bytes less 172,032 for the AIZ fire/wind loops). It would push out another AIZ effect.
* All other new music requests (Sound Test, the S3 credits on the options screen, intros) use songs that already
  have assets.

## Checked on the host
* `hosttest/pvrtest.exe boot`: Original Edition boot, DCRSDK boot to the options screen and out, and new games
  from three character choices on the data select to 3,500 frames: 0 mismatches against `src/preview.c`; the options screen's
  refused frames: 0 wrong from the software renderer.
* Every `src/*.c` compiles as 32-bit (Zig, x86 musl) with no errors.
* `s3k_dreamcast.c` itself was not compiled (no KOS here): build with DreamSDK, then test on hardware.

`disc/` was copied from `s3k-c-dcrsdk/platform/dreamcast/disc` (git-ignored) so this tree builds as it is.
