#!/usr/bin/env python3
# Makes the art of LAUNCH BASE ENDING: ORIGINS. Run in the skdisasm folder:
#   build_lbz_escape_md.py <the C version's folder>
#
# 'Robotnik Escape 1.kos', 2 and 3: Sonic 3's six drawings of him leaving, 0 to 3, 4 and 5,
# as DCRSDK/Launch Base Ending.asm unpacks them. 'Small Explosion.kos': the Death Egg's
# explosions, from the C version's src/dcrsdk_art_small_explosion.inc.
import re,sys
from kosinski import kos,unkos
DRAWING=0x1000
d=open('General/Sprites/Robotnik/Robotnik Fly Scaled.bin','rb').read()
t=open(sys.argv[1]+'/src/dcrsdk_art_small_explosion.inc').read()
small=bytes(int(x,16) for x in re.findall(r'0x([0-9a-f]{2})\b',t[t.index('small_explosion_art'):]))
assert len(d)==6*DRAWING and len(small)==5*128
for name,data in (('Robotnik Escape 1',d[:4*DRAWING]),('Robotnik Escape 2',d[4*DRAWING:5*DRAWING]),
                  ('Robotnik Escape 3',d[5*DRAWING:]),('Small Explosion',small)):
    k=kos(data);assert unkos(k)[0]==data
    open(f'DCRSDK/{name}.kos','wb').write(k);print(name,len(data),'->',len(k))
