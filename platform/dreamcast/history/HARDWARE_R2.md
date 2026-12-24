# Prerendered hardware follow-up, 2026-10-17

Test image: `s3k-dc-pvr-music-zone-sfx-r2.cdi` (217,013,033 bytes), unpadded `-N`.

The supplied hardware capture shows approximately half-speed gameplay. Emulator timings do not establish hardware CPU costs. This image reduces store-queue setup by joining adjacent dirty texture chunks; its hardware performance improvement is unmeasured.

Rolling now renders at 31,500 Hz instead of the former automatic 16,000 Hz reduction. Variable rates fit the AICA sample-length limit while preserving duration. Spindash uses 17 actual SMPS recordings selected with the original rev counter, cap and reset timing. Internal rows 0–16 are reserved for these recordings. Every zone bank includes them; banks remain within 1,800,000 sample bytes. Optional unrelated recordings may be displaced by the mandatory clips, retaining live fallback.

The title transition now uploads dirty cached planes even when the native renderer refuses a frame. Palette invalidation compares all 128 CRAM bytes, including palettes 2 and 3. These are concrete stale-art/colour bugs; console confirmation of the reported title glitch remains outstanding.

The Special Stage reproduction reaches shadow/highlight operator fallback. Its software output matches the reference. Fallback submission now uses the same punch-through list as native frames; host presenter checks cover full-height output and split geometry. The reported screen displacement was not reproduced on the host, so this is a candidate presentation correction requiring console testing, not a confirmed hardware fix. Special Stage remains software rendered when operator pixels are present.

Validation: 1,000-frame Spindash state comparison against real SMPS; bank ownership/interruption/swap tests; three multi-track waveform comparisons; 2,000 dirty-list upload tests; presenter palette/geometry/refused-upload regression; 1,000 Data Select frames; 480 Special Stage frames; 5,674 synthetic renderer cases. All packaged headers and sample bytes verified for 115 audio files.

Retest rolling and repeated Spindash presses; title immediately after SEGA; Special Stage initial load and steady play; hardware gameplay speed. Full 60 fps hardware operation remains unresolved.

## Hardware feedback and R3

User confirmed R2 improves hardware performance, Special Stage positioning is correct, and rolling/Spindash sound good. The new capture still shows below-real-time gameplay. R3 replaces 2,048 small VRAM comparison calls with checked aligned word comparisons and refreshes only changed 32-byte shadow blocks, avoiding the unconditional 64 KiB shadow copy. Unaligned input retains a byte-safe path. Framebuffer/PVR synchronization and game timing are unchanged. Hardware benefit is unmeasured; 60 fps is not yet established.

## R4 audio boundary test

R3 hardware feedback: slight performance improvement, but a constant click remains audible with music paused. In the supplied 00-32-33 capture, paused sections 99–104 seconds have peaks L=27/R=23,070 (16-bit PCM scale); repeated right-channel impulses fall on a 128 ms grid. The live stream loops 4,096 PCM frames at nominal 32 kHz: 128 ms. This supports a stream-boundary hypothesis rather than identifying a definite chip fault.

R4 uses a port-local copy of the installed KOS snd_stream.c with 32-byte guard regions after each channel and loop-head samples mirrored into those regions on offset-zero refills. Both the live and music stream receive guards. Loop lengths/rates, music files and SFX recordings are unchanged. Extra AICA allocation: 64 bytes per stereo stream, 128 bytes total with both streams active. Shared split-buffer semaphore still protects the copy before asynchronous DMA submission. SDK files are unchanged; KOS_STREAM_LICENSE retains upstream terms.

The guard helper tests stereo and mono allocation bounds, both used buffer sizes, subsequent loop-head refresh, and zero guards for silence. A console test must establish whether this removes the captured clicks; host tests cannot model the AICA interpolator. No additional frame-rate improvement is claimed for R4.
