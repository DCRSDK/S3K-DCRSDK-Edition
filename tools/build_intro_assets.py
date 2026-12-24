"""Builds src/dcrsdk_intro_assets.c from the intro art in assets/intro
and assets/surfboard.

The Tornado's empty cockpit: Origins draws the Tornado body without its pilot,
and that body lines up pixel for pixel with the Mega Drive intro plane. Six of
the plane's tiles hold Tails' head; this makes those six tiles from the Origins
body, so the plane can be shown empty once Tails has climbed out.

The sand puff is eight 32x32 frames. Each frame becomes one 4x4 tile sprite
(16 tiles of 8x8 pixels, 4 bits a pixel, in the column order the Mega Drive
uses for sprites). Colours are mapped to palette line 1 of Angel Island Zone,
which holds the beach colours. The darkest sand brown in the Origins art has
no match on that line, so it uses the nearest one.

The surfboard opening's Sonic and board (assets/surfboard, from iCloudius's
"S3 Surfboard Sprites" mod for Sonic 3 A.I.R.) are 8 bit images whose colour
numbers are already Sonic's palette line 0. Each frame, placed about the
centre its .json gives, is cut into sprite pieces of up to 4x4 tiles, one for
each 32x32 block it covers, trimmed to the tiles it uses; the 8x8 grid is
shifted to whichever of its 64 places needs the fewest tiles. Index 0 and the
sheet's green border (index 255) are see-through.

Needs Pillow. Run from the repository root:
    python tools/build_intro_assets.py
"""
from pathlib import Path
import json

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/intro"
SURF = ROOT / "assets/surfboard"
OUTPUT = ROOT / "src/dcrsdk_intro_assets.c"

# Origins colour to AIZ palette line 1 index. Line 1 at the beach:
# 0000 0EEE 0AEC 08E8 04A4 0282 0262 0240 048C 0244 0240 0E22 0ACE 0888 0644 0000
SAND_COLOURS = {
    (224, 224, 224): 1,   # 0EEE, light grey
    (192, 128, 64): 8,    # 048C, mid brown
    (224, 192, 160): 12,  # 0ACE, light sand
    (160, 96, 64): 8,     # 046A has no match on line 1; 048C is nearest
}


TILE_BYTES = 32


def pack_tile(colour_at, left, top):
    """One 8x8 tile, 4 bits a pixel, from colour_at(x, y)."""
    out = bytearray()
    for y in range(top, top + 8):
        for x in range(left, left + 8, 2):
            out.append(colour_at(x, y) << 4 | colour_at(x + 1, y))
    return out


def mapped_colours(image, colours):
    """colour_at for a palette image: index 0 is see-through, the rest are
    looked up by their RGB in colours."""
    pixels = image.load()
    palette = image.getpalette()

    def colour_at(x, y):
        index = pixels[x, y]
        return colours[tuple(palette[index * 3:index * 3 + 3])] if index else 0
    return colour_at


def frame_tiles(image, cell):
    """The 16 tiles of one 32x32 cell, column by column."""
    colour_at = mapped_colours(image, SAND_COLOURS)
    out = bytearray()
    for tile_x in range(4):
        for tile_y in range(4):
            out += pack_tile(colour_at, cell * 32 + tile_x * 8, tile_y * 8)
    return out


# Origins colour to the intro plane's palette index (palette line 0), matched
# against the Mega Drive plane where the two are the same.
TORNADO_COLOURS = {
    (32, 32, 32): 15, (32, 64, 192): 3, (96, 96, 128): 14, (128, 0, 0): 7,
    (160, 160, 192): 13, (192, 192, 224): 12, (224, 0, 0): 6, (224, 128, 0): 9,
    (224, 160, 0): 8, (224, 224, 224): 1,
}
# The cockpit sprite piece of Map_AIZIntroPlane frame 0: 4x4 tiles at (-12, -24)
# from the plane's origin. Its top two rows of the first three columns hold
# Tails' head. Tile n of the piece is column n / 4, row n % 4.
COCKPIT_PIECE_X, COCKPIT_PIECE_Y = -12, -24
COCKPIT_TILES = (0, 1, 4, 5, 8, 9)
COCKPIT_PIECE_FIRST_TILE = 0x1a          # the piece's first tile in the plane's art
TORNADO_PIVOT_X, TORNADO_PIVOT_Y = -60, -32


def cockpit_tiles(image):
    """The six cockpit tiles from the Origins body."""
    colour_at = mapped_colours(image, TORNADO_COLOURS)
    out = bytearray()
    for tile in COCKPIT_TILES:
        out += pack_tile(colour_at, COCKPIT_PIECE_X + (tile // 4) * 8 - TORNADO_PIVOT_X,
                         COCKPIT_PIECE_Y + (tile % 4) * 8 - TORNADO_PIVOT_Y)
    return out


SEE_THROUGH = (0, 255)


def frame_pixels(sheet, name):
    """The frame's opaque pixels as {(x, y): colour}, about its centre."""
    meta = json.loads((SURF / sheet).read_text())[name]
    image = Image.open(SURF / meta["File"])
    left, top, width, height = map(int, meta["Rect"].split(","))
    centre_x, centre_y = map(int, meta["Center"].split(","))
    pixels = {}
    for y in range(height):
        for x in range(width):
            colour = image.getpixel((left + x, top + y))
            if colour not in SEE_THROUGH:
                pixels[(x - centre_x, y - centre_y)] = colour
    return pixels


def cut_frame(pixels):
    """Sprite pieces (y, size, tile, x, as the ROM lays them out) and their tiles."""
    best = None
    for shift_x in range(8):
        for shift_y in range(8):
            cells = set(((x + shift_x) // 8, (y + shift_y) // 8) for x, y in pixels)
            blocks = {}
            for cell in cells:
                blocks.setdefault((cell[0] // 4, cell[1] // 4), []).append(cell)
            rects = []
            for block in sorted(blocks.values()):
                xs = [c[0] for c in block]
                ys = [c[1] for c in block]
                rects.append((min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1))
            tiles = sum(w * h for _, _, w, h in rects)
            if best is None or tiles < best[0]:
                best = (tiles, shift_x, shift_y, rects)
    _, shift_x, shift_y, rects = best
    pieces = bytearray()
    tiles = bytearray()
    colour_at = lambda x, y: pixels.get((x, y), 0)
    for cell_x, cell_y, width, height in rects:
        tile_number = len(tiles) // TILE_BYTES
        x = cell_x * 8 - shift_x
        y = cell_y * 8 - shift_y
        pieces += bytes([y & 0xff, ((width - 1) << 2) | (height - 1),
                         tile_number >> 8, tile_number & 0xff, (x >> 8) & 0xff, x & 0xff])
        for column in range(width):          # the Mega Drive's sprite tile order
            for row in range(height):
                tiles += pack_tile(colour_at, x + column * 8, y + row * 8)
    return pieces, tiles


def art_frames(prefix, c_name, sheet, names):
    """C arrays for a set of frames: their tiles, pieces and where each starts."""
    all_pieces = bytearray()
    all_tiles = bytearray()
    table = []
    for name in names:
        pieces, tiles = cut_frame(frame_pixels(sheet, name))
        table.append("    { %d, %d, %d, %d }," % (len(all_tiles) // TILE_BYTES, len(tiles) // TILE_BYTES,
                                                  len(all_pieces) // 6, len(pieces) // 6))
        all_pieces += pieces
        all_tiles += tiles
    return [
        "const DcrsdkArtFrame %s_frames[%s_FRAMES] = {" % (c_name, prefix),
        *table,
        "};",
        "",
        "const uint8_t %s_pieces[] = {" % c_name,
        c_bytes(all_pieces),
        "};",
        "",
        "const uint8_t %s_tiles[] = {" % c_name,
        c_bytes(all_tiles),
        "};",
        "",
    ]


def c_bytes(data, indent="    "):
    lines = []
    for start in range(0, len(data), 16):
        chunk = ", ".join("0x%02x" % b for b in data[start:start + 16])
        lines.append(indent + chunk + ",")
    return "\n".join(lines)


def main():
    meta = json.loads((SOURCE / "sand-puff.json").read_text())
    image = Image.open(SOURCE / "sand-puff.png")
    frames = meta["frames"]

    parts = [
        "/* Generated by tools/build_intro_assets.py from assets/intro and assets/surfboard. Do not edit. */",
        '#include "dcrsdk_intro.h"',
        "",
        "#if S3K_TONGARA_EXTRAS",
        "",
        "/* Sonic Origins sand puff (3K_AIZ Objects2, animation \"Sand Puff\"). */",
        "const uint8_t dcrsdk_sand_puff_frame_lengths[DCRSDK_SAND_PUFF_FRAMES] = { %s };"
        % ", ".join(str(f["frames"]) for f in frames),
        "",
        "const uint8_t dcrsdk_sand_puff_tiles[DCRSDK_SAND_PUFF_FRAMES][DCRSDK_SAND_PUFF_TILES * TILE_BYTES] = {",
    ]
    for frame in frames:
        parts.append("    {")
        parts.append(c_bytes(frame_tiles(image, frame["cell"]), "        "))
        parts.append("    },")
    parts += ["};", ""]

    tornado = Image.open(SOURCE / "tornado-body.png")
    parts += [
        "/* Sonic Origins Tornado body (3K_Tornado), the six intro plane tiles that",
        " * hold Tails' head, drawn empty. dcrsdk_tornado_cockpit_tile gives where each",
        " * goes, counted from the plane's first tile. */",
        "const uint8_t dcrsdk_tornado_cockpit_tile[DCRSDK_TORNADO_COCKPIT_TILES] = { %s };"
        % ", ".join(str(COCKPIT_PIECE_FIRST_TILE + t) for t in COCKPIT_TILES),
        "",
        "const uint8_t dcrsdk_tornado_empty_cockpit[DCRSDK_TORNADO_COCKPIT_TILES * TILE_BYTES] = {",
        c_bytes(cockpit_tiles(tornado)),
        "};",
        "",
    ]
    parts += ["#if DCRSDK_INTRO_SURFING", "",
              "/* Sonic on the surfboard, Sonic 3 style (iCloudius, \"S3 Surfboard Sprites\"):",
              " * frames 1 to 9 of the surfboard opening's Sonic. */"]
    parts += art_frames("DCRSDK_SURF_SONIC", "dcrsdk_surf_sonic", "Hang10.json",
                        ["Hang_10_0x%02d" % i for i in range(1, 10)])
    parts += ["/* The surfboard on its own, Sonic 3 style (iCloudius): frames 1 to 4. */"]
    parts += art_frames("DCRSDK_SURF_BOARD", "dcrsdk_surf_board", "Surfboard.json",
                        ["Surfboard_0x%02d" % i for i in range(1, 5)])
    parts += ["#endif", "", "#else", "typedef int dcrsdk_intro_assets_unused;", "#endif", ""]
    OUTPUT.write_text("\n".join(parts), newline="\n")
    print("Wrote", OUTPUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
