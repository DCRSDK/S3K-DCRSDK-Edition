# R33: resident AICA playback for the AIZ airship rumble and siren

The R31 FM lookup remains reverted. R31's independently checked score-results/signpost dispatcher shortcut is still present in src/objects_common.c. R33 retains R32's renderer, native 240p, LTO, stage-dependent ADPCM one-shots, streaming music and hidden HUD (Y toggles it). The prerendered R32 and Chaotix comparison CDIs remain unchanged.

## Playback

Opt-in CONT_SFX=1 adds the resident BD Large Ship (two stems) and BE Robotnik Siren (one stem) samples while the original translated SMPS driver continues to run their control tracks. Refresh requests are left for that driver to accept, so a refresh does not restart the AICA waveform. Its existing track-active flags and volume changes govern the hardware stems. An interrupted stem stays interrupted; a later same-id refresh does not resurrect it. The BD release uses its native volume/fade sequence, converted to AICA volume updates. Stops explicitly mute before handles can be reused. Bank changes stop/fence playback before unloading, and pause mutes retained continuous channels.

The hardware-owned FM channels are excluded from live synthesis, including after key-on writes. Their inexpensive control/register updates remain. The existing idle audio path may advance DAC cycles in bulk between requests. Original YM synthesis is unchanged for other live effects; the rolled-back source still matches R30 byte-for-byte.

The loop assets are rendered offline with the current original SMPS/YM implementation. BD uses two 24 kHz hardware ADPCM stems with shared loop boundaries. BE uses one 32 kHz PCM16 stem to avoid persistent ADPCM noise. Its loop boundaries match the native modulation state. The native request-to-first-note silence is removed because runtime starts playback at the driver's first key-on. Samples include the original attack followed by a bounded sustain loop with an 8 ms transition blend. These repeating waveform templates are an approximation of the indefinitely evolving synthesizer waveform, not bit-exact PCM for arbitrary durations. Hardware listening is required, particularly the siren cutoff and rumble loop texture. Pause keeps the hardware loop clock running while muted; waveform phase is not frozen with game time.

The three payloads total 170,048 AICA bytes (170,176 bytes including the file header), loaded only with the AIZ bank. The audited AIZ one-shot pool plus these payloads totals 1,708,672 bytes, below the existing 1,800,000-byte SFX budget. No new playback channels are allocated: continuous stems share the original seven per-track SFX channels. Failure to load all three assets leaves these effects on software synthesis.

## Checks

Host checks cover 23 schedules / 16,900 frames. The 22 native-comparison schedules compare control RAM on every frame across different refresh cadences, natural release, pause/resume, BD/BE replacement and simultaneous requests. The existing fast idle path does not reproduce the emulated Z80 R diagnostic copy at 1c17; only that byte is excluded, since translated control logic does not read it. The additional hardware-one-shot interruption fixture checks ownership without claiming full native RAM equivalence, because one-shots are intentionally consumed by the established hardware backend. It also checks bank-change retirement. Ordinary stage-bank, ring loss, signpost/tally, interruption and residency tests pass with continuous playback disabled.

The asset report (hosttest/continuous-assets.json) records loop points, codec errors and hashes. The SDK raw ADPCM decoder is used to assess compressed BD samples; this is not an independent hardware acceptance result. No measured Dreamcast frame-rate gain is claimed yet.

Build: make -j4 LTO=1 MODE=native RENDER=pvr HUD=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1 CDI=s3k-dc-hud-r33-aicaloops.cdi cdi

CDI uses -N. The disc checker now includes the additional .s3l asset as well as the existing music and stage banks.

## Rebuilding assets

The host utilities are tools/render_continuous.c (link current translated game sources and vdp_dirty.c), tools/find_continuous_loop.c, and tools/encode_continuous.c (link hosttest/music_codec.o from tools/build_music_codec.py). Output executable names are hosttest/render-continuous.exe, hosttest/find-continuous-loop.exe and hosttest/encode-continuous.exe. Run tools/build_continuous.py with ffmpeg available to regenerate disc/sfx/aizloops.s3l and host comparison data from the local ROM. Rebuild the host utilities when updating the translation; do not use stale cached game objects.

Final build validation: SH-4 LTO build passed. All 117 audio assets, complete scrambled boot payload and ROM payload verified. Artifact SHA-256/size in hosttest/r33-artifacts.json; R32 prerendered CDI remains unchanged.
