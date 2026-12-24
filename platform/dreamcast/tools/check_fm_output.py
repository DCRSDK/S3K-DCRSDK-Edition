"""Compare exact FM lookup against the original formula using the live driver."""
import hashlib,json,pathlib,subprocess,sys,tempfile
root=pathlib.Path(__file__).resolve().parent.parent
cc=sys.argv[1] if len(sys.argv)>1 else 'gcc'
sources=['host_audio','audio_mix','ym2612','psg','smps','core','kosinski']
events=[f'sfx:{i:x}@{1+24*n}' for n,i in enumerate(i for i in range(0x33,0xe0) if i!=0xdc)]
for ident,start in [(0xbd,4200),(0xbe,5100)]:
 events += [f'sfx:{ident:x}@{frame}' for frame in range(start,start+600,16)]
 events += [f'sfx:33@{start+181}',f'sfx:b9@{start+277}']
hashes=[]
with tempfile.TemporaryDirectory(prefix='fm-output-',dir=root/'hosttest') as temp:
 for reference in (True,False):
  exe=pathlib.Path(temp)/('reference.exe' if reference else 'lookup.exe');pcm=exe.with_suffix('.pcm')
  flags=['-DS3K_YM_OUTPUT_REFERENCE'] if reference else []
  subprocess.run([cc,'-O2','-flto=4','-std=gnu11','-I../../include',*flags,'-o',str(exe),'tools/render_music.c',*[f'src/{s}.c' for s in sources],'-lm'],cwd=root,check=True)
  subprocess.run([str(exe),'disc/Sonic3K.md',str(pcm),'6300','-',*events],cwd=root,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
  hashes.append(hashlib.file_digest(pcm.open('rb'),'sha256').hexdigest())
assert hashes[0]==hashes[1],hashes
result=dict(frames=6300,events=len(events),reference_sha256=hashes[0],lookup_sha256=hashes[1])
(root/'hosttest/audio-fm-output.json').write_text(json.dumps(result,indent=2)+'\n');print(result)
