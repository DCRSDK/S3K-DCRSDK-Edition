# Dropdash Dreamcast R58: FBZ grab sprite and credits

Read updated DROPDASH_PORT.md. Full forced build of current local sources
and headers, including origins_assets.c frame C8 using sheet cell 171 for
the FBZ2 spider-crane Super/Hyper grab, and GOLD LIGHTNING after TONGARA
in DCRSDK end credits. Original credits unchanged. No implementation
changes made during packaging; original platform/dreamcast untouched.

Defaults retained: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
PROF=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1
LRZ_SHIMMER=0 AUDIO=on DEBUG=0. Full current disc assets included.

Outputs: s3k-dc-dropdash-r58.elf; s3k-dc-dropdash-r58.cdi (unpadded -N);
s3k-dc-dropdash-r58-dcload-full.zip (complete assets, no launcher).
User notes document their gameplay, credits-preview and Origins PVR tests;
these full runs were not repeated during packaging. Hardware test pending.
