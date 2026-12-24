"""Verify every disc/ file by Joliet path and SHA-256 in an unpadded CDI."""
from pathlib import Path
import hashlib,struct,sys,json
source=Path(__file__).resolve().parent.parent/'disc'
blob=Path(sys.argv[1]).read_bytes()
pvd=blob.find(b'\x01CD001\x01');assert pvd>=0
stride=next(n for n in (2048,2336,2352) if blob[pvd+n:pvd+n+7]==b'\x02CD001\x01')
root=blob[pvd+156:pvd+190];root_lba=struct.unpack_from('<I',root,2)[0]
needle=root[2:10];at=pvd+190
while True:
    at=blob.find(needle,at);assert at>=0,'root directory not found'
    pos=at-2
    if blob[pos]>=34 and blob[pos+25]&2 and blob[pos+32:pos+34]==b'\x01\x00':break
    at+=1
base=pos-root_lba*stride
svd=pvd+stride
assert blob[svd+88:svd+91] in (b'%/@',b'%/C',b'%/E'),'Joliet required'
def data(lba,size):
    out=bytearray()
    for off in range(0,size,2048):
        begin=base+(lba+off//2048)*stride
        out.extend(blob[begin:begin+min(2048,size-off)])
    assert len(out)==size
    return bytes(out)
files={}
def walk(lba,size,prefix=''):
    contents=data(lba,size);off=0
    while off<len(contents):
        length=contents[off]
        if not length:off=(off//2048+1)*2048;continue
        r=contents[off:off+length];off+=length
        namelen=r[32];raw=r[33:33+namelen]
        if raw in (b'\x00',b'\x01'):continue
        name=raw.decode('utf-16-be').split(';')[0]
        path=prefix+name
        extent=struct.unpack_from('<I',r,2)[0];length=struct.unpack_from('<I',r,10)[0]
        if r[25]&2:walk(extent,length,path+'/')
        else:files[path.lower()]=(extent,length)
r=blob[svd+156:svd+190];walk(struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0])
counts={};total=0
for f in sorted(source.rglob('*')):
    if not f.is_file():continue
    name=f.relative_to(source).as_posix();assert name.lower() in files, name+' missing'
    lba,size=files[name.lower()];original=f.read_bytes();assert size==len(original),name+' size differs'
    assert hashlib.sha256(data(lba,size)).digest()==hashlib.sha256(original).digest(),name+' contents differ'
    group=name.split('/')[0] if '/' in name else '(root)';counts[group]=counts.get(group,0)+1;total+=size
print(json.dumps({'verified_by_path_and_sha256':counts,'bytes':total,'sector_stride':stride},indent=2))
