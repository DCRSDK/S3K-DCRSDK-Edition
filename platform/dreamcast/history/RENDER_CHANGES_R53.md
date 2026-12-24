# R53: current build defaults and revised object-timing HUD

Set Makefile defaults to the active hardware-test configuration:
LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 PROF=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1 LRZ_SHIMMER=0 AUDIO=on DEBUG=0.
Set .DEFAULT_GOAL=all so plain make builds the full ELF. Updated stale
comments and restored the separately named chaotix-cdi target (an earlier
packager substitution had accidentally renamed it). All flags remain
command-line overridable. BUILD_CURRENT.md documents reproducible commands.

Full forced SH-4 rebuild uses only named output overrides, proving the
build uses the new defaults. Includes the user's latest object-routine
timing HUD additions. No gameplay, renderer or audio changes made here.

HUD host test updated to initialize new object timing fields, cover the
formatted OBJ code/time/call count/total line, and retain Q-id, bounds,
update, toggle and video-size checks. All pass.

Outputs: s3k-dc-r53-hud-defaults.elf;
s3k-dc-hud-r53-hud-defaults.cdi (unpadded -N);
s3k-dc-r53-dcload-full.zip (complete current assets, no launcher).
Hardware HUD readings remain for the user to verify.

## R53 capture result + fix
OBJ readings in the slow windows: 85102 (Obj_FlickerMove) 3.5 ms N16, 83F68 (Obj_BossExplosionAnim) 2.3-3.0 ms N10-12,
ALL 6-10 ms. ~200 us per call = the R39 full 172-handler scan for shared codes, the exact case R40 profiled.
Restored R40's zone-$16-only fast path (src/lrz3_dispatch.inc, from hosttest/r40-reverted; host-verified then by
per-frame RAM hash vs the full scan through the autoscroll ride). Makefile dependency restored.
Separate: some early windows read AUD 9.7-11.7 ms with LOG ~2.4 (top OBJ 792F0/1F45E); not addressed yet.

Hardware (user, 2026-10-28): lead-up holds 59.8-60.1 fps; LOG 1-3.5 ms, OBJ ALL <=2.1 ms, AUD <=1.2 ms (earlier AUD spikes gone).
