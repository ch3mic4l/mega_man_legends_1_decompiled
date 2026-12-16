#!/usr/bin/env python3
"""Check gensyms' PS1 ELF inputs for data names at different addresses; no PC build.

Usage: .venv/bin/python tools/dataclash.py [--version us]
Exit 0: no clashes (one summary line); 1: every conflicting name, address and
unit listed, or malformed ELF; 2: missing/unreadable input or command-line error.
Only symbol metadata is read. Classification is gen_syms.data_symbols' own.
"""
import argparse
import sys
from concurrent.futures import ProcessPoolExecutor
from itertools import repeat
from multiprocessing import get_context
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import configure_pc  # noqa: E402
import gen_syms  # noqa: E402


def check(root, elf):
    """Return all clash diagnostics and the number of ELF inputs."""
    paths = configure_pc.data_elfs(root, elf)
    named = gen_syms.named_data(root)
    locations = {}
    # Bound the symbol-only scan to four workers; no compilation or PC objects.
    # Avoid a forkserver listener in pymp-* during interpreter teardown.
    with ProcessPoolExecutor(max_workers=4, mp_context=get_context("spawn")) as pool:
        tables = pool.map(gen_syms.data_symbols, (root / path for path in paths), repeat(named), chunksize=4)
        for path, (data, _) in zip(paths, tables):
            unit = Path(path).stem
            for name, (addr, _) in data.items():
                locations.setdefault(name, {}).setdefault(addr, []).append(unit)
    clashes = []
    for name, addresses in sorted(locations.items()):
        if len(addresses) > 1:
            where = ", ".join(f"0x{addr:08X} ({', '.join(units)})" for addr, units in sorted(addresses.items()))
            clashes.append(f"{name}: {where}")
    return clashes, len(paths)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--version", default="us", help="PS1 build version (default: us)")
    args = ap.parse_args(argv)
    try:
        clashes, count = check(ROOT, f"build/{args.version}/main.elf")
    except gen_syms.GenError as exc:
        print(f"dataclash: {exc}", file=sys.stderr)
        return exc.code
    for clash in clashes:
        print(f"dataclash: {clash}", file=sys.stderr)
    print(f"dataclash: {len(clashes)} clashes in {count} ELFs", file=sys.stderr)
    return int(bool(clashes))


if __name__ == "__main__":
    sys.exit(main())
