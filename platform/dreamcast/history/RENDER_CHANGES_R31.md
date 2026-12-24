# R31: exact live FM output lookup and results dispatch

## R30 footage

Recording 2026-10-19 14-02-58.mp4, duration 340.33 seconds. Overview contact sheets sample every three seconds. An additional 51 one-second HUD samples cover 243–294 seconds, spanning the airship and the background-Eggman approach. These are HUD reporting-window averages, not per-frame traces.

Act 1 traversal is largely near 60 fps. Act 1 score tally reports roughly 50–52 fps with logic about 6–7 ms, CPU rendering about 10 ms, and sprite composition about 5–6 ms.

During the Act 2 airship the HUD shows audio about 11.3–12.8 ms, logic about 2.6–4.6 ms and CPU rendering about 4.7–6.4 ms; sampled rates span roughly 42–49 fps. Near the background Eggman sequence, audio stays around 11 ms while rendering rises to about 9–10.6 ms, with sampled lows about 34–37 fps. Audio falls again when the approach finishes. Software rendering fallback stays zero in these sampled windows.

Source and manifest explain a relevant contributor: the battleship requests effect BD (Large Ship) every sixteenth frame, and the background ship requests BE (Robotnik Siren) on the same cadence. Both are marked hardware=false in the AIZ bank, so they use software synthesis. BD occupies two FM stems, BE one. They have SMPS refresh-controlled sustain loops; BD has a multi-step release fade. They cannot be replaced faithfully by simply replaying a finite one-shot every request. R31 does not offload these effects or claim to remove their full cost.

## Changes

The live FM output calculation now uses a generated 64x256 uint16 quarter-wave lookup (32 KiB) for the lower six attenuation bits. The upper attenuation bits become an unsigned right shift. This is an exact factorization of the previous log-sine/exponent calculation, including the silent cutoff; phase reflection/sign are unchanged. It does not alter pitch, envelopes, voice algorithms, chip clocks, sample rate, loop behaviour or effect duration. The lookup is generated from the existing fixed audio tables and is regenerated when those tables change. S3K_YM_OUTPUT_REFERENCE selects the original formula for host comparison. Physical SH-4 speed gain is unmeasured; the larger lookup can affect cache behaviour.

The score-results/signpost module's existing code entries now use a direct route before the long unrelated stage-handler chain, extending the port-local R29/R30 dispatcher shortcut. The original handlers, object iteration order and state updates are retained. Sprite composition itself is unchanged, so tally graphics can remain a substantial cost.

The established renderer, native 240p, prerendered ADPCM audio banks, hidden HUD/Y toggle and unpadded CDI (-N) remain. The atlas experiment stays isolated and is not promoted. R30's disc remains available for comparison.

## Validation

Generator exhaustively checks 262,144 quarter-wave/attenuation combinations against the original integer formula; sign/reflection use the original operations. The live audio comparison compiles both formula and lookup versions with host LTO and runs 6,300 frames with 252 requests, including all 172 SFX request IDs plus sustained BD/BE refresh sequences and interruptions. PCM SHA-256 is identical: d16c794b5f7ff1e16ef7344f5cbf91e991aceab0b9368aefec7fdc0acbcedcf0. This establishes host output equivalence, not a hardware performance result.

Results-dispatch fixture: 98,794 constructed RAM/result/handled comparisons match the original ordered dispatcher; IO write counts and ordered address/value hashes match as well. It includes multiple object variants and working/unmapped IO contexts, not a full captured results sequence.

Forty stage/act starts, 17,101 frames: exact cumulative game/VDP state hashes, native/fallback decisions, stop conditions and pixel comparisons match R30. Twenty-six starts reach 600 frames; fourteen stop at existing unmapped translation paths. Not full playthrough coverage.

The SH-4 LTO build succeeds and all 116 packaged audio asset headers/sample payloads verify byte-for-byte. Artifact size/hash are in hosttest/r31-artifacts.json. The continuous SFX AICA offload and remaining sprite-composition cost are still open.
