"""Compare all live SFX PCM with and without the empty DAC-loop optimization.

Usage: python tools/check_smps_idle.py /path/to/gcc
Requires the player's disc/Sonic3K.md. Uses only a disposable hosttest directory.
"""
import hashlib, pathlib, subprocess, sys, tempfile
root = pathlib.Path(__file__).resolve().parent.parent
compiler = sys.argv[1] if len(sys.argv) > 1 else 'gcc'
sources = ['host_audio', 'audio_mix', 'ym2612', 'psg', 'smps', 'core', 'kosinski']
events = [f'sfx:{ident:x}@{1+24*index}'
          for index, ident in enumerate(range(0x33, 0xe0)) if ident != 0xdc]
hashes = []
with tempfile.TemporaryDirectory(prefix='idle-check-', dir=root / 'hosttest') as tmp:
    for reference in (False, True):
        exe = pathlib.Path(tmp) / ('reference.exe' if reference else 'optimized.exe')
        pcm = exe.with_suffix('.pcm')
        flags = ['-DS3K_SMPS_IDLE_REFERENCE'] if reference else []
        subprocess.run([compiler, '-O2', '-std=gnu11', '-I../../include', *flags,
                        '-o', str(exe), 'tools/render_music.c',
                        *[f'src/{s}.c' for s in sources], '-lm'], cwd=root, check=True)
        subprocess.run([str(exe), 'disc/Sonic3K.md', str(pcm), '4200', '-', *events],
                       cwd=root, check=True, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)
        hashes.append(hashlib.sha256(pcm.read_bytes()).hexdigest())
assert hashes[0] == hashes[1], hashes
print(f'172 SFX requests: optimized/reference PCM identical, SHA256 {hashes[0]}')
