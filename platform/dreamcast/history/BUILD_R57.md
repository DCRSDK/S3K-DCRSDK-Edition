# Building R57

What this build carries: the 18 Nov main sync (game/timing fixes, SOUNDTRACK, Sound Test), the AIZ and HCZ
dispatch fast paths, the sprite-layer reuse, the A/B/X button layout, and the volume raised by 6 dB.

Everything below runs in a DreamSDK shell, from `platform/dreamcast`:

```sh
source /opt/toolchains/dc/kos/environ.sh
cd "PATH_TO/Sonic 3/Sonic3K-C-DCRSDK-Edition/platform/dreamcast"
```

`disc/Sonic3K.md` (the ROM) must be in place, as for any build.

## 1. Rebuild the three effect renderers

They compile the game's own sound code, so they must be rebuilt to pick up the new mixer gain
(`src/audio_mix.c`). The other host tools (`find-continuous-loop.exe`, `encode-continuous.exe`) do not
render sound and can stay as they are.

```sh
GAME="$(ls src/*.c | grep -v /main.c) vdp_dirty.c"
CF="-O2 -std=gnu11 -w -fno-builtin-sincos -Iinclude -Isrc -I."
gcc $CF -o build_sfx.exe                  tools/build_sfx.c         $GAME -lm
gcc $CF -o render_sfx_extra.exe           tools/render_sfx_extra.c  $GAME -lm
gcc $CF -o hosttest/render-continuous.exe tools/render_continuous.c $GAME -lm
```

## 2. Regenerate the sound effects at the new level

In this order; `wav2adpcm` is KOS's encoder (`$KOS_BASE/utils/wav2adpcm/wav2adpcm`, the same one used for
the Knuckles theme asset). Step 2.3 needs `ffmpeg` on the PATH.

```sh
WAV2ADPCM="$KOS_BASE/utils/wav2adpcm/wav2adpcm"
python3 tools/build_sfx_bank.py  "$WAV2ADPCM"                         # 2.1 stage banks  -> disc/sfx/zoneXX.s3f
python3 tools/build_sfx_extra.py ./render_sfx_extra.exe "$WAV2ADPCM"  # 2.2 loop templates -> disc/sfx_extra
python3 tools/build_continuous.py                                     # 2.3 AIZ loops     -> disc/sfx/aizloops.s3l
python3 tools/build_sfx_store.py                                      # 2.4 the store     -> disc/sfx/store.s3s
```

Skip this step and the build still works, but sampled effects stay 6 dB quieter than the music.

## 3. Build the disc

Unchanged:

```sh
make -B -j4 cdi
```

The music in `disc/music` has already been re-rendered at the new level as PCM; the `cdi` target compresses it to
ADPCM (`compress_music.py`) and pads it (`prepare_music.py`) as before, so the first build takes a little longer.
`convert_music.exe` must exist (it did for the last build).

## 4. What to check on hardware

| Where | Expect |
|---|---|
| AIZ1, AIZ2 (incl. the bombing run, boss, act clear) | 60 fps; OBJ ALL well under the old 6-10 ms |
| HCZ1 water walls / geysers | no drop when the debris flies; OBJ 301DE gone from the top |
| Results card | still parts near-zero S; score tally faster than before (VMU save hitch expected) |
| Volume | music and effects both louder, same balance as before, no crackle on loud songs (0B, 0C) |
| Controls | A = Mega Drive A, B = B, X = C |
| Options > SOUNDTRACK | Sonic 3 versions play; credits choices play their own song |

Notes for each change: `SOUND_SYNC_2026-11-18.md`, `DISPATCH_R55.md`, `RENDER_CHANGES_R56.md`, `AUDIO_GAIN_R57.md`.
