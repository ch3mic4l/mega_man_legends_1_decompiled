#!/usr/bin/env python3
"""The demotion tripwire (m7-demtrip1, user ruling 2026-11-26 "Baseline them"): a lane tip that lowers a function's tier is held
unless a brief of the tip's tasks names that function.

  .venv/bin/python tools/demotecheck.py TIP [--against master | --base REV] [--brief PATH]... [--task ID]... [--tip-id tNNN]
                                            [--find-tip] [--allow NAME]... [--queue mml] [--json] [--repo DIR]

Compares every game function's tier (ASM < FUNCTIONAL < FAKEMATCH < MATCHING, `tools/progress.py`'s classifier: `progress.source_tiers`,
the build's cpp with each unit's flags, once as the matching build and once with `-DNON_MATCHING`, FAKEMATCH markers from
`tools/fakematch.py`) at TIP with the merge base of TIP and `--against` (default `master`; `--base REV` names the base itself). Only the
unit C files the range changes are read (a unit whose own `.c` changed, or that `#include`s a changed `.inc.c`); each side is read from
a `git archive` of that revision's `src/` and `include/` in a temporary folder, so no checkout is touched. The unit list and cpp flags come
from this checkout (`objdiff.json`, written by `make`; `config/`). A header change alone is not followed (headers hold no counted
definitions).

A function renamed in the range is paired by address: its link unit's symbols file (`config/symbols.us.<unit>.txt` or
`config/symbols.us.ovl.<unit>.txt`) at each revision, or the address in a default `func_XXXXXXXX` name. A function C defined at the base
and found at neither name at the tip is `MISSING` (counted like a demotion).

Printed: one line per function whose tier went down, `DEMOTED unit:name FROM -> TO` (`(named)` when a brief names it, `(allowed)` for
`--allow`), then one summary line `demotecheck: N demotion(s), M not named (BASE..TIP, K unit file(s) read)` with the unnamed ones' names.
Promotions are counted in the summary line only.

Named means: a brief line that starts (after list marks, `>`, `*` and spaces) with the word `Demote` (`Demote:`, `Demote`, `Demotes`,
`Demoted`; case-sensitive) and holds the function's name: bare (any unit) or `unit:name` (that unit only); the base or the tip name of a
renamed function. The format: `docs/lane-rules-functions.md`, "Naming a demotion in a brief". Briefs: `--brief PATH`; `--task ID` (its
`brief` from `servbot show ID --json`); `--tip-id tNNN` (every task and fix of that tip, `servbot tip show`); `--find-tip` (the tip whose
revision is TIP, open or closed, from `servbot tip ls --all --json`). A brief that cannot be read is said on stderr and names nothing.

Servbot is asked for the briefs only when a demotion is found. Exit: 0 no unnamed demotion, 1 at least one, 2 an error (a revision,
objdiff.json, the preprocessor, servbot). Test:
tests/test_demotecheck.py. Hooked into tools/orch/mergetip.sh (before the merge: a tip with an unnamed demotion is held, see there).
"""
import argparse
import json
import re
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import progress  # noqa: E402  (also puts the project root on the path for configure)

RANK = {"asm": 0, "functional": 1, "fakematch": 2, "matching": 3}
LABEL = {"asm": "ASM", "functional": "FUNCTIONAL", "fakematch": "FAKEMATCH", "matching": "MATCHING", None: "MISSING"}
DEMOTE_LINE_RE = re.compile(r"^[\s>*\-+]*(?:\d+[.)]\s*)?\**Demote(?:s|d)?\b")
NAME_RE = re.compile(r"\b(?:([A-Za-z_]\w*):)?([A-Za-z_]\w*)\b")
DEFAULT_RE = re.compile(r"^func_([0-9A-Fa-f]{8})$")
SYM_RE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")


class Error(Exception):
    pass


def git(*args, cwd=ROOT, check=True):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    if check and r.returncode:
        raise Error(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r


def rev(name, cwd=ROOT):
    r = git("rev-parse", "--verify", "-q", f"{name}^{{commit}}", cwd=cwd, check=False)
    if r.returncode:
        raise Error(f"{name} names no commit")
    return r.stdout.strip()


# --- briefs ----------------------------------------------------------------------------------------------------------------------

def demote_names(text):
    """{(unit or None, name)} named by the `Demote` lines of a brief's text."""
    out = set()
    for line in text.splitlines():
        m = DEMOTE_LINE_RE.match(line)
        if not m:
            continue
        for unit, name in NAME_RE.findall(line[m.end():]):
            out.add((unit or None, name))
    return out


def is_named(named, unit, names):
    return any((None, n) in named or (unit, n) in named for n in names)


def servbot_json(*args):
    try:
        r = subprocess.run(["servbot", *args, "--json"], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError) as e:
        raise Error(f"servbot {' '.join(args)}: {e}")
    if r.returncode:
        raise Error(f"servbot {' '.join(args)}: {(r.stderr or r.stdout).strip()[:200]}")
    try:
        return json.loads(r.stdout)
    except ValueError:
        raise Error(f"servbot {' '.join(args)}: not JSON")


def task_brief(task):
    d = servbot_json("show", task)
    return ((d or {}).get("task") or {}).get("brief")


def tip_tasks(tip):
    return list(tip.get("tasks") or []) + list(tip.get("fixes") or [])


def find_tip(sha, queue):
    tips = [t for t in servbot_json("tip", "ls", "--all", "--queue", queue) if t.get("rev") == sha]
    return sorted(tips, key=lambda t: t.get("created") or 0)[-1] if tips else None


# --- tiers at a revision ---------------------------------------------------------------------------------------------------------

def unit_index(project=ROOT):
    """{source path: (objdiff unit name, link unit)} from this checkout's objdiff.json."""
    try:
        units = progress.load_units(project)
    except SystemExit as e:
        raise Error(str(e))
    return {u["source"]: (u["name"], u["name"].split("/")[0]) for u in units}


def changed_files(base, tip, cwd=ROOT):
    """[(status, base path or None, tip path or None)] under src/ (not src/pc/) between two revisions, renames followed."""
    out = []
    for line in git("diff", "--name-status", "-M", base, tip, "--", "src", cwd=cwd).stdout.splitlines():
        parts = line.split("\t")
        st = parts[0][0]
        if st == "R" or st == "C":
            a, b = parts[1], parts[2]
        elif st == "A":
            a, b = None, parts[1]
        elif st == "D":
            a, b = parts[1], None
        else:
            a = b = parts[1]
        if any(p and p.startswith("src/pc/") for p in (a, b)):
            continue
        out.append((st, a if st != "C" else None, b))
    return out


def extract(sha, dest, cwd=ROOT):
    """src/ and include/ of revision `sha` into `dest` (a `git archive`, no checkout)."""
    dest.mkdir(parents=True, exist_ok=True)
    with subprocess.Popen(["git", "archive", sha, "--", "src", "include"], cwd=cwd, stdout=subprocess.PIPE) as p:
        with tarfile.open(fileobj=p.stdout, mode="r|") as tf:
            tf.extractall(dest, filter="data")
        if p.wait():
            raise Error(f"git archive {sha} failed")


def includers(tree, inc_paths):
    """The unit sources under `tree` whose text #includes one of `inc_paths` (by basename)."""
    names = {Path(p).name for p in inc_paths}
    if not names:
        return set()
    pat = re.compile(r'#\s*include\s*"([^"]+)"')
    out = set()
    for c in (tree / "src").rglob("*.c"):
        rel = c.relative_to(tree).as_posix()
        if rel.startswith("src/pc/") or rel.endswith(".inc.c"):
            continue
        try:
            if any(Path(m).name in names for m in pat.findall(c.read_text(errors="replace"))):
                out.add(rel)
        except OSError:
            pass
    return out


def tiers_in(tree, sources, units):
    """{(link unit, name): tier} for the unit sources (paths relative to `tree`) that exist in it."""
    out = {}
    for src in sorted(sources):
        if not (tree / src).exists() or src not in units:
            continue
        uname, link = units[src]
        try:
            tiers = progress.source_tiers(src, progress.unit_cpp_flags(uname, src), tree, fakematch_tier=True)
        except progress.ScanError as e:
            raise Error(str(e))
        for name, tier in tiers.items():
            out[(link, name)] = tier
    return out


def symbol_addrs(sha, link, cwd=ROOT):
    """{name: address} of a link unit's game symbols file at `sha` (empty when there is none)."""
    for p in (f"config/symbols.us.{link}.txt", f"config/symbols.us.ovl.{link}.txt"):
        r = git("show", f"{sha}:{p}", cwd=cwd, check=False)
        if r.returncode == 0:
            out = {}
            for line in r.stdout.splitlines():
                m = SYM_RE.match(line)
                if m:
                    out[m.group(1)] = int(m.group(2), 16)
            return out
    return {}


def address(name, syms):
    m = DEFAULT_RE.match(name)
    return int(m.group(1), 16) if m else syms.get(name)


# --- the comparison --------------------------------------------------------------------------------------------------------------

def compare(base_tiers, tip_tiers, base_syms=None, tip_syms=None):
    """[(link, base name, tip name or None, base tier, tip tier or None)] for every function C defined or INCLUDE_ASM'd at the base,
    paired with the tip by name, else by address (`*_syms`: {link: {name: address}})."""
    base_syms, tip_syms = base_syms or {}, tip_syms or {}
    by_addr = {}
    for (link, name) in tip_tiers:
        if (link, name) not in base_tiers:
            a = address(name, tip_syms.get(link, {}))
            if a is not None:
                by_addr[(link, a)] = name
    out = []
    for (link, name), bt in sorted(base_tiers.items()):
        if (link, name) in tip_tiers:
            out.append((link, name, name, bt, tip_tiers[(link, name)]))
            continue
        a = address(name, base_syms.get(link, {}))
        new = by_addr.get((link, a)) if a is not None else None
        out.append((link, name, new, bt, tip_tiers.get((link, new)) if new else None))
    return out


def judge(pairs, named, allow=()):
    """(demotions [(link, base name, tip name, from, to, 'named' | 'allowed' | None)], promotions count)."""
    dem, promo = [], 0
    allow = set(allow)
    for link, bname, tname, bt, tt in pairs:
        if tt is None and bt == "asm":
            continue                                     # an asm function gone from a changed file is no demotion (the build says)
        r_from, r_to = RANK[bt], RANK[tt] if tt else -1
        if r_to > r_from:
            promo += 1
        if r_to >= r_from:
            continue
        names = {bname} | ({tname} if tname else set())
        how = "named" if is_named(named, link, names) else "allowed" if names & allow or {f"{link}:{n}" for n in names} & allow else None
        dem.append((link, bname, tname, bt, tt, how))
    return dem, promo


def measure(tip, base, cwd=ROOT, units=None, workdir=None):
    """Both revisions' tiers of the unit files the range changes -> (pairs as `compare` gives them, unit files read). A range that
    changes nothing under src/ (but src/pc/) reads nothing, not even objdiff.json."""
    files = changed_files(base, tip, cwd)
    if not files:
        return [], 0
    units = units if units is not None else unit_index(cwd)
    with tempfile.TemporaryDirectory(prefix="demotecheck-", dir=workdir) as tmp:
        tb, tt = Path(tmp) / "base", Path(tmp) / "tip"
        extract(base, tb, cwd)
        extract(tip, tt, cwd)
        inc = [p for _, a, b in files for p in (a, b) if p and p.endswith(".inc.c")]
        srcs_b = {a for _, a, _ in files if a and a.endswith(".c") and not a.endswith(".inc.c")} | includers(tb, inc)
        srcs_t = {b for _, _, b in files if b and b.endswith(".c") and not b.endswith(".inc.c")} | includers(tt, inc)
        # a unit read on one side is read on the other too (a function may move between a changed and an unchanged file)
        srcs = srcs_b | srcs_t
        bt = tiers_in(tb, srcs, units)
        tpt = tiers_in(tt, srcs, units)
    links = {k[0] for k in bt} | {k[0] for k in tpt}
    pairs = compare(bt, tpt, {l: symbol_addrs(base, l, cwd) for l in links}, {l: symbol_addrs(tip, l, cwd) for l in links})
    return pairs, len({s for s in srcs if s in units})


def brief_names(a, tip):
    """(the briefs read, {(unit, name)} their `Demote` lines name) for the options; Servbot is asked only here."""
    tasks = list(a.task)
    if a.tip_id:
        tasks += tip_tasks(servbot_json("tip", "show", a.tip_id))
    if a.find_tip:
        t = find_tip(tip, a.queue)
        if t:
            print(f"demotecheck: tip {t['id']} ({t.get('lane')}) tasks {', '.join(tip_tasks(t)) or 'none'}", file=sys.stderr)
            tasks += tip_tasks(t)
        else:
            print(f"demotecheck: no Servbot tip has revision {tip[:10]}; no brief names a demotion", file=sys.stderr)
    briefs = list(a.brief)
    for task in dict.fromkeys(tasks):
        b = task_brief(task)
        if b:
            briefs.append(b)
        else:
            print(f"demotecheck: task {task} has no brief in Servbot", file=sys.stderr)
    named = set()
    for b in briefs:
        try:
            named |= demote_names(Path(b).read_text(errors="replace"))
        except OSError as e:
            print(f"demotecheck: brief {b} unreadable ({e.strerror}); it names nothing", file=sys.stderr)
    return briefs, named


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tip")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--against", default="master", help="the base is the merge base of TIP and this revision (default master)")
    g.add_argument("--base", help="the base revision itself")
    ap.add_argument("--brief", action="append", default=[])
    ap.add_argument("--task", action="append", default=[])
    ap.add_argument("--tip-id")
    ap.add_argument("--find-tip", action="store_true")
    ap.add_argument("--allow", action="append", default=[], help="a demotion accepted without a brief line (NAME or unit:NAME)")
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--repo", default=str(ROOT), help="the checkout whose git and objdiff.json are read (default: this one; tests)")
    a = ap.parse_args(argv)
    repo = Path(a.repo)
    try:
        tip = rev(a.tip, repo)
        base = rev(a.base, repo) if a.base else git("merge-base", tip, rev(a.against, repo), cwd=repo).stdout.strip()
        pairs, nfiles = measure(tip, base, cwd=repo)
        briefs, named = [], set()
        if any(how is None for *_, how in judge(pairs, set(), a.allow)[0]):
            briefs, named = brief_names(a, tip)
        dem, promo = judge(pairs, named, a.allow)
    except Error as e:
        print(f"demotecheck: ERROR {e}")
        return 2
    unnamed = [d for d in dem if d[5] is None]
    if a.json:
        print(json.dumps({"base": base, "tip": tip, "files": nfiles, "promotions": promo, "briefs": briefs,
                          "demotions": [{"unit": l, "name": b, "tip_name": t, "from": f, "to": to, "how": h}
                                        for l, b, t, f, to, h in dem]}, indent=1))
    else:
        for l, b, t, f, to, h in dem:
            ren = f" (now {t})" if t and t != b else ""
            print(f"DEMOTED {l}:{b}{ren} {LABEL[f]} -> {LABEL[to]}" + (f" ({h})" if h else ""))
        tail = (": " + ", ".join(f"{l}:{b}" for l, b, *_ in unnamed)) if unnamed else ""
        print(f"demotecheck: {len(dem)} demotion(s), {len(unnamed)} not named, {promo} promotion(s) "
              f"({base[:10]}..{tip[:10]}, {nfiles} unit file(s) read){tail}")
    return 1 if unnamed else 0


if __name__ == "__main__":
    sys.exit(main())
