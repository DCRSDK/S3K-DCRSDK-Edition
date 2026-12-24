# R46: restore the native stop boundary when sampled music changes

Report: HPZ Eggman theme sounds wrong/restarts; subsequent SSZ has persistent
half-speed gameplay and music/SFX. User confirms direct Data Select -> SSZ
runs at full speed. R45 FBZ2 dispatcher fix remains unchanged.

Source finding: native smps.c zPlayMusic calls zStopAllSound for ordinary
songs. The sampled music interceptor consumed the request and reset tempo,
but did not clear existing live sequencer/chip/SFX state unless changing
from software fallback. This allowed prior state to survive music changes.

music_control.c now requests a live-driver reset after each successful
ordinary sampled music start. The 1-up interrupt remains an exception.
Before that reset, s3k_dreamcast.c stops all resident hardware SFX/loops via
s3k_sfx_bank_stop_all, clearing spin and tail-age bookkeeping. Existing
reset code preserves pending sound mailboxes and pause flag. Assets and
loop metadata are unchanged. No global same-ID request suppression added:
native requests can legitimately restart a song.

Checks run:
- Music control tests: switching, pause, 1-up restore, tempo, fades, fallback
  and new reset boundaries passed.
- Controlled actual-driver transition test: seed a keyed FM operator plus
  PSG output, start HPZ's scene music 2E, play GravityMachine SFX 78, then
  start SSZ music 15. New code clears old FM/PSG/DAC/SFX ownership at each
  ordinary song boundary and leaves synthesis idle between effects. Old
  music_control.c fails the exact same stale-channel assertion at f120.
- Clean SSZ host audio probe: music 15 sampled, synthesis idle between SFX.
- SFX store check passed: 77 resident handles; peak 1799776 AICA bytes.

Limits: the exact user-played HPZ cutscene -> SSZ path and audible track
restart were not reproduced end-to-end. Host music probe uses a validated
header/cursor sink, not a physical AICA music stream; a clean controlled
transition is not proof that all reported symptoms are resolved. This is
a hardware test build for a verified missing cleanup, requiring retest
through that scene. No SSZ renderer optimization was made.

Retained flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1.
Backups: hosttest/r46-backup. Original R45 artifacts preserved.
