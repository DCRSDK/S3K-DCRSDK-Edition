# Sampled FM / PSG / AICA reference kit — Perf86

An extracted, documented snapshot of the Chaotix Dreamcast audio backend for an
engineer or coding agent implementing the same approach in another Genesis port.
Start with **AGENTS.md**, then **docs/INTEGRATION.md**.

The design precomputes FM instrument loops and envelopes offline, then plays four
weighted loops per FM voice through AICA. Runtime pitch, note edges, pan, volume,
and envelope controls remain live. PSG uses resident tone/noise samples. The
Chaotix PCM path uses four resident one-shot voices. There is no mixed PCM stream
feeding AICA and no custom ARM firmware.

This is a reference implementation, not a drop-in YM2612 register emulator or a
universal Genesis sound driver. The included native Chaotix sequencer, instrument
inventory, sound requests, ROM offsets and 32X percussion rules are game-specific.
The target port must supply its own native sound state and instrument coverage.
Hardware LFO, special channel-three pitches, SSG envelopes and YM2612 DAC are not
implemented. Read the limitations before selecting this backend for another game.

## Contents

| Path | Purpose |
| --- | --- |
| `reference/dc/sample_{bank,voices,aica}.*` | Bank loader, voice controls, timestamped transport and immutable loop cache |
| `reference/dc/aica.*` | KOS sound lifecycle, single consumer thread, loading hold |
| `reference/src/{sound,audio,fm,psg,pcm}.*` | Native game driver/state definitions, reference synthesis and game PCM behavior |
| `reference/dc/tests/` | Complete offline bank-generator dependency chain, coverage tools and transport fixtures |
| `examples/runtime_hooks.c` | Minimal path/report hooks to replace the game's runtime module |
| `docs/INTEGRATION.md` | Ordered implementation plan, ownership rules, call sequence and adaptation map |
| `docs/BANK_FORMAT.md` | Inventory, compression and binary bank layout |
| `docs/VALIDATION.md` | Reproduction, known limits and hardware acceptance checks |
| `tools/build_bank.py` | Portable wrapper for the unchanged offline generator |
| `tools/test_reference.py` | Portable runner for the production transport and four native music sequences |
| `tools/verify_package.py` | Verify every archived file and unchanged source provenance |
| `evidence/` | Existing Perf86 host results and a separate package-validation report |

All 37 files in `reference/` are byte-identical to the sealed Perf86 source. The
wrapper scripts change only paths/build plumbing in disposable working copies.
No ROM, generated instrument bank, sample audio, KOS SDK/firmware, game executable,
save data or credentials are included. A recipient can read and adapt the code
without game assets; reproducing the Chaotix audio tests requires their own inputs.

## First commands

```sh
python3 tools/verify_package.py
python3 tools/build_bank.py --help
python3 tools/test_reference.py --help
```

Use Python 3.10+, Clang with ASan/UBSan, and a KallistiOS checkout. Bank generation
also needs NumPy and the LZ4 library (including `LZ4_compress_HC`). No Python
packages are needed to verify the archive. Supply an explicit working directory;
all generated files go there, never into the reference tree. Set TMPDIR to its
`tmp` directory. The original author's RAM-disk policy is not hardcoded into the
portable wrappers.

Perf86's host tests and SH4 build passed. Its newest transport/cache change has
**not yet received physical Dreamcast performance/audio acceptance**. Existing
logs in this kit must not be presented as hardware results for a new port.
See `PROVENANCE.md` for source and third-party attribution; no new license grant
is asserted by this packaging operation.
