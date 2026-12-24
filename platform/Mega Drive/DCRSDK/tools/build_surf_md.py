#!/usr/bin/env python3
# Makes 'DCRSDK/Surf Data.asm' and 'DCRSDK/Surf Sonic 3.unc' from the C version.
# Run in the skdisasm folder: build_surf_md.py <the C version's folder>
import sys
import re
s=open(sys.argv[1]+'/src/dcrsdk_intro_assets.c').read()
def arr(n):
    t=re.search(n+r'\[[^\]]*\]\s*=\s*\{(.*?)\n\};',s,re.S)[1];return [int(x,0) for x in re.findall(r'0x[0-9a-f]+|\d+',t)]
o='; Made by tools/build_surf_md.py from the C version\'s src/dcrsdk_intro_assets.c\n; Art: iCloudius, "S3 Surfboard Sprites"\n\n'
art=b'';base=0
for n,L in(('sonic','Sonic'),('board','Board')):
    f=arr(f'dcrsdk_surf_{n}_frames');p=arr(f'dcrsdk_surf_{n}_pieces');t=bytes(arr(f'dcrsdk_surf_{n}_tiles'))
    F=[f[i:i+4] for i in range(0,len(f),4)];assert len(t)==32*(F[-1][0]+F[-1][1]),(len(t),F[-1])
    o+=f'SurfArt_{L}S3:\t\t; each frame\'s first tile\n\t\tdc.w '+', '.join(str(base+x[0]) for x in F)+f', {base+len(t)//32}\n'
    M=f'Map_Surf{L}S3';o+=f'{M}:\n\t\tdc.w .f0-{M}\n'+''.join(f'\t\tdc.w .f{i+1}-{M}\n' for i in range(len(F)))+'.f0:\tdc.w 0\n'
    for i,x in enumerate(F):
        o+=f'.f{i+1}:\tdc.w {x[3]}\n'+''.join('\t\tdc.b '+', '.join('$%02X'%v for v in p[k*6:k*6+6])+'\n' for k in range(x[2],x[2]+x[3]))
    o+='\n';art+=t;base+=len(t)//32
open('DCRSDK/Surf Data.asm','w').write(o);open('DCRSDK/Surf Sonic 3.unc','wb').write(art);print(len(art))
