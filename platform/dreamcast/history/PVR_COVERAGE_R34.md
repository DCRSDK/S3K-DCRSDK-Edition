# PVR coverage review after R34 — 21 October 2026

The R34 test ELF and CDI are complete. The following investigation does not change their rendering implementation.

## Production configuration matters

Dreamcast s3k_dreamcast.c enables s3k_pvr_column_scroll. The host harness previously left it off in ordinary level/special-stage runs. Added an S3K_PVR_COLUMNS environment override to the harness so the stage audit can use the shipping setting without changing the synthetic tests' defaults. Added operator-pixel coverage reporting for targeted cost assessment. The older summary's operator frame counter does not count these level-present refusals correctly; use the explicit refusal-by-cause lines and coverage figures below.

All forty stage/act starts (up to 600 frames) with S3K_PVR_COLUMNS=1: 23,516 frames, zero PVR refusals and zero rendered pixel mismatches. The Ending act 1 source path stops at the existing unmapped address after 116 frames; the other 39 samples reach 600. Sky Sanctuary act 2 and Gumball no longer refuse when the production column-scroll setting is used. This is stage-start coverage, not proof of full-stage or all-mode support. Data Select, competition menus, continue, credits and later setpieces are not all exercised by this matrix.

## Blue Sphere

Special-stage run, 600 frames, production column scrolling enabled:
- 46 native frames; 554 refused frames.
- Every refusal is S3K_PVR_REFUSE_OPERATOR (palette-3 sprite colours 14/15 in shadow/highlight mode).
- 284,366 operator pixels over the whole run; maximum 580 pixels in one frame (0.81% of a 320x224 picture).
- Current full software composition on refused frames matches the reference (zero wrong frames), so this is a performance limitation rather than the old off-screen presentation bug.

Logs: hosttest/blue-sphere-r34-production.log and hosttest/pvr-coverage-r34.json.

## Next implementation target

Keep PVR plane/sprite rendering and resolve only the small operator footprint, instead of refusing the complete frame. An exact-colour operator overlay is a promising approach: determine the underlying plane/backdrop index at each first-owned SAT operator pixel, apply the reference's shadow/highlight index rule, and submit the resulting opaque colour over that pixel. Reuse dirty-region uploads and alternating texture ownership. A direct-colour overlay avoids consuming or reinterpreting the existing palette banks.

Correctness requirements: retain first-SAT-pixel ownership and X=0 masking; match the reference's operator behaviour even for low-priority operator sprites; use the correct raster-split CRAM/VSRAM state; preserve shadow/normal/highlight intensity and backdrop colours; keep ordinary levels' fast sprite path untouched. Verify overlapping sprites, plane priority, palette changes, water splits and alternating GPU texture sets before shipping a separate PVR test build. Ordinary colour blending alone is not an established exact replacement for these index operations.

The measured footprint makes this substantially narrower than converting the entire Blue Sphere renderer. Hardware timing and visual acceptance are still necessary. No new operator implementation is included in R34.
