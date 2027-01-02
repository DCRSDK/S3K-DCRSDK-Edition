from pathlib import Path
import json,struct
import numpy as np
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[1];out=root/'assets/origins';pal=json.loads((out/'palette-indices.json').read_text())
def indexed(name):
 arr=np.array(Image.open(out/name).convert('RGB'));a=np.zeros(arr.shape[:2],np.uint8)
 for i,c in enumerate(pal[1:],1):a[np.all(arr==c,axis=2)]=i
 return a
sheet=indexed('super-sonic-sheet.png');cells=json.loads((out/'super-sonic-cells.json').read_text());native=np.load(out/'native-super.npy');manifest=json.loads((out/'super-frame-map.json').read_text())
# Wide pole/shaft frames include shaded reuse borders, so retain the full
# cell instead of the smaller connected background rectangles.
for y,x,step,num in [(626,450,97,7),(708,8,113,5)]:
 for i in range(num):
  box=[x+i*step,y,x+(i+1)*step,y+48];a=sheet[box[1]:box[3],box[0]:box[2]];ys,xs=np.where(a)
  cells.append({'box':box,'crop':[box[0]+int(xs.min()),box[1]+int(ys.min()),box[0]+int(xs.max())+1,box[1]+int(ys.max())+1]})
# TONGARA-EXTRAS: feet that hang out of a picture's box, into the dark strips of 24 rows under and over it on the sheet,
# belong to it: the rows joined to the box's last one, and to its first.
STRIP=24;hanging={}
for c in cells:
 x0,y0,x1,y1=c['box'];old=tuple(c['crop']);top,end=y0,y1
 while end<min(y1+STRIP,len(sheet)) and sheet[end,x0:x1].any() and sheet[end-1,x0:x1].any():end+=1
 while top>max(y0-STRIP,0) and sheet[top-1,x0:x1].any() and sheet[top,x0:x1].any():top-=1
 if end==y1 and top==y0:continue
 top=top if top<y0 else old[1];end=end if end>y1 else old[3]
 ys,xs=np.where(sheet[top:end,x0:x1]);c['crop']=[x0+int(xs.min()),top,x0+int(xs.max())+1,end];hanging[old]=c['crop']
# TONGARA-EXTRAS: spikes and hands that poke out of a picture's box at the sides belong to it too: what is joined to it out to SIDE
# columns, up to the next box. Kept apart from the crop, which places the picture, so that nothing else of it moves.
SIDE=8;in_a_box=np.zeros(sheet.shape,bool);sides={}
for c in cells:x0,y0,x1,y1=c['box'];in_a_box[y0:y1,x0:x1]=True
for c in cells:
 x0,y0,x1,y1=c['box'];left=right=0
 for step in (-1,1):
  edge=x0 if step<0 else x1-1;rows=sheet[y0:y1,edge]!=0;reach=0
  while reach<SIDE and 0<=edge+(reach+1)*step<sheet.shape[1]:
   column=edge+(reach+1)*step;near=rows|np.append(rows[1:],False)|np.append(False,rows[:-1])
   rows=(sheet[y0:y1,column]!=0)&~in_a_box[y0:y1,column]&near
   if not rows.any():break
   reach+=1
  if step<0:left=reach
  else:right=reach
 if left or right:sides[tuple(c['crop'])]=(x0-left if left else c['crop'][0],x1+right if right else c['crop'][2])
overrides={}
def seq(start,values):
 for j,v in enumerate(values):overrides[start+j]=(v,0)
seq(0x25,[27,28,27,28]);
for j,c in enumerate([27,28,27,28]):overrides[0x2d+j]=(c,1)
seq(0x56,[0,1,2]);seq(0x86,list(range(37,43)));seq(0x8c,[74,74]);seq(0x96,[29,30,32,34,36]);seq(0x9b,[7,8]);seq(0x9d,[64,65,66,67]);seq(0xa1,[0,1,2,3,2,3]);seq(0xa7,[79,80,81]);seq(0xaa,[93,94]);seq(0xb0,[95,96]);seq(0xb6,[68,69,70,71]);seq(0xba,[0,1,2,1,0,2,0,1,2,5,6,0,0,6]);seq(0xc8,list(range(170,178)));seq(0xd0,[74,74,310,311,312,314,315,74,74,0,316,317,318,319,320,321]);seq(0xe0,list(range(125,136)))
# Explicit semantic matches for shared S3K poses, including the extra
# running-turnaround frames, which differ too much for pixel matching.
seq(0xa1,[4,5,6,85,86,87]);seq(0x8c,[75,74,63,72,97,98,99,103,128,128]);seq(0xad,[82,83,84]);seq(0xb0,[316,318,317,320,95,96]);seq(0xd0,[75,74,307,309,311,313,314,75,74,0]);seq(0xda,[218]*6+[219,220,221,222]);seq(0xef,list(range(259,271)))
seq(0x9b,[8,8]);seq(0x31,list(range(191,203)));seq(0x48,[0]);seq(0x49,list(range(235,248)));seq(0x56,[248,249,250]);seq(0x59,[254,255,256]);seq(0x69,list(range(203,218)));seq(0x78,list(range(113,121)));seq(0x80,list(range(125,131)));seq(0xe4,list(range(131,138)))
seq(0x3d,list(range(179,191)));seq(0x5c,[323,324,325,326,327,328,322]);seq(0x63,[138,142,143,144,145,146])
# FBZ2's spider crane sets animation $0E, which holds frame $C8.
# The supplied grab reference exactly matches cell 171, not adjacent cell 170.
overrides[0xc8]=(171,0)
# TONGARA-EXTRAS: RIGHT_DRAWINGS: moves that had a neighbouring drawing where the sheet has the game's own pose: hands up,
# hanging by bare hands as he turns, balancing, turning on the floor, and hanging from a bar as he turns. False: as they were.
RIGHT_DRAWINGS=True
if RIGHT_DRAWINGS:
 seq(0x63,[141]);seq(0x80,[108,109,110,111,112,107]);seq(0x94,[138,141]);seq(0xa1,[85,86,87])
 seq(0xc8,list(range(171,179)));seq(0xe4,[125,126,127,128,132,134,135])
 # SLOPE SLIDE, and FLUME, the water slides. The game has one frame, $8D, for the flume and for being hurt, where the sheet has a
 # Super picture for the flume and normal Sonic's for being hurt: the flume's is frame $D1, which nothing else uses, and
 # dcrsdk_super_flume (src/dcrsdk_idle.c) shows it there.
 seq(0xd7,[77,78]);seq(0xd1,[76])
FLUME,HURT=0xd1,0x8d
# TONGARA-EXTRAS: PLACED_AS_THE_GAME puts each picture where the game's own frame has the same drawing: every place within
# nine pixels is tried, and the one where the two pictures agree best is taken when they are surely the same drawing. Where the drawing
# is a new one, its 48x48 box on the sheet goes at the place all the others have, 24 left of his middle and 28 above it.
# False: as it was, centred by the picture's own width and height, which arms, feet and spikes change, so he shook.
PLACED_AS_THE_GAME=True;REACH=9;SHEET_BOX=(-24,-28);SURE=.45;SAME_DRAWING=.62;CLEARLY=.07;STANDING=(0xba,0xbb,0xbc)
def placed_as_the_game(i,v,a,cell):
 h,w=a.shape;y0,x0=v['y']+40,v['x']+40;tried=[]
 for dy in range(-REACH,REACH+1):
  for dx in range(-REACH,REACH+1):
   y,x=y0+dy,x0+dx
   if y<0 or x<0 or y+h>80 or x+w>80:continue
   b=np.zeros((80,80),np.uint8);b[y:y+h,x:x+w]=a;either=(b!=0)|(native[i]!=0)
   tried.append((float((b!=native[i])[either].mean()),abs(dx)+abs(dy),dx,dy))
 best=min(tried);rest=min(p[0] for p in tried if abs(p[2]-best[2])+abs(p[3]-best[3])>1)
 if native[i].any() and (best[0]<=SURE or best[0]<=SAME_DRAWING and rest-best[0]>=CLEARLY) and i not in STANDING:return v['x']+best[2],v['y']+best[3],'game'
 box=cell['box']
 if v.get('manual') and not v['rotation'] and box[2]-box[0]==48 and box[3]-box[1]==48:
  x,y=SHEET_BOX[0]+v['source'][0]-box[0],SHEET_BOX[1]+v['source'][1]-box[1]
  if 0<=y+40 and y+40+h<=80 and 0<=x+40 and x+40+w<=80:return x,y,'sheet'
 return v['x'],v['y'],'as it was'
if RIGHT_DRAWINGS:native[FLUME]=native[HURT]    # placed where $8D is
frames=[]
for i,v in enumerate(manifest):
 if not v:frames.append(np.zeros((80,80),np.uint8));continue
 if i in overrides:
  c,rot=overrides[i];box=cells[c]['crop'];v.update(cell=c,rotation=rot,source=box,manual=True)
  ys,xs=np.where(native[i]);a=np.rot90(sheet[box[1]:box[3],box[0]:box[2]],rot);h,w=a.shape
  v['x']=int((xs.min()+xs.max()+1)//2-w//2-40);v['y']=int((ys.min()+ys.max()+1)//2-h//2-40)
  if i in list(range(1,9))+list(range(0x21,0x25))+list(range(0x9b,0xa7))+list(range(0xb6,0xc8)):
   v['y']=int(ys.max()+1-h-40)
 if tuple(v['source']) in hanging:      # a picture placed by matching: its top left stays where it was
  old=v['source'];new=hanging[tuple(old)];turn=v['rotation']%4;left,up,right,down=old[0]-new[0],old[1]-new[1],new[2]-old[2],new[3]-old[3]
  v['x']-=(left,up,right,down)[turn];v['y']-=(up,right,down,left)[turn];v['source']=new
 box=v['source'];a=np.rot90(sheet[box[1]:box[3],box[0]:box[2]],v['rotation'])
 if PLACED_AS_THE_GAME:v['x'],v['y'],v['placed_by']=placed_as_the_game(i,v,a,cells[v['cell']])
 if tuple(box) in sides:
  assert v['rotation']==0,i
  x0,x1=sides[tuple(box)];v['x']-=box[0]-x0;v['source']=box=[x0,box[1],x1,box[3]];a=sheet[box[1]:box[3],x0:x1]
 h,w=a.shape;b=np.zeros((80,80),np.uint8);x=v['x']+40;y=v['y']+40;b[y:y+h,x:x+w]=a;frames.append(b)
# The eight peel-out poses, with each foot planted on the normal standing baseline.
normal=indexed('sonic-sheet.png');ncells=json.loads((out/'sonic-cells.json').read_text());peels=[]
# TONGARA-EXTRAS: PEEL_AS_THE_SHEET places each pose by its box on the sheet, where the body keeps still and only the
# feet move, at the place the game's own running frames have there ($21-$24 flat, $25-$28 on a slope, which match the
# sheet's boxes 38-45 pixel for pixel). The feet hanging under a slope pose's box are kept too. False: as it was, each
# pose centred by its own width with its lowest pixel on the baseline, which moved the body from pose to pose.
PEEL_AS_THE_SHEET=True
PEEL_FLAT=(16,12);PEEL_SLOPE=(14,14)     # where a box's top left goes
PEEL_HANGING=8                          # rows under the box to look in
for c in range(46,54):
 if PEEL_AS_THE_SHEET:
  x,y,x1,y1=ncells[c]['box'];left,top=PEEL_FLAT if c<50 else PEEL_SLOPE
  a=normal[y:y1+PEEL_HANGING,x:x1];h,w=a.shape;b=np.zeros((80,80),np.uint8);b[top:top+h,left:left+w]=a;peels.append(b)
  continue
 x,y,x1,y1=ncells[c]['crop'];a=normal[y:y1,x:x1];h,w=a.shape;b=np.zeros((80,80),np.uint8);b[59-h:59,40-w//2:40-w//2+w]=a;peels.append(b)
# Native map tables use signed relative 16-bit offsets. Both tables and tiles
# are embedded in the executable at a read-only virtual ROM address.
blob=bytearray(0x4000);records=[]
def frame_data(a):
 ys,xs=np.where(a)
 if not len(xs):return b'\0\0',b''
 x0=int(xs.min());y0=int(ys.min());x1=int(xs.max())+1;y1=int(ys.max())+1;tiles=bytearray();pieces=[]
 for x in range(x0,x1,8):
  y=y0
  while y<y1:
   tile=np.zeros((8,8),np.uint8);hh=min(8,80-y);ww=min(8,80-x);tile[:hh,:ww]=a[y:y+hh,x:x+ww]
   if not tile.any():y+=8;continue
   start=y;run=[]
   while y<y1 and len(run)<4:
    tile=np.zeros((8,8),np.uint8);hh=min(8,80-y);ww=min(8,80-x);tile[:hh,:ww]=a[y:y+hh,x:x+ww]
    if not tile.any():break
    run.append(tile);y+=8
   ti=len(tiles)//32
   for t in run:tiles.extend(((t[:,::2]<<4)|t[:,1::2]).tobytes())
   pieces.append(struct.pack('>bBHh',start-40,len(run)-1,ti,x-40))
 assert len(tiles)<=32*32,(len(tiles)//32,a.shape)
 return struct.pack('>H',len(pieces))+b''.join(pieces),bytes(tiles)
peels += [np.rot90(a,1).copy() for a in peels]
if PEEL_AS_THE_SHEET:                    # TONGARA-EXTRAS: the game's steep slope frames, $2D-$30, are turned and a pixel up and left
 peels[12:]=[np.roll(a,(-1,-1),(0,1)) for a in peels[12:]]
mapcursor=534;max_tiles=0
for i,a in enumerate(frames+peels):
 mapping,tiles=frame_data(a);base=0 if i<251 else 502;f=i if i<251 else i-251;offset=mapcursor-base;assert offset<32768
 blob[base+2*f:base+2*f+2]=struct.pack('>H',offset);blob[mapcursor:mapcursor+len(mapping)]=mapping;mapcursor+=len(mapping)
 if len(blob)%2:blob.append(0)
 if len(blob)//0x20000!=(len(blob)+max(0,len(tiles)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
 address=0x800000+len(blob);blob.extend(tiles);records.append((address,len(tiles)//2));max_tiles=max(max_tiles,len(tiles)//32)
assert mapcursor<0x4000
header='''#ifndef S3K_ORIGINS_H
#define S3K_ORIGINS_H
#include "s3k.h"
#define S3K_ORIGINS_BASE 0x800000u
#define S3K_ORIGINS_SUPER_MAP S3K_ORIGINS_BASE
#define S3K_ORIGINS_PEEL_MAP (S3K_ORIGINS_BASE+502u)
extern const uint8_t s3k_origins_data[];
extern const size_t s3k_origins_size;
extern const uint32_t s3k_origins_tiles[267][2];
S3kResult s3k_origins_load(S3kMemory *,uint32_t,uint8_t);
S3kResult s3k_peelout_update(S3kMemory *,uint32_t,int *,S3kZ80Bus,void *);
int s3k_peelout_animate(S3kMemory *,uint32_t);
#endif
'''
(root/'include/s3k_origins.h').write_text(header)
lines=['/* Generated by tools/build_origins_assets.py from the supplied sprite sheets. */','#include "s3k_origins.h"','const uint8_t s3k_origins_data[]={']
lines += [','.join(str(v) for v in blob[i:i+32])+',' for i in range(0,len(blob),32)];lines+=['};','const size_t s3k_origins_size=sizeof s3k_origins_data;','const uint32_t s3k_origins_tiles[267][2]={'];lines += [f'{{0x{a:x}u,{n}u}},' for a,n in records];lines+=['};'];(root/'src/origins_assets.c').write_text('\n'.join(lines)+'\n')
(out/'super-frame-map-reviewed.json').write_text(json.dumps(manifest,indent=2));np.save(out/'revised-super-reviewed.npy',np.array(frames));np.save(out/'peelout.npy',np.array(peels));(out/'origins-assets.bin').write_bytes(blob)
# QA sheets: original and replacement side by side, in the existing palette.
colors=np.array(pal,np.uint8);contact=Image.new('RGB',(12*160,21*100),(48,48,48));d=ImageDraw.Draw(contact)
for i,(a,b) in enumerate(zip(native,frames)):
 x=i%12*160;y=i//12*100;d.text((x+2,y),f'{i:02X}',fill='white')
 for k,c in enumerate((a,b)):
  rgb=colors[c];rgb[c==0]=48;contact.paste(Image.fromarray(rgb),(x+80*k,y+18))
contact.save(out/'super-reviewed-contact.png')
preview=Image.new('RGB',(8*80,100),(48,48,48));d=ImageDraw.Draw(preview)
for i,a in enumerate(peels):
 rgb=colors[a];rgb[a==0]=48;preview.paste(Image.fromarray(rgb),(i*80,18));d.text((i*80+5,2),str(i),fill='white')
preview.resize((1280,200),Image.Resampling.NEAREST).save(out/'peelout-preview.png')
print('Generated',len(blob),'bytes; maps',mapcursor,'max tiles',max_tiles)
