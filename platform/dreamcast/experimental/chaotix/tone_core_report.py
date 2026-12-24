"""Spectral-envelope comparison; removes DC and does not assume phase identity."""
import json
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parent
rows=[]
for project in sorted(root.glob('tone-ring-*-project.pcm')):
    stem=project.name[:-len('-project.pcm')]
    def spectrum(kind):
        a=np.frombuffer((root/f'{stem}-{kind}.pcm').read_bytes(),dtype='<i2').astype(float)
        a=a[4410:17640];a-=a.mean()
        # Bands of 30 Hz avoid conflating tiny tuning/phase offsets with tone.
        p=np.abs(np.fft.rfft(a*np.hanning(len(a))))**2
        freq=np.fft.rfftfreq(len(a),1/44100)
        peak=float(freq[1+np.argmax(p[1:])])
        band=np.bincount((freq/30).astype(int),weights=p)
        return band/(band.sum()+1e-30),float(np.sqrt(np.mean(a*a))),peak
    reference,rms,peak=spectrum('project');row={'zone':stem,'project_rms':rms,'project_peak_hz':peak}
    for kind in ('kit44100','kit53267'):
        p,r,peak=spectrum(kind)
        row[kind]={'spectral_overlap':float(np.minimum(reference,p).sum()),'rms_ratio':r/rms,'peak_hz':peak}
    rows.append(row)
assert rows, 'Generate tone-ring PCM comparisons first'
text=json.dumps(rows,indent=2)+'\n';(root/'tone-core-report.json').write_text(text);print(text)
