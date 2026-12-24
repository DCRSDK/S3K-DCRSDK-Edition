# Dreamcast: Tongara's render kit, the VRAM copy and the special stage sky

21 November 2026. Built and checked on hardware as r67 (`s3k-dc-dcrsdk-r67-audio-test`, in the
Dreamcast local build archive). This tree is what r67 was built from.

## 1. Disc audio rendered with main's sound (Tongara's render kit)

From `DCRSDK_DREAMCAST_RENDER_NOTE.md` (Tongara, 20 November). The game code is unchanged: the
music and effects on the disc are now rendered on the PC with main's sound code (Genesis Plus
GX's YM2612, the sample fill, FM MIX's SEPARATE) instead of the port's old chip.

| File | Change |
| --- | --- |
| `tools/render_music.c`, `tools/build_music.c`, `tools/build_sfx.c` | The kit's versions. Every change is under `#ifdef DCRSDK_MAIN_SOUND`, so built the old way they behave as before. |
| `tools/main_sound_glue.c` | New: `s3k_audio_channel_mask` and `s3k_dc_sega_active`, which main's sound doesn't provide. |
| `tools/build_tools_main_sound.sh` | New: builds the three tools against main's `src/` and `include/`. |
| `tools/build_music_bank.py`, `tools/prepare_music.py` | The kit's versions: the special stage music ($1C) is also rendered at tempo $20, $18 and $10, so it speeds up in steps as on the console. Marked `TONGARA-EXTRAS`, behind `SPECIAL_STAGE_TEMPOS`. |
| `disc/music/`, `disc/sfx/`, the manifests | Re-rendered: 110 music files (three new: `1c-10`, `1c-18`, `1c-20`) and the effect bank. |

To rebuild the audio: `sh platform/dreamcast/tools/build_tools_main_sound.sh`, then
`build_music_bank.py`, `build_sfx_bank.py` and the usual disc step.

Checked against the note: Angel Island 1 loops at 32,000 to 2,130,133 samples, the SEGA voice is
2.700 s, the S3 prototype ending (`place=80:adcc:d0`) loops at 65.000 s. 13 loops moved by about
a frame (the old ones were a frame out, so they skipped). The special stage's five tempos all
start their loop 8.8% in, so the music keeps its place at each switch. The new renders are about
2 dB louder than the old ones.

`check_sfx_stems.py` stops at $59 with main's sound (its PSG stem is too long at 32,000 Hz), as
the note says: take $59 off its list or trim the stem.

## 2. `dcrsdk_vdp_vram_copy`

Main's `src/dcrsdk_kos_hold.c` now writes held art through `dcrsdk_vdp_vram_copy`, so the next
sync of main's `src` needs it here.

- `src/vdp.c`: the function, under `S3K_TONGARA_EXTRAS`. It writes the bytes and marks each tile
  it touches for the PVR renderer, as `put_word` does (main's version only writes the bytes).
- `include/dcrsdk_extras.h`: its declaration, after `dcrsdk_kos_hold_flush`, where main has it.

## 3. The special stage sky at full brightness (shadow priority fix)

The special stage switches shadow/highlight on for the players' shadows. On the Mega Drive a
pixel stays at normal brightness wherever either background plane's tile has its priority bit,
even where that tile is transparent. Tongara fixed this in main's `src/preview.c`
(`DCRSDK_FIX_SHADOW_PRIORITY`), but his README noted the Dreamcast renderers didn't have it. The
sky is the backdrop (`$8720`) showing through plane A's transparent priority-1 tiles, so it
was drawn shadowed, at half brightness.

| File | Change |
| --- | --- |
| `fast_render.c` | The software renderer: the fix, ported from the 3DS copy (`platform/3ds/fast_render.c`): flag bit 3 marks a priority-1 tile, transparent or not, and decides the shadow for planes and sprites. |
| `pvr_render.c` | `shadow_priority_pass`, run after the sprites. With S/H on: no priority-1 tile on a shadowed line, nothing changes; every shadowed pixel under one (the whole special stage), the low palette banks and the backdrop take their normal colours; anything in between is refused, so `fast_render.c` draws it. No extra polygons, and banks 0/1 stay equal to 2/3 without a split, so `pvr_present.c`'s half-size palette upload keeps working. The scan reuses a line's result while the scroll and cell row don't change: 28 lines a frame in the special stage. |
| `pvr_operators.inc` | `op_resolve` (the players' shadows) uses the fixed rule. |
| `pvr_render.h` | `shadow_priority_mixed` in `S3kPvrFrame`: set on that refusal, for the host check. |
| `hosttest/pvr_test.c` | Accepts that refusal as documented. |

`pvr_present.c` is unchanged. A first attempt drew the priority areas again with palette bank 2;
that broke the half-size palette upload (a full upload and a render wait every frame, the
slowdown in r66) and lost at equal depth on the PVR, so it was replaced.

Checked with `hosttest` against `preview.c` (the reference, which has the fix):

| Check | Before | After |
| --- | --- | --- |
| Special stage, 600 frames, PVR path with the operator overlay on (as the Dreamcast runs) | about 8,800 wrong pixels a frame | all 600 drawn by the PVR path, 0 mismatches, none refused |
| Special stage, software renderer on refused frames | 554 of 554 wrong | 0 wrong |
| `compare fuzz` (fast_render.c) | 660 mismatches in 3,000 | 0 in 20,000 |
| `pvrtest fuzz` | 237 mismatches | 0 |
| Angel Island (600), boot and title (900), Data Select (1,000) | | 0 mismatches, nothing refused |

On hardware (r67) the sky is at full brightness and the special stage runs at its old speed.

## For main's README

`docs/README-TONGARA-EXTRAS.md` says the Dreamcast renderers don't have the shadow priority fix;
they do now. (Per-line shadow, `DCRSDK_LINE_SHADOW`, was already in this port.)

## Also noted: `include/` against main

The Dreamcast `dcrsdk_extras.h` doesn't define 12 of main's `DCRSDK_FIX_*` switches
(`ENDING_DEBUG`, `MUSIC_AFTER_SUPER`, `NEMESIS_CODE_TABLE`, `GAME_MODE_MASK`, `FADE_VINT`,
`TITLE_LOGO_ART`, `CLEAR_NEM_QUEUE`, `DEBUG_HUD`, `HCZ_BOSS_COLUMN`, `MGZ_TOP_WALL`,
`LRZ3_LAVA_TOP`, `KOS_QUEUE_OVERRUN`). All 28 places main uses them are in the Dreamcast code,
built in without the switch, so nothing is missing; they just can't be turned off one by one
here. The rest of the differences are the sound headers, and the Dreamcast's own
additions; `s3k_ym2612_exact.h` is main only.
