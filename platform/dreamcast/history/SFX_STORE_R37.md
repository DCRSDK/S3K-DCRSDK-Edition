# R37: frozen FM tails kept synthesis on (Lava Reef dips)

R36 HUD capture: every dip window reads `SYN ~45 R0 A0 P0 C~45` - synthesis ran because an FM channel counted as live with no SFX track, no request, no DAC or PSG.

Cause (hosttest/stuck_tail_check.c sweeps every effect id through the real driver and bank): after D3/D5 (lava fall) played on their hardware loops, FM3/FM4 stayed live forever. While hardware owned them the software channels were masked, so their envelopes froze mid-note (key off, release, att ~532). A1 showed the same through a very slow native release. Natively the music driver reclaims the channel after an SFX; with music on the AICA nothing does, so one inaudible frozen envelope kept per-sample synthesis on until that channel was keyed again. Lava falls are everywhere in LRZ1.

Fix:
- continuous_sfx.inc: when hardware ownership of FM track 0/1 ends, the software channel (muted throughout) is left silent instead of frozen.
- sfx_bank.c: with music on the AICA, an FM channel with no SFX track, key off and releasing for 60 frames is silenced. Normal release tails (well under 1 s) are kept; near-infinite ones end as the music driver would end them natively.

Verification: stuck-tail sweep (all 172 ids) in zones 00, 01, 09, 0b, 16, 18: none left live (zone 09 before: A1, D3, D5). R33 continuous comparison, LRZ continuous, store (ASan/UBSan), legacy bank and spindash tests pass. Driver control RAM is untouched (only software YM envelope state changes).
