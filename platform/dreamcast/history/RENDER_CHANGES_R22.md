# R22 rendering pass

The supplied hardware footage shows roughly 30–34 ms frames after the AIZ fire sequence, with audio around 0.4 ms and no software-fallback frames in the displayed samples. Draw and upload costs are substantial. The GPU statistic is not added to CPU times because those can overlap.

## Changes

- Decode plane tiles in 2x2 pixel words with palette lookup tables, preserving flips, priority, transparency and exact indexed output.
- Upload only plane chunks whose final pixels changed. A replacement tile ID with identical pixels needs no upload.
- Keep all 8192 possible plane chunks in the dirty list. The previous 1024-entry limit could promote a partial animation update into a whole 256 KiB upload.
- Alternate palette halves with the two GPU texture sets when a native scene has one effective raster palette. All fallback frames also use alternating halves. Distinct native raster palettes still use all four banks and fence overlapping changes.

## Coverage and measured upload volume

40 stage/act starts were compared before/after, each capped at 600 frames. These are standing stage-start samples, not complete stage playthroughs. 26 reached the cap; the others stopped at the same unmapped game-code paths in both builds. Every compared frame matched the reference, and fallback counts and stop points were unchanged.

| Stage / act | Frames | Plane bytes before | Plane bytes after | Reduction | Coverage |
|---|---:|---:|---:|---:|---|
| AIZ 1 | 600 | 1,083,840 | 673,888 | 37.8% | 600-frame sample |
| AIZ 2 | 600 | 1,823,616 | 1,335,936 | 26.7% | 600-frame sample |
| HCZ 1 | 600 | 2,775,488 | 1,362,112 | 50.9% | 600-frame sample |
| HCZ 2 | 600 | 1,048,576 | 708,608 | 32.4% | 600-frame sample |
| MGZ 1 | 600 | 1,612,800 | 1,200,704 | 25.6% | 600-frame sample |
| MGZ 2 | 600 | 1,048,576 | 778,240 | 25.8% | 600-frame sample |
| CNZ 1 | 600 | 1,107,200 | 729,536 | 34.1% | 600-frame sample |
| CNZ 2 | 600 | 1,053,952 | 791,808 | 24.9% | 600-frame sample |
| FBZ 1 | 600 | 1,048,576 | 702,688 | 33.0% | 600-frame sample |
| FBZ 2 | 600 | 1,048,576 | 720,896 | 31.2% | 600-frame sample |
| ICZ 1 | 600 | 3,377,984 | 2,869,024 | 15.1% | 600-frame sample |
| ICZ 2 | 600 | 1,053,952 | 723,776 | 31.3% | 600-frame sample |
| LBZ 1 | 600 | 1,164,288 | 901,632 | 22.6% | 600-frame sample |
| LBZ 2 | 600 | 1,048,576 | 698,496 | 33.4% | 600-frame sample |
| MHZ 1 | 600 | 1,468,160 | 1,074,720 | 26.8% | 600-frame sample |
| MHZ 2 | 600 | 1,158,400 | 837,312 | 27.7% | 600-frame sample |
| SOZ 1 | 600 | 1,119,744 | 719,072 | 35.8% | 600-frame sample |
| SOZ 2 | 600 | 1,405,696 | 1,102,624 | 21.6% | 600-frame sample |
| LRZ 1 | 600 | 1,664,384 | 1,384,672 | 16.8% | 600-frame sample |
| LRZ 2 | 102 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| SSZ 1 | 134 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| SSZ 2 | 130 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| DEZ 1 | 130 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| DEZ 2 | 123 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| DDZ 1 | 64 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| DDZ 2 | 64 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| Ending 1 | 116 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| Ending 2 | 55 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| ALZ 1 | 600 | 857,216 | 678,304 | 20.9% | 600-frame sample |
| BPZ 1 | 600 | 981,504 | 753,568 | 23.2% | 600-frame sample |
| DPZ 1 | 147 | 807,872 | 640,224 | 20.8% | Partial: unmapped game code |
| CGZ 1 | 133 | 830,400 | 662,112 | 20.3% | Partial: unmapped game code |
| EMZ 1 | 131 | 830,400 | 659,424 | 20.6% | Partial: unmapped game code |
| Gumball 1 | 600 | 1,048,576 | 639,488 | 39.0% | 600-frame sample |
| Pachinko 1 | 600 | 30,702,848 | 13,252,064 | 56.8% | 600-frame sample |
| Slots 1 | 600 | 2,080,640 | 1,810,720 | 13.0% | 600-frame sample |
| LRZ3 1 | 96 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| LRZ3 2 | 600 | 1,048,576 | 786,432 | 25.0% | 600-frame sample |
| DEZ3 1 | 76 | 524,288 | 524,288 | 0.0% | Partial: unmapped game code |
| DEZ3 2 | 600 | 1,053,952 | 731,392 | 30.6% | 600-frame sample |

Upload counts here describe the portable renderer’s dirty lists, not measured Dreamcast bus traffic or frame-rate gains. The presenter accumulates changes separately for its alternating GPU textures.

## Other validation

- 2878 randomized standard cases and 3000 column-scroll cases: no pixel/upload mismatches.
- 600-frame AIZ flame-deformation fixture: all native, no mismatches. This applies the real deformation routine to a live opening AIZ scene; it does not replay the supplied hardware footage.
- 1000-frame boot/Data Select test: 352 visible Data Select frames, no mismatches.
- Special Stage 480-frame comparison: no mismatches; existing operator fallback retained. Blue Sphere rendering performance remains separate work.
- Repeated-tile animation fixture checks 2048 changing cells stay partial, then identical replacement art produces no plane upload.
- Presenter fixture rejects writes into textures or palette entries still read by the previous scene. Checks compact palette cycling, native/fallback transitions, full raster palette updates, actual compiled bank selection and texture binding.
- Constructed burned-AIZ checkpoint: 117 reference-matching frames before an unmapped game-code path; incomplete, not evidence of post-fire frame rate.
- HUD checks and all 116 packaged audio-file byte checks pass.

R22 is an unpadded CDI (-N); HUD remains hidden by default and toggles with Y. Dreamcast hardware performance after the fire setpiece still needs confirmation.
