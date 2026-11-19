#!/usr/bin/env python3
"""Would a compiler setting match a function? A read-only probe (gate D1 evidence; docs/compiler.md, "Current settings").

Usage: settingprobe.py FUNC [--unit NAME] [--body FILE] [--matrix default] [--pairs] [--collateral LABEL ...]
                       [--only LABEL ...] [--best N] [-j N] [--out DIR] [--list]

FUNC's body (the tree's own, compiled with -DNON_MATCHING; or `--body FILE`, a complete C definition of FUNC that
replaces the tree's definition in a scratch copy of its file) is compiled once per variant of the matrix through the
unit's own pipeline (`gprobe.compile_c` = `configure.cc_stages`, the file's `configure.unit_compiler` settings with one
key changed) and compared with the expected object exactly as `tools/diff.py --nonmatching` compares it
(`diff.diff_function`, relocations resolved through the linked ELF when it is current, else by name).

The default matrix (`--matrix default`, 49 variants; `--list` prints them):
  cur                 the file's own settings (the harness check: must give the tree's known figure)
  G0 G4 G8 G16 G32 G64            -G changed (cc1 and maspsx); one of them repeats `cur`
  O1 O3                           `-O1`, `-O3` instead of the file's `-O2`
  O2+nosched          `-O2 -fno-schedule-insns -fno-schedule-insns2`
  O2+nocse            `-O2 -fno-gcse -fno-expensive-optimizations`
  f:<flag>  x20       the file's opt plus one of FLAGS below (cc1 2.7.2 refuses `-fkeep-static-consts`)
  cc:<ver>/G<g> x12   cc1 2.6.3-psx, 2.7.2-cdk, 2.8.1-psx, each at -G 0, 8, 32, 64
  schar               `-fsigned-char`
  as:<ver> x6         maspsx --aspsx-version 2.21, 2.34, 2.67, 2.79, 2.81, 2.86
That is 1 + 6 + 2 + 2 + 20 + 12 + 1 + 6 = 50 compiles, 49 variants besides `cur`.
`--pairs`: also every unordered pair of the flags cc1 2.7.2 accepts (19 -> 171 pairs) under each of the four cc1s
(the file's own and the three above, at the file's -G): 684 compiles; a pair a cc1 refuses is counted as refused.
`--collateral LABEL ...`: the whole file compiled without -DNON_MATCHING under that variant (any label of the matrix
or `p:<cc>:<flag>+<flag>`), every MATCHING function of the file compared: "N of M broken" (at `cur` it must be 0).
`--only LABEL ...`: just those variants (and `cur`). `-j N` parallel compiles (default 4, at most 8, under nice).
`--best N` (default 5): how many best rows to print. Ranking: differing lines, then score, then |size - expected|.

Output: one line per variant to OUT/<FUNC>.tsv (label, lines, score, built size, expected size, or `refused`), the
`cur` line, the best rows and the counts on stdout. OUT defaults to ~/.cache/mml-tmp/settingprobe/<FUNC>; it may not
be inside the repository. Nothing in src/, build/ or config/ is written; nothing is built.
Exit status: 0 done, 2 error (unknown function, a body without FUNC's definition, `cur` not compiling).
"""
import argparse
import itertools
import os
import re
import shlex
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import decompile  # noqa: E402
import diff  # noqa: E402
import gprobe  # noqa: E402
import m2ctx  # noqa: E402

FLAGS = ["-fno-schedule-insns", "-fno-schedule-insns2", "-fno-expensive-optimizations", "-fno-gcse",
         "-fno-strength-reduce", "-fno-cse-follow-jumps", "-fno-rerun-cse-after-loop", "-fno-caller-saves",
         "-fno-force-mem", "-fno-thread-jumps", "-fno-defer-pop", "-fno-cse-skip-blocks", "-fno-peephole",
         "-fno-function-cse", "-fno-omit-frame-pointer", "-fno-delayed-branch", "-fno-force-addr",
         "-fno-inline-functions", "-fno-common", "-fkeep-static-consts"]
PAIR_FLAGS = [f for f in FLAGS if f != "-fkeep-static-consts"]  # cc1 2.7.2: "Invalid option"
G_VALUES = [0, 4, 8, 16, 32, 64]
ALT_CC1 = ["2.6.3-psx", "2.7.2-cdk", "2.8.1-psx"]
ALT_CC1_G = [0, 8, 32, 64]
ASPSX = ["2.21", "2.34", "2.67", "2.79", "2.81", "2.86"]
COMBOS = {"O2+nosched": "-O2 -fno-schedule-insns -fno-schedule-insns2",
          "O2+nocse": "-O2 -fno-gcse -fno-expensive-optimizations"}


class ProbeError(Exception):
    pass


def with_cc1(comp, version):
    return {**comp, "cc1": {"version": version, "path": f"bin/gcc-{version}/cc1"}}


def matrix(comp):
    """[(label, comp, g)] of the default matrix, `cur` first (see the module docstring)."""
    g0, opt = comp["g"], comp["opt"]
    out = [("cur", comp, g0)]
    out += [(f"G{g}", comp, g) for g in G_VALUES]
    out += [("O1", {**comp, "opt": re.sub(r"-O\d", "-O1", opt)}, g0), ("O3", {**comp, "opt": re.sub(r"-O\d", "-O3", opt)}, g0)]
    out += [(k, {**comp, "opt": v}, g0) for k, v in COMBOS.items()]
    out += [(f"f:{f}", {**comp, "opt": f"{opt} {f}"}, g0) for f in FLAGS]
    out += [(f"cc:{v}/G{g}", with_cc1(comp, v), g) for v in ALT_CC1 for g in ALT_CC1_G]
    out += [("schar", {**comp, "char": "signed"}, g0)]
    out += [(f"as:{a}", {**comp, "aspsx": a}, g0) for a in ASPSX]
    return out


def pairs(comp):
    """[(label, comp, g)]: every unordered pair of PAIR_FLAGS under the file's cc1 and each of ALT_CC1."""
    out = []
    for v in [comp["cc1"]["version"], *ALT_CC1]:
        base = comp if v == comp["cc1"]["version"] else with_cc1(comp, v)
        for a, b in itertools.combinations(PAIR_FLAGS, 2):
            out.append((f"p:{v}:{a}+{b}", {**base, "opt": f"{comp['opt']} {a} {b}"}, comp["g"]))
    return out


def by_label(comp, label):
    for row in matrix(comp) + pairs(comp):
        if row[0] == label:
            return row
    raise ProbeError(f"no variant labelled {label!r} (see --list)")


def splice(text, func, body):
    """`text` with FUNC's one definition (from the start of its header line to its closing brace) replaced by `body`."""
    import formlint
    _, lit, _ = decompile.scan_source(text)
    try:
        found = formlint.find_definition(lit, func)
    except formlint.LintError as e:
        raise ProbeError(str(e)) from e
    if found is None:
        raise ProbeError(f"{func}: no definition in the file to replace")
    start, _, end = found
    line_start = text.rfind("\n", 0, start) + 1
    _, blit, _ = decompile.scan_source(body)
    if formlint.find_definition(blit, func) is None:
        raise ProbeError(f"the body file has no definition of {func}")
    return text[:line_start] + body.rstrip("\n") + text[end + 1:]


def compile_one(unit, comp, g, text, work, name, nonmatching=True):
    src_dir = (ROOT / unit["source"]).parent
    c_file = Path(work) / f"{name}.c"
    c_file.write_text(text, encoding="latin-1")
    out = Path(work) / f"{name}.o"
    extra = ("-iquote", str(src_dir), *((configure.NON_MATCHING_DEFINE,) if nonmatching else ()))
    gprobe.compile_c(ROOT, c_file, comp, g, out, extra)
    return out


def measure(func, unit, obj, elf, original):
    score, n, _, size = diff.diff_function(ROOT, func, obj, ROOT / unit["target"], None, None, False, elf, original)
    built, expected = size if size else (diff.function_table(obj)[func][1],) * 2
    return n, score, built, expected


def rank_key(row):
    _, n, score, built, expected = row
    return (n, score, abs(built - expected))


def collateral(unit, comp, label, text, work, elf, original):
    """(broken, total) MATCHING functions of the file under variant `label`."""
    _, vcomp, g = by_label(comp, label)
    names = gprobe.matching_functions(ROOT, unit["source"], comp)
    obj = compile_one(unit, vcomp, g, text, work, "collateral", nonmatching=False)
    have = diff.function_table(obj)
    broken = 0
    for name in names:
        if name not in have:
            broken += 1
            continue
        n, score, built, expected = measure(name, unit, obj, elf, original)
        broken += bool(n or score or built != expected)
    return broken, len(names)


def probe_one(job):
    """(label, (lines, score, built, expected) or None, error text) of one variant."""
    func, unit, label, vcomp, g, text, work, i, elf, original = job
    try:
        obj = compile_one(unit, vcomp, g, text, work, f"v{i}")
    except gprobe.ProbeError as e:
        return label, None, str(e).splitlines()[-1]
    if func not in diff.function_table(obj):
        return label, None, f"{func} is not in the object (still INCLUDE_ASM? give --body)"
    res = measure(func, unit, obj, elf, original)
    obj.unlink()
    return label, res, None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("func")
    ap.add_argument("--unit")
    ap.add_argument("--body", type=Path)
    ap.add_argument("--matrix", choices=["default"], default="default")
    ap.add_argument("--pairs", action="store_true")
    ap.add_argument("--collateral", nargs="+", default=[], metavar="LABEL")
    ap.add_argument("--only", nargs="+", metavar="LABEL")
    ap.add_argument("--best", type=int, default=5)
    ap.add_argument("-j", type=int, default=4)
    ap.add_argument("--out", type=Path)
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args(argv)
    try:
        return run(args)
    except (ProbeError, diff.DiffError, gprobe.ProbeError, m2ctx.CtxError) as e:
        print(f"settingprobe: error: {e}", file=sys.stderr)
        return 2


def run(args):
    func = args.func
    unit = diff.resolve(ROOT, func, args.unit)
    if not unit["source"]:
        raise ProbeError(f"{unit['name']} has no C source")
    comp = m2ctx.unit_compiler(unit["name"], source=unit["source"])
    rows = matrix(comp) + (pairs(comp) if args.pairs else [])
    if args.only:
        rows = [rows[0]] + [by_label(comp, lab) for lab in args.only if lab != "cur"]
    if not 1 <= args.j <= 8:
        raise ProbeError("-j must be 1..8")
    if args.list:
        for label, vcomp, g in rows:
            print(f"{label}\t{vcomp['cc1']['version']} {vcomp['opt']} -G{g} char={vcomp['char']} aspsx={vcomp['aspsx']}")
        return 0
    out = (args.out or Path.home() / ".cache/mml-tmp/settingprobe" / func).resolve()
    if out == ROOT or ROOT in out.parents:
        raise ProbeError(f"--out {out} is inside the repository: scratch output only")
    out.mkdir(parents=True, exist_ok=True)
    text = (ROOT / unit["source"]).read_text(encoding="latin-1")
    if args.body:
        text = splice(text, func, args.body.read_text(encoding="latin-1"))
    elf, original, by_name = diff.diff_elf(ROOT, unit, refuse_stale=False)
    print(f"settingprobe: {func} ({unit['name']}, {unit['source']}): {comp['cc1']['version']} {comp['opt']} -G{comp['g']}"
          f"; body: {args.body or 'tree (-DNON_MATCHING)'}; relocations {'by name' if by_name else 'through the linked ELF'}")
    results, refused = [], []
    with tempfile.TemporaryDirectory(dir=out) as work:
        jobs = [(func, unit, label, vcomp, g, text, work, i, elf, original) for i, (label, vcomp, g) in enumerate(rows)]
        if args.j == 1:
            done = map(probe_one, jobs)
        else:
            from concurrent.futures import ProcessPoolExecutor
            pool = ProcessPoolExecutor(args.j, initializer=os.nice, initargs=(10,))
            done = pool.map(probe_one, jobs, chunksize=4)
        for label, res, err in done:
            if res is None:
                if label == "cur":
                    raise ProbeError(f"the body does not give {func} at the file's own settings: {err}")
                refused.append(label)
            else:
                results.append((label, *res))
        if args.j != 1:
            pool.shutdown()
        coll = {lab: collateral(unit, comp, lab, text, work, elf, original) for lab in ["cur", *args.collateral]}
    tsv = out / f"{func}.tsv"
    tsv.write_text("label\tlines\tscore\tbuilt\texpected\n" + "".join("\t".join(map(str, r)) + "\n" for r in results)
                   + "".join(f"{lab}\trefused\n" for lab in refused))
    cur = results[0]
    fmt = lambda r: f"{r[0]}: {r[1]} lines, score {r[2]}, {r[3]} / {r[4]} B"  # noqa: E731
    print(f"cur  {fmt(cur)}")
    for r in sorted(results[1:], key=rank_key)[:args.best]:
        print(f"best {fmt(r)}")
    match = [r[0] for r in results if not r[1] and not r[2] and r[3] == r[4]]
    at_or_better = sum(1 for r in results[1:] if rank_key(r) <= rank_key(cur))
    print(f"variants: {len(rows) - 1} besides cur; built {len(results) - 1}, refused {len(refused)}"
          f" ({', '.join(refused) or 'none'}); at cur's figure or better {at_or_better}; matching: {', '.join(match) or 'none'}")
    for lab, (broken, total) in coll.items():
        print(f"collateral {lab}: {broken} of {total} MATCHING functions of the file broken")
    print(f"rows: {tsv}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
