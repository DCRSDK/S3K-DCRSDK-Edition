"""Build the experimental PLAY AS AMY sprite set from the S2A "Origins Amy" mod.

usage: python tools/build_amy_assets.py "<path to S2A - Origins Amy>"

Reads the mod's Data/Animations/Amy.ani and Data/Sprites/Players/Amy*.gif
(RSDKv4 formats), pairs every native Sonic mapping frame (0..250, the
numbering Map_Sonic / AniSonic use) with an Amy pose, and writes mappings and
4bpp tiles laid out exactly as tools/build_origins_assets.py lays out the
Origins Super Sonic set: a 251-entry offset table at S3K_AMY_MAP, a 16-entry
peel-out table at S3K_AMY_PEEL_MAP, then each frame's tiles, never crossing a
128 KiB DMA boundary. Colours are folded into Sonic's palette line 0; slots
2-4 (Sonic's blues) and 7 hold Amy's pinks and dress red at run time
(see src/dcrsdk_amy.c).
"""
from pathlib import Path
import json,struct,sys
import numpy as np
from PIL import Image,ImageDraw

root=Path(__file__).resolve().parents[1]
mod=Path(sys.argv[1]) if len(sys.argv)>1 else root/'assets/amy/mod'   # the mod's Amy.ani and Amy1-4.gif, copied in
out=root/'assets/amy';out.mkdir(parents=True,exist_ok=True)

# ---- RSDKv4 .ani -------------------------------------------------------
def parse_ani(path):
    d=path.read_bytes();p=0
    def u8():
        nonlocal p;v=d[p];p+=1;return v
    def s8():
        v=u8();return v-256 if v>127 else v
    def st():
        nonlocal p;n=u8();s=d[p:p+n].decode('latin-1');p+=n;return s
    sheets=[st() for _ in range(u8())];anims=[]
    for _ in range(u8()):
        name=st();n=u8();u8();u8();u8();fr=[]
        for _ in range(n):
            sh=u8();u8();x=u8();y=u8();w=u8();h=u8();px=s8();py=s8();fr.append((sh,x,y,w,h,px,py))
        anims.append((name,fr))
    return sheets,anims
sheets,anims=parse_ani(mod/'Data/Animations/Amy.ani')
names={n:i for i,(n,_) in enumerate(anims)}
names['HAMMER_JUMP']=39;names['HAMMER_SPIN']=49   # the mod has two anims called 'Hammer Jump'
gifs=[Image.open(mod/'Data/Sprites'/s) for s in sheets]
src_pal=np.array(gifs[0].getpalette()[:768],np.int32).reshape(256,3)
pix=[np.array(g) for g in gifs]

# ---- palette: Sonic's line 0 with Amy's colours in slots 2,3,4,7 -------
def md(word):  # 0BGR -> RGB 0..224
    return [((word>>s)&14)*16 for s in (0,4,8)]
SONIC=[0x000,0xEEE,0xE66,0xC42,0x822,0x080,0x00E,0x008,0x0AE,0x08E,0x8AE,0x46A,0xECC,0xCAA,0x866,0x222]
AMY=list(SONIC);AMY[2]=0xE6E;AMY[3]=0x84A;AMY[4]=0x628;AMY[7]=0x04C
amy_rgb=np.array([md(w) for w in AMY],np.int32)
remap=np.zeros(256,np.uint8)
for i in range(1,256):
    remap[i]=1+int(np.argmin(((amy_rgb[1:]-src_pal[i])**2).sum(1)))

def amy_frame(anim,frame,angle=0):
    """One Amy pose on an 80x80 canvas, object origin at (40,40)."""
    sh,x,y,w,h,px,py=anims[names[anim]][1][frame]
    a=remap[pix[sh][y:y+h,x:x+w]];a[pix[sh][y:y+h,x:x+w]==0]=0
    b=np.zeros((80,80),np.uint8);ox,oy=40+px,40+py
    x0,y0=max(0,ox),max(0,oy);x1,y1=min(80,ox+w),min(80,oy+h)
    b[y0:y1,x0:x1]=a[y0-oy:y1-oy,x0-ox:x1-ox]
    if angle:b=np.array(Image.fromarray(b).rotate(angle,resample=Image.Resampling.NEAREST))
    return b

# ---- S3K Sonic frame -> Amy pose ---------------------------------------
# From assets/amy/amy_sheet_full.png (the expanded sheet; cells found by
# amy_sheet_cells.json). A cell's origin is (25,25): her standing feet then
# sit on Sonic's, 19 px below the origin. Mod poses are used only for what
# the sheet has no cell for (hammer spin).
sheet=np.array(Image.open(out/'amy_sheet_full.png').convert('RGB')).astype(np.int32)
_cj=json.loads((out/'amy_sheet_cells.json').read_text())
sheet_cells=_cj['cells'];sheet_cells_raw=_cj['origin_cells']   # grown boxes, and the 48x48 ones that set the origin
# Boxes the cell list has too small, cutting off feet, hands or the hammer (and 419's, which took in the next
# box), as they are on the sheet. The origin still comes from the 48x48 one.
for _i,_b in {83:(205,200,253,252),84:(254,200,306,248),86:(360,200,408,256),235:(344,584,392,636),237:(442,584,490,636),
              238:(491,584,539,636),239:(540,584,588,636),240:(589,584,637,636),246:(883,584,931,636),247:(932,580,980,632),
              257:(176,664,232,712),260:(298,664,350,712),319:(785,784,833,836),338:(442,864,490,916),339:(491,864,539,916),
              419:(540,1048,588,1096),441:(50,1108,106,1156),442:(107,1108,159,1156),444:(209,1108,257,1164),
              534:(540,1311,588,1363)}.items():sheet_cells[_i]=list(_b)
SHEET_BG=[(38,123,218),(27,89,153),(84,165,75),(58,111,51)]
amy_rgb_cands=[(i,md(w)) for i,w in enumerate(AMY) if i]
def cell_background(c):
    """Background of a sheet cell: its four colours, but only where they reach the
    cell's edge, so greens inside a sprite (her socks) are not taken for it."""
    isbg=np.zeros(c.shape[:2],bool)
    for bgc in SHEET_BG:isbg|=np.all(c==bgc,axis=2)
    seen=np.zeros_like(isbg);h,w=isbg.shape
    stack=[(y,x) for y in range(h) for x in (0,w-1) if isbg[y,x]]+[(y,x) for x in range(w) for y in (0,h-1) if isbg[y,x]]
    while stack:
        y,x=stack.pop()
        if seen[y,x]:continue
        seen[y,x]=True
        for ny,nx in ((y+1,x),(y-1,x),(y,x+1),(y,x-1)):
            if 0<=ny<h and 0<=nx<w and isbg[ny,nx] and not seen[ny,nx]:stack.append((ny,nx))
    return seen
_qcache={}
def sheet_rgb(i):   # an expanded-sheet cell as RGB, -1 where it is background
    x0,y0,x1,y1=sheet_cells[i];c=sheet[y0:y1,x0:x1].copy();m=cell_background(c)
    c[m]=-1;ys,xs=np.where(~m);return c[ys.min():ys.max()+1,xs.min():xs.max()+1]
MISC_BG=[(147,187,236),(38,123,218)]
def scrop(x0,y0,x1,y1):
    """A sprite from the sheet's Miscellaneous boxes, RGB with -1 where the box
    background (its two blues, where they reach the crop's edge) shows."""
    c=sheet[y0:y1,x0:x1].copy();h,w=c.shape[:2];isbg=np.zeros((h,w),bool)
    for b in MISC_BG:isbg|=np.all(c==b,axis=2)
    seen=np.zeros_like(isbg);st=[(y,x) for y in range(h) for x in (0,w-1)]+[(y,x) for x in range(w) for y in (0,h-1)]
    while st:
        y,x=st.pop()
        if 0<=y<h and 0<=x<w and isbg[y,x] and not seen[y,x]:
            seen[y,x]=True;st+=[(y+1,x),(y-1,x),(y,x+1),(y,x-1)]
    c[seen]=-1;ys,xs=np.where(~seen);return c[ys.min():ys.max()+1,xs.min():xs.max()+1]
# Miscellaneous [3K] (and [1] for the continue screen's small figures)
MISC={'head':(938,1958,957,1976),'tag':(939,1975,972,1984),'results':(939,1984,992,2001),
      'sign':(1116,1958,1165,1992),'slot':(1164,1958,1198,1992),'wave':(1038,1991,1062,2020),
      'cont1':(97,1991,116,2015),'cont2':(115,1991,134,2015)}
def near(rgb,cands):  # key of the candidate (key, rgb) nearest to rgb
    return min(cands,key=lambda c:int(((np.array(c[1])-rgb)**2).sum()))[0]
def cell_frame(i,angle=0,flip=False):
    x0,y0,x1,y1=sheet_cells[i];c=sheet[y0:y1,x0:x1];m=~cell_background(c)
    q=np.zeros(c.shape[:2],np.uint8)
    for y,x in zip(*np.where(m)):
        k=tuple(c[y,x])
        if k not in _qcache:_qcache[k]=near(np.array(k),amy_rgb_cands)
        q[y,x]=_qcache[k]
    if flip:q=q[:,::-1]
    b=np.zeros((80,80),np.uint8);h,w=q.shape
    ox,oy=15-(x0-sheet_cells_raw[i][0]),15-(y0-sheet_cells_raw[i][1])   # a grown cell keeps its 48x48 origin
    ys,xs=np.where(q>0)
    for y,x in zip(ys,xs):
        X=ox+(w-1-x if False else x);Y=oy+y
        if 0<=X<80 and 0<=Y<80:b[Y,X]=q[y,x]
    if angle:b=np.array(Image.fromarray(b).rotate(angle,resample=Image.Resampling.NEAREST))
    return b
SWING=[(589,1048,616,1089),(617,1048,656,1076),(657,1048,682,1087),(683,1048,724,1077)]   # tight boxes, no origin of their own
def swing_frame(i):
    x0,y0,x1,y1=SWING[i];c=sheet[y0:y1,x0:x1];m=~cell_background(c);b=np.zeros((80,80),np.uint8)
    for y,x in zip(*np.where(m)):b[40-(y1-y0)//2+y,40-(x1-x0)//2+x]=near(c[y,x],amy_rgb_cands)
    return b
def amy_frame(anim,frame,angle=0):
    if anim=='SWING':return swing_frame(frame)
    if anim=='CELL':return cell_frame(frame,angle)
    sh,x,y,w,h,px,py=anims[names[anim]][1][frame]
    a=remap[pix[sh][y:y+h,x:x+w]];a[pix[sh][y:y+h,x:x+w]==0]=0
    b=np.zeros((80,80),np.uint8);ox,oy=40+px,40+py
    x0,y0=max(0,ox),max(0,oy);x1,y1=min(80,ox+w),min(80,oy+h)
    b[y0:y1,x0:x1]=a[y0-oy:y1-oy,x0-ox:x1-ox]
    if angle:b=np.array(Image.fromarray(b).rotate(angle,resample=Image.Resampling.NEAREST))
    return b
M={}
def put(start,items):
    for j,it in enumerate(items):M[start+j]=it
def cells(start,idx,angle=0):put(start,[('CELL',i,angle) for i in idx])
WALK=list(range(31,39));WALK45=list(range(39,47));RUN=list(range(47,51));RUN45=list(range(51,55))
# Stride phase and slope sets chosen by silhouette fit against Sonic's own
# frames (assets/origins/native-normal.npy): Sonic's walk frame 1+j is her
# cell j+1; 90 and 135 degrees are quarter turns of her drawn 0 and 45 sets.
walk=lambda seq:[seq[(j+1)%8] for j in range(8)]
cells(0x01,walk(WALK));cells(0x09,walk(WALK45));cells(0x11,walk(WALK),90);cells(0x19,walk(WALK45),90)
cells(0x21,RUN);cells(0x25,RUN45);cells(0x29,RUN,90);cells(0x2d,RUN45,90)
cells(0x31,range(344,356))                  # Twirl H
cells(0x3d,range(166,178))                  # Spring CS
cells(0x49,range(408,420))                  # Cylinder Walk (Inner) [3K]
cells(0x55,[290,279,280,281,285,286,287])   # Turntable [3K]: front, then back
cells(0x5c,[254,256,257,259,260,261,252])   # Pole Swing H [3K]; its first cell, 252, is Sonic's last
cells(0x63,range(245,251))                  # Pole Swing V
cells(0x69,range(381,396))                  # Cylinder Walk (Outer)
cells(0x78,range(440,448))                  # Rappel Bar Swing
cells(0x80,[236,237,238,239,240,235])       # Hang Move [3K]: along a bar, hand over hand
cells(0x86,range(131,137))                  # Spindash
cells(0x8c,[147,148,116,315])               # Hurt [3K], Bouncing [3K], Pulley [3K] (Marble Garden's)
cells(0x90,[224,225,226,451,316,317])       # Hang [3K], the last of Rappel Down [3K], Shimmy [3K]
cells(0x96,[55,56,58,60,62])                # Jump: ball, then each spin frame (AniSonic02 plays 96,97,96,98,96,99,96,9A)
cells(0x9b,[29,30]);cells(0x9d,range(127,131))
cells(0xa1,range(156,159));cells(0xa4,range(152,155))
cells(0xa7,[149,150,151,322,323,319])       # Die, (Unused), Drown, Cling [1/2/3K], Breathe
cells(0xad,[6,7,8]);cells(0xb0,range(204,208));cells(0xb4,[452,453])   # Horizontal Bar Hang [3K]
cells(0xb6,range(137,141));cells(0xba,[0,5,6,7,8,9,10,11,12])
cells(0xc3,[27,28,1,2,3]);cells(0xc8,range(190,198))
cells(0xd0,[338,339]);cells(0xd2,[340,341,342,343,343]);cells(0xd7,[336,337,8])   # Slope Slide, Transform, Flume [3K]
cells(0xda,[330]*6+[331,332,333,334])       # TwistRun [3K]
cells(0xe4,[369,370,371,372,376,377,378])   # Hang Twirl [3K], the turns Sonic is not simply flipped for
put(0xeb,[('SWING',i,0) for i in range(4)]) # Unused Swing [3K]
cells(0xef,range(303,315))                  # Spiral Run
assert len(M)==250 and min(M)==1 and max(M)==250,(len(M),min(M),max(M))
TILE_LIMIT=32                # ArtTile_Player_1's VRAM slot
frames=[np.zeros((80,80),np.uint8)];report=[]
# Hanging and swinging cells on the sheet are not drawn about her standing
# origin, so those frames are placed where they best cover Sonic's own frame
# (hands where his hands grip): a shift of up to 24 px, by silhouette overlap.
# The pole swings and the rappel bar swing turn about the bar, so each of
# their frames is fitted alone (hands on the bar).
REALIGN=[*[(i,) for i in (0x61,0x62,0x68)],*[(i,) for i in range(0x78,0x80)]]
# Where he hangs by his hands and they are the end of the drawing, hers go exactly on his: the outermost row
# or column of pixels on that side matches, and so does the middle of the 7 px band behind it.
HANDS={**{i:'top' for i in (0x63,0x64,*range(0x80,0x86),*range(0x90,0x96),0xb4,0xb5,*range(0xe4,0xec))},
       **{i:'left' for i in (0x5c,0x5d,0xaa,0xab,0xec)},**{i:'right' for i in (0x5e,0x5f,0x60,0xee)},
       **{i:'bottom' for i in (0x65,0x66,0x67,0xed)}}
def hands_shift(i,b):
    def at(a):
        a={'top':a,'bottom':a[::-1],'left':a.T,'right':a.T[::-1]}[HANDS[i]]>0
        ys,xs=np.where(a);y0=int(ys.min());band=np.where(a[y0:y0+7].any(0))[0];return y0,(int(band.min())+int(band.max()))/2
    (e0,m0),(e1,m1)=at(native_frames[i]),at(b);e,m=e0-e1,int(round(m0-m1))
    return {'top':(e,m),'bottom':(-e,m),'left':(m,e),'right':(m,-e)}[HANDS[i]]
native_frames=np.load(root/'assets/origins/native-normal.npy')
def group_shift(ids,imgs):
    """One shift for a whole animation: the best mean silhouette overlap with Sonic's frames."""
    def score(dy,dx):
        t=0
        for i,b in zip(ids,imgs):
            c=np.roll(np.roll(b>0,dy,0),dx,1);g=native_frames[i]>0;u=(c|g).sum()
            t+=(c&g).sum()/u if u else 0
        return t
    reach=24 if len(ids)>1 or ids[0] in range(0x78,0x80) else 12   # a lone pole-swing frame may not wander far
    best=max(((score(dy,dx),dy,dx) for dy in range(-reach,reach+1,2) for dx in range(-reach,reach+1,2)))
    _,dy,dx=best
    best=max(((score(dy+a,dx+b),dy+a,dx+b) for a in (-1,0,1) for b in (-1,0,1)))
    return best[1],best[2]
built={i:amy_frame(*M[i]) for i in range(1,251)};shifts={}
for group in REALIGN:
    ids=list(group);dy,dx=group_shift(ids,[built[i] for i in ids])
    for i in ids:built[i]=np.roll(np.roll(built[i],dy,0),dx,1);shifts[i]=(dy,dx)
built[0x8f]=np.roll(np.roll(built[0x8f],-5,0),-3,1);shifts[0x8f]=(-5,-3)   # Marble Garden's pulley: her hand on the ring, where his is
for i in HANDS:dy,dx=hands_shift(i,built[i]);built[i]=np.roll(np.roll(built[i],dy,0),dx,1);shifts[i]=(int(dy),int(dx))
for i in range(1,251):
    a,f,ang=M[i];frames.append(built[i]);report.append({'frame':i,'anim':a,'index':f,'angle':ang,'shift':shifts.get(i,(0,0))})
peels=[cell_frame((47+p) if s%2==0 else (51+p),90 if s>=2 else 0) for s in range(4) for p in range(4)]
hammers=[cell_frame(79+i) for i in range(8)]+[amy_frame('HAMMER_SPIN',i) for i in range(6)]
idles=[cell_frame(i) for i in (0,5,6,7,9,10,12,13,14,15,16,17,18)]   # her waiting animation (src/dcrsdk_idle.c)

# ---- mappings and tiles (same layout as build_origins_assets.py) ------
def tiles_of(a):
    ys,xs=np.where(a)
    if not len(xs):return []
    x0,y0,x1,y1=int(xs.min()),int(ys.min()),int(xs.max())+1,int(ys.max())+1;cols=[]
    for x in range(x0,x1,8):
        y=y0
        while y<y1:
            t=np.zeros((8,8),np.uint8);t[:min(8,80-y),:min(8,80-x)]=a[y:y+8,x:x+8]
            if not t.any():y+=8;continue
            start=y;run=[]
            while y<y1 and len(run)<4:
                t=np.zeros((8,8),np.uint8);t[:min(8,80-y),:min(8,80-x)]=a[y:y+8,x:x+8]
                if not t.any():break
                run.append(t);y+=8
            cols.append((start,x,run))
    return cols
def fit(a):
    """Drop the faintest columns of pixels at the edges until the frame fits the VRAM slot."""
    a=a.copy()
    while sum(len(r) for _,_,r in tiles_of(a))>TILE_LIMIT:
        ys,xs=np.where(a);l,r=int(xs.min()),int(xs.max())
        if (a[:,l]>0).sum()<=(a[:,r]>0).sum():a[:,l]=0
        else:a[:,r]=0
    return a
trimmed=0
for lst in (frames,peels,hammers,idles):
    for i,a in enumerate(lst):
        b=fit(a);trimmed+=int((b!=a).any());lst[i]=b
def frame_data(a):
    pieces=[];tiles=bytearray()
    for start,x,run in tiles_of(a):
        ti=len(tiles)//32
        for t in run:tiles.extend(((t[:,::2]<<4)|t[:,1::2]).astype(np.uint8).tobytes())
        pieces.append(struct.pack('>bBHh',start-40,len(run)-1,ti,x-40))
    return struct.pack('>H',len(pieces))+b''.join(pieces),bytes(tiles)
blob=bytearray(0x4000);records=[];mapcursor=588
for i,a in enumerate(frames+peels+hammers+idles):
    mapping,tiles=frame_data(a);base=0 if i<251 else 502 if i<267 else 534 if i<281 else 562;f=i if i<251 else i-251 if i<267 else i-267 if i<281 else i-281
    blob[base+2*f:base+2*f+2]=struct.pack('>H',mapcursor-base)
    blob[mapcursor:mapcursor+len(mapping)]=mapping;mapcursor+=len(mapping)
    if len(blob)%2:blob.append(0)
    if len(blob)//0x20000!=(len(blob)+max(0,len(tiles)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    records.append((0xB00000+len(blob),len(tiles)//2));blob.extend(tiles)
assert mapcursor<0x4000,mapcursor

# ---- icons: HUD life icon (Nemesis), data-select portrait and lives cells ----
def near(rgb,cands):  # index into cands (list of (key,rgb)) nearest to rgb
    return min(cands,key=lambda c:int(((np.array(c[1])-rgb)**2).sum()))[0]
amy_cands=[(i,md(w)) for i,w in enumerate(AMY) if i]
def tiles_colmajor(a,cols,rows):
    out=bytearray()
    for c in range(cols):
        for r in range(rows):
            t=a[r*8:r*8+8,c*8:c*8+8];out+=((t[:,::2]<<4)|t[:,1::2]).astype(np.uint8).tobytes()
    return bytes(out)
def quant(rgb,cands):
    out=np.zeros(rgb.shape[:2],np.uint8)
    for y in range(rgb.shape[0]):
        for x in range(rgb.shape[1]):
            if rgb[y,x,0]>=0:out[y,x]=near(rgb[y,x],cands)
    return out
# Level HUD: 2x2 head (Amy's line 0) then the 4x2 name tag, laid out as ArtNem_SonicLifeIcon is.
h_rgb=scrop(*MISC['head'])[-16:,-16:];head=np.zeros((16,16),np.uint8)
head[16-h_rgb.shape[0]:,16-h_rgb.shape[1]:]=quant(h_rgb,amy_cands)
extras_img=Image.open(root/'assets/amy/amy_extras.png');xpix=np.array(extras_img)
xp=extras_img.getpalette();xp=xp+[0]*(768-len(xp));xpal=np.array(xp[:768],np.int32).reshape(256,3);xbg=int(xpix[0,0])
def xcrop(x,y,w,h):   # RGB crop of the extras sheet, -1 where transparent
    a=xpix[y:y+h,x:x+w];rgb=xpal[a].copy();rgb[a==xbg]=-1;return rgb
def quant(rgb,cands):
    out=np.zeros(rgb.shape[:2],np.uint8)
    for y in range(rgb.shape[0]):
        for x in range(rgb.shape[1]):
            if rgb[y,x,0]>=0:out[y,x]=near(rgb[y,x],cands)
    return out
# HUD name tag: Sonic's layout (fill 5, shadow 0x0e, highlight 1, the x in 1 and 0x0f)
name=np.zeros((16,32),np.uint8);tag=scrop(*MISC['tag'])
X_GLYPH=['....wk..wk','.....wkwk.','......wk..','.....wkwk.','....wk..wk','....k...kk']   # the lives 'x', drawn here
for y,row in enumerate(X_GLYPH):
    for x,ch in enumerate(row):
        if ch!='.':name[10+y,2+x]={'w':1,'k':0x0f}[ch]
for y in range(tag.shape[0]):
    for x in range(min(tag.shape[1],30)):
        c=tuple(tag[y,x])
        if c[0]<0:continue
        v={(255,242,0):5,(74,73,0):0x0e,(255,255,255):1,(224,224,224):1,(32,32,32):0x0f}.get(c)
        if v is None:v=near(np.array(c),[(5,(224,224,0)),(0x0e,(64,64,0)),(1,(224,224,224)),(0x0f,(32,32,32))])
        name[1+y,2+x]=v
life=tiles_colmajor(head,2,2)+tiles_colmajor(name,4,2)
def nemesis(data):
    """Nemesis stream using only inline codes (6-bit escape, 3-bit run-1, 4-bit nybble)."""
    nyb=[];[nyb.extend((b>>4,b&15)) for b in data]
    bits=[];i=0
    while i<len(nyb):
        v=nyb[i];n=1
        while i+n<len(nyb) and nyb[i+n]==v and n<8 and (i+n)%8:n+=1
        code=(0x3f<<7)|((n-1)<<4)|v;bits+=[(code>>k)&1 for k in range(12,-1,-1)];i+=n
    while len(bits)%8:bits.append(0)
    out=bytearray(struct.pack('>H',len(data)//32))+b'\xff'
    for k in range(0,len(bits),8):out.append(int(''.join(map(str,bits[k:k+8])),2))
    return bytes(out)+bytes(4)   # the decoder reads a word ahead
life_nem=nemesis(life)
# Data select: line 1 is the players' line, line 2 the emeralds'; neither has room
# for Amy, so each pixel takes the nearer of the two and the portrait is two layers.
L1=[0x000,0xEEE,0xE66,0xC42,0x822,0x080,0x20C,0x206,0x0AE,0x08E,0x8AE,0x46A,0x64E,0xCAA,0x866,0x222]
L2=[0x000,0xEEE,0xAAA,0x0E4,0x080,0x0AE,0x06E,0x00E,0x44E,0xEE4,0xE60,0xE00,0xC8E,0xE4E,0xC08,0x444]
AMY_L2=(12,13,14)   # the emeralds' pinks; data select keeps these out of its white flicker for her
both=[((1,i),md(w)) for i,w in enumerate(L1) if i]+[((2,i),md(L2[i])) for i in AMY_L2]
ART_SAVE_MISC=0x29F
DS_TILE=0x79C          # 0xF380: past the H-scroll table at 0xF000, before the sprite table at 0xF800
# Her Victory [3K] pose (sheet cell 217, the last Victory frame), as Sonic's picture is his act clear pose.
pose_rgb=sheet_rgb(217);h,w=pose_rgb.shape[:2]
ox,oy=-2-w//2,-h        # feet on y 0, centred as Sonic's frame 5 is
layers={1:np.zeros((h,w),np.uint8),2:np.zeros((h,w),np.uint8)}
for y in range(h):
    for x in range(w):
        if pose_rgb[y,x,0]>=0:
            (line,i)=near(pose_rgb[y,x],both);layers[line][y,x]=i
ds_tiles=bytearray();ds_pieces=[]
for line in (2,1):        # hair layer first: earlier pieces draw on top
    a=layers[line];H=(h+7)//8*8;W=(w+7)//8*8;b=np.zeros((H,W),np.uint8);b[:h,:w]=a
    for cx in range(0,W,8):                      # a column at a time, trimmed to its pixels
        col=b[:,cx:cx+8];rows=[r for r in range(0,H,8) if col[r:r+8].any()]
        if not rows:continue
        r=rows[0]
        while r<=rows[-1]:
            n=min(4,(rows[-1]-r)//8+1)
            tile=DS_TILE+len(ds_tiles)//32;ds_tiles+=tiles_colmajor(col[r:r+8*n],1,n)
            word=(0x4000 if line==2 else 0x2000)|(tile-ART_SAVE_MISC)
            ds_pieces.append(struct.pack('>bBHh',oy+r,n-1,word,ox+cx));r+=8*n
ds_frame=struct.pack('>H',len(ds_pieces))+b''.join(ds_pieces)
# Lives block (3x5 plane cells, as SS_LIVES_MAP): framed head, then a small Amy for continues.
def cell_pick(img_rgb):   # per 8x8 cell: the line that matches it best
    cells={};out=np.zeros(img_rgb.shape[:2],np.uint8)
    for cy in range(0,img_rgb.shape[0],8):
        for cx in range(0,img_rgb.shape[1],8):
            best=None
            for line,pal in ((1,L1),(2,L2)):
                c=[(i,md(w_)) for i,w_ in enumerate(pal) if i and (line==1 or i in AMY_L2)];err=0;blk=np.zeros((8,8),np.uint8)
                for y in range(8):
                    for x in range(8):
                        rgb=img_rgb[cy+y,cx+x]
                        if rgb[0]<0:continue
                        i=near(rgb,c);blk[y,x]=i;err+=int(((np.array(md(pal[i]))-rgb)**2).sum())
                if best is None or err<best[0]:best=(err,line,blk)
            cells[(cx//8,cy//8)]=best[1];out[cy:cy+8,cx:cx+8]=best[2]
    return out,cells
hrgb=np.full((16,16,3),224,np.int32)          # a white box, as Sonic's head sits in
_hr=scrop(*MISC['head'])[-16:,-16:];_m=_hr[...,0]>=0;hrgb[16-_hr.shape[0]:,16-_hr.shape[1]:][_m]=_hr[_m]
def fit(rgb,h,w):   # a small figure in an h x w box, feet on the bottom, centred
    o=np.full((h,w,3),-1,np.int32);rh,rw=rgb.shape[:2];rgb=rgb[max(0,rh-h):,max(0,(rw-w)//2):][:h,:w];rh,rw=rgb.shape[:2]
    o[h-rh:,(w-rw)//2:(w-rw)//2+rw]=rgb;return o
brgb=fit(scrop(*MISC['wave'])[:,5:21],24,16)   # the 3K small Amy, as on the results screen; 16 wide here, so her body without the raised hand's edge
hi,hcells=cell_pick(hrgb);bi,bcells=cell_pick(brgb)
lives_tile0=DS_TILE+len(ds_tiles)//32
ds_tiles+=tiles_colmajor(hi,2,2)+tiles_colmajor(bi,2,3)
def cw(tile,line):return 0x8000|(line<<13)|tile
H=lambda c,r:cw(lives_tile0+c*2+r,hcells[(c,r)])
B=lambda c,r:cw(lives_tile0+4+c*3+r,bcells[(c,r)])
lives_map=[H(0,0),H(1,0),0xA4AE,H(0,1),H(1,1),0xA4AF,B(0,0),B(1,0),0xA000,B(0,1),B(1,1),0xA4AE,B(0,2),B(1,2),0xA4AF]
assert len(ds_tiles)//32<=36,len(ds_tiles)//32
extras={}
def put_extra(key,data):
    while len(blob)%2:blob.append(0)
    extras[key]=(len(blob),len(data));blob.extend(data)
put_extra('LIFE_NEM',life_nem);put_extra('DS_FRAME',ds_frame);put_extra('DS_TILES',bytes(ds_tiles))
put_extra('DS_LIVES',b''.join(struct.pack('>H',v) for v in lives_map))

# ---- the extras sheet: results name, signpost, slot reel, game clear card, Blue Sphere ----
sys.path.insert(0,str(root/'tools'));from kosinski_encode import kosinski_moduled
amy_line0=[(i,md(w)) for i,w in enumerate(AMY) if i]
# Results: Map_Results frame $13 is 72x16 (4x2, 4x2, 1x2 pieces from tile $578, line 0); AMY right-aligned.
res=np.zeros((16,72),np.uint8);r_rgb=scrop(*MISC['results']);rq=quant(r_rgb,amy_line0)
# The sheet's letters are Sonic's blue; their fill and shading become her pinks (line 0 slots 2-4).
RES_PINK={(33,67,201):2,(27,141,216):2,(32,32,192):2,(108,144,252):2,(96,96,224):2,(88,88,225):2,
          (47,56,176):2,(32,64,160):2,(32,32,128):4,(15,25,140):4}   # the sheet's texture specks in the fill: flat pink
for y in range(r_rgb.shape[0]):
    for x in range(r_rgb.shape[1]):
        k=tuple(int(v) for v in r_rgb[y,x])
        if k in RES_PINK:rq[y,x]=RES_PINK[k]
res[:,71-r_rgb.shape[1]:71]=rq
results=tiles_colmajor(res[:,0:32],4,2)+tiles_colmajor(res[:,32:64],4,2)+tiles_colmajor(res[:,64:72],1,2)
results_kosm=kosinski_moduled(results)
# Signpost: End Signs frame 0 is two 3x4 halves (tiles $20-$37), 48x32 with its border.
sign=scrop(*MISC['sign']);sign=sign[:,-48:] if sign.shape[1]>48 else sign;rows=[y for y in range(sign.shape[0]) if (sign[y,:,0]>=0).sum()>30]
panel=sign[rows[0]:rows[-1]+1]
if panel.shape[0]!=32:
    panel=np.array(Image.fromarray(np.where(panel<0,0,panel).astype(np.uint8)).resize((48,32),Image.Resampling.NEAREST)).astype(np.int32)
sq=quant(panel,amy_line0)
sign_tiles=tiles_colmajor(sq[:,0:24],3,4)+tiles_colmajor(sq[:,24:48],3,4)
# Slot reel symbol 1 (Sonic), 32x32 column-major, slots palette line 1 with slot 10 as her pink.
SLOT=[0x000,0xEEE,0x8EE,0x024,0x0AA,0x0EE,0x088,0x06E,0x00E,0x408,0xE6E,0xE42,0x68E,0x688,0x444,0x200]
slot_rgb=scrop(*MISC['slot'])[-32:,-32:]
slot=quant(np.where(slot_rgb[...,:1]<0,np.array([224,224,224]),slot_rgb),[(i,md(w)) for i,w in enumerate(SLOT) if i])
slot_tiles=tiles_colmajor(slot,4,4)
# Game clear card: 80x56 (the zone card's size), its own palette for line 3.
card_rgb=xcrop(86,157,84,60)[2:58,2:82]
cim=Image.fromarray(np.clip(card_rgb,0,255).astype(np.uint8)).quantize(15,method=Image.Quantize.MEDIANCUT)
cpal=np.array(cim.getpalette()[:45]).reshape(15,3)
card_words=[0]+[((min(7,(b+16)//32))<<9)|((min(7,(g+16)//32))<<5)|((min(7,(r+16)//32))<<1) for r,g,b in cpal]
card_words+=[0]*(16-len(card_words))
cq=quant(card_rgb,[(i,md(w)) for i,w in enumerate(card_words) if i])
card_tiles=b''.join(tiles_colmajor(cq[r*8:r*8+8,c*8:c*8+8],1,1) for r in range(7) for c in range(10))   # cells row by row
# Blue Sphere: Map_SStageSonic's 12 frames. 1-5 her run, 6-8 mirror 3-5, 9-10 spin, 11 ball.
bs_boxes=[(133,31,25,39),(165,26,25,45),(196,23,25,48),(227,23,27,48),(259,22,29,49)]
spin_boxes=[(333,33,24,29),(363,33,24,29)];ball_box=(302,35,24,27)
# Pal_SStage_Main line 0, Sonic's blues (8-10) as her pinks while she plays.
# Pal_SStage_Main line 0: slots 2-5 are the red spheres' (shared, unchanged);
# Sonic's own slots 8-11, 13 and 15 become hers while she plays.
BSPAL=[0x000,0xEEE,0x64E,0x00E,0x008,0x004,0x64E,0x00E,0x42A,0x408,0xA8E,0xCAA,0x00E,0x08E,0x8AE,0x04A]
bs_cands=[(i,md(w)) for i,w in enumerate(BSPAL) if i not in (0,6,7,12)]
def bs_frame(box,bottom,mirror=False):
    q=quant(xcrop(*box),bs_cands)
    if mirror:q=q[:,::-1]
    b=np.zeros((80,80),np.uint8);h,w=q.shape;x0=40-w//2;y0=max(0,40+bottom-h);b[y0:y0+h,x0:x0+w]=q;return b   # the tallest sit 3px low rather than lose hair
def bs_cell(i,bottom):
    q=quant(sheet_rgb(i),bs_cands);b=np.zeros((80,80),np.uint8);h,w=q.shape
    x0=40-w//2;y0=max(0,40+bottom-h);b[y0:y0+h,x0:x0+w]=q[:80-y0];return b
# Special Stage [3K]: 626 idle, 627-638 run, 639-643 jump (ball 640)
# byte_91E8 plays frames 2,6,7,8,7,6,2,3,4,5,4,3; the sheet's run 627-638 is those twelve
# steps in order, so frame 2 is 627, 6-8 are 628-630 and 3-5 are 634-636.
BS_RUN={2:627,3:634,4:635,5:636,6:628,7:629,8:630}
bs=[np.zeros((80,80),np.uint8),bs_cell(626,5)]+[bs_cell(BS_RUN[f],5) for f in range(2,9)]+[bs_cell(639,-6),bs_cell(641,-6),bs_cell(640,-6)]
BS_TILE_LIMIT=44   # ArtTile_SStage_Player1 and the Player 2 slot after it, unused when she plays alone
bs_map=bytearray(24);bs_tiles=[]
for i,a in enumerate(bs):
    mapping,tiles=frame_data(a);assert len(tiles)//32<=BS_TILE_LIMIT,(i,len(tiles)//32)
    bs_map[2*i:2*i+2]=struct.pack('>H',len(bs_map));bs_map+=mapping
    if len(bs_map)%2:bs_map.append(0)
    bs_tiles.append(tiles)
# Underwater: each zone's water sprite on the sheet is the Normal one (cell 757)
# pixel for pixel, so her water colours are read off by majority vote.
def sheet_pixels(i):
    x0,y0,x1,y1=sheet_cells[i];c=sheet[y0:y1,x0:x1];return c,~cell_background(c)
def to_md(rgb):return ((min(7,(int(rgb[2])+16)//32))<<9)|((min(7,(int(rgb[1])+16)//32))<<5)|((min(7,(int(rgb[0])+16)//32))<<1)
WATER=[(0x000,758),(0x001,759),(0x100,760),(0x101,760),(0x300,761),(0x301,761),(0x500,762),(0x501,763),(0x601,764)]
nrm,nm=sheet_pixels(757);water_rows=[]
for zone_act,cell in WATER:
    wat,wm=sheet_pixels(cell);votes={}
    for y,x in zip(*np.where(nm&wm)):
        votes.setdefault(tuple(nrm[y,x]),{}).setdefault(tuple(wat[y,x]),0);votes[tuple(nrm[y,x])][tuple(wat[y,x])]+=1
    row=[zone_act]
    for pal_slot in (2,3,4,7):
        key=min(votes,key=lambda k:sum((np.array(k)-md(AMY[pal_slot]))**2))
        row.append(to_md(max(votes[key],key=votes[key].get)))
    water_rows.append(row)
put_extra('WATER',b''.join(struct.pack('>5H',*r) for r in water_rows))
print('water',[[hex(v) for v in r] for r in water_rows])
put_extra('RESULTS_KOSM',results_kosm+bytes(4));put_extra('SIGN_ART',sign_tiles);put_extra('SLOT_ART',slot_tiles)
put_extra('CARD_TILES',card_tiles);put_extra('CARD_PALETTE',b''.join(struct.pack('>H',w) for w in card_words))
put_extra('BS_MAP',bytes(bs_map))
put_extra('BS_PALETTE',b''.join(struct.pack('>H',w) for w in BSPAL))

# Continue screen icons, ArtNem_ContinueIcons tiles 0-9: a 2x2 top (x -12, y -12) and two 3x1 leg strips (y +4).
# Tiny Continue [3K] (sheet cells 558, 559): her two standing figures, the second's feet as the other leg frame.
m0=quant(fit(sheet_rgb(558),24,16),amy_cands);m1=m0;m2=quant(fit(sheet_rgb(559),24,16),amy_cands)
# Special Stage results: Map_Results frame $29 is Sonic's 3x3 waving figure at tile $59D, line 0.
ss_icon=tiles_colmajor(quant(fit(scrop(*MISC['wave']),24,24),amy_cands),3,3)
put_extra('SSR_ICON',ss_icon)
legs=lambda m:np.pad(m[16:24],((0,0),(0,8)))
cont_tiles=tiles_colmajor(m0[0:16],2,2)+tiles_colmajor(legs(m1),3,1)+tiles_colmajor(legs(m2),3,1)
put_extra('CONTINUE_ICONS',cont_tiles)
bs_records=[]
for t in bs_tiles:
    while len(blob)%2:blob.append(0)
    if len(blob)//0x20000!=(len(blob)+max(0,len(t)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    bs_records.append((0xB00000+len(blob),len(t)//2));blob.extend(t)

# ICZ snowboard: Map_SonicSnowboard's 13 frames (0 empty), drawn by Neowl over Sonic's own
# (assets/amy/amy_snowboard.png: frames 1-12, 80x80 cells, origin 40,40 as the game places them).
# sub_3968E DMAs a frame to ArtTile_Player_1; Sonic's largest is 36 tiles, so hers stay within that.
SB_TILE_LIMIT=36
sb_img=np.array(Image.open(root/'assets/amy/amy_snowboard.png').convert('RGBA')).astype(np.int32)
sb_map=bytearray(26);sb_records=[];sb_frames=[]
for f in range(13):
    a=np.zeros((80,80),np.uint8)
    if f:
        cell=sb_img[:,80*(f-1):80*f];rgb=cell[...,:3].copy();rgb[cell[...,3]==0]=-1
        a=quant(rgb,amy_rgb_cands)
    sb_frames.append(a)
    mapping,tiles=frame_data(a);assert len(tiles)//32<=SB_TILE_LIMIT,(f,len(tiles)//32)
    sb_map[2*f:2*f+2]=struct.pack('>H',len(sb_map));sb_map+=mapping
    if len(sb_map)%2:sb_map.append(0)
    while len(blob)%2:blob.append(0)
    if len(blob)//0x20000!=(len(blob)+max(0,len(tiles)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    sb_records.append((0xB00000+len(blob),len(tiles)//2));blob.extend(tiles)
put_extra('SB_MAP',bytes(sb_map))

# The Doomsday: Super Sonic flies on Map_SuperSonic frames $21-$30 (run, at 0/45/90/135 degrees; Ani 01
# shows two of each). Super Amy there: Super Peelout (Unused) [CD], sheet cells 530-533 and their angled
# 534-537, all four in turn, built as the peel-out set is (0, 45, then each turned 90). Four maps, one per
# step of that cycle, each with entries $00-$30 so the game's own frame number still picks the angle;
# dcrsdk_amy picks the map and DMAs that step's tiles (s3k_amy_ddz_tiles).
ddz_frames=[cell_frame((530+p) if g%2==0 else (534+p),90 if g>=2 else 0) for g in range(4) for p in range(4)]
ddz_bodies=[];ddz_records=[]
for a_ in ddz_frames:
    while sum(len(r) for _,_,r in tiles_of(a_))>TILE_LIMIT:   # as fit(): the faintest edge column goes
        ys,xs=np.where(a_);l,r=int(xs.min()),int(xs.max())
        if (a_[:,l]>0).sum()<=(a_[:,r]>0).sum():a_[:,l]=0
        else:a_[:,r]=0
    mapping,tiles=frame_data(a_);ddz_bodies.append(mapping)
    while len(blob)%2:blob.append(0)
    if len(blob)//0x20000!=(len(blob)+max(0,len(tiles)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    ddz_records.append((0xB00000+len(blob),len(tiles)//2));blob.extend(tiles)
DDZ_ENTRIES=0x31;ddz=bytearray();body_at=[];cursor=4*2*DDZ_ENTRIES
for b_ in ddz_bodies:body_at.append(cursor);cursor+=len(b_)+(len(b_)&1)
for phase in range(4):
    t0=phase*2*DDZ_ENTRIES
    for f in range(DDZ_ENTRIES):
        g=min(3,max(0,(f-0x21)//4)) if f>=0x21 else 0
        ddz+=struct.pack('>H',body_at[g*4+phase]-t0)
for b_ in ddz_bodies:ddz+=b_+(b'\0' if len(b_)&1 else b'')
put_extra('DDZ_MAP',bytes(ddz))

# Ending pose (loc_5E2B6/loc_5E37A): ArtKosM_SonicEndPose (and Super Sonic's) at ArtTile_Ending_SonicTailsEndPose
# with Map_SonicTailsEndPoses frames 0 then 1 and Pal_SonicEndPose in line 3. Hers: Ending Pose [3K], sheet
# cells 548 (frame 0, inside Sonic's 0..48 x 0..72 box, feet on its bottom) and 545 (frame 1, centred, feet at
# y 64 as his), her own map and a palette of her own for that line. Sonic's art is 161 tiles; hers fit in that.
def pose_frame(rgb,cands,ox,oy):
    q=quant(rgb,cands);h,w=q.shape;pieces=[];tiles=bytearray()
    for x in range(0,w,8):
        y=0
        while y<h:
            def tile(yy):
                t=np.zeros((8,8),np.uint8);t[:min(8,h-yy),:min(8,w-x)]=q[yy:yy+8,x:x+8];return t
            if not tile(y).any():y+=8;continue
            start=y;run=[]
            while y<h and len(run)<4 and tile(y).any():run.append(tile(y));y+=8
            pieces.append((start+oy,len(run)-1,x+ox,run))
    return pieces
ep_small,ep_big=sheet_rgb(548),sheet_rgb(545)
_both=np.concatenate([ep_small[ep_small[...,0]>=0],ep_big[ep_big[...,0]>=0]]).astype(np.uint8)
_pq=Image.fromarray(_both.reshape(1,-1,3)).quantize(15,method=Image.Quantize.MEDIANCUT)
_pc=[to_md(c) for c in np.array(_pq.getpalette()[:45]).reshape(15,3)]
# Her hair's three main pinks in slots 2-4, lightest first: the ending's Super flash (loc_5FD3A) writes light,
# middle and dark there. Any pink left in another slot turns gold by its brightness in the Super palette, as
# Pal_SuperSonicEndPose (slot 5) has it, and her hair's dark red lines dark gold, so none stays pink under it.
_rgb=lambda w:md(w);_pink=lambda w:_rgb(w)[0]>=140 and _rgb(w)[2]>=80 and _rgb(w)[1]<=_rgb(w)[0]-60
_hits={w:int((np.array(_pq).ravel()==i).sum()) for i,w in enumerate(_pc)}
_hair=sorted(sorted([w for w in _pc if _pink(w)],key=lambda w:-_hits[w])[:3],key=lambda w:-sum(_rgb(w)))
assert len(_hair)==3,[hex(w) for w in _pc]
_rest=[w for w in _pc if w not in _hair]
POSE_PAL=[0,_rest[0]]+_hair+_rest[1:];POSE_PAL+=[0]*(16-len(POSE_PAL));POSE_PAL=POSE_PAL[:16]
print('pose palette',[hex(w) for w in POSE_PAL])
pose_cands=[(i,md(w)) for i,w in enumerate(POSE_PAL) if i]
h0,w0=ep_small.shape[:2];h1,w1=ep_big.shape[:2]
pose_frames=[pose_frame(ep_small,pose_cands,24-w0//2,72-h0),pose_frame(ep_big,pose_cands,-(w1//2),64-h1)]
pose_tiles=bytearray();pose_map=bytearray(10);bodies=[]
for pcs in pose_frames:
    body=struct.pack('>H',len(pcs))
    for y,hrun,x,run in pcs:
        ti=len(pose_tiles)//32
        for t in run:pose_tiles+=((t[:,::2]<<4)|t[:,1::2]).astype(np.uint8).tobytes()
        body+=struct.pack('>bBHh',y,hrun,ti,x)
    bodies.append(body)
assert len(pose_tiles)//32<=161,len(pose_tiles)//32
for f in range(5):   # frames 2-4 are Tails' in his set; hers repeat frame 1, never shown
    pose_map[2*f:2*f+2]=struct.pack('>H',len(pose_map) if f<2 else 0)
    if f<2:pose_map+=bodies[f]
off1=10+len(bodies[0]);pose_map[2:4]=struct.pack('>H',off1)
for f in (2,3,4):pose_map[2*f:2*f+2]=struct.pack('>H',off1)
put_extra('POSE_MAP',bytes(pose_map));put_extra('POSE_KOSM',kosinski_moduled(bytes(pose_tiles))+bytes(4))
put_extra('POSE_PALETTE',b''.join(struct.pack('>H',w) for w in POSE_PAL))
_gold=lambda w:0xAEE if sum(_rgb(w))>=sum(_rgb(_hair[0])) else 0x0CE if sum(_rgb(w))>=sum(_rgb(_hair[1])) else 0x0AC if sum(_rgb(w))>=sum(_rgb(_hair[2])) else 0x088
POSE_SUPER=[0x0EE if i==2 else 0x0CE if i==3 else 0x0AC if i==4 else _gold(w) if _pink(w) else 0x046 if w and _rgb(w)[1]==0 and _rgb(w)[2]>0 else w for i,w in enumerate(POSE_PAL)]
put_extra('POSE_SUPER_PALETTE',b''.join(struct.pack('>H',w) for w in POSE_SUPER));print('super pose',[hex(w) for w in POSE_SUPER])
print('ending pose tiles',len(pose_tiles)//32)

# The end logo (S3K logo screen, loc_5F31C): Sonic's figure is Map_S3EndingGraphics frames 1-4 (idle 1/2,
# then 1,1,3,4 to his victory pose) from ArtNem_S3EndingGraphics tiles 167-222 at ArtTile_Ending_S3Sprites,
# line 0. Hers: Idle (cell 0) and Waiting (cell 5), then Victory [3K] (cells 206, 217), feet at y 20 as his,
# with her own map (tiles from 167) and each frame's tiles DMAed there as it is shown (dcrsdk_amy_logo).
LOGO_TILE0=167;LOGO_LIMIT=56
logo_map=bytearray(10);logo_records=[(0,0)];logo_bodies=[struct.pack('>H',0)]
for cell in (0,5,206,217):
    rgb=sheet_rgb(cell);h_,w_=rgb.shape[:2]
    pcs=pose_frame(rgb,amy_cands,-(w_//2),20-h_);body=struct.pack('>H',len(pcs));tl=bytearray()
    for y,hrun,x,run in pcs:
        ti=LOGO_TILE0+len(tl)//32
        for t in run:tl+=((t[:,::2]<<4)|t[:,1::2]).astype(np.uint8).tobytes()
        body+=struct.pack('>bBHh',y,hrun,ti,x)
    assert len(tl)//32<=LOGO_LIMIT,(cell,len(tl)//32)
    logo_bodies.append(body)
    while len(blob)%2:blob.append(0)
    if len(blob)//0x20000!=(len(blob)+max(0,len(tl)-1))//0x20000:blob.extend(bytes(0x20000-len(blob)%0x20000))
    logo_records.append((0xB00000+len(blob),len(tl)//2));blob.extend(tl)
_c=10
for f,b_ in enumerate(logo_bodies):
    logo_map[2*f:2*f+2]=struct.pack('>H',_c);_c+=len(b_)
for b_ in logo_bodies:logo_map+=b_
put_extra('LOGO_MAP',bytes(logo_map))
print('logo tiles',[n//16 for _,n in logo_records])
# Ending, Map_SonicPlaneEnding frame 14: his small standing figure, tiles 111-116 (2x3 at -8,-12) of
# ArtKosM_SonicPlaneEnding, line 0. Hers: Distant Tornado [3K]'s first figure (sheet cell 560), feet on the
# bottom, centred; dcrsdk_amy_kos_module writes these over his as that art is unpacked.
_st=quant(fit(sheet_rgb(560),24,16),amy_cands)
put_extra('END_STAND',tiles_colmajor(_st,2,3))
# The far plane (frames 5, 6 and 26): his rider on the wing (frame 5, tile 87) and in the cockpit
# (frames 6/26, tile 90) are a few pixels of the plane's own tiles; her Distant Tornado [3K] figures 2 and 3
# (cells 561, 562) are kept here as pixels, 4x5 and 2x2, for dcrsdk_amy_kos_module to draw into those tiles.
# They are drawn in line 1's Pal_EndingSmallPlane, which has no pink: its slots 2 and 3 (only his blues there)
# become hers while she plays (dcrsdk_amy_palette).
SMALL=[(1,0xEEE),(2,0xE6E),(3,0x84A),(4,0x00E),(5,0x008),(7,0x0AE),(9,0x46A),(0xA,0xECC),(0xC,0x866),(0xD,0x222)]
_r2=quant(sheet_rgb(561),[(i,md(w)) for i,w in SMALL]);_r3=quant(sheet_rgb(562),[(i,md(w)) for i,w in SMALL])
print('riders',_r2.tolist(),_r3.tolist())
assert _r2.shape==(5,4) and _r3.shape==(2,2),(_r2.shape,_r3.shape)
put_extra('END_RIDERS',bytes(_r2.ravel())+bytes(_r3.ravel()))
print('snowboard tiles',[n//16 for _,n in sb_records])
_sbq=np.zeros((80,80*12,3),np.uint8)   # QA: her frames as they will be drawn, in her line 0
for f in range(1,13):_sbq[:,80*(f-1):80*f]=np.array([md(AMY[v]) if v else (60,60,60) for v in sb_frames[f].ravel()],np.uint8).reshape(80,80,3)
Image.fromarray(_sbq).resize((80*12*2,160),Image.Resampling.NEAREST).save(out/'amy-snowboard-preview.png')

header='''#ifndef S3K_AMY_H
#define S3K_AMY_H
/* Generated by tools/build_amy_assets.py: Amy's sprites, icons and data select art (src/dcrsdk_amy.c). */
#include "s3k.h"
#define S3K_AMY_BASE 0xB00000u
#define S3K_AMY_MAP S3K_AMY_BASE
#define S3K_AMY_PEEL_MAP (S3K_AMY_BASE+502u)
#define S3K_AMY_HAMMER_MAP (S3K_AMY_BASE+534u)   /* 0-7 Hammer Jump, 8-13 Hammer Spin */
#define S3K_AMY_IDLE_MAP (S3K_AMY_BASE+562u)   /* 0-12, her waiting animation (src/dcrsdk_idle.c) */
extern const uint8_t s3k_amy_data[];
extern const size_t s3k_amy_size;
extern const uint32_t s3k_amy_tiles[294][2];
extern const uint16_t s3k_amy_palette[16];
extern const uint32_t s3k_amy_bs_tiles[12][2];   /* Blue Sphere frames: address, words */
extern const uint32_t s3k_amy_sb_tiles[13][2];   /* ICZ snowboard frames: address, words */
extern const uint32_t s3k_amy_logo_tiles[5][2]; /* the end logo's Amy, frames 1-4: address, words */
extern const uint32_t s3k_amy_ddz_tiles[16][2];  /* The Doomsday's Super Amy: angle*4+step: address, words */
@EXTRAS@#define S3K_AMY_SS_MAP 0xB80000u   /* Map_SaveScreen plus her picture, built at run time */
int s3k_amy_playing(const S3kMemory *);
S3kResult s3k_amy_load(S3kMemory *,uint32_t,uint8_t,int);
S3kResult s3k_amy_jump(S3kMemory *,uint32_t);
S3kResult s3k_amy_air(S3kMemory *,uint32_t,int,uint32_t,S3kZ80Bus,void *);
void dcrsdk_amy_palette(S3kMemory *);
void dcrsdk_amy_plc(S3kMemory *,uint8_t *,unsigned);
uint32_t dcrsdk_amy_ss_mappings(S3kMemory *);
#define S3K_AMY_DS_FLASH_FRAME 38u         /* after Metal Sonic's: data select's emeralds on their white frame */
#define S3K_AMY_DS_FLASH_FRAMES 4u
uint8_t dcrsdk_amy_emerald_frame(uint8_t frame);
extern uint8_t dcrsdk_amy_ss_map[];
extern size_t dcrsdk_amy_ss_map_size;
#define S3K_AMY_WATER_ZONES 9u   /* rows: zone_act, then her water slots 2,3,4,7 */
#define S3K_AMY_RAM 0xB90000u        /* dcrsdk_amy_ram: a sign DPLC table and the card's tiles */
#define S3K_AMY_RAM_SIZE 0xa00u
extern uint8_t dcrsdk_amy_ram[];
uint32_t dcrsdk_amy_kos_source(const S3kMemory *,uint32_t);
uint32_t dcrsdk_amy_signpost_dplc(S3kMemory *,uint32_t,uint32_t);
uint32_t dcrsdk_amy_slot_strip(const S3kMemory *,uint8_t,uint32_t,uint16_t);
S3kResult dcrsdk_amy_bs_load(S3kMemory *,uint32_t,uint16_t);
int dcrsdk_amy_card(S3kMemory *,uint16_t,int,uint8_t);   /* tile address; Metal Sonic's; the slot's clear status */
void dcrsdk_amy_continue(S3kVdp *);
void dcrsdk_amy_ss_results(S3kVdp *);
int dcrsdk_amy_snowboard(S3kMemory *,uint32_t);
uint32_t dcrsdk_amy_end_pose(const S3kMemory *,uint16_t,uint32_t,int);   /* what: 0 art, 1 map, 2 palette */
void dcrsdk_amy_kos_queued(uint32_t,uint16_t);
void dcrsdk_amy_kos_module(S3kMemory *,uint16_t,uint16_t);
void dcrsdk_amy_logo(S3kMemory *,uint32_t,int);
#endif
'''
src=['/* Generated by tools/build_amy_assets.py from the S2A "Origins Amy" mod. */','#include "s3k_amy.h"','const uint8_t s3k_amy_data[]={']
src+=[','.join(str(v) for v in blob[i:i+32])+',' for i in range(0,len(blob),32)]
src+=['};','const size_t s3k_amy_size=sizeof s3k_amy_data;','const uint32_t s3k_amy_tiles[294][2]={']
src+=[f'{{0x{a:x}u,{n}u}},' for a,n in records]+['};']
src+=['const uint32_t s3k_amy_bs_tiles[12][2]={'+','.join(f'{{0x{a:x}u,{n}u}}' for a,n in bs_records)+'};']
src+=['const uint32_t s3k_amy_logo_tiles[5][2]={'+','.join(f'{{0x{a:x}u,{n}u}}' for a,n in logo_records)+'};']
src+=['const uint32_t s3k_amy_ddz_tiles[16][2]={'+','.join(f'{{0x{a:x}u,{n}u}}' for a,n in ddz_records)+'};']
src+=['const uint32_t s3k_amy_sb_tiles[13][2]={'+','.join(f'{{0x{a:x}u,{n}u}}' for a,n in sb_records)+'};']
src+=['const uint16_t s3k_amy_palette[16]={'+','.join(f'0x{w:03X}u' for w in AMY)+'};']
header=header.replace('@EXTRAS@',''.join(f'#define S3K_AMY_{k} (S3K_AMY_BASE+0x{o:x}u)\n#define S3K_AMY_{k}_SIZE {n}u\n' for k,(o,n) in extras.items())+f'#define S3K_AMY_DS_TILE 0x{DS_TILE:x}u\n#define S3K_AMY_DS_FRAME_NUMBER 36u\n')
for tree in (root,root/'platform/dreamcast'):
    (tree/'include/s3k_amy.h').write_text(header)
    (tree/'src/amy_assets.c').write_text('\n'.join(src)+'\n')
(out/'frame-map.json').write_text(json.dumps(report,indent=1))

# ---- QA sheet: Sonic's native frame beside Amy's -----------------------
orig=root/'assets/origins'
native=np.load(orig/'native-normal.npy') if (orig/'native-normal.npy').exists() else None
spal=np.array([md(w) for w in SONIC],np.uint8);apal=amy_rgb.astype(np.uint8)
cols=10;sheet=Image.new('RGB',(cols*140,((251+cols-1)//cols+2)*80),(48,48,48));d=ImageDraw.Draw(sheet)
for i in range(251):
    x=i%cols*140;y=i//cols*80;d.text((x+2,y),f'{i:02X}',fill='yellow')
    for k,(img,p) in enumerate(((native[i] if native is not None else None,spal),(frames[i],apal))):
        if img is None:continue
        rgb=p[img];rgb[img==0]=48;sheet.paste(Image.fromarray(rgb).crop((5,5,75,75)),(x+70*k,y+10))
for j,a in enumerate(peels):
    x=j*70;y=((251+cols-1)//cols)*80;rgb=apal[a];rgb[a==0]=48;sheet.paste(Image.fromarray(rgb).crop((5,5,75,75)),(x,y+10))
sheet.save(out/'amy-contact.png')
print('Generated',len(blob),'bytes; maps',mapcursor,'max tiles',max(n//16 for _,n in records),'trimmed',trimmed)
# QA: the extras as they will be drawn (results/sign/Blue Sphere in her line 0, slot in its line, card in its own)
qa=Image.new('RGB',(560,170),(48,48,48));
def paste(a,pal,x,y):
    rgb=np.array([md(w) for w in pal],np.uint8)[a];rgb[a==0]=48;qa.paste(Image.fromarray(rgb),(x,y))
paste(res,AMY,4,4);paste(sq,AMY,84,4);paste(slot,SLOT,140,4);paste(cq,card_words,180,4);paste(name,[0,0xEEE,0,0,0,0x0EE,0,0,0,0,0,0,0,0,0x044,0x222],270,4)
for i,a in enumerate(bs[1:]):paste(a[8:72,16:64],BSPAL,4+i*48,80)
qa.resize((1120,340),Image.Resampling.NEAREST).save(out/'amy-extras-preview.png')
