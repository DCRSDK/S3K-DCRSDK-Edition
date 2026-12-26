#!/usr/bin/env python3
"""Packs the DARE and team pictures for 'DCRSDK/Credits Screen.asm'.

Reads the port's own: src/dcrsdk_art_splash.inc, _dare.inc and _team.inc, and the
letters in src/dcrsdk_credits_screen.c. A picture is its
palette, its tiles and the maps of planes B and A, in one Kosinski archive. It is a fifth
smaller with each tile's bytes in columns, not rows, and each tile number in the maps as its
distance from the last one: 0 is an empty tile, and $8000 the last tile again."""
import re
from pathlib import Path
from kosinski import kos, unkos

HERE = Path(__file__).resolve().parent.parent
SOURCE = HERE.parents[2] / "src"


def arrays(name):
    text = (SOURCE / f"dcrsdk_art_{name}.inc").read_text()
    return {m[1]: [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\b\d+\b", m[2])]
            for m in re.finditer(name + r"_(\w+)\[[^=]*= \{(.*?)\n\};", text, re.S)}


def words(values):
    return b"".join(v.to_bytes(2, "big") for v in values)


def pack(name):
    a = arrays(name)
    tiles = a["tiles"]
    columns = bytes(tiles[t + row * 4 + column] for t in range(0, len(tiles), 32)
                    for column in range(4) for row in range(8))
    last, maps = 0, []
    for tile in a["map_b"] + a["map_a"]:
        if tile == 0:
            maps.append(0)
            continue
        distance = tile - last & 0xFFFF
        assert distance != 0x8000
        maps.append(distance or 0x8000)
        last = tile
    palette = a["palette"] + [0] * (64 - len(a["palette"]))      # the words' line is put in later
    return words(palette) + columns + words(maps), len(tiles)


def letters():
    """The letters made for the last, as the special stage results have theirs: 8 dots across
    and 16 down at a time. Their four colours have those letters' numbers, but for 3."""
    text = (SOURCE / "dcrsdk_credits_screen.c").read_text()
    art = bytearray()
    for width, rows in re.findall(r"\{ '\\?.', (\d+), \{\s*(\"[0-4\s\",]*)\} \}", text):
        rows = re.findall(r"[0-4]{24}", rows)
        for column in range((int(width) + 7) // 8):
            for row in rows:
                art += bytes.fromhex(row[column * 8:column * 8 + 8].translate(str.maketrans("01234", "01cd3")))
    assert len(art) == 14 * 64
    return bytes(art)


(HERE / "All Emeralds Letters.kos").write_bytes(kos(letters()))
for name, out in (("splash", "Splash"), ("dare", "Credits"), ("team", "All Emeralds")):
    data, size = pack(name)
    packed = kos(data)
    assert unkos(packed)[0] == data
    (HERE / f"{out}.kos").write_bytes(packed)
    print(out, size, "bytes of tiles; packed", len(packed))
