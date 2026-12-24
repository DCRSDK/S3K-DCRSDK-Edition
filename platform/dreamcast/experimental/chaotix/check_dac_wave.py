"""Run the parallel native-reference capture and enforce its waveform bound."""
from pathlib import Path
import array, math, subprocess, sys
subprocess.run([str(Path('build/dac-wave-compare.exe').resolve()),sys.argv[1]],check=True)
def pcm(name):
    data=array.array('h',Path(name).read_bytes())
    if sys.byteorder!='little':data.byteswap()
    return data
actual=pcm('build/dac-audition.pcm');reference=pcm('build/dac-reference.pcm')
assert len(actual)==len(reference)==640000*2
error=[a-b for a,b in zip(actual,reference)]
maximum=max(map(abs,error));assert maximum<=1,maximum
relative=math.sqrt(sum(v*v for v in error)/sum(v*v for v in reference))
print(f'DAC waveform: 640,000 stereo frames, max PCM error {maximum}, relative RMS {relative:.8%}')
