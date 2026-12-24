from pathlib import Path
from PIL import Image,ImageDraw
import numpy as np
from scipy import ndimage
import json
root=Path(__file__).resolve().parents[1]; out=root/'assets/origins';r=next(Path('.').glob('Sonic & Knuckles + Sonic The Hedgehog 3*.md')).read_bytes()
def u16(a):return int.from_bytes(r[a:a+2],'big')
def signed(v):return v if v<32768 else v-65536
paldata=Path('skdisasm/General/Sprites/Sonic/Palettes/SonicAndTails.bin').read_bytes()[:32]
pal=[tuple(((int.from_bytes(paldata[i:i+2],'big')>>shift)&14)*16 for shift in (0,4,8)) for i in range(0,32,2)]
(out/'palette-indices.json').write_text(json.dumps(pal))
def native(frame,super=True):
 table=0x148378 if super else 0x148182; a=table+signed(u16(table+frame*2));tiles=b''
 art=0x140060 if frame>=218 else 0x100000
 for j in range(u16(a)):
  v=u16(a+2+j*2);start=art+(v&4095)*32;tiles+=r[start:start+((v>>12)+1)*32]
 px=np.zeros((80,80),dtype=np.uint8);mapbase=0x146816 if super else 0x146620;a=mapbase+signed(u16(mapbase+2*frame))
 for j in range(u16(a)):
  p=r[a+2+6*j:a+8+6*j];y=int.from_bytes(p[:1],'big',signed=True)+40;size=p[1];attr=int.from_bytes(p[2:4],'big');x=int.from_bytes(p[4:],'big',signed=True)+40
  w=((size>>2)+1)*8;h=((size&3)+1)*8;piece=np.zeros((h,w),np.uint8)
  for tx in range(w//8):
   for ty in range(h//8):
    ti=(attr&2047)+tx*(h//8)+ty;raw=tiles[ti*32:ti*32+32]
    if len(raw)!=32:continue
    vals=np.array([z for b in raw for z in (b>>4,b&15)],np.uint8).reshape(8,8);piece[ty*8:ty*8+8,tx*8:tx*8+8]=vals
  if attr&2048:piece=piece[:,::-1]
  if attr&4096:piece=piece[::-1]
  for yy in range(h):
   for xx in range(w):
    if piece[yy,xx] and 0<=y+yy<80 and 0<=x+xx<80:px[y+yy,x+xx]=piece[yy,xx]
 return px
frames=[native(i) for i in range(251)]
np.save(out/'native-super.npy',np.array(frames));np.save(out/'native-normal.npy',np.array([native(i,False) for i in range(251)]))
def rgb(a):
 b=np.array(pal,dtype=np.uint8)[a];b[a==0]=(55,55,55);return Image.fromarray(b)
im=Image.new('RGB',(16*80,16*96),(55,55,55));d=ImageDraw.Draw(im)
for i,a in enumerate(frames):x=(i%16)*80;y=(i//16)*96;im.paste(rgb(a),(x,y+16));d.text((x+3,y),f'{i:02X}',fill='white')
im.save(out/'native-super-contact.png')
for name in ('super-sonic','sonic'):
 im=Image.open(out/(name+'-sheet.png')).convert('RGB');arr=np.array(im);indexed=np.zeros(arr.shape[:2],np.uint8)
 for i,c in enumerate(pal[1:],1):indexed[np.all(arr==c,axis=2)]=i
 colors,counts=np.unique(arr.reshape(-1,3),axis=0,return_counts=True);cells=[]
 for c,n in zip(colors,counts):
  if n<500 or tuple(c) in pal or tuple(c) in ((38,125,38),(255,255,255),(0,0,0)):continue
  labs,_=ndimage.label(np.all(arr==c,axis=2))
  for bb in ndimage.find_objects(labs):
   if bb is None:continue
   ys,xs=bb;w=xs.stop-xs.start;h=ys.stop-ys.start
   if w<24 or h<24 or w>100 or h>100:continue
   a=indexed[ys,xs].copy()
   if (a>0).sum()<30:continue
   # Sprite pixels can split a cell background into several components.
   # Recover its full horizontal span along the cell's top edge.
   same=np.all(arr==c,axis=2)|(indexed>0)
   xx=xs.start;yy=ys.start
   while xx>0 and same[yy,xx-1]:xx-=1
   xe=xs.stop
   while xe<arr.shape[1] and same[yy,xe]:xe+=1
   cells.append({'box':[xx,ys.start,xe,ys.stop]})
 cells=[v for i,v in enumerate(cells) if not any(j!=i and a['box'][0]<=v['box'][0] and a['box'][1]<=v['box'][1] and a['box'][2]>=v['box'][2] and a['box'][3]>=v['box'][3] and (a['box']!=v['box'] or j<i) for j,a in enumerate(cells))]
 cells.sort(key=lambda v:(v['box'][1],v['box'][0]));(out/(name+'-cells.json')).write_text(json.dumps(cells,indent=2))
 contact=Image.new('RGB',(16*72,((len(cells)+15)//16)*88),(55,55,55));d=ImageDraw.Draw(contact)
 for i,c in enumerate(cells):
  x,y,x1,y1=c['box'];a=indexed[y:y1,x:x1];ys,xs=np.where(a);a=a[ys.min():ys.max()+1,xs.min():xs.max()+1];c['crop']=[x+int(xs.min()),y+int(ys.min()),x+int(xs.max())+1,y+int(ys.max())+1]
  col=i%16*72;row=i//16*88;contact.paste(rgb(a),(col+(72-a.shape[1])//2,row+18));d.text((col+2,row+2),str(i),fill='white')
 (out/(name+'-cells.json')).write_text(json.dumps(cells,indent=2));contact.save(out/(name+'-cells-contact.png'));print(name,len(cells))
