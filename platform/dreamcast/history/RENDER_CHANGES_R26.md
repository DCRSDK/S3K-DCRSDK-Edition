# R26: sprite setup caching

The R25 hardware footage shows CPU LTO active and no software fallback in the sampled AIZ scenes. Sprite composition is about 4–6 ms in heavier scenes; logic reaches about 10–14 ms, with GPU about 3–5 ms. These are readings from sampled HUD frames, not a complete timing trace.

Decode invariant SAT fields (position, dimensions, flips, tile base, palette and priority) once per linked sprite per frame. Covered scanlines reuse the decoded setup. Separate normal and raster-split setups preserve chain ordering, zero-X masking, clipping, first opaque ownership and shadow/highlight refusal. No persistent cross-frame cache or invalidation is required. Adds roughly 6.9 KiB static scratch RAM; no added VRAM or heap allocation.

Preserves native 320x240 mode, LTO, prerendered ADPCM audio, HUD hidden by default with Y toggle, and unpadded CDI (-N). No audio or game logic changes. Hardware timing improvement remains to be measured.

Validation: randomized standard and column-scroll suites total 5,878 cases, zero pixel differences. Forty stage/act starts total 17,101 frames match R25 pixels, stop conditions, native/fallback counts, coverage and upload bytes; 26 reach the 600-frame cap and 14 stop at existing unmapped translation paths. These are stage-start samples, not full playthroughs. Data Select: 1,000 frames including 352 visible Data Select frames, zero differences. Special Stage: 480 frames, 46 native and 434 existing operator fallback frames, zero differences against the reference.
