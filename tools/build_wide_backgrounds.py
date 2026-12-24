"""Tongara's DCRSDK Extras: WIDESCREEN backgrounds for the data select and the
competition screens, from the Sonic Origins pictures in assets/origins
(wide-save-select.png and wide-competition.png, 432 by 240, the same picture
in two sets of colours).

Writes src/dcrsdk_wide_backgrounds.c: the 8 by 8 tiles (4 bits a pixel, at
most WIDE_TILES of them, from tile 1 as the S3 menu background's art is), one
64 by 28 cell map for a 64 cell plane at screen column 0 = plane column 0, and
for each picture the colours for palette entries 1 to 11. Entries 0 and 12
to 15 are the save slots' and menus' own (black, red, yellow, dark), so only
the picture's white (entry 1, EEE as theirs is) and its ten other colours are
set.

The picture is 424 by 224 on screen: the 320 wide view plus 52 pixels each
side, from (4, 8) in the 432 by 240 file. Plane columns 57 to 63 hold the left
margin and 0 to 46 the rest; 47 to 56 are never seen and stay blank.

Too many different tiles for the room the menus give them, so the closest
pairs are merged (fewest uses first) until they fit."""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
WIDE_TILES = 670                 # tiles 1 to 0x29e, up to the next art
MARGIN = 52
names = ['wide-save-select.png', 'wide-competition.png']
pics = [np.array(Image.open(root / 'assets/origins' / n).convert('RGB')) for n in names]
assert all(p.shape == (240, 432, 3) for p in pics)

def md(c):                       # 0x20 steps, as the Mega Drive's own colours are
    return ((int(c[2]) >> 5) << 9) | ((int(c[1]) >> 5) << 5) | ((int(c[0]) >> 5) << 1)

# Colour indices from the first picture; the second must be the same shapes.
flat = pics[0].reshape(-1, 3)
colours, inverse = np.unique(flat, axis=0, return_inverse=True)
assert len(colours) <= 11, len(colours)
order = sorted(range(len(colours)), key=lambda i: (md(colours[i]) != 0xeee, i))
assert md(colours[order[0]]) == 0xeee
entry = np.zeros(len(colours), np.uint8)
for slot, i in enumerate(order):
    entry[i] = 1 + slot          # white is 1, the rest 2 to 11
index = entry[inverse.reshape(-1)].reshape(240, 432)
palettes = []
for p in pics:
    pal = [0] * 12
    for e, c in zip(index.reshape(-1), p.reshape(-1, 3)):
        pass
    seen = {}
    for e, c in zip(index.reshape(-1)[::7], p.reshape(-1, 3)[::7]):
        seen.setdefault(int(e), md(c))
    for e, c in zip(index.reshape(-1), p.reshape(-1, 3)):
        if int(e) not in seen:
            seen[int(e)] = md(c)
    for e, v in seen.items():
        pal[e] = v
    palettes.append(pal[1:12])

# Cells: plane column k shows screen x 8k (k < 47) or 8k - 512 (k > 56).
cells = {}
for row in range(28):
    for k in list(range(0, 47)) + list(range(57, 64)):
        sx = 8 * k if k < 47 else 8 * k - 512
        px = sx + MARGIN + 4
        cells[(row, k)] = index[row * 8 + 8: row * 8 + 16, px: px + 8]

def flips(t):
    return [(t, 0), (t[:, ::-1], 0x800), (t[::-1], 0x1000), (t[::-1, ::-1], 0x1800)]

unique, uses, place = [], [], {}
lookup = {}
for key, t in cells.items():
    for f, bits in flips(t):
        hit = lookup.get(f.tobytes())
        if hit is not None:
            place[key] = (hit, bits)
            uses[hit] += 1
            break
    else:
        lookup[t.tobytes()] = len(unique)
        place[key] = (len(unique), 0)
        unique.append(t)
        uses.append(1)
print(len(unique), 'different tiles')

# Merge the nearest pairs (by colour) until they fit.
rgb = colours[np.argsort(entry)].astype(float)  # rgb of entries 1.. in order
lut = np.zeros((12, 3)); lut[1:1 + len(colours)] = rgb
vec = np.array([lut[t].reshape(-1) for t in unique])
alias = list(range(len(unique)))
alive = set(range(len(unique)))
best = {}                        # tile -> (cost, target, bits)
def nearest(i):
    variants = [(lut[f].reshape(-1), bits) for f, bits in flips(unique[i])]
    out = None
    others = sorted(alive - {i})
    o = vec[others]
    for v, bits in variants:
        d = ((o - v) ** 2).sum(1)
        j = int(d.argmin())
        if out is None or d[j] < out[0]:
            out = (float(d[j]), others[j], bits)
    return out
flipbits = {}
while len(alive) > WIDE_TILES:
    cand = None
    for i in alive:
        if i not in best or best[i][1] not in alive:
            best[i] = nearest(i)
        cost = best[i][0] * uses[i]
        if cand is None or cost < cand[0]:
            cand = (cost, i)
    _, i = cand
    _, j, bits = best[i]
    alive.discard(i)
    alias[i] = j
    flipbits[i] = bits           # tile i drawn as tile j with these flips
    uses[j] += uses[i]
    for k in [k for k in best if best[k][1] == i]:
        del best[k]

def resolve(i, bits):
    while alias[i] != i:
        bits ^= flipbits[i]
        i = alias[i]
    return i, bits
kept = sorted(alive)
number = {t: n + 1 for n, t in enumerate(kept)}   # tile 1 onwards
plane = [0] * (64 * 28)
for (row, k), (t, bits) in place.items():
    t, bits = resolve(t, bits)
    plane[row * 64 + k] = number[t] | bits

def tile_bytes(t):
    out = bytearray()
    for r in t:
        for x in range(0, 8, 2):
            out.append((int(r[x]) << 4) | int(r[x + 1]))
    return out
art = b''.join(tile_bytes(unique[t]) for t in kept)

def c_bytes(data, per=24):
    return ',\n'.join('    ' + ','.join(str(b) for b in data[i:i + per]) for i in range(0, len(data), per))
def c_words(data, per=16):
    return ',\n'.join('    ' + ','.join('0x%04x' % w for w in data[i:i + per]) for i in range(0, len(data), per))
src = f'''/* Generated by tools/build_wide_backgrounds.py from assets/origins/
 * wide-save-select.png and wide-competition.png (Sonic Origins). Tongara's
 * DCRSDK Extras: WIDESCREEN backgrounds; see src/dcrsdk_widescreen.c. */
#include "dcrsdk_extras.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN

const unsigned dcrsdk_wide_background_tile_count = {len(kept)}u;
const uint8_t dcrsdk_wide_background_tiles[{len(art)}] = {{
{c_bytes(art)}
}};
/* 64 by 28 cells: tile (from 1) and flips; the palette line is added when drawn. */
const uint16_t dcrsdk_wide_background_map[64 * 28] = {{
{c_words(plane)}
}};
/* Palette entries 1 to 11: the data select's colours, then the competition's. */
const uint16_t dcrsdk_wide_background_palette[2][11] = {{
{{
{c_words(palettes[0], 11)}
}}, {{
{c_words(palettes[1], 11)}
}}
}};

#else
typedef int dcrsdk_wide_backgrounds_unused;
#endif
'''
(root / 'src/dcrsdk_wide_backgrounds.c').write_text(src)
print(len(kept), 'tiles written')
