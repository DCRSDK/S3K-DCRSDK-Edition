"""TONGARA-EXTRAS: src/dcrsdk_art_small_explosion.inc from Sonic Origins' 3K_Global/Explosions.gif ("Small": the explosions on the
Death Egg as it comes down). python tools/build_small_explosion_art.py <Explosions.gif> . Each picture is 2 by 2 tiles, in the
colours of the palette line the scene gives them (Pal_LBZEnding)."""
import sys
from PIL import Image
LINE = [0x0000, 0x0eee, 0x0000, 0x004a, 0x0000, 0x00ee, 0x0000, 0x006e, 0x000e, 0x0ecc, 0x0caa, 0x0a88, 0x0866, 0x0644, 0x0000, 0x0000]
FRAMES = [(18, 74, 12, 12, -5, -6), (1, 59, 13, 14, -6, -7), (15, 59, 13, 14, -6, -8), (29, 59, 13, 14, -5, -8), (43, 59, 13, 14, -6, -8)]
image = Image.open(sys.argv[1]); colours = image.convert('RGB'); clear = image.getpixel((1, 59))
def nearest(c):
    rgb = lambda w: ((w & 15) * 17, (w >> 4 & 15) * 17, (w >> 8 & 15) * 17)
    return min((n for n in range(1, 14) if n not in (4, 6)), key=lambda n: sum((a - b) ** 2 for a, b in zip(rgb(LINE[n]), c)))
used = {}
out = ['/* Made by tools/build_small_explosion_art.py from Sonic Origins\' Explosions.gif ("Small"): do not edit. */',
       'static const int8_t small_explosion_at[5][2] = { %s };' % ', '.join('{ %d, %d }' % f[4:] for f in FRAMES),
       'static const uint8_t small_explosion_art[5][128] = {']
for x, y, w, h, px, py in FRAMES:
    p = [[0] * 16 for _ in range(16)]
    for j in range(h):
        for i in range(w):
            if image.getpixel((x + i, y + j)) != clear:
                c = colours.getpixel((x + i, y + j)); p[j][i] = used.setdefault(c, nearest(c))
    b = [p[ty * 8 + r][tx * 8 + q] << 4 | p[ty * 8 + r][tx * 8 + q + 1] for tx in (0, 1) for ty in (0, 1) for r in range(8) for q in (0, 2, 4, 6)]
    out.append('    {' + ''.join(('\n        ' if n % 16 == 0 else ' ') + '0x%02x,' % v for n, v in enumerate(b)) + ' },')
open('src/dcrsdk_art_small_explosion.inc', 'w', newline='\n').write('\n'.join(out) + '\n};\n')
print(len(used), 'colours', {k: hex(LINE[v]) for k, v in used.items()})
