#!/usr/bin/env python3
"""Inspect loaded collision records, not traversability or evaluated sloping floors.

stage_collision.py RAM SCRATCH --rect ADDRESS [--bounds X0 X1 Z0 Z1]

Inputs are private PC snapshots (2 MiB ps1ram and at least 0x50 scratch bytes).
The rectangle is four bytes (map x/z, width/height), followed by a map pointer.
Cell/chain/box/part layouts follow Map_ground_height in collide_moji_hud.c. Flat map
tiles are omitted; signed world bounds are raw wrapped sums. Part types retain
their footprint and slope encodings: bounds alone do not establish a route.
Print derived addresses and geometry as JSON; never commit snapshots or output.
"""
import argparse
import json
import struct
from pathlib import Path


def signed(n):
    return (n + 0x8000) % 0x10000 - 0x8000


def decode(ram, scratch, rect, bounds=None):
    if len(ram) != 0x200000 or len(scratch) < 0x50:
        raise ValueError("need 2 MiB RAM and at least 0x50 scratch bytes")

    def read(addr, fmt):
        off = addr & 0x1FFFFFFF  # cached/uncached/KUSEG RAM aliases
        size = struct.calcsize("<" + fmt)
        if off + size > len(ram):
            raise ValueError(f"record outside RAM: {addr:#x}")
        return struct.unpack_from("<" + fmt, ram, off)

    mx, mz, width, height, table = read(rect, "4BI")
    base = struct.unpack_from("<I", scratch, 0x4C)[0]
    rows, seen = [], set()
    for index in range(width * height):
        tile, = read(table + 2 * index, "h")
        if tile <= 0:
            continue
        cell = base + tile * 12
        x, y, z, flags, chain = read(cell, "4HI")
        entry, = read((chain & 0xFFFFFF) + (4 if flags & 0xFFF else 8), "I")
        for _ in range(len(ram) // 16):
            x0, x1, z0, z1, parts, count = read(entry, "4HIi")
            if not parts:
                break
            if not 0 < count <= len(ram) // 8:
                raise ValueError(f"invalid part count at {entry:#x}: {count}")
            box = tuple(map(signed, (x + x0, x + x1, z + z0, z + z1)))
            selected = bounds is None or (box[0] <= bounds[1] and box[1] >= bounds[0]
                                          and box[2] <= bounds[3] and box[3] >= bounds[2])
            if selected:
                ps = []
                for i in range(count):
                    y0, y1, typ, flag = read(parts + i * 8, "4H")
                    ps.append((signed(y + y0), signed(y + y1), typ, flag))
                key = box, tuple(ps)
                if key not in seen:
                    seen.add(key)
                    rows.append(dict(cell=cell, tile=tile, box=box, address=entry, parts_address=parts, parts=ps))
            entry += 16
        else:
            raise ValueError("unterminated box list")
    return dict(map=table, cells=base, bounds=(mx * 512 - 32768, mz * 512 - 32768, width, height), boxes=rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ram", type=Path)
    ap.add_argument("scratch", type=Path)
    ap.add_argument("--rect", required=True, type=lambda s: int(s, 0))
    ap.add_argument("--bounds", nargs=4, type=int)
    a = ap.parse_args()
    try:
        print(json.dumps(decode(a.ram.read_bytes(), a.scratch.read_bytes(), a.rect, a.bounds), indent=2))
    except (OSError, ValueError) as e:
        ap.exit(2, f"stage-collision: {e}\n")


if __name__ == "__main__":
    main()
