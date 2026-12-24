# Provenance and redistribution

This kit was extracted on 2026-10-16 from Chaotix source149, the verified
`component-checkpoint86/source` snapshot (Perf86). It is a reference extraction,
not a newly designed generic audio library. `SOURCE_PROVENANCE.json` records
SHA-256 hashes for all 37 unchanged reference files. `MANIFEST.json` covers the
complete packaged file set, except itself.

The runtime uses stock KallistiOS sound firmware. The source checkout used for
validation was KOS commit `4109f29dea93c3f1706dce2181d572ea4c4e8b0d`.
KOS headers, libraries, firmware, and the SH-4 compiler are not bundled. Queue
addresses, packet structure, command execution order, and the ARM tail/clock
semantics are dependencies: recheck them against the receiving project's SDK.

`src/fm.c` acknowledges checks against PicoDrive's `ym2612.c` and the MAME FM
work by Jarek Burczynski and Tatsuyuki Satoh. The inherited offline codec file
retains its own notices, including BERO, Andress Barajas, Stefanos Kornilios Mitsis Poiitidis, and
superctr attribution. It remains in the historical generator's link closure;
the current playback bank uses PCM8, not ADPCM.

No new license grant is made by this packaging. Retain notices in the source
and establish the applicable upstream/project permissions before redistribution
or incorporating code into another project's license. No standalone project
license was supplied with this source subset.

No game ROM, generated instrument bank, extracted percussion, save data,
compiled executable, or SDK payload is included. The tests require separately
supplied local inputs. The one-patch packaging smoke test used a real observed
instrument, but neither that inventory nor its generated audio is distributed.

Perf86's host transport results and SH-4 compile checks are evidence for those
specific checks. The immutable-loop transport changes have not yet received a
physical Dreamcast acceptance pass. The kit does not certify music fidelity,
complete target-game coverage, or end-to-end latency on another port.
