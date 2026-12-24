"""Verify the standalone audition's complete bank and ROM payloads in its CDI."""
import hashlib
from pathlib import Path
root=Path(__file__).resolve().parent
disc=(root/'sonic-aica-audition-r2.cdi').read_bytes()
for path in (root/'disc/sonic-fm.bank',root/'disc/Sonic3K.md'):
    data=path.read_bytes()
    at=disc.find(data[:256])
    assert at>=0, f'{path.name}: payload missing'
    matched=False
    for stride in (2048,2336,2352):
        digest=hashlib.sha256()
        for offset in range(0,len(data),2048):
            start=at+offset//2048*stride
            digest.update(disc[start:start+min(2048,len(data)-offset)])
        if digest.digest()==hashlib.sha256(data).digest(): matched=True
    assert matched,f'{path.name}: packaged bytes differ'
    print(f'{path.name}: all {len(data):,} packaged bytes verified')
