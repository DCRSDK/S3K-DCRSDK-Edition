"""Make the LEVEL LAYOUTS packs from Sonic Jam's Sonic & Knuckles layouts.

The layouts are the player's own: extracted from their copy of Sonic Jam (Devon's
extraction, "Sonic Jam Object Layouts (Sonic 3 & Knuckles)", has one folder per
mode). Nothing here contains layout data; this only rearranges those files.

    python tools/pack_jam_layouts.py "<extraction>/Sonic & Knuckles (Normal)" disc/jam/normal.lay
    python tools/pack_jam_layouts.py "<extraction>/Sonic & Knuckles (Easy)"   disc/jam/easy.lay

Use the "Sonic & Knuckles (...)" folders, not "Sonic 3 (...)": the lock-on game loads
Sonic & Knuckles' layouts for every zone, Sonic 3's included. Format: see
src/dcrsdk_jam_layouts.c."""
import os, struct, sys

# (zone, act) -> file stem, as the lock-on ROM's Offs_ObjectLayout/Offs_RingLayout tables
# point (checked against Jam's "Original" folder, which matches the ROM).
ZONES = {
    (0x00, 0): "AIZ1", (0x00, 1): "AIZ2", (0x01, 0): "HCZ1", (0x01, 1): "HCZ2",
    (0x02, 0): "MGZ1", (0x02, 1): "MGZ2", (0x03, 0): "CNZ1", (0x03, 1): "CNZ2",
    (0x04, 0): "FBZ1", (0x04, 1): "FBZ2", (0x05, 0): "ICZ1", (0x05, 1): "ICZ2",
    (0x06, 0): "LBZ1", (0x06, 1): "LBZ2", (0x07, 0): "MHZ1", (0x07, 1): "MHZ2",
    (0x08, 0): "SOZ1", (0x08, 1): "SOZ2", (0x09, 0): "LRZ1", (0x09, 1): "LRZ2",
    (0x0A, 0): "SSZ1", (0x0A, 1): "SSZ2", (0x0B, 0): "DEZ1", (0x0B, 1): "DEZ2",
    (0x0C, 0): "DDZ1", (0x0C, 1): "DDZ2", (0x0D, 0): "Ending", (0x0D, 1): "Ending",
    (0x0E, 0): "ALZ", (0x0E, 1): "ALZ", (0x0F, 0): "BPZ", (0x0F, 1): "BPZ",
    (0x10, 0): "DPZ", (0x10, 1): "DPZ", (0x11, 0): "CGZ", (0x11, 1): "CGZ",
    (0x12, 0): "EMZ", (0x12, 1): "EMZ", (0x13, 0): "Gumball", (0x13, 1): "Gumball",
    (0x14, 0): "Pachinko", (0x14, 1): "Pachinko", (0x15, 0): "Slots", (0x15, 1): "Slots",
    (0x16, 0): "LRZ3", (0x16, 1): "HPZ", (0x17, 0): "DEZ3", (0x17, 1): "HPZMini",
}
# The Glowing Spheres stage's rings are not in the ROM's format (no header); Jam's are
# unchanged in every mode, so the ROM's stay.
SKIP_RINGS = {0x14}
SENTINEL = b"\xff\xff\x00\x00\x00\x00"

def check(stem, kind, data):
    size = 6 if kind == 0 else 4
    if len(data) < size or len(data) % size not in ((0,) if kind == 0 else (0, 2)):   # rings end in a lone $FFFF
        sys.exit(f"{stem}: {len(data)} bytes is not whole {size}-byte records")
    if kind == 0 and data[-6:-4] != b"\xff\xff":
        sys.exit(f"{stem}: object layout does not end with $FFFF")
    if kind == 1 and data[:4] != b"\0\0\0\0":
        sys.exit(f"{stem}_Rings: ring layout does not start with its zero header")

def main(folder, out):
    entries, blob, seen = [], bytearray(), {}
    for (zone, act), stem in ZONES.items():
        for kind in (0, 1):
            if kind == 1 and zone in SKIP_RINGS:
                continue
            path = os.path.join(folder, stem + ("_Rings" if kind else "") + ".bin")
            if not os.path.exists(path):
                print("missing (the ROM's stays):", os.path.basename(path)); continue
            data = open(path, "rb").read()
            check(stem, kind, data)
            key = (stem, kind)
            if key not in seen:
                if kind == 0:
                    blob += SENTINEL
                seen[key] = (len(blob), len(data)); blob += data
            entries.append((zone, act, kind) + seen[key])
    head = b"S3KJAMLY" + struct.pack(">HH", 1, len(entries))
    base = len(head) + 12 * len(entries)
    table = b"".join(struct.pack(">BBBBII", z, a, k, 0, base + o, n) for z, a, k, o, n in entries)
    pack = head + table + bytes(blob)
    if len(pack) >= 0x80000:
        sys.exit("pack too big for its window")
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, "wb").write(pack)
    print(f"{out}: {len(entries)} layouts, {len(pack)} bytes")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
