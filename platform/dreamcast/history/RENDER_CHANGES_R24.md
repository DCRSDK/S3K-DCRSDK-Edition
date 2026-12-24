# R24: reduce GPU work in the later AIZ scenes

## Hardware footage findings

The supplied R23 recording runs around 60 fps in earlier scenes. Later sunset terrain shows approximately 17 ms GPU times, around 2 ms uploads, 0.4 ms audio, no software-fallback frames, and long PVR-ready waits as presentation falls near 30 fps. These are sampled HUD readings, not an exhaustive per-frame trace. This points to GPU throughput/presentation deadlines as an important remaining limit. CPU logic/render work still matters and may cause other dips.

## Two test builds

- `s3k-dc-hud-r24-native.cdi`: render into 320x240 on all cables. The installed KOS generic DM_320x240 selects its VGA pixel/line-doubled timing on VGA, or its NTSC-compatible TV timing. It preserves the 320x224 source picture centered inside 240 lines. Relative to the previous VGA framebuffer, the GPU target contains one quarter as many pixels; this is not a measured fourfold speedup. On TV output which already used 320x240, that framebuffer reduction does not apply.
- `s3k-dc-hud-r24-auto.cdi`: identical rendering changes, with R23 automatic video selection retained (640x480 VGA, 320x240 TV). Compare this with native to isolate the framebuffer-size change.

Both are unpadded (-N), retain existing audio assets and gameplay cadence, and hide the HUD until Y is pressed. No scaler-register override, audio change or game-speed adjustment is included.

## Shared renderer changes

1. Cache per-row cell-presence bitmaps when tile contents/attributes change. Large source bands that are entirely covered keep the original low-polygon path.
2. Trim whole transparent or opposite-priority cells out of large plane bands, merging matching spans vertically. Pixel colours, priority ownership, original source coordinates and raster/scroll boundaries remain unchanged. No image is composited or uploaded for this trimming.
3. Conservatively retain the original band when splitting is too fragmented or a 512-texel-per-rectangle cost estimate prefers it. If scratch geometry fills, retain the entire original frame list; do not truncate it or create a new software refusal. The cost estimate is a heuristic and still needs hardware validation.
4. Reuse an identical polygon header across successive rectangles. Each new scene resets header state. Texture/list changes and backdrop headers remain explicit.

The HUD bottom line now shows `PX before/afterK Q before/after`: estimated submitted plane area in thousands of source-picture texels and plane rectangle counts per frame. These omit sprites and backdrop, and do not represent unique visible pixels or measured GPU cycles. The audio timing fields remain on the main timing rows.

## Checks and coverage

- 40 stage/act start samples, up to 600 frames each: 17,101 compared frames, no reference pixel differences. 26 reach the cap; the other 14 stop at the same unmapped game-code paths as R23. These are standing stage-start samples, not complete routes.
- Native/fallback counts, stop points and texture-upload byte counts match R23. This work changes submitted geometry and framebuffer choice, not uploaded artwork.
- 2878 standard randomized cases and 3000 column-scroll cases: no pixel/upload mismatches.
- Dedicated sparse-plane fixture covers priority changes, source wrapping, scrolling and raster splits against reference pixels/uploads.
- Boot/Data Select: 1000 matching frames including 352 visible Data Select frames.
- Special Stage: 480 frames, no differences; existing operator fallback retained.
- Native presenter checks cover 320/640 framing, raster split handling, palette/texture ownership and new-scene header reset/reuse.
- HUD checks include the new work counters, bounds, hidden startup and held-Y edge handling.
- Each finished CDI is checked against all 116 source audio assets byte-for-byte.

## Submitted plane work in stage-start samples

| Stage / act | Plane area removed | Rectangle count ratio after/before |
|---|---:|---:|
| AIZ 1 | 0.0% | 1.00x |
| AIZ 2 | 26.0% | 1.07x |
| HCZ 1 | 6.8% | 0.99x |
| HCZ 2 | 47.5% | 0.80x |
| MGZ 1 | 25.3% | 1.32x |
| MGZ 2 | 6.7% | 1.00x |
| CNZ 1 | 29.4% | 8.38x |
| CNZ 2 | 10.4% | 0.89x |
| FBZ 1 | 42.7% | 1.10x |
| FBZ 2 | 0.0% | 1.00x |
| ICZ 1 | 30.0% | 2.18x |
| ICZ 2 | 0.0% | 1.00x |
| LBZ 1 | 23.6% | 1.68x |
| LBZ 2 | 27.0% | 1.00x |
| MHZ 1 | 31.2% | 5.74x |
| MHZ 2 | 28.2% | 3.40x |
| SOZ 1 | 6.4% | 1.02x |
| SOZ 2 | 20.6% | 1.20x |
| LRZ 1 | 29.8% | 1.67x |
| ALZ 1 | 11.3% | 1.23x |
| BPZ 1 | 15.5% | 2.52x |
| DPZ 1 | 46.3% | 5.73x |
| CGZ 1 | 52.2% | 9.63x |
| EMZ 1 | 52.2% | 9.63x |
| Gumball 1 | 5.5% | 1.00x |
| Pachinko 1 | 41.4% | 1.71x |
| Slots 1 | 19.9% | 3.08x |
| LRZ3 2 | 0.0% | 1.00x |
| DEZ3 2 | 36.3% | 4.24x |

These are geometric work counts at source resolution, not measured Dreamcast frame-rate improvements. The AIZ2 sample reduces plane area by about 26% with approximately 1.1 times as many plane rectangles. Other scenes have different tradeoffs, so the increased geometry and CPU preparation cost must be judged with hardware footage. The new native-resolution build is the primary GPU-load comparison; the automatic-resolution build retains the old output choice for comparison.

The tile-atlas/page replacement remains an offline feasibility experiment. It is not enabled here because its higher geometry counts have not yet justified a production replacement.
