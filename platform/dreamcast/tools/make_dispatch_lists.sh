#!/bin/bash
# TONGARA-EXTRAS: rebuilds src/objects_dispatch_lists.inc (see make_dispatch_lists.c). Needs the build machine's own gcc.
# Run from platform/dreamcast after a change to any object handler: bash tools/make_dispatch_lists.sh
set -e
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
python3 tools/dispatch_codes.py > "$T/codes.txt"
F="-O1 -std=gnu11 -w -Iinclude -I. -Isrc -Ihosttest/sfx_stub -DS3K_VDP_DIRTY_TRACKING -DDC"
for c in $(ls src/*.c | grep -v "src/main.c\|src/objects_common.c") vdp_dirty.c; do
  gcc $F -c "$c" -o "$T/$(basename "$c" .c).o" & while [ $(jobs -r | wc -l) -ge 4 ]; do wait -n; done
done; wait
gcc $F tools/make_dispatch_lists.c "$T"/*.o -lm -o "$T/lists"
"$T/lists" "$T/codes.txt" > "$T/out.inc"
mv "$T/out.inc" src/objects_dispatch_lists.inc
python3 tools/check_dispatch_lists.py --stamp
ls -la src/objects_dispatch_lists.inc
