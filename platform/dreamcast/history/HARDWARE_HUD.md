# Hardware diagnostic HUD (R5)

Build: `make RENDER=pvr HUD=1 MUSIC=prerender SFX=prerender CDI=s3k-dc-hud-r5.cdi cdi`.
CDI uses the standing unpadded `-N` setting. HUD starts hidden in future builds; Dreamcast Y toggles it on a button-down edge, with no game pad binding changed.

Record the full Angel Island attract demo with the HUD visible for a repeatable baseline.

Five lines, updated after each elapsed second:

- FPS and total average frame time, against the 16.7 ms target.
- LOG: time outside the presentation callback (game logic); HB: H-blank handling; AUD: synchronous audio work.
- DRAW: scene construction including software fallback when needed; UP: texture uploads and polygon submission; WAIT: PVR/VBlank wait. These are CPU-side wall-clock intervals, not isolated CPU or GPU execution times. Background music work can preempt any interval.
- PVR/SW: frames through each renderer during the reporting interval. MISS: live-stream missing PCM **frames** / music-stream underrun **callbacks**, different units. HUD: average CPU time spent rebuilding/uploading/drawing the HUD, excluded from UP but included in total frame time. Live misses can reflect below-60 Hz production; startup misses may appear in the first interval.
- DIFF/CELL/SPR: native renderer's VRAM comparison, plane tile updates, and sprite processing, averaged over all interval frames. They are subdivisions of DRAW; do not add them again.

The HUD draws one nonpaletted textured quad inside the existing punch-through pass. Its 512x128 RGB565 texture is rebuilt/uploaded only after a fresh snapshot (or first display), not every frame. Hidden mode keeps collecting measurements. Periodic serial profiler output is suppressed in this diagnostic build to avoid its overhead; startup and event diagnostics remain. Non-HUD builds retain serial reporting, now on a wall-clock second instead of a fixed 60 frames.

R4 guarded stream boundaries are included; the hardware click correction remains unconfirmed. This build adds measurement, not another gameplay performance fix.

Validation: HUD formatting/buffer bounds, dirty update tracking, Y edge toggle and 320x240/640x480 geometry; existing presenter regression; clean DreamSDK build and 115-file packaged audio byte verification. PCM16/ADPCM stream checks passed twice with seeks, loops and pause/resume. One earlier host-thread test run failed its seek assertion without diagnostic output; a first-mismatch diagnostic was added and subsequent runs did not reproduce it. Host simulation cannot establish hardware timing or sound quality.

## R6 isolation build

The first hardware HUD capture freezes on SEGA after a valid HUD update (41.5 fps, 24.0 ms, ~3.1 ms DRAW and ~19.2 ms WAIT). This establishes that initial HUD drawing works, but does not identify the freeze's cause or provide an Angel Island baseline. R5 also introduced the hardware-untested R4 stream guard backend, which was not part of the last confirmed working R3.

R6 retains the HUD and returns to the installed KOS streaming backend. The experimental guard backend is now opt-in through STREAM_GUARD=1, with a separate binary tag. This isolates the audio/backend change while preserving the required measurements. Clicking may remain. The freeze correction is not confirmed until hardware testing.

## R7 BIOS-free HUD

R6 hardware capture still freezes on SEGA with the first one-second report visible (40.9 fps, 24.4 ms; DRAW 3.1 ms, WAIT 19.6 ms). The guarded streamer is therefore not the sole cause. The KOS BIOS text routine invokes syscall_font_lock through an unbounded thd_poll. R7 removes all BIOS font calls and uses HUD-owned 5x7 glyphs scaled into the same texture. This removes a blocking dependency but is not proof of the freeze's cause.

The original KOS audio backend remains selected. R7 still needs a hardware boot/demo check. Tests exercise actual bitmap raster bounds using canaries, format values, refresh gating and Y edge behavior.

## R8: guarded audio restored; hardware render timing

User confirms R7 boots without the hang. The supplied 00-59-20 capture shows many 29.9 fps / 33.3 ms intervals, with 21–27 ms in WAIT even on low-work scenes. Example gameplay: LOG 2.2 ms, AUD 0.4 ms, DRAW 8.9 ms, UP 0.5 ms, WAIT 21.1 ms. Sampled frames are all native PVR (SW 0); synchronous audio is not the dominant measured cost. WAIT includes waiting for TA availability, render completion/page-flip gating and scheduling; it does not establish GPU saturation by itself.

R8 restores STREAM_GUARD=1 while retaining the BIOS-free font. It also replaces the fifth HUD line's DIFF/CELL values with LAST GPU and TA: KOS's latest completed hardware render duration and TA registration duration, converted from nanoseconds to milliseconds. These two are last-frame values, not interval averages. SPR remains the interval average. This distinguishes expensive hardware rendering from synchronization/pacing stalls. There is no performance-path change in R8 beyond restoring guarded audio. The click correction still needs confirmation.

## R9: reduce PVR overdraw and blending

User confirms the R8 guarded audio eliminates clicking. R8 capture shows LAST GPU around 16.9–23.4 ms in sampled scenes; steady intervals often lock to 29.9 fps / 33.3 ms. These are elapsed hardware-event timings, not a definitive attribution to fill rate, but they focus the next test on PVR work rather than synchronous audio.

R9 keeps guarded audio and the BIOS-free HUD. PT contexts now use ONE/ZERO replacement blending: alpha-test behavior remains enabled, and all surviving palette/flat/HUD pixels are opaque. Native layers submit nearest first at their existing distinct depths, with the backdrop last, so farther pixels can reject against already accepted nearer depth. Transparent texels still discard before depth writes. This targets overdraw without changing portable scene generation or sample data.

The host rasterizer now models the nearest-first depth test rather than painter overwrite. Validation: 5,674 synthetic cases with no reference or upload mismatches; 600 gameplay, 1,000 boot/Data Select, 480 Special Stage frames; presenter context blending and actual submitted depth order; HUD tests; packaged 115 audio assets byte-verified. Hardware speedup and image correctness remain to be confirmed using the same attract demo.

## Benchmark results and R10 sprite coverage

The supplied 01-24-45 benchmark capture shows 59.9 fps for opaque flat (~4.2 ms reported render), punch-through flat/RGB565/paletted single quads (~8.0–8.1 ms), six punch-through layers (~10.8 ms), and six punch-through layers with HUD hidden (~10.7 ms). Six translucent layers fall to 29.9 fps (~19.5 ms). This rejects a universal 30 fps cap and shows a path/workload-dependent refresh threshold. The benchmark uses small opaque textures, so it does not reproduce the game's large texture working set or transparent texels.

R10 clips sprite submission to accepted sprite pixels' horizontal coverage in eight-line bands, separately for low/high priority. Bounds are collected from the existing first-claim sprite pass, not from original sprite rectangles; palette splits divide a band at the actual split line. Texture upload behavior is unchanged, including clearing old sprite positions. Empty priority/bands submit no geometry. This reduces transparent sprite sampling without changing sprite overlap rules.

600-frame Angel Island host run: sprite submission 4,943,232 versus 86,016,000 full-screen texels (5.7%). Total scene quads rise from an average 118.0 to 125.7 (max 146); most overlap per tested 16x16 cell remains 16. The tradeoff is more small polygons for much lower sampled area. This is host geometry evidence, not a measured hardware speedup.

Validation: 5,674 synthetic cases; 600 gameplay, 1,000 boot/Data Select and 480 Special Stage frames; zero reference or upload mismatches. All 115 packaged audio files byte-verified. R10 retains guarded audio and the BIOS-free HUD; unpadded CDI. Retest the same attract demo for GPU/frame timing and sprite/water-split correctness.

## R11: omit empty background priority rows

User reports definite R10 hardware improvement, with many 60 fps regions and dips to 30. Sampled footage: title ~14.5 ms GPU at 59.7 fps; gameplay ~14.1–15.4 ms GPU at 59.9 fps; intro ~18.1–18.3 ms GPU at 29.8–29.9 fps. These samples support a workload-dependent refresh threshold rather than an explicit cap.

R11 caches each decoded cell's opaque priority bits and aggregates them per plane tile row. Emission skips contiguous row ranges with no opaque pixels in the requested priority. Classification covers the entire plane width, so it remains conservative for horizontal scrolling; vertical wrapping, palette splits and full-window replacement retain their prior mapping. Dirty cells refresh their classification; geometry changes rebuild all active cells. No extra per-pixel scan is added to unchanged cells. State grows by 8,256 bytes.

600-frame Angel Island test: average scene quads 65.3 versus R10 125.7, max 77 versus 146; maximum tested 16x16-cell overlap 7 versus 16. This measures geometry reduction, not console speedup. Sprite coverage remains 5.7% of the former full-screen passes.

Validation: 5,674 synthetic cases; 600 gameplay, 1,000 boot/Data Select and 480 Special Stage frames; zero reference or texture-upload mismatches. DreamSDK build and 115-asset package verification. R11 retains sprite clipping, guarded audio and the BIOS-free HUD, unpadded. Hardware effect remains pending.

## R11 hardware confirmation (01-39-15 capture)

User reports vast improvement, mostly constant speed with small dips. Sampled HUD frames show 59.9 fps through SEGA, the plane intro and gameplay; gameplay GPU readings approximately 8.7–11.6 ms. One title sample shows 58.7 fps, 17.0 ms average frame, 15.1 ms DRAW with 8.6 ms SPR, and 11.3 ms latest GPU time. Another sampled transition shows 55.9 fps and 1.8 ms average synchronous audio. These are samples from a 55.1-second capture, not proof of uninterrupted 60 fps across the game.

Keep R11 as the hardware-confirmed baseline. The remaining title/transition dips are not evidence of the original universal-looking graphics bottleneck: CPU scene construction is now near budget in the title sample while GPU has headroom. Broader gameplay/zone and Special Stage testing remains outstanding; Special Stage still uses software fallback for operator pixels. No new performance change made in response to this capture.

User preference: future game builds default the HUD off, with Y retained as the toggle. Metrics continue collecting while hidden. The dedicated automatic benchmark explicitly enables its labels. Existing R11 CDI is unchanged.

## R12: file-selection I/O after fade

User reports a visible pause and delayed confirmation sound when selecting a save. VMU reads occur at startup (`vmu_load`); selection writes the RAM-backed SRAM image and triggers an immediate VMU flush. The first level-mode audio frame also synchronously replaced the zone SFX bank before servicing the confirmation mailbox. AF (Enter Special Stage/file confirm) was not resident in the startup or zone00 bank.

R12 tracks Save Screen (0x4c) -> Level/Demo (8/12) transitions and defers the VMU flush and zone-bank selection while the fade remains visible. On a blank/full-black frame (including both CRAM images for raster splits), it waits for the submitted frame to render and reach VBlank, then performs storage work. Other transitions and normal save writes retain their prior behavior. VMU startup read behavior is unchanged.

AF is now mandatory in every SFX bank, including startup. It starts on AICA before the fade's storage work. The existing read/validation stage for a new bank runs while the sample can continue; before STOP/unload, bank replacement waits only for any remaining AF playback duration. Other sound requests owning its FM5 slot cancel that deadline. This avoids replacing the old sample underneath the selection effect. The recorded tail is 1.726 seconds; if storage is faster than the remaining tail, the extra wait occurs on the black screen.

Tests: transition gate covers menu exits, coloured/full-black frames, upper CRAM half, raster splits, display-off and normal level entry. Bank checks verify immediate AF playback from startup and retirement after its playback deadline, plus existing swaps/ownership/fallback tests. Banks regenerated within 1,800,000-byte sample budgets; optional unrelated filler may change while mandatory common/zone effects retain priority. Package verification checks every header/sample byte. R12 is unpadded; HUD defaults off with Y toggle. Hardware save-selection timing and VMU persistence still require testing.

## R13: audio follow-up only

User reports off-sounding Data Select movement/deletion effects, music persisting into selection fade, an abrupt Spindash ending, and speed-shoes tempo leaking into/out of Blue Sphere. Blue Sphere performance is explicitly deferred by the user. Its HUD shows ~40.1 ms DRAW and SW 21/PVR 0, confirming the software renderer is the immediate bottleneck; no Blue Sphere renderer change is included.

R13 makes all six Data Select effects (5b/63/68/7b/af/b7) mandatory in startup and zone banks. Four were previously absent from startup and used live fallback. All banks regenerated below the 1,800,000-byte AICA sample budget; optional filler coverage can shift.

Ordinary new-song requests now clear the speed-up flag and its timeout as native zPlayMusic/zStopAllSound does. The frontend captures tempo *after* music control handles the request, so it cannot restore the stale pre-request value after live SFX processing. Stop commands clear it too. The 1-up exception still saves/restores the interrupted song's tempo, including the mailbox flag on resume. The controller regression covers speed-up -> new song -> return song and sped-up 1-up restore.

Data Select's E1 fade request stops the menu stream on confirmation, preventing it bleeding across the fade and black-screen I/O wait. Other songs retain the existing fade behavior. R12's post-fade storage policy is retained.

Measured Spindash WAV had residual low-level FM signal in the final tens of milliseconds. Its final 20 ms now taper to zero; attack, body outside that interval, length (40,832 samples at 32 kHz for tested rev 0) and SMPS rev/reset metadata remain identical. Other finite SFX get a 2 ms endpoint taper to reduce sample-stop discontinuities. This is an endpoint correction, not a change to rev sequencing; perceived abruptness during retriggers still requires listening validation.

Validation: music control regression; resident-bank ownership/interruption/menu playback checks; all six menu sounds verified resident across 25 banks; 1,000-frame native Spindash state comparison; three multi-track stem waveform comparisons; exact Spindash body/duration comparison and zero endpoint; build and 115-file audio package byte verification. Hardware sound/tempo behavior remains to be tested. R13 is unpadded, with HUD hidden by default and Y toggle available.

## R14 hybrid opaque/punch-through trial

User authorized a hybrid rendering trial after Act 2 footage showed persistent native PVR slowdown (SW 0), with audio ~7–11 ms in some samples and GPU ~17–18 ms. Earlier speculation that continuing Act 2 dips were necessarily column-scroll fallback was corrected by that footage. The fire-transition code does enable column scroll, but it is not the whole ongoing Act 2 issue. An experimental native column-strip implementation is staged behind `s3k_pvr_column_scroll`, default OFF in R14; it is not part of this hardware trial.

R14 extends the existing decoded-cell metadata with per-priority solid bits. A plane quad is promoted only if every tile touched by its source rectangle has no transparent pixels and exactly the requested priority. Whole tiles are checked even when a quad samples only part, so uncertainty remains punch-through. No extra geometry splits or texture conversion are added. Cached solid bits update alongside decoded dirty cells and rebuild after geometry changes.

The presenter submits the backdrop and proven-solid plane quads to OP, then remaining regions and sprites to PT, using the existing distinct layer depth values. OP and PT have their own headers; sprite transparency and fallback presentation are unchanged. The OP list was already enabled in the PVR setup. Audio behavior and assets are unchanged from R13.

Validation: host rasterizer models actual OP-then-PT submission with depth and checks that every promoted texel survives its priority palette. 5,750 synthetic cases, zero mismatches; 600 gameplay, 1,000 boot/Data Select and 480 Special Stage frames, zero reference/upload mismatches. Focused hybrid regression covers solid promotion, transparent tile mutation and restoration, mixed priorities and full-window replacement. Presenter checks actual list/header consistency and mixed depth order. In the 600-frame Angel Island starting-area test, 100% of submitted background area qualified as opaque; boot/Data Select aggregate 51.3%. This is coverage evidence, not a measured hardware speedup.

Unpadded `s3k-dc-hud-r14-hybrid.cdi`, HUD hidden by default and Y toggle. Build and 115-audio-file package verification passed. Retest the fire setpiece and Act 2 with HUD, watching for transparent holes, priority errors and water-split colors as well as GPU/overall timing. Audio CPU cost is a separate remaining bottleneck.

## R14 regression and R15 rollback

The 13-27-23 hardware capture shows extensive missing backgrounds and black rectangles around sprites under R14. This invalidates the hybrid trial's visual correctness and any apparent frame-rate benefit. Host OP/PT depth and opaque-texel proofs did not model the hardware behavior adequately; the exact mixed-list failure is not established.

R15 withdraws the mixed-list presenter and solid-cell classification from the active renderer, restoring all native quads and backdrop to PT. The archived trial lives under experimental/hybrid_r14 and is not compiled. A presenter regression now rejects any native/fallback submission to a different list. Existing sprite/empty-background clipping, R13 audio fixes, deferred save-selection I/O and hidden-by-default HUD remain. Native column-scroll experiment remains default off. R15 is a correctness rollback, not a new performance claim.

Validation: presenter single-list/palette/upload/geometry tests, 600 gameplay frames, 1,000 boot/Data Select frames and synthetic renderer checks against the reference. DreamSDK build and all packaged audio headers/sample bytes verified. Hardware image restoration still requires confirmation. Unpadded s3k-dc-hud-r15.cdi.


## R16: audio diagnosis, unchanged rendering

Tested horizontal-window row culling against the software oracle: 600 AIZ,
1000 boot/Data Select, 480 Special Stage and 2878 randomized cases, zero
mismatches. It did not reduce early AIZ geometry (65.3 quads average, 77 max),
so removed the extra cell scanning rather than shipping unmeasured CPU work.
The working all-punch-through R15 rendering remains intact.

HUD still defaults off; Y toggles. Row 2 now shows LOG, AUD and last GPU time.
Row 5 shows audio components in milliseconds per frame: D = sampled DAC-driver
estimate, C = sampled chip synthesis estimate, V = full sound-driver V-int,
S = live stream polling. D/C extrapolate one sample in 32 and are approximate;
they are not guaranteed to add exactly to AUD (bank/controller work and thread
preemption also occur there). Existing timing collection is reused.
Capture the same Act 1 fire/boss and Act 2 route with Y enabled to distinguish
live synthesis spikes from driver/stream work before changing sound behavior.
CDI built with -N, guarded streaming and prerecorded music/SFX unchanged.


## R17: shared-texture synchronization

R16 hardware capture (13-43-53) reports intermittent sprite flickering. Audited
KOS pvr_scene.c/pvr_irq.c: pvr_wait_ready waits on ta_busy, which is cleared
when pvr_render_lists starts the previous frame's render (render_busy becomes
1). It does not fence the previous frame's texture or global palette reads.
The port was uploading its one shared sprite/plane/fallback/HUD texture set
immediately after this wait, potentially changing the texture during rendering.

R17 waits for render completion after TA readiness and before any texture or
palette update. CPU game logic and RAM scene construction still run ahead of
that barrier. This fixes the identified resource race; hardware must confirm
whether it accounts for every reported flicker and measure any timing cost.
Double-buffered textures could recover upload overlap later, but would also
need coherent dirty updates and careful global palette synchronization.

R16 footage: early play mostly 60fps, AUD typically 0.3ms. Around the fire
setpiece, SW 17-21 frames/second, DRAW 34-37ms and UP ~6ms, with one visible
AUD 9.7ms (D 2.3/C 7.5). Later burned scenery is SW 0, GPU ~16.9-17.6ms,
AUD ~0.4-0.7ms and ~30fps. Audio is not the persistent bottleneck in those
later sampled frames. Prior suspicion of consistently expensive Act 2 audio
is not supported by this capture. Flicker fix is isolated from fallback or
rendering algorithm changes. HUD still off by default; Y toggles; CDI uses -N.


## R18: alternate texture sets and enable native flame column VScroll

R17 hardware confirms flicker fixed but ordinary play ~41-44 fps with 10-18ms
WAIT. The unconditional completion fence is replaced for PVR frames by two
sets of native plane/sprite textures and two software fallback textures (768KiB
extra VRAM). Each set retains pending dirty chunks until it is next selected,
including full geometry rebuilds and changes during refused frames. TA readiness
means the preceding frame has started drawing; the selected set was last used
two frames ago and is no longer in flight. Palette RAM is global: actual palette
changes still fence render completion. Shared HUD texture updates fence only
when visible/dirty (normally once a second), not on every frame.

The flame deformation writes twenty foreground/background VScroll pairs in
s3k_aiz_trans_wavy_flame; special V-int sets VDP register 11 to 0x07. The old gate
refused this column mode before drawing. The game now enables the existing
native column-strip implementation, preserving each 16-pixel column's offset.
A live AIZ fixture using the actual deformation routine and an alternating
113-line raster split completed 600 frames, all native, no reference mismatch
(max814 quads, average91.9, maximum11 polygons on one16x16 picture tile).
This is a deformation fixture over live AIZ art, not a replay of the complete
hardware fire setpiece. Hardware coverage/fps remains to be checked.

3000 randomized column cases: 2337 native, 663 other refused states, no mismatch.
Data Select 1000 frames and Special Stage480 baseline comparisons also pass.
Presenter fixtures alternate dirty copies, simulate reads of the previous copy,
exercise refused/full updates and assert no upload touches the in-flight set;
unchanged palettes avoid completion waits. HUD shows dominant fallback reason
when SW is nonzero (COL/OPER/QUAD/etc), to identify remaining unsupported states.

R18 prerecorded and Chaotix game R2 share this renderer. Both CDI files use -N;
HUD stays off by default, Y toggles. No audio behavior change in R18 prerecorded.


## R19: fewer sprite transfers and effective palette updates

The sprite claim pass previously marked blocks dirty when cleared/redrawn even
when their final bytes were identical. sprite_upload now packs each4x8 twiddled
block into eight native words and compares its final content, reporting only
real changes. The two GPU texture copies still accumulate those changes until
each copy is synchronized. This does not alter geometry, priority or pixels.

Host nominal32-byte dirty payload over600 AIZ frames falls8501952 ->3099808
bytes (63.5%). Over1000 boot/Data Select frames it falls24148960 ->2255072
bytes (90.7%). These figures are CPU renderer dirty-list bytes, not measured
Dreamcast bus traffic: alternating-set unions, transfer coalescing and initial
full GPU copy uploads affect actual transfer totals. Host CPU timing differences
are small/noisy and do not establish SH4 CPU savings or a hardware fps gain.

The presenter reuses the native scene's computed palette, comparing it with
actual saved GPU palette values. Unused CRAM bits/pointer changes producing the
same colours no longer force a render wait. Real changes still fence shared
palette RAM and write only changed entries. This also catches register12 S/H
mode changes when raw CRAM is unchanged (the former raw-only presenter cache
missed them). Fallback retains raw-CRAM prechecks to avoid rebuilding its palette
on quiet frames, with effective-value checks before writes.

Host tests: AIZ600, boot/Data Select1000, flame-deformation600, SpecialStage480,
2878 standard fuzz cases and3000 column cases: zero pixel/upload mismatches.
Presenter checks cover unused CRAM-bit updates with no wait, visible upper CRAM
changes, native palette changes with identical CRAM, alternating copies and
in-flight texture exclusion. R19 uses the prerecorded backend, -N CDI and hidden
HUD with Y toggle. Existing Chaotix R3 CDI remains unchanged.


## R20: mandatory signpost and tally completion ADPCM

Source objects_endsign.c queues SFX B8 for the signpost and B0 (Register) when
the score tally finishes. This is distinct from ordinary ring pickup33. Both
were renderable but previously omitted from all zone banks by optional-fill
budget and from startup by eligibility. They are now COMMON/mandatory in all25
banks, with a generator assertion preventing future accidental omission.

B0 retains its three per-channel stems (mask07) at32000Hz; B8 has one FM6 stem
(mask20), generated at26800Hz so the complete effect fits the hardware sample
length limit. The driver is rendered at that rate; this does not shorten the
effect or simply pitch-shift a32000Hz recording. Startup sample pool grows
1156512 ->1228096 bytes; every zone stays below1800000 bytes. Some optional
fill effects are displaced (recorded by the before/after manifest comparison),
retaining live software fallback; existing common rock/collapse/spin/menu/ring
stems remain mandatory. Runtime checks confirm hardware playback and consumed
mailboxes for B0/B8 in startup and tested zone swaps; binary entries verified in
all25 banks. R20 retains R19 rendering and prerecorded audio architecture.
