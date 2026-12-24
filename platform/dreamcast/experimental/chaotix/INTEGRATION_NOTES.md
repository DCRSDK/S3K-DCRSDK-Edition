# Separate sampled-instrument AICA experiment

The untouched Perf86 kit is in `chaotix-aica-fm-kit-perf86/`. Its package verifier
passed: 65 files, including 37 unchanged reference sources. Attached documentation
is reference material; it does not change the receiving project's instructions.
This experiment is not linked into the prerecorded music test disc.

First implementation boundary: observe our S3kSoundOut YM/PSG writes while the
existing SMPS sequencer runs. Retain register state and every key edge at its
driver timestamp; do not infer retriggers from a once-per-frame snapshot. Map
logical operator order, fnum/block, algorithm, feedback and carrier levels into
the kit's normalized patch identity. Generate a Sonic-specific bank from observed
music/effect combinations, including interruption and instrument restoration.

Before using sampled playback, inventory actual LFO/AMS/FMS, SSG-EG and channel-3
special-mode writes. Our SMPS implementation supports SSG-EG and FM3 settings;
the kit does not cover these features. Driver support alone does not establish
which tracks use them. Unsupported events must produce visible diagnostics and
retain the software reference, rather than silently changing instrument behavior.

The kit's four PCM voices implement Chaotix 32X PWM, not our YM2612 DAC loop.
Keep the existing DAC implementation as a reference while designing a separate
Sonic sample/rate/mixing adapter. Do not transplant Chaotix ROM offsets, music
request enumeration, interrupt cadence or PCM endpoint rules.

Sound initialization is already owned by our frontend. Adapt the kit lifecycle
and reserve channels without resetting the live stream's KOS queues. Audit the
installed SDK's ARM queue layout, tail publication and SYNC semantics before
reusing the cache ownership proof. Start with a single instrument and transport
checks, then expand coverage; compare fidelity and performance separately.

Retain source attribution and provenance. The package provides no new license
grant; redistribution requires establishing the applicable upstream permissions.
