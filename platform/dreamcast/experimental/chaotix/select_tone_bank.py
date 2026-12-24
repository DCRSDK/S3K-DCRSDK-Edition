"""Choose measured full/compact patches under the unchanged runtime pool bound.

Fit errors describe squared waveform error against the kit source synth, not
against the Sonic software core or physical hardware. All choices keep original
codec bytes. The independent precompression references follow selected loops.
"""
from collections import Counter
import argparse
import hashlib
import json
from pathlib import Path
import struct

def identity(patch):
    return patch[:47]+patch[51:53]

def read_bank(directory,filename):
    raw=(directory/filename).read_bytes()
    assert raw[:8]==b'CHFM31\0\0'
    version,count,waves,record,pool,period=struct.unpack_from('<6I',raw,8)
    assert (version,record,period)==(3,748,256)
    assert len(raw)==32+748*count+12*waves+pool
    report=json.loads((directory/'bank-report.json').read_text())
    independent=(directory/'reference-pcm8.bin').read_bytes()
    assert struct.unpack_from('<I',independent)[0]==waves
    offset=4;references=[]
    for _ in range(waves):
        length,=struct.unpack_from('<H',independent,offset);offset+=2
        references.append(independent[offset:offset+length]);offset+=length
    assert offset==len(independent)
    descriptors=[];wave_data={}
    pool_start=32+748*count+12*waves
    for index in range(waves):
        offset,length,stored,predictor,layout,wave_period=struct.unpack_from('<IHHBBH',raw,32+748*count+12*index)
        assert length==len(references[index]) and wave_period==length//4
        key=references[index]
        descriptors.append(key)
        wave_data[key]=(raw[pool_start+offset:pool_start+offset+stored],predictor,layout,wave_period)
    patches=[]
    for index in range(count):
        patch=raw[32+748*index:32+748*(index+1)]
        keys=[descriptors[i] for i in struct.unpack_from('<4H',patch,56)]
        patches.append(dict(raw=patch,keys=keys,error=report['patches'][index]['relative_error']))
    return patches,wave_data,report,hashlib.sha256(raw).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--full',type=Path,required=True)
    parser.add_argument('--compact',type=Path,required=True)
    parser.add_argument('--mandatory',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    if args.output.exists(): parser.error('Output directory must be new')
    full,fw,fr,fh=read_bank(args.full,'offline-full.bankdata')
    compact,cw,cr,ch=read_bank(args.compact,'chaotix-fm46.bank')
    assert len(full)==len(compact)<=4096
    for a,b in zip(full,compact): assert identity(a['raw'])==identity(b['raw'])
    mandatory,_,_,mh=read_bank(args.mandatory,'chaotix-fm46.bank')
    required={identity(p['raw']) for p in mandatory}
    available={**cw,**fw}
    for key,encoding in cw.items():
        if len(encoding[0])<len(available[key][0]): available[key]=encoding
    cost={key:len(value[0]) for key,value in available.items()}
    refs=Counter(key for patch in compact for key in patch['keys'])
    size=sum(cost[key] for key in refs)
    choices=[False]*len(full)
    changes=[]
    for index,(a,b) in enumerate(zip(full,compact)):
        delta=Counter(a['keys']);delta.subtract(b['keys'])
        changes.append({key:value for key,value in delta.items() if value})
    def increment(index):
        return sum(cost[key]*(bool(refs[key]+change)-bool(refs[key]))
                   for key,change in changes[index].items())
    def select(index):
        nonlocal size
        size+=increment(index)
        for key,change in changes[index].items(): refs[key]+=change
        choices[index]=True
    limit=2*1024*1024
    for index,patch in enumerate(full):
        if identity(patch['raw']) in required: select(index)
    assert size<=limit, 'Required comparison patches exceed runtime pool limit'
    gains=[b['error']-a['error'] for a,b in zip(full,compact)]
    while True:
        best=None
        for index,gain in enumerate(gains):
            if choices[index] or gain<=0: continue
            added=increment(index)
            if size+added>limit: continue
            score=gain/max(1,added)
            if best is None or score>best[0]: best=score,index
        if best is None: break
        select(best[1])
    out=args.output;out.mkdir(parents=True)
    pool=bytearray();waves=bytearray();patches=bytearray();references=bytearray()
    indices={}
    errors=[]
    for index,use_full in enumerate(choices):
        patch=(full if use_full else compact)[index];data=bytearray(patch['raw']);new=[]
        for key in patch['keys']:
            if key not in indices:
                indices[key]=len(indices)
                encoded,predictor,layout,period=available[key]
                waves.extend(struct.pack('<IHHBBH',len(pool),len(key),len(encoded),predictor,layout,period))
                pool.extend(encoded);references.extend(struct.pack('<H',len(key))+key)
            new.append(indices[key])
        struct.pack_into('<4H',data,56,*new);patches.extend(data);errors.append(patch['error'])
    assert len(pool)==size<=limit and len(indices)<=16384
    bank=b'CHFM31\0\0'+struct.pack('<6I',3,len(full),len(indices),748,len(pool),256)+patches+waves+pool
    (out/'sonic-adaptive.bank').write_bytes(bank)
    (out/'reference-pcm8.bin').write_bytes(struct.pack('<I',len(indices))+references)
    report=dict(status='generated-not-hardware-accepted',patches=len(full),full_resolution=sum(choices),
        compact_resolution=len(full)-sum(choices),mandatory_full=len(required),loops=len(indices),
        pool_bytes=len(pool),pool_limit=limit,bank_bytes=len(bank),
        criterion='Greedy reduction of unweighted per-patch normalized squared source-waveform error per incremental resident byte; mandatory audition subset stays full resolution.',
        error_reference='Original kit source synth frozen-waveform targets; not Sonic software-core or hardware equivalence.',
        mean_error_compact=sum(p['error'] for p in compact)/len(full),
        mean_error_full=sum(p['error'] for p in full)/len(full),mean_error_selected=sum(errors)/len(full),
        worst_error_compact=max(p['error'] for p in compact),worst_error_selected=max(errors),
        sha256=hashlib.sha256(bank).hexdigest(),full_source_sha256=fh,
        compact_source_sha256=ch,mandatory_source_sha256=mh,
        choices=[dict(index=i,full=use,error=errors[i],compact_error=compact[i]['error'],full_error=full[i]['error']) for i,use in enumerate(choices)])
    (out/'selection-report.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k!='choices'},indent=2))

if __name__=='__main__': main()
