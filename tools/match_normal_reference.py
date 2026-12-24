from pathlib import Path
import json
import numpy as np
from PIL import Image
p=(Path(__file__).resolve().parents[1]/'assets/origins');pal=json.loads((p/'palette-indices.json').read_text());raw=np.array(Image.open(p/'sonic-sheet.png').convert('RGB'));sheet=np.zeros(raw.shape[:2],np.uint8)
for i,c in enumerate(pal[1:],1):sheet[np.all(raw==c,axis=2)]=i
cells=json.loads((p/'sonic-cells.json').read_text())
def center(a):
 y,x=np.where(a);a=a[y.min():y.max()+1,x.min():x.max()+1];h,w=a.shape;b=np.zeros((80,80),np.uint8);b[(80-h)//2:(80-h)//2+h,(80-w)//2:(80-w)//2+w]=a;return b
cand=[];ids=[]
for i,c in enumerate(cells):
 x,y,x1,y1=c['crop'];a=sheet[y:y1,x:x1]
 if np.count_nonzero(a)<250:continue
 cand.append(center(a));ids.append(i)
cs=np.array(cand);out={}
for i,a in enumerate(np.load(p/'native-super.npy')):
 if i<49 or not a.any():continue
 a=center(a);score=np.count_nonzero(cs!=a,axis=(1,2))/np.count_nonzero((cs>0)|(a>0),axis=(1,2));j=int(score.argmin());out[i]={'normal_cell':ids[j],'score':round(float(score[j]),3)}
(p/'normal-correspondence.json').write_text(json.dumps(out,indent=2));print([(hex(i),v['normal_cell'],v['score']) for i,v in out.items() if i>=0x86])
