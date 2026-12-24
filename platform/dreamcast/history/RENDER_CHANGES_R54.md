# R54: R53 capture-driven LRZ dispatcher fast-path restoration

Read the updated RENDER_CHANGES_R53.md, including its capture result and
restored R40 fast path. Full forced build of the current user's sources;
no gameplay/render/audio implementation changes made during packaging.

src/lrz3_dispatch.inc is included again and listed as an objects_common.o
dependency. The zone-16-only direct code/callback paths retain full-scan
fallback when declined. Current dispatcher audit and HUD tests pass.
User's earlier per-frame RAM comparison is documented in their notes,
not repeated during this packaging build.

Saved defaults retained: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1
HUD=1 PROF=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1
LRZ_SHIMMER=0 AUDIO=on DEBUG=0. Corrected batched submission, latest
Q/OBJ HUD, R46 audio cleanup, VMU and universal asset roots retained.

The separate early AUD 9.7-11.7 ms windows documented in R53 are not
addressed by the restored dispatcher fast path. Hardware test pending.

Outputs: s3k-dc-r54-lrz-fastpath.elf;
s3k-dc-hud-r54-lrz-fastpath.cdi (unpadded -N);
s3k-dc-r54-dcload-full.zip (complete assets, no launcher).
