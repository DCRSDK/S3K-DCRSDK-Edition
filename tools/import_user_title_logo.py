from pathlib import Path
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parents[1];im=Image.open(root/'assets/origins/sonic3logo-user-edit.png').convert('RGBA');box=im.getbbox();im=im.crop(box);a=np.array(im);idx=np.zeros(a.shape[:2],np.uint8)
# Match the supplied colours to the title palette already used by & KNUCKLES.
colours={(36,0,108):4,(252,252,252):1,(252,180,0):8,(252,252,180):6,(252,252,72):7,(252,108,0):9}
for y in range(a.shape[0]):
 for x in range(a.shape[1]):
  if a[y,x,3]:idx[y,x]=colours[tuple(a[y,x,:3])]
h,w=idx.shape;tiles=bytearray();pieces=[]
for y in range(0,h,32):
 for x in range(0,w,32):
  wt=min(4,(w-x+7)//8);ht=min(4,(h-y+7)//8);base=len(tiles)//32
  for tx in range(wt):
   for ty in range(ht):
    tile=np.zeros((8,8),np.uint8);xx=x+tx*8;yy=y+ty*8;hh=min(8,h-yy);ww=min(8,w-xx)
    if hh>0 and ww>0:tile[:hh,:ww]=idx[yy:yy+hh,xx:xx+ww]
    tiles.extend(((tile[:,::2]<<4)|tile[:,1::2]).tobytes())
  pieces.extend([(y&255),((wt-1)<<2)|(ht-1),base>>8,base&255,((x-w//2)&65535)>>8,(x-w//2)&255])
lines=['/* Supplied user logo, converted without resizing or redrawing. */','static const uint8_t title_user_art[]={'];lines += [','.join(str(v) for v in tiles[i:i+32])+',' for i in range(0,len(tiles),32)];lines+=['};','static const uint8_t title_user_pieces[]={'+','.join(str(v) for v in pieces)+'};'];(root/'src/title_user_logo.inc').write_text('\n'.join(lines)+'\n');print('Imported',w,h,'pixels;',len(tiles)//32,'tiles;',len(pieces)//6,'sprite pieces')
