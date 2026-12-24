# R51: corrected LRZ submission, shimmer off

Clean forced rebuild of the same corrected renderer source as R50, with
LRZ_SHIMMER=0. Includes the aligned batched pvr_prim crash fix; it does not
use the unconfigured DMA vertex buffer. Only the zone-16 heat-haze wobble
is suppressed, deliberately changing that effect to reduce plane quads.

Other flags retained: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1. Sources and store
assets checked against R50 fingerprints before packaging.

Outputs: s3k-dc-r51-lrz-noshimmer.elf,
s3k-dc-hud-r51-lrz-noshimmer.cdi (unpadded -N),
s3k-dc-r51-dcload-full.zip (complete assets, no launcher).
R50 remains the shimmer-on comparison. Hardware performance test pending.
