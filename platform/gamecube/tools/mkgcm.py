#!/usr/bin/env python3
"""Build a bootable GameCube disc image (GCM/ISO) for S3K-C.

    python3 mkgcm.py --dol s3k-gc.dol --apploader apploader.bin --files . -o s3k-gc.iso

Layout (offsets in bytes):
    0x0000  disc header (boot.bin, 0x440): ID, name, DOL/FST offsets
    0x0440  bi2.bin (0x2000): memory size, region
    0x2440  apploader header (0x20) + apploader code
    ...     main DOL, FST (file table + names), then every file from --files at the disc root

The files are the player's own ROM dumps. They are copied into the image unchanged and identified at
runtime by size + CRC-32; nothing is compiled into the DOL. The resulting image contains copyrighted
data once ROMs are added: it is for the player's own use and must not be distributed.
"""
import argparse, os, struct, sys, zlib

KNOWN = {
    (0x400000, 0x63522553): "Sonic 3 & Knuckles lock-on combination",
    (0x200000, 0x0658F691): "Sonic & Knuckles",
    (0x200000, 0x9BC192CE): "Sonic 3",
    # TONGARA-EXTRAS: the ROMs from Steam, one byte apart, which the game puts right (src/dcrsdk_rom.c)
    (0x400000, 0x0C06AA82): "Sonic 3 & Knuckles lock-on combination",
    (0x200000, 0xF4951D1F): "Sonic 3",
}
GC_MAGIC = 0xC2339F3D
ALIGN_FILE = 0x8000

def align(n, a): return (n + a - 1) // a * a

# opening.bnr: the banner the IPL's menu shows, and a file the IPL insists on: after the apploader it loads
# /opening.bnr, and without one it never marks the disc ready (it waits for the lid instead), so an IPL boot hangs
# during the boot animation. Original art only: a gradient with "S3K-C" / "DCRSDK" in a 3x5 pixel font.
FONT = {"S": (7,4,7,1,7), "3": (7,1,7,1,7), "K": (5,5,6,5,5), "-": (0,0,7,0,0), "C": (7,4,4,4,7),
        "D": (6,5,5,5,6), "R": (6,5,6,5,5), " ": (0,0,0,0,0)}

def banner_image() -> bytes:
    W, H = 96, 32
    px = [[0] * W for _ in range(H)]
    for y in range(H):                               # dark-to-light blue, top to bottom
        for x in range(W):
            b = 10 + (y * 16) // H
            px[y][x] = 0x8000 | (1 << 10) | (3 << 5) | b
    def text(t, x0, y0, scale, colour):
        for i, ch in enumerate(t):
            g = FONT[ch]
            for r in range(5):
                for c in range(3):
                    if g[r] & (4 >> c):
                        for dy in range(scale):
                            for dx in range(scale):
                                X, Y = x0 + (i * 4 + c) * scale + dx, y0 + r * scale + dy
                                if 0 <= X < W and 0 <= Y < H:
                                    px[Y][X] = colour
    text("S3K-C", (W - (5 * 4 - 1) * 3) // 2, 3, 3, 0xFFFF)          # white, large
    text("DCRSDK", (W - (6 * 4 - 1) * 2) // 2, 21, 2, 0x8000 | (31 << 10) | (26 << 5) | 6)   # gold
    out = bytearray()                                # RGB5A3, 4x4 tiles, tiles row-major
    for ty in range(0, H, 4):
        for tx in range(0, W, 4):
            for y in range(ty, ty + 4):
                for x in range(tx, tx + 4):
                    out += struct.pack(">H", px[y][x])
    return bytes(out)

def banner(region: str) -> bytes:
    def field(t, n): return t.encode("ascii")[: n - 1].ljust(n, b"\0")
    info = (field("Sonic 3 & Knuckles", 0x20) + field("DCRSDK", 0x20) +
            field("Sonic 3 & Knuckles - DCRSDK Edition", 0x40) + field("DCRSDK and Tongara", 0x40) +
            field("Native C translation, played from your own ROM.", 0x80))
    magic, langs = (b"BNR2", 6) if region == "pal" else (b"BNR1", 1)   # PAL: one block per language
    return magic + b"\0" * 0x1C + banner_image() + info * langs

def build_apploader(code: bytes) -> bytes:
    hdr = b"2026/12/03".ljust(16, b"\0")
    # The size is a 32-byte multiple: the real IPL loads the apploader by DVD DMA, which only moves whole 32-byte
    # blocks (Dolphin's Skip Main Menu boot does not care, so an odd size only broke IPL boots).
    size = align(len(code), 32)
    hdr += struct.pack(">III", 0x81200000, size, 0) + b"\0" * 4
    return hdr + code + b"\0" * (size - len(code))

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dol", required=True)
    ap.add_argument("--apploader", required=True)
    ap.add_argument("--files", required=True, help="folder holding your ROM dump(s), and jam/ for the Sonic Jam packs")
    ap.add_argument("-o", "--output", required=True)
    ap.add_argument("--id", default="GS3C", help="4-character game code (homebrew, not a retail ID)")
    ap.add_argument("--maker", default="NW")
    ap.add_argument("--name", default="Sonic 3 & Knuckles C translation (S3K-C)")
    ap.add_argument("--region", choices=["ntsc-j", "ntsc-u", "pal"], default="ntsc-u")
    a = ap.parse_args()

    dol = open(a.dol, "rb").read()
    if len(dol) < 0x100: sys.exit("mkgcm: DOL too small")
    loader = build_apploader(open(a.apploader, "rb").read())

    # Collect and check the player's files.
    files = []
    if not os.path.isdir(a.files): sys.exit(f"mkgcm: {a.files} is not a folder")
    # DCRSDK LEVEL LAYOUTS: the Sonic Jam packs the player made (tools/pack_jam_layouts.py), from disc/jam/
    # (same layout as the Dreamcast's jam/). Stored at the disc root under their own names; read at startup.
    jam = []
    for name in ("normal.lay", "easy.lay"):
        path = os.path.join(a.files, "jam", name)
        if os.path.isfile(path):
            data = open(path, "rb").read()
            if 12 <= len(data) <= 0x100000:
                print(f"mkgcm: jam/{name}: Sonic Jam layouts ({len(data)} bytes)"); jam.append((name, data))
            else:
                print(f"mkgcm: skipping jam/{name}: unexpected size {len(data)}", file=sys.stderr)
    for name in sorted(os.listdir(a.files)):
        path = os.path.join(a.files, name)
        if not os.path.isfile(path) or name.startswith("."): continue
        if os.path.getsize(path) not in (0x200000, 0x400000): continue   # only ROM-sized files are candidates
        data = open(path, "rb").read()
        kind = KNOWN.get((len(data), zlib.crc32(data) & 0xFFFFFFFF))
        if kind is None:
            print(f"mkgcm: skipping {name}: not a supported unmodified dump (size {len(data):#x}, "
                  f"CRC-32 {zlib.crc32(data) & 0xFFFFFFFF:08X})", file=sys.stderr)
            continue
        print(f"mkgcm: {name}: {kind}")
        files.append((name, data))
    kinds = {KNOWN[(len(d), zlib.crc32(d) & 0xFFFFFFFF)] for _, d in files}
    if not ("Sonic 3 & Knuckles lock-on combination" in kinds or "Sonic & Knuckles" in kinds):
        sys.exit(f"mkgcm: no usable ROM in {a.files} (put your own unmodified dump there: the lock-on combination, "
                 "or Sonic & Knuckles [+ Sonic 3])")
    files += jam
    files.append(("opening.bnr", banner(a.region)))

    # Place everything.
    loader_off = 0x2440
    dol_off = align(loader_off + len(loader), 0x100)
    names = b"\0"                                      # offset 0: root's (unused) name
    name_offs = []
    for n, _ in files:
        name_offs.append(len(names)); names += n.encode("ascii", "replace") + b"\0"
    entries = len(files) + 1
    fst_off = align(dol_off + len(dol), 0x100)
    fst_size = entries * 12 + len(names)
    pos = align(fst_off + fst_size, ALIGN_FILE)
    placed = []
    for (n, d), no in zip(files, name_offs):
        placed.append((no, pos, d)); pos = align(pos + len(d), ALIGN_FILE)
    total = align(pos, ALIGN_FILE)

    fst = struct.pack(">BBHII", 1, 0, 0, 0, entries)          # root directory: flags=1, next=entry count
    for no, off, d in placed:
        fst += struct.pack(">I", no & 0xFFFFFF) + struct.pack(">II", off, len(d))   # flags byte 0 = file
    fst += names

    img = bytearray(total)
    # boot.bin
    img[0:4] = a.id.encode()[:4].ljust(4, b"0")
    img[4:6] = a.maker.encode()[:2].ljust(2, b"0")
    struct.pack_into(">I", img, 0x1C, GC_MAGIC)
    nm = a.name.encode("ascii", "replace")[:0x3DF]
    img[0x20:0x20 + len(nm)] = nm
    struct.pack_into(">IIII", img, 0x420, dol_off, fst_off, fst_size, fst_size)
    # bi2.bin
    struct.pack_into(">I", img, 0x440 + 0x04, 0x01800000)    # simulated memory size: 24 MB
    struct.pack_into(">I", img, 0x440 + 0x18, {"ntsc-j": 0, "ntsc-u": 1, "pal": 2}[a.region])
    # payload
    img[loader_off:loader_off + len(loader)] = loader
    img[dol_off:dol_off + len(dol)] = dol
    img[fst_off:fst_off + len(fst)] = fst
    for _, off, d in placed: img[off:off + len(d)] = d

    with open(a.output, "wb") as f: f.write(img)
    print(f"mkgcm: wrote {a.output} ({total / 1048576:.1f} MB): apploader {loader_off:#x}, DOL {dol_off:#x}, "
          f"FST {fst_off:#x}, {len(files) - len(jam) - 1} ROM file(s), {len(jam)} Jam layout pack(s), banner. Personal use only - do not distribute.")

if __name__ == "__main__":
    main()
