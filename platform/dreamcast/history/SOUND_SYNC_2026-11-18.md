# Main sync, 18 November 2026: game/timing fixes and SOUNDTRACK

Brings main from 792d5b5 to 29afbbb into this port's `src/` and `include/`, following the sound review
(DCRSDK 2026-11-18 sound update: Dreamcast port review) and Tongara's reply. The VMU
options store is untouched, FM MIX / the exact YM2612 / the sample fill stay off.

## Source
* 36 files identical to main at 792d5b5: taken from main as they are (game and timing fixes, `cpu_time`
  lines; with `DCRSDK_FM_MIX 0` those compile to nothing).
* Three-way merged, no conflicts: `include/dcrsdk_extras.h`, `src/competition_menu.c` (static Nemesis buffer
  kept), `src/dcrsdk_options.c`, `src/dcrsdk_options_menu.c` (VMU save notices kept), `src/host_io.c`,
  `src/objects_common.c` (R39 cache, zone $16 fast path, OBJ HUD profiler kept), `src/smps.c`.
* Taken for SOUNDTRACK / Sound Test (the game files call into them): `src/dcrsdk_sound_test.c`,
  `src/dcrsdk_soundtrack.c`, `src/sound.c`, `src/dcrsdk_fm_mix.c`, `include/s3k_smps.h`.
* Removed: `src/dcrsdk_knuckles_theme.c` (replaced by SOUNDTRACK on main).
* Audio core kept as the port's: `audio_mix.c`, `host_audio.c`, `psg.c`, `ym2612.c`, their headers.
  `DCRSDK_YM_EXACT 0` and `DCRSDK_SAMPLE_FILL 0` added to the port settings in `dcrsdk_extras.h`.
* `src/dcrsdk_music_assets.c` is the port's own: main compiles the three prototype songs' bytes into the
  executable; this one reads `music/s3_prototype_ending.smps`, `s3c_0517_credits.smps`, `sk_0525_credits.smps`
  from the asset root at start-up (`dcrsdk_music_assets_load`, called in `s3k_dreamcast.c`). A missing file
  reads as $F2. The three files are copied from `assets/music` into `disc/music`.
* `objects_common_shared.inc` regenerated with `tools/audit_dispatch_shared.py include`: unchanged, 2,109 shared codes.

## Music
* `music_control.c`: the asset follows `dcrsdk_soundtrack_place()`. Banks $58-$5B -> `<id>-s3-<tempo>.s3p`;
  song $26 with banks $80/$81/$82 -> `26-1103/-0517/-0525-00.s3p`. A chosen version with no asset plays the
  game's own. The 1-up restores the interrupted song's version. Host test: `hosttest/music_control_check.c`.
* Music is streamed from disc through a 512 KiB main-RAM ring (`music_stream.c`), so new versions cost disc
  space only, not AICA RAM.
* `tools/build_music.c`: `place=BANK:POINTER:HEADERID [DISC]` renders any version (same PCM as the old
  `s3knuckles` switch, checked byte for byte); `loop=START:END` gives a loop the detector cannot find.
  `tools/build_music_bank.py` reads the version list from `src/dcrsdk_soundtrack.c`.
* Rendered into `disc/music` as PCM (packaging compresses them): 25 2f 1f 18 2e 2c(+08) 2a 28 09(+08)
  15(+08) `-s3`, and 26-1103/0517/0525. ~130 MB PCM, ~33 MB after ADPCM. `music_manifest.json` updated.
  Header ids: $80|song for Sonic 3 versions, $D0-$D2 for the three prototype songs (unique for prepare_music.py).
* `2f-s3` uses `loop=57:3641`: every FM track jumps back together each 3,584 frames.
* `1f-s3` and others keep the detector's choice; some carry one extra pass as intro (larger file, same sound).

## Sound effects
No new AICA budgeting needed: the R35 store keeps every non-resident stem in main RAM and copies it in on
first request, so the Sound Test can play any one-shot effect in hardware. No new effect requests in the sync.

## Checked on the host
* Every `src/*.c` compiles, links with no missing symbols.
* `pvr_test boot`: title (1,500 frames), options pages incl. SOUNDTRACK (1,500), level select with MUSIC/SOUNDS
  lines (1,500): 0 mismatches, 0 refused frames (options ticker band: the known line-shadow approximation).
* Not reached on host: the ending and credits scroll. `s3k_dreamcast.c` not compiled (no KOS here).
