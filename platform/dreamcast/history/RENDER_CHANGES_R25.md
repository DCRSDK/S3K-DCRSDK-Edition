# R25: CPU sprite work and cross-file optimisation

## Hardware finding

The native R24 footage shows roughly 3-4 ms GPU times through later AIZ, while CPU rendering reaches approximately 10-14 ms and game logic also takes several milliseconds. Upload is around 2 ms, audio about 0.3 ms, and the visible samples show no software fallback. These are sampled HUD readings. The remaining dips are predominantly CPU work in these samples, rather than the earlier 17 ms GPU limit.

## Builds

- `s3k-dc-hud-r25-lto.cdi`: new sprite preparation plus whole-project cross-file optimisation (-O2 -flto=4). Start with this candidate.
- `s3k-dc-hud-r25-control.cdi`: identical sprite preparation and HUD, compiled without LTO. This isolates the compiler option.

Both retain native 320x240 rendering on every cable, R24 plane coverage/header optimisation, existing SFX/music assets, original game cadence and hidden-by-default HUD. Y toggles the HUD. Both CDIs are unpadded (-N). LTO is opt-in (`LTO=1`) and uses a separate complete `obj-lto` tree and tagged ELF/frontend; the regular object tree remains separate. Prebuilt KOS libraries are unchanged. No fast-math, reduced audio rate, removed objects or gameplay timing changes were introduced.

## Sprite preparation changes

- Clip each sprite tile row once instead of checking screen bounds for each pixel. Select the flip traversal direction once per tile row.
- Reject all-zero tile rows before pixel ownership work. Original SAT ordering, X-zero masking, operator claims and palette/priority behaviour remain.
- Keep unique lists of used and dirty 4x8 sprite blocks. Clear/upload preparation visits these lists instead of scanning all 2400 possible blocks twice each frame. Existing byte flags deduplicate list entries.
- Pending dirty blocks survive refused frames until a completed sprite upload; final packed-byte comparison still suppresses unchanged artwork uploads.

## HUD

The fourth row identifies CPU LTO or CPU BASE. The last row now shows CPU rendering phases in milliseconds:

| Label | Phase |
|---|---|
| D | VRAM change detection |
| C | Plane cell decoding/cache updates |
| B | Scroll bands, geometry and coverage trimming |
| S | Sprite ownership/composition |
| T | Sprite texture packing |

The existing LOG, AUD, GPU, DRAW, UP and WAIT rows remain. These phase timers help identify further CPU work rather than assuming the whole DRAW value is one operation.

## Validation

- Forty stage/act-start samples, up to 600 frames each, total 17101 frames. 26 samples reached the cap; others stopped at the same unmapped game-code paths as previous builds. These are standing start samples, not complete stage routes.
- LTO and non-LTO cumulative hashes of game RAM plus VDP RAM/CRAM/VSRAM/registers match for every sample.
- Reference pixel comparisons pass, with identical stop points, native/fallback counts, submitted geometry and upload-byte totals relative to R24.
- LTO host renderer: 2878 standard random cases and 3000 column-scroll cases, no mismatches. The non-LTO new renderer also passes these suites.
- Boot/Data Select: 1000 frames including 352 visible Data Select frames, no differences. Special Stage: 480 frames, no differences; existing operator fallback retained.
- All 172 live SFX requests across 4200 host audio frames produce byte-identical PCM with/without LTO. SHA-256 fdc4bedf1210422f222fc6ce3f6200490d45b7b0cce7344398a8bb1d47cbff01. This is host/compiler evidence, not a claim of tested SH-4 playback.
- Both CDIs match all 116 source audio assets byte-for-byte.
- HUD checks cover both video sizes, hidden startup, held-Y edge behaviour, text bounds and new phase/build labels.

## SH-4 code and stack notes

| Build | Text bytes | Data bytes | BSS bytes |
|---|---:|---:|---:|
| R25 control | 1,431,888 | 6,716 | 8,943,164 |
| R25 LTO | 1,501,668 | 6,716 | 8,943,260 |

LTO removes the separate endian-helper symbols from the linked ELF, allowing folding/inlining across source files. It grows text by 69,780 bytes (about 4.9%) versus the control, so instruction-cache effects and net frame time require real hardware comparison. It is not claimed to be faster solely because helpers were inlined.

The largest compiler-reported individual LTO stack frame is 3296 bytes (audio_frame). This is an individual-frame report, not a complete call-chain stack proof. The sprite block lists add approximately 9.6 KiB of static main-RAM storage; no extra textures or steady-state heap allocations were added.

## Artifacts

| File | Bytes | SHA-256 |
|---|---:|---|
| s3k-dc-hud-r25-lto.cdi | 208,694,537 | e71f76eec873d81b57d1a642214354fbb52d7b2f6ce8b61c6d849356dae097ee |
| s3k-dc-hud-r25-control.cdi | 208,619,785 | 3dc4a9cef75dcbbdd5ae970e72dce3101fe4a48faf2b285057b1b97838ddbfc6 |

Hardware acceptance and the size of the performance gain remain pending. Please compare the later AIZ terrain with the HUD visible. The LTO/control comparison separates compiler gains from the shared sprite changes.
