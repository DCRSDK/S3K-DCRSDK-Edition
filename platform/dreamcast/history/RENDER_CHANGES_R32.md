# R32: revert rejected FM lookup

Hardware capture 2026-10-19 14-49-12.mp4 and user feedback reject R31's FM output lookup: the airship rumble is distorted and performance has not improved. Sampled HUD windows show approximately 13-15 ms audio and 35-44 fps during the affected section. These are reporting-window averages, not a per-frame trace.

Restored src/ym2612.c byte-for-byte from hosttest/ym2612-r30.c (SHA-256 27bbc67a769100ead3f6436189bf0fcfc0841a9637f4d80ef55a3f02a93af6af). Removed the generated FM lookup build dependency. The rejected implementation is archived as hosttest/ym2612-r31-rejected.c; unused generator/header files are retained for investigation. Host PCM equivalence in R31 did not establish correct behaviour on Dreamcast hardware; the cause of that discrepancy is not established.

Retains R31's separately verified score-results/signpost dispatcher shortcut. Renderer, native 240p, ADPCM banks, hidden HUD with Y toggle and unpadded CDI (-N) are unchanged. No new airship performance gain is claimed. Continuous Large Ship (BD) and Robotnik Siren (BE) effects still require software synthesis; faithful hardware playback needs their refresh-controlled loops and release behaviour preserved.

Build validation: SH-4 LTO build and unpadded CDI succeeded; all 116 packaged audio files verified byte-for-byte. Artifact size and SHA-256 recorded in hosttest/r32-artifacts.json. Hardware retest remains necessary.
