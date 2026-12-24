#!/usr/bin/env python3
"""Makes 'DCRSDK/Title 1103' from the C version's assets/title_1103: the title and SEGA screens of the Sonic 3
prototype of 3 November 1993. Also packs 'DCRSDK/Edition Logo.unc'.

    python build_title_1103_md.py <DCRSDK Edition>      in the skdisasm folder

The prototype's own Nemesis and Enigma files are kept. The Kosinski ones are packed again, smaller. Sonic's run is put
in the order that T1103_DoubleSonic draws it in.
"""
import sys
from pathlib import Path
from kosinski import kos,unkos
src,out=Path(sys.argv[1])/'assets/title_1103',Path('DCRSDK/Title 1103');out.mkdir(exist_ok=True)
PAST=16                                 # the C version keeps a little past each packed part's end
part=lambda n:(src/(n+'.bin')).read_bytes()
for n,to in(('sega_art','Sega.nem'),('sega_side_art','Sega Streaks.nem'),('sega_map','Sega.eni'),('banner_map','Banner.eni'),('sonic_map','Sonic.eni')):
    (out/to).write_bytes(part(n)[:-PAST])
for n,to in(('sega_palette','Sega.pal'),('sonic_palette','Sonic.pal'),('banner_palette','Banner.pal')):(out/to).write_bytes(part(n))
for n,to in(('banner_art','Banner.kos'),('sonic_art','Sonic.kos')):(out/to).write_bytes(kos(unkos(part(n))[0]))
# each pose is 3x2 tiles, then 4x4. Two tiles, one above the other, become a sprite's two columns
run=part('sega_sonic');order=bytearray()
for pose in range(4):
    for two in(0,1,2,3,5,4,6,7,9,8,10):order+=run[pose*704+two*64:][:64]
(out/'Sega Sonic.kos').write_bytes(kos(bytes(order)))
Path('DCRSDK/Edition Logo.kos').write_bytes(kos(Path('DCRSDK/Edition Logo.unc').read_bytes()))
for f in sorted(out.iterdir()):print(f.name,f.stat().st_size)
