import re,json,argparse
from pathlib import Path
root=Path(__file__).resolve().parent.parent
parser=argparse.ArgumentParser(description='Audit the preserved linear chain against the current dispatcher table.')
parser.add_argument('--output',type=Path,default=root/'hosttest/dispatch-chain-audit-r34.json')
args=parser.parse_args()
src={str(f):f.read_text(encoding='latin1') for f in (root/'src').glob('*.c')}
current=(root/'src/objects_common.c').read_text(encoding='latin1')
# After conversion, the linear chain lives in the preserved R33 reference.
chain=current if 'S3kResult result=s3k_icz_intro_objects_call' in current else (root/'hosttest/r34-backup/objects_common-r33.c').read_text(encoding='latin1')
start=chain.index('S3kResult result=s3k_icz_intro_objects_call')
end=chain.index('*handled=1;\n    switch (code)',start)
seg=chain[start:end]
entries=re.findall(r'result=(s3k_\w+_call)\(m,code,object,(bus,user,)?handled\);\s*\n\s*(if\s*\(\*handled\)|if\s*\(result!=S3K_OK\s*\|\|\s*\*handled\))',seg)
def body_of(n):
    for f,t in src.items():
        m=re.search(r'S3kResult\s+'+n+r'\s*\([^)]*\)\s*\{',t)
        if m:
            i=m.end();d=1
            while d:
                c=t[i];d+=(c=='{')-(c=='}');i+=1
            return f,t[m.end():i-1]
    return None,None
out=[];why={}
purecomp=re.compile(r'^code==[A-Za-z0-9_]+(\|\|code==[A-Za-z0-9_]+)*$')
for n,bu,form in entries:
    f,b=body_of(n); s=re.sub(r'\s+','',b)
    reasons=[]
    if re.findall(r'(s3k_\w+_call)\(',s): reasons.append('delegates')
    occ=[x.start() for x in re.finditer(r'\*handled=0',s)]
    if [o for o in occ if len(s)-o>40]: reasons.append('early-decline')
    for c in re.findall(r'\*handled=([^;]*);',s):
        if c in('0','1'): continue
        if not purecomp.match(c): reasons.append('computed:'+c[:50])
    # handled=1 must come right after arg check / at start
    for x in re.finditer(r'\*handled=1',s):
        pre=s[max(0,x.start()-60):x.start()]
        if not re.search(r'(BAD_ARGUMENT;|^|\{|\)|;)$',pre) or re.search(r'if\([^;]*$',pre):
            reasons.append('cond-claim:'+pre[-50:])
    # a claim guarded by RAM state as well as the code (e.g. a shared Obj_Wait claimed only for one $34 callback)
    # returns before reaching the decline tail, so the handler is not pure for that code
    for x in re.finditer(r'if\(code==[A-Za-z0-9_]+&&[^;{]*\)(\{)?return',s):
        reasons.append('ram-cond-claim:'+s[x.start():x.start()+50])
    # decline tail returns OK
    if occ and not s[occ[-1]:].startswith('*handled=0;returnS3K_OK'): reasons.append('decline-tail:'+s[occ[-1]:occ[-1]+40])
    if not occ and not re.findall(r'\*handled=code',s): reasons.append('no-decline-seen')
    # R39: these shared framework handlers break to a state-dependent decline.
    # Assignment-only classification cannot prove those branches code-only.
    if n in {'s3k_lbz_final2_call','s3k_ddz_zb_call','s3k_fbz_fa_call',
             's3k_fbz_fb_call','s3k_fbz_fc_badnik_call','s3k_fbz_fd_call','s3k_mhz_md_call'}:
        reasons.append('R39: shared framework code can break to decline')
    pure=not reasons
    out.append(dict(n=n,bus=bool(bu),stop='result!=' in form,pure=pure,f=f))
    if not pure: why[n]=reasons
print(len(entries),'entries; pure',sum(e['pure'] for e in out))
for k,v in why.items(): print(k,v[:2])
if 'static const LevelChainEntry level_chain[]' in current:
    table=current.split('static const LevelChainEntry level_chain[]={',1)[1].split('};',1)[0]
    actual=re.findall(r'\{[^,]+,([01]),([01])\},\s*/\* (s3k_\w+_call)[^*]*\*/',table)
    expected=[(str(int(e['pure'])),str(int(e['stop'])),e['n']) for e in out]
    if actual!=expected:
        for a,e in zip(actual,expected):
            if a!=e: print('DIFF',a,e)
        raise SystemExit('Current dispatcher table differs from the audited linear chain')
    print('Current table order, purity flags and error propagation match the audit')
args.output.parent.mkdir(parents=True,exist_ok=True)
args.output.write_text(json.dumps(out,indent=2)+'\n')
