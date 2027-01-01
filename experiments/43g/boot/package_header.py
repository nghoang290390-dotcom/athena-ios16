# SPDX-License-Identifier: MIT
"""Generate the init include from three independently validated local files."""
import hashlib
from pathlib import Path
import stat
import sys

NAMES = ("kernel.kc", "kernel/20F66/gpuaddon", "kernel/20F66/gpuaddon.cdhashes")


def generate(folder):
    entries = ['static const struct item gpu_items43g[] = {']
    wanted = set(NAMES) | {"kernel", "kernel/20F66"}
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError("expected a graphics43g directory")
    files = list(folder.rglob("*"))
    if {p.relative_to(folder).as_posix() for p in files} != wanted or any(p.is_symlink() for p in files):
        raise ValueError("unexpected package layout")
    for name in NAMES:
        path = folder / name
        info = path.stat()
        if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1 or not 0 < info.st_size <= (1 << 31):
            raise ValueError("wrong file type, link count or size")
        digest = hashlib.sha256()
        with path.open("rb") as f:
            for chunk in iter(lambda: f.read(262144), b""):
                digest.update(chunk)
        octets = ",".join(str(x) for x in digest.digest())
        entries.append('    {GROOT43 "/%s",%dLL, {%s}},' % (name, info.st_size, octets))
    entries.append("};")
    return "\n".join(entries) + "\n"


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 package_header.py GRAPHICS_DIRECTORY")
    sys.stdout.write(generate(Path(sys.argv[1])))
