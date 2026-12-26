"""Makes the Mega Drive's Origins sprite data from the DCRSDK Edition's reviewed frames.

    python build_origins_md.py <DCRSDK Edition>/assets/origins <skdisasm>/DCRSDK

The C version draws each frame as sprites one tile wide, up to 26 of them. The console
shows 20 on a line and 80 on the screen, and Hyper Sonic is drawn three times, so here
each frame is cut again into sprites of up to 4x4 tiles, as few as will fit in the 32
tiles Sonic has in VRAM. Pixels and positions are the same: every frame is put back
together and compared.

Tiles that frames have in common, or that the original's own art has, are only there once:
share_frames.py. A frame's entry in 'DPLC Origins.asm' is its first tile, counted from
ArtUnc_Sonic, and how many words; or if they are in more than one place, where its list of
those is, and $8000 + how many more. Needs numpy and a C compiler (build_origins_cut.c).
"""
import shutil,struct,subprocess,sys,tempfile,os
from pathlib import Path
import numpy as np
from share_frames import share
src,out=Path(sys.argv[1]),Path(sys.argv[2]);here=Path(__file__).parent
frames=np.concatenate((np.load(src/'revised-super-reviewed.npy'),np.load(src/'peelout.npy'))).astype(np.uint8)
exe=os.path.join(tempfile.mkdtemp(),'cut');subprocess.check_call([shutil.which('cc') or 'gcc','-O3',str(here/'build_origins_cut.c'),'-o',exe])
cuts=subprocess.run([exe],input=frames.tobytes(),stdout=subprocess.PIPE,check=True).stdout.decode().split('\n')
SUPER=251
def tables(lo,hi,art):
    m=bytearray(2*(hi-lo));worst=(0,0)
    for f in range(lo,hi):
        n,*v=map(int,cuts[f].split());p=np.zeros((112,112),np.uint8);p[16:96,16:96]=frames[f];back=np.zeros_like(p)
        struct.pack_into('>H',m,2*(f-lo),len(m));m+=struct.pack('>H',n);tiles=bytearray()
        for i in range(n):
            x,y,w,h=v[i*4:i*4+4];m+=struct.pack('>bBHh',y-40,(w-1)<<2|(h-1),len(tiles)//32,x-40)
            for c in range(w):
                for r in range(h):
                    a=p[16+y+r*8:24+y+r*8,16+x+c*8:24+x+c*8];back[16+y+r*8:24+y+r*8,16+x+c*8:24+x+c*8]=a
                    tiles+=((a[:,::2]<<4)|a[:,1::2]).tobytes()
        assert np.array_equal(back,p),f
        t=bytes(tiles);art.append(t);worst=max(worst[0],n),max(worst[1],len(t)//32)
    return m,worst
sprites=out.parent/'General/Sprites';given=b'';where=[]
for label,name in(('ArtUnc_Sonic','Sonic/Art/Sonic.unc'),('ArtUnc_Sonic_Extra','Sonic/Art/Sonic Extra.unc'),('ArtUnc_Knux','Knuckles/Art/Knuckles.unc')):
    where.append((len(given),label));given+=(sprites/name).read_bytes()
all_tiles=[]
ms,ws=tables(0,SUPER,all_tiles);mp,wp=tables(SUPER,len(frames),all_tiles)
art,runs=share(all_tiles,given)
def run(own,at,size):
    start,label=(0,'ArtUnc_Origins') if own else max(w for w in where if w[0]<=at)
    return f'\t\tdc.w ({label}-ArtUnc_Sonic)/32+${(at-start)//32:X}, {size//2}\n'
dplc,lists='; Made by DCRSDK/tools/build_origins_md.py\n',{}
for t in all_tiles:
    r=runs.get(t,[])
    if len(r)==1:dplc+=run(*r[0])
    elif not r:dplc+='\t\tdc.w 0, 0\n'
    else:dplc+=f'\t\tdc.w {lists.setdefault(tuple(r),f"Origins_Runs{len(lists)}")}-DPLC_Origins, $8000+{len(r)-1}\n'
for r,label in lists.items():dplc+=f'\n{label}:\n'+''.join(run(*x) for x in r)
(out/'DPLC Origins.asm').write_text(dplc,newline='\n')
for n,d in(('Map Origins Super.bin',ms),('Map Origins Peel-out.bin',mp),('Origins Sonic.unc',art)):(out/n).write_bytes(d)
print('most sprites and tiles: Super',ws,'peel-out',wp,'- art',len(art),'maps',len(ms),len(mp))
