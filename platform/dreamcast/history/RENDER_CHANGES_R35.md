# R35: sparse PVR shadow/highlight operators for Blue Sphere

## Result and implementation

The default 600-frame Blue Sphere sample now renders 600 native PVR frames, zero fallback frames and zero indexed-pixel mismatches against src/preview.c. R34 rendered 46 and fell back for 554. The game-state hash remains 86c418643e6feab8. The same 284,366 operator-owned pixels are resolved; the maximum is 580 pixels in one frame. They coalesce to at most 78 rectangles per frame, including vertical merges. Peak combined layer/rectangle pressure is 27 polygons on one 16x16 logical picture cell in that sample (not a hardware OPB measurement).

The existing SAT pass retains first-sprite ownership, including invisible low-priority sprites and zero-X masking. At an operator pixel only, pvr_operators.inc samples the two underlying planes/backdrop using the current scroll, full-window and raster-split VSRAM state, applies the reference's shadow/highlight index operation, and resolves it through the appropriate CRAM palette. Contiguous equal-colour/index pixels become opaque flat rectangles at a depth above the normal scene layers and below the HUD. The reference applies operators regardless of their own sprite priority; the overlay deliberately preserves that rule.

The presenter uses the existing flat-colour punch-through header and direct vertex colours. No new texture, texture upload, palette bank or resource fence is introduced. Ordinary sprite pixels keep the existing indexed texture path. Vertically merged rectangles cannot cross a colour change or change of reference index. A 1,024-rectangle cap and the existing total 3,200-quad budget retain software fallback for excessive demand; malformed chains and other unsupported VDP states keep their fallbacks.

PVR_OPERATORS=1 opts into the new runtime flag and has a distinct frontend build tag. Default-off remains available as a control. The R35 disc explicitly enables it. R34's dispatcher caching, native 240p, LTO, prerendered music/SFX and AICA continuous effects are retained. HUD is hidden by default; Y toggles it. The existing R34 ELF and CDI hashes are unchanged. Pre-change renderer/presenter/frontend/Makefile and host harness files are in hosttest/r35-backup/.

## Validation

- Eight initial special-stage layouts plus two constructed turning/jumping input runs: 4,997 presented frames, zero fallback frames or pixel/colour mismatches. Ten distinct game-state hashes. Five of the straight samples and both input runs exit the stage normally before their frame limits; these are not full completions.
- 256 targeted operator scenes / 72,064 owned pixels, all accepted: operator overlap, earlier normal sprites, high/low plane and sprite priority, zero-X masking, flipped sprite art, full window, column and line scrolling, CRAM/VSRAM/SAT raster splits. Additional checkerboard case exceeds the rectangle cap and safely refuses; subsequent ordinary frame clears the overlay.
- Random VDP tests: 2,878 normal and 3,000 column-scroll cases, zero pixel mismatches (unrelated unsupported states may refuse).
- 40 regular stage/act starts: 23,516 frames, state hashes/render decisions/stop results match R34's production-column-scroll baseline; zero fallback frames or pixel mismatches. Ending act 1 stops after the same existing unmapped source path at frame 116. Not a complete stage-playthrough audit.
- Real boot/Data Select: 1,000 native frames, zero mismatches; 352 visible Data Select frames.
- Presenter mock checks verify operator colour, foreground depth, and exact 320x240/640x480 placement, alongside existing palette/texture ownership and refused-frame upload fixtures.
- SH-4 LTO build passed. Largest reported individual stack frame remains 3,408 bytes. Linked text/data/BSS total 10,840,772 bytes; this is not a call-chain stack or peak heap proof.
- All 117 audio payloads and the complete scrambled boot/ROM payloads verify in the unpadded CDI. Sizes/hashes are recorded in hosttest/r35-artifacts.json.

Physical Dreamcast performance, pixel coverage at rectangle edges and visual/audio acceptance remain pending. Host equivalence is not a hardware timing result.

## Build

make -j4 LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1 TARGET=s3k-dc-r35-bluesphere.elf BOOTBIN=s3k-dc-r35-bluesphere.bin CDI=s3k-dc-hud-r35-bluesphere.cdi cdi

The CDI command retains -N. Audio assets were not regenerated or changed.

## Relevant host checks

S3K_PVR_OPERATORS=1 enables the overlay in hosttest/pvr-r35.exe; S3K_PVR_COLUMNS=1 matches the shipping column-scroll setting. Commands: operators; fuzz 1000; columns 1000; special-stage disc/Sonic3K.md 600; data-select disc/Sonic3K.md. S3K_SPECIAL_LAYOUT=0..7 chooses the initial special-stage layout; S3K_SPECIAL_TURNS=1 supplies the documented constructed input sequence. Logs/manifests are in hosttest/blue-layouts-r35.json, hosttest/states-r35.json and the associated r35 logs. The render harness also checks each direct-colour rectangle against the independent reference colour conversion.
