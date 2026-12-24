# Sonic sampled-instrument AICA experiment

This directory is a separate experiment. The game and its prerecorded music/SFX
backend do not link these files. The Perf86 kit is unchanged and its package
verifier still passes (65 files, 37 original reference sources).

## V8 fixed timeline and percussion isolation (current default)

The user reported improved but still flat bass drum in V7. The isolated host
waveform proof does not establish combined FM/DAC playback fidelity. Audit found
that FM's independent origin slews/rebases could change its alignment with DAC,
and DAC underrun zero-fill retained late audio, permanently moving its timeline.
Neither was proved to cause this specific listening report.

V8 pins FM's origin for the audition and maps its timestamps to the installed
KOS DAC pitch encoding (32000 requested -> FNS1486/base22050, ~31998.34 actual Hz).
No independent FM clock recovery moves subsequent beats. Late FM commands remain
visible in the existing counters. DAC underruns advance the consumed timeline
through the silent span and discard corresponding late producer samples, so a
gap cannot delay all subsequent percussion. Overrun handling and hardware startup
phase are not independently validated; counters remain visible.

Up mutes sampled FM/PSG while keeping the actual song/percussion running; Down
restores the full mix. Changes retain the ~160ms queued playback delay. Reference
DAC gain, crossover and resampling remain unchanged; no EQ or bass boost is used.
The solo control is a listening diagnostic, not a claim of corrected bass timbre.

Host callback fixtures retain exact PCM ordering: a scheduled 80ms producer stall
has no gaps; a scheduled 220ms stall inserts 5918 silent frames and discards exactly
5918 late frames, returning to the correct source position. These fixtures are
not general hardware stall guarantees. Timestamp conversion is checked over
20 minutes; the 1,902,696-command subset coverage check still passes. Emulator
performance, alignment and bass-drum listening acceptance remain pending.

## V7 DAC waveform correction

The user confirmed that extra gain did not cure flat/crackly percussion. V7
restores reference gain and replaces direct event-held PCM with the DAC-only
native ~53.267 kHz crossover and linear resampling stages. The Sonic driver is
advanced before every 32 kHz output sample, matching the reference's ordering;
integer sample/cycle fractions retain the sequencer's 60 Hz cadence. No FM or
PSG software synthesis is used. This increases driver-call frequency; SH4 time
and emulator listening quality still require measurement.

`dac_wave_compare.c` runs one real driver with parallel audition and full native
YM DAC-only captures. A separate silent reference subtracts the idle crossover
baseline, including pan changes; unused FM channels are explicitly panned off.
The initial 28% diagnostic was invalid because it included their idle offsets.
The corrected 640,000-frame comparison covers AIZ, Data Select, pause/resume,
and left/right/both panning: V6 relative RMS error is 6.8423%; V7 is 0.004446%,
with at most one PCM-unit rounding difference. See `dac-wave-report.json`.
This proves the controlled host waveform result, not hardware stream fidelity.
V5's dedicated worker/buffering and on-screen underrun counters remain intact.

## V6 percussion balance audition

The user reported that V5 improved breakup but percussion still lacked punch.
No erroneous attenuation was demonstrated: its nominal DAC scale matches the
software reference before the latter's ladder and resampling behavior. V6 is a
listening calibration, not a claim of recovered transient fidelity. It starts
DAC gain at 2x (+6.02 dB), with up/down selecting 100%, 150%, 200%, or 300%.
100% restores V5's nominal level; FM/PSG gain and all source samples are unchanged.
Gain changes apply at the producer event boundary, preserving queued PCM. The
largest DAC-only magnitude is 9,216 at 3x; summed AICA output clipping has not
been measured. If louder percussion is still flat, gain alone is insufficient.
Gate/pan/rate/gain fixtures pass 224,000 frames, with actual SMPS driver state
and buffering/order checks retained. Emulator listening acceptance is pending.

## V5 DAC buffering revision

V4 booted for the user, but percussion was reported crackly/broken up. That does
not establish the exact cause. Its 32 ms hardware buffer was serviced by the FM
upload consumer, so slow sample preparation could block DAC service. V5 uses a
dedicated 1 ms polling worker and a 128 ms hardware buffer. Both PCM leading
silence and FM/PSG timestamp lead now use the same 706 ARM ticks (~160 ms); this
intentionally adds audition latency rather than pre-filling missing audio or
delaying percussion alone. Independent clock slew/drift remains a limitation.

The production ring/callback passes 163,840 stereo frames of exact ordering,
full SDK-style byte-count prefill, and an 80 ms simulated producer stall with
zero underruns/overruns. This is a host transport test, not Dreamcast timing
validation. The DAC timestamp/gate/pan and actual SMPS tests still pass.
Every five seconds the display now reports DAC underrun/overrun counts. No DAC
gain, resampling or FM timbre changes are included in this revision, so the
listening test can assess the buffering change specifically.

## V4 startup revision

The user's V3 screen stopped at `bank discovery`, before DAC startup or input
polling. The exact failed operation is not confirmed. V4 embeds the same 212,980
byte full-resolution subset in the executable, bypassing ISO bank discovery,
allocation and reads. ROM loading still uses the already working aligned reader.
The bank is parsed through a read-only memory stream. Failed bank initialization
now prints an on-screen error; DAC stream startup has its own stage marker.
This is a targeted bypass, not proof of the original disc failure's cause.
The embedded bytes and full raw boot payload were checked against the packaged
CDI. Emulator/console startup and listening acceptance remain pending.

## V3 audio changes (also in V4)

`sonic-aica-audition-r3.cdi` uses a full-resolution **subset** bank: AIZ (01),
Data Select (2F), ring (33), and jump (62). X/Y choose the two songs; left/right
toggle between them; A/B play ring/jump. Start exits. Other songs are deliberately
unavailable with this bank. The full-resolution pool is 123,216 bytes (113 zones,
434 loops); this is a fidelity comparison, not full-game coverage.

V2's extra sample decimation substantially damaged the fitted ring waveforms:
the three zones' relative squared errors were 19.23%, 19.92%, and 72.42%, versus
1.31%, 1.44%, and 11.02% at full resolution. These measure fit against the kit's
source synth, not accuracy against a console. Independent kit/core spectral
comparisons are in `tone-core-report.json`. Frequency conversion agrees with the
project YM core formula; no global pitch multiplier has been justified. Patch
changes still restart loops, a known source of sustained-note discontinuities.

V3 restores Sonic percussion by streaming the actual native SMPS DAC register
writes at their original cycle timestamps into 32 kHz stereo PCM. Sample rates,
delta decoding and mixed samples remain the Sonic driver's responsibility.
The SH4 performs sample-and-hold conversion and stream submission, without FM
or PSG software synthesis. This path does not yet reproduce the reference YM
ladder correction or its native-rate resampling filter.

The staged transport allocates only its 28 FM/PSG channels, leaving two channels
for DAC playback. All share the existing stock KOS sound initialization. The DAC
starts with the same 176-tick (~40 ms) initial lead as FM/PSG; subsequent FM clock
slews and real hardware drift are not yet compensated in the DAC stream. Logs
report DAC underruns/overruns and queue depth for the listening test. The common
3/8 Sonic mixer gain is applied to FM/PSG as well as DAC, before control rounding.

Validation: 160,000 DAC gate/pan/rate fixture frames; 20 seconds each of actual
AIZ and Data Select with ring and pause/resume (1,280,231 frames total), unchanged
driver RAM and cycle counts against the unobserved driver. The full subset passed
1,902,696 controller commands with no missing patches, using the staged gain
adapter. DreamSDK compilation and unpadded `-N` CDI build passed. This is not a
claim of emulator/hardware listening validation or full-game performance.

`sonic_observer.c` adapts real Sonic SMPS YM2612/PSG register writes to the kit's
semantic inputs. It forwards writes to an optional software reference unchanged.
It publishes every key edge at its Z80-cycle timestamp, including off/on edges at
the same timestamp, and groups ordinary setup writes until the next edge or an
explicit driver-publication boundary. It maps physical YM register slots to
logical operators, derives algorithm carriers, and uses the kit's exact carrier
normalization and pitch groups. PSG input comes from actual latch/data writes.
There is no Chaotix sequence parser or ROM address in this adapter.

The adapter reports hardware LFO, SSG envelopes, channel-three special/CSM mode,
partial operator key masks, and DAC use. A receiving backend must retain software
or reject unsupported FM features. The standalone audition rejects those FM
features; V2 counted/muted DAC, while V3 streams it separately. PSG level balance
uses the Sonic reference's 4096 peak-to-peak level before
final mixer gain. Hardware output balance still needs listening calibration.

## Current evidence

- Unit checks cover same-cycle key edges, repeated-key non-retrigger behavior,
  logical operators, silent carrier normalization, PSG latches and feature flags.
- Optional reference forwarding produced exactly the original 320,000 stereo
  samples, Z80 RAM and driver cycle positions across AIZ, ring/jump, speed shoes,
  pause/resume and Data Select.
- Initial inventory: 1,797 normalized instrument/pitch zones, 1,104,173 driver
  publications. It runs music IDs 01–32 for 7,200 refreshes each and SFX 33–DF
  independently and interrupting AIZ/Data Select. It also exercises pause/resume
  and tempo changes. Isolated DC is credits music; it is not queued as an effect
  over background music. This is measured scenario coverage, not exhaustive
  gameplay coverage or proof that every long track completed a loop.
- No LFO/SSG/FM3/partial-key flags occurred in that survey. DAC was the only
  unsupported path observed. Isolated SFX 33–BB emitted no DAC writes.
- SFX 33–BB: 106 single-track, 24 two-track, five three-track and two four-track
  effects. Ring 33 uses FM channel five (mask 0x10). The generated layout CSV
  includes per-effect maximum track count and touched FM/PSG masks.
- Compact bank: 1,797 patches, 7,082 independent waveform loops, 1,473,649-byte
  compressed pool, 2,902,821 bytes total. Every decoded loop matches the
  independent precompression bytes. The real kit controller completed all
  inventory scenarios with no missing patches and 53,114,808 checked monotonic,
  bounded commands (742,051 waveform starts).

The original-resolution full Sonic bank exceeded the original loader's 2 MiB
compressed-pool bound (2,502,957 bytes). That build correctly failed; the bound was
not raised. `build_sonic_bank.py --compact` is an explicit fidelity experiment:
low/mid-register loops use one extra step of waveform decimation, retaining four
periods, the existing four-layer fit, envelope measurements and pitch. High
registers retain the existing 64-sample minimum. The asset report and
`SONIC_VARIANT.txt` identify this variant. Compare it by listening; generation
and codec checks cannot establish fidelity.

## Standalone audition

Revision 2 replaces ROM and bank disc reads with aligned 128 KiB requests.
Its artifact is `sonic-aica-audition-r2.cdi` to distinguish the retest from the
initial audition.
The bank is parsed through a memory stream after bulk loading; its temporary
copy is freed before AICA sample allocation. The production kit decoder and
transport behavior remain unchanged. `stage_transport.py` produces a checked
I/O-only source adaptation under `build/`; the supplied kit is still untouched.
Startup stage/timing messages appear on screen and in the emulator serial log.
SDK/transport diagnostics remain on serial rather than being hidden by a global
framebuffer debug-device selection. The original audition stopped displaying
progress during loading; these changes are ready for another emulator test,
and do not establish the original stall's complete cause without that test.

`sonic_audition.c` links the original kit bank loader, voice controller and AICA
transport to the Sonic driver. AICA plays/pitches/mixes the instrument loops;
there is no software FM/PSG sample mixer in this target. The driver still runs
its actual DAC state machine, whose output is counted and muted. Native
22050-count event time comes from absolute Z80 cycles, and the producer runs at
60 refreshes per second independently of video synchronization. A consumer
thread submits the kit's timestamped KOS commands.

Controller: A ring, B jump, X AIZ, Y Data Select, left/right selects music, Start
exits. V3's screen explicitly identifies the subset and DAC percussion. This
target owns sound initialization and 30 channels, and disables ARM playback before releasing
sample memory. Do not copy that ownership into the running game. Integration
with a DAC stream needs channel reservation and an owned-channel stop/drain path
that does not disable the other stream.

The installed SDK was checked: command queue 0x10000, response queue 0x18000,
clock 0x21000 at 4410 Hz, 24-word channel packets, CHAN processing before queue-tail
publication, and delayed START followed by SYNC. The transport cache proof still
depends on those sizes and semantics. The standalone target compiled with the
installed DreamSDK. No emulator or physical Dreamcast playback result is claimed.

## Rebuild

Use a host GCC with `-O2 -std=c11 -I../../include` from the port directory.

- Observer unit: `observer_check.c sonic_observer.c -lm`.
- Inventory: `sonic_inventory.c sonic_observer.c` plus
  `src/smps.c src/core.c src/kosinski.c` from the port root.
  Run `sonic-inventory.exe disc/Sonic3K.md OUTPUT.bin 7200 > OUTPUT.csv`.
- Reference equivalence: `observer_equivalence.c sonic_observer.c` plus
  `src/host_audio.c src/audio_mix.c src/ym2612.c src/psg.c src/smps.c src/core.c
  src/kosinski.c -lm`, then pass the local ROM path.
- Bank: use Python with NumPy and supply the local liblz4 DLL and host compiler:
  `build_sonic_bank.py --inventory OUTPUT.bin --work-dir NEW_DIRECTORY
  --compact --cc GCC_PATH --lz4 LZ4_DLL_PATH`. The work directory must be new.
  The wrapper stages copies and applies checked Windows portability edits.
  It does not edit the kit. Windows host checks do not claim sanitizer coverage.
- Controller check: `controller_check.c sonic_observer.c`, the original kit's
  `sample_bank.c sample_voices.c`, and port `src/smps.c src/core.c src/kosinski.c`,
  with include paths for the kit's `reference/src` and `reference/dc`, then pass
  the ROM and generated bank paths. This exercises all inventory scenarios
  against the real kit controller and checks monotonic bounded commands.
- DreamSDK: source its usual KOS environment, change to this directory, then
  `make all` or `make cdi`. `BANK=...` selects another compatible bank. The
  default is the V3 full-resolution subset bank. ROM and generated assets stay
  local and are ignored by Git.

Before game integration: validate Sonic DAC/percussion synchronization; compare instrument tone,
releases, pitch-zone restarts, PSG aliasing and output gain; expand interruption
coverage; budget game heap and AICA channels; verify queue behavior and speed in
the emulator and on hardware. The kit's release-register approximation is a
candidate behavior to evaluate for Sonic, not an already approved Sonic result.
Preserve the kit's provenance and notices; its packaging supplies no new license
grant. See the original `PROVENANCE.md` and `SOURCE_PROVENANCE.json`.
