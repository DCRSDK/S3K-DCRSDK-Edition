"""Convert PCM music in place, retaining the lossless source outside disc/.
The converter validates every decoded sample against the installed SDK decoder.
"""
import concurrent.futures, pathlib, shutil, subprocess, tempfile
root=pathlib.Path(__file__).resolve().parent.parent
KEEP_PCM16 = True   # TONGARA-EXTRAS: the songs the block ADPCM hurts most stay 16-bit PCM (False: all converted, as before)
KEPT = {'15-00.s3p','15-08.s3p','15-s3-00.s3p','15-s3-08.s3p',   # TONGARA-EXTRAS: Sky Sanctuary, every version (also the ending theme)
        '26-00.s3p',                                             # TONGARA-EXTRAS: the S&K credits medley (never sped up)
        '26-credits-00.s3p',                                     # TONGARA-EXTRAS: the CREDITS screen's
        'splash.s3p','fall.s3p',                                 # TONGARA-EXTRAS: the splash screen's sound and the Death Egg's fall
        '20-00.s3p',                                             # TONGARA-EXTRAS: Azure Lake (competition: never sped up)
        '2b-00.s3p'} if KEEP_PCM16 else set()                     # TONGARA-EXTRAS: the Chaos Emerald jingle (4 s, the block ADPCM's worst: 23 dB)
paths=[]
for path in sorted((root/'disc/music').glob('*.s3p')):
    with path.open('rb') as f:magic=f.read(4)
    if path.name in KEPT and magic==b'S3P2':continue   # TONGARA-EXTRAS
    if magic in (b'S3P2',b'S3A3'):paths.append(path)
    else:assert magic==b'S3A4',path
if not paths:
    print('Music already uses block ADPCM')
else:
    converter=root/'convert_music.exe'
    if not converter.exists():raise SystemExit('Build convert_music.exe first; see tools/build_music_codec.py')
    archive=root/'music_pcm';archive.mkdir(exist_ok=True)
    before=sum(p.stat().st_size for p in paths)
    with tempfile.TemporaryDirectory(prefix='music-convert-',dir=root) as temp:
        work=pathlib.Path(temp)
        def convert(path):
            target=work/path.name
            with path.open('rb') as f:source=path if f.read(4)==b'S3P2' else archive/path.name
            subprocess.run([str(converter),str(source),str(target)],check=True)
            return path,target
        with concurrent.futures.ThreadPoolExecutor(max_workers=4) as executor:
            converted=list(executor.map(convert,paths))
        # Commit only after every file has converted and passed its decoder check.
        for source,target in converted:
            with source.open('rb') as f:pcm=f.read(4)==b'S3P2'
            if pcm:shutil.copy2(source,archive/source.name)
            target.replace(source)
    after=sum(p.stat().st_size for p in paths)
    print(f'{len(paths)} music tracks converted: {before:,} -> {after:,} bytes ({after/before:.1%}); PCM sources in music_pcm/')
