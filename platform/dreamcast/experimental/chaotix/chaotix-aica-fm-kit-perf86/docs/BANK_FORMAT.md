# Inventory and bank format

The production loader is `reference/dc/sample_bank.c`; its declarations and
size assertions in `sample_bank.h` are authoritative. All offsets below are
bytes. Bank v3 is little-endian, with IEEE-754 binary32 scales. The current
loader reads native structs: do not assume it runs unchanged on big-endian
hosts or with a different structure ABI.

## Input inventory

The generator consumes the inventory emitted by `sample_audio31_inventory.c`.
It is a native little-endian `uint32_t` count followed by 80-byte records:

| Offset | Content |
|---:|---|
| 0 | 47-byte normalized `ChaotixFmInstrument` |
| 47 | One padding byte |
| 48 | Eight 32-bit unsigned values, in order: octave, key group, first request, root frequency, minimum frequency, maximum frequency, observations, last request |

Each instrument contains four 11-byte operators, followed by the three bytes
`algorithm_feedback`, `algorithm`, `feedback`. Operator fields in order are
`detune`, `multiple`, `rate_scale`, `attack`, `decay`, `sustain_rate`,
`sustain_level`, `release`, `level`, `amplitude_modulation`, `output`.
Boolean bytes are 0 or 1. `output` marks a carrier, derived from the algorithm.

Normalize carrier total levels by subtracting the minimum carrier level;
retain that minimum as a separate live gain. Preserve modulator levels. Use
exactly the same normalization at inventory time and at runtime. Octave is
0–7; frequency groups are `<896`, `<1024`, `<1152`, and the remaining values.
These are instrument zones, not a list of MIDI notes.

This inventory ABI is a tool format, not a proposed interchange standard. A
new port can emit it directly, but must validate sizes and byte order. Inventory
coverage must include SFX interruptions, restoration of music voices, silent
channels, and patch changes during sustained notes. Generating a bank does not
prove the inventory is complete.

## Bank header: 32 bytes

Signature: eight bytes `CHFM31\0\0`. Then six little-endian 32-bit unsigned
values: version (3), patch count, wave count, patch record size (748), pool byte
count, phase period (256).

The file is header, all patch records, all wave descriptors, then the sample
pool. No external offsets are needed to find the tables. Production limits
are 4,096 patches, 16,384 waves, and a 2 MiB pool. The portable build wrapper
checks these limits before handing out a generated bank.

## Patch record: 748 bytes

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 47 | Normalized instrument |
| 47 | 4 | Reserved bytes |
| 51 | 1 | Octave |
| 52 | 1 | Frequency group |
| 53 | 1 | Sample shift |
| 54 | 2 | Root frequency, unsigned 16-bit |
| 56 | 8 | Four unsigned 16-bit wave indices |
| 64 | 4 | Gain scale, float |
| 68 | 4 | Release scale, float |
| 72 | 208 | 26 ages × 4 basis gains, unsigned 16-bit |
| 280 | 468 | 26 ages × 9 release gains, unsigned 16-bit |

Multiply each quantized gain by its scale. A wave contains four periods;
length is `1024 >> sample_shift`, period is `256 >> sample_shift`. Supported
loop lengths are powers of two from 64 through 1,024 bytes. Each sample is
signed PCM8. AICA playback rate changes with the live fundamental frequency;
the bank does not contain separate PCM for every pitch.

The 26 attack/sustain sample ages, in seconds, are:
`0, .001, .002, .003, .004, .006, .008, .010, .012, .016, .020, .025, .030,
.040, .050, .070, .090, .120, .160, .220, .280, .360, .500, .900, 1.800, 4`.

The nine release ages are:
`0, .01, .025, .06, .15, .35, .8, 1.8, 4`.

## Wave descriptor: 12 bytes

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 4 | Byte offset into sample pool |
| 4 | 2 | Decoded length |
| 6 | 2 | Stored length |
| 8 | 1 | Predictor |
| 9 | 1 | Layout |
| 10 | 2 | Period |

Layout 128 stores raw PCM8 with predictor 0 and equal stored/decoded lengths.
Other layouts use an LZ4 **raw block**, not an LZ4 frame. Layout 0 is bytes,
1 is zigzag, and 2 is bitplanes. Predictors 0–4 are zero through four passes
of first differences; 5 is a period difference; 6 combines a period difference
and a first difference. Undo layout, first differences, then the period
prediction, with byte arithmetic. Follow the source for the exact signed-byte
mapping. The runtime contains its own bounded decoder and does not link LZ4.
The offline compressor uses liblz4's HC compressor.

## Reference PCM file

`reference-pcm8.bin` is a verification companion, never a runtime asset. It
contains a little-endian 32-bit wave count followed by a 16-bit length and the
uncompressed PCM8 bytes of each wave, in bank order. Compare every decoded wave
against it after generation, including appended-bank workflows.

## Building and appending

`tools/build_bank.py` uses the unchanged synthesis/fit algorithm in a disposable
working copy. Only host paths, compiler selection/math-library linkage, the scratch-space check,
and liblz4 discovery are changed in that copy. The original files remain in
`reference/` for review and comparison.

An append build retains existing patch descriptors, indices, and compressed
sample bytes; additions may reuse identical loops. Keep the old bank, inventory,
new bank, reference PCM, and report hashes together. Runtime lookup is exact;
do not hide missing coverage with a nearby instrument.
