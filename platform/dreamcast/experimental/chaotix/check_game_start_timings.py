"""Run real boot/SMPS transitions with varied Start timing (host, not AICA hardware)."""
from pathlib import Path
import argparse,os,subprocess
root=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--bank',type=Path,required=True)
p.add_argument('--first',type=int,default=360)
p.add_argument('--last',type=int,default=1500)
p.add_argument('--step',type=int,default=1)
a=p.parse_args()
assert a.step>0 and a.last>=a.first>=0
env=dict(os.environ,S3K_AUDIO_ONLY='1',S3K_SAMPLE_BANK=str(a.bank.resolve(strict=True)))
env.pop('S3K_SAMPLE_INVENTORY',None)
env.pop('S3K_SELECT',None)
exe=root/'hosttest/samplegame.exe'
count=0
for frame in range(a.first,a.last+1,a.step):
 result=subprocess.run([str(exe),'boot','../disc/Sonic3K.md',str(frame+300)],cwd=root/'hosttest',env=dict(env,S3K_START=str(frame)),capture_output=True,text=True)
 if result.returncode:
  print(f'FAILED Start frame {frame}:\n{result.stderr}',flush=True)
  raise SystemExit(1)
 count+=1
 if count%100==0:print(f'Passed {count} Start schedules, latest frame {frame}',flush=True)
print(f'{count} Start schedules passed; per-sample native SMPS/DAC, real game boot, checked sampled controller')
