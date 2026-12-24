# R39: FBZ2 sub-boss — rumble through the lasers, Robotnik never runs off

## Cause: the R34 dispatcher cache (port-only), not the translation
fbz_fd_boss.c is identical to the shared translation. R34's cache skips chain handlers it classified as deciding on the object code alone. s3k_fbz_fd_call (and six others: lbz_final2, ddz_zb, fbz_fa, fbz_fb, fbz_fc_badnik, mhz_md) claims shared framework codes - Obj_Wait $8488A, Wait_Draw, Wait_FadeToLevelMusic - only when the object's callback is its own, and otherwise `break`s to its decline. The R34 classifier only looked at `handled` assignments, missed that path and marked them pure. Once another object's Obj_Wait was cached against a later handler, the boss's own waits were routed past s3k_fbz_fd_call. Host reproduction: slot b250 (Obj_Wait, callback $702D6, the barrier/laser sequence controller spawned from loc_70220) stays in Obj_Wait forever with the R34 cache, from frame 1297 of the scene; with the original scan it finishes and the sequence continues. How far it breaks depends on what the cache saw earlier in play, which is why hardware got as far as Robotnik never leaving.

## Fix (src/objects_common.c, port copy)
1. Codes more than one handler (or the dispatcher tail) can claim are never cached: they take the original full scan every call. tools/audit_dispatch_shared.py scans each chain handler's source (and delegates), resolving #define/enum names through all headers: 684 shared codes (Obj_Wait has 14 possible owners), generated into src/objects_common_shared.inc.
2. The seven break-then-decline handlers are classified state-dependent (always run in order).
Single-owner codes keep the cache, so the R34 speed-up remains for the bulk of objects.

## Verification (host)
- FBZ2 sub-boss scene (cold start Act 2, player under the boss), 6,000 frames: per-frame game-RAM hash identical to the original full-scan dispatcher; Robotnik enters loc_700EA at frame 3408 in both. R34/R38 cache: diverges at frame 1297 (stuck Obj_Wait).
- Every act ($00-$17, both acts), auto-run input: per-frame RAM hash identical to the full scan on all compared frames (about 100,000).
- Randomized dispatch check against the untouched R33 dispatcher: 116,040 checks, 0 mismatches.

Re-run tools/audit_dispatch_shared.py (then tools/audit_dispatch_chain.py) after any source sync.
Harness additions (pvr_test.c): S3K_WARP, S3K_HASHLOG, S3K_FIND_CODE, S3K_OBJ_RANGE, S3K_AUTORUN_EVERY.
