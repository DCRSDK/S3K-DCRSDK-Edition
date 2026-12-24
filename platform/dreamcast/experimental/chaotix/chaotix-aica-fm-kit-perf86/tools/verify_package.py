#!/usr/bin/env python3
"""Verify the complete package and the unchanged reference source subset."""
import hashlib
import json
from pathlib import Path


def main():
    root = Path(__file__).resolve().parents[1]
    manifest = json.loads((root / "MANIFEST.json").read_text())
    actual = {
        path.relative_to(root).as_posix()
        for path in root.rglob("*")
        if path.is_file() and path != root / "MANIFEST.json"
    }
    expected = set(manifest["files"])
    if actual != expected:
        raise SystemExit(f"File set differs: missing={expected - actual}, extra={actual - expected}")
    for name, digest in manifest["files"].items():
        path = root / name
        if path.is_symlink() or not path.resolve().is_relative_to(root):
            raise SystemExit(f"Unsafe path: {name}")
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Hash mismatch: {name}")
    provenance = json.loads((root / "SOURCE_PROVENANCE.json").read_text())
    for name, digest in provenance["files"].items():
        if manifest["files"].get(name) != digest:
            raise SystemExit(f"Reference source changed: {name}")
    print(f"PASS: {len(expected)} files; {len(provenance['files'])} unchanged reference sources")


if __name__ == "__main__":
    main()
