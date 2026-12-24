#!/bin/sh
# Cross-builds the universal macOS app (arm64 + x86_64) for platform/sdl/s3k_sdl.c with zig.
# Needs: python3 -m ziglang (pip install ziglang), llvm-lipo, and SDL2 for macOS:
#   SDL2_HEADERS = include/ directory of the SDL2 source release (same version as the framework)
#   SDL2_FRAMEWORK = an SDL2.framework (for example from the pysdl2-dll universal2 wheel)
# Run from the s3k-c directory. Output: build/macos/S3K-C.app
set -e
: "${SDL2_HEADERS:?set SDL2_HEADERS}" "${SDL2_FRAMEWORK:?set SDL2_FRAMEWORK}"
LIPO=${LIPO:-llvm-lipo}
OUT=build/macos
rm -rf "$OUT"; mkdir -p "$OUT"
for arch in aarch64 x86_64; do
    slice=$arch; [ "$arch" = aarch64 ] && slice=arm64
    mkdir -p "$OUT/o-$arch" "$OUT/lib-$arch"
    "$LIPO" "$SDL2_FRAMEWORK/Versions/A/SDL2" -thin "$slice" -output "$OUT/lib-$arch/libSDL2.dylib"
    for f in $(ls src/*.c | grep -v /main.c) platform/sdl/s3k_sdl.c; do
        python3 -m ziglang cc -target "$arch-macos.11.0" -O2 -std=gnu11 -w -Iinclude -I"$SDL2_HEADERS" -c "$f" -o "$OUT/o-$arch/$(basename "$f" .c).o"
    done
    python3 -m ziglang cc -target "$arch-macos.11.0" -o "$OUT/s3k-$arch" "$OUT"/o-$arch/*.o -L"$OUT/lib-$arch" -lSDL2 -Wl,-rpath,@executable_path/../Frameworks
done
APP="$OUT/S3K-C.app/Contents"
mkdir -p "$APP/MacOS" "$APP/Frameworks" "$APP/Resources"
"$LIPO" -create "$OUT/s3k-aarch64" "$OUT/s3k-x86_64" -output "$APP/MacOS/s3k-c"
cp -R "$SDL2_FRAMEWORK" "$APP/Frameworks/"
# The Sonic Jam layouts (LEVEL LAYOUTS); the game looks for them in Resources.
mkdir -p "$APP/Resources/jam"
cp build/jam/normal.lay build/jam/easy.lay "$APP/Resources/jam/"
cat > "$APP/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>S3K DCRSDK</string>
<key>CFBundleDisplayName</key><string>Sonic 3 &amp; Knuckles - DCRSDK Edition</string>
<key>CFBundleIdentifier</key><string>local.neowl.s3k-c</string>
<key>CFBundleExecutable</key><string>s3k-c</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>LSMinimumSystemVersion</key><string>11.0</string>
<key>NSHighResolutionCapable</key><true/>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
</dict></plist>
PLIST
echo "Built $OUT/S3K-C.app"
