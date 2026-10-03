#!/usr/bin/env python3
"""One-call wrappers in bulk (the per-function loop's cheapest case, docs/PLAN.md section 2.6).

    .venv/bin/python tools/wrappers.py --dry-run [--unit st05/text]     # list candidates, by callee
    ninja && .venv/bin/python tools/wrappers.py --unit st05/text --max 5

A wrapper is a function of exactly 8 instructions in splat's `.s`: the frame (`addiu sp,-0x18`, `sw ra,0x10(sp)`),
one `jal` with its `nop` delay slot, the frame's undoing and `jr ra` / `nop`. It touches no register but `ra` and
`sp`, so it forwards `a0..a3` unchanged and returns the callee's `v0`: its C is
`<ret> f(<args>) { [return] callee(<args>); }` with the callee's own signature.

The signature comes from `config/wrapper_sigs.yaml` (an allow-list: callee, or `<unit>:<callee>` for an
overlay-local function (an overlay's addresses repeat in other overlays) -> `ret`, `args`, `source`, where the
entry says where the signature was established: the callee's own C, or its asm's use of the argument registers and
of `v0` by its callers). A wrapper whose callee is not listed is only reported (`--dry-run` groups them by callee).

For each source file with candidates the tool replaces the wrapper's `INCLUDE_ASM(...)` line with the C, adds the
callee's prototype once after `#include "common.h"` (not when the file declares or defines it above, or a header
under `include/` declares it), builds the unit's object with ninja and checks every function with
`tools/diff.py FUNC --unit UNIT`. A function that is not MATCH is taken out again (the file is rewritten with the
rest) and reported; the exit status is then 1. Output: names and addresses only.

Usage: wrappers.py [--dry-run] [--unit NAME ...] [--max N] [--per-unit N] [--sigs FILE]
  --unit NAME   only this unit (as in objdiff.json: `st05/text`, `main/game_80043F34`; repeatable)
  --max N       convert at most N functions in all (default: no limit)
  --per-unit N  at most N per unit (the commit size rule is 5 per unit)
  --dry-run     list, change nothing
Exit status: 0 done (or listed), 1 some converted function did not match (reverted), 2 usage or setup error.
"""
import argparse
import collections
import json
import re
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
SIGS = Path("config/wrapper_sigs.yaml")

INCLUDE_ASM_RE = re.compile(r'^INCLUDE_ASM\("([^"]+)",\s*(\w+)\);[ \t]*$', re.M)
INSN_RE = re.compile(r"/\*\s*[0-9A-Fa-f]+\s+[0-9A-Fa-f]{8}\s+[0-9A-Fa-f]{8}\s*\*/\s+(\S+)\s*(.*?)\s*$")
SHAPE = [
    ("addiu", "$sp, $sp, -0x18"),
    ("sw", "$ra, 0x10($sp)"),
    ("jal", None),
    ("nop", ""),
    ("lw", "$ra, 0x10($sp)"),
    ("addiu", "$sp, $sp, 0x18"),
    ("jr", "$ra"),
    ("nop", ""),
]


class WrapperError(Exception):
    """Usage or setup error: exit status 2."""


def wrapper_callee(s_text):
    """The callee of a wrapper `.s`, or None when the function is not the 8-instruction one-call shape."""
    insns = [m.groups() for m in map(INSN_RE.search, s_text.splitlines()) if m]
    if len(insns) != len(SHAPE):
        return None
    callee = None
    for (op, args), (want_op, want_args) in zip(insns, SHAPE):
        if op != want_op:
            return None
        if want_args is None:
            if not re.fullmatch(r"\w+", args):
                return None
            callee = args
        elif re.sub(r"\s+", " ", args) != want_args:
            return None
    return callee


def load_sigs(root, path=SIGS):
    p = Path(root) / path
    if not p.is_file():
        raise WrapperError(f"{p} not found")
    data = yaml.safe_load(p.read_text()) or {}
    sigs = {}
    for name, e in (data.get("callees") or {}).items():
        if not isinstance(e, dict) or not {"ret", "args", "source"} <= set(e):
            raise WrapperError(f"{p}: entry {name} needs ret, args, source")
        if not isinstance(e["args"], list) or not all(isinstance(a, str) for a in e["args"]):
            raise WrapperError(f"{p}: entry {name}: args must be a list of C types")
        if not str(e["source"]).strip():
            raise WrapperError(f"{p}: entry {name}: source must say where the signature comes from")
        sigs[name] = {"ret": e["ret"], "args": e["args"], "source": e["source"]}
    return sigs


def lookup(sigs, unit, callee):
    """The allow-list entry of `callee` as called from `unit`: a unit-scoped `<unit>:<callee>` entry first (an
    overlay-local function: the same address is a different function in another overlay), else the plain name."""
    return sigs.get(f"{unit}:{callee}") or sigs.get(callee)


def load_units(root):
    """{source path: unit name, object path} from objdiff.json."""
    path = Path(root) / "objdiff.json"
    if not path.is_file():
        raise WrapperError(f"{path} not found: run `make`")
    out = {}
    for u in json.loads(path.read_text())["units"]:
        src = u.get("metadata", {}).get("source_path")
        if src:
            out[src] = {"name": u["name"], "object": u["base_path"]}
    return out


def find_candidates(root, units, only=()):
    """Every INCLUDE_ASM'd wrapper: dicts source, unit, object, func, folder, callee (in file order)."""
    cands = []
    for src, u in sorted(units.items()):
        if only and u["name"] not in only:
            continue
        f = Path(root) / src
        if not f.is_file():
            continue
        for m in INCLUDE_ASM_RE.finditer(f.read_text()):
            s = Path(root) / m.group(1) / f"{m.group(2)}.s"
            if not s.is_file():
                continue
            callee = wrapper_callee(s.read_text())
            if callee:
                cands.append({"source": src, "unit": u["name"], "object": u["object"], "func": m.group(2),
                              "folder": m.group(1), "callee": callee})
    return cands


def signature(name, sig):
    """`ret name(type argN, ...)` of a wrapper or of its callee's prototype."""
    params = ", ".join(f"{ty}{'' if ty.endswith('*') else ' '}arg{i}" for i, ty in enumerate(sig["args"]))
    ret = sig["ret"]
    return f"{ret}{'' if ret.endswith('*') else ' '}{name}({params or 'void'})"


def wrapper_c(func, callee, sig):
    fwd = ", ".join(f"arg{i}" for i in range(len(sig["args"])))
    call = f"{callee}({fwd});"
    if sig["ret"] != "void":
        call = "return " + call
    return f"{signature(func, sig)} {{\n    {call}\n}}\n"


def prototype(callee, sig):
    return signature(callee, sig) + ";\n"


def declared_before(text, callee, pos):
    """Whether the C text before `pos` already declares or defines `callee`."""
    pat = re.compile(rf"^[A-Za-z_][\w \t\*]*\b{callee}\s*\(", re.M)
    return any(m.start() < pos for m in pat.finditer(text))


def header_declares(root, callee):
    pat = re.compile(rf"^[A-Za-z_][\w \t\*]*\b{callee}\s*\(", re.M)
    inc = Path(root) / "include"
    return inc.is_dir() and any(pat.search(h.read_text()) for h in sorted(inc.rglob("*.h")))


def apply(root, text, cands, sigs):
    """`text` with each candidate's INCLUDE_ASM line made C, and the prototypes missing: the new text."""
    for c in cands:
        sig = lookup(sigs, c["unit"], c["callee"])
        line = f'INCLUDE_ASM("{c["folder"]}", {c["func"]});\n'
        if text.count(line) != 1:
            raise WrapperError(f"{c['source']}: {c['func']}'s INCLUDE_ASM line is not there exactly once")
        pos = text.index(line)
        need = not declared_before(text, c["callee"], pos) and not header_declares(root, c["callee"])
        text = text.replace(line, wrapper_c(c["func"], c["callee"], sig))
        if need:
            inc = '#include "common.h"\n'
            if inc not in text:
                raise WrapperError(f"{c['source']}: no `#include \"common.h\"` to put the prototype after")
            text = text.replace(inc, inc + "\n" + prototype(c["callee"], sig), 1)
    return text


def ninja_build(root, obj):
    r = subprocess.run(["nice", "-n", "10", "ninja", "-j8", obj], cwd=root, capture_output=True, text=True)
    return r.returncode == 0, (r.stdout + r.stderr)


def diff_matches(root, func, unit):
    r = subprocess.run([sys.executable, "tools/diff.py", func, "--unit", unit], cwd=root,
                       capture_output=True, text=True)
    return r.returncode == 0


def convert_file(root, src, cands, sigs, build=ninja_build, matches=diff_matches):
    """Convert one file's candidates and keep the ones that match: (kept, rejected) function names."""
    path = Path(root) / src
    original = path.read_text()
    rejected = []

    def write_build(keep):
        path.write_text(apply(root, original, keep, sigs) if keep else original)
        return build(root, cands[0]["object"])

    try:
        keep = list(cands)
        ok, log = write_build(keep)
        if not ok:
            # a failed build does not say which function: try each alone
            good = [c for c in keep if write_build([c])[0]]
            if not good and len(keep) > 1:
                raise WrapperError(f"{src}: build failed with every function alone:\n{log[-1500:]}")
            rejected += [c["func"] for c in keep if c not in good]
            keep = good
            ok, log = write_build(keep)
            if not ok:
                raise WrapperError(f"{src}: build failed:\n{log[-1500:]}")
        bad = [c for c in keep if not matches(root, c["func"], c["unit"])]
        if bad:
            rejected += [c["func"] for c in bad]
            keep = [c for c in keep if c not in bad]
            ok, log = write_build(keep)
            if not ok:
                raise WrapperError(f"{src}: build failed after reverting {rejected}:\n{log[-1500:]}")
    except BaseException:
        path.write_text(original)
        raise
    return [c["func"] for c in keep], rejected


def select(cands, sigs, max_total=None, per_unit=None):
    """The candidates with a listed callee, cut by --per-unit and --max."""
    out, per = [], collections.Counter()
    for c in cands:
        if not lookup(sigs, c["unit"], c["callee"]):
            continue
        if per_unit is not None and per[c["unit"]] >= per_unit:
            continue
        if max_total is not None and len(out) >= max_total:
            break
        per[c["unit"]] += 1
        out.append(c)
    return out


def report_dry(cands, sigs, out):
    listed = [c for c in cands if lookup(sigs, c["unit"], c["callee"])]
    other = [c for c in cands if not lookup(sigs, c["unit"], c["callee"])]
    print(f"wrappers: {len(cands)} candidates, {len(listed)} with a listed callee, {len(other)} without", file=out)
    for title, group in (("listed", listed), ("not listed", other)):
        by = collections.Counter(f"{c['unit']}:{c['callee']}" if f"{c['unit']}:{c['callee']}" in sigs else c["callee"]
                                 for c in group)
        for callee, n in sorted(by.items(), key=lambda kv: (-kv[1], kv[0])):
            print(f"  {title}: {callee} x{n}", file=out)
    by_unit = collections.defaultdict(list)
    for c in listed:
        by_unit[c["unit"]].append(c["func"])
    for unit, funcs in sorted(by_unit.items()):
        print(f"  {unit}: {len(funcs)}: {', '.join(funcs)}", file=out)


def main(argv=None, root=ROOT, build=ninja_build, matches=diff_matches, out=None):
    ap = argparse.ArgumentParser(description="One-call wrappers in bulk")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--unit", action="append", default=[])
    ap.add_argument("--max", type=int)
    ap.add_argument("--per-unit", type=int)
    ap.add_argument("--sigs", default=str(SIGS))
    args = ap.parse_args(argv)
    out = out or sys.stdout
    try:
        sigs = load_sigs(root, args.sigs)
        units = load_units(root)
        cands = find_candidates(root, units, set(args.unit))
        if args.unit:
            known = {u["name"] for u in units.values()}
            for n in args.unit:
                if n not in known:
                    raise WrapperError(f"unknown unit {n}")
        if args.dry_run:
            report_dry(cands, sigs, out)
            return 0
        chosen = select(cands, sigs, args.max, args.per_unit)
        by_file = collections.defaultdict(list)
        for c in chosen:
            by_file[c["source"]].append(c)
        status = 0
        for src, group in by_file.items():
            kept, rejected = convert_file(root, src, group, sigs, build, matches)
            print(f"{group[0]['unit']}: {len(kept)} converted: {', '.join(kept)}", file=out)
            if rejected:
                status = 1
                print(f"{group[0]['unit']}: REVERTED (not MATCH or not building): {', '.join(rejected)}", file=out)
        print(f"wrappers: {sum(len(g) for g in by_file.values())} tried", file=out)
        return status
    except WrapperError as e:
        print(f"wrappers: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
