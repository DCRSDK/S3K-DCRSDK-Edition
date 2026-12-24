# R28: batch texture transfer setup

## R27 recording inspection

Recording 2026-10-19 05-11-03(1).mp4: 167.38 seconds, 167 evenly spaced one-second HUD samples, all nine contact sheets inspected (hosttest/r27-hud-01.jpg through -09.jpg). HUD windows can repeat; this is not a per-frame timing trace or a controlled benchmark against the previous recording.

Dips remain during traversal as well as near the results sequence. Representative approximate video times:

| Seconds | FPS | Logic ms | CPU render ms | Upload/presentation ms | Sprite ms | GPU ms |
|---|---:|---:|---:|---:|---:|---:|
| 37 | 54.9 | 1.9 | 9.2 | 0.6 | 5.8 | 2.9 |
| 47 | 58.4 | 7.7 | 6.5 | 1.0 | 3.7 | 2.8 |
| 48 | 58.5 | 10.4 | 5.2 | 0.8 | 2.7 | 2.9 |
| 104 | 50.2 | 7.6 | 8.6 | 2.9 | 4.4 | 5.5 |
| 110 | 46.3 | 7.1 | 10.8 | 3.0 | 6.0 | 5.2 |
| 121 | 42.8 | 9.0 | 9.6 | 3.2 | 4.9 | 4.6 |
| 144 | 41.9 | 7.0 | 11.8 | 3.1 | 6.5 | 5.0 |
| 155 | 42.1 | 5.2 | 13.5 | 2.8 | 8.4 | 4.7 |

No sampled window shows software fallback. Sprite composition is still costly, logic occasionally reaches 9–10 ms, and the presentation/upload column is now about 2.8–3.4 ms in many burned-area windows. Long stretches remain close to 60 fps. R27 did not eliminate these bottlenecks. GPU last-frame statistics and CPU reporting-window averages should not be added as a precise frame budget.

## Change

The presenter already merges adjacent dirty chunks. Previously each resulting run called pvr_txr_load, which in the installed KOS calls pvr_sq_load, then sq_cpy. Each sq_cpy repeats the SQ mutex, MMU/QACR setup and unlock.

R28 acquires the store queues once per texture, reuses that mapping for every dirty run via sq_fast_cpy, and releases once. Textures with no pending writes acquire nothing. Full uploads also use the same batch path. The source is aligned to 32 bytes, transfer counts are in 32-byte blocks, and textures are no larger than 256 KiB (below KOS' 1 MiB locked-copy range). The destination uses the same VRAM64 TA-bus mapping as KOS pvr_txr_load. Address arithmetic starts from the pointer returned by sq_lock, preserving its MMU-aware mapping.

The two alternating GPU texture copies, pending dirty unions, fallback behaviour and palette fences are unchanged. No extra pixels are uploaded and no game logic, audio or sprite composition changes are introduced. Native 240p, LTO, ADPCM music/SFX, hidden HUD with Y toggle and unpadded CDI (-N) are retained.

## Validation

Host presenter tests pass for 320/640 framing, split palettes, idle texture/palette ownership while a previous scene is busy, and pending writes through refused frames. New SQ checks require a lock for every transfer, balanced release, correct 32-byte block counts, aligned source, and no empty transfers. A sparse upload test spans chunks 0 through 8191, verifies all six dirty chunks (five runs) with a single acquisition, then verifies zero acquisitions on a clean repeat.

Renderer and game logic are unchanged from R27; their existing reference comparisons were not rerun for this presenter-only change. The real SH-4 disc build and audio payload verification are recorded separately. Hardware timing gain remains to be measured.

Final SH-4 LTO build succeeded. The unpadded disc verifies all 116 audio headers and sample payloads byte-for-byte. See hosttest/r28-artifacts.json for size and SHA-256.
