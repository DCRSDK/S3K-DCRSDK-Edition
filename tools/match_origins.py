from pathlib import Path
import json
import numpy as np
from PIL import Image,ImageDraw
root=(Path(__file__).resolve().parents[1]/'assets/origins');pal=json.loads((root/'palette-indices.json').read_text());im=np.array(Image.open(root/'super-sonic-sheet.png').convert('RGB'));idx=np.zeros(im.shape[:2],np.uint8)
for i,c in enumerate(pal[1:],1):idx[np.all(im==c,axis=2)]=i
cells=json.loads((root/'super-sonic-cells.json').read_text())
for y,x,step,num in [(626,450,97,7),(708,8,113,5)]:
 for i in range(num):
  box=[x+i*step,y,x+(i+1)*step,y+48];a=idx[box[1]:box[3],box[0]:box[2]];ys,xs=np.where(a)
  cells.append({'box':box,'crop':[box[0]+int(xs.min()),box[1]+int(ys.min()),box[0]+int(xs.max())+1,box[1]+int(ys.max())+1]})
def crop(a):
 ys,xs=np.where(a)
 return a[ys.min():ys.max()+1,xs.min():xs.max()+1] if len(xs) else np.zeros((0,0),np.uint8)
def center(a):
 h,w=a.shape;b=np.zeros((80,80),np.uint8);b[(80-h)//2:(80-h)//2+h,(80-w)//2:(80-w)//2+w]=a;return b
candidates=[];meta=[]
for i,c in enumerate(cells):
 x,y,x1,y1=c['crop'];a=idx[y:y1,x:x1]
 if np.count_nonzero(a)<250:continue
 for rot in range(4):
  b=np.rot90(a,rot);candidates.append(center(b));meta.append((i,rot))
cs=np.array(candidates);small=cs[:,::2,::2];native=np.load(root/'native-super.npy');matched=[];manifest=[]
for i,a in enumerate(native):
 orig=crop(a)
 if not orig.size:matched.append(a);manifest.append(None);continue
 target=center(orig);union=np.count_nonzero((small>0)|(target[::2,::2]>0),axis=(1,2));score=np.count_nonzero(small!=target[::2,::2],axis=(1,2))/union
 bests=np.argsort(score)[:20];best=(99,None,0,0)
 for j in bests:
  for dy in range(-2,3):
   for dx in range(-2,3):
    b=np.roll(cs[j],(dy,dx),axis=(0,1));u=(b>0)|(target>0);v=(np.count_nonzero(b!=target)+np.count_nonzero((b>0)!=(target>0))*.5)/np.count_nonzero(u)
    if v<best[0]:best=(v,j,dx,dy)
 val,j,dx,dy=best;c,rot=meta[j];source=np.rot90(idx[cells[c]['crop'][1]:cells[c]['crop'][3],cells[c]['crop'][0]:cells[c]['crop'][2]],rot)
 ys,xs=np.where(a);cx=(xs.min()+xs.max()+1)//2;cy=(ys.min()+ys.max()+1)//2
 h,w=source.shape;x=cx-w//2+dx;y=cy-h//2+dy
 b=np.zeros((80,80),np.uint8);b[y:y+h,x:x+w]=source
 matched.append(b);manifest.append({'frame':i,'cell':c,'rotation':rot,'source':cells[c]['crop'],'x':int(x-40),'y':int(y-40),'score':round(float(val),3)})
np.save(root/'revised-super.npy',np.array(matched));(root/'super-frame-map.json').write_text(json.dumps(manifest,indent=2))
contact=Image.new('RGB',(12*160,21*100),(48,48,48));d=ImageDraw.Draw(contact);colors=np.array(pal,np.uint8)
for i,(a,b) in enumerate(zip(native,matched)):
 x=i%12*160;y=i//12*100;d.text((x+2,y),f'{i:02X}  {manifest[i]["score"] if manifest[i] else 0}',fill='white')
 for k,c in enumerate((a,b)):
  rgb=colors[c];rgb[c==0]=48;contact.paste(Image.fromarray(rgb),(x+80*k,y+18))
contact.save(root/'super-before-after.png');print('matched',len(manifest),'max score',max(v['score'] for v in manifest if v))
