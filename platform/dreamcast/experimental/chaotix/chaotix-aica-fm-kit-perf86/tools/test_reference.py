#!/usr/bin/env python3
"""Run the original Chaotix host transport regressions with explicit local inputs."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("rom", "bank", "reference-pcm8", "kos", "work-dir"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--cc", default="clang")
    parser.add_argument("--reserve-bytes", type=int, default=2 * 1024**3)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    reference = root / "reference"
    work = args.work_dir.resolve()
    for name in ("rom", "bank", "reference_pcm8"):
        path = getattr(args, name).resolve(strict=True)
        if not path.is_file():
            parser.error(f"{name} must be a file")
        setattr(args, name, path)
    kos = args.kos.resolve(strict=True)
    if not (kos / "kernel/arch/dreamcast/include/dc/sound/aica_comm.h").is_file():
        parser.error("--kos must name a KallistiOS checkout")
    if work.exists() and any(work.iterdir()):
        parser.error("--work-dir must be empty")
    if work.is_relative_to(root):
        parser.error("Use a work directory outside the extracted kit")
    parent = work
    while not parent.exists():
        parent = parent.parent
    if shutil.disk_usage(parent).free < args.reserve_bytes + 16 * 1024**2:
        parser.error("Insufficient space: preserve reserve plus 16 MiB for these tests")
    work.mkdir(parents=True, exist_ok=True)
    (work / "tmp").mkdir()
    (work / "dc").mkdir()
    (work / "dc/knuckles.32x").symlink_to(args.rom)
    environment = dict(os.environ, TMPDIR=str(work / "tmp"),
                       PYTHONDONTWRITEBYTECODE="1",
                       ASAN_OPTIONS="detect_leaks=0:halt_on_error=1",
                       UBSAN_OPTIONS="halt_on_error=1")
    source = (reference / "dc/sample_aica.c").read_text()
    source = "".join(line for line in source.splitlines(keepends=True)
                     if not line.startswith(("#include <kos.h>", "#include <dc/")))
    source = source.replace("chaotix_dc_bank_path()", "SAMPLE46_BANK_PATH")
    (work / "sample_aica_under_test.inc").write_text(source)
    flags = ["-std=c11", "-O1", "-g0", "-fsanitize=address,undefined",
             "-fno-omit-frame-pointer", "-include", "stdbool.h",
             "-DCHAOTIX_AUDIO_RATE=22050", "-DCHAOTIX_SAMPLE_AUDIO", "-DCHAOTIX_AICA_PCM",
             '-DSAMPLE46_BANK_PATH=' + json.dumps(str(args.bank)),
             '-DSAMPLE46_REFERENCE_PATH=' + json.dumps(str(args.reference_pcm8))]
    for directory in (reference / "src", reference / "dc", work,
                      kos / "kernel/arch/dreamcast/include"):
        flags.append("-I" + str(directory))
    shared = [reference / name for name in (
        "dc/sample_bank.c", "dc/runtime.c", "src/audio.c", "src/sound.c",
        "src/fm.c", "src/psg.c", "src/pcm.c")]
    for kind in ("transport", "stream"):
        sources = [reference / f"dc/tests/sample_audio86_{kind}.c", *shared]
        if kind == "stream":
            sources.append(reference / "dc/sample_voices.c")
        command = [args.cc, *flags, *map(str, sources), "-lm", "-o", str(work / kind)]
        subprocess.run(command, cwd=work, env=environment, check=True)
    runs = [("transport", [str(work / "transport")])]
    for request in (1, 3, 5, 35):
        runs.append((f"stream-{request}", [str(work / "stream"), str(request)]))
    for name, command in runs:
        with (work / (name + ".txt")).open("w") as output:
            subprocess.run(command, cwd=work, env=environment, stdout=output,
                           stderr=subprocess.STDOUT, check=True)
        print(f"PASS: {name}", flush=True)
    hashes = {name: hashlib.sha256(getattr(args, name).read_bytes()).hexdigest()
              for name in ("rom", "bank", "reference_pcm8")}
    (work / "result.json").write_text(json.dumps({
        "status": "host-model-passed-not-hardware-acceptance", "inputs": hashes,
        "runs": [name for name, _ in runs]}, indent=2) + "\n")


if __name__ == "__main__":
    main()
