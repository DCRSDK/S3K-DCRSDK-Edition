#!/bin/sh
# Builds the Linux release: one self-contained AppImage for x86_64, with SDL2 inside.
# Output: build/linux/S3K_DCRSDK_Edition-x86_64.AppImage, and the same in a .tar.gz for sharing
#
# It runs on any x86_64 distribution with glibc 2.27 or later (Ubuntu 18.04 on), whichever
# distribution it was built on: the compiler is told which glibc to build for, instead of
# using the build machine's. platform/linux/build.sh remains the quick build for your own PC.
#
# Needs python3 and mksquashfs (Debian/Ubuntu: sudo apt install python3 squashfs-tools), and the
# internet the first time: the compiler (zig), SDL2, its headers and the AppImage runtime are
# downloaded once, checked against the hashes below, and kept in ~/.cache/s3k-appimage.
# No ROM goes in: the player puts their own beside the AppImage.
set -eu

[ "$(uname -s)-$(uname -m)" = Linux-x86_64 ] || { echo 'Error: run this in x86_64 Linux (including WSL).' >&2; exit 1; }
for tool in python3 mksquashfs; do
    command -v "$tool" >/dev/null 2>&1 || { echo "Error: $tool not found. sudo apt install python3 squashfs-tools" >&2; exit 1; }
done

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT="$ROOT/build/linux"
NAME=S3K_DCRSDK_Edition-x86_64.AppImage
CACHE="${XDG_CACHE_HOME:-$HOME/.cache}/s3k-appimage"
GLIBC=2.27
mkdir -p "$OUT" "$CACHE"
# Work on the Linux side: a Windows drive under WSL is slow and has no file permissions.
WORK=$(mktemp -d)
trap 'rm -rf -- "$WORK"' 0
trap 'exit 1' HUP INT TERM

python3 - "$CACHE" <<'PY'
import hashlib, os, shutil, sys, tarfile, urllib.request, zipfile
cache = sys.argv[1]
PYPI = 'https://files.pythonhosted.org/packages/'
FILES = {
    'zig.whl': (PYPI + '59/e3/2a34676370a11c36b7cd04ffb2439c1089c0530cf4b01408c77cf7f8d9c3/ziglang-0.17.1-py3-none-manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64.whl',
                'ea6cc5d87b033cf0aedfbc8f9549a908cae6c50ac31f1698188fa48a74524b54'),
    'sdl2.whl': (PYPI + '2b/1c/91fb667c3968b420de5dd76e840259b44b876b6fc84c5889151633fcc06e/pysdl2_dll-2.32.10-py2.py3-none-manylinux_2_28_x86_64.whl',
                 '1e6139e3ce832d95d8376b77f4c9288bef34d6b131f844f2a5fcc8873ce8e6da'),
    'sdl2-src.tar.gz': ('https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz',
                        '5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165'),
    'runtime': ('https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64',
                '2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d'),
}
def digest(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()
for name, (url, want) in FILES.items():
    path = os.path.join(cache, name)
    if os.path.exists(path) and digest(path) == want:
        continue
    print('Downloading', url.rsplit('/', 1)[1], flush=True)
    with urllib.request.urlopen(url) as r, open(path + '.part', 'wb') as f:
        shutil.copyfileobj(r, f)
    if digest(path + '.part') != want:
        sys.exit('Error: %s does not match its expected hash.' % url)
    os.replace(path + '.part', path)
zig = os.path.join(cache, 'zig-0.17.1')
if not os.path.exists(zig):
    shutil.rmtree(zig + '.part', ignore_errors=True)
    zipfile.ZipFile(os.path.join(cache, 'zig.whl')).extractall(zig + '.part')
    os.chmod(zig + '.part/ziglang/zig', 0o755)
    os.replace(zig + '.part', zig)
sdl = os.path.join(cache, 'sdl-2.32.10')
if not os.path.exists(sdl):
    shutil.rmtree(sdl + '.part', ignore_errors=True)
    os.makedirs(sdl + '.part/include')
    with tarfile.open(os.path.join(cache, 'sdl2-src.tar.gz')) as t:
        for m in t:
            parts = m.name.split('/')
            if m.isfile() and ((len(parts) == 3 and parts[1] == 'include') or parts[1:] == ['LICENSE.txt']):
                with open(os.path.join(sdl + '.part', *parts[1:]), 'wb') as f:
                    shutil.copyfileobj(t.extractfile(m), f)
    with zipfile.ZipFile(os.path.join(cache, 'sdl2.whl')) as z, open(sdl + '.part/libSDL2-2.0.so.0', 'wb') as f:
        f.write(z.read('sdl2dll/dll/libSDL2-2.0.so'))
    os.replace(sdl + '.part', sdl)
PY

ZIG="$CACHE/zig-0.17.1/ziglang/zig"
SDL="$CACHE/sdl-2.32.10"
APP="$WORK/AppDir"
mkdir -p "$WORK/obj" "$APP/usr/bin" "$APP/usr/lib" "$APP/usr/share/licenses"
cp "$SDL/libSDL2-2.0.so.0" "$APP/usr/lib/"

# Compile every current native module except the inspector's separate main().
cd "$ROOT"
echo "Compiling for x86_64, glibc $GLIBC..."
CFLAGS="-target x86_64-linux-gnu.$GLIBC -O2 -std=gnu11 -w -fno-sanitize=undefined"
export ZIG CFLAGS SDL WORK
{ for source in src/*.c; do [ "$source" = src/main.c ] || echo "$source"; done; echo platform/sdl/s3k_sdl.c; } |
    xargs -P "$(nproc)" -I{} sh -c \
    '"$ZIG" cc $CFLAGS -Iinclude -I"$SDL/include" -c "$1" -o "$WORK/obj/$(basename "$1" .c).o"' sh {}
"$ZIG" cc -target "x86_64-linux-gnu.$GLIBC" -s -o "$APP/usr/bin/s3k-sdl" "$WORK"/obj/*.o \
    "$SDL/libSDL2-2.0.so.0" -lm -Wl,-rpath,'$ORIGIN/../lib'
chmod 755 "$APP/usr/bin/s3k-sdl"
# The Sonic Jam layouts (LEVEL LAYOUTS), which the game reads beside itself.
mkdir -p "$APP/usr/bin/jam"
cp build/jam/normal.lay build/jam/easy.lay "$APP/usr/bin/jam/"
chmod 644 "$APP"/usr/bin/jam/*.lay

cat > "$APP/AppRun" <<'RUN'
#!/bin/sh
exec "${APPDIR:-$(dirname "$(readlink -f "$0")")}/usr/bin/s3k-sdl" "$@"
RUN
chmod 755 "$APP/AppRun"
cat > "$APP/s3k-dcrsdk.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Sonic 3 & Knuckles - DCRSDK Edition
Exec=s3k-sdl %f
Icon=s3k-dcrsdk
Categories=Game;
Terminal=false
DESKTOP
# The Windows icon's 256-pixel picture is a PNG inside the .ico.
python3 - platform/win32/dcrsdk.ico "$APP/s3k-dcrsdk.png" <<'PY'
import struct, sys
b = open(sys.argv[1], 'rb').read()
entries = [struct.unpack('<BBBBHHII', b[6 + 16 * i:22 + 16 * i]) for i in range(struct.unpack('<HHH', b[:6])[2])]
e = max(entries, key=lambda e: e[0] or 256)
open(sys.argv[2], 'wb').write(b[e[7]:e[7] + e[6]])
PY
cp "$APP/s3k-dcrsdk.png" "$APP/.DirIcon"
cp "$SDL/LICENSE.txt" "$APP/usr/share/licenses/SDL2.txt"
cp NOTICE.md "$APP/usr/share/licenses/NOTICE.md"
for licence in src/*LICENSE*; do [ ! -f "$licence" ] || cp "$licence" "$APP/usr/share/licenses/"; done

mksquashfs "$APP" "$WORK/app.squashfs" -root-owned -noappend -quiet -no-progress -comp gzip -b 131072
cat "$CACHE/runtime" "$WORK/app.squashfs" > "$WORK/$NAME"
chmod 755 "$WORK/$NAME"
# Copied under another name first, so an interrupted build leaves the last good one.
cp "$WORK/$NAME" "$OUT/.$NAME.new"
mv -f "$OUT/.$NAME.new" "$OUT/$NAME"
chmod 755 "$OUT/$NAME"
# For sharing: a .tar.gz keeps the permission to run, which a .zip made on Windows loses.
tar -C "$WORK" --owner=0 --group=0 -czf "$OUT/S3K_DCRSDK_Edition-linux-x86_64.tar.gz" "$NAME"
echo "Built: $OUT/$NAME"
echo "       $OUT/S3K_DCRSDK_Edition-linux-x86_64.tar.gz (the same, to share)"
echo 'Put it in a folder with your own supported ROM, allow it to run (chmod +x), and open it.'
