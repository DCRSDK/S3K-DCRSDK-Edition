"""Merge measured Sonic zones for a bounded full-resolution comparison bank."""
from pathlib import Path
import struct
root=Path(__file__).resolve().parent
records={}
for name in ('tone-aiz-inventory.bin','tone-data-inventory.bin',
             'ring-inventory.bin','tone-jump-inventory.bin'):
    data=(root/name).read_bytes()
    count,=struct.unpack_from('<I',data)
    assert len(data)==4+80*count
    for offset in range(4,len(data),80):
        record=data[offset:offset+80]
        key=record[:47]+record[48:56]
        records.setdefault(key,record)
target=root/'tone-subset-inventory.bin'
target.write_bytes(struct.pack('<I',len(records))+b''.join(records.values()))
print(f'{len(records)} measured zones -> {target}')
