"""Check channel recordings against full-driver stereo before lossy encoding.

Requires the host build_sfx.exe and the local ROM. Keeps source-channel rests
and pan in the summed reference rather than comparing only peak amplitudes.
"""
import array, math, pathlib, subprocess, tempfile, wave
root=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix='stem-check-',dir=root/'hosttest') as temp:
    work=pathlib.Path(temp)
    for ident,tracks in [(0x3d,[2,6]),(0x59,[0,1,2,6]),(0x83,[1,2,6]),(0xb0,[0,1,2])]:
        args=[str(root/'build_sfx.exe'),str(root/'disc/Sonic3K.md')]
        raw=work/'full.pcm'
        subprocess.run(args+[str(raw),f'{ident:x}','7'],check=True,stdout=subprocess.DEVNULL)
        reference=array.array('h',raw.read_bytes());mix=[0]*len(reference)
        for track in tracks:
            wav=work/f'{track}.wav'
            result=subprocess.run(args+[str(wav),f'{ident:x}',str(track)],check=True,capture_output=True,text=True)
            pan=int(result.stdout.splitlines()[-1].split()[-1])
            with wave.open(str(wav),'rb') as f:
                data=array.array('h',f.readframes(f.getnframes()))
            for i,v in enumerate(data):
                if pan!=255:mix[2*i]+=v
                if pan!=0:mix[2*i+1]+=v
        error=sum((a-b)**2 for a,b in zip(reference,mix))
        signal=sum(a*a for a in reference)
        assert signal and error<signal*0.0004, f'{ident:02x}: waveform mismatch'
        print(f'{ident:02x}: summed stem relative RMS error {math.sqrt(error/signal)*100:.4f}%')
