"""Makes the Mega Drive's Origins Eggrobo from the DCRSDK Edition's sheet.

    python build_eggrobo_md.py <DCRSDK Edition>/assets <skdisasm>/DCRSDK

The same 19 poses as its tools/build_eggrobo_assets.py, but each is cut into as few
sprites as will cover it and has its own art, loaded as it shows. The original's art
goes in tiles meant for 34 to 133; the biggest pose here is checked against that.
"""
import json,struct,sys
from pathlib import Path
import numpy as np
from PIL import Image
src,out=Path(sys.argv[1]),Path(sys.argv[2])
sheet=np.array(Image.open(src/'eggrobo/origins-eggrobo.png').convert('RGB'))
index=np.zeros(sheet.shape[:2],np.uint8)
for n,c in enumerate(json.loads((src/'origins/palette-indices.json').read_text())[1:],1):index[np.all(sheet==c,axis=2)]=n
name=dict(head='Head',fbz_head='FBZHead',stand='Stand',run='Run')
art=bytearray();poses=[];maps=[]
hx=lambda v:'$%02X'%(v&255)
for g in json.loads((src/'eggrobo/frame-map.json').read_text()):
    label='Map_OriginsEgg'+name[g['group']];rows=[];body=[]
    for f,(x0,y0,x1,y1,ax,ay) in enumerate(g['poses']):
        p=index[y0:y1,x0:x1];ys,xs=np.nonzero(p);x0+=xs.min();y0+=ys.min();p=p[ys.min():ys.max()+1,xs.min():xs.max()+1]
        h,w=(p.shape[0]+7)//8,(p.shape[1]+7)//8;c=np.zeros((h*8,w*8),np.uint8);c[:p.shape[0],:p.shape[1]]=p
        first=len(art)//32;pieces=[]
        for y in range(0,h,4):
            for x in range(0,w,4):
                a=c[y*8:y*8+32,x*8:x*8+32]
                if not a.any():continue
                yy,xx=np.nonzero(a);t,b,l,r=yy.min()//8,yy.max()//8,xx.min()//8,xx.max()//8;a=a[t*8:b*8+8,l*8:r*8+8]
                pieces.append((y0-ay+(y+t)*8,(r-l)<<2|(b-t),len(art)//32-first,x0-ax+(x+l)*8))
                for i in range(0,a.shape[1],8):
                    for j in range(0,a.shape[0],8):q=a[j:j+8,i:i+8];art+=((q[:,::2]<<4)|q[:,1::2]).tobytes()
        n=len(art)//32-first;assert n<=g['capacity'],(g['group'],f,n)
        poses.append((first,n*16));rows.append(f'\t\tdc.w .pose{f}-{label}')
        body.append(f'.pose{f}:\t\tdc.w {len(pieces)}');body+=[f'\t\tdc.b {hx(int(a))}, {hx(int(b))}, {hx(int(t)>>8)}, {hx(int(t))}, {hx(int(x)>>8)}, {hx(int(x))}' for a,b,t,x in pieces]
    maps+=[label+':']+rows+body
(out/'Eggrobo Origins.unc').write_bytes(art)
(out/'Eggrobo Data.asm').write_text('; Made by DCRSDK/tools/build_eggrobo_md.py: first tile and words of each pose\nEggrobo_Poses:\n'+''.join(f'\t\tdc.w {hex(a).replace("0x","$")}, {b}\n' for a,b in poses)+'\n'.join(maps)+'\n')
print(len(poses),'poses',len(art),'bytes, most tiles',max(b for a,b in poses)//16)
