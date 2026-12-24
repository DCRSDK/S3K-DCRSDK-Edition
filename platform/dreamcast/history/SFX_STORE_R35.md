# R35: SFX store — resident AICA pool, RAM-backed stage region, generic continuous loops

## Layout
| Where | What | Size |
|---|---|---|
| AICA, resident (never unloaded) | stems in every zone bank; every stem of B1/73/5D; CC/D3/DA/D0 loop templates | 77 stems, 1,175,680 B |
| AICA, stage region | current bank's stems in priority order, then its continuous loops; anything else on first request (LRU eviction of idle stems) | 624,320 B (minus 172,032 for R33 aizloops in AIZ) |
| Main RAM | every non-resident stem (bonus/Blue Sphere included), plus bank/entry tables | 2,016,000 B pool + ~0.38 MB tables |

BD/BE keep R33's aizloops.s3l assets and start conditions unchanged. One-shot versions of the continuous effects are not used. PSG-noise continuous effects (C2 CE CF D1 DB DD DE DF) stay on live synthesis.

All stage banks except zone09 (712 KB) and zone16 (648 KB) preload completely; those copy their remainder on first request. Zone changes no longer read the disc for SFX and no longer need the 1.8 MB transient load buffer. Start-up reads the 3.57 MB store once (estimated ~2 s at the measured ROM read rate; not measured).

## Files
- disc/sfx/store.s3s — built by tools/build_sfx_store.py from the unchanged .s3f banks + disc/sfx_extra loop templates (sfx_store_manifest.json).
- sfx_store.inc — store loading, resident upload, stage preload, on-demand copy (98 KB/frame cap, then the request plays live and retries), LRU eviction that never touches a stem still playing (per-channel tracking; 20 ms grace after STOP; loops pinned while owned; stems acquired this frame pinned).
- sfx_bank.c — uses the store when store.s3s is present; otherwise the R33 .s3f path, unchanged.
- continuous_sfx.inc — R33 path for BD/BE; generic path for store loops on SFX tracks 0/1 (FM3/FM4): starts on the update the track becomes active, volume relative to the template's recorded track volume, same refresh/interrupt/pause/stop semantics.
- Effects a bank never expected borrow their rows from another bank (same stems) instead of falling back to synthesis.

## Verification (host)
- hosttest/sfx_store_check.c (`make -C hosttest sfx-store`), ASan+UBSan: 2,836 per-bank and 373 cross-bank hardware requests, peak 1,799,776 AICA bytes, resident stems never unloaded, no eviction of a playing or looping stem, generic loop start/refresh/stop, PSG effect stays live. It found and fixed: same-effect stem eviction during its own readiness check; stems kept busy after their channel was replaced.
- R33 continuous native comparison (23 schedules / 16,900 frames) passes on the new code with identical BD/BE play counts; spindash state (1,000 frames) passes; legacy .s3f bank test passes.
- sfx_bank_check.c had not linked since R33 (missing play_ex/asset-root stubs); stubs added, verified identical on the R33 source.

Not done: SH-4 build (no DreamSDK here), hardware listening, loop seam tuning, boot-time measurement. disc/sfx_extra is inside disc/ and will be packaged onto the CDI (1.8 MB, unused at runtime); move it out of disc/ if unwanted and point build_sfx_store.py at the new path.

Build: make -j4 LTO=1 MODE=native RENDER=pvr HUD=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1 CDI=s3k-dc-hud-r35-sfxstore.cdi cdi
(CONT_SFX=1 is required for the continuous loops; one-shots use the store either way.)
