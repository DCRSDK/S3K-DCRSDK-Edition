#!/usr/bin/env python3
# Makes Amy's and Metal Sonic's data from the C version's src/amy_assets.c and
# src/metal_assets.c, and their headers: '<name> Data.asm', '<name>.unc' and
# 'Amy Save Map.asm'. Run in the skdisasm folder: build_amy_md.py <the C version's folder>
#
# The C version's sprite frames are stored one after another, and many have tiles in common.
# Here those are stored once (share_frames.py), and a frame's entry points at wherever they
# are. If that is more than one place, it points at a list of them.
import re,sys
from share_frames import share
C=sys.argv[1]
num=lambda x:int(x.replace('$','0x').replace('-0x','-0x'),0)

# data select's zone card, Map_SaveScreen frame $17: where each of its tiles is on the card
t=text=open('General/Save Menu/Map - Save Screen General.asm').read()
labels=re.findall(r'dc\.w (word_\w+)-Map_SaveScreen_',t)
body=re.search(labels[0x17]+r':\s*dc\.w (\S+)(.*?)(?=\nword_|\Z)',t,re.S)
P=[[num(v) for v in re.sub(r'\s','',l).split(',')] for l in re.findall(r'dc\.b([^\n;]*)',body[2])]
P=[(p[0]-256 if p[0]>127 else p[0],p[1],(p[2]<<8|p[3])&0x7ff,((p[4]&255)<<8|p[5]&255)) for p in [[v&255 for v in p] for p in P]]
P=[(y,z,k,x-65536 if x>32767 else x) for y,z,k,x in P]
def card(cells):
    out=bytearray(2240);mx=min(p[3] for p in P);my=min(p[0] for p in P);first=min(p[2] for p in P)
    for y,z,k,x in P:
        for c in range((z>>2)+1):
            for r in range((z&3)+1):
                i=k-first+c*((z&3)+1)+r;j=((y-my)//8+r)*10+(x-mx)//8+c;out[32*i:32*i+32]=cells[32*j:32*j+32]
    return out

def convert(name,source,header,base,cards,colours,credit):
    lo,up=name.lower(),name.upper()
    s=open(C+source).read();h=open(C+header).read()
    b=bytearray(int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|\d+',re.search(r's3k_%s_data\[\]=\{(.*?)\};'%lo,s,re.S)[1]))
    sym={'MAP':0}
    sym.update({m[1]:int(m[2],0) for m in re.finditer(r'#define S3K_%s_(\w+) \(S3K_%s_BASE\+(0x[0-9a-f]+|\d+)u\)'%(up,up),h)})
    size={m[1]:int(m[2]) for m in re.finditer(r'#define S3K_%s_(\w+)_SIZE (\d+)u'%up,h)}
    for c in cards:o=sym[c];b[o:o+2240]=card(bytes(b[o:o+2240]))
    tables=[]
    for n,L in(('tiles','Art'),('bs_tiles','BSArt'),('sb_tiles','SnowboardArt'),('logo_tiles','LogoArt'),('ddz_tiles','DoomsdayArt')):
        m=re.search(r's3k_%s_%s\[\d+\]\[2\]=\{(.*?)\};'%(lo,n),s,re.S)
        if m:tables.append((L,[(int(a,16)-base,int(w)) for a,w in re.findall(r'\{(0x[0-9a-f]+)u,(\d+)u\}',m[1])]))
    # what is not a frame stays as it is, in its order
    is_frame=bytearray(len(b))
    for _,T in tables:
        for a,w in T:
            if w:is_frame[a:a+2*w]=b'\1'*(2*w)
    out=bytearray();moved={};i=0
    while i<len(b):
        j=i
        while j<len(b) and is_frame[j]==is_frame[i]:j+=1
        if not is_frame[i]:
            if len(out)&1:out.append(0)
            if i&1:out.append(0)
            moved[i,j]=len(out);out+=b[i:j]
        i=j
    def new(o):
        for (i,j),n in moved.items():
            if i<=o<j:return n+o-i
        raise SystemExit(f'{name}: ${o:X} is inside a frame')
    if len(out)&1:out.append(0)
    base=len(out)
    art,runs=share(bytes(b[a:a+2*w]) for _,T in tables for a,w in T);out+=art
    run=lambda at,n:f'\t\tdc.l {name}_Data+${base+at:X}\n\t\tdc.w {n//2}\n'
    lists={}
    def frame(a,w):
        if not w:return f'\t\tdc.l {name}_Data\n\t\tdc.w 0\n'
        r=runs[bytes(b[a:a+2*w])]
        if len(r)==1:return run(*r[0][1:])
        label=lists.setdefault(tuple(r),f'{name}_Runs{len(lists)}')
        return f'\t\tdc.l {label}\n\t\tdc.w $8000+{len(r)-1}\n'
    open(f'DCRSDK/{name}.unc','wb').write(out)
    t='; Made by tools/build_amy_md.py'+credit+'\n\n'
    for k,v in sorted(sym.items(),key=lambda x:x[1]):t+=f'{name}_{k} =\t{name}_Data+${new(v):X}\n'
    for k,v in sorted(size.items()):t+=f'{up}_{k}_SIZE =\t{v}\n'
    for L,T in tables:
        t+=f'\n{name}_{L}:\t\t; where each frame\'s tiles are, and how many words; or its list, and $8000 + how many more\n'
        t+=''.join(frame(a,w) for a,w in T)
    for r,label in lists.items():t+=f'\n{label}:\n'+''.join(run(at,n) for _,at,n in r)
    pal=re.findall(r'0x[0-9A-Fa-f]+',re.search(r's3k_%s_palette\[16\]=\{(.*?)\}'%lo,s)[1])
    t+=f'\n{name}_Colours:\n\t\tdc.w '+', '.join('$'+pal[i][2:] for i in colours)+'\n'
    open(f'DCRSDK/{name} Data.asm','w').write(t)
    print(name,len(b),'->',len(out))
    return b[sym['DS_FRAME']:sym['DS_FRAME']+size['DS_FRAME']]

frames=[('amy',convert('Amy','/src/amy_assets.c','/include/s3k_amy.h',0xB00000,['CARD_TILES'],(2,3,4,7),'. Art: the S2A "Origins Amy" mod')),
        ('metal',convert('Metal','/src/metal_assets.c','/include/s3k_metal_assets.h',0xB40000,['CARD_TILES','CARD2_TILES'],(2,3,4,7),''))]
t='; Made by tools/build_amy_md.py\n\nMap_SaveScreenAmy:\t; Map_SaveScreen, and her picture and Metal Sonic\'s\n'
t+=''.join(f'\t\tdc.w {l}-Map_SaveScreenAmy\n' for l in labels)+''.join(f'\t\tdc.w .{n}-Map_SaveScreenAmy\n' for n,_ in frames)
for n,d in frames:
    t+=f'.{n}:\n'+''.join('\t\tdc.b '+', '.join('$%02X'%v for v in d[i:i+14])+'\n' for i in range(0,len(d),14))
# the purple and the red emerald on the white frame of their flash, with the blue one's tiles (DCRSDK_AmyEmeraldFlash)
def sprite(f):return [num(v)&255 for v in re.sub(r'\s','',re.search(labels[f]+r':\s*dc\.w \S+\s*dc\.b([^\n;]*)',text)[1]).split(',')]
flash=[(0x12,0x13),(0x15,0x13),(0x1E,0x1F),(0x21,0x1F)];table,sprites=t.split('.amy:\n',1)
for i,(f,white) in enumerate(flash):
    a,b=sprite(f),sprite(white);table+=f'\t\tdc.w .flash{i}-Map_SaveScreenAmy\n'
    sprites+=f'.flash{i}:\n\t\tdc.b '+', '.join('$%02X'%v for v in [0,1]+a[:2]+[a[2]&0xF8|b[2]&7,b[3]]+a[4:])+'\n'
t=table+'.amy:\n'+sprites
open('DCRSDK/Amy Save Map.asm','w').write(t)
