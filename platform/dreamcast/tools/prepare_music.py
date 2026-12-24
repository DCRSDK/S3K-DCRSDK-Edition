"""Give assets unique lengths to avoid erroneous same-size merging by this packager.

Padding follows the PCM, never enters the stream, and is bounded to 4095 bytes.
Idempotent: strip previous padding before computing each unique size residue.
"""
import pathlib, struct
root = pathlib.Path(__file__).resolve().parent.parent
count = 0
SPECIAL_STAGE_TEMPOS = True   # TONGARA-EXTRAS: the special stage's other tempos (False: as before)
for path in sorted((root / 'disc/music').glob('*.s3p')):
    with path.open('r+b') as f:
        h = f.read(72)   # TONGARA-EXTRAS: the parts' count and places too (was 40)
        assert h[:4] in (b'S3P2',b'S3A4'), path
        total = struct.unpack_from('<I', h, 8)[0]
        ident, tempo = struct.unpack_from('<II', h, 24)
        if SPECIAL_STAGE_TEMPOS:   # TONGARA-EXTRAS: $20, $18 and $10 too (build_music_bank.py)
            steps = (0x20, 0x18, 0x10)                                # TONGARA-EXTRAS
            assert ident <= 255 and tempo in (0, 8) + steps, path     # TONGARA-EXTRAS
        else:                                                         # TONGARA-EXTRAS
            steps = ()                                                # TONGARA-EXTRAS
            assert ident <= 255 and tempo in (0, 8), path
        last = 0                                                      # TONGARA-EXTRAS: a song in parts (music_format.h)
        channels = 2                                                  # TONGARA-EXTRAS: its last stretch's
        parts = struct.unpack_from('<I', h, 52)[0] or 1               # TONGARA-EXTRAS: ends with its last part
        if parts > 1:                                                 # TONGARA-EXTRAS
            last = struct.unpack_from('<I', h, 56 + 4 * (parts - 2))[0]   # TONGARA-EXTRAS
            f.seek(last)                                              # TONGARA-EXTRAS
            hl = f.read(40)                                           # TONGARA-EXTRAS
            assert hl[:4] == h[:4], path                              # TONGARA-EXTRAS
            total = struct.unpack_from('<I', hl, 8)[0]                # TONGARA-EXTRAS
            channels = struct.unpack_from('<I', hl, 32)[0]            # TONGARA-EXTRAS
        f.seek(last)                                                  # TONGARA-EXTRAS: a part that repeats one pass
        hl = f.read(84)                                               # TONGARA-EXTRAS: ends with the rest after it
        if struct.unpack_from('<I', hl, 72)[0]:                       # TONGARA-EXTRAS
            last += struct.unpack_from('<I', hl, 76)[0]               # TONGARA-EXTRAS
            f.seek(last)                                              # TONGARA-EXTRAS
            hl = f.read(40)                                           # TONGARA-EXTRAS
            assert hl[:4] == h[:4], path                              # TONGARA-EXTRAS
            total = struct.unpack_from('<I', hl, 8)[0]                # TONGARA-EXTRAS
            channels = struct.unpack_from('<I', hl, 32)[0]            # TONGARA-EXTRAS
        end = last + 2048 + (((total+2047)//2048)*(1024*channels+8) if h[:4]==b'S3A4' else total*2*channels)   # TONGARA-EXTRAS: from the last part
        assert path.stat().st_size >= end, path
        padding = (ident * 2 + bool(tempo) - end) % 4096
        if tempo in steps:   # TONGARA-EXTRAS: residues from 512 up, apart from the 0 and 8 ones (0 to 511)
            padding = (512 + ident * 3 + steps.index(tempo) - end) % 4096
        f.truncate(end)
        f.seek(end)
        f.write(bytes(padding))
        count += 1
print(f'Prepared {count} music files with unique size residues; encoded audio unchanged')
