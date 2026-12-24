# R47: DISPATCH_R40 Lava Reef boss fast path

Read DISPATCH_R40.md and fully rebuilt the user's current source. Includes
the zone-16-only lrz3_dispatch.inc fast path for the nine profiled code and
callback pairs. Unmatched pairs and direct-handler declines retain the
normal dispatcher path. No implementation changes made during packaging.

Current dispatcher chain audit passed. The user's notes report original
full-scan equivalence on scripted/idle zone-16 runs and the FBZ2 sub-boss;
those gameplay runs were not repeated during this build. The lava-floor
bomb sequence remains a hardware test target; inspect HUD LOG there.

Flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1. R46 music-transition reset retained,
along with Competition PVR, VMU fixes/artwork, universal /pc-/cd-/sd audio
assets and A+B+X+Y+Start exit. HUD default hidden, Y toggles.

Outputs: s3k-dc-r47-lrz-dispatch.elf, s3k-dc-hud-r47-lrz-dispatch.cdi (-N),
s3k-dc-r47-dcload-full.zip. Full current asset tree included, including
sfx/store.s3s and all sfx_extra assets. Hardware performance confirmation
pending. Input/artifact hashes: hosttest/r47-artifacts.json.
