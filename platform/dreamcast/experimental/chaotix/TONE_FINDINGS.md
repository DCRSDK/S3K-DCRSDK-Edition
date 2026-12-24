# Measured tone differences

These checks distinguish the waveform bank's approximation error from the
underlying software synth's differences. They do not establish physical AICA
output fidelity or identify every reported pitch defect.

## Ring: compact decimation is a substantial loss

The three observed ring FM zones match by normalized instrument, octave and
frequency group. The bank generator's relative squared waveform fitting errors
are:

| Ring zone | Original resolution | Compact resolution |
|---|---:|---:|
| 0 | 1.31% | 19.23% |
| 1 | 1.44% | 19.92% |
| 2 | 11.02% | 72.42% |

These errors compare the fitted four-layer bank against the original kit's
frozen-waveform target. They are not measured error against the project's
software output. The extra compact decimation discarded substantial harmonic
detail, particularly in the third ring zone; lossless bank compression did not
cause this. Use the bounded full-resolution bank to isolate the improvement.

`bank-tone-full/source/output/chaotix-fm46.bank` has 113 measured zones, 434 loops,
123,216 compressed bytes and 212,980 bytes total. It covers the measured AIZ/Data
Select scenarios, ring and jump, including their interruptions of both tracks.
Every decoded loop matches its independent precompression bytes. Its controller
check completed 1,902,696 bounded monotonic commands without a missing patch.
Other music was not inventoried for this bank.

## Check against the actual project's software core

`tone_core_compare.c` programs the observed normalized ring instrument into the
project YM2612/mixer and the kit's source synth. It records each separately,
before fitting or looping. `tone_core_report.py` compares DC-removed 100–400 ms
sections with 30 Hz energy bands. The kit at 44.1 kHz has 90.0%, 88.6% and 94.9%
spectral-energy overlap for the three zones. RMS ratios to the project reference
are 1.013, 1.025 and 1.031 after applying the same Sonic 3/8 output gain to both.
Those metrics establish a comparatively small source-model difference in these
specific ring cases; they do not prove general equivalence.

The kit evaluates its feedback/operator delays at its selected synth rate while
the project core runs at the native approximately 53.267 kHz before resampling.
Running the kit at 53,267 Hz improves those overlap results only modestly to
91.0%, 89.8% and 95.0%. No synth-rate change was promoted into the bank on that
evidence. Two zones have the same strongest spectral line in both cores; the
second zone's strongest harmonic differs. A strongest harmonic alone is not a
reliable fundamental-pitch measurement.

## Relative gain and phase behavior

The bank stores reconstructed raw FM channel output. The observer PSG level is
also before Sonic's final mixer gain. Therefore a native DAC stream already
scaled by 3/8 needs the same 3/8 gain applied to FM/PSG before their hardware-volume
quantization. Otherwise FM/PSG are nominally 8/3 too loud relative to DAC. The R3
integration stages that common gain separately.

The ring scenario has exactly three starts, three releases and zero sustained
patch restarts. Restarting a sustained patch does not explain this ring defect.
The AIZ and Data Select 120-second surveys record 596 and 534 such restarts,
respectively. Selecting a new pitch-zone/timbre patch can restart the waveform
loops while the native FM phase would continue. That is an approximation to
evaluate for audible discontinuities; a restart counter does not prove a click.
Four fitted periodic layers, PCM8 quantization, envelope interpolation, fixed
representative pitch per zone, release-register retention and phase resets are
remaining model limitations. Full resolution alone does not remove them.

## Adaptive catalogue comparison

`build_sonic_bank.py --offline-large` can generate host-only full-resolution
comparison data, renamed `offline-full.bankdata` so it cannot accidentally be
used as the normal runtime asset. It does not raise the production loader's
bound. `select_tone_bank.py` chooses full-resolution patches by reduction in
normalized source-waveform fitting error per incremental compressed byte. The
audition subset's identities are mandatory full resolution; their catalogue
root frequencies remain those in the full catalogue inventory. The resulting
bank must pass the unchanged production loader and independent byte decoder.
Its report names this source-target error criterion and records both inputs'
hashes. It must not be presented as Sonic-core or physical-hardware acceptance.

The verified adaptive candidate is `bank-tone-adaptive/sonic-adaptive.bank`:
1,797 patches, 1,055 at full resolution and 742 compact, 7,097 independent loops,
2,097,146 compressed bytes (six bytes under the unchanged 2 MiB limit), and
3,526,498 bytes total. All 113 audition identities remain full resolution.
Unweighted mean normalized source-waveform squared error falls from 0.09156
for the compact catalogue to 0.06100 for this selection. The full-resolution
catalogue's mean is 0.06119; selection can occasionally favor a better numerical
compact fit. These are source-target fitting metrics, not hardware measurements.
The unchanged production decoder matches every selected loop to its independent
precompression bytes, and the complete controller survey passes 53,114,808
bounded monotonic commands and 742,051 starts without missing patches.
`selection-report.json` records every choice and all input/output hashes.
This candidate is separate from the R3 subset bank and is not made the default.

All experiments stage copies outside the supplied kit. The kit's provenance and
source notices remain intact.
