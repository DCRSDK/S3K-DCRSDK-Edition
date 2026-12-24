"""Compare live stage starts with the reference renderer and count uploads.

These are stage-start samples, not complete playthroughs or Dreamcast timings.
"""
import concurrent.futures
import json
import os
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parent.parent
exe = (root / sys.argv[1]).resolve()
output = root / sys.argv[2]
frames = sys.argv[3] if len(sys.argv)>3 else '600'
stages = 'AIZ HCZ MGZ CNZ FBZ ICZ LBZ MHZ SOZ LRZ SSZ DEZ DDZ Ending ALZ BPZ DPZ CGZ EMZ Gumball Pachinko Slots LRZ3 DEZ3'.split()
jobs = [(z, a) for z in range(24) for a in (range(2) if z < 14 or z >= 22 else range(1))]

def run(job):
    zone, act = job
    env = dict(os.environ, S3K_ZONE=f'{zone:02x}{act:02x}')
    try:
        p = subprocess.run([str(exe), 'level', str(root / 'disc/Sonic3K.md'), frames], env=env,
                           capture_output=True, text=True, timeout=90)
        text = p.stdout
        summary = re.search(r'level run: (\d+) frames, (\d+) cases, (\d+) rendered, (\d+) refused.*?, (\d+) uploads checked, (\d+) mismatches \((.*?)\)', text)
        uploads = re.search(r'plane upload bytes: (\d+); full uploads: (\d+)', text)
        sprites = re.search(r'sprite upload bytes: (\d+)', text)
        probe = re.search(r'atlas probe: .*',text)
        compared = re.search(r'VRAM comparison: (\d+) bytes',text)
        state_hash = re.search(r'game state hash: ([0-9a-f]+)',text)
        coverage = re.search(r'plane coverage: (\d+) / (\d+) texels; (\d+) / (\d+) quads',text)
        result = dict(stage=stages[zone], zone=zone, act=act+1, exit=p.returncode,
                      summary=summary.group(0) if summary else text[-500:],
                      plane_bytes=int(uploads[1]) if uploads else None,
                      full_uploads=int(uploads[2]) if uploads else None,
                      sprite_bytes=int(sprites[1]) if sprites else None)
        result.update(atlas_probe=probe.group(0) if probe else None,
                      vram_compared=int(compared[1]) if compared else None,
                      complete=bool(summary and int(summary[1])==int(frames)))
        if coverage:result['coverage']=list(map(int,coverage.groups()))
        if state_hash:result['state_hash']=state_hash[1]
        if summary:
            result.update(frames=int(summary[1]), native=int(summary[3]), fallback=int(summary[4]), mismatches=int(summary[6]))
        return result
    except subprocess.TimeoutExpired:
        return dict(stage=stages[zone], zone=zone, act=act+1, error='timeout')

with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
    results = list(pool.map(run, jobs))
output.write_text(json.dumps(results, indent=2)+'\n')
for result in results:
    print(result['stage'], result['act'], result.get('summary', result.get('error')), flush=True)
print('Report:', output)
sys.exit(any(r.get('mismatches', 0) for r in results))
