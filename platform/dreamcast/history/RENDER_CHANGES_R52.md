# R52: user Q<id> logging HUD changes

Full forced rebuild of current sources with the user's syn_req_id
telemetry and Q%02X display when no live SFX track diagnostic takes
precedence. No product code edits made while building.

Host hud_check.c updated to assert the new Q78 output (including byte-mask
formatting), and to distinguish header commands from vertex commands now
that the presenter stub header has KOS's real 32-byte size. Current HUD
bounds, timing text, dirty tracking, edge toggle, hidden updates and both
video-size checks pass.

Settings retained from R51: LRZ_SHIMMER=0 CONT_SFX=1 HUD=1 LTO=1
MODE=native RENDER=pvr PVR_OPERATORS=1 STREAM_GUARD=1 MUSIC=prerender
SFX=prerender. Corrected batched pvr_prim submission and R46 music-state
cleanup retained; universal /pc-/cd-/sd assets and VMU fixes/art included.

Outputs: s3k-dc-r52-hud-q.elf; s3k-dc-hud-r52-hud-q.cdi (-N);
s3k-dc-r52-dcload-full.zip (complete assets, no launcher).
Hardware HUD readings remain to be tested by the user.
