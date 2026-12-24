#!/bin/sh
# Builds render_music, build_music and build_sfx against main's sound (src/ and include/ at the
# top of the repository): Genesis Plus GX's YM2612, the sample fill, and FM MIX's SEPARATE.
# The exes go in platform/dreamcast under the names your scripts run (build_music_bank.py,
# build_sfx_bank.py, check_sfx_stems.py); the first time it runs, any already there are kept as
# *_old.exe.
#
#   sh platform/dreamcast/tools/build_tools_main_sound.sh      (from anywhere in the repository)
#
# CC picks the compiler (default gcc).
set -e
cd "$(dirname "$0")/../../.."
CC=${CC:-gcc}
P=platform/dreamcast
T=$P/tools
FLAGS="-O2 -std=gnu11 -w -fno-builtin-sincos -DDCRSDK_MAIN_SOUND -Iinclude"
MAIN_SRC=$(ls src/*.c | grep -v '/main\.c$')

for tool in render_music build_music build_sfx; do
    if [ -f $P/$tool.exe ] && [ ! -f $P/${tool}_old.exe ]; then mv $P/$tool.exe $P/${tool}_old.exe; fi
done
$CC $FLAGS -o $P/render_music.exe $T/render_music.c $MAIN_SRC $T/main_sound_glue.c -lm
$CC $FLAGS -o $P/build_sfx.exe $T/build_sfx.c $MAIN_SRC $T/main_sound_glue.c -lm
# build_music reads the three prototype songs from the disc, as the Dreamcast does: this port's
# own src/dcrsdk_music_assets.c in place of main's, which compiles them in.
$CC $FLAGS -o $P/build_music.exe $T/build_music.c \
    $(echo "$MAIN_SRC" | grep -v '/dcrsdk_music_assets\.c$') $P/src/dcrsdk_music_assets.c \
    $T/main_sound_glue.c -lm
echo "built $P/render_music.exe, $P/build_music.exe and $P/build_sfx.exe (your old ones: *_old.exe)"
