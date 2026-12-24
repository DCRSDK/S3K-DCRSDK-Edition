# R39: user SFX store edits, full rebuild and complete asset packaging

Built current user code without changing SFX playback logic. Forced full SH-4
LTO rebuild to include all edited sources and headers. Native PVR rendering,
operator overlays, continuous SFX, prerendered music/SFX, hidden toggleable HUD,
VMU fixes/artwork and universal /pc-/cd-/sd audio selection retained.

Outputs: s3k-dc-r39-sfxstore.elf and s3k-dc-hud-r39-sfxstore.cdi (unpadded -N).
All disc/ files included: 91 music files, 28 sfx files (including store.s3s),
80 sfx_extra ADPCM files, and the ROM. Raw ADPCM source files were not modified.

Host SFX store check passed: 77 resident handles, 2836 per-bank requests,
373 cross-bank on-demand requests, 1639 loads, peak AICA 1799776 bytes within
1800000-byte limit, generic loops passed. Hardware performance/listening pending.

Packaging defect fixed locally: stock Windows mkdcdisc/libisofs merged distinct
same-size files, initially corrupting 28 sfx_extra entries. The corrected local
builder assigns serial IDs to file streams when stat reports zero inode IDs.
It also checks burn-source creation errors. Compiled with _FILE_OFFSET_BITS=64.
Local source: hosttest/mkdcdisc-source, upstream commit
 a871e6d147212a4c50615513b4ccfbfb0212fb1e
from https://github.com/Mark65537/mkdcdisc ; build_local.py reproduces the build.
Corrected executable: tools/mkdcdisc-safe.exe. The Makefile selects it when
present (MKDCDISC can override), and now verifies every disc file by Joliet
path, length and SHA-256 so same-size aliasing cannot silently pass again.

Verification: every packaged source byte matched (200 files total,185368157
bytes); 118 structured audio packages also passed the existing audio check;
raw boot binary matches initialized ELF segments, with BSS omitted.
Hashes and source fingerprints: hosttest/r39-artifacts.json.
