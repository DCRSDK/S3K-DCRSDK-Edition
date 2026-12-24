# R34: memoised stage-handler chain in the level object dispatcher

## Problem
Hardware HUD captures (R27-R30) show game logic reaching 7-13 ms in heavy windows (ring spills, breakables, results). `s3k_level_object_call` (src/objects_common.c) offered every object code to 172 stage handlers (ICZ, LBZ, bonus, LRZ, SSZ, SOZ, DEZ, FBZ, MHZ, CNZ ...) in sequence; common and AIZ objects are only claimed by the *last* entry, `s3k_level_objects_call`. That is ~172 calls per object per frame before any game work. R29/R30 shortcut a handful of codes; this generalises it.

## Change (port-local; shared s3k-c/src untouched)
- The chain is now a table in its original order, each entry tagged `pure` or not, plus its original error-propagation form (`if(*handled)` vs `if(result!=S3K_OK||*handled)`).
- `pure`: the handler's claim depends on the code alone. Classified by `tools/audit_dispatch_chain.py`: 115 pure, 57 impure. Anything with a state-dependent claim (Obj_Wait continuation checks, `o[44]` tests, `kind!=0`, delegation, early declines) is conservatively impure.
- A 2048-entry per-code cache stores the index of the first claimer. On a hit, pure entries before it are skipped (proven to decline); impure entries still run in original order; if an impure cached claimer declines, the original scan continues from the next entry. Errors abort exactly as before. Unclaimed codes are cached too, so they go straight to the final generic switch.
- AIZ/common object: 172 handler calls -> 58 (57 impure checks + the claimer). `S3K_DISPATCH_REFERENCE` restores the full linear scan.

## Validation
`hosttest/dispatch_chain_check.c`: new dispatcher vs the untouched R33 dispatcher (`hosttest/r34-backup/objects_common-r33.c`, built with `-Ds3k_level_object_call=s3k_level_object_call_reference` and `objcopy --keep-global-symbol`). 2,901 code constants from src x randomised zone/act, object bytes, continuation pointers (o+48/o+52 set to real codes) and o[44]; cache persists across all trials so warm hits see differing states. 348,120 checks over 3 seeds: identical result, handled flag and full RAM, 0 mismatches. Host gcc -O1 on Linux.

Not yet done: SH-4 LTO build (no DreamSDK in this environment), the 40 stage-start/600-frame regression, and hardware timing. No fps gain is claimed until the console HUD shows it.

Build: make -j4 LTO=1 MODE=native RENDER=pvr HUD=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1 CDI=s3k-dc-hud-r34-dispatch.cdi cdi
When re-syncing src from upstream, re-run tools/audit_dispatch_chain.py and regenerate the table if the handler chain changes.

## Windows/DreamSDK verification — 21 October 2026

Reviewed the cache miss/hit paths, error propagation, wrapper signatures and table ordering against the preserved R33 chain. The audit helper originally still expected the pre-table production layout and wrote /tmp/chain.json; updated that helper to read the preserved reference after conversion, accept a portable output path and compare the audited entries directly with the production table. Production dispatcher code was not changed.

The SH-4 LTO build and unpadded (-N) CDI succeeded. Named outputs: s3k-dc-r34-dispatch.elf and s3k-dc-hud-r34-dispatch.cdi. All 117 packaged audio files, the complete scrambled boot executable and the complete ROM payload verify byte-for-byte. Linked text/data/BSS total 10,824,516 bytes (ELF file includes debug information). Artifact sizes and SHA-256 values are in hosttest/r34-artifacts.json.

Fresh Windows host compilation: dispatcher fixture compares 9,183 current source/header constants, eight rounds and three seeds (1, 341, 987): 220,392 comparisons, zero result/handled/RAM mismatches. The cache remains warm through each seed's cases. The fixture uses a NULL sound bus; it is not a complete IO trace proof.

Forty stage/act starts through up to 600 frames each: 23,516 frames, identical game-state hashes, native/fallback decisions and stop outcomes versus the original R33 dispatcher linked against the same completed translation. Zero rendered pixel mismatches. Thirty-nine samples finish 600 frames; Ending act 1 stops at the same existing unmapped address after 116 frames in both builds. These are stage-start samples, not complete playthroughs. Hardware performance and audio listening remain pending.

Build command used the configuration above plus TARGET=s3k-dc-r34-dispatch.elf BOOTBIN=s3k-dc-r34-dispatch.bin to provide matching named ELF/binary artifacts. HUD remains hidden by default and available with Y. Current AICA-loop/prerendered audio and the completed translation are included.

PVR follow-up: a second stage-start run with the production column-VScroll setting has zero fallback frames across all 40 samples. The original reference comparison deliberately used the same host defaults on both dispatchers; its identical state hashes remain valid. Blue Sphere independently refuses 554/600 frames due to shadow/highlight operators, with at most 580 operator pixels per frame. See PVR_COVERAGE_R34.md. The diagnostic harness changes are not part of the game ELF.
