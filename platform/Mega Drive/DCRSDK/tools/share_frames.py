"""For the scripts that make sprites: keeps the tiles that frames have in common once.

A frame is loaded into VRAM as one run of tiles. Here it can be up to MOST runs, each from
wherever those tiles already are. The original game's sprites are loaded the same way, in up
to seven runs. A frame is only cut where that saves more than the longer list costs."""
TILE = 32
MOST = 4                # runs in a frame
RUN = 24                # what one more run has to save, in bytes, to be worth its time


def _match(frame, given, pool, index):
    """For each tile of a frame, the longest run from there that is in given or pool."""
    count, out = len(frame) // TILE, []
    for i in range(count):
        best = 0, None
        for where, at in index.get(frame[i * TILE:(i + 1) * TILE], ()):
            art, n = (given, pool)[where], 1
            while (i + n < count and at + (n + 1) * TILE <= len(art)
                   and art[at + n * TILE:at + (n + 1) * TILE] == frame[(i + n) * TILE:(i + n + 1) * TILE]):
                n += 1
            if n > best[0]:
                best = n, (where, at)
        out.append(best)
    return out


def _place(frames, given):
    pool, index, out = bytearray(), {}, {}

    def learn(where, art, start=0):
        for at in range(start, len(art) - TILE + 1, TILE):
            index.setdefault(bytes(art[at:at + TILE]), []).append((where, at))

    learn(0, given)
    for frame in frames:
        count, match = len(frame) // TILE, _match(frame, given, pool, index)
        # cheapest[r][i]: from tile i on, in r runs or fewer: bytes, tiles in the next run, and is it new
        cheapest = [[(10 ** 9, 0, False)] * count + [(0, 0, False)]]
        for runs in range(1, MOST + 1):
            row = [None] * count + [(0, 0, False)]
            for i in range(count):
                options = [(TILE * n + RUN + cheapest[-1][i + n][0], n, True) for n in range(1, count - i + 1)]
                options += [(RUN + cheapest[-1][i + n][0], n, False) for n in range(1, match[i][0] + 1)]
                row[i] = min(options, key=lambda o: (o[0], -o[1]))
            cheapest.append(row)
        i, runs, parts, before = 0, MOST, [], len(pool)
        while i < count:
            _, n, new = cheapest[runs][i]
            if new:
                parts.append((1, len(pool), n * TILE))
                pool += frame[i * TILE:(i + n) * TILE]
            else:
                parts.append((*match[i][1], n * TILE))
            i, runs = i + n, runs - 1
        learn(1, pool, before)
        out[frame] = parts
    return bytes(pool), out


def share(frames, given=b""):
    """The tiles that given doesn't have, and for each frame its runs: 0 if in given or 1 if in
    those, where, and how many bytes."""
    frames = sorted({f for f in frames if f}, key=lambda f: (-len(f), f))
    orders = [frames, frames[::-1], sorted(frames)]
    pool, out = min((_place(order, given) for order in orders), key=lambda made: len(made[0]))
    for frame, parts in out.items():
        assert b"".join((given, pool)[w][at:at + n] for w, at, n in parts) == frame
    return pool, out
