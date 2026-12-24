#!/usr/bin/env python3
"""Regenerate the measured bank at 44100 Hz with doubled phase resolution."""
from pathlib import Path
import argparse
import ctypes
import hashlib
import json
import os
import struct
import subprocess
import sys
import time
import numpy as np
from sample_audio46_compress import encode_loop, inverse, library

root = Path(__file__).resolve().parents[2]
os.chdir(root)
assert str(root).startswith('/Volumes/ChaotixScratch/work/32x/')
assert Path('/Volumes/ChaotixScratch').is_mount()
os.environ['TMPDIR'] = '/Volumes/ChaotixScratch/tmp'
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--inventory', type=Path, default=Path('dc/build/sample-audio41/zones.bin'))
parser.add_argument('--output', type=Path, default=Path('dc/build/sample-audio46'))
parser.add_argument('--append-base', type=Path,
                    help='Preserve every existing patch and loop; inventory contains only additions.')
arguments = parser.parse_args()
output = arguments.output.resolve()
assert output.is_relative_to(root)
inventory = arguments.inventory.resolve()
subprocess.run([sys.executable, 'tools/check_scratch_space.py', '--expected-bytes',
                '16777216', '--concurrent-bytes', '0'], check=True)
output.mkdir(exist_ok=True)

source = Path('dc/tests/sample_audio29.c').read_text().replace(
    'int main(int argc, char **argv)', 'int sample31_original_main(int argc, char **argv)')
# Only the center/original modulation depth is used in approved normal playback.
# Keep its waveform and release generation unchanged; omit unused outer depths.
source = source.replace('depth_index < DEPTH_COUNT', 'depth_index < 1')
# The inherited tool's ADPCM preview is unused. Avoid encoding it while
# retaining the original float wave generation and release envelopes.
source = source.replace('assert(!pcm2adpcm_beam(encoded, pcm, sizeof(pcm), 8));', 'memset(encoded, 0, sizeof(encoded));')
(output / 'sample_audio46_library.inc').write_text(source)
flags = ['-std=c11', '-O2', '-fsanitize=address,undefined', '-fno-omit-frame-pointer']
subprocess.run(['clang', *flags, '-Dmain=sample41_codec_unused_main', '-c',
                'dc/tests/sample_audio29_codec.c', '-o', str(output / 'codec.o')], check=True)
subprocess.run(['clang', *flags, '-Wall', '-Wextra', '-Werror', '-Isrc', '-Idc/tests',
                '-I' + str(output), '-DCHAOTIX_AUDIO_RATE=22050', '-DSAMPLE29_SYNTH_RATE=44100', '-DWAVE_PERIOD=256',
                'dc/tests/sample_audio46_bank.c', 'dc/tests/sample_audio29_bank.c',
                'src/audio.c', 'src/sound.c', 'src/fm.c', 'src/psg.c', 'src/pcm.c',
                str(output / 'codec.o'), '-o', str(output / 'generator')], check=True)
environment = dict(os.environ, ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',
                   UBSAN_OPTIONS='halt_on_error=1')
def fit(gram, cross, energy, selected):
    width = len(selected)
    best_error = energy.copy()
    coefficients = np.zeros((26, width))
    selected_gram = gram[np.ix_(selected, selected)]
    selected_cross = cross[:, selected]
    for mask in range(1, 1 << width):
        active = [i for i in range(width) if mask & (1 << i)]
        sub_gram = selected_gram[np.ix_(active, active)]
        sub_cross = selected_cross[:, active]
        values = np.linalg.lstsq(sub_gram, sub_cross.T, rcond=1e-10)[0].T
        valid = np.all(values >= -1e-8, axis=1)
        values = np.clip(values, 0, 1)
        error = energy - 2 * np.sum(values * sub_cross, axis=1)
        error += np.sum((values @ sub_gram) * values, axis=1)
        better = valid & (error < best_error)
        best_error[better] = error[better]
        coefficients[better] = 0
        for column, target in enumerate(active):
            coefficients[better, target] = values[better, column]
    # Refine the bounded solution with coordinate minimization. A unit upper
    # bound prevents nearly opposite loops from demanding huge cancelling gains.
    for iteration in range(16):
        for column in range(width):
            diagonal = selected_gram[column, column]
            if diagonal <= 1e-12:
                continue
            residual = selected_cross[:, column] - coefficients @ selected_gram[:, column]
            coefficients[:, column] = np.clip(coefficients[:, column] + residual / diagonal, 0, 1)
    best_error = energy - 2*np.sum(coefficients*selected_cross, axis=1)
    best_error += np.sum((coefficients @ selected_gram)*coefficients, axis=1)
    return coefficients, np.maximum(0, best_error)


def read_exact(stream, size):
    parts = bytearray()
    while len(parts) < size:
        part = stream.read(size - len(parts))
        if not part:
            raise RuntimeError('Bank generator ended before a complete patch.')
        parts.extend(part)
    return bytes(parts)

def packed_table(values):
    assert np.all(np.isfinite(values)) and np.all(values >= 0)
    scale = float(values.max() / 65535) if values.max() else 0
    quantized = np.rint(values / scale).astype('<u2') if scale else np.zeros(values.shape, dtype='<u2')
    return scale, quantized.tobytes()

unique = {}
pool = bytearray()
references = bytearray()
wave_headers = bytearray()
descriptors = bytearray()
reports = []
base_count = 0
base_hash = None
if arguments.append_base:
    original = arguments.append_base.read_bytes()
    assert original[:8] == b'CHFM31\0\0'
    version, base_count, wave_count, record_bytes, pool_bytes, period = struct.unpack_from('<6I', original, 8)
    assert version == 3 and record_bytes == 748 and period == 256
    base_hash = hashlib.sha256(original).hexdigest()
    descriptor_end = 32 + base_count * 748
    wave_end = descriptor_end + wave_count * 12
    assert len(original) == wave_end + pool_bytes
    descriptors.extend(original[32:descriptor_end])
    wave_headers.extend(original[descriptor_end:wave_end])
    pool.extend(original[wave_end:])
    for index in range(wave_count):
        offset, length, stored, predictor, layout, wave_period = struct.unpack_from('<IHHBBH', wave_headers, index * 12)
        encoded = bytes(pool[offset:offset + stored])
        if layout == 128:
            data = encoded
        else:
            decoded = ctypes.create_string_buffer(length)
            assert library.LZ4_decompress_safe(encoded, decoded, stored, length) == length
            data = inverse(decoded.raw, wave_period, predictor, layout)
        assert len(data) == length
        unique.setdefault((length, data), index)
        references.extend(struct.pack('<H', length) + data)
    # Existing descriptors keep their indices even if a base bank contains
    # duplicate loops. Newly generated loops may reuse an identical old loop.
else:
    wave_count = 0
started = time.monotonic()
with (output / 'generator-errors.txt').open('wb') as errors:
    process = subprocess.Popen([str(output / 'generator'), str(inventory), '0'],
                                stdout=subprocess.PIPE, stderr=errors, env=environment)
    try:
        count, = struct.unpack('<I', read_exact(process.stdout, 4))
        count += base_count
        assert 1 <= count <= 16384
        for patch in range(base_count, count):
            key = read_exact(process.stdout, 56)
            length = 1024 >> key[53]
            target = np.frombuffer(read_exact(process.stdout, 26*1024*4), dtype='<f4').reshape(26,1024).astype(float)
            choices = np.frombuffer(read_exact(process.stdout, 26*1024*4), dtype='<f4').reshape(26,1024).astype(float)
            encoded = read_exact(process.stdout, 26*length)
            release = np.frombuffer(read_exact(process.stdout, 26*9*4), dtype='<f4').reshape(26,9).astype(float)
            gram = choices @ choices.T
            cross = target @ choices.T
            energy = np.sum(target*target, axis=1)
            weights = 1 / np.maximum(energy, np.max(energy)*0.01 + 1e-12)
            selected = []
            for layer in range(4):
                best = None
                for candidate in range(26):
                    if candidate in selected:
                        continue
                    coefficients, error = fit(gram, cross, energy, selected+[candidate])
                    score = float(np.sum(error*weights))
                    if best is None or score < best[0]:
                        best = score, candidate, coefficients, error
                _, candidate, coefficients, error = best
                selected.append(candidate)
            indices = []
            for age in selected:
                data = encoded[age*length:(age+1)*length]
                identity = (length, data)
                if identity not in unique:
                    unique[identity] = wave_count
                    wave_count += 1
                    compressed, predictor, layout = encode_loop(data, 256 >> key[53])
                    wave_headers.extend(struct.pack('<IHHBBH', len(pool), length, len(compressed),
                                                    predictor, layout, 256 >> key[53]))
                    pool.extend(compressed)
                    references.extend(struct.pack('<H', length) + data)
                indices.append(unique[identity])
            gain_scale, gains = packed_table(coefficients)
            release_scale, releases = packed_table(release)
            entry = key + struct.pack('<4H2f', *indices, gain_scale, release_scale) + gains + releases
            assert len(entry) == 748
            descriptors.extend(entry)
            reports.append(dict(zone=patch, octave=key[51], key_group=key[52],
                                sample_period=256 >> key[53], loop_length=length,
                                selected_ages=selected, sample_indices=indices,
                                relative_error=float(error.sum()/(energy.sum()+1e-12))))
            if (patch+1) % 10 == 0 or patch+1 == count:
                print(f'Bank {patch+1}/{count}: {len(unique)} unique loops, '
                      f'{len(pool)} sample bytes, {time.monotonic()-started:.1f}s', flush=True)
        assert process.stdout.read() == b''
        assert process.wait() == 0
    except BaseException:
        process.terminate()
        process.wait()
        raise
header = b'CHFM31\0\0' + struct.pack('<6I', 3, count, wave_count, 748, len(pool), 256)
assert len(header) == 32
bank = header + descriptors + wave_headers + pool
assert len(pool) <= 2 * 1024 * 1024
(output / 'chaotix-fm46.bank').write_bytes(bank)
(output / 'reference-pcm8.bin').write_bytes(struct.pack('<I', wave_count) + references)
report = dict(status='generated-not-hardware-accepted', zones=count, loops=wave_count,
              sample_bytes=len(pool), descriptor_bytes=len(descriptors),
              wave_header_bytes=len(wave_headers), bank_bytes=len(bank),
              sample_format='signed PCM8 directly from floating synthesis', compression='LZ4 block plus reversible byte prediction', synthesis_rate=44100, phase_period=256, loop_periods=4, maximum_pcm_rate=176400, coefficient_limit=1, coverage='See the native coverage log paired with the supplied inventory; generation alone does not prove gameplay coverage',
              sha256=hashlib.sha256(bank).hexdigest(), base_sha256=base_hash, preserved_patches=base_count, added_patches=count-base_count, inventory_sha256=hashlib.sha256(inventory.read_bytes()).hexdigest(), patches=reports)
(output / 'bank-report.json').write_text(json.dumps(report, indent=2)+'\n')
print(json.dumps({k:v for k,v in report.items() if k != 'patches'}, indent=2), flush=True)
