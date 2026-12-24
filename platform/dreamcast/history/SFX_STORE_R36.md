# R36: Lava Reef continuous-effect dips

## Hardware finding (2026-10-23 capture, LRZ Act 1)
Dip windows show AUD 10-16 ms with logic 3-5 ms and GPU ~3 ms; 60 fps windows show AUD 0.3-1 ms. Live synthesis was running continuously.

## Cause (reproduced on host with the real SMPS driver, hosttest/continuous_lrz_check.c)
1. If a continuous effect's loop template was not resident at its first request, the effect started on live synthesis. Every later request is a same-id refresh (objects call Play_SFX every 16 frames), and R35 only armed hardware on a new start, so synthesis ran for as long as the object kept refreshing. Lava Reef is zone09, the one bank whose stems exceed the stage region; its loops were last in the preload order.
2. C2 (FlamethrowerLoud, LRZ flamethrowers) and the other PSG-noise continuous effects had no hardware path.

## Changes
- sfx_bank.c: a refresh of a continuous effect that is still synthesized, with all its tracks active and templates now resident, moves to hardware without touching driver state (the template restarts from its attack once).
- continuous_sfx.inc: track 6 (PSG3 + noise) loops. Ownership mutes PSG3 tone/noise in software through a psg_write hook (as FM uses the channel mask); volume follows the track's 2 dB PSG steps. Ownership arrays cover all 7 SFX tracks; BD/BE path unchanged.
- tools/build_sfx_store.py: PSG loop templates included (C2 CE CF D1 DB DD DE DF); each bank preloads its continuous loops before one-shots.

## Verification (host)
- continuous_lrz_check (zones 09, 16, 0b, 01): C0 C2 CC D5 D7 D3 DA at the objects' 16-frame cadence: hardware owns 600/600 frames, synthesis on only on request frames (38/600). With every AICA load failing during the zone preload and first request, the effect is taken over at the next refresh (frame 16; R35: never). Driver control RAM matches an unmodified native run on every frame.
- sfx_store_check (ASan/UBSan), continuous_check (R33, 23 schedules / 16,900 frames), spin_state_check, sfx_bank_check: pass.

Rebuild disc/sfx/store.s3s (already rebuilt) and the CDI with CONT_SFX=1. Listening needed for the PSG loops (automatic seam scores were poor; noise is aperiodic).
