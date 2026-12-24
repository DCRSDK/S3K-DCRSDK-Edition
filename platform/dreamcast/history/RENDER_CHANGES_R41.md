# R41: Lava Reef boss lava-floor sequence (zone $16 only)

Also: R40 (zone $16 dispatcher fast path) reverted - logic was not the cost (hosttest/r40-reverted/).

## Hardware finding (2026-10-27 capture)
Bomb sequence 43-47 fps: LOG 3-4 ms and AUD 0.3 ms unchanged; DRAW 12.4-13.3 ms (bands B 5.7-6.0 vs 0.6-0.9), UP 4.7-5.0 ms (vs 0.8), GPU 4.5 ms (vs 3.1).
Cause: LRZ3_BackgroundEvent boss phase = column VScroll (sloped lava BG, 20 columns) x per-line H scroll wobble (AIZ2_SOZ1_LRZ3_FGDeformDelta, 0/1 px on both planes) -> ~1,600 plane quads a frame instead of ~240. B is building them; UP is mostly submitting them (s3k_pvr_present_draw: 4 pvr_prim calls per quad, list rescanned per layer).

## Changes (active only while Current_zone == $16; set in pvr_present.c)
- pvr_render.c emit_plane_shared_runs: line runs (H scroll + split) are identical for every column, so they are computed once per plane and reused for all 20 columns. Same quads, same order.
- pvr_present.c emit_quads_direct: plane quads bucketed by layer once and staged in a 32-byte-aligned buffer and submitted with pvr_prim() 128 quads per call, instead of one pvr_prim per vertex. Same headers, vertices and order.

## Crash fix (LRZ2 boss load)
The first R41 build wrote into pvr_vertbuf_tail(). The port never calls pvr_set_vertbuf, so there is no DMA vertex buffer, and the first frame with zone $16 shared runs crashed on both LRZ_SHIMMER settings. emit_quads_direct now uses the store-queue path via batched pvr_prim. hosttest/present_direct_check.c asserts 32-byte-multiple sizes and that vertbuf is never touched; the host stub's pvr_poly_hdr_t is padded to KOS's real 32 bytes.
- Opt-in fallback, make LRZ_SHIMMER=0: ignores the 0/1 px wobble in that path (quads 1,587 -> 244). Not pixel-exact; default build keeps the shimmer.

## Verification (host)
- Synthetic boss phase (real zone $16 frame + the event's column slope and ROM wobble table, S3K_LRZBOSS): bands 0.058 -> 0.037 ms (-38%), identical quads, 0 reference mismatches; LRZ_SHIMMER=0: 0.004 ms, 244 quads.
- hosttest/present_direct_check.c: 400 randomized frames, 650,101 quads: PVR command stream byte-identical with the direct path on/off.
- Zone $16 auto-run and idle (3,300 frames each), AIZ1, presenter check: 0 mismatches / pass.
- Not measurable on host: SH-4 cost of pvr_prim vs direct writes; the real arena (host input cannot get through the descent). Hardware HUD decides; if still short of 60 fps, LRZ_SHIMMER=0.
