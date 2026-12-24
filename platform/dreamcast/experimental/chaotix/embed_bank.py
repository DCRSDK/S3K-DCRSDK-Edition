"""Embed the bounded audition bank so startup does not depend on ISO lookup."""
from pathlib import Path
import sys
data=Path(sys.argv[1]).read_bytes()
assert 32<=len(data)<=6*1024*1024
target=Path(sys.argv[2] if len(sys.argv)>2 else 'build/sonic_bank_data.c');target.parent.mkdir(exist_ok=True)
with target.open('w') as f:
    f.write('const unsigned char sonic_bank_data[] __attribute__((aligned(32))) = {\n')
    for i in range(0,len(data),32):f.write(','.join(str(x) for x in data[i:i+32])+',\n')
    f.write('};\nconst unsigned sonic_bank_bytes=sizeof sonic_bank_data;\n')
