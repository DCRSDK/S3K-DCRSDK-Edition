# R23: write-based VDP tracking and tile-atlas feasibility probe

## Production change

The Dreamcast-local VDP writers now mark 32-byte pattern-sized blocks at normal word writes, memory DMA, fill DMA, copy DMA and the preview map writer. The renderer compares only those candidate blocks with its cached VRAM. Writes of identical values do not dirty the rendered tiles. No shared translation headers or upstream source files were changed.

Tracking resets at VDP initialization. An independently cached renderer changing consumers gets a complete comparison; unregistered offline images retain the full-scan path. Early renderer refusals retain pending changes until they can be consumed. Test builds also compare the entire resulting cache against VRAM after every incremental update and trap on a missed write. That full audit is omitted from the console build.

R23 includes the earlier R22 tile decoding, complete plane dirty lists and alternating palette-half changes. Audio assets and gameplay logic are unchanged. The CDI is unpadded (-N), with the HUD hidden by default and available on Y.

## Verification

- Word writes and memory/copy/fill DMA exercised with auto-increments 0, 1, 2, 31, 32 and 255; odd addresses, source-bank wrapping, destination wrapping, 65536-byte fill, reset and consumer switching. Dirty sets cover every changed byte.
- 40 stage/act-start samples, up to 600 frames each: 17,101 compared frames. 26 samples reached 600 frames; the others stop at the same unmapped game-code paths as R22. No new stop points, fallback counts, pixel differences or upload-byte changes. These are standing stage-start samples, not complete playable routes.
- 1000-frame boot/Data Select test: 352 visible Data Select frames, no mismatches.
- 480-frame Special Stage comparison: no mismatches; existing operator fallback retained.
- 3000 randomized column-scroll cases and 2878 standard cases: no pixel/upload mismatches.
- All 116 packaged audio files byte-match their source assets.

In the AIZ opening sample, 599 incremental production-frame calls compare 1,206,176 candidate bytes, versus 39,256,064 bytes for a complete 64 KiB scan on each call (about 96.9% fewer compared bytes). The oracle also performs extra render calls; those were excluded from this particular count. This is a work-volume measurement, not a measured SH-4 frame-time reduction. Marking writes adds work to the VDP producer, which still requires hardware measurement.

## Separate offline atlas/page probe

This is a feasibility probe, not a new console renderer. It splits the existing exact scroll/raster bands at tile or 64-pixel page boundaries, samples original four-bit VDP patterns with flips/palette/priority, and checks those indexed samples against the production plane textures. It counts nonempty, priority-matching tile rectangles and resident visible pattern updates. It does not submit PAL4 geometry to the PVR, implement page-cache uploads/eviction, or measure GPU time. Page counts are conservative boundary-split estimates, without a full page-visibility optimization.

| Scene sample | Existing plane rectangles/frame | Individual tiles/frame | 64x64 page estimate/frame |
|---|---:|---:|---:|
| AIZ 1 | 56.0 | 1747.3 | 211.8 |
| AIZ 2 | 264.9 | 6018.2 | 975.2 |
| HCZ 1 | 89.2 | 3534.4 | 329.6 |
| HCZ 2 | 8.2 | 992.7 | 39.1 |
| MGZ 1 | 16.4 | 1233.0 | 92.8 |
| MGZ 2 | 4.0 | 1871.5 | 40.3 |
| Pachinko 1 | 7.4 | 1024.3 | 52.4 |

The AIZ1 opening sample needs about 31 times as many plane rectangles when split into individual tiles. AIZ2 peaks at 8233 tile rectangles. A smaller atlas alone is therefore insufficient reason to replace the current low-polygon renderer. Page caching is a possible further experiment, but needs its own GPU implementation and hardware measurement before selection.

The 600-frame flame-deformation fixture also matches original tile samples; estimated plane geometry averages 82.3 current / 283.3 individual-tile / 106.4 page rectangles. This applies the actual flame deformation routine to an opening AIZ scene; it is not a recording replay of the burned section.

The remaining decision is the Dreamcast hardware result after the AIZ fire setpiece. R23 should be tested with Y visible through that section and the following terrain.
