"""Makes 'DCRSDK/Exit Label.kos', the PRESS B TO EXIT label, from src/dcrsdk_title_back.c.
Its 14 shades become the Mega Drive's 8 greys: 1 is black and 8 white.

    python build_title_back_md.py
"""
import os, re
from kosinski import kos
here = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(here, '../../../../src/dcrsdk_title_back.c')).read()
def table(name):
    start = s.index(name + '={')
    return s[start:s.index('};', start) + 1]
tiles = [int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', table('label_tiles[30*32]'))]
shades = [int(x) for x in re.findall(r'\{(\d+),', table('label_rgb[16][3]'))]
grey = [0] + [min(7, round(c * 7 / 255)) + 1 for c in shades[1:]] + [0, 0]
art = bytes(grey[t >> 4] << 4 | grey[t & 15] for t in tiles)
open(os.path.join(here, '../Exit Label.kos'), 'wb').write(kos(art))
