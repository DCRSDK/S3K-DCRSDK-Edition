# Continuous-range SFX rendered to ADPCM (assets only, not wired in)

The 93 bank entries marked "dynamic/multitrack/long/unresolved" are all IDs BC-DF (DC excluded): 35 effects. tools/build_sfx.c refuses that range by design. On a single request each one ends naturally (15-198 frames); objects sustain them by re-requesting. They now have ADPCM stems in **disc/sfx_extra/**, separate from disc/sfx. No current bank, packaging step or runtime file reads that directory.

## Tools
- tools/render_sfx_extra.c: actual translated SMPS + YM/PSG; `probe` and per-track isolated `stem` rendering, optional re-request period and native render rate.
- tools/build_sfx_extra.py `<render_sfx_extra> <wav2adpcm> [ids]`: per stem, a one-shot (`XX-tN-oneshot.adp`) and an attack + sustain loop template (`XX-tN-loop.adp`, re-request every 8 frames, 8 ms seam crossfade, request-to-note delay removed as in R33). Loop points/rates/codec SNR/SHA-256 are in sfx_extra_manifest.json. Resumable by ID list.
- tools/assess_sfx_capacity.py `[--loop-only]`: capacity against the 1.8 MB AICA budget and main RAM.

Toolchain check: the Linux builds of build_sfx.c and KOS master wav2adpcm reproduced 10 shipped stems (incl. 31.5 kHz and 26.8 kHz ones) byte-for-byte.

## Assessment
| | one-shot + loop | loop only (R33 style) |
|---|---|---|
| Extra unique bytes | 1,545,472 | 609,536 |
| Main-RAM store, every stem | 4.07 MiB | 3.17 MiB |
| Banks over 1.8 MB | 13 / 26 | 2 / 26 (zone09 +85,344; zone16 +21,536) |

The loop templates play from the attack, so (as BD/BE in R33) one asset can serve single and refreshed requests if the runtime stops it on the driver's track flags. zone09 and zone16 are also the banks that already dropped 66/93/A4 for budget; with a global resident pool plus a RAM-backed stage region they fit without dropping anything.

## Loop quality (automatic seam score; listening required)
- Clean: BC BF C3 C7 C8 C9 CA D2 D5 D7 D8 D9 DA.
- Audible risk: BD C0 C1 C4 CB CD D0 D1 D3 D4 D6.
- Poor: BE C2 C5 C6 CC CE CF DB DD DE DF. Track 6 (PSG noise: C2 CE CF D1 DB DD DE DF) is aperiodic, so waveform seam scores overstate the problem; listen before rejecting. BE matches R33's finding; keep R33's state-matched aizloops.s3l asset for BD/BE.
- DB, DD, DE and DF render identically (deduplicated in the totals).

Not done: runtime playback, hardware listening, per-effect tuning of the poor seams.
