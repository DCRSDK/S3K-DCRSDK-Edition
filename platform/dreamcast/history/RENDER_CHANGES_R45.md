# R45: DISPATCH_R39 shared-code cache fix

Read DISPATCH_R39.md and fully rebuilt current SH-4 sources. Includes the
user's no-cache rule for shared object codes and seven additional
state-dependent handlers, retaining single-owner caching.

Audit helper fixes: both scripts previously skipped the seven entries with
expanded R39 explanatory comments. Their regexes now accept those comments.
Chain classification explicitly records the seven documented break-to-decline
handlers as state-dependent. Current table/order/error propagation audit passes.
Regenerated objects_common_shared.inc: current source scan finds 962 shared
codes (4462 mentioned), versus 684 documented in the notes. The final ELF
was rebuilt after regeneration. No other game implementation changes made.
User's broader randomized and FBZ2 scene tests were not rerun in this build.

Flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1. Universal /pc-/cd-/sd assets,
VMU fixes/artwork, Competition PVR and FM-tail fixes retained.

Outputs: s3k-dc-r45-dispatch.elf; s3k-dc-hud-r45-dispatch.cdi (-N);
s3k-dc-r45-dcload-full.zip (complete assets, no launcher).
Checks: 118 structured audio packages; all 200 source asset files compared
by CDI path, length and SHA-256, including store.s3s and all 80 sfx_extra;
boot matches initialized ELF segments; all 203 ZIP entries verified.
Hardware testing remains pending. Hashes: hosttest/r45-artifacts.json.
