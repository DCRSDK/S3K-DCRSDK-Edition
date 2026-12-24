"""Makes the Mega Drive's Origins sprite data from the DCRSDK Edition's reviewed frames.

    python build_origins_md.py <DCRSDK Edition>/assets/origins <skdisasm>/DCRSDK

The C version draws each frame as sprites one tile wide, up to 26 of them. The console
shows 20 on a line and 80 on the screen, and Hyper Sonic is drawn three times, so here
each frame is cut again into sprites of up to 4x4 tiles, as few as will fit in the 32
tiles Sonic has in VRAM. Pixels and positions are the same: every frame is put back
together and compared. Needs numpy and a C compiler (build_origins_cut.c).
"""
import struct,subprocess,sys,tempfile,os
from pathlib import Path
import numpy as np
src,out=Path(sys.argv[1]),Path(sys.argv[2]);here=Path(__file__).parent
frames=np.concatenate((np.load(src/'revised-super-reviewed.npy'),np.load(src/'peelout.npy'))).astype(np.uint8)
exe=os.path.join(tempfile.mkdtemp(),'cut');subprocess.check_call(['cc','-O3',str(here/'build_origins_cut.c'),'-o',exe])
cuts=subprocess.run([exe],input=frames.tobytes(),stdout=subprocess.PIPE,check=True).stdout.decode().split('\n')
SUPER=251
def tables(lo,hi,art,dplc):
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
        t=bytes(tiles);at=art.find(t) if t else 0
        while at>0 and at%32:at=art.find(t,at+1)
        if at<0:at=len(art);art+=t
        dplc+=struct.pack('>HH',at//32,len(t)//2);worst=max(worst[0],n),max(worst[1],len(t)//32)
    return m,worst
art,dplc=bytearray(),bytearray()
ms,ws=tables(0,SUPER,art,dplc);mp,wp=tables(SUPER,len(frames),art,dplc)
for n,d in(('Map Origins Super.bin',ms),('Map Origins Peel-out.bin',mp),('DPLC Origins.bin',dplc),('Origins Sonic.unc',art)):(out/n).write_bytes(d)
print('most sprites and tiles: Super',ws,'peel-out',wp,'- art',len(art),'maps',len(ms),len(mp))
