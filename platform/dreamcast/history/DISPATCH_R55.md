# R55: Angel Island dispatch fast path

Hardware capture (AIZ1 full run, 18 Nov): dips to 40-55 fps with LOG 7-12 ms; HUD OBJ line: 2251E 3.4-4.1 ms
(N16-18), 1FC24 2.9 ms, 2BF5A 2.1-2.9 ms (act 2 / results), ALL 6-10 ms. ~225 us per call = the full
172-handler scan for shared codes.

## Cause
Since the 17 November sync, `objects_common_shared.inc` lists 2,109 codes. `tools/audit_dispatch_shared.py`
follows each handler's calls into other files, and the LRZ3 (5), MHZ (3) and LBZ cutscene handlers call back
into the dispatcher, so every code `objects_common.c` and the level handlers mention counts as theirs. Host
profile (S3K_ZONE 0000/0001, 4,000 frames each): 18-19 full scans a frame in AIZ1, every hot code claimed
by chain entry 171, s3k_level_objects_call.

## Change (zone $00 only)
`src/lrz3_dispatch.inc`: `aiz_direct_codes[]`, 29 codes (100+ full scans in the host runs, all claimed by
s3k_level_objects_call), offered to that handler first when Current_zone is $00, any callback. If it
declines, the normal full scan runs. Zone $16's pairs are unchanged; other zones unchanged.

## Verification (host, per-frame FNV-1a of game RAM, old vs new dispatcher)
Identical on: AIZ1 4,000 frames (run + jumps), AIZ2 4,000 (run + jumps), AIZ1 idle 3,000, AIZ2 left/right +
jumps 3,500, real boot path 3,500 (title, attract demo).

## Not addressed here
The same over-wide shared list affects every zone. A general fix would be in the audit (not counting a
handler's call back into the dispatcher as a claim); that changes dispatch everywhere, so it is left for a
decision. Separate draw cost at the AIZ1 act end (results card, act 2 title): DRAW 12-14 ms, sprites 5-9 ms.

# R57: Hydrocity, and the rest of Angel Island
Hardware (18 Nov): HCZ1 LOG 13-21 ms at the water walls / geysers that launch the player out of the tunnels:
loc_301DE 13.4 ms over 54 calls (geyser debris, objects_hcz_zone.c water_wall_301de), plus the fans. AIZ2's
end: Obj_AIZ2_BG_Tree_Move ($5068A) 3.5 ms N15; act clear animals ($868B6) 2.2 ms N9.
* `hcz_direct_codes[]` (zone $01, 29 codes) from HCZ1/HCZ2 runs and warps to the three HCZ1 water walls
  ($0A00,$580 / $19B0,$7F0 / $2F50,$6F0, from the ROM's object layout, object $3B); all claimed by entry 171.
* AIZ list grows to 52: AIZ2's bombing run, burning background trees and boss (warp to $4700) and $868B6 (not
  reached on host; same competing handlers as the rest). Obj_Wait ($8488A) left out: other zones' handlers claim it.
* Per-frame RAM hash, old vs new: HCZ1 at each water wall (3 x 1,300), HCZ1 run 3,000, HCZ2 run 3,000, AIZ2
  bombing run + boss 3,600, AIZ2 run 3,000, AIZ1 run 3,000 / 2,500: all identical.
