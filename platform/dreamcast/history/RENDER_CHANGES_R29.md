# R29: direct shared platform/fragment dispatch

## R28 footage

Recording 2026-10-19 13-20-27(1).mp4, duration 183.4 seconds. Inspected 183 one-second samples across all ten scene sheets in hosttest/r28-scenes-*.jpg. Reporting-window averages cannot isolate the exact frame that spawned a fragment. Dips remain in traversal, breakable/collapsing areas, transitions and results. No sampled window shows software fallback.

Around 92 seconds, the HUD reports about 51.5 fps, logic 7.8 ms, CPU rendering 8.4 ms, upload/presentation 2.5 ms, sprite phase 4.2 ms and GPU 5.3 ms. Around 145 seconds during the Act 1/2 transition, shared sprite load remains high. In Act 2, roughly 152–153 seconds shows about 54.8–51.2 fps with logic 8.5–9.1 ms and sprite 3.2–3.6 ms. Thus there is CPU logic work to address as well as sprite composition. These scene samples show correlation, not a proof that a single subsystem causes every collapse hitch.

## Change

The local Dreamcast copy of objects_common.c previously sent each shared platform or debris routine through a long ordered chain of unrelated stage dispatchers before reaching objects_level -> objects_aiz -> objects_platforms / objects_hcz_misc.

An initial switch now routes the 28 existing platform-group entries and eight shared bridge entries directly to their original module handlers. No caching, dynamic registration, altered allocation or object iteration order. The same routines perform all fragment spawning, movement, timers, collision and draw-bucket insertion. Unlisted and future codes retain the existing ordered fallback. S3K_DISPATCH_REFERENCE disables the shortcut for host comparison.

This is a port-local optimization, not a rewrite of upstream translation logic. When refreshing the port's local source copy, preserve the shortcut or reapply it after comparing module routes. Newly translated routes remain reachable through the original fallback.

## Validation

Forty stage/act starts, 17,101 frames: exact cumulative game RAM, VDP VRAM, CRAM, VSRAM and register hashes match the original dispatcher baseline. Pixel oracle checks have zero mismatches. Twenty-six starts reach 600 frames; fourteen stop at existing unmapped translation paths. Not full playthrough coverage.

A copy of the original ordered dispatcher (hosttest/dispatch_reference.c) is linked beside the new one. Six collapse wait/fall routines, 24 zone values and eight constructed object variants produce 11,328 matching RAM/result/handled comparisons over up to 16 consecutive updates. All 36 shortcut entries under the same constructed matrix produce 82,478 matching comparisons. These are synthetic states, not complete event captures; they test routing equivalence and do not establish hardware speed.

The SH-4 LTO build succeeds and the unpadded CDI verifies all 116 audio asset headers/sample payloads byte-for-byte. Native 240p, R28 upload batching, R27 sprite composition, ADPCM audio and hidden HUD with Y toggle are retained. No 60 fps guarantee: hardware gain remains to be measured.

## Remaining Chaotix ideas

Read-only reference: C:/Users/super/Downloads/VM Transfer/chaotix-re/dc/md_sprites.c and dc/md_sprites_pvr.inc.

The reference publishes owned small sprite-piece buffers, retains them through presentation, stores 4-bit piece patterns in a GPU atlas, and avoids uploading unchanged per-index patterns. It draws pieces in reverse SAT order within each priority band and masks only cross-priority low-before-high intersections. This avoids composing every sprite into a screen-space bitmap each frame.

A separate Sonic sprite-piece experiment is the strongest remaining renderer candidate for debris-heavy events. It would need Sonic-specific tests for mixed priority, zero-X masking, sprite raster splits, palette operators, capacity overflow and GPU texture lifetime. More piece polygons and overlap-mask work may offset some savings, so measure both sparse and crowded scenes rather than assuming it wins. Existing plane atlas probes already found a large geometry increase, which is why a wholesale per-tile plane rewrite remains lower priority.
