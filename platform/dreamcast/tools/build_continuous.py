"""Build AIZ hardware-loop stems from native SMPS/YM references.
BD uses 24 kHz ADPCM; BE uses 32 kHz PCM16 to avoid sustained codec noise.
"""
from array import array
from pathlib import Path
import subprocess,struct,json,math,hashlib
root=Path(__file__).resolve().parent.parent
out=root/'hosttest/continuous';out.mkdir(exist_ok=True)
source={}
for name,ident,track in [('bd0',0xbd,0),('bd1',0xbd,1),('be0',0xbe,0)]:
 raw=root/'hosttest'/f'{name}-reference.pcm'
 subprocess.run([str(root/'hosttest/render-continuous.exe'),str(root/'disc/Sonic3K.md'),str(raw),f'{ident:x}',str(track),'600'],check=True)
 pcm=out/(name+'-source.pcm')
 if ident==0xbd:
  subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar','32000','-ac','1','-i',str(raw),'-ar','24000','-f','s16le',str(pcm)],check=True)
 else:pcm.write_bytes(raw.read_bytes())
 a=array('h');a.frombytes(pcm.read_bytes());source[name]=a
bounds={}
latency={}
for name in source:
 rows=[list(map(int,line.split())) for line in (root/'hosttest'/f'{name}-reference.pcm.state').read_text().splitlines()]
 latency[name]=next(r[1] for r in rows if r[-1])*(24000 if name.startswith('bd') else 32000)//32000
for names,lo,hi in [(('bd0','bd1'),43200,45600)]:
 args=[str(root/'hosttest/find-continuous-loop.exe'),str(out/(names[0]+'-source.pcm')),str(out/(names[-1]+'-source.pcm')),str(len(names)),str(lo),str(hi)]
 start,end,mse=map(float,subprocess.check_output(args,text=True).split())
 for name in names:bounds[name]=(int(start),int(end),math.sqrt(mse))
# Siren loop boundaries must match the native modulation state, not only waveform amplitude.
rows=[list(map(int,line.split())) for line in (root/'hosttest/be0-reference.pcm.state').read_text().splitlines()]
a=source['be0'];candidates=[]
for left in rows[40:58]:
 for right in rows[left[0]+60:123]:
  if left[2:9]!=right[2:9]:continue
  for offset in range(-128,129,4):
   start=(left[1]+offset)&~3;end=(right[1]+offset)&~3
   if end>65472:continue
   score=sum((a[start+i]-a[end+i])**2 for i in range(-256,256))
   candidates.append((score,start,end))
score,start,end=min(candidates);bounds['be0']=(start,end,math.sqrt(score/512))
records=[];pool=bytearray();report=[]
for name,ident,track in [('bd0',0xbd,0),('bd1',0xbd,1),('be0',0xbe,0)]:
 a=source[name];start,end,rms=bounds[name];rate=24000 if ident==0xbd else 32000
 delay=latency[name]&~3;b=array('h',a[delay:end]);start-=delay;end-=delay
 # Align ADPCM loop points after removing the native request-to-note delay.
 start&=~3;end&=~3;b=b[:end];fade=rate//125
 for i in range(fade):
  j=end-fade+i;b[j]=round((b[j]*(fade-i)+a[delay+start-fade+i]*i)/fade)
 samples=(len(b)+63)&~63;b.extend([0]*(samples-len(b)))
 pcm=out/(name+'.pcm');pcm.write_bytes(b.tobytes());bits=4 if ident==0xbd else 16
 if bits==4:
  adp=out/(name+'.adp');decoded=out/(name+'-decoded.pcm')
  subprocess.run([str(root/'hosttest/encode-continuous.exe'),str(pcm),str(adp),str(decoded)],check=True)
  d=array('h');d.frombytes(decoded.read_bytes());data=adp.read_bytes()
 else:d=b;data=b.tobytes()
 sig=sum(x*x for x in b[:end]);err=sum((x-y)**2 for x,y in zip(b[:end],d[:end]))
 offset=128+len(pool);pool.extend(data)
 records.append((ident,track,samples,rate,start,end,offset,len(data),bits,0 if ident==0xbd else 16))
 report.append(dict(id=ident,track=track,rate=rate,bits=bits,frames=samples,loop_start=start,loop_end=end,seam_delta=abs(d[end-1]-d[start]),seam_error_vs_native_step=abs(d[end-1]-d[start-1]),codec_snr_db=10*math.log10(sig/err) if err else None,match_rms=rms,request_to_note_samples_removed=delay,crossfade_samples=fade,sha256=hashlib.sha256(data).hexdigest()))
 repeat=array('h',d[:end]);repeat.extend(d[start:end]*6)
 (out/(name+'-looped.pcm')).write_bytes(repeat.tobytes())
header=bytearray(128);header[:8]=b'SFXLOOP1'
for i,r in enumerate(records):struct.pack_into('<10I',header,8+40*i,*r)
path=root/'disc/sfx/aizloops.s3l';path.write_bytes(header+pool)
(root/'hosttest/continuous-assets.json').write_text(json.dumps(dict(bytes=len(header+pool),stems=report),indent=2)+'\n')
print(json.dumps(report,indent=2))
