# Blue Sphere grid alignment (TONGARA-EXTRAS: WIDESCREEN). Inputs: assets/origins/mania-ss-floor-masks.png and one
# inspector dump per perspective table (S3K_SS_DUMP=..., files afNN.bin: floor pixels + cell table + palette).
# Finds the checker corners in both floors and writes each cell's shift to src/dcrsdk_ss_grid.c.
import numpy as np,struct,pickle
from PIL import Image
from scipy import ndimage
M=np.array(Image.open('/mnt/user-data/outputs/mania-ss-floor-masks.png')).reshape(47,240,512)[:,8:232,44:468]
def corners(img):
    H,W=img.shape;acc=np.zeros((H,W),bool)
    for r in (2,3,4):
        P=np.pad(img,r,mode='edge').astype(int)
        g=lambda dy,dx:P[r+dy:r+dy+H,r+dx:r+dx+W]
        for (a,b,c,d) in (((-r,-r),(r,r),(-r,r),(r,-r)),((-r,0),(r,0),(0,-r),(0,r))):
            A,B,C,D=g(*a),g(*b),g(*c),g(*d)
            acc|=(A==B)&(C==D)&(A!=C)&(A>0)&(C>0)
    l,n=ndimage.label(acc,structure=np.ones((3,3)))
    c=ndimage.center_of_mass(acc,l,range(1,n+1))
    return np.array([(x,y) for y,x in c]) if n else np.zeros((0,2))
def load(af):
    b=open('/tmp/ssd/sel/af%02d.bin'%af,'rb').read()
    mf=b[0];idx=np.frombuffer(b[4:4+71680],np.uint8).reshape(224,320)
    tab=b[4+71680:4+71680+1440];cr=b[4+71680+1440:]
    col=[cr[2*k:2*k+2] for k in range(64)];fl=sorted(set(col[0x38:0x40]))
    cls=np.zeros((224,320),np.uint8)
    for k in range(0x38,0x40): cls[idx==k]=1+fl.index(col[k])
    cells=[]
    for i in range(240):
        w,x,y=struct.unpack('>Hhh',tab[6*i:6*i+6])
        cells.append((i//15,i%15,w,x-128,y-128))
    return mf,cls,cells
if __name__=='__main__':
  for af in list(range(0,8))+list(range(16,23)):
    mf,cls,cells=load(af)
    cm=corners(cls);ca=corners(M[mf])-[52,0]
    dm=[];da=[]
    for r,c,w,x,y in cells:
        if not w: continue
        for lst,cc in ((dm,cm),(da,ca)):
            if len(cc)==0: continue
            d=cc-[x,y];k=np.argmin((d**2).sum(1))
            if (d[k]**2).sum()<144: lst.append(d[k])
    f=lambda d:(np.round(np.mean(d,0),1),np.round(np.std(d,0),1),np.round(np.abs(d).max(0),1),len(d)) if len(d) else None
    print(af,mf,'MD corner-pos mean,std,max,n',f(np.array(dm)),'| Mania',f(np.array(da)),'ncorn',len(cm),len(ca))
import sys;sys.path.insert(0,'/tmp')
from ana2 import *
FR=list(range(0,8))+list(range(16,23))
def near(cc,q,rad):
    if len(cc)==0: return None
    d=cc-q;k=np.argmin((d**2).sum(1))
    return cc[k] if (d[k]**2).sum()<=rad*rad else None
out={};stats=[]
for af in FR:
    mf,cls,cells=load(af)
    exp=2*af if af<8 else 33+2*(af-16)
    assert mf==exp,(af,mf)
    cm=corners(cls);ca=corners(M[mf])-[52,0]
    P={(r,c):np.array([x,y],float) for r,c,w,x,y in cells if w}
    W={(r,c):w for r,c,w,x,y in cells if w}
    O={}
    for k,p in P.items():
        if 4<=p[0]<=315 and p[1]<214:
            m=near(cm,p+[0,3],8)
            if m is not None: O[k]=m-p
    def expect(k):
        if k in O: return O[k]
        r,c=k
        cand=sorted((abs(cc-c),cc) for (rr,cc) in O if rr==r)
        if cand: 
            o=O[(r,cand[0][1])].copy();return o
        cand=[O[j] for j in O if abs(W[j]-W[k])<=3]
        return np.mean(cand,0) if cand else np.array([0.,3.])
    E={k:expect(k) for k in P}
    def spacing(k):
        r,c=k;d=[np.hypot(*(P[j]-P[k])) for j in ((r,c-1),(r,c+1),(r-1,c),(r+1,c)) if j in P]
        return min(d) if d else 0
    Mt={}
    for k,p in P.items():
        s=spacing(k)
        if s<9: continue
        m=near(ca,p+E[k],min(6,0.3*s))
        if m is not None: Mt[k]=m
    changed=True
    while changed:
        changed=False
        for k,p in P.items():
            if k in Mt: continue
            s=spacing(k)
            if s<9: continue
            r,c=k;preds=[]
            for dr,dc in ((0,1),(0,-1),(1,0),(-1,0)):
                n1=(r+dr,c+dc);n2=(r+2*dr,c+2*dc)
                if n1 in Mt:
                    d1=Mt[n1]-(P[n1]+E[n1])
                    if n2 in Mt:
                        d2=Mt[n2]-(P[n2]+E[n2]);preds.append(p+E[k]+d1+(d1-d2))
                    else: preds.append(p+E[k]+d1)
            if not preds: continue
            q=np.mean(preds,0)
            m=near(ca,q,min(9,0.4*s))
            if m is not None: Mt[k]=m;changed=True
    corr=np.zeros((240,2),int)
    for k,m in Mt.items():
        d=np.round(m-(P[k]+E[k])).astype(int)
        corr[k[0]*15+k[1]]=np.clip(d,-40,40)
    out[af]=corr
    mag=[np.hypot(*corr[k[0]*15+k[1]]) for k in Mt]
    inview=[k for k in P if -52<=P[k][0]<=371]
    un=[k for k in inview if k not in Mt and spacing(k)>=9]
    stats.append((af,mf,len(P),len(Mt),round(float(np.mean(mag)),1),round(float(np.max(mag)),1),len(un)))
    print('af',af,'mania',mf,'cells',len(P),'matched',len(Mt),'mean|corr|',stats[-1][4],'max',stats[-1][5],'unmatched big cells in view',un)
pickle.dump(out,open('/tmp/ssd/corr.pkl','wb'))
