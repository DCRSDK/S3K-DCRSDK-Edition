#!/usr/bin/env python3
"""Build the PCM8 bank with the reference algorithm in an isolated host work tree."""
import argparse
import ctypes.util
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError("Unexpected reference source; refusing to apply portability edit")
    return text.replace(old, new, 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--inventory", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    parser.add_argument("--append-base", type=Path)
    parser.add_argument("--lz4", help="Explicit liblz4 shared library path")
    parser.add_argument("--cc", default="clang")
    parser.add_argument("--reserve-bytes", type=int, default=2 * 1024**3)
    args = parser.parse_args()
    inventory = args.inventory.resolve(strict=True)
    data = inventory.read_bytes()
    if len(data) < 4:
        parser.error("Inventory is truncated")
    count, = struct.unpack_from("<I", data)
    if not 1 <= count <= 4096 or len(data) != 4 + 80 * count:
        parser.error("Expected 1..4096 native 80-byte inventory records")
    if sys.byteorder != "little":
        parser.error("Reference generator requires a little-endian host")
    base = args.append_base.resolve(strict=True) if args.append_base else None
    if base:
        header = base.read_bytes()[:32]
        if len(header) != 32 or header[:8] != b"CHFM31\0\0":
            parser.error("Invalid base bank header")
        version, base_count, _, record_size, _, period = struct.unpack_from("<6I", header, 8)
        if (version, record_size, period) != (3, 748, 256) or base_count + count > 4096:
            parser.error("Base format or combined patch count exceeds runtime limits")
    library = args.lz4 or ctypes.util.find_library("lz4")
    if not library:
        parser.error("Cannot find liblz4; supply --lz4")
    root = Path(__file__).resolve().parents[1]
    work = args.work_dir.resolve()
    if work.exists() and any(work.iterdir()):
        parser.error("--work-dir must be empty")
    if work.is_relative_to(root):
        parser.error("Use a work directory outside the extracted kit")
    parent = work
    while not parent.exists():
        parent = parent.parent
    if shutil.disk_usage(parent).free < args.reserve_bytes + 16 * 1024**2:
        parser.error("Insufficient free space: preserve reserve plus 16 MiB minimum")
    work.mkdir(parents=True, exist_ok=True)
    (work / "tmp").mkdir()
    staging = work / "source"
    shutil.copytree(root / "reference", staging)
    generator = staging / "dc/tests/sample_audio46_bank.py"
    text = generator.read_text()
    text = replace_once(text, "assert str(root).startswith('/Volumes/ChaotixScratch/work/32x/')\n", "")
    text = replace_once(text, "assert Path('/Volumes/ChaotixScratch').is_mount()\n", "")
    text = replace_once(text, "os.environ['TMPDIR'] = '/Volumes/ChaotixScratch/tmp'\n", "")
    text = replace_once(text,
        "subprocess.run([sys.executable, 'tools/check_scratch_space.py', '--expected-bytes',\n"
        "                '16777216', '--concurrent-bytes', '0'], check=True)\n", "")
    if text.count("['clang', *flags") != 2:
        raise RuntimeError("Unexpected compiler invocations")
    text = text.replace("['clang', *flags", "[os.environ['AICA_KIT_CC'], *flags")
    text = replace_once(text, "str(output / 'codec.o'), '-o'",
                        "str(output / 'codec.o'), '-lm', '-o'")
    generator.write_text(text)
    compressor = staging / "dc/tests/sample_audio46_compress.py"
    text = replace_once(compressor.read_text(),
                        "ctypes.CDLL('/opt/homebrew/lib/liblz4.dylib')",
                        "ctypes.CDLL(" + repr(library) + ")")
    compressor.write_text(text)
    environment = dict(os.environ, TMPDIR=str(work / "tmp"),
                       PYTHONDONTWRITEBYTECODE="1", AICA_KIT_CC=args.cc)
    output = staging / "output"
    command = [sys.executable, str(generator), "--inventory", str(inventory),
               "--output", str(output)]
    if base:
        command.extend(["--append-base", str(base)])
    subprocess.run(command, cwd=staging, env=environment, check=True)
    bank = (output / "chaotix-fm46.bank").read_bytes()
    version, patches, waves, record_size, pool_bytes, period = struct.unpack_from("<6I", bank, 8)
    if (version, record_size, period) != (3, 748, 256):
        raise RuntimeError("Unexpected generated bank format")
    if patches > 4096 or waves > 16384 or pool_bytes > 2 * 1024**2:
        raise RuntimeError("Generated bank exceeds production loader limits")
    if len(bank) != 32 + patches * record_size + waves * 12 + pool_bytes:
        raise RuntimeError("Generated bank has inconsistent lengths")
    checker = work / "check-bank"
    subprocess.run([
        args.cc, "-std=c11", "-O1", "-g0", "-Wall", "-Wextra", "-Werror",
        "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
        "-I" + str(staging / "src"), "-I" + str(staging / "dc"),
        str(root / "tools/check_bank.c"), str(staging / "dc/sample_bank.c"),
        "-o", str(checker)], cwd=work, env=environment, check=True)
    environment.update(ASAN_OPTIONS="detect_leaks=0:halt_on_error=1",
                       UBSAN_OPTIONS="halt_on_error=1")
    subprocess.run([str(checker), str(output / "chaotix-fm46.bank"),
                    str(output / "reference-pcm8.bin")], cwd=work, env=environment, check=True)
    print(f"Bank and report: {output}")
    print("Generation passed; coverage and physical audio acceptance are separate.")


if __name__ == "__main__":
    main()
