#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
"""Derive the 20-byte NRO build identifier from the runtime source inputs.

The linker default also hashes compilation-directory details from DWARF,
which prevents bitwise comparison after building the same source elsewhere.
This identifier is not the NRO checksum; verify the SHA-256 separately.
"""
from pathlib import Path
import hashlib

root = Path(__file__).resolve().parent.parent
parts = (root / "common", root / "nx_main", root / "switch2", root / "assets", root / "data", root / "include")
paths = sorted(p for group in parts if group.is_dir() for p in group.rglob("*")
               if p.is_file() and p.suffix not in {".pyc", ".pyo", ".md"}
               and not any(part.startswith(".") or part == "__pycache__" for part in p.relative_to(root).parts))
h = hashlib.sha256()
for path in paths:
    name = path.relative_to(root).as_posix().encode()
    data = path.read_bytes()
    h.update(len(name).to_bytes(4, "little"))
    h.update(name)
    h.update(len(data).to_bytes(8, "little"))
    h.update(data)
print(h.hexdigest()[:40])
