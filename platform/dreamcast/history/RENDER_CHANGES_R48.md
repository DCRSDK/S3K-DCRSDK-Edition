# R48: RENDER_CHANGES_R41 rendering changes, shimmer retained

Read the updated RENDER_CHANGES_R41.md and fully rebuilt current user
sources. The zone-16 dispatcher fast path was reverted by the user; this
build uses their current plane shared-run and direct vertex submission
optimizations. No implementation changes made while building.

Explicit LRZ_SHIMMER=1: original 0/1-pixel heat-haze effect retained. User
will test this version first. Only build LRZ_SHIMMER=0 if the user reports
remaining slowdown under this already-authorized follow-up.

Other flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1. R46 audio cleanup,
VMU handling/artwork, Competition PVR, universal asset roots and loader
exit retained. HUD hidden by default; Y toggles.

Fresh direct-presenter host check passed: 400 randomized frames, 650101
quads, byte-identical PVR headers, vertices and ordering. The user's notes
document their separate scene/reference tests. Hardware timing pending.

Outputs: s3k-dc-r48-lrz-render.elf; s3k-dc-hud-r48-lrz-render.cdi (-N);
s3k-dc-r48-dcload-full.zip (complete assets, no launcher).
