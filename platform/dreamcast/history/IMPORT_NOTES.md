# Dreamcast port import

Copied from s3k-c/platform/dreamcast-dropdash into platform/dreamcast.
The port retains its own src/ and include/ copies and Dreamcast-specific
optimisations, as in the original. This import does not merge the clean
checkout's newer top-level game code into those port-local copies.

Included: frontend and renderer/audio sources, local game source and headers,
Makefiles, host checks, generated include tables, asset-generation tools,
corrected tools/mkdcdisc-safe.exe, prerendered disc audio, lossless music inputs,
VMU artwork and the optional experimental audio backend inputs.

Excluded: old ELF/CDI/ZIP releases, object caches, logs, test saves and ROMs.
To package a CDI, put your own supported ROM at disc/Sonic3K.md. Existing
runtime music/SFX assets are included locally; disc/ and music_pcm/ retain the
upstream ignore rules. Those directories must travel with a local build copy.

Build in DreamSDK with KallistiOS:

```sh
source /opt/toolchains/dc/kos/environ.sh
cd "/c/Users/super/Downloads/VM Transfer/Sonic 3/s3k-c-dcrsdk/platform/dreamcast"
make -j4
# With your ROM in disc/Sonic3K.md:
make -j4 cdi
```

See BUILD_CURRENT.md for flags and README.md for platform details.
COPY_MANIFEST.json records copied input hashes before documentation updates.

## Verification (13 November 2026)

A fresh default `make -j4` completed successfully with the installed DreamSDK
R4 / KallistiOS toolchain from this directory, producing
`s3k-dc-operators-hud-native-noshimmer-pvr-cont-music-sfx-guard-lto.elf`.
This verifies compilation and linking, not a console playthrough or CDI boot.
No CDI was packaged because the clean directory intentionally excludes ROMs.
