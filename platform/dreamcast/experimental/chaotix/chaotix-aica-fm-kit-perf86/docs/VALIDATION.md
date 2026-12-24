# Reproduce and extend the checks

## Verify the package

From the extracted directory, run:

```sh
python3 tools/verify_package.py
```

This validates the packaged file set and every reference-source hash. It does
not need the ROM, bank, SDK, NumPy, or a compiler. The manifest detects accidental
changes; it is not a cryptographic signature from an independent publisher.

## Run the original host regressions

Requirements: Python 3.10+, Clang with AddressSanitizer and
UndefinedBehaviorSanitizer, KOS headers, and the original local Chaotix ROM,
Perf86 bank, and matching reference PCM. None of those assets is in the kit.
Use an empty work directory on storage appropriate for your project.

```sh
python3 tools/test_reference.py \
  --rom /path/to/knuckles.32x \
  --bank /path/to/chaotix-fm81.bank \
  --reference-pcm8 /path/to/reference-pcm8.bin \
  --kos /path/to/kos \
  --work-dir /path/to/empty/audio-test-work
```

The wrapper compiles the real transport and controller with a model of the
stock ARM queue. It strips hardware includes from a disposable copy and
substitutes the bank path. Production reference sources stay unchanged. The
transport test checks decoded bank bytes, native PCM preparation, command
ownership through wraparound, many future loop starts, and pause-clock behavior.
The four stream runs exercise music requests 1, 3, 5, and 35 for 7,200 native
refreshes apiece, with SFX interruptions. Output is retained in the work directory.

These tests are Chaotix-specific examples. A different ROM is not a valid
substitute for the Chaotix input: translate the receiving game's sequencing and
inventory code and construct corresponding tests.

## Recorded transport comparison

The `evidence/` stream logs compare the old per-voice buffer scheme with the
Perf86 immutable shared loop cache. Across the four original host runs, the
old scheme recorded 2,259 late packets and 54,254 buffer-reuse wait attempts;
the new runs recorded zero of either. Scheduled command count and normalized
command hash agree between old and new for each run:

| Request | Submitted | Hash |
|---:|---:|---|
| 1 | 254096 | c3a7a315e704c9e3 |
| 3 | 295496 | 54f72a13fa9be97a |
| 5 | 260257 | 80b41f9567a44eed |
| 35 | 163165 | 3b250ee3032847d5 |

The normalized hash excludes sample-buffer addresses, which necessarily change
with allocation strategy. These are command-model results, not physical audio
latency measurements. They do not establish that every game request or patch
has been observed.

## Build a bank for a receiving port

Install NumPy in your Python environment and liblz4 for your host. Start with a
small inventory to validate your instrument mapping before a full generation.

```sh
python3 tools/build_bank.py \
  --inventory /path/to/zones.bin \
  --work-dir /path/to/empty/bank-work
```

If automatic liblz4 discovery fails, pass `--lz4 /path/to/liblz4.so` (or the
host's dylib). `--append-base /path/to/base.bank` preserves existing entries.
The output directory contains the bank, uncompressed verification companion,
fit report, and generator diagnostics. The production loader/decoder then checks
every loop against the precompression companion under ASan/UBSan. The bank retains the historical output
name `chaotix-fm46.bank`; the name is not a version or coverage guarantee.

The wrapper requires at least 16 MiB free in addition to `--reserve-bytes`
(default 2 GiB). This is a startup minimum, not a bound on a full inventory's
peak storage. Budget large jobs separately. The generator is CPU-intensive.
A complete bank can require substantially more work than the packaging smoke
test. The source generator uses host structs and must run on a little-endian
host with the recorded ABI.

Inventory tooling in `reference/dc/tests/` is a starting example. It opens the
Chaotix ROM and executes the native Chaotix sound driver; adapt it to the real
sound driver of the receiving game. Do not invent patch records from screenshots
or patch numbers. Read `BANK_FORMAT.md` and `INTEGRATION.md` first.

## Receiving-port gates

1. Prove patch normalization, key-on/release, pan, pitch, and interrupted-music
   restoration against the original driver's events. Test sustained patch changes.
2. Verify every generated loop byte and all descriptor bounds. Keep a negative
   test for a genuinely missing patch; it must not silently play another patch.
3. Exercise queue wrap, timestamp wrap, multiple queued starts of one voice,
   all 24 FM loops active, simultaneous PSG/PCM, and bank/scene lifetimes.
4. Compile against the actual SH-4 SDK and inspect its ARM queue implementation.
   The 384-slot capacity argument depends on packet size and tail publication.
5. Run physical hardware with all six FM voices, percussion, SFX interruptions,
   scene loads, prolonged play, and intentional frame stalls. Measure scheduling
   lead, late packets, queue waits, recoveries, and audible timing. A host model
   cannot establish G2 transfer cost or ARM/SH-4 contention.
6. Compare actual music/effect selection, sequencing, release, and stopping with
   the original. Tone approximations are a separate acceptance decision. PAL,
   DAC streaming, LFO, special channel-three mode, and SSG envelopes require
   deliberate implementation or a documented game-specific absence.

No connected gameplay route was driven for this packaging task. See
`evidence/package-validation.json` for the exact package checks actually run.

## Compile the backend with KOS

After loading your SDK environment, use the SDK compiler (normally `kos-cc`).
For example, from this kit's root, with `AUDIO_OBJECTS` naming an existing empty
working directory:

```sh
for source in sample_bank sample_voices sample_aica aica; do
  kos-cc -std=c11 -O2 -Wall -Wextra -Werror \
    -DCHAOTIX_DREAMCAST -DCHAOTIX_SAMPLE_AUDIO -DCHAOTIX_AICA_PCM \
    -DCHAOTIX_AUDIO_RATE=22050 -Ireference/src -Ireference/dc \
    -c "reference/dc/$source.c" -o "$AUDIO_OBJECTS/$source.o" || exit 1
done
kos-cc -std=c11 -O2 -Wall -Wextra -Werror -Ireference/dc \
  -c examples/runtime_hooks.c -o "$AUDIO_OBJECTS/runtime_hooks.o"
```

These are compile checks, not a complete linked game. Link the receiving game's
real sound owner and the native math/KOS dependencies as described in
`INTEGRATION.md`. The example's bank path is deliberately a placeholder.
