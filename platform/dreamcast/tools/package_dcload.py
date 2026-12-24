"""Package the dcload build (make DCLOAD=1) and the complete current disc tree for /pc."""
from pathlib import Path
import argparse,hashlib,json,zipfile
parser=argparse.ArgumentParser()
parser.add_argument('elf',type=Path)
parser.add_argument('zip',type=Path)
a=parser.parse_args()
root=Path(__file__).resolve().parent.parent
files={a.elf.name:a.elf}
for f in sorted((root/'disc').rglob('*')):
    if f.is_file():files[f.relative_to(root/'disc').as_posix()]=f
assert 'Sonic3K.md' in files and 'music/2f-00.s3p' in files   # (the effects are played live: no recordings of them)
manifest={n:hashlib.sha256(f.read_bytes()).hexdigest() for n,f in files.items()}
readme=f"""S3K-C complete dcload /pc package - {a.elf.name}

Extract the entire ZIP and expose that folder itself as /pc/ using your
existing dc-tool setup. Upload {a.elf.name}, and leave the host file
server attached (do not use dc-tool -n). No launcher is included.

The ROM belongs at /pc/Sonic3K.md, with music/ and jam/ beside it. VMU
icons are embedded in the ELF. The package has the ROM in it: do not pass it on.

You need a broadband adapter: a serial cable is too slow for the songs. Use
dcload-ip and dc-tool-ip of version 2 or later, both of the same version.

For dc-tool-ip versions supporting -m, run from the extracted folder:
 dc-tool-ip -f -t DREAMCAST_IP -m "$PWD" -x {a.elf.name}

DreamSDK's Windows dc-tool-ip lacks -m and exposes the current drive root.
If needed, use subst to map the extracted folder to an unused drive letter,
then switch to that drive's root before running your dc-tool command.
Remove that temporary mapping after dc-tool exits.

The game looks for its songs in /pc first, then /cd and /sd. No CDI is needed.
A+B+X+Y+Start returns to dcload; Y alone toggles the HUD, hidden initially.
Your Dreamcast must already be running a compatible dcload loader.
Host music streaming performance depends on connection speed and latency.
"""
with zipfile.ZipFile(a.zip,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for name,f in files.items():z.write(f,name)
    z.writestr('README.txt',readme)
    z.writestr('SHA256SUMS.txt',''.join(f'{v}  {n}\n' for n,v in sorted(manifest.items())))
with zipfile.ZipFile(a.zip) as z:
    assert z.testzip() is None
    for n,h in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==h,n
report={'zip':str(a.zip.resolve()),'bytes':a.zip.stat().st_size,'sha256':hashlib.sha256(a.zip.read_bytes()).hexdigest(),'elf':a.elf.name,'elf_sha256':manifest[a.elf.name],'asset_counts':{folder:sum(n.startswith(folder+'/') for n in files) for folder in ['music','jam']},'verified_entries':len(files)+2}
(a.zip.with_suffix('.json')).write_text(json.dumps(report,indent=2))
print(json.dumps(report,indent=2))
