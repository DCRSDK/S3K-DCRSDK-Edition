# Dropdash Dreamcast R57: latest synced gameplay fixes

Read updated DROPDASH_PORT.md. Full forced build of current local src/ and
include/. Includes edition selector, DCRSDK Sonic Big Arm fight and music
30 request, AIZ1 hollow-tree art restoration and ICZ2 bungee height fix.
Existing AICA audio backend retained; expanded software SFX bank was not
imported. No implementation changes made during packaging.

Defaults retained: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
PROF=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1
LRZ_SHIMMER=0 AUDIO=on DEBUG=0. Original port untouched; R56 retained.

Music 30-00.s3p confirmed present and included with all current assets.
User notes report setpiece, Big Arm, Origins/peelout and PVR test results;
these full gameplay runs were not repeated during this build.
Hardware verification of new gameplay changes remains pending.

Outputs: s3k-dc-dropdash-r57.elf; s3k-dc-dropdash-r57.cdi (-N);
s3k-dc-dropdash-r57-dcload-full.zip (complete current disc tree, no launcher).
