"""Check that cross-file optimisation preserves the live sound-driver output.

Uses the actual translated SMPS, YM2612 and PSG routines. The host comparison
does not establish SH-4 floating-point or physical AICA playback equivalence.
"""
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile

root = pathlib.Path(__file__).resolve().parent.parent
compiler = sys.argv[1] if len(sys.argv)>1 else 'gcc'
sources = ['host_audio','audio_mix','ym2612','psg','smps','core','kosinski']
events = [f'sfx:{ident:x}@{1+24*index}' for index,ident in enumerate(
    i for i in range(0x33,0xe0) if i!=0xdc)]
hashes = []
with tempfile.TemporaryDirectory(prefix='lto-audio-',dir=root/'hosttest') as temporary:
    for lto in (False,True):
        exe = pathlib.Path(temporary)/('lto.exe' if lto else 'base.exe')
        pcm = exe.with_suffix('.pcm')
        flags = ['-flto=4'] if lto else []
        subprocess.run([compiler,'-O2','-std=gnu11','-I../../include',*flags,
                        '-o',str(exe),'tools/render_music.c',
                        *[f'src/{source}.c' for source in sources],'-lm'],cwd=root,check=True)
        subprocess.run([str(exe),'disc/Sonic3K.md',str(pcm),'4200','-',*events],
                       cwd=root,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        hashes.append(hashlib.sha256(pcm.read_bytes()).hexdigest())
assert hashes[0]==hashes[1],hashes
result=dict(events=len(events),frames=4200,base_sha256=hashes[0],lto_sha256=hashes[1])
(root/'hosttest/audio-lto.json').write_text(json.dumps(result,indent=2)+'\n')
print(f'{len(events)} SFX requests: base/LTO host PCM identical, SHA256 {hashes[0]}')
