#!/usr/bin/env python3
"""Makes Tails' art, and Knuckles' in the cutscenes, smaller. Run in the skdisasm folder.

A frame is loaded as runs of tiles, and the original art has many of them more than once:
Tails' in his own, Knuckles' in his normal art. Each is kept once here, over the end of another
where they match. The frames load the same tiles in as many runs as they did, so this only
changes where a run is, in copies of the original lists."""
import re

TILE = 32
MOST = 0x1000                       # tiles that a list can reach


def read(name):
    return open(name, "rb").read()


def lists(name, count_from=0, wide=False):
    """A list file: its lines, each label's lines of runs, and the labels in frame order."""
    lines = open(name, encoding="latin1").read().split("\n")
    frames, runs, label, left = [], {}, None, 0
    for i, line in enumerate(lines):
        code = line.split(";")[0]
        if m := re.match(r"\s*dc\.w (\w+)-\w+\s*$", code):
            frames.append(m[1])
            continue
        if m := re.match(r"(\w+):", code):
            label = m[1]
            code = code[m.end():]
            fresh = True
        if m := re.match(r"\s*dc\.w \$?([0-9A-Fa-f]+)\s*$", code):
            if fresh:
                fresh, runs[label] = False, []
            else:
                runs[label].append((i, int(re.search(r"\$?(\w+)\s*$", code)[1], 16)))
    return lines, runs, frames


def player(word):                   # the players' lists: how many, then the first tile
    return (word >> 12) + 1, word & 0xFFF


def cutscene(word):                 # Perform_DPLC's: the other way round
    return (word & 15) + 1, word >> 4


def find(run, art):
    at = art.find(run)
    while at >= 0 and at % TILE:
        at = art.find(run, at + 1)
    return at


def join(runs):
    """The runs in as few tiles as this finds: the most overlap first."""
    parts = []
    for run in sorted(set(runs), key=lambda r: (-len(r), r)):
        if all(find(run, part) < 0 for part in parts):
            parts.append(run)
    for size in range(max(map(len, parts)) - TILE, 0, -TILE):
        i = 0
        while i < len(parts):
            end = parts[i][-size:]
            match = [j for j, p in enumerate(parts) if j != i and len(p) > size and p[:size] == end]
            if len(parts[i]) > size and match:
                j = match[0]
                parts[i] += parts[j][size:]
                del parts[j]
                i -= j < i
            else:
                i += 1
    return b"".join(parts)


def rewrite(name, source, art_of, art, pack):
    """A copy of a list file with each run where it is in art."""
    lines, runs, _ = source
    for label, entries in runs.items():
        for i, run in entries:
            count, first, old = art_of(label, run)
            data = old[first * TILE:(first + count) * TILE]
            at = find(data, art) // TILE
            assert 0 <= at < MOST and len(data) == count * TILE
            lines[i] = re.sub(r"dc\.w.*", f"dc.w ${pack(count, at):X}", lines[i])
    with open(f"DCRSDK/{name}", "w", newline="\n", encoding="latin1") as f:
        f.write("; Made by tools/build_shared_art_md.py\n" + "\n".join(l.rstrip("\r") for l in lines))


def pack_player(count, first):
    return (count - 1) << 12 | first


# Tails: his art, that of the frames from $D1 on, and his tails
folder = "General/Sprites/Tails/"
body = lists(folder + "DPLC - Tails.asm")
tail = lists(folder + "DPLC - Tails tails.asm")
main, extra, tails = (read(folder + f"Art/{n}.unc") for n in ("Tails", "Tails Extra", "Tails tails"))
early, late = set(body[2][:0xD1]), set(body[2][0xD1:])
assert not any(body[1][label] for label in early & late)


def body_art(label, run):
    return *player(run), extra if label in late else main


def tail_art(_, run):
    return *player(run), tails


def tiles(source, art_of):
    for label, entries in source[1].items():
        for _, run in entries:
            count, first, art = art_of(label, run)
            yield art[first * TILE:(first + count) * TILE]


art = join([*tiles(body, body_art), *tiles(tail, tail_art)])
rewrite("DPLC Tails.asm", body, body_art, art, pack_player)
rewrite("DPLC Tails Tail.asm", tail, tail_art, art, pack_player)
open("DCRSDK/Tails.unc", "wb").write(art)
print("Tails:", len(main) + len(extra) + len(tails), "->", len(art))

# Knuckles in the cutscenes: what his normal art doesn't have goes before it
folder = "General/Sprites/Knuckles/"
scenes = lists(folder + "Cutscene/DPLC - Cutscene Knuckles.asm")
old, normal = read(folder + "Cutscene/Cutscene Main.unc"), read(folder + "Art/Knuckles.unc")


def scene_art(_, run):
    return *cutscene(run), old


runs = list(tiles(scenes, scene_art))
new = join([run for run in runs if find(run, normal) < 0])
rewrite("DPLC Cutscene Knuckles.asm", scenes, scene_art, new + normal,
        lambda count, first: first << 4 | count - 1)
open("DCRSDK/Cutscene Knuckles.unc", "wb").write(new)
print("Knuckles:", len(old), "->", len(new))
