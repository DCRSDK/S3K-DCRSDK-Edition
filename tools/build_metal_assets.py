"""Build METAL SONIC's sprite set (src/dcrsdk_metal.c) from assets/metal/metal_sheet.png.

usage: python tools/build_metal_assets.py

The sheet follows Map_Sonic's own frame numbers: sixteen 56 pixel cells to a
row, frame 1 first, so frame n is cell n-1. It leaves out BF-C2 and DC-DF,
which no Sonic animation uses; those take a neighbour. Below and beside the
grid are the Blue Sphere set, the ICZ snowboard set, the HUD icon, the data
select and continue figures, the signpost face, the results name, the game
clear cards and the ending pose.

Mappings and tiles are laid out as tools/build_amy_assets.py lays hers out: a
251-entry offset table at S3K_METAL_MAP, 16 entries for the peel-out and four
maps of the same frames for Super's flight, then each frame's tiles, never crossing a 128 KiB DMA boundary.
Colours are folded into Sonic's palette line 0. Only slot 3, the middle blue,
is his own at run time, so everything else on that line is untouched.
"""
from pathlib import Path
import json,struct,sys
import numpy as np
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'));from kosinski_encode import kosinski_moduled
out=root/'assets/metal'
BASE=0xB40000
sheet=np.array(Image.open(out/'metal_sheet.png').convert('RGBA')).astype(np.int32)
native=np.load(root/'assets/origins/native-normal.npy')     # Sonic's 251 frames, 80x80, origin (40,40)

# ---- palettes ----------------------------------------------------------
def md(w):return np.array([((w>>s)&14)*16 for s in (0,4,8)],np.int32)
def to_md(c):return (min(7,(int(c[2])+16)//32)<<9)|(min(7,(int(c[1])+16)//32)<<5)|(min(7,(int(c[0])+16)//32)<<1)
SONIC=[0x000,0xEEE,0xE66,0xC42,0x822,0x080,0x00E,0x008,0x0AE,0x08E,0x8AE,0x46A,0xECC,0xCAA,0x866,0x222]
METAL=list(SONIC);METAL[3]=0xA44
LINE0=[(i,w) for i,w in enumerate(METAL) if i and i!=5]     # slot 5 is not a player colour
def quant(rgba,cands):
    q=np.zeros(rgba.shape[:2],np.uint8);rgb=rgba[...,:3];pal=np.array([md(w) for _,w in cands]);keys=np.array([k for k,_ in cands],np.uint8)
    d=((rgb[:,:,None,:]-pal[None,None])**2).sum(3);q=keys[d.argmin(2)];q[rgba[...,3]==0]=0;return q
def crop(x0,y0,x1,y1,trim=False):
    c=sheet[y0:y1,x0:x1].copy()
    if trim:
        ys,xs=np.where(c[...,3]>0);c=c[ys.min():ys.max()+1,xs.min():xs.max()+1]
    return c
def place(q,x,y,size=80):                                   # q's top left at (x,y) from the origin
    b=np.zeros((size,size),np.uint8);o=size//2
    for yy,xx in zip(*np.where(q>0)):
        Y,X=o+y+yy,o+x+xx
        if 0<=Y<size and 0<=X<size:b[Y,X]=q[yy,xx]
    return b

# ---- the grid ----------------------------------------------------------
def cell(f):
    """Frame f's cell on an 80x80 canvas about its origin. Two cells have a spare drawing
    stacked just above them (C9, CB), so rows are cut to what belongs to them."""
    r,c=divmod(f-1,16);cx,cy=78+56*c,84+56*r
    top={0xC9:-13,0xCB:-13}.get(f,-28);bottom={0xB9:20,0xBB:20}.get(f,28)
    right={0xDB:17}.get(f,28)                                  # the flying cells start just after DB
    return place(quant(crop(cx-28,cy+top,cx+right,cy+bottom),LINE0),-28,top)
MISSING={0xBF:0xBD,0xC0:0xBE,0xC1:0xBD,0xC2:0xBE,0xDC:0xDA,0xDD:0xDB,0xDE:0xDA,0xDF:0xDB}
def shift(b,dy,dx):
    r=np.zeros_like(b);ys,xs=np.where(b>0);Y,X=ys+dy,xs+dx;k=(Y>=0)&(Y<80)&(X>=0)&(X<80);r[Y[k],X[k]]=b[ys[k],xs[k]];return r
def reach(b,dy,dx):ys,xs=np.where(b>0);return int((ys*dy+xs*dx).max())
def fit_native(b,f):
    """The shift that best lays b over Sonic's frame f, for poses about something other than
    the floor: hands on a bar, a pole, a ball."""
    g=native[f]>0;best=(-1,0,0)
    for dy in range(-16,17):
        for dx in range(-16,17):
            c=shift(b,dy,dx)>0;s=(c&g).sum()/(c|g).sum()-0.0005*(abs(dy)+abs(dx))
            if s>best[0]:best=(s,dy,dx)
    return best
FLOOR=[*range(1,9),*range(0x21,0x25),*range(0x55,0x5c),*range(0x9b,0xa7),*range(0xac,0xb4),*range(0xb6,0xd0),
       *range(0xd2,0xd7),0xd9,*range(0xef,0xfb)]
SLOPE=[*range(9,0x11),*range(0x25,0x29)]                    # 45 degrees: the floor is down and right
FIT=[*range(0x5c,0x8c),*range(0x8e,0x9b),*range(0xa7,0xac),0xb4,0xb5,0xd0,0xd1,0xd7,0xd8,*range(0xe0,0xef)]
TURN={**{0x11+i:1+i for i in range(8)},**{0x19+i:9+i for i in range(8)},**{0x29+i:0x21+i for i in range(4)},**{0x2d+i:0x25+i for i in range(4)}}
frames=[np.zeros((80,80),np.uint8)]*251;report={}
for f in range(1,251):
    if f in TURN:continue
    b=cell(MISSING.get(f,f));dy=dx=0
    if f in FLOOR:dy=reach(native[MISSING.get(f,f)],1,0)-reach(b,1,0)
    elif f in SLOPE:
        d=reach(native[f],1,1)-reach(b,1,1);dy=dx=int(round(d/2))
    elif f in FIT:_,dy,dx=fit_native(b,f)
    frames[f]=shift(b,dy,dx);report[f'{f:02X}']=[int(dy),int(dx)]
for f,s in TURN.items():                                     # 90 and 135: quarter turns of 0 and 45 about the origin
    b=np.rot90(frames[s])
    if f<0x21:b=shift(b,1,0)
    if 0x19<=f<0x21 or f>=0x2d:                             # 135: the floor is up and right
        d=int(round((reach(native[f],-1,1)-reach(b,-1,1))/2));b=shift(b,-d,d)
    frames[f]=b

# ---- flight: the sheet's two flying cells, for the peel-out and Super's run ----------------
def scale2x(a):
    p=np.pad(a,1,mode='edge');c=p[1:-1,1:-1];u,d,l,r=p[:-2,1:-1],p[2:,1:-1],p[1:-1,:-2],p[1:-1,2:]
    o=np.zeros((a.shape[0]*2,a.shape[1]*2),a.dtype);k=(u!=d)&(l!=r)
    o[::2,::2]=np.where(k&(l==u),l,c);o[::2,1::2]=np.where(k&(u==r),r,c)
    o[1::2,::2]=np.where(k&(l==d),l,c);o[1::2,1::2]=np.where(k&(d==r),r,c);return o
def turn45(a):
    b=scale2x(scale2x(scale2x(a)));n=b.shape[0];yy,xx=np.mgrid[0:80,0:80];c=39.5;s=2**-0.5
    y,x=yy-c,xx-c;X=(x*s-y*s+c+.5)*8;Y=(x*s+y*s+c+.5)*8        # anticlockwise, as Sonic climbs a slope
    X=X.astype(int);Y=Y.astype(int);k=(X>=0)&(X<n)&(Y>=0)&(Y<n);o=np.zeros_like(a);o[k]=b[Y[k],X[k]];return o
FLY=((655,783,698,828),(699,783,742,828))                  # jet off, jet lit: the same body, 45 px apart
fly=[place(quant(crop(*FLY[0]),LINE0),655-676,783-812),place(quant(crop(*FLY[1]),LINE0),699-721,783-812)]
fly4=fly+[turn45(b) for b in fly]
fly4+=[np.roll(np.rot90(b),1,0) for b in fly4]             # slope*2+jet
flight=[fly4[s*2+(p&1)] for s in range(4) for p in range(4)]

# ---- mappings and tiles ------------------------------------------------
def pack(t):return ((t[:,::2]<<4)|t[:,1::2]).astype(np.uint8).tobytes()
def tiles_of(a,x0=None,y0=None):
    ys,xs=np.where(a)
    if not len(xs):return []
    x0=int(xs.min()) if x0 is None else x0;y0=int(ys.min()) if y0 is None else y0;x1,y1=int(xs.max())+1,int(ys.max())+1;H,W=a.shape;cols=[]
    def tile(y,x):
        t=np.zeros((8,8),np.uint8);s=a[max(0,y):y+8,max(0,x):x+8];oy,ox=max(0,-y),max(0,-x);t[oy:oy+s.shape[0],ox:ox+s.shape[1]]=s;return t
    for x in range(x0,x1,8):
        y=y0
        while y<y1:
            if not tile(y,x).any():y+=8;continue
            start=y;run=[]
            while y<y1 and len(run)<4 and tile(y,x).any():run.append(tile(y,x));y+=8
            cols.append((start,x,run))
    return cols
def count(a,**k):return sum(len(r) for _,_,r in tiles_of(a,**k))
def layout(a):
    """The 8x8 grid offset with the fewest tiles, then the fewest pieces."""
    ys,xs=np.where(a)
    if not len(xs):return []
    return min((tiles_of(a,int(xs.min())-i,int(ys.min())-j) for i in range(8) for j in range(8)),key=lambda c:(sum(len(r) for *_,r in c),len(c)))
def frame_data(a,first=0,word=0):
    o=a.shape[0]//2;pieces=[];tiles=bytearray()
    for y,x,run in layout(a):
        ti=len(tiles)//32
        for t in run:tiles+=pack(t)
        pieces.append(struct.pack('>bBHh',y-o,len(run)-1,word|(first+ti),x-o))
    return struct.pack('>H',len(pieces))+b''.join(pieces),bytes(tiles)
def tile_total(a):return sum(len(r) for *_,r in layout(a))
def trim(a,limit):
    a=a.copy()
    while tile_total(a)>limit:
        ys,xs=np.where(a);l,r=int(xs.min()),int(xs.max())
        a[:,l if (a[:,l]>0).sum()<=(a[:,r]>0).sum() else r]=0
    return a
blob=bytearray();extras={}
def align():
    while len(blob)%2:blob.append(0)
def add_tiles(t):
    align()
    if t and len(blob)//0x20000!=(len(blob)+len(t)-1)//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    at=(BASE+len(blob),len(t)//2);blob.extend(t);return at
def put_extra(k,d):align();extras[k]=(len(blob),len(d));blob.extend(d)
def table(bodies):
    o=bytearray(2*len(bodies))
    for i,b in enumerate(bodies):o[2*i:2*i+2]=struct.pack('>H',len(o));o+=b+(b'\0' if len(b)&1 else b'')
    return bytes(o)
TILE_LIMIT=32                                              # ArtTile_Player_1's slot
trimmed=[]
def limit(lst,n,tag):
    for i,a in enumerate(lst):
        t=trim(a,n)
        if (t!=a).any():trimmed.append((tag,hex(i),int((t!=a).sum())))
        lst[i]=t
limit(frames,TILE_LIMIT,'frame');limit(flight,TILE_LIMIT,'flight')
fd=[frame_data(a) for a in frames];pd=[frame_data(a) for a in flight]
main_map=table([b for b,_ in fd]);assert len(main_map)<0x8000
put_extra('MAP',main_map)
# The peel-out's map: frames 1-16. Set pieces hide him by setting frame 0 without loading it, so that and
# every other number the game could leave there draw nothing, here and in Super's flight maps below.
N=0x100;bodies=[b for b,_ in pd];BLANK=b'\0\0'
def flight_maps(pick,maps):
    o=bytearray();at=[];cur=2*N*maps+2
    for b in bodies:at.append(cur);cur+=len(b)
    for k in range(maps):
        for f in range(N):
            i=pick(k,f);o+=struct.pack('>H',(2*N*maps if i is None else at[i])-k*2*N)
    return bytes(o)+BLANK+b''.join(bodies)
put_extra('PEEL_MAP',flight_maps(lambda k,f:f-1 if 1<=f<=16 else None,1))
records=[add_tiles(t) for _,t in fd+pd]
# Super's flight: four maps, one per step, whose frames $21-$30 (Super Sonic's run) are the four angles.
put_extra('DDZ_MAP',flight_maps(lambda k,f:(f-0x21)//4*4+k if 0x21<=f<=0x30 else None,4))

# ---- HUD life icon: the sheet draws it exactly as ArtNem_SonicLifeIcon lies, 2x2 head then 4x2 tag
def colmajor(a,cols,rows):return b''.join(pack(a[r*8:r*8+8,c*8:c*8+8]) for c in range(cols) for r in range(rows))
def nemesis(data):
    """Inline codes only (6-bit escape, 3-bit run-1, 4-bit nybble)."""
    n=[v for b in data for v in (b>>4,b&15)];bits=[];i=0
    while i<len(n):
        k=1
        while i+k<len(n) and n[i+k]==n[i] and k<8:k+=1
        c=(0x3f<<7)|((k-1)<<4)|n[i];bits+=[(c>>s)&1 for s in range(12,-1,-1)];i+=k
    while len(bits)%8:bits.append(0)
    o=bytearray(struct.pack('>H',len(data)//32))+b'\xff'
    for k in range(0,len(bits),8):o.append(int(''.join(map(str,bits[k:k+8])),2))
    return bytes(o)+bytes(4)
head=quant(crop(621,968,637,984),LINE0)
TAG=[(5,0x0EE),(0x0E,0x044),(1,0xEEE),(0x0F,0x222)]        # the tag's line: yellow, its shadow, white, the x's shadow
tag=quant(crop(637,968,669,984),TAG)                       # METAL; the S. would not fit the four tiles
put_extra('LIFE_NEM',nemesis(colmajor(head,2,2)+colmajor(tag,4,2)))

# ---- data select -------------------------------------------------------
L1=[0x000,0xEEE,0xE66,0xC42,0x822,0x080,0x20C,0x206,0x0AE,0x08E,0x8AE,0x46A,0x64E,0xCAA,0x866,0x222]
DS=[(i,w) for i,w in enumerate(L1) if i not in (0,5,12)]
ART_SAVE_MISC=0x29F;DS_TILE=0x4EA                          # after the Extra art, before the zone card (0x51C)
fig=quant(crop(661,984,689,1024),DS);h,w=fig.shape
canvas=place(fig,-2-w//2,-h,128)
body,ds_tiles=frame_data(canvas,DS_TILE-ART_SAVE_MISC,0x2000)
ds_tiles=bytearray(ds_tiles);lives=DS_TILE+len(ds_tiles)//32
mini=quant(crop(639,984,655,1000),DS);wag=quant(crop(640,1000,656,1024),DS)
ds_tiles+=colmajor(mini,2,2)+colmajor(wag,2,3)
assert len(ds_tiles)//32<=0x51C-DS_TILE,len(ds_tiles)//32
H=lambda c,r:0xA000|(lives+c*2+r)
B=lambda c,r:0xA000|(lives+4+c*3+r)
lives_map=[H(0,0),H(1,0),0xA4AE,H(0,1),H(1,1),0xA4AF,B(0,0),B(1,0),0xA000,B(0,1),B(1,1),0xA4AE,B(0,2),B(1,2),0xA4AF]
put_extra('DS_FRAME',body);put_extra('DS_TILES',bytes(ds_tiles));put_extra('DS_LIVES',b''.join(struct.pack('>H',v) for v in lives_map))
# Game clear cards, 80x56 with a palette each for line 3: his own, and the red one for a clear with every emerald.
cards=[]
for i,x in enumerate((621,701)):
    c=crop(x,1065,x+80,1121);rgb=c[...,:3].astype(np.uint8)
    im=Image.fromarray(rgb).quantize(15,method=Image.Quantize.MEDIANCUT);p=np.array((im.getpalette()+[0]*45)[:45]).reshape(15,3)
    words=[0]
    for v in p:
        if to_md(v) not in words[1:]:words.append(to_md(v))
    q=quant(c,[(k,v) for k,v in enumerate(words) if k]);words+=[0]*(16-len(words));cards.append((q,words))
    n='' if i==0 else '2'
    put_extra(f'CARD{n}_TILES',b''.join(pack(q[r*8:r*8+8,k*8:k*8+8]) for r in range(7) for k in range(10)))
    put_extra(f'CARD{n}_PALETTE',b''.join(struct.pack('>H',v) for v in words))

# ---- results name: 72x16 in line 0; the sheet's is 75 wide, so the narrowest joins lose a column --------
name=quant(crop(700,1045,775,1061),LINE0)
if not name[:, -1].any():name=name[:,:-1]
while name.shape[1]>71:
    d=[int((name[:,x]!=name[:,x+1]).sum()) for x in range(name.shape[1]-1)];name=np.delete(name,int(np.argmin(d)),1)
res=np.zeros((16,72),np.uint8);res[:,71-name.shape[1]:71]=name
put_extra('RESULTS_KOSM',kosinski_moduled(colmajor(res[:,:32],4,2)+colmajor(res[:,32:64],4,2)+colmajor(res[:,64:],1,2))+bytes(4))
# ---- signpost: two 3x4 halves, tiles $20-$37 -----------------------------
sign=quant(crop(705,968,753,1000),LINE0);put_extra('SIGN_ART',colmajor(sign[:,:24],3,4)+colmajor(sign[:,24:],3,4))
# ---- slot reel symbol 1, 32x32, slots palette line 1 ---------------------
SLOT=[0x000,0xEEE,0x8EE,0x024,0x0AA,0x0EE,0x088,0x06E,0x00E,0x408,0xE80,0xE42,0x68E,0x688,0x444,0x200]
small=Image.fromarray(crop(621,1065,701,1121)[...,:3].astype(np.uint8)).resize((46,32),Image.Resampling.BOX)
face=np.array(small).astype(np.int32)[:,10:42];face=np.dstack([face,np.full(face.shape[:2],255)])
slot=quant(face,[(i,w) for i,w in enumerate(SLOT) if i]);put_extra('SLOT_ART',colmajor(slot,4,4))

# ---- Blue Sphere: Map_SStageSonic's 12 frames: 1 stood, 2-8 run, 9-11 jump -------------------------------
# byte_91E8 runs 2,6,7,8,7,6,2,3,4,5,4,3, so 2, 4 and 7 with the jet off and the rest lit alternate every step.
BSPAL=[0x000,0xEEE,0x64E,0x00E,0x008,0x004,0x64E,0x00E,0xC66,0xA44,0x822,0x222,0x00E,0x08E,0x8AE,0x866]
BSC=[(i,w) for i,w in enumerate(BSPAL) if i not in (0,2,6,7,12)]
bs_src=[(654,903,685,948),(684,896,717,954),(717,896,750,954),(752,907,780,943),(784,907,812,943),(816,908,844,942)]
bs_img=[quant(crop(*b,trim=True),BSC) for b in bs_src]
def bs(i,bottom):q=bs_img[i];return place(q,-(q.shape[1]//2),bottom-q.shape[0],128)
bsf=[np.zeros((128,128),np.uint8),bs(0,5)]+[bs(1 if f in (2,4,7) else 2,8) for f in range(2,9)]+[bs(3,-6),bs(4,-6),bs(5,-6)]
bsd=[frame_data(a) for a in bsf];assert max(len(t)//32 for _,t in bsd)<=44
put_extra('BS_MAP',table([b for b,_ in bsd]));put_extra('BS_PALETTE',b''.join(struct.pack('>H',v) for v in BSPAL))
bs_records=[add_tiles(t) for _,t in bsd]

# ---- ICZ snowboard, Map_SonicSnowboard's frames 1-12 ---------------------
SB_BOX=[(84,1100,132,1168),(138,1108,164,1168),(166,1108,213,1168),(217,1108,254,1168),(255,1108,293,1168),(295,1116,353,1160),
        (354,1118,411,1160),(412,1118,468,1160),(379,1060,425,1116),(326,1058,371,1116),(268,1060,324,1108),(210,1052,262,1108)]
# each drawing's top left from the object's origin, where it best covers Sonic's own frame
SB_AT=[(-22,-36),(-11,-18),(-23,-21),(-16,-22),(-19,-22),(-28,-17),(-27,-16),(-26,-15),(-27,-15),(-31,-21),(-27,-18),(-26,-19)]
sbf=[np.zeros((80,80),np.uint8)]
for b,(x,y) in zip(SB_BOX,SB_AT):sbf.append(place(quant(crop(*b,trim=True),LINE0),x,y))
limit(sbf,36,'snowboard');sbd=[frame_data(a) for a in sbf]
put_extra('SB_MAP',table([b for b,_ in sbd]));sb_records=[add_tiles(t) for _,t in sbd]

# ---- special stage results figure and continue icons, line 0 --------------
def box(q,h,w):
    o=np.zeros((h,w),np.uint8);q=q[-h:,:w];o[h-q.shape[0]:,(w-q.shape[1])//2:(w-q.shape[1])//2+q.shape[1]]=q;return o
wag0=quant(crop(640,1000,656,1024),LINE0);put_extra('SSR_ICON',colmajor(box(wag0,24,24),3,3))
stand=quant(crop(621,1000,639,1024),LINE0);s24=np.zeros((24,24),np.uint8);s24[:,:18]=stand
tap=s24.copy();foot=tap[20:24,10:].copy();tap[20:24,10:]=0;tap[19:23,10:]=np.where(foot>0,foot,tap[19:23,10:])   # the free foot a pixel up
put_extra('CONTINUE_ICONS',colmajor(s24[:16,:16],2,2)+colmajor(s24[16:],3,1)+colmajor(tap[16:],3,1))

# ---- the ending's pose: his own map and palette. The Super and Hyper flash (loc_5FD3A) writes slots 2-4 as light,
# middle, dark, so his blues lie that way; slot 15, his palest blue, is pale gold in the Super palette, as Sonic's is. ----
big=crop(777,969,841,1062,trim=True)
px=big[big[...,3]>0][:,:3].astype(np.uint8);pim=Image.fromarray(px.reshape(1,-1,3)).quantize(24,method=Image.Quantize.MEDIANCUT)
FIX=[0x000,0x822,0xA44,0xC66,0xEEE,0x00E,0x008,0x0EE,0x08E,0x222,0x666,0x888,0xAAA,0xCCC,0xE88]
POSE=[0,0x000]+[0xC66,0xA44,0x822]+[w for w in FIX if w not in (0x000,0x822,0xA44,0xC66)];assert len(POSE)==16
PC=[(i,w) for i,w in enumerate(POSE) if i]
bq=quant(big,PC);small_pose=None
r,c=divmod(0x8e-1,16);sm=quant(crop(78+56*c-28,84+56*r-28,78+56*c+28,84+56*r+28,trim=True),PC)
p0=np.zeros((160,160),np.uint8);p1=p0.copy()
def put_at(b,q,x,y):b[80+y:80+y+q.shape[0],80+x:80+x+q.shape[1]]=np.where(q>0,q,b[80+y:80+y+q.shape[0],80+x:80+x+q.shape[1]])
put_at(p0,sm,24-sm.shape[1]//2,36-sm.shape[0]//2);put_at(p1,bq,-(bq.shape[1]//2),-2-bq.shape[0]//2)
# assets/metal/metal_end_pose.png is what the game shows, and is there to be redrawn: two 160x160 cells, the
# small figure that jumps in and the big pose, the object's origin at each cell's centre (80,80). Kept indexed,
# its own 16 colours are used (0 clear; 2, 3 and 4, light to dark, flash for Super, so his blues belong there,
# and 15 is his highlight, pale gold for Super); saved any
# other way, each pixel takes the nearest of the colours below. The two together have 161 tiles. Without the
# file it is made from the sheet.
POSE_PNG=out/'metal_end_pose.png'
def save_pose(path,a,b):
    im=Image.fromarray(np.concatenate([a,b],1),'P');im.putpalette([int(v) for w in POSE for v in ((w>>s&14)*255//14 for s in (0,4,8))]);im.save(path,transparency=0)
if not POSE_PNG.exists():save_pose(POSE_PNG,p0,p1)
im=Image.open(POSE_PNG);assert im.size==(320,160),im.size
if im.mode=='P' and np.array(im).max()<16:
    v=(im.getpalette()+[0]*48)[:48];POSE=[0]+[to_md([c*224//255 for c in v[3*i:3*i+3]]) for i in range(1,16)];pq=np.array(im)
else:
    v=np.array(im.convert('RGBA')).astype(np.int32);v[...,3]=np.where(v[...,3]>127,255,0);pq=quant(v,PC)
p0,p1=pq[:,:160].copy(),pq[:,160:].copy()
b0,t0=frame_data(p0);b1,t1=frame_data(p1,len(t0)//32);assert (len(t0)+len(t1))//32<=161,f'the two poses take {(len(t0)+len(t1))//32} tiles; 161 is the most'
off=struct.pack('>5H',10,10+len(b0),10+len(b0),10+len(b0),10+len(b0))
put_extra('POSE_MAP',off+b0+b1);put_extra('POSE_KOSM',kosinski_moduled(t0+t1)+bytes(4));put_extra('POSE_PALETTE',b''.join(struct.pack('>H',v) for v in POSE))
put_extra('POSE_SUPER_PALETTE',b''.join(struct.pack('>H',v) for v in POSE[:2]+[0x0EE,0x0CE,0x0AC]+POSE[5:15]+[0xAEE]))

# ---- the end logo: Map_S3EndingGraphics frames 1-4, idle two then his act clear pose ----------------------
logo_bodies=[struct.pack('>H',0)];logo_records=[(0,0)];logo_img=[]
for f in (0xBD,0xBE,0xB0,0xB2):
    a=np.array(frames[f]);a=shift(a,19-(reach(a,1,0)-40),0);logo_img.append(a);b,t=frame_data(a,167);assert len(t)//32<=56
    logo_bodies.append(b);logo_records.append(add_tiles(t))
put_extra('LOGO_MAP',table(logo_bodies))
# ---- the ending's plane: the small standing figure (tiles 111-116), and the riders' pixels --------------
st=quant(crop(643,1026,657,1045,trim=True),LINE0);put_extra('END_STAND',colmajor(box(st,24,16),2,3))
# The far plane (frame 5, tile 87) has its rider in a few pixels of its own, drawn in line 1 with
# Pal_EndingSmallPlane. The sheet's tiny plane is that frame pixel for pixel; its rider is columns 8-11, rows
# 0-3. The two flesh coloured pixels it kept from Sonic's face become his red eye and grey jaw.
SMALL=[(1,0xEEE),(2,0xC42),(3,0x822),(4,0x00E),(5,0x008),(7,0x0AE),(9,0x46A),(0xA,0xECC),(0xC,0x866),(0xD,0x222)]
rider=quant(crop(663,1028,677,1040)[0:4,8:12],SMALL);rider[2,2:4]=(4,0xA)
put_extra('END_RIDER',rider.tobytes())
assert len(blob)<=0x40000,hex(len(blob))

# ---- output ------------------------------------------------------------
defs=''.join(f'#define S3K_METAL_{k} (S3K_METAL_BASE+0x{o:x}u)\n#define S3K_METAL_{k}_SIZE {n}u\n' for k,(o,n) in extras.items())
header=f'''#ifndef S3K_METAL_ASSETS_H
#define S3K_METAL_ASSETS_H
/* Generated by tools/build_metal_assets.py: Metal Sonic's sprites, icons and data select art (src/dcrsdk_metal.c). */
#include "s3k.h"
#define S3K_METAL_BASE 0x{BASE:x}u
{defs}#define S3K_METAL_DS_TILE 0x{DS_TILE:x}u
#define S3K_METAL_DS_FRAME_NUMBER 37u   /* after Amy's 36 */
extern const uint8_t s3k_metal_data[];
extern const size_t s3k_metal_size;
extern const uint32_t s3k_metal_tiles[267][2];      /* Map_Sonic's 251 frames, then flight: slope*4+step (address, words) */
extern const uint32_t s3k_metal_bs_tiles[12][2];    /* Blue Sphere */
extern const uint32_t s3k_metal_sb_tiles[13][2];    /* ICZ snowboard */
extern const uint32_t s3k_metal_logo_tiles[5][2];   /* the end logo */
extern const uint16_t s3k_metal_palette[16];
#endif
'''
arr=lambda n,r:f'const uint32_t s3k_metal_{n}[{len(r)}][2]={{'+','.join(f'{{0x{a:x}u,{k}u}}' for a,k in r)+'};'
src=['/* Generated by tools/build_metal_assets.py from assets/metal/metal_sheet.png. */','#include "s3k_metal_assets.h"','const uint8_t s3k_metal_data[]={']
src+=[','.join(map(str,blob[i:i+32]))+',' for i in range(0,len(blob),32)]
src+=['};','const size_t s3k_metal_size=sizeof s3k_metal_data;',arr('tiles',records),arr('bs_tiles',bs_records),arr('sb_tiles',sb_records),arr('logo_tiles',logo_records)]
src+=['const uint16_t s3k_metal_palette[16]={'+','.join(f'0x{w:03X}u' for w in METAL)+'};']
for tree in (root,root/'platform/dreamcast'):
    (tree/'include/s3k_metal_assets.h').write_text(header,newline='\n');(tree/'src/metal_assets.c').write_text('\n'.join(src)+'\n',newline='\n')
(out/'frame-shifts.json').write_text(json.dumps(report))

# ---- QA sheets ---------------------------------------------------------
def rgb(a,p,bg=48):
    q=np.array([md(w) for w in p],np.uint8);r=q[a];r[a==0]=bg;return Image.fromarray(r)
cols=10;qa=Image.new('RGB',(cols*140,28*80),(48,48,48));d=ImageDraw.Draw(qa)
for i in range(251):
    x,y=i%cols*140,i//cols*80;d.text((x+2,y),f'{i:02X}',fill='yellow')
    for k,(a,p) in enumerate(((native[i],SONIC),(frames[i],METAL))):
        im=rgb(a,p);dd=ImageDraw.Draw(im);dd.line((0,60,79,60),fill=(90,60,60));t=np.array(rgb(a,p));m=a>0;z=np.array(im);z[m]=t[m]
        qa.paste(Image.fromarray(z).crop((5,5,75,75)),(x+70*k,y+10))
for j,a in enumerate(flight):qa.paste(rgb(a,METAL).crop((5,5,75,75)),(j%20*70,26*80+10))
qa.save(out/'metal-contact.png')
q2=Image.new('RGB',(640,420),(48,48,48));P=lambda a,p,x,y:q2.paste(rgb(a,p),(x,y))
P(np.concatenate([head,tag],1),METAL,4,4);q2.paste(rgb(tag,[0,0xEEE,0,0,0,0x0EE]+[0]*8+[0x044,0x222]),(20,4));P(res,METAL,60,4);P(sign,METAL,140,4);P(slot,SLOT,196,4)
P(cards[0][0],cards[0][1],236,4);P(cards[1][0],cards[1][1],320,4);P(fig,L1,404,4);P(mini,L1,436,4);P(wag,L1,456,4);P(s24,METAL,480,4);P(tap,METAL,506,4);P(box(wag0,24,24),METAL,532,4);P(box(st,24,16),METAL,560,4);P(rider,[0,0xEEE,0xC42,0x822,0x00E,0x008,0,0x0AE,0,0x46A,0xECC,0,0x866,0x222,0,0],580,4)
for i,a in enumerate(bsf[1:]):P(a[14:80,40:88],BSPAL,4+i*50,66)
for i,a in enumerate(sbf[1:]):q2.paste(rgb(a,METAL).resize((52,52),0) if 0 else rgb(a[12:72,10:62],METAL),(4+i*53,134))
P(p0[80:160,80:160],POSE,4,200);P(p1[20:140,30:130],POSE,90,200)
for i,a in enumerate(logo_img):P(a,METAL,200+i*80,200)
q2.resize((1280,840),0).save(out/'metal-extras-preview.png')
print('bytes',len(blob),'max tiles',max(n//16 for _,n in records),'trimmed',trimmed,'ds tiles',len(ds_tiles)//32,'pose tiles',(len(t0)+len(t1))//32,'sb',[n//16 for _,n in sb_records],'bs',[n//16 for _,n in bs_records],'max pieces',max(b[1] for b,_ in fd+pd))
