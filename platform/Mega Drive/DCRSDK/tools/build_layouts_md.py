#!/usr/bin/env python3
# Makes 'Jam Layouts.asm' and 'Jam Layouts.bin' from 'Jam Normal.lay' and 'Jam Easy.lay',
# which the C version's pack_jam_layouts.py makes. Run in the skdisasm folder.
#
# Many of Sonic Jam's layouts are the same in both sets, or are the original game's. Each is
# in the ROM once: a set's entry points at it, or at the original's own label.
import re,struct
src=open('sonic3k.asm',encoding='latin1').read().split('\n');own={};label=None
for l in src:
    m=re.match(r'([A-Za-z_]\w*):',l)
    if m:label=m[1]
    m=re.search(r'binclude\s+"(Levels/[^"]*/(Object|Ring) Pos/[^"]+)"',l)
    if m and label and 'S2K' not in m[1]:
        try:own.setdefault((m[2]=='Ring',open(m[1],'rb').read()),label)
        except FileNotFoundError:pass
        label=None
blob=bytearray();at={};out="; Made by tools/build_layouts_md.py. An entry: zone, act, 0 for objects or 1 for rings, 0, and where it is\n"
same=0
for name in('Normal','Easy'):
    b=open(f'DCRSDK/Jam {name}.lay','rb').read();n=struct.unpack('>H',b[10:12])[0]
    out+=f'\nJam_{name}:\n\t\tdc.w {n}-1\n'
    for i in range(n):
        zone,act,ring,_,o,size=struct.unpack_from('>BBBBLL',b,12+12*i);d=b[o:o+size]
        if (ring,d) in own:where=own[ring,d];same+=size
        else:
            if (ring,d) not in at:
                blob+=b'\xff\xff\0\0\0\0'      # what the game expects before one
                at[ring,d]=len(blob);blob+=d
                if len(blob)&1:blob.append(0)
            else:same+=size
            where=f'Jam_Layouts+${at[ring,d]:X}'
        out+=f'\t\tdc.b ${zone:X}, {act}, {ring}, 0\n\t\tdc.l {where}\n'
open('DCRSDK/Jam Layouts.bin','wb').write(blob);open('DCRSDK/Jam Layouts.asm','w').write(out)
print(len(blob),'bytes;',same,'were already there')
