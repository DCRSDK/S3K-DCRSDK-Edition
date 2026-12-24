# Whole-game comparison R1

Separate AUDIO=chaotix build of the game with the R17 all-punch-through renderer
and shared-texture completion fence. The prerecorded build and V8 standalone
audition remain available. HUD is hidden by default; Y toggles it. AUD is the main-thread producer time;
background transport/stream worker work is not separately instrumented. Compare
overall frame rate on the same route as well as the AUD column. The lower rows
identify this backend rather than displaying the prerecorded backend's counters.

Uses Sonic SMPS, actual YM register/key publications, sampled FM/PSG on AICA,
and the V8 32 kHz DAC stream. There is no whole-track prerecorded playback and
no software FM synthesis. The compact full-inventory bank covers more gameplay
than the latest full-resolution AIZ/Data Select audition subset, at the cost of
extra waveform decimation in low/mid registers. FM timbre remains approximate.
No new FM waveform correction is included in this comparison.

The V8 fixed audio timeline and ~160ms lead are retained. Long storage waits or
sustained sub-60fps production can exhaust that lead: late commands and missing
DAC audio are possible. Robust shared clock recovery is unfinished. Unsupported
features or missing patches fail explicitly through the game result/serial log;
there is no nearest-patch substitution. This is an experimental comparison,
not an accepted replacement for the prerecorded backend.

The original kit files are unchanged. Generated transport/gain adaptations are
shared with the V8 audition, but the embedded bank object and gameplay lifecycle
are separate. Serial logging avoids the BIOS framebuffer console during play.

Build from the DreamSDK environment, at the port root:

    make RENDER=pvr HUD=1 STREAM_GUARD=1 AUDIO=chaotix MUSIC=0 SFX=live CDI=s3k-dc-chaotix-game-r1.cdi chaotix-cdi

The dedicated disc staging directory contains only the game ROM; the bank is
embedded in the executable. CDI uses -N and binary boot to omit BSS padding.

Validation: SH4 compile/link; full bank controller survey (53,114,808 checked
commands, 742,051 waveform starts, no missing patches). Existing V8 DAC waveform
and buffering fixtures apply to reused DAC code. Whole-game emulator/hardware
playback and speed remain to be tested; host coverage is not proof of gameplay
coverage or audio quality. Native driver, observer and transport notices stay
with their source; see kit PROVENANCE.md and SOURCE_PROVENANCE.json.

The 2,902,821-byte full bank has SHA256
6f76efc54b76a37abf18d5b20aeb5629cd59230b7a812dd0e8890747195b1008.
The game transport borrows its immutable 1,473,649-byte compressed pool directly
from the embedded bank, avoiding another heap copy. Metadata is still loaded by
the original bounded loader. Other transport logic is unchanged from V8. The
linked image uses approximately 4.34 MB text/data and 8.1 MB BSS before runtime
allocations; metadata is about 1.43 MB. Physical hardware memory/runtime validation
is pending.


## R2: transition bank coverage and current renderer

R1's title Start reproduced in the host at frame 628: missing channel 2,
octave 2, group 2, fnum 1084. The actual boot-to-menu run exposed three missing
zones. A wider 50-background by 223-request survey exposed 142 more, including
song replacement, SFX interruption, repeated effects, pause/resume, speed tempo,
fade and replacement during an effect (540 native refreshes per case).

The expanded bank preserves all 1797 original patches/loop indices and appends
145 measured zones: 1942 patches, 7653 loops, 1628650 compressed pool bytes,
3173134 total bytes. SHA256:
660560ca0c622734ecd90697d227df2acfdea56c876873f2e90441a90629740d.
Generation report is in bank-sonic-compact/source/output-game-r2/. The game build
now embeds that bank; the V8 standalone bank is unchanged.

The real sampled controller completed that transition matrix: 476297876 checked
commands, 6323833 waveform starts, no missing patches. Actual game boot, title
Start at 620, Data Select Start at 1100 and subsequent level play completed 3000
frames with native per-sample SMPS stepping, no missing patches or image mismatch.
This measured coverage is substantially broader; it is not an exhaustive proof
of arbitrary gameplay, later translation revisions, or sustained slowdown audio.

R2 also uses the same buffered PVR renderer and native column VScroll as R18,
so compare it with the R18 prerecorded disc. Both use -N and default-hidden HUD.
Build command is the same as R1 with CDI=s3k-dc-chaotix-game-r2.cdi. The R1 bank
size/memory figures above are historical; the borrowed compressed pool remains
zero-copy, with about 1.54 MB metadata for the expanded bank.


## R3: variable Start timing and DAC starvation recovery

Attached R2 Android log identifies another bank miss: channel2, octave2,
group0, fnum813. R2 used a fixed request phase, so it missed other inherited
note pitches. An initial 81-schedule sweep found 40 more zones; a dense
360..1500 sweep found four additional zones after the first expansion. The
final bank also completes all four pitch groups for those observed instrument/
octave families. These extra generated coverage zones are explicitly marked
with zero observation count, not reported as observed gameplay events.

Final bank: 2262 patches, 8814 loops, 1977810 compressed bytes (still under the
unchanged 2MiB bound), 3775586 total bytes. SHA256:
d4437ead2e8a1411618afcbbf7d9e1b6fd936557a6feb4ee3194dba76dca8be6.
Existing patches/wave indices are preserved. Both metadata and pool are borrowed
from the immutable embedded bank after the original loader validates metadata;
temporary metadata allocations are released, avoiding a retained 1.8MB copy.
R3 does not alter the V8 standalone audition or prerecorded R18.

The real boot/DAC producer emits nonzero chant samples (first180 frames:
peak3132, 24111 DAC writes, 96000 output frames). R2's audition-derived policy
advances source time through underflow and drops late samples. Under sustained
sub60fps game production, it can discard subsequent chant/drums indefinitely.
This is a demonstrated failure mode; it is not independently proved to be the
only cause of the user's missing chant in that recording.

Game-only R3 stream keeps source read position at actual samples consumed and
inserts silence without discarding late samples. Future sampled FM command
origin is shifted by the same cumulative PCM gap, converted using actual KOS
quantized stream rate. Already queued/playing FM commands cannot be retimed;
exact transient FM/DAC alignment during a stall is not established. Sustained
slow play can still sound uneven; hardware/emulator listening remains pending.
Periodic serial DAC reports now include inserted silence and source counters.

Production callback fixtures cover 80ms and220ms stalls plus a10second40fps
producer: source sample ordering is retained, zero late sample discard, no ring
overrun. The 220ms case inserts5918 silent frames without losing source audio.
The original long-track/effect controller test passes 53114808 commands.
The dense Start regression is recorded separately after the final bank build.
Build with the same command as R2, CDI=s3k-dc-chaotix-game-r3.cdi.

Final R3 verification: all 1141 Start-input schedules from frames360 through1500 passed against the final bank with real boot and per-sample SMPS/DAC stepping. A separate 3000-frame rendered run with Start399 and Data Select Start1100 passed without missing patches or pixel mismatches. CDI scrambled boot and ROM payload bytes verified. Emulator/hardware playback acceptance remains pending.
