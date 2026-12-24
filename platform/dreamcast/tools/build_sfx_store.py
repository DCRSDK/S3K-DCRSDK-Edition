"""Pack the SFX store (disc/sfx/store.s3s) from the existing stage banks and the
continuous-range loop templates. The .s3f banks remain the source of truth and are
not modified; this only re-indexes their stems.

Layout decided 2026-10-22:
  AICA resident  : stems present in every zone bank, plus every stem of B1/73/5D,
                   plus the loop templates of CC/D3/DA/D0.
  AICA stage area: the bank's continuous loops first (R36), then its stems
                   (priority ids first); filled from main RAM on a zone change.
  Main RAM       : every non-resident stem (bonus/special-stage sets included).
  BD/BE keep R33's aizloops.s3l assets and are excluded here.

File (little endian):
  0   'SFXS1\\0\\0\\0'
  8   u32 stems, u32 resident_stems, u32 resident_bytes, u32 pool_bytes
  24  u32 banks(26), u32 stem_table_off, u32 bank_table_off, u32 cont_table_off
  40  u32 pool_off (32-aligned); resident stems occupy pool[0, resident_bytes)
  stem table : stems x {u32 offset(in pool), u32 bytes, u32 rate, u32 loop_start,
               u32 loop_end, u32 reserved, u8 bits, u8 looped, u8 ref_volume, u8 track} (28 bytes)
  bank table : banks x {u32 variants, u32 duration, u32 rise, u32 nload,
                        1792 x {u16 stem(0xffff none), u16 frames, u8 flags, u8 mask, u8 pan, u8 pad},
                        u16 load_order[nload]  (padded to 4)}
  cont table : 37 ids (bc..e0) x 7 tracks x {u16 stem, u8 ref_volume, u8 fm_algorithm}
               then u64 per bank: continuous-id preload bitmask (bit id-0xbc)
"""
import hashlib,json,pathlib,struct,collections
root=pathlib.Path(__file__).resolve().parent.parent
sfx=root/'disc/sfx';NAMES=['oneshots']+[f'zone{i:02x}' for i in range(25)]
GLOBAL_IDS={0xb1,0x73,0x5d};GLOBAL_LOOPS={0xcc,0xd3,0xda,0xd0}
AIZ_FROM_STORE=True   # TONGARA-EXTRAS: BD/BE's loops from the effect store, like the rest (S3K_CONT_AIZ_FROM_STORE); False: R33's aizloops.s3l
R33=set() if AIZ_FROM_STORE else {0xbd,0xbe}
man={b['name']:b for b in json.load(open(root/'sfx_manifest.json'))['banks']}
extra=json.load(open(root/'sfx_extra_manifest.json'))
stems=[];key={}
def stem(data,rate,bits=4,looped=0,ls=0,le=0,ref=0,track=0):
    k=(hashlib.sha256(data).digest(),rate,bits,looped,ls,le)
    if k not in key:key[k]=len(stems);stems.append(dict(data=data,rate=rate,bits=bits,looped=looped,ls=ls,le=le,ref=ref,track=track))
    return key[k]
banks=[]
for n in NAMES:
    d=(sfx/f'{n}.s3f').read_bytes();assert d[:8]==b'SFXB2\0\0\0'
    size,=struct.unpack_from('<I',d,16);var,dur,rise=struct.unpack_from('<3I',d,28)
    raw=d[2048:2048+1792*32];pool=d[2048+1792*32:2048+1792*32+size];rows=[]
    for i in range(1792):
        fl,fr,mk,pn,off,nb,rt,bt=struct.unpack_from('<8I',raw,i*32)
        s=stem(pool[off:off+nb],rt) if fl==1 else 0xffff
        assert fr<65535 and mk<128 and pn<256
        rows.append((s,fr,fl,mk,pn))
    banks.append(dict(name=n,var=var,dur=dur,rise=rise,rows=rows))
# continuous loops (loop templates only; BD/BE stay on R33 assets)
cont={};alg={}
for e in extra['effects']:
    if e['id'] in R33:continue
    for s in e['stems']:
        if s['kind']!='loop':continue
        data=(root/'disc/sfx_extra'/f"{e['id']:02x}-t{s['track']}-loop.adp").read_bytes()
        assert hashlib.sha256(data).hexdigest()==s['sha256']
        if s['voice']&128 and s['track']!=6:continue   # PSG loops only on track 6 (PSG3 + noise)
        cont[(e['id'],s['track'])]=stem(data,s['rate'],4,1,s['loop_start'],s['loop_end'],s['ref_volume'],s['track'])
        alg[(e['id'],s['track'])]=s['algorithm']
zone_sets=[set(r[0] for r in b['rows'] if r[0]!=0xffff) for b in banks if b['name']!='oneshots']
resident=set.intersection(*zone_sets)
for b in banks:
    for i,r in enumerate(b['rows']):
        if r[0]!=0xffff and i//7 in GLOBAL_IDS:resident.add(r[0])
for (i,t),s in cont.items():
    if i in GLOBAL_LOOPS:resident.add(s)
# order: resident first
order=sorted(range(len(stems)),key=lambda s:(s not in resident,s));remap={o:n for n,o in enumerate(order)}
stems=[stems[o] for o in order]
for b in banks:b['rows']=[(remap[r[0]] if r[0]!=0xffff else 0xffff,)+r[1:] for r in b['rows']]
cont={k:remap[v] for k,v in cont.items()}
nres=len(resident)
pool=bytearray();res_bytes=0
for n,s in enumerate(stems):
    s['off']=len(pool);pool+=s['data'];pool+=bytes((-len(pool))%32)
    if n==nres-1:res_bytes=len(pool)
# per-bank load order: priority ids first, then remaining rows, then the bank's continuous loops
need={n:[e['id'] for e in man[n]['effects'] if e['reason'].startswith('dyn')] for n in NAMES}
for b in banks:
    pri=set(man[b['name']]['priority_ids']);seen=set();lo=[]
    # R36: continuous loops first. A missing loop keeps synthesis running for as long
    # as its object refreshes it; a missing one-shot costs one short play.
    for i in need[b['name']]:
        for t in range(7):
            s=cont.get((i,t))
            if s is not None and s>=nres and s not in seen:seen.add(s);lo.append(s)
    for i in sorted(range(1792),key=lambda i:(i//7 not in pri,i)):
        s=b['rows'][i][0]
        if s!=0xffff and s>=nres and s not in seen:seen.add(s);lo.append(s)
    b['load']=lo
    b['cmask']=sum(1<<(i-0xbc) for i in need[b['name']] if i not in R33)
# serialise
H=64;st_off=H;st=bytearray()
for s in stems:st+=struct.pack('<6I4B',s['off'],len(s['data']),s['rate'],s['ls'],s['le'],0,s['bits'],s['looped'],s['ref'],s['track'])
bt=bytearray()
for b in banks:
    bt+=struct.pack('<4I',b['var'],b['dur'],b['rise'],len(b['load']))
    for r in b['rows']:bt+=struct.pack('<HHBBBB',r[0],r[1],r[2],r[3],r[4],0)
    bt+=struct.pack(f'<{len(b["load"])}H',*b['load']);bt+=bytes((-len(bt))%4)
ct=bytearray()
for i in range(0xbc,0xe1):
    for t in range(7):
        s=cont.get((i,t),0xffff);ct+=struct.pack('<HBB',s,stems[s]['ref'] if s!=0xffff else 0,alg.get((i,t),0))
for b in banks:ct+=struct.pack('<Q',b['cmask'])
bk_off=st_off+len(st);ct_off=bk_off+len(bt);pool_off=(ct_off+len(ct)+31)&~31
hdr=bytearray(H);hdr[:8]=b'SFXS1\0\0\0'
struct.pack_into('<9I',hdr,8,len(stems),nres,res_bytes,len(pool),len(banks),st_off,bk_off,ct_off,pool_off)
out=hdr+st+bt+ct;out+=bytes(pool_off-len(out));out+=pool
(sfx/'store.s3s').write_bytes(out)
rep=dict(stems=len(stems),resident_stems=nres,resident_bytes=res_bytes,ram_bytes=len(pool)-res_bytes,file_bytes=len(out),
  banks={b['name']:dict(stage_stems=len(b['load']),stage_bytes=sum((len(stems[s]['data'])+31)&~31 for s in b['load'])) for b in banks},
  continuous={f'{i:02x}':[t for t in range(7) if (i,t) in cont] for i in sorted({k[0] for k in cont})})
(root/'sfx_store_manifest.json').write_text(json.dumps(rep,indent=1)+'\n')
print(json.dumps({k:v for k,v in rep.items() if k!='banks' and k!='continuous'}))
for n,v in rep['banks'].items():print(n,v)
