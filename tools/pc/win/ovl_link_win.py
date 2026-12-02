#!/usr/bin/env python3
"""tools/pc/ovl_link.py for the Windows build (docs/pc-windows.md): the same overlay link and prefix map, with MinGW-w64's binutils.

    .venv/bin/python tools/pc/win/ovl_link_win.py --tools DIR --id st01 --elf build/us/ovl/st01.elf --out build/win/ovl/st01.o OBJ.o [...]

`--tools DIR` is the MinGW binutils directory with the unprefixed names (`<prefix>/usr/x86_64-w64-mingw32/bin`: ld, nm, objcopy). Everything
else is ovl_link.py's: the output rule, `ld -r`, the map (each defined global, each undefined reference to a function of the overlay's own
ELF, prefixed `<id>__`), `objcopy --redefine-syms`. Only the object's symbol table is read differently: the objects are PE/COFF, which
pyelftools cannot read, so `nm -g --format=posix` lists them (U = undefined; every other type, a common symbol too, is defined). Exit codes
as ovl_link.py's.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import ovl_link  # noqa: E402


def coff_symbols(tools, path):
    """(defined, undefined) global names of a COFF object, as ovl_link.object_symbols returns them for an ELF one."""
    r = subprocess.run([str(Path(tools) / "nm"), "-g", "--format=posix", str(path)], capture_output=True, text=True)
    if r.returncode:
        raise ovl_link.LinkError(f"nm {path}: {r.stderr.strip()[:300]}")
    defs, undefs = set(), set()
    for line in r.stdout.splitlines():
        parts = line.split()
        if len(parts) < 2 or line.endswith(":"):
            continue
        (undefs if parts[1] == "U" else defs).add(parts[0])
    return defs, undefs - defs


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if len(argv) < 2 or argv[0] != "--tools":
        print("usage: ovl_link_win.py --tools DIR <ovl_link.py arguments>", file=sys.stderr)
        return 2
    tools, rest = argv[1], argv[2:]
    real_run = ovl_link.run
    merged = {}

    def run(cmd, what):
        if cmd[0] in ("ld", "objcopy"):
            cmd = [str(Path(tools) / cmd[0]), *cmd[1:]]
            if cmd[1] == "-r":
                merged["path"] = cmd[3]
        return real_run(cmd, what)

    def object_symbols(data, label="<object>"):
        return coff_symbols(tools, merged.get("path", label))

    ovl_link.run = run
    ovl_link.object_symbols = object_symbols
    return ovl_link.main(rest)


if __name__ == "__main__":
    sys.exit(main())
