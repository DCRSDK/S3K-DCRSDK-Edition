# R44: fresh build of current user fixes

Full forced SH-4 rebuild from current sources, including the latest edited
src/objects_common.c. No gameplay, rendering or audio implementation changes
made while producing these artifacts.

Flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1. Retains universal /pc-/cd-/sd asset
selection, Competition PVR, frozen FM-tail fixes, VMU artwork and raw-package
save handling, plus A+B+X+Y+Start return to loader.

Current dispatcher audit passed: 172 entries, 112 pure, current table order,
purity flags and error propagation match source analysis. Recorded as
hosttest/dispatch-chain-audit-r44.json. Hardware gameplay testing pending.

Outputs: s3k-dc-r44.elf, s3k-dc-hud-r44.cdi (unpadded -N), and complete
s3k-dc-r44-dcload-full.zip without a launcher. Package the entire current
disc tree, including sfx/store.s3s and sfx_extra, with path/hash verification.
