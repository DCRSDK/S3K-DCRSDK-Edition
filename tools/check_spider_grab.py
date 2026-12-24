"""Compare the compiled grab frame with the user's exact Origins pose."""
from pathlib import Path
import json, re, struct
import numpy as np
from PIL import Image

project = Path(__file__).resolve().parents[1]
assets = project / 'assets/origins'
palette = json.loads((assets / 'palette-indices.json').read_text())
reference = np.array(Image.open(assets / 'fbz2-spider-grab-reference.png').convert('RGB'))
indexed = np.zeros(reference.shape[:2], np.uint8)
for i, colour in enumerate(palette[1:], 1):
    indexed[np.all(reference == colour, axis=2)] = i

blob = (assets / 'origins-assets.bin').read_bytes()
records = [(int(a, 16), int(n)) for a, n in re.findall(
    r'\{0x([0-9a-f]+)u,(\d+)u\}', (project / 'src/origins_assets.c').read_text())]
expected = np.concatenate((np.load(assets / 'revised-super-reviewed.npy'),
                           np.load(assets / 'peelout.npy')))
decoded = []
for frame, (address, words) in enumerate(records):
    base, slot = (0, frame) if frame < 251 else (502, frame - 251)
    offset = base + struct.unpack_from('>h', blob, base + slot * 2)[0]
    count = struct.unpack_from('>H', blob, offset)[0]
    canvas = np.zeros((80, 80), np.uint8)
    for piece in range(count):
        y, size, tile, x = struct.unpack_from('>bBHh', blob, offset + 2 + piece * 6)
        width, height = (size >> 2 & 3) + 1, (size & 3) + 1
        for col in range(width):
            for row in range(height):
                start = address - 0x800000 + 32 * (tile + col * height + row)
                packed = np.frombuffer(blob[start:start + 32], dtype=np.uint8).reshape(8, 4)
                pixels = np.empty((8, 8), np.uint8)
                pixels[:, ::2], pixels[:, 1::2] = packed >> 4, packed & 15
                xx, yy = x + 40 + col * 8, y + 40 + row * 8
                canvas[yy:yy + 8, xx:xx + 8] = pixels
    assert np.array_equal(canvas, expected[frame]), f'Compiled frame mismatch: {frame:X}'
    decoded.append(canvas)

def trim(a):
    y, x = np.where(a)
    return a[y.min():y.max() + 1, x.min():x.max() + 1]

assert np.array_equal(trim(decoded[0xC8]), trim(indexed)), 'Grab pose differs from supplied reference'
print('PASS: compiled frame C8 exactly matches the supplied grab pose in native palette indices')
print('PASS: all 267 compiled mappings/tiles decode to their reviewed frame images')
