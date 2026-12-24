# R50: corrected LRZ vertex submission, shimmer on

Read updated RENDER_CHANGES_R41.md and fully rebuilt current sources with
LRZ_SHIMMER=1. Includes the user's fix replacing pvr_vertbuf_tail/written
(which needs an unconfigured DMA buffer) with aligned, batched pvr_prim
submission, up to 128 quads per call. No implementation edits made during
this build. Earlier R48/R49 submission paths are superseded for testing.

Fresh present_direct_check passed: 400 frames, 650101 quads, byte-identical
headers/vertices/order; current stub checks real 32-byte KOS headers,
32-byte-multiple submissions and no vertbuf access.

Flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1 LRZ_SHIMMER=1. Original shimmer
retained; no shimmer-off variant built in this turn. R46 audio cleanup,
VMU handling/art, Competition PVR and universal asset roots retained.

Outputs: s3k-dc-r50-lrz-submitfix.elf;
s3k-dc-hud-r50-lrz-submitfix.cdi (unpadded -N);
s3k-dc-r50-dcload-full.zip (all assets, no launcher).
Hardware LRZ boss-load stability and performance testing pending.
