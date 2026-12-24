# R27: packed sprite composition

## Broader R26 hardware sample

Recording: 2026-10-19 04-55-50(1).mp4, duration 157.17 seconds. Extracted 157 evenly spaced samples at one-second intervals into eight HUD contact sheets (hosttest/r26-hud-01.jpg through -08.jpg). HUD reporting windows can repeat across samples; these readings are not individual-frame traces and cannot establish the duration of every hitch. The capture contains transient menus/transitions as well as gameplay.

Representative traversal readings, approximate video times:

| Time | FPS | Logic ms | CPU render ms | Sprite ms | GPU ms | Software frames |
|---|---:|---:|---:|---:|---:|---:|
| 27 s | 56.9 | 1.3 | 4.2 | 0.4 | 2.8 | 0 |
| 36 s | 54.8 | 2.2 | 10.5 | 7.2 | 2.9 | 0 |
| 56 s | 58.4 | 6.1 | 5.8 | 3.2 | 3.1 | 0 |
| 75 s | 56.0 | 3.6 | 4.8 | 2.5 | 3.0 | 0 |
| 91 s | 55.2 | 7.5 | 7.2 | 3.2 | 3.6 | 0 |
| 99 s | 53.7 | 6.8 | 9.1 | 4.8 | 5.2 | 0 |
| 103 s | 53.2 | 7.0 | 8.5 | 3.9 | 5.1 | 0 |
| 114 s | 45.1 | 7.8 | 11.2 | 6.3 | 4.8 | 0 |
| 115 s | 45.3 | 9.8 | 8.9 | 4.7 | 4.5 | 0 |
| 138 s | 43.0 | 7.1 | 11.9 | 6.9 | 5.2 | 0 |
| 150 s | 45.5 | 4.9 | 14.1 | 9.0 | 4.8 | 0 |

Dips occur during level traversal, around the fire sequence, and later in the recording. There are also long stretches near 60 fps. No sampled HUD window shows software fallback. CPU rendering remains an actionable cost: sprite composition reaches 6–9 ms in several heavy windows. Logic also spikes, and uploads rise to about 2 ms in burned scenery. GPU rises from about 3 ms to about 5 ms, but the measured CPU work is itself exceeding the frame budget in heavy windows. GPU statistics are last-frame readings whereas CPU phases are reporting-window averages; do not add them together as a precise frame budget.

## Change

In normal (non-shadow/highlight) rendering, expand tile rows through a 4 KiB palette/priority lookup table and merge aligned four-pixel groups using byte masks. An opaque source byte may replace only a transparent destination byte, preserving first opaque SAT ownership across priority classes. Source transparency and clipping are encoded into the merge mask; sub-tile positions and horizontal flips remain supported. Use the composed sprite layer as occupancy, eliminating the separate occupancy clear/read/write pass in this mode.

Shadow/highlight rendering retains the previous scalar occupancy path because an operator pixel claims a position without drawing its colour. Dirty-block tracking, precise accepted-pixel bounds, sprite masking, raster split chains and GPU buffer management remain intact. No game logic or audio changes; no additional VRAM or heap allocation.

Native 240p, LTO, prerendered ADPCM music/SFX, hidden-by-default HUD (Y toggle) and unpadded CDI (-N) are retained. Hardware gains require console testing.

## Validation

151,040 focused packed-merge cases compare the complete destination and accepted bounds against an independent per-pixel scalar oracle, including all screen X positions, both widths, all palette/priority banks, both flips, existing opaque overlaps, transparent/opaque/random rows, and guard bytes. No differences.

Standard and column-scroll randomized suites: 5,878 cases, zero pixel or upload-contract mismatches. Forty stage/act starts: 17,101 frames, same pixels, native/fallback decisions, coverage, stop conditions and upload counts as R26. Twenty-six reach the 600-frame cap; fourteen stop at existing unmapped translation paths. These are stage-start samples, not full playthroughs. Data Select: 1,000 frames (352 visible Data Select), zero differences. Special Stage: 480 frames (46 native, 434 existing operator fallback), zero differences.

Full-source host LTO build also passes both randomized suites and all forty stage-start comparisons with unchanged output and upload statistics. Final SH-4 LTO disc build succeeds and verifies all 116 audio asset headers/sample payloads byte-for-byte. Artifact size and SHA-256 are recorded in hosttest/r27-artifacts.json.
