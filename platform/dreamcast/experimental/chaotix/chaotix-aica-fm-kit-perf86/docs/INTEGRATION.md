# Integration guide

## 1. Understand what is reusable

```text
Target game's native sound sequencer
  -> semantic FM voices + PSG state + PCM requests
  -> sample_voices.c: normalize, select patch, interpolate gains/releases
  -> sample_aica.c: immutable PCM8 loop residency + timestamped commands
  -> one KOS consumer thread
  -> stock ARM command queue
  -> AICA hardware playback/mixing

Offline: measured target instruments/pitch zones
  -> original parameter synthesis at sampled note ages
  -> four-loop fit + release tables -> PCM8 bank with lossless compression
```

Four loops are waveform basis layers for one FM instrument, NOT one AICA channel
per FM operator. Envelope evolution is approximated by interpolation between
precomputed gains at 26 ages and release measurements at nine times. Runtime
feedback/modulation is not synthesized sample-by-sample on AICA. The four loops
start together and their pitch/gain/pan are updated while playing.

| Component | Reuse / required adaptation |
| --- | --- |
| `sample_bank.c/.h` | Binary format and bounded decoder; coupled to the 47-byte instrument definition and four layers |
| `sample_voices.c/.h` | Six voice controller; consumes `ChaotixSound` and `ChaotixPsg`; adapt input ownership, clock and unsupported features deliberately |
| `sample_aica.c/.h` | Queue, clock and resident loops; PCM loading/rate/endpoints are specifically Chaotix 32X behavior |
| `aica.c/.h` | Actual thread/start/hold/join lifecycle; owns sound initialization globally |
| `runtime.h`, example hooks | Core backend needs `chaotix_dc_bank_path()` and `chaotix_dc_report()`; replace the full game runtime with your own versions |
| `sound.c/.h` | Native Chaotix sequence parser and state; reference only for another game; its ROM addresses/request numbers are not portable |
| `fm.c/.h` | Native synthesis used by the offline reference generator; has explicitly unsupported YM features |
| `psg.c/.h` | Native PSG state calculation; runtime sampled path does not call its sample mixer |
| `pcm.c/.h` | 22 game samples and four original 32X PWM channels, NOT Genesis DAC emulation |
| `audio.c/.h` | Concrete example of publishing driver updates and advancing audio time; do not transplant its interrupt/cadence rules blindly |

Keep original C names initially so provenance and test comparison are simple.
Rename/refactor only after equivalent behavior is demonstrated in the target.

## 2. Extract the target's semantic sound state

`ChaotixFmVoice` has `instrument`, 11-bit `frequency_number`, `octave` (0..7),
`pan_ams_fms`, `keyed` and `retrigger`. Each instrument has four operators with
detune, multiple, rate scale, attack, decay, sustain rate/level, release, total
level, AM flag and carrier/output flag, plus algorithm/feedback fields. The raw
algorithm/feedback byte remains part of identity, including unused high bits.
Preserve logical operator order and algorithm-specific carrier flags. All bytes
of these structs must be initialized: lookup uses byte equality.

The sampled controller uses pan bits 7/6; it does not implement hardware AMS/FMS.
Software pitch modulation expressed through successive frequency numbers is live.
An active note's patch/pitch-zone change can restart its loops. Released notes
retain their last keyed patch, pitch, gain and pan; a restored music instrument
without a new key-on does not become an effect tail. That release-register
approximation was accepted for this port, not for all Genesis games.

Normalize only carrier levels: subtract their minimum total level from every
carrier, and apply `2^(-minimum/8)` as runtime gain. Leave modulator levels in the
patch identity. All carriers at attenuation 127 are treated as inaudible. Runtime
and inventory must agree exactly. Key group by fnum is 0 below 896, 1 below 1024,
2 below 1152, otherwise 3. Octave is also part of the key. See the code for the
silent-voice and release branches; do not copy a simplified normalization that
creates fake inaudible patches.

Preserve every driver publication and retrigger even when two share a timestamp.
A `volume_only=true` call is specifically for pause/mute updates: retained
retrigger state is not a fresh key-on. Arbitrary operator-specific key masks,
channel-three independent pitches and hardware LFO need separate work.

## 3. Build and prove the target bank

The bank contains game-derived timbres and is not interchangeable between games.
Use the instrument observer pattern in `sample_audio31_inventory.c`, and the
interruption/restoration coverage pattern in `sample_audio81_coverage.c`.
Replace Chaotix's request enumeration with the receiving game's real source.
Inventory all audible normalized instrument/octave/group combinations. Dynamic
instrument changes may expand this set substantially. Isolated tracks alone
previously missed a live SFX inherited-instrument combination.

Run the offline generator with your measured inventory using `tools/build_bank.py`.
It chooses four representative waveforms and bounded nonnegative coefficients,
quantizes directly to PCM8, then compresses losslessly. `reference-pcm8.bin` is the
independent precompression sample stream; retain it for decoder verification.
The output filename retains the historical `chaotix-fm46.bank` name even though
this package uses the Perf86 transport. Rename the asset and change the path hook
in the receiving game; no bank version increment is needed for that rename.

`--append-base` preserves all existing descriptors and loop indices when adding
measured missing zones. Do not use it to conceal a changed schema or synth model.
The loader accepts at most 4096 patches, 16384 loops and 2 MiB compressed pool for v3;
the historical generator allows a larger zone count, so preflight your result
against the actual loader, not just generator completion.

## 4. Connect the sound lifecycle and time domain

The default path consumes 32 hardware channels:

| Logical slots | Use |
| --- | --- |
| 0..23 | Six FM voices times four waveform layers |
| 24..26 | Three PSG square tones |
| 27 | Periodic or white noise |
| 28..31 | Four Chaotix PCM one-shots |

Slots map through `snd_sfx_chn_alloc()`. The implementation requires allocated
hardware channel IDs below 32 because its SYNC bitmap is 32 bits. Do not let other
sample/stream APIs use these channels or reset the stock sound queues. `aica.c`
currently owns `snd_init()`, `snd_shutdown()` and `spu_disable()` for the whole
program. Adapt that ownership if the target already has an audio subsystem.

Concrete existing sequence (read `reference/dc/aica.c` and `reference/src/audio.c`):

1. Load the game's PCM source bank, choose the FM bank path, initialize native
   audio state once, then call `chaotix_dc_aica_begin(&pcm_bank)` before producing
   sampled commands. It loads/validates the FM pool, builds PSG samples, allocates
   channels, copies PCM to sound RAM and starts the sole consumer thread. The
   thread remains behind the committed-time boundary until a refresh commits.
2. At each original driver publication, update native voices and PSG state, then
   call `chaotix_dc_sample_voices_apply(&sound, &psg, false)`. Preserve errors.
   Chaotix's `chaotix_audio_interrupt()` demonstrates this publication boundary.
3. Transfer actual PCM requests at the original transfer boundary. In this port
   that is `chaotix_audio_transfer_samples()`, not every display call.
4. Advance native audio time with `chaotix_audio_render()` or the corresponding
   explicit `sample_pcm_commit()` / `sample_voices_advance()` calls. With both
   hardware macros enabled, the output buffer contains zeroes; it is not sent to
   a sound stream. The function still performs required command/timeline work.
5. After all publications for the refresh, call `chaotix_dc_aica_write(...)`.
   Its sample/count arguments are retained API compatibility and ignored. It
   commits the completed native timeline; the consumer queues earlier events.
6. Before a blocking load that can suspend IRQs/consumer progress, call
   `chaotix_dc_aica_begin_load()`. It holds and mutes owned channels without
   discarding queued native events. The next `aica_write()` shifts the origin by
   elapsed ARM ticks and resumes. Do not skip the balancing resume.
7. End with `chaotix_dc_aica_end()`: stop/join the consumer, disable ARM playback,
   release sound memory/channels, then shut down KOS sound. Never free resident
   loops while the ARM can read them.

The reference has a 22050 Hz **event/sample-count timeline**, a 4410 Hz ARM clock,
and timestamps `origin + native_time/5`. Typical 60 Hz refreshes advance alternating
367/368 sample counts. Envelope controls occur every 88 timeline samples (about
250 Hz). Lead is 176 ARM ticks (about40 ms); normal phase correction is bounded to
±2 ticks per commit, with a hard recovery only after lookahead is exhausted.
Do not change only `CHAOTIX_AUDIO_RATE`: the 22050 assumptions also live in the
controller, transport, reference tests and source game cadence. PAL timing must
come from the receiving game's driver; a slower rendering frame must not silently
change music tempo or fabricate game ticks.

## 5. Preserve queue and sample ownership

Producer: one native sound owner; pending queue 1024 commands under mutex.
Consumer: one thread polling into the stock KOS timestamped ARM queue.
The current packet is 24 32-bit words / 96 bytes. Future FM starts are delayed until
an ordered SYNC group; PSG and one-shots share the same timeline.

Each resident FM loop is immutable while any playing or queued START references
it. The cache contains 384 slots of 2048 bytes. A miss decodes one lossless PCM8 loop
from main RAM and uploads it with `spu_memload_sq`; a hit needs no upload. The
384-slot bound covers the stock 32744-byte queue's possible STARTs plus 24 playing
FM layers. Changing packet/queue/channel sizes requires re-proving this bound.

Stock ARM `process_chn()` calls `aica_play()`, which stops/reconfigures the old
channel before returning; the queue tail is published after processing. Only
then may the SH4 release the old playing reference. Queued references become
playing references, rather than being dropped. This matters even when key-on is
delayed until SYNC. Do not replace the ownership logic with a timer estimate or
assume a sample is unused just because its musical note has ended.

Perf86 removes an older two-buffers-per-voice bottleneck: waiting for a previous
START to reach ARM prevented unrelated channels' commands from being submitted.
Increasing lead or disabling errors is not an equivalent repair.

## 6. Budget memory and identify game-specific PCM

For v3: AICA loop cache 786432 bytes + PSG 57408 bytes + your deduplicated PCM samples,
plus KOS firmware/queues and allocator overhead. The Chaotix PCM set adds 114368,
for 958208 bytes total backend sound allocation. Main RAM holds the compressed pool,
748 bytes per patch,12 bytes per wave,2 bytes per wave for resident lookup, plus static
queues/controller/cache metadata. Current Chaotix bank is 3023840 bytes on disk:
metadata 1064236 bytes and compressed pool1959572 bytes; other games will differ.

The four PCM voices implement **32X PWM sample requests**: 22 entries, an original
source-specific final-byte exclusion, source-specific clock/pitch conversion,
latest-pending-request wins, and zero cancels pending work without stopping a
playing sample. Do not use those rules for a Genesis YM2612 DAC driver. Recover
that driver's sample format, rate changes, endpoint, mixing and channel behavior.
A DAC stream that changes every sample needs a separately designed path; this kit
has none. AICA volume/pan quantization and hardware mixing also do not reproduce
all native PWM interpolation, rounding and final saturation.

## 7. Build boundaries

For the reference sampled path use:
`-DCHAOTIX_DREAMCAST -DCHAOTIX_SAMPLE_AUDIO -DCHAOTIX_AICA_PCM
-DCHAOTIX_AUDIO_RATE=22050 -Ireference/src -Ireference/dc`, KOS's compiler/linker,
and `-lm`. The four backend translation units are `sample_bank.c`,
`sample_voices.c`, `sample_aica.c`, `aica.c`; add your two runtime hooks and the
receiving game's sound source. The complete reference playback test also links
`audio.c`, `sound.c`, `fm.c`, `psg.c`, `pcm.c` and the original `runtime.c`.
Do not link the full runtime and the example hooks together.

Offline generator C includes historical experiments `sample_audio28.c` and
`sample_audio29.c` with renamed entry points; those are tool dependencies only.
Do not add them, the ADPCM host codec, NumPy, or LZ4 host library to the Dreamcast
runtime. Runtime v3 decoding is the bounded C decoder in `sample_bank.c`.

Some reference counters still call `printf` directly. The two example hooks do
not suppress all console output; apply the receiving port's logging policy to
those diagnostics as well.
