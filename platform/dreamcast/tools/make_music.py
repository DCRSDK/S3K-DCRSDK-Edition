#!/usr/bin/env python3
"""Makes the Dreamcast disc's music from your own ROM, all in one go, on Linux or Windows (MSYS2).

  python3 tools/make_music.py [ROM]        (the ROM defaults to disc/Sonic3K.md)

It builds the recorder and the encoder, records every song build_music_bank.py lists, encodes it as compress_music.py
does, adds the splash screen's sound and the .smps files, and pads the files as prepare_music.py does. Then each file is
checked against music_checksums.json: the same ROM and code give the same bytes on any computer.

If it is stopped, run it again: songs already finished are kept. Options:
  --kos FOLDER   KallistiOS, for its ADPCM codec (default: $KOS_BASE, then /opt/toolchains/dc/kos)
  --jobs N       songs at a time (default: one for each processor)
  --again        make every song again
  --list         only print the songs
  --checksums    after a change to the songs or the sound: write music_checksums.json from the files just made
"""
import argparse, ast, concurrent.futures, hashlib, json, os, pathlib, shutil, struct, subprocess, sys, threading, time

root = pathlib.Path(__file__).resolve().parent.parent
top = root.parent.parent
a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument('rom', nargs='?', default=str(root / 'disc/Sonic3K.md'))
a.add_argument('--kos', default=os.environ.get('KOS_BASE', '/opt/toolchains/dc/kos'))
a.add_argument('--jobs', type=int, default=os.cpu_count() or 2)
a.add_argument('--again', action='store_true')
a.add_argument('--list', action='store_true')
a.add_argument('--checksums', action='store_true')
o = a.parse_args()
cc = os.environ.get('CC', 'gcc')
rom = pathlib.Path(o.rom).resolve()
music, work, tools = root / 'disc/music', root / 'music_work', root / 'tools'
sums = root / 'music_checksums.json'
ROM_MD5 = 'c5b1c655c19f462ade0ac4e17a844d10'
# TONGARA-EXTRAS: the ROM from Steam: that one but for a letter in Sonic 3's header, put right in a copy (src/dcrsdk_rom.c)
STEAM_MD5 = 'cfcc692427348e58682230a27d9e365d'
STEAM_LETTER = 0x2001f0

def steam_rom_put_right(data):
    data = bytearray(data)
    data[STEAM_LETTER:STEAM_LETTER + 1] = b'U'
    copy = work / 'steam-rom.bin'
    copy.write_bytes(data)
    return copy

def stop(text):
    sys.exit('\nSTOPPED: ' + text)

def song_jobs():
    """build_music_bank.py's own list."""
    keep, sys.argv = sys.argv, sys.argv[:1]
    sys.path.insert(0, str(tools))
    try:
        import build_music_bank as bank
    finally:
        sys.argv = keep
    out = {}
    for i, tempo, variant, tag in bank.jobs:
        name = '%02x-%s%02x.s3p' % (i, tag + '-' if tag else '', tempo)
        out[name] = ['%x' % i, '%x' % tempo] + (variant.split() + [str(music.parent)] if variant else [])
    return out

def kept():
    """The songs compress_music.py leaves at full quality."""
    for node in ast.parse((tools / 'compress_music.py').read_text(encoding='utf-8')).body:
        if isinstance(node, ast.Assign) and node.targets[0].id == 'KEPT':
            return {n.value for n in ast.walk(node) if isinstance(n, ast.Constant) and str(n.value).endswith('.s3p')}
    stop('no KEPT list in compress_music.py')

def build_recorder():
    """build_music.exe, as build_tools_main_sound.sh builds it, a file at a time on every processor."""
    flags = '-O2 -std=gnu11 -w -fno-builtin-sincos -DDCRSDK_MAIN_SOUND -Iinclude'.split()
    sources = sorted(p for p in (top / 'src').glob('*.c') if p.name not in ('main.c', 'dcrsdk_music_assets.c'))
    sources += [root / 'src/dcrsdk_music_assets.c', tools / 'main_sound_glue.c', tools / 'build_music.c']
    seen = hashlib.md5(' '.join([cc] + flags).encode())
    for p in sources + sorted((top / 'include').glob('*')) + sorted((top / 'src').glob('*.inc')) + [root / 'music_format.h', tools / 'render_music.c']:
        if p.is_file():
            seen.update(p.name.encode() + p.read_bytes())
    exe, stamp = root / 'build_music.exe', work / 'build_music.md5'
    if exe.exists() and stamp.exists() and stamp.read_text() == seen.hexdigest():
        return exe
    print('Building the recorder...', flush=True)
    obj = work / 'obj'
    obj.mkdir(parents=True, exist_ok=True)
    def compile_one(p):
        out = obj / (p.stem + '.o')
        r = subprocess.run([cc, *flags, '-c', str(p), '-o', str(out)], cwd=top, capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError(r.stderr[-1500:])
        return str(out)
    with concurrent.futures.ThreadPoolExecutor(o.jobs) as pool:
        objects = list(pool.map(compile_one, sources))
    listing = work / 'objects.txt'                     # (too many for a Windows command line)
    listing.write_text('\n'.join('"%s"' % x.replace('\\', '/') for x in objects))
    subprocess.run([cc, '-o', str(exe), '@' + str(listing), '-lm'], check=True, cwd=top)
    stamp.write_text(seen.hexdigest())
    return exe

def build_encoder():
    if not (pathlib.Path(o.kos) / 'utils/wav2adpcm/wav2adpcm.c').exists():
        stop('KallistiOS is not at %s. Give its folder with --kos.' % o.kos)
    print('Building the encoder...', flush=True)
    (root / 'hosttest').mkdir(exist_ok=True)
    subprocess.run([sys.executable, str(tools / 'build_music_codec.py'), cc, o.kos], check=True)
    return root / 'convert_music.exe'

def finished(name, full_quality):
    p = music / name
    if o.again or not p.exists():
        return False
    with p.open('rb') as f:
        return f.read(4) == (b'S3P2' if name in full_quality else b'S3A4')

def main():
    global rom
    jobs, full_quality = song_jobs(), kept()
    if o.list:
        print('\n'.join(jobs))
        return
    if not rom.exists():
        stop('no ROM at %s' % rom)
    if hashlib.md5(rom.read_bytes()).hexdigest() == STEAM_MD5:         # TONGARA-EXTRAS
        work.mkdir(exist_ok=True)
        rom = steam_rom_put_right(rom.read_bytes())
    if hashlib.md5(rom.read_bytes()).hexdigest() != ROM_MD5:
        stop('%s is not the 4 MB Sonic 3 & Knuckles ROM (its MD5 should be %s).' % (rom.name, ROM_MD5))
    known = json.loads(sums.read_text()) if sums.exists() else {}
    music.mkdir(parents=True, exist_ok=True)
    work.mkdir(exist_ok=True)
    for p in sorted((top / 'assets/music').glob('*.smps')):
        shutil.copyfile(p, music / p.name)
    todo = [n for n in jobs if not finished(n, full_quality)]
    begun = time.time()
    if todo:
        recorder, encoder = build_recorder(), build_encoder()
        todo.sort(key=lambda n: -known.get(n, {}).get('seconds', 60))       # the longest first, so none is left alone at the end
        print('Making %d songs, %d at a time...' % (len(todo), o.jobs), flush=True)
        lock, count, times = threading.Lock(), [0], {}
        def make(name):
            t = time.time()
            pcm, coded = work / name, work / (name + '.coded')
            r = subprocess.run([str(recorder), str(rom), str(pcm)] + jobs[name], capture_output=True, text=True)
            if r.returncode:
                raise RuntimeError('%s was not recorded:\n%s' % (name, (r.stdout + r.stderr)[-1500:]))
            if name not in full_quality:
                r = subprocess.run([str(encoder), str(pcm), str(coded)], capture_output=True, text=True)
                if r.returncode:
                    raise RuntimeError('%s was not encoded (%d) %s' % (name, r.returncode, r.stderr[-500:]))
                pcm.unlink()
                pcm = coded
            os.replace(pcm, music / name)                                   # only whole songs reach the disc folder
            with lock:
                count[0] += 1
                times[name] = round(time.time() - t, 1)
                print('[%3d/%d] %-18s %5.0f s   (%.0f min so far)' % (count[0], len(todo), name, times[name], (time.time() - begun) / 60), flush=True)
        pool = concurrent.futures.ThreadPoolExecutor(o.jobs)
        try:
            for f in concurrent.futures.as_completed([pool.submit(make, n) for n in todo]):
                f.result()
        except BaseException:
            pool.shutdown(wait=False, cancel_futures=True)
            raise
        pool.shutdown()
        for n, t in times.items():
            known.setdefault(n, {})['seconds'] = t
    subprocess.run([sys.executable, 'tools/build_splash_sound.py', str(music / 'splash.s3p'), str(music / 'fall.s3p')], check=True, cwd=top)
    subprocess.run([sys.executable, str(tools / 'prepare_music.py')], check=True)
    extra = sorted(p.name for p in music.glob('*.s3p') if p.name not in jobs and p.name not in ('splash.s3p', 'fall.s3p'))
    if extra:
        print('Not on the list, and not needed on the disc: ' + ', '.join(extra))
    found = {n: hashlib.md5((music / n).read_bytes()).hexdigest() for n in [*jobs, 'splash.s3p', 'fall.s3p']}
    if o.checksums:
        out = {n: {'md5': found[n], 'seconds': known.get(n, {}).get('seconds', 0)} for n in sorted(found)}
        sums.write_text('{\n' + ',\n'.join('  %s: %s' % (json.dumps(n), json.dumps(v)) for n, v in out.items()) + '\n}\n')
        print('music_checksums.json written for %d files' % len(out))
        return
    wrong = [n for n in found if known.get(n, {}).get('md5') != found[n]]
    if wrong:
        stop('%d of %d files are not as expected: %s\nIf the songs or the sound code changed, that is right: run again with --checksums.\n'
             'If not, delete those files and run this again.' % (len(wrong), len(found), ', '.join(wrong)))
    print('\nGOOD: all %d music files match, %.0f minutes' % (len(found), (time.time() - begun) / 60))

try:
    main()
except (RuntimeError, subprocess.CalledProcessError) as e:
    stop(str(e))
except KeyboardInterrupt:
    stop('run it again to carry on from here.')
