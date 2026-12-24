# R40: compile current user Lava Reef audio fixes

Full forced SH-4 rebuild from the current port source, including the user
continuous-effect refresh takeover, PSG3/noise hardware ownership and
loop-first preload changes described in SFX_STORE_R36.md. Uses the rebuilt
disc/sfx/store.s3s without regenerating or changing playback code.

Universal /pc-/cd-/sd asset support, VMU loading protection and BIOS/LCD
artwork, native 240p PVR path, operator overlays and hidden Y-toggle HUD
retained. CONT_SFX=1, MUSIC=prerender, SFX=prerender, STREAM_GUARD=1, LTO=1.

Outputs: s3k-dc-r40-lrz-audio.elf, s3k-dc-hud-r40-lrz-audio.cdi.
CDI uses -N (unpadded), includes the complete disc/ tree and sfx_extra,
and is built using the corrected zero-inode-safe packager from R39.

Host SFX store check passed: 77 resident handles, 2836 per-bank hardware
requests, 373 cross-bank on-demand requests, 1699 loads, generic loops OK,
peak AICA usage 1799776 bytes within the 1800000-byte budget.
Hardware listening/performance remains to be tested with this executable.

Final validation: all 200 source asset files match their CDI paths, sizes
and SHA-256 hashes (including store.s3s and all 80 sfx_extra files);
118 structured audio assets pass; ELF initialized segments match the raw
boot binary. Full hashes: hosttest/r40-artifacts.json.
