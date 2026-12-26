#!/usr/bin/env python3
"""Makes 'Solids.asm' and 'Solids.bin': which of the solid shapes each block of a level is, on
its two paths. Run in the skdisasm folder.

The game reads every second byte of a table, so two tables fit in the room of one. Its Sonic 3
levels leave the other bytes empty, and many tables are the same or end in zeroes. Here all of
them are in two strands, one in the even bytes and one in the odd, each table once and over
the end of another where they match. Every table still has all the bytes that it had."""
import re

BLOCKS = 0x300
source = open("sonic3k.asm", encoding="latin1").read()
everything = source + open("Lockon S3/LockOn Data.asm", encoding="latin1").read()

levels = re.findall(r"dc\.l (Solid_\w+)", re.split(r"\nSolidIndexes:", source)[-1].split("\nSolid_", 1)[0])
tables = {}
for label in dict.fromkeys(levels):
    path = re.search(rf'\n{label}:\s*\n\s*binclude "([^"]+)"', everything)[1]
    data = open(path, "rb").read()
    if len(data) == BLOCKS * 4:                 # Sonic 3's: one after the other, with gaps
        assert not any(data[::2])
        tables[label] = data[1:BLOCKS * 2:2], data[BLOCKS * 2 + 1::2]
    else:
        assert len(data) == BLOCKS * 2
        tables[label] = data[::2], data[1::2]


def join(pieces):
    """Two at a time, those that share the most."""
    pieces = sorted(set(pieces))
    while len(pieces) > 1:
        best = -1, 0, 0
        for i, a in enumerate(pieces):
            for j, b in enumerate(pieces):
                if i != j:
                    n = min(len(a), len(b))
                    while a[len(a) - n:] != b[:n]:
                        n -= 1
                    if n > best[0]:
                        best = n, i, j
        n, i, j = best
        joined = pieces[i] + pieces[j][n:]
        pieces = [p for k, p in enumerate(pieces) if k not in (i, j)] + [joined]
    return pieces[0]


halves = {half for pair in tables.values() for half in pair}
strand = join(halves)
# cut between two tables, as near the middle as can be, with the first strand's last one whole
starts = {half: strand.find(half) for half in halves}
length, cut, second = min((max(max(starts[h] + BLOCKS for h in halves if starts[h] < c),
                               len(strand) - c), c, len(strand) - c)
                          for c in set(starts.values()) if c)
first = max(starts[h] + BLOCKS for h in halves if starts[h] < cut)
even, odd = strand[:first].ljust(length, b"\0"), strand[cut:].ljust(length, b"\0")
data = bytes(byte for pair in zip(even, odd) for byte in pair)


def place(half):
    at = even.find(half) * 2 if half in even else odd.find(half) * 2 + 1
    assert data[at:at + BLOCKS * 2:2] == half
    return at


with open("DCRSDK/Solids.asm", "w", newline="\n") as out:
    out.write("; Made by tools/build_solids_md.py: where each level's two are in Solids.bin\n")
    for label in levels:
        out.write("\t\tdc.w ${:X}, ${:X}\t; {}\n".format(*map(place, tables[label]), label[6:]))
open("DCRSDK/Solids.bin", "wb").write(data)
print(len(data), "bytes")
