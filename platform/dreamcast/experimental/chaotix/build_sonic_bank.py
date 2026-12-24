"""Stage the unmodified kit generator for a Windows Sonic-specific bank.

Uses its original waveform selection, coefficient fit and lossless codec.
Only staging paths/compiler/sanitizer portability are changed. Windows GCC
has no bundled sanitizer runtime; the bounded decoder is checked separately.
"""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

def once(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError(f"Kit version differs: expected one {old!r}")
    return text.replace(old, new, 1)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inventory',type=Path,required=True)
    parser.add_argument('--work-dir',type=Path,required=True)
    parser.add_argument('--cc',required=True)
    parser.add_argument('--lz4',required=True)
    parser.add_argument('--compact',action='store_true',
        help='Halve low/mid-register waveform resolution to fit the unchanged 2 MiB pool limit')
    parser.add_argument('--offline-large',action='store_true',
        help='Host-only full-resolution comparison data; produces no loadable runtime bank')
    args=parser.parse_args()
    if args.compact and args.offline_large: parser.error('Choose compact or host-only full comparison')
    inventory=args.inventory.resolve(strict=True)
    raw=inventory.read_bytes(); count,=struct.unpack_from('<I',raw)
    if not 1<=count<=4096 or len(raw)!=4+80*count:
        parser.error('Expected a Sonic 80-byte-record inventory')
    kit=Path(__file__).resolve().parent/'chaotix-aica-fm-kit-perf86'
    work=args.work_dir.resolve()
    if work.exists(): parser.error('Use a new work directory; existing files are preserved')
    work.mkdir(parents=True)
    staging=work/'source'; shutil.copytree(kit/'reference',staging)
    (staging/'output').mkdir()
    generator=staging/'dc/tests/sample_audio46_bank.py'
    text=generator.read_text()
    text=once(text,"assert str(root).startswith('/Volumes/ChaotixScratch/work/32x/')\n",'')
    text=once(text,"assert Path('/Volumes/ChaotixScratch').is_mount()\n",'')
    text=once(text,"os.environ['TMPDIR'] = '/Volumes/ChaotixScratch/tmp'\n",'')
    text=once(text,"subprocess.run([sys.executable, 'tools/check_scratch_space.py', '--expected-bytes',\n"
        "                '16777216', '--concurrent-bytes', '0'], check=True)\n",'')
    if text.count("['clang', *flags")!=2: raise RuntimeError('Unexpected compiler invocations')
    text=text.replace("['clang', *flags", "[os.environ['SONIC_BANK_CC'], *flags")
    text=once(text,"'-fsanitize=address,undefined', '-fno-omit-frame-pointer'","'-fno-omit-frame-pointer'")
    text=once(text,"flags = ['-std=c11', '-O2',", "flags = ['-std=c11', '-O2', '-Wno-unused-but-set-variable',")
    text=once(text,"str(output / 'codec.o'), '-o'","str(output / 'codec.o'), '-lm', '-o'")
    if args.offline_large:
        text=once(text,'assert len(pool) <= 2 * 1024 * 1024',
            'assert len(pool) <= 4 * 1024 * 1024 # Host-only comparison; not a runtime asset.')
    generator.write_text(text)
    bank_source=staging/'dc/tests/sample_audio46_bank.c'
    source=bank_source.read_text()
    source=once(source,'int main(int argc, char **argv)\n{',
        'int main(int argc, char **argv)\n{\n    _setmode(_fileno(stdout), _O_BINARY);')
    if args.compact:
        source=once(source,'unsigned length = WAVE_SAMPLES >> shift;',
            'if (shift < 4) shift++; /* Sonic compact bank: retain 64-sample minimum. */\n'
            '        unsigned length = WAVE_SAMPLES >> shift;')
    bank_source.write_text('#include <io.h>\n#include <fcntl.h>\n'+source)
    compressor=staging/'dc/tests/sample_audio46_compress.py'
    compressor.write_text(once(compressor.read_text(),
        "ctypes.CDLL('/opt/homebrew/lib/liblz4.dylib')",f"ctypes.CDLL({str(Path(args.lz4).resolve())!r})"))
    env=dict(os.environ,SONIC_BANK_CC=args.cc,PYTHONDONTWRITEBYTECODE='1',OPENBLAS_NUM_THREADS='1')
    subprocess.run([sys.executable,str(generator),'--inventory',str(inventory),
                    '--output',str(staging/'output')],cwd=staging,env=env,check=True)
    output=staging/'output'
    if args.offline_large:
        (output/'chaotix-fm46.bank').rename(output/'offline-full.bankdata')
        (work/'SONIC_VARIANT.txt').write_text(
            'HOST-ONLY full-resolution comparison data. Exceeds production pool bound; '
            'do not deploy. Adaptive selector must validate a bounded runtime bank.\n')
        print('Host-only comparison data generated; no runtime bank or acceptance claimed.')
        return
    checker=work/'check-bank.exe'
    subprocess.run([args.cc,'-std=c11','-O2','-Wall','-Wextra','-Werror',
        '-I'+str(staging/'src'),'-I'+str(staging/'dc'),str(kit/'tools/check_bank.c'),
        str(staging/'dc/sample_bank.c'),'-o',str(checker)],check=True)
    subprocess.run([str(checker),str(output/'chaotix-fm46.bank'),
                    str(output/'reference-pcm8.bin')],check=True)
    (work/'SONIC_VARIANT.txt').write_text(
        'compact: low/mid-register loops use one extra octave of waveform decimation; '
        'four-layer fit, pitch and envelope timing retained. Listening comparison required.\n'
        if args.compact else 'full: original kit phase resolution and fit.\n')
    print('Sonic bank generated and decoder-checked. No sanitizer or hardware acceptance claimed.')

if __name__=='__main__': main()
