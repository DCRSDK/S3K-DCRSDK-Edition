# R42: user SFX_STORE_R37 FM-tail fixes

Read SFX_STORE_R37.md and performed a full forced SH-4 rebuild of current
sources. Includes silencing frozen FM channels when hardware loop ownership
ends and the 60-frame limit on unowned, key-off release tails with sampled
music. No gameplay or audio code changes made while building.

LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1. Universal /pc-/cd-/sd assets,
VMU fixes/art and A+B+X+Y+Start exit retained. CDI remains unpadded (-N).

Fresh host build of stuck_tail_check.c against current bank and actual
SMPS/YM/PSG/audio sources: all 172 effect IDs swept in zone 09 (Lava Reef);
no effect leaves an FM channel live after it ends. This build independently
reran Lava Reef only; the user's notes document their wider zone sweep.

CDI includes full disc tree, including current store.s3s and sfx_extra.
Existing structured-audio and whole-disc path/hash checks passed; boot
initialized segments match the ELF. Hardware listening/FPS testing pending.
Hashes and input fingerprints: hosttest/r42-artifacts.json.
