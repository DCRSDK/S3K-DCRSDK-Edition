# R30: bouncing-ring dispatch on the established renderer

## Hardware feedback

Reviewed the supplied r29.mp4 (145.58 seconds) and 4bitatlas.mp4 (181.92 seconds). R29 remains the main path. The isolated PAL4 experiment has visible sprite corruption and layering faults on hardware despite its host oracle passing; no experimental renderer code is promoted. Its performance is not a demonstrated improvement over R29.

R29 ring loss around 87–91 seconds is followed by reporting windows near 41–43 fps, logic 12–13 ms, CPU rendering about 8 ms and audio around 0.3–0.4 ms. The readings implicate logic work as a substantial part of this event; they are reporting-window averages, not an isolated per-frame causal trace. Results-screen dips also remain, with sprite composition around 6 ms.

## Change

The two bouncing-ring code addresses now route directly from the port-local level dispatcher to the existing s3k_bouncing_ring routine. Previously every lost ring visited the long unrelated stage-module scan before reaching level -> AIZ -> contact -> ring dispatch. As many as 32 bouncing objects can be active after a spill.

The original route supplies counter zero, which affects the cadence of floor checks; R30 explicitly preserves zero. The original contact path treats S3K_UNMAPPED as unhandled and returns S3K_OK from the outer dispatcher; R30 preserves that behaviour as well. Other failures retain their original result and handled state. Ring counts, collision, gravity, sound, lifespan, animation, allocation and sprite ordering are unchanged. No ring caps or effect reductions.

This extends R29 direct platform dispatch and retains the established renderer, ADPCM audio, native 240p, hidden HUD/Y toggle and unpadded CDI (-N). Hardware timing gain requires retesting. The R29 CDI remains available.

## Validation

Focused ring fixture links the original ordered dispatcher beside the shortcut. Normal/reverse bouncing-ring entries, eight constructed object variants across 24 zone values, and both working/unmapped IO contexts produce 7,008 matching RAM/result/handled comparisons over up to sixteen sequential updates. The fixture includes initialization, bouncing, collection/sparkle and deletion states. IO write counts and ordered address/value hashes also match. These are constructed states, not a full captured ring-loss event.

Forty stage/act starts total 17,101 frames: cumulative game RAM, VRAM, CRAM, VSRAM and register hashes match R29 exactly. Native/fallback decisions, stops and pixel comparisons also match. Twenty-six starts reach 600 frames; fourteen stop at existing unmapped translation paths. Not complete playthrough coverage.

Final SH-4 LTO disc build verifies all 116 audio asset headers and sample payloads byte-for-byte. Artifact size/hash are in hosttest/r30-artifacts.json.
