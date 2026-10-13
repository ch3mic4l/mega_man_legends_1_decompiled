#!/usr/bin/env python3
"""Families of overlay functions with identical asm, and what is left to convert in each.

A **family** is the set of functions that `tools/dupes.py` hashes equal (opcodes with every relocation-sensitive field masked: jal targets,
lui immediates, the lo half of a hi/lo pair, gp-relative offsets), non-trivial (more than 4 words), in any unit (`main`, `logo`, the overlays).
dupes.py calls a piece *uncertain* when its boundaries are doubtful; this tool keeps the pieces whose only doubt is an unresolved indirect jump
(the functions with a `switch`) and drops the rest. A member whose size differs from its `nonmatching NAME, 0xSIZE` header in the asm is
dropped too (a heuristic cut that is not the function the source names).

Within a family all members have the same **symbol shape**: the symbols the masked fields stand for (`%hi/%lo(SYM)`, `jal SYM`, `jtbl_` labels),
in order, with equal symbols in equal positions. Members with the very same symbol list (`verbatim`) take one C body unchanged; the others
need the symbols renamed position by position (a copy of `D_8011DE98` in one overlay is `D_80115ADC` in another).

State of a member (from `src/ovl/<unit>/*.c`): `ASM` (an `INCLUDE_ASM` line), `FUNCTIONAL` (INCLUDE_ASM in the `#else` of `#ifdef NON_MATCHING`), `MATCHING`
(a C definition), `MAIN` (main or LOGO: not scanned), `UNKNOWN` (a piece that no function of the source names: `func_<ADDR>`, or the name in the unit's symbols file).

Usage:
    tools/families.py [--summary] [--json FILE] [--exclude UNIT,...] [--min-copies N]

`--summary` (default) prints the counts: families by number of ASM copies and size, split into the families that have a C member (an application:
the C is there, only the copies are left) and those that are all ASM (a match, then an application). `--json FILE` writes every family: its size, the members
(unit, file, function, state, symbols) and the class. `--exclude` leaves units out of the *target* copies (st00, the play path's overlay, by default
in the swarm's use). The output holds names, addresses, sizes and counts only (docs/legal.md).
"""
import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))

SYM = re.compile(r"(?:%hi|%lo)\((\w+)\)|\bjal\s+(\w+)|\b(jtbl_\w+)")
# a function is `func_<ADDR>` until it is named (docs/naming.md): every pattern takes any identifier, the address comes from the symbol files
ASM_LINE = re.compile(r'^INCLUDE_ASM\("([^"]*)",\s*([A-Za-z_]\w*)\);')
C_DEF = re.compile(r"^[A-Za-z][^;{}\n=]*?\b([A-Za-z_]\w*)\([^;{}]*\)\s*\{", re.M)
NOT_A_NAME = {"if", "for", "while", "switch", "return", "sizeof", "else", "do"}
HEADER = re.compile(r"^nonmatching ([A-Za-z_]\w*), 0x([0-9A-Fa-f]+)", re.M)
SIZE_BUCKETS = (("<128", 128), ("128-255", 256), ("256-599", 600), ("600-999", 1000), ("1000+", 1 << 30))
# (label, exclusive upper limit): a count n falls in the first row with n < limit
COPY_BUCKETS = (("1", 2), ("2", 3), ("3", 4), ("4-5", 6), ("6-9", 10), ("10+", 1 << 30))


def scan_source(text: str) -> dict:
    """{function: (state, asm_dir_or_None)} for one C file: INCLUDE_ASM lines (FUNCTIONAL when in the `#else` of `#ifdef NON_MATCHING`) and C definitions."""
    out, stack = {}, []
    for ln in text.splitlines():
        s = ln.strip()
        if s.startswith("#if"):
            stack.append("NM" if re.match(r"#ifdef\s+NON_MATCHING", s) else "o")
        elif s.startswith("#else") and stack and stack[-1] == "NM":
            stack[-1] = "NM_else"
        elif s.startswith("#endif") and stack:
            stack.pop()
        m = ASM_LINE.match(ln)
        if m:
            out[m.group(2)] = ("FUNCTIONAL" if "NM_else" in stack else "ASM", m.group(1))
    for m in C_DEF.finditer(text):
        if m.group(1) not in NOT_A_NAME:
            out.setdefault(m.group(1), ("MATCHING", None))
    return out


def unit_names(root: Path) -> dict:
    """{(unit, address): name} of the functions the unit's own symbols file names (`config/symbols.us.ovl.<unit>.txt`, `type:func`); an
    unnamed function is `func_<ADDR>`. main and LOGO have their files too (`main`, `logo`)."""
    import symfile
    out = {}
    for p in sorted(Path(root).glob("config/symbols.us.*.txt")):
        parts = p.name[len("symbols.us."):-len(".txt")].split(".")
        if "psyq" in parts:
            continue
        unit = parts[1] if parts[0] == "ovl" and len(parts) == 2 else parts[0]
        for name, (addr, is_func) in symfile.parse(p.read_text()).items():
            if is_func:
                out[(unit, addr)] = name
    return out


def scan_sources(root: Path) -> dict:
    """{(unit, function): {"file": stem, "state": ..., "asmdir": ...}} over src/ovl/*/*.c."""
    out = {}
    for p in sorted(Path(root).glob("src/ovl/*/*.c")):
        for fn, (state, d) in scan_source(p.read_text()).items():
            out[(p.parent.name, fn)] = {"file": p.stem, "state": state, "asmdir": d}
    return out


def function_asm(root: Path, unit: str, name: str, asmdir: str | None = None) -> str | None:
    """The function's asm text: its own .s (the INCLUDE_ASM directory, then any nonmatchings directory), else its body in the full-file disassembly of
    `make expected` (`expected/split/<unit>/asm/*.s`, one per C file whatever its name, which also holds the functions that are C now)."""
    root = Path(root)
    cands = [root / asmdir / f"{name}.s"] if asmdir else []
    cands += sorted((root / "asm/us/ovl" / unit / "nonmatchings").glob(f"*/{name}.s"))
    for c in cands:
        if c.is_file():
            return c.read_text()
    for p in sorted((root / "expected/split" / unit / "asm").glob("*.s")):
        m = re.search(r"^glabel %s\n(.*?)^endlabel %s" % (name, name), p.read_text(), re.M | re.S)
        if m:
            return m.group(1)
    return None


def symbol_sequence(asm: str) -> list:
    """The symbols of a function's asm, in order: every %hi/%lo operand, jal target and jtbl_ label of an instruction line."""
    seq = []
    for ln in asm.splitlines():
        if "*/" not in ln:
            continue
        for m in SYM.finditer(ln.split("*/", 1)[1]):
            seq.append(m.group(1) or m.group(2) or m.group(3))
    return seq


def shape(seq: list) -> tuple:
    idx = {}
    return tuple(idx.setdefault(s, len(idx)) for s in seq)


def asm_size(asm: str, name: str) -> int | None:
    m = HEADER.search(asm or "")
    return int(m.group(2), 16) if m and m.group(1) == name else None


def build_families(funcs: list, sources: dict, root: Path, asm_of=function_asm, names: dict | None = None) -> list:
    """Families (>= 2 non-trivial members with equal masked-asm hashes) from dupes.Func pieces. Each is {"size", "members": [{unit, name, state, file, size,
    syms, jtbl}]}. Sorted by (copies desc, size desc). `asm_of(root, unit, name, asmdir)` is injectable for tests; `names` is `unit_names`
    ({(unit, address): name}): a piece whose function has a name in its symbols file is looked up under that name, else as `func_<ADDR>`."""
    names = names or {}
    by_hash = collections.defaultdict(list)
    for f in funcs:
        if f.trivial or (not f.certain and set(f.uncertain_reasons) != {"indirect_dispatch"}):
            continue
        by_hash[f.exact_hash].append(f)
    fams = []
    for members in by_hash.values():
        if len(members) < 2:
            continue
        ms = []
        for f in members:
            name = names.get((f.unit, f.start), f"func_{f.start:08X}")
            if f.unit in ("main", "logo"):
                ms.append({"unit": f.unit, "name": name, "state": "MAIN", "file": None, "size": f.size, "syms": None, "jtbl": False})
                continue
            meta = sources.get((f.unit, name))
            if meta is None:
                ms.append({"unit": f.unit, "name": name, "state": "UNKNOWN", "file": None, "size": f.size, "syms": None, "jtbl": False})
                continue
            asm = asm_of(root, f.unit, name, meta["asmdir"])
            if asm is None:
                continue                                  # no asm to take the symbols from
            sz = asm_size(asm, name)
            if sz is not None and sz != f.size:
                continue                                  # the piece is not the function the source names
            ms.append({"unit": f.unit, "name": name, "state": meta["state"], "file": meta["file"], "size": f.size,
                       "syms": symbol_sequence(asm), "jtbl": "jtbl_" in asm and not re.search(r"^dlabel jtbl_", asm, re.M)})
        if len(ms) >= 2:
            fams.append({"size": members[0].size, "members": ms})
    fams.sort(key=lambda fam: (-len(fam["members"]), -fam["size"], fam["members"][0]["unit"], fam["members"][0]["name"]))
    return fams


def classify(fam: dict, exclude=()) -> dict:
    """Adds `shape_ok`, `verbatim`, `cls` and `targets` to a family: the ASM copies outside `exclude` (and not FUNCTIONAL, MAIN or UNKNOWN).
    cls: `apply` = a MATCHING member exists (only copies are left), `match` = all ASM (convert one, then apply), `done` = no ASM target left."""
    ms = [m for m in fam["members"] if m["state"] not in ("MAIN", "UNKNOWN") and m["syms"] is not None]
    shapes = {shape(m["syms"]) for m in ms}
    fam["shape_ok"] = len(shapes) <= 1
    fam["verbatim"] = len({tuple(m["syms"]) for m in ms}) <= 1
    fam["targets"] = [m for m in ms if m["state"] == "ASM" and m["unit"] not in exclude]
    has_c = any(m["state"] == "MATCHING" for m in ms)
    fam["cls"] = "done" if not fam["targets"] else "apply" if has_c else "match"
    return fam


def bucket(value: int, table) -> str:
    return next(name for name, limit in table if value < limit or limit == 1 << 30)


def summary(fams: list, exclude=(), min_copies: int = 2) -> str:
    fams = [classify(f, exclude) for f in fams]
    out = [f"families: {len(fams)} (functions of equal masked asm, non-trivial), shape consistent in {sum(1 for f in fams if f['shape_ok'])}",
           f"excluded target units: {', '.join(exclude) or 'none'}"]
    for cls, title in (("match", "all ASM (match one, apply the rest)"), ("apply", "with a MATCHING member (apply)")):
        sel = [f for f in fams if f["cls"] == cls and len(f["targets"]) >= (1 if cls == "apply" else min_copies)]
        tab = collections.defaultdict(lambda: [0, 0, 0])
        for f in sel:
            t = tab[(bucket(len(f["targets"]), COPY_BUCKETS), bucket(f["size"], SIZE_BUCKETS))]
            t[0] += 1
            t[1] += len(f["targets"])
            t[2] += len(f["targets"]) * f["size"]
        out.append(f"\n{title}: {len(sel)} families, {sum(len(f['targets']) for f in sel)} copies, {sum(len(f['targets']) * f['size'] for f in sel)} bytes")
        out.append("copies  " + "".join(f"{n:>22}" for n, _ in SIZE_BUCKETS) + "   (families/copies/bytes)")
        for cn, _ in COPY_BUCKETS:
            if cn == "1" and not any(tab[(cn, sn)][0] for sn, _ in SIZE_BUCKETS):
                continue                                  # the one-copy row only shows where it has families (apply families)
            out.append(f"{cn:7} " + "".join(f"{'/'.join(map(str, tab[(cn, sn)])):>22}" for sn, _ in SIZE_BUCKETS))
    return "\n".join(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--summary", action="store_true", help="print the counts (default)")
    ap.add_argument("--json", metavar="FILE", help="write every family")
    ap.add_argument("--exclude", default="", help="comma-separated units left out of the target copies")
    ap.add_argument("--min-copies", type=int, default=2, help="all-ASM families below this many target copies are left out of the summary")
    args = ap.parse_args(argv)
    import dupes
    blobs, _ = dupes.gather_blobs("us")
    funcs = dupes.build_functions(blobs)
    exclude = tuple(u for u in args.exclude.split(",") if u)
    fams = [classify(f, exclude) for f in build_families(funcs, scan_sources(ROOT), ROOT, names=unit_names(ROOT))]
    if args.json:
        Path(args.json).write_text(json.dumps(fams, indent=0))
        print(f"wrote {args.json}: {len(fams)} families")
    if args.summary or not args.json:
        print(summary(fams, exclude, args.min_copies))
    return 0


if __name__ == "__main__":
    sys.exit(main())
