"""Verify raw boot bytes match every initialized ELF load segment, excluding BSS."""
import struct
import sys
from pathlib import Path
elf=Path(sys.argv[1]).read_bytes()
binary=Path(sys.argv[2]).read_bytes()
assert elf[:6]==b"\x7fELF\x01\x01", "expected little-endian ELF32"
entry,phoff=struct.unpack_from("<II",elf,24)
phsize,phnum=struct.unpack_from("<HH",elf,42)
segments=[]
for i in range(phnum):
    kind,off,addr,physical,filesz,memsz,flags,align=struct.unpack_from("<8I",elf,phoff+i*phsize)
    if kind==1: segments.append((off,addr,filesz,memsz))
base=min(s[1] for s in segments)
assert entry==base==0x8c010000, "raw boot must start at the Dreamcast entry point"
for off,addr,filesz,memsz in segments:
    assert binary[addr-base:addr-base+filesz]==elf[off:off+filesz], "initialized segment differs"
end=max(addr+filesz for off,addr,filesz,memsz in segments)
assert len(binary)==end-base, "binary must end after initialized data"
expanded=max(addr+memsz for off,addr,filesz,memsz in segments)-base
print(f"boot verified: {len(binary):,} initialized bytes; {expanded-len(binary):,} BSS bytes omitted")
