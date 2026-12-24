# R49: LRZ_SHIMMER=0 comparison build

Same source and assets as R48, rebuilt explicitly with LRZ_SHIMMER=0.
The heat-haze 0/1-pixel wobble is suppressed only in the zone-16 boss
rendering path, reducing its quad load. This deliberately changes that
visual effect; the default shimmer-on R48 artifacts remain available.

Other settings unchanged: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1
HUD=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1.
R46 audio cleanup, dispatcher correctness fix, Competition PVR, VMU
handling/art and universal asset roots retained. Y toggles the HUD;
A+B+X+Y+Start returns to the loader.

Outputs: s3k-dc-r49-lrz-noshimmer.elf,
s3k-dc-hud-r49-lrz-noshimmer.cdi (unpadded -N),
s3k-dc-r49-dcload-full.zip (complete assets, no launcher).
Hardware bomb-sequence frame-rate comparison against R48 pending.
