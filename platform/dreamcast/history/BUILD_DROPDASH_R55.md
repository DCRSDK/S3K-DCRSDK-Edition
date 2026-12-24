# Dropdash Dreamcast build R55

Read DROPDASH_PORT.md and built this separate port directory. Uses local
include/ and src/, including dropdash.c, peelout.c, origins_assets.c and
the Origins-aware ROM accessors. Original platform/dreamcast is untouched.

Clean forced SH-4 build using the copied port's defaults:
LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 PROF=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1 LRZ_SHIMMER=0 AUDIO=on DEBUG=0.
Universal /pc-/cd-/sd assets, VMU fixes/artwork and loader exit retained.

Outputs in this directory: s3k-dc-dropdash-r55.elf,
s3k-dc-dropdash-r55.cdi (unpadded -N), s3k-dc-dropdash-r55-dcload-full.zip.
Includes the complete current disc tree with store.s3s and sfx_extra.
Local BUILD_CURRENT.md shell path corrected to dreamcast-dropdash.

Hardware gameplay and runtime heap headroom remain to be tested. Artifact
hashes, ELF sizes and stack-usage summary: hosttest/r55-artifacts.json.

Validation: SH-4 build and CDI verification passed (all 200 disc asset
files match by path/length/hash; 118 structured audio packages). Boot
binary matches initialized ELF segments; dcload archive verified. The
additional manual host Origins rebuild did not link because its command
omitted vdp_dirty.c; no fresh host regression pass is claimed. Earlier
verification in DROPDASH_PORT.md is the user-provided result.
