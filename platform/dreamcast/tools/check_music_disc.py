"""Compare every packaged S3P header and PCM byte with the source assets.

Recognizes contiguous ISO data and the raw sector strides used by CDI.
"""
import hashlib, pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent
disc = pathlib.Path(sys.argv[1]).read_bytes()
count = 0
assets=sorted((root / 'disc/music').glob('*.s3p'))+sorted((root / 'disc/sfx').glob('*.s3f'))+sorted((root / 'disc/sfx').glob('*.s3l'))+sorted((root / 'disc/sfx').glob('*.s3s'))
for path in assets:
    data = path.read_bytes()
    at = disc.find(data[:40])
    assert at >= 0, f'{path.name}: missing or aliased header'
    matched = False
    for stride in (2048, 2336, 2352):
        digest = hashlib.sha256()
        for off in range(0, len(data), 2048):
            n = min(2048, len(data) - off)
            start = at + off // 2048 * stride
            digest.update(disc[start:start+n])
        if digest.digest() == hashlib.sha256(data).digest():
            matched = True
            break
    assert matched, f'{path.name}: packaged PCM differs'
    count += 1
print(f'Disc verified: {count} audio files, every header and sample byte matches')
