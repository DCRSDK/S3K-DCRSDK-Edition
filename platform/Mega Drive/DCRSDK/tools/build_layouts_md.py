#!/usr/bin/env python3
"""Makes 'Jam Layouts.asm', 'Jam Entries.bin' and 'Jam Whole.bin' from 'Jam Normal.lay' and
'Jam Easy.lay', which the C version's pack_jam_layouts.py makes. Run in the skdisasm folder.

Most of Sonic Jam's objects are the original game's, in the same order. A layout of them is a
list of parts, each a run of entries in one of the original layouts, or in Jam_Entries, which
has the rest. 'Jam Objects.asm' reads those. Rings are read many times in a frame, so a layout
of them is whole, in Jam_Whole, as is the glowing spheres bonus stage's of objects. One that is the same as the original's for that level isn't in the table."""
import re
import struct
from collections import defaultdict

ENTRY = 6               # bytes for one object
PART = 4                # and for one part of a list
MOST = 255              # entries in one part
GLOWING_SPHERES = 0x14
LAST = bytes.fromhex("ffff00000000")

source = open("sonic3k.asm", encoding="latin1").read()


def pointers(table):
    text = source.split(f"\n{table}:", 1)[1]
    return re.match(r"(?:\s*dc\.l \w+)+", text)[0].replace("dc.l", "").split()


def originals(folder):
    """The original game's layouts, by label."""
    found = {}
    pattern = rf'^(\w+):[^\n]*\n\s*binclude\s+"(Levels/[^"]*/{folder} Pos/[^"]+)"'
    for label, path in re.findall(pattern, source, re.M):
        found[label] = open(path, "rb").read()
    return found


def layouts(name):
    """Each layout of a .lay file: zone, act, 1 for rings, and its data."""
    data = open(f"DCRSDK/Jam {name}.lay", "rb").read()
    for i in range(struct.unpack_from(">H", data, 10)[0]):
        zone, act, rings, _, start, size = struct.unpack_from(">BBBBLL", data, 12 + 12 * i)
        yield zone, act, rings, data[start:start + size]


levels = [pointers("SpriteLocPtrs"), pointers("RingLocPtrs")]
own = [originals("Object"), originals("Ring")]
entries, whole = bytearray(), bytearray()
places = defaultdict(list)          # an entry: the runs it is in, and where in them


def learn(label, data, start=0):
    run = [data[i:i + ENTRY] for i in range(0, len(data) - ENTRY + 1, ENTRY)]
    for i, entry in enumerate(run):
        places[entry].append((label, run, i, start))


def make_parts(data):
    """The cheapest list of parts for a layout, as assembly. New entries go in Jam_Entries."""
    want = [data[i:i + ENTRY] for i in range(0, len(data), ENTRY)]
    count = len(want)
    longest = []
    for i in range(count):
        best = 0, None
        for label, run, at, start in places[want[i]]:
            n = 1
            while n < MOST and i + n < count and at + n < len(run) and run[at + n] == want[i + n]:
                n += 1
            if n > best[0]:
                best = n, (label, start + at * ENTRY)
        longest.append(best)
    # from the end back: the fewest bytes from entry i on, and as one more of a run of new ones
    cost = [0] * (count + 1)
    new = [PART] * (count + 1)
    step, more = [None] * count, [False] * count
    for i in reversed(range(count)):
        end_here, go_on = ENTRY + cost[i + 1], ENTRY + new[i + 1]
        more[i] = i + 1 < count and go_on < end_here
        new[i] = min(end_here, go_on) if i + 1 < count else ENTRY
        choices = [(PART + new[i], 0)]
        choices += [(PART + cost[i + n], n) for n in range(1, longest[i][0] + 1)]
        cost[i], step[i] = min(choices, key=lambda c: (c[0], -c[1]))
    out, i, first = [], 0, len(entries)
    while i < count:
        if step[i]:
            n, (label, offset) = step[i], longest[i][1]
        else:
            n = 1
            while more[i + n - 1] and n < MOST:
                n += 1
            label, offset = "Jam_Entries", len(entries)
            entries.extend(b"".join(want[i:i + n]))
        out.append(f"\t\tdc.l {label}+${offset:X}+({n}<<24)\n")
        i += n
    learn("Jam_Entries", bytes(entries[first:]), first)
    return out


for label, data in own[0].items():
    learn(label, data)

parts, tables, lists, whole_places, part_count = "", "", {}, {}, 0
names = {}
for name in ("Normal", "Easy"):
    rows = []
    for zone, act, rings, data in layouts(name):
        original = levels[rings][zone * 2 + act]
        if data == own[rings][original]:
            continue
        same = [label for label, layout in own[rings].items() if layout == data]
        if same:
            where = same[0]
        elif rings or zone == GLOWING_SPHERES:
            if data not in whole_places:
                whole += LAST                 # what the game expects before one
                whole_places[data] = len(whole)
                whole += data
            where = f"Jam_Whole+${whole_places[data]:X}"
        else:
            assert len(data) % ENTRY == 0 and data.endswith(LAST)
            if data not in lists:
                lists[data] = f"Jam_{name}_{zone:X}_{act + 1}"
                made = make_parts(data)
                part_count += 1 + len(made)
                parts += f"\t\tdc.l Jam_Stop+(1<<24)\n{lists[data]}:\n" + "".join(made)
            where = f"{lists[data]}+$80000000"
        rows.append(f"\t\tdc.b ${zone:X}, {act}, {rings}, 0\n\t\tdc.l {where}\n")
    tables += f"\nJam_{name}:\n\t\tdc.w {len(rows)}-1\n" + "".join(rows)

with open("DCRSDK/Jam Layouts.asm", "w") as f:
    f.write("; Made by tools/build_layouts_md.py\n;\n"
            "; Where a level's layouts are: zone, act, 0 for objects or 1 for rings, 0, and the address\n"
            + tables + "\nJam_Stop:\n\t\tdc.w $FFFF, 0, 0\n\n; The lists: how many entries, and where the first is\nJam_Parts:\n" + parts)
open("DCRSDK/Jam Entries.bin", "wb").write(entries)
open("DCRSDK/Jam Whole.bin", "wb").write(whole)
print(part_count * PART, "bytes of parts,", len(entries), "of entries and", len(whole), "whole")
