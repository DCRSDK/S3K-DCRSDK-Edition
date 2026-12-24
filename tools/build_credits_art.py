#!/usr/bin/env python3
"""Build src/dcrsdk_art_dare.inc and src/dcrsdk_art_team.inc from the pictures in assets/credits.

TONGARA-EXTRAS: the pictures behind the CREDITS screen and the screen for all 14 Emeralds, as
Mega Drive tiles, a 40 x 28 plane map and palettes. They are shown in shadow, at half brightness,
so a colour's level here (0 to 4 of 7) is seen as half of that. The splash screen's, the same as the
CREDITS screen's, is at full brightness (0 to 7). Needs Pillow.
"""
import math
import random
import sys
from PIL import Image

PICTURES = [('dare', 'assets/credits/dare.bmp'), ('team', 'assets/credits/team.png'), ('splash', 'assets/credits/dare.bmp')]
LINES = {'dare': 3, 'team': 3, 'splash': 4}                  # the palette lines each may use: the text has the last (the splash has no text)


TOP = {'dare': 4, 'team': 4, 'splash': 7}       # the brightest level


def level(v, top):
    return round(v / 255 * top)


def pack(wants, count, path):
    """Palette lines of 15 colours at most (0 is black), so that every cell's colours are in one line or, the
    rest on the other plane, in two: tried in different orders, the same ones each time, until one fits."""
    wants = sorted(set(wants), key=lambda s: (-len(s), sorted(s)))
    colours = sorted(set().union(*wants))
    dice = random.Random(1)
    best = None
    for turn in range(3000):
        lines = [set() for _ in range(count)]
        for want in sorted(wants, key=lambda s: -len(s) + (dice.random() * 8 if turn else 0)):
            fits = [(len(want - line), i) for i, line in enumerate(lines) if len(line | want) <= 15]
            if fits:
                lines[min(fits)[1]] |= want
        for c in colours:
            if not any(c in line for line in lines):
                min(lines, key=len).add(c)
        if max(map(len, lines)) > 15:
            continue
        place, split = {}, 0
        for want in wants:
            pair = min(((not want <= lines[a], a, b) for a in range(count) for b in range(count)
                        if want <= lines[a] | lines[b]), default=None)
            if pair is None:
                break
            place[want] = pair[1:]
            split += pair[0]
        else:
            if best is None or split < best[0]:
                best = (split, [sorted(line) for line in lines], place)
    if best is None:
        return pack_by_steps(wants, colours, count, path)
    return best[1], best[2]


def pack_by_steps(wants, colours, count, path):
    """The same, where no order fits: from any palettes, one colour put in or changed at a time (the same steps
    each time), kept while the cells fit no worse, until every cell is in one line or two."""
    dice = random.Random(1)
    lines = [set() for _ in range(count)]
    for i, c in enumerate(colours):
        lines[i % count].add(c)

    def cost():
        total = 0
        for want in wants:
            left = [want - line for line in lines]
            if all(left):
                total += 1 if any(not (left[a] - lines[b]) for a in range(count) for b in range(count)) else 40
        return total + 200 * sum(not any(c in line for line in lines) for c in colours)

    now = cost()
    for step in range(60000):
        kept = [set(line) for line in lines]
        line = dice.choice(lines)
        if len(line) == 15 or (line and dice.random() < 0.3):
            line.remove(dice.choice(sorted(line)))
        line.add(dice.choice(colours))
        new = cost()
        if new <= now or dice.random() < math.exp((now - new) / max(0.05, 6 * (1 - step / 45000))):
            now = new
        else:
            lines[:] = kept
    place = {}
    for want in wants:
        pair = min(((not want <= lines[a], a, b) for a in range(count) for b in range(count)
                    if want <= lines[a] | lines[b]), default=None)
        if pair is None:
            sys.exit('%s: no palettes hold it' % path)
        place[want] = pair[1:]
    return [sorted(line) for line in lines], place


def build(name, path):
    im = Image.open(path).convert('RGB')
    assert im.size == (320, 224), path
    px = im.load()
    cells = [[tuple(level(c, TOP[name]) for c in px[cx * 8 + x, cy * 8 + y]) for y in range(8) for x in range(8)]
             for cy in range(28) for cx in range(40)]
    lines, place = pack([frozenset(cell) - {(0, 0, 0)} for cell in cells], LINES[name], path)
    tiles, seen = [bytes(32)], {bytes(32): 0}
    maps = [[], []]                              # plane B's, and plane A's for the colours of a second line
    for cell in cells:
        a, b = place[frozenset(cell) - {(0, 0, 0)}]
        first = [lines[a].index(c) + 1 if c in lines[a] else 0 for c in cell]
        second = [0 if c in lines[a] or c == (0, 0, 0) else lines[b].index(c) + 1 for c in cell]
        for cmap, line, index in ((maps[0], a, first), (maps[1], b, second)):
            tile = bytes(index[i] << 4 | index[i + 1] for i in range(0, 64, 2))
            if tile not in seen:
                seen[tile] = len(tiles)
                tiles.append(tile)
            cmap.append(line << 13 | seen[tile] if seen[tile] else 0)
    return lines, tiles, maps


for name, path in PICTURES:
    out = 'src/dcrsdk_art_%s.inc' % name
    with open(out, 'w', newline='\n') as o:
        o.write('/* TONGARA-EXTRAS: generated by tools/build_credits_art.py from %s. Do not edit. */\n' % path)
        lines, tiles, maps = build(name, path)
        print(name, len(tiles), 'tiles,', [len(l) for l in lines], 'colours,', sum(w != 0 for w in maps[1]), 'cells on both planes')
        o.write('static const uint16_t %s_palette[%d][16] = {\n' % (name, len(lines)))
        for line in lines:
            words = [0] + [b * 2 << 8 | g * 2 << 4 | r * 2 for r, g, b in line]
            o.write('    { ' + ', '.join('0x%03x' % w for w in words + [0] * (16 - len(words))) + ' },\n')
        o.write('};\nstatic const uint8_t %s_tiles[%d] = {\n' % (name, len(tiles) * 32))
        for t in tiles:
            o.write('    ' + ','.join('0x%02x' % b for b in t) + ',\n')
        for plane, cmap in zip('ba', maps):
            o.write('};\nstatic const uint16_t %s_map_%s[40 * 28] = {\n' % (name, plane))
            for i in range(0, len(cmap), 20):
                o.write('    ' + ','.join('0x%04x' % w for w in cmap[i:i + 20]) + ',\n')
        o.write('};\n')
