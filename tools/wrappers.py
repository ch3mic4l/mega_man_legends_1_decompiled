#!/usr/bin/env python3
"""One-call wrappers in bulk (the per-function loop's cheapest case, docs/PLAN.md section 2.6).

    .venv/bin/python tools/wrappers.py --dry-run [--unit st05/text]     # list candidates, by callee
    ninja && .venv/bin/python tools/wrappers.py --unit st05/text --max 5

A wrapper is a function of exactly 8 instructions in splat's `.s`: the frame (`addiu sp,-0x18`, `sw ra,0x10(sp)`),
one `jal` whose delay slot is a `nop` or the load of one constant into an argument register, the frame's undoing and
`jr ra` / `nop` (or, instead, `v0 = 0` and the frame's undoing in the `jr` delay slot: the C then returns 0). It touches no other register but `ra` and `sp`, so it forwards the other `a0..a3` unchanged and
returns the callee's `v0`: its C is `<ret> f(<args>) { [return] callee(<args>); }` with the callee's own signature
(a constant-loading wrapper drops that parameter and passes the constant).

The signature comes from `config/wrapper_sigs.yaml` (an allow-list: callee, or `<unit>:<callee>` for an
overlay-local function (an overlay's addresses repeat in other overlays) -> `ret`, `args`, `source`, where the
entry says where the signature was established: the callee's own C, or its asm's use of the argument registers and
of `v0` by its callers). A wrapper whose callee is not listed is only reported (`--dry-run` groups them by callee).

For each source file with candidates the tool replaces the wrapper's `INCLUDE_ASM(...)` line with the C, adds the
callee's prototype once after `#include "common.h"` (not when the file itself declares or defines it above; a
declaration in a header is never relied on, since which headers the unit sees and which of their declarations are
active is the compiler's business: a redundant compatible prototype is valid C, a conflicting one fails the build and
the function is reported), builds the unit's object with ninja and checks every function with
`tools/diff.py FUNC --unit UNIT`. A function that is not MATCH is taken out again (the file is rewritten with the
rest, rebuilt, and the survivors are checked again against that new object, until every kept function matches the
final object) and reported; the exit status is then 1. Output: names and addresses only; a failed build prints the
unit, the source, the function names and the path of a log under `build/wrappers/` (the compiler's own text is
kept there, never printed).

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
HEAD = [("addiu", "$sp, $sp, -0x18"), ("sw", "$ra, 0x10($sp)")]
# after the `jal` and its delay slot: undo the frame and return, or return the constant 0 (`return 0;`)
TAILS = {
    False: [("lw", "$ra, 0x10($sp)"), ("addiu", "$sp, $sp, 0x18"), ("jr", "$ra"), ("nop", "")],
    True: [("lw", "$ra, 0x10($sp)"), ("addu", "$v0, $zero, $zero"), ("jr", "$ra"), ("addiu", "$sp, $sp, 0x18")],
}


class WrapperError(Exception):
    """Usage or setup error: exit status 2."""


LI_RE = re.compile(r"\$a([0-3]), \$zero, (-?(?:0x[0-9A-Fa-f]+|\d+))")


def wrapper_callee(s_text):
    """The callee of a wrapper `.s`, or None when the function is not the 8-instruction one-call shape."""
    info = wrapper_info(s_text)
    return info[0] if info else None


def _norm(args):
    return re.sub(r"\s+", " ", args)


def wrapper_info(s_text):
    """(callee, consts, returns_zero) of a wrapper `.s`, or None. `consts` maps an argument register number to the
    constant the `jal`'s delay slot loads into it (`addiu $aN, $zero, IMM`), as written in the asm; a `nop` there
    gives {}. `returns_zero`: the epilogue returns the constant 0 instead of the callee's `v0`."""
    insns = [m.groups() for m in map(INSN_RE.search, s_text.splitlines()) if m]
    if len(insns) != 8:
        return None
    if any(_norm(a) != w[1] or o != w[0] for (o, a), w in zip(insns[:2], HEAD)):
        return None
    op, callee = insns[2]
    if op != "jal" or not re.fullmatch(r"\w+", callee):
        return None
    consts = {}
    dop, dargs = insns[3]
    if dop == "addiu":
        m = LI_RE.fullmatch(_norm(dargs))
        if not m:
            return None
        consts[int(m.group(1))] = m.group(2)
    elif dop != "nop":
        return None
    for ret0, tail in TAILS.items():
        if all(o == w[0] and _norm(a) == w[1] for (o, a), w in zip(insns[4:], tail)):
            return callee, consts, ret0
    return None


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
            info = wrapper_info(s.read_text())
            if info:
                cands.append({"source": src, "unit": u["name"], "object": u["object"], "func": m.group(2),
                              "folder": m.group(1), "callee": info[0], "consts": info[1], "ret0": info[2]})
    return cands


def signature(name, sig):
    """`ret name(type argN, ...)` of a wrapper or of its callee's prototype."""
    params = ", ".join(f"{ty}{'' if ty.endswith('*') else ' '}arg{i}" for i, ty in enumerate(sig["args"]))
    ret = sig["ret"]
    return f"{ret}{'' if ret.endswith('*') else ' '}{name}({params or 'void'})"


def wrapper_sig(sig, consts, ret0=False):
    """The wrapper's own signature: the callee's, without trailing arguments the wrapper loads itself (a constant
    loaded into an argument register below a forwarded one leaves its parameter unused); `s32` when it returns 0."""
    fwd = [i for i in range(len(sig["args"])) if i not in consts]
    return {"ret": "s32" if ret0 else sig["ret"], "args": sig["args"][:(max(fwd) + 1) if fwd else 0]}


def wrapper_c(func, callee, sig, consts=None, ret0=False):
    consts = consts or {}
    call_args = ", ".join(str(consts[i]) if i in consts else f"arg{i}" for i in range(len(sig["args"])))
    body = f"    {'return ' if sig['ret'] != 'void' and not ret0 else ''}{callee}({call_args});\n"
    if ret0:
        body += "    return 0;\n"
    return f"{signature(func, wrapper_sig(sig, consts, ret0))} {{\n{body}}}\n"


def prototype(callee, sig):
    return signature(callee, sig) + ";\n"


def strip_comments(text):
    """`text` with C comments replaced by spaces of the same length (newlines kept), so offsets stay valid."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


def declared_before(text, callee, pos):
    """Whether the C text before `pos` already declares or defines `callee` (comments ignored)."""
    pat = re.compile(rf"^[A-Za-z_][\w \t\*]*\b{callee}\s*\(", re.M)
    return any(m.start() < pos for m in pat.finditer(strip_comments(text)))


def apply(root, text, cands, sigs):
    """`text` with each candidate's INCLUDE_ASM line made C, and the prototypes missing: the new text."""
    for c in cands:
        sig = lookup(sigs, c["unit"], c["callee"])
        line = f'INCLUDE_ASM("{c["folder"]}", {c["func"]});\n'
        if text.count(line) != 1:
            raise WrapperError(f"{c['source']}: {c['func']}'s INCLUDE_ASM line is not there exactly once")
        pos = text.index(line)
        need = not declared_before(text, c["callee"], pos)
        text = text.replace(line, wrapper_c(c["func"], c["callee"], sig, c.get("consts"), c.get("ret0", False)))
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


MAX_NAMES = 10


def names(funcs):
    """At most MAX_NAMES function names for a message."""
    funcs = list(funcs)
    return ", ".join(funcs[:MAX_NAMES]) + (f" and {len(funcs) - MAX_NAMES} more" if len(funcs) > MAX_NAMES else "")


def save_log(root, unit, log):
    """Keep a failed build's compiler text under build/wrappers/ (ignored by git); return its path relative to `root`."""
    rel = Path("build/wrappers") / (re.sub(r"[^\w.-]", "_", unit) + ".log")
    (Path(root) / rel).parent.mkdir(parents=True, exist_ok=True)
    (Path(root) / rel).write_text(log)
    return rel


def convert_file(root, src, cands, sigs, build=ninja_build, matches=diff_matches):
    """Convert one file's candidates and keep the ones that match: (kept, rejected) function names.

    Build, diff, take out what fails, and repeat on the smaller set until the object built from exactly the kept
    functions has every one of them MATCH (taking one out changes the final object, so the survivors are checked
    again). A failing build never prints the compiler's text: the error names the unit, the file and the functions,
    and the path of the log (the log of the last build that failed)."""
    path = Path(root) / src
    original = path.read_text()
    unit = cands[0]["unit"]
    rejected = []

    def write_build(keep):
        path.write_text(apply(root, original, keep, sigs) if keep else original)
        ok, log = build(root, cands[0]["object"])
        return ok, ("" if ok else str(save_log(root, unit, log)))

    try:
        keep = list(cands)
        while True:
            ok, log = write_build(keep)
            if not ok:
                if not keep:
                    raise WrapperError(f"{unit} ({src}): the unmodified file does not build; log: {log}")
                # a failed build does not say which function: try each alone
                good = [c for c in keep if write_build([c])[0]]
                if not good and len(keep) > 1:
                    raise WrapperError(f"{unit} ({src}): build failed with each of {names(c['func'] for c in keep)} "
                                       f"alone; log: {log}")
                if len(good) == len(keep):
                    raise WrapperError(f"{unit} ({src}): build failed with {names(c['func'] for c in keep)} together, "
                                       f"not alone; log: {log}")
                rejected += [c["func"] for c in keep if c not in good]
                keep = good
                continue
            bad = [c for c in keep if not matches(root, c["func"], c["unit"])]
            if not bad:
                break
            rejected += [c["func"] for c in bad]
            keep = [c for c in keep if c not in bad]
    except BaseException:
        path.write_text(original)
        raise
    return [c["func"] for c in keep], rejected


def select(cands, sigs, max_total=None, per_unit=None):
    """The candidates with a listed callee, cut by --per-unit and --max."""
    out, per = [], collections.Counter()
    for c in cands:
        sig = lookup(sigs, c["unit"], c["callee"])
        if not sig or any(r >= len(sig["args"]) for r in c.get("consts", {})):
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
