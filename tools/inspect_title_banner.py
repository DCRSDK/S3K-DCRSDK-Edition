from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
root=(Path(__file__).resolve().parents[1]/'assets/origins');r=next(Path('.').glob('Sonic & Knuckles + Sonic The Hedgehog 3*.md')).read_bytes();art=(root/'title-banner-art.bin').read_bytes();a=0x3501e0+int.from_bytes(r[0x3501e0:0x3501e2],'big',signed=True);canvas=np.zeros((96,256),np.uint8)
for j in range(int.from_bytes(r[a:a+2],'big')):
 p=r[a+2+j*6:a+8+j*6];y=int.from_bytes(p[:1],'big',signed=True);size=p[1];at=int.from_bytes(p[2:4],'big');x=int.from_bytes(p[4:6],'big',signed=True)+128;w=((size>>2)+1)*8;h=((size&3)+1)*8;piece=np.zeros((h,w),np.uint8)
 for tx in range(w//8):
  for ty in range(h//8):
   t=art[((at&2047)+tx*(h//8)+ty)*32:][:32];piece[ty*8:ty*8+8,tx*8:tx*8+8]=np.array([q for b in t for q in (b>>4,b&15)]).reshape(8,8)
 if at&2048:piece=piece[:,::-1]
 if at&4096:piece=piece[::-1]
 for yy in range(h):
  for xx in range(w):
   if piece[yy,xx]:canvas[y+yy,x+xx]=piece[yy,xx]
np.save(root/'title-banner-full.npy',canvas)
pal=[tuple(((int.from_bytes(r[0x47ac+96+i*2:0x47ac+98+i*2],'big')>>s)&14)*255//14 for s in (0,4,8)) for i in range(16)];b=np.array(pal,np.uint8)[canvas];b[canvas==0]=(30,55,100);Image.fromarray(b).resize((1024,384),Image.Resampling.NEAREST).save(root/'title-banner-full.png');print(pal)
