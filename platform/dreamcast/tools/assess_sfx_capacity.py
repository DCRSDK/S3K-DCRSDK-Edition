"""Capacity assessment: current stage banks (disc/sfx) + continuous-range extras (disc/sfx_extra).
Usage: python tools/assess_sfx_capacity.py [--loop-only]
--loop-only counts only the attack+loop templates for extras (R33 style: one asset serves
single and refreshed requests, stopped by the driver's track flags)."""
import json,glob,struct,hashlib,collections,os,sys,pathlib
D=pathlib.Path(__file__).resolve().parent.parent;BUDGET=1800000
kinds=('loop',) if '--loop-only' in sys.argv else ('oneshot','loop')
m=json.load(open(D/'sfx_manifest.json'));x=json.load(open(D/'sfx_extra_manifest.json'))
uniq={};per={}
for f in sorted(glob.glob(str(D/'disc/sfx/*.s3f'))):
    d=open(f,'rb').read();raw=d[2048:2048+256*7*32];pool=d[2048+256*7*32:];s=set()
    for i in range(256*7):
        fl,fr,mk,pn,off,nb,rt,bt=struct.unpack_from('<8I',raw,i*32)
        if fl==1:h=hashlib.md5(pool[off:off+nb]).hexdigest();uniq[h]=nb;s.add(h)
    per[os.path.basename(f)[:-4]]=s
zones=[k for k in per if k.startswith('zone')]
common=set.intersection(*[per[k] for k in zones]);G=sum(uniq[h] for h in common)
ex={};exid=collections.defaultdict(set)
for e in x['effects']:
    for s in e['stems']:
        if 'sha256' in s and s['kind'] in kinds:ex[s['sha256']]=s['bytes'];exid[e['id']].add(s['sha256'])
need={b['name']:sorted(e['id'] for e in b['effects'] if e['reason'].startswith('dyn')) for b in m['banks']}
print('mode:',' + '.join(kinds))
print('existing unique stems %d = %d B; global (in every zone bank) %d B'%(len(uniq),sum(uniq.values()),G))
print('extra unique stems %d = %d B'%(len(ex),sum(ex.values())))
tot=sum(uniq.values())+sum(ex.values());print('main-RAM store, all stems: %d B = %.2f MiB'%(tot,tot/1048576))
over=0;worst=0
print('%-9s %9s %-34s %8s %9s %9s'%('bank','current','unresolved ids','extra','total','vs 1.8MB'))
for b in m['banks']:
    n=b['name'];hs=set().union(*[exid[i] for i in need[n]]) if need[n] else set()
    cur=sum(uniq[h] for h in per[n]);eb=sum(ex[h] for h in hs);t=cur+eb;worst=max(worst,t);over+=t>BUDGET
    print('%-9s %9d %-34s %8d %9d %9s'%(n,cur,','.join('%02x'%i for i in need[n]),eb,t,'OK' if t<=BUDGET else '+%d'%(t-BUDGET)))
print('banks over budget: %d of %d; worst %d B'%(over,len(m['banks']),worst))
