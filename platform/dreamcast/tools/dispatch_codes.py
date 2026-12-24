"""TONGARA-EXTRAS: every even 24-bit constant in the game's sources (the object codes are among them), sorted, one a line."""
import re,pathlib,sys
root=pathlib.Path(__file__).resolve().parent.parent
macros={};texts=[]
for p in sorted(list((root/'include').glob('*.h'))+list((root/'src').glob('*.c'))+list((root/'src').glob('*.h'))):
    t=p.read_text(errors='ignore');texts.append(t)
s=set()
for t in texts:
    for m in re.finditer(r'\b0x([0-9a-fA-F]{3,8})u?\b',t):
        v=int(m.group(1),16)
        if v%2==0 and 0x200<=v<0x400000:s.add(v)
print('\n'.join('%x'%v for v in sorted(s)));print(len(s),'codes',file=sys.stderr)
