"""Every backdrop layer the program can load, by kind, and every place that changes a layer's record (N10, docs/design-2.0/interpolation.md).

    .venv/bin/python tools/pc/backdrop_census.py [--root DIR]

Reads the split asm of each overlay (asm/us/ovl/*/data), its symbols and the C source; writes no file and prints no tile. A stage has one
table of lists (`*_entry_backdrop_lists` / `_layers`), one list per area entry, eleven layers per list. The table is held against the
source from two sides: each file that calls Backdrop_load_layers names exactly one table and each table is named by such a call; each
file that names an address of the eleven records is in WRITERS below. Anything else, a pointer that leads out of the overlay, a layer
with more tiles than src/pc/features/interp/backdrop.c keeps or a list that cannot be read is an error. Exit 0, or 1 with the reasons.
"""
import argparse
import re
import struct
import sys
from pathlib import Path

RECORDS, SIZE, LAYERS = 0x800BBA90, 0x38, 11
TABLE = re.compile(r"^(\w+_entry_backdrop_(?:lists|layers))\s*=\s*(0x[0-9A-Fa-f]+)", re.M)
LOADER = "Backdrop_load_layers"     # the one game symbol this file names; tests/test_tool_symbols.py holds it against main's symbols
CALL = re.compile(rf"^[ \t]+{LOADER}\(([^;]*)\);", re.M)
WORD = re.compile(r"/\* +[0-9A-Fa-f]+ ([0-9A-Fa-f]{8}) ((?:[0-9A-Fa-f]{2})+) +\*/")
LABEL = re.compile(r"^dlabel ", re.M)
# The files that name a record's address besides the loader's callers: what they do there. Each way is one backdrop.c places.
WRITERS = {
    "src/main/world_draw.c": "the loader, the step and the draw themselves",
    "src/main/actor_math.c": "shows and hides layers",
    "src/ovl/st01/title_screen.c": "the title's layers: shown, hidden and stepped",
    "src/ovl/st02/opening_flight_scene.c": "the opening flight: layers shown, set to a place and to a speed",
    "src/ovl/st02/flight_motion.c": "the opening flight: speeds",
    "src/ovl/st06/intro_cue_steps.c": "layers 1 to 4 shown with a speed, and hidden",
    "src/ovl/st07/attract_demo.c": "the demo's layers: shown, hidden, set to a speed and a place",
    "src/ovl/st15/epilogue.c": "layers shown and hidden",
    "src/ovl/st17/air_battle_timeline.c": "the air battle: speeds, places and brightness",
    "src/ovl/st17/timeline_and_tint_scenes.c": "layers shown and hidden",
    "src/ovl/st1a/main_gate_scenes.c": "layers shown and set to a place",
    "src/ovl/st1a/finale_scene.c": "layers shown and set to a place",
    "src/ovl/st1e/ending_scene.c": "layers shown and hidden",
}


class Wrong(Exception):
    pass


def tile_limit(root):
    m = re.search(r"#define PC_BACKDROP_TILES (\d+)u", (root / "src/pc/features/interp/backdrop.h").read_text())
    if not m:
        raise Wrong("backdrop.h: no PC_BACKDROP_TILES")
    return int(m[1])


def memory(folder):
    """{address: byte} and the label addresses of an overlay's data."""
    out, labels = {}, set()
    for path in sorted(folder.glob("*.s")):
        fresh = False
        for line in path.read_text().splitlines():
            if LABEL.match(line):
                fresh = True
            elif m := WORD.search(line):
                at = int(m[1], 16)
                if fresh:
                    labels.add(at)
                    fresh = False
                for i, b in enumerate(bytes.fromhex(m[2])):
                    out[at + i] = b
    return out, labels


def read(mem, at, form):
    size = struct.calcsize(form)
    try:
        return struct.unpack(form, bytes(mem[at + i] for i in range(size)))
    except KeyError as e:
        raise Wrong(f"{at:08X}: no data there") from e


def stage(mem, labels, table, limit):
    """[(entry, layer, kind)] of one table; its end is the next label."""
    after = [a for a in labels if a > table]
    if table not in labels or not after or (min(after) - table) % 4:
        raise Wrong(f"{table:08X}: no label, or no end")
    out = []
    for entry in range((min(after) - table) // 4):
        (lists,) = read(mem, table + 4 * entry, "<I")
        if not lists:
            continue
        for layer, record in enumerate(read(mem, lists, f"<{LAYERS}I")):
            if not record:
                continue
            h = read(mem, record, "<11H")
            cols, rows = h[1], h[2]
            if not cols or not rows or cols * rows > limit:
                raise Wrong(f"{record:08X}: {cols} x {rows} tiles, backdrop.c keeps {limit}")
            read(mem, record + 32, f"<{cols * rows}I")
            step = h[5] - 0x10000 if h[5] & 0x8000 else h[5]
            way = ("drifts" if h[0] >> 8 else "camera") if h[0] & 1 else "still"
            out.append((entry, layer, dict(way=way, cols=cols, rows=rows, step=step, shown=h[0] >> 1 & 1, slot=h[9] >> 8,
                                           through=h[10] & 0xFF)))
    return out


def source_side(root, tables):
    """The two rules against the source: what is wrong, as text."""
    wrong, named = [], {}
    addresses = {f"D_{a:08X}" for a in range(RECORDS, RECORDS + SIZE * LAYERS)}
    for f in sorted((root / "config").glob("symbols.us*.txt")):
        addresses |= {m[1] for m in re.finditer(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", f.read_text(), re.M)
                      if RECORDS <= int(m[2], 16) < RECORDS + SIZE * LAYERS}
    seen = set()
    for path in sorted((root / "src").rglob("*.c")):
        name = path.relative_to(root).as_posix()
        if name.startswith("src/pc/"):
            continue
        text = path.read_text(errors="replace")
        for call in CALL.findall(text):
            hits = [t for t in tables if re.search(rf"\b{t}\b", call)]
            if len(hits) != 1:
                wrong.append(f"{name}: {LOADER}({call}) names no known table")
            for t in hits:
                named.setdefault(t, set()).add(name)
        if addresses & set(re.findall(r"\w+", text)):
            seen.add(name)
    wrong += [f"{t}: no call loads it" for t in tables if t not in named]
    wrong += [f"{n}: names a backdrop record, not in WRITERS" for n in sorted(seen - set(WRITERS))]
    wrong += [f"{n}: in WRITERS, names no backdrop record" for n in sorted(set(WRITERS) - seen)]
    return wrong


def census(root):
    root = Path(root)
    limit, tables, found, wrong = tile_limit(root), {}, {}, []
    for f in sorted((root / "config").glob("symbols.us.ovl.*.txt")):
        for name, at in TABLE.findall(f.read_text()):
            tables[name] = (f.name.split(".")[3], int(at, 16))
    for name, (ovl, at) in tables.items():
        try:
            found[ovl] = stage(*memory(root / "asm/us/ovl" / ovl / "data"), at, limit)
        except Wrong as e:
            wrong.append(f"{ovl} {name}: {e}")
    return found, wrong + source_side(root, tables)


def lines(found):
    for ovl, layers in sorted(found.items()):
        kinds, most = {}, {}
        for entry, layer, k in layers:
            kinds.setdefault(tuple(k.items()), set()).add((entry, layer))
            most[entry] = most.get(entry, 0) + 1
        yield f"{ovl}: entries with layers {len(most)}, most layers in one {max(most.values(), default=0)}, kinds {len(kinds)}"
        for kind, where in sorted(kinds.items(), key=str):
            k = dict(kind)
            yield (f"  {k['way']} {k['cols']}x{k['rows']} step {k['step']} slot {k['slot']} {'see-through ' if k['through'] else ''}"
                   f"{'shown' if k['shown'] else 'hidden'}: layers {sorted({n for _, n in where})}, entries {len({e for e, _ in where})}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    found, wrong = census(parser.parse_args().root)
    print("\n".join(lines(found)))
    every = [k for layers in found.values() for _, _, k in layers]
    print(f"backdrop_census: {len(found)} tables, {len(every)} layers: " + ", ".join(
        f"{w} {sum(k['way'] == w for k in every)}" for w in ("camera", "drifts", "still"))
        + f"; most tiles {max((k['cols'] * k['rows'] for k in every), default=0)}; {len(WRITERS)} files change them")
    for w in wrong:
        print(f"backdrop_census: FAIL {w}")
    return 1 if wrong or not every else 0


if __name__ == "__main__":
    sys.exit(main())
