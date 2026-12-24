"""Build resident AICA effect stems; preserve per-track interruption and timing."""
import concurrent.futures, hashlib, json, pathlib, struct, subprocess, sys, tempfile
from audit_stage_sfx import audit
root=pathlib.Path(__file__).resolve().parent.parent
encoder=pathlib.Path(sys.argv[1]).resolve()
BUDGET=1800000
spin_info={}
def render(ident,work,track=None,rate=32000,variant=None):
    name=f'{ident:02x}-{track}-{rate}-{variant}'
    wav=work/(name+'.wav');adpcm=work/(name+'.adp')
    args=[str(root/'build_sfx.exe'),str(root/'disc/Sonic3K.md'),str(wav),f'{ident:x}']
    if track is not None or rate!=32000 or variant is not None:args.append(str(track if track is not None else -1))
    if rate!=32000 or variant is not None:args.append(str(rate))
    if variant is not None:args.append(str(variant))
    p=subprocess.run(args,capture_output=True,text=True)
    meta=[int(x) for x in p.stdout.splitlines()[-1].split()] if p.stdout.strip() else [ident,0,0,128]
    if p.returncode==3:
        if 'long ' in p.stderr:
            length=int(p.stderr.split('samples')[0].split()[-1])
            fitted=(rate*65472//length//100)*100
            if 8000<=fitted<rate:return render(ident,work,track,fitted,variant)
        return meta,b'',rate
    if p.returncode:raise RuntimeError((ident,p.stderr))
    if variant is not None:
        info=[line.split() for line in p.stdout.splitlines() if line.startswith('SPIN ')]
        assert len(info)==1
        spin_info[variant]=tuple(map(int,info[0][1:]))
    subprocess.run([str(encoder),'-n','-t',str(wav),str(adpcm)],check=True,stdout=subprocess.DEVNULL)
    return meta,adpcm.read_bytes(),rate
def effect(job):
    ident,work=job;meta,data,rate=render(ident,work)
    mask=meta[2]
    if data:return ident,mask,[(meta,data,rate)]
    if mask and mask&(mask-1) and ident<0xbc and ident!=0xab:
        stems=[render(ident,work,t) for t in range(7) if mask&(1<<t)]
        if all(data for meta,data,rate in stems):return ident,mask,stems
    return ident,mask,[]
with tempfile.TemporaryDirectory(prefix='sfx-build-',dir=root/'hosttest') as temp:
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as executor:
        results=list(executor.map(effect,[(i,pathlib.Path(temp)) for i in range(0x33,0xe0) if i!=0xdc]))
    for variant in range(17):
        meta,data,rate=render(0xab,pathlib.Path(temp),variant=variant)
        assert data and spin_info[variant][1]==min(16,variant+1),spin_info
        results.append((variant,meta[2],[(meta,data,rate)]))
assert len(set(x[2] for x in spin_info.values()))==1
spin_reset=spin_info[0][2];assert spin_reset>0
spin_rise=spin_info[0][3]
assert all(spin_info[i][3]==spin_rise for i in range(16))

# Startup bank keeps menu/player sounds before a stage is selected. Stage banks
# use the audited object/event requirements below; no unrelated filler is added.
COMMON=set([0x33,0x34,0x35,0x36,0x37,0x39,0x3b,0x3c,0x3d,0x3e,0x3f,
            0x41,0x42,0x43,0x44,0x45,0x4a,0x59,0x5b,0x62,0x63,0x68,0x6e,0x7b,0xb7,0x9f,
            0x4d,0x52,0x83,0xa9,0xaa,0xab,0xac,0xaf,0xb0,0xb1,0xb6,0xb8,0xb9,0xba,0xbb,0xc8])
COMMON.update(range(17)) # Reserved internal rows hold actual SMPS spindash revs.

def bank(name,required,fill):
    rows=[(0,)*8 for _ in range(256*7)];pool=bytearray();report=[];dedup={}
    ordered=sorted(results,key=lambda x:(0 if x[0] in COMMON else 1 if x[0] in required else 2,x[0]))
    for ident,mask,stems in ordered:
        new={hashlib.sha256(data).digest():data for meta,data,rate in stems if hashlib.sha256(data).digest() not in dedup}
        cost=sum((len(data)+31)&~31 for data in new.values())
        reason='dynamic/multitrack/long/unresolved'
        if not fill and ident not in required:stems=[];reason='not used by this stage'
        if len(pool)+cost>BUDGET:
            if ident in required and stems:raise RuntimeError(f'{name}: required sound {ident:02x} exceeds budget')
            stems=[];reason='resident memory budget'
        rows[ident*7]=(0,0,mask,128,0,0,32000,4)
        for meta,data,rate in stems:
            _,frames,track_mask,pan=meta;track=track_mask.bit_length()-1
            key=hashlib.sha256(data).digest()
            if key not in dedup:
                dedup[key]=len(pool);pool.extend(data);pool.extend(bytes((-len(pool))%32))
            rows[ident*7+track]=(1,frames,track_mask,pan,dedup[key],len(data),rate,4)
        report.append(dict(id=ident,hardware=bool(stems),tracks=len(stems),mask=mask,reason='' if stems else reason,
                           rates=sorted(set(rate for meta,data,rate in stems))))
    for item in report:
        if item['id'] < 17:
            item.update(internal_for=0xab, variant=item['id'])
        if item['id'] == 0xab:
            item.update(hardware=True, tracks=1, variants=17, reason='', rates=[32000])
    for ident in (0xb0,0xb8):
        assert any(x['id']==ident and x['hardware'] for x in report), f'{name}: mandatory end-of-act sound {ident:02x} is missing'
    out=root/'disc/sfx';out.mkdir(exist_ok=True)
    header=bytearray(2048);header[:8]=b'SFXB2\0\0\0'
    struct.pack_into('<4I',header,8,256*7,32,len(pool),32000)
    index=0 if name=='oneshots' else int(name[4:],16)+1
    struct.pack_into('<I',header,24,index) # Unique header for packaged-byte checks.
    struct.pack_into('<II',header,28,17,spin_reset)
    struct.pack_into('<I',header,36,spin_rise)
    target=out/(name+'.s3f');staged=target.with_suffix('.tmp')
    with staged.open('wb') as f:
        f.write(header)
        for row in rows:f.write(struct.pack('<8I',*row))
        f.write(pool)
        # Distinct residue from music (0..511) and from every other SFX bank.
        f.write(bytes((512+index-f.tell())%4096))
    staged.replace(target)
    print(f'{name}: {sum(x["hardware"] for x in report if x["id"]>=0x33)} effects, {len(pool):,} AICA bytes')
    return dict(name=name,pool_bytes=len(pool),priority_ids=sorted(required),effects=sorted(report,key=lambda x:x['id']))

usage=audit()
banks=[bank('oneshots',COMMON,False)]
for stage in usage['stages']:
    # Only shared interface sounds and internal rev variants are unconditional.
    # All other effects must have stage/character/object provenance in the audit.
    required=set(range(17))|{0x33,0x34,0x5b,0x63,0x68,0x7b,0xaf,0xb0,0xb7,0xb8}|{int(ident,16) for ident in stage['sounds']}
    banks.append(bank(f'zone{stage["zone"]:02x}',required,False))
(root/'sfx_manifest.json').write_text(json.dumps(dict(budget=BUDGET,banks=banks),indent=2)+'\n')
