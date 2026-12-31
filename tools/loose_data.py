#!/usr/bin/env python3
"""Loose client files under patch/data and patch/System.

The client opens loose files with CreateFileA, so GRF path bytes (CP949) are
stored on disk decoded as Windows-1252: 유저인터페이스 -> À¯ÀúÀÎÅÍÆäÀÌ½º.

Usage:
  python3 tools/loose_data.py "data/texture/유저인터페이스/illust/foo.bmp"
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from grf import Entry, Grf, GrfError  # noqa: E402

ROOTS = ("data", "System")


def _cp1252_char(byte: int) -> str:
    try:
        return bytes([byte]).decode("cp1252")
    except UnicodeDecodeError:
        return chr(byte)  # Windows maps the 5 undefined bytes to C1 controls


_TO_CHAR = {b: _cp1252_char(b) for b in range(256)}
_TO_BYTE = {c: b for b, c in _TO_CHAR.items()}


def to_disk(name: bytes) -> str:
    """GRF path bytes -> path on disk."""
    return "".join(_TO_CHAR[b] for b in name).replace("\\", "/")


def to_grf(path: str) -> bytes:
    """Path on disk -> GRF path bytes."""
    try:
        return bytes(_TO_BYTE[c] for c in path.replace("/", "\\"))
    except KeyError as exc:
        raise GrfError(
            f"{path}: character {exc.args[0]!r} is not valid in a loose path. "
            f"Use: {suggest(path)}"
        ) from None


def suggest(path: str) -> str:
    """Convert real Korean components of a path to their on-disk form."""
    out = []
    for part in path.replace("\\", "/").split("/"):
        if all(c in _TO_BYTE for c in part):
            out.append(part)
            continue
        try:
            out.append(to_disk(part.encode("cp949")))
        except UnicodeEncodeError:
            raise GrfError(f"{path}: {part!r} is not representable in CP949") from None
    return "/".join(out)


def iter_files(root: Path) -> list[tuple[bytes, Path]]:
    """Return (GRF name, disk path) for every file under root/data and root/System."""
    files: dict[bytes, tuple[bytes, Path]] = {}
    for top in ROOTS:
        base = root / top
        if not base.is_dir():
            raise GrfError(f"missing folder: {base}")
        for dirpath, _dirs, names in os.walk(base):
            for filename in names:
                full = Path(dirpath) / filename
                name = to_grf(full.relative_to(root).as_posix())
                key = name.lower()
                if key in files:
                    raise GrfError(f"duplicate path (case-insensitive): {full}")
                files[key] = (name, full)
    return [files[k] for k in sorted(files)]


class LooseData(Grf):
    """Read-only view of a loose tree with the same interface as Grf."""

    def __init__(self, root: str | Path):
        self.path = Path(root)
        self.entries = []
        self._files: dict[bytes, Path] = {}
        self._lower: dict[bytes, Entry] = {}
        for name, full in iter_files(self.path):
            size = full.stat().st_size
            entry = Entry(
                name=name.decode("cp949", errors="replace").replace("\\", "/"),
                name_bytes=name,
                type=1,
                srclen=size,
                srclen_aligned=size,
                declen=size,
                srcpos=0,
            )
            self.entries.append(entry)
            self._files[name] = full
            self._lower[name.lower()] = entry
        self.count = len(self.entries)

    def find(self, name: str) -> Entry:
        try:
            key = name.replace("/", "\\").encode("cp949").lower()
        except UnicodeEncodeError as e:
            raise GrfError(f"path is not representable in CP949: {name!r}") from e
        entry = self._lower.get(key)
        if entry is None:
            raise GrfError(f"file not found in {self.path}: {name}")
        return entry

    def read(self, entry: Entry) -> bytes:
        return self._files[entry.name_bytes].read_bytes()


def open_source(path: str | Path) -> Grf:
    """Open a GRF file, or a client root folder holding loose data/ and System/."""
    return LooseData(path) if Path(path).is_dir() else Grf(path)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for arg in sys.argv[1:]:
        print(suggest(arg))
