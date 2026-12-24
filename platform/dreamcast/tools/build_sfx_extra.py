"""Render the continuous-range effects (BC-DF, not DC) that build_sfx_bank.py leaves on
live synthesis, into disc/sfx_extra/. Does not touch disc/sfx or any current bank.
Usage: python tools/build_sfx_extra.py <render_sfx_extra exe> <wav2adpcm exe> [hex,ids]
(Optional id list renders only those; results accumulate in hosttest/sfx_extra_work/*.json.)
Per stem: a one-shot (single request, natural end) and, when refreshing sustains the
effect, a loop template (attack + seamless sustain loop, 8 ms crossfade, as R33)."""
import json,pathlib,struct,subprocess,sys,wave,hashlib
import numpy as np
root=pathlib.Path(__file__).resolve().parent.parent
rsx,enc=[str(pathlib.Path(x).resolve()) for x in sys.argv[1:3]]
rom=str(root/'disc/Sonic3K.md');out=root/'disc/sfx_extra';out.mkdir(exist_ok=True)
work=root/'hosttest/sfx_extra_work';work.mkdir(exist_ok=True)
MAXS=65472;REFRESH=8
def stem(ident,track,frames,refresh,rate=32000):
    p=work/f'{ident:02x}-{track}-{refresh}-{rate}.pcm'
    subprocess.run([rsx,rom,'stem',f'{ident:x}',str(track),str(frames),str(refresh),str(p),str(rate)],check=True)
    st=[list(map(int,l.split())) for l in open(str(p)+'.state')]
    return np.fromfile(p,dtype='<i2').astype(np.int32),st
def decode(b):
    tbl=[230,230,230,230,307,409,512,614];h=0;s=127;o=np.empty(len(b)*2,np.int32);i=0
    for byte in b:
        for nib in (byte&15,byte>>4):
            d=nib&7;diff=min(max(((1+(d<<1))*s)>>3,0),32767)
            h=h-diff if nib&8 else h+diff;h=min(max(h,-32768),32767)
            s=min(max((tbl[d]*s)>>8,127),24576);o[i]=h;i+=1
    return o
def encode(name,x,rate):
    x=np.clip(x,-32768,32767).astype('<i2');n=(len(x)+63)&~63;x=np.concatenate([x,np.zeros(n-len(x),'<i2')])
    w=work/(name+'.wav')
    with wave.open(str(w),'wb') as f:f.setnchannels(1);f.setsampwidth(2);f.setframerate(rate);f.writeframes(x.tobytes())
    a=out/(name+'.adp');subprocess.run([enc,'-n','-t',str(w),str(a)],check=True,stdout=subprocess.DEVNULL)
    data=a.read_bytes();assert len(data)==n//2,(name,len(data),n)
    d=decode(data);sig=float((x.astype(np.float64)**2).sum());err=float(((x-d)**2).sum())
    return data,d,n,round(10*np.log10(sig/err),1) if err and sig else None
def onset(st):
    return next((r[1] for r in st if r[2]),None)
def find_loop(sig,lo,hi_e,W=512):
    """Joint seam search over summed stems: minimise windowed error between s and e."""
    a=sig.astype(np.float64);best=(np.inf,0,0)
    for s in range(lo,min(lo+24000,hi_e-4096),256):
        w=a[s-W//2:s+W//2];es=np.arange(s+4096,hi_e-W//2)
        if len(es)==0:break
        seg=np.lib.stride_tricks.sliding_window_view(a[es[0]-W//2:es[-1]+W//2],W)
        e2=(seg**2).sum(1);x=seg@w;err=e2-2*x+(w**2).sum()
        k=int(np.argmin(err));sc=err[k]/W/max(1.0,(w**2).mean())
        if sc<best[0]:best=(sc,s,int(es[k]))
    return best
probe={}
ALL=[i for i in range(0xbc,0xe0) if i!=0xdc]
IDS=[int(x,16) for x in sys.argv[3].split(',')] if len(sys.argv)>3 else ALL
for ident in IDS:
    rows=[list(map(int,l.split())) for l in subprocess.run([rsx,rom,'probe',f'{ident:x}'],check=True,capture_output=True,text=True).stdout.splitlines()]
    mask=0;last=-1
    for r in rows:
        mask|=r[1]
        if r[1]:last=r[0]
    probe[ident]=(mask,last)
report=[]
for ident,(mask,last) in probe.items():
    tracks=[t for t in range(7) if mask>>t&1]
    item=dict(id=ident,tracks=tracks,single_request_frames=last+1,stems=[])
    if not tracks:
        item['status']='silent/no tracks';(work/f'{ident:02x}.json').write_text(json.dumps(item));continue
    # One-shot: single request through natural end plus release tail.
    frames=last+1+60;rate=32000
    stems=[stem(ident,t,frames,0)[0] for t in tracks]
    L=max(len(x) for x in stems)
    if L>MAXS:
        rate=max(8000,(32000*MAXS//L)//100*100)
        stems=[stem(ident,t,frames,0,rate)[0] for t in tracks]
    for t,x in zip(tracks,stems):
        nz=np.nonzero(np.abs(x)>8)[0];x=x[:nz[-1]+1+rate//100] if len(nz) else x[:0]
        if len(x)==0:item['stems'].append(dict(track=t,kind='oneshot',status='silent'));continue
        if len(x)>MAXS:x=x[:MAXS]
        data,d,n,snr=encode(f'{ident:02x}-t{t}-oneshot',x,rate)
        item['stems'].append(dict(track=t,kind='oneshot',rate=rate,frames=n,bytes=len(data),codec_snr_db=snr,sha256=hashlib.sha256(data).hexdigest()))
    # Loop template: refreshed every REFRESH frames; only if refresh sustains it.
    rend=[stem(ident,t,600,REFRESH) for t in tracks]
    sustained=all(sum(r[2] for r in st[-120:])==120 for _,st in rend)
    item['sustained_by_refresh']=sustained
    if sustained:
        on=min(o for o in (onset(st) for _,st in rend) if o is not None)
        mix=sum(x for x,_ in rend)
        lrate=32000;src=[x for x,_ in rend]
        sc,s,e=find_loop(mix,on+3200,min(len(mix),on+MAXS))
        if sc>0.02:   # no clean loop inside 2 s at 32 kHz: retry with a longer window at 24 kHz
            src2=[stem(ident,t,600,REFRESH,24000)[0] for t in tracks];m2=sum(src2)
            on2=on*24000//32000;sc2,s2,e2=find_loop(m2,on2+2400,min(len(m2),on2+MAXS))
            if sc2<sc:sc,s,e,lrate,src,on=sc2,s2,e2,24000,src2,on2
        item['loop']=dict(rate=lrate,seam_score=round(float(sc),5),quality='clean' if sc<0.005 else 'audible-risk' if sc<0.05 else 'poor')
        for t,x in zip(tracks,src):
            fade=lrate//125;b=x[on:e].copy();st_=s-on;en=e-on
            for i in range(fade):b[en-fade+i]=round((b[en-fade+i]*(fade-i)+x[s-fade+i]*i)/fade)
            data,d,n,snr=encode(f'{ident:02x}-t{t}-loop',b,lrate)
            item['stems'].append(dict(track=t,kind='loop',rate=lrate,frames=n,loop_start=st_&~3,loop_end=en&~3,bytes=len(data),codec_snr_db=snr,
                request_to_note_samples_removed=int(on),sha256=hashlib.sha256(data).hexdigest()))
    item['status']='rendered';(work/f'{ident:02x}.json').write_text(json.dumps(item))
    print(f"{ident:02x} tracks={tracks} oneshot_frames={last+1} sustained={item.get('sustained_by_refresh')} loop={item.get('loop')}",flush=True)
done={int(p.stem,16):json.loads(p.read_text()) for p in work.glob('*.json')}
report=[done[i] for i in ALL if i in done]
total=dict(oneshot=sum(s['bytes'] for r in report for s in r['stems'] if s.get('kind')=='oneshot' and 'bytes' in s),
           loop=sum(s['bytes'] for r in report for s in r['stems'] if s.get('kind')=='loop'))
(root/'sfx_extra_manifest.json').write_text(json.dumps(dict(refresh_period=REFRESH,complete=len(report)==len(ALL),bytes=total,effects=report),indent=1)+'\n')
print('rendered',len(report),'of',len(ALL),'bytes',total)
