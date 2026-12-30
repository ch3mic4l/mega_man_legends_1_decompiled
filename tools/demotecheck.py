#!/usr/bin/env python3
"""The demotion tripwire (m7-demtrip1, user ruling 2026-11-26 "Baseline them"): a lane tip that lowers a function's tier is held
unless a brief of the tip's tasks names that function.

  .venv/bin/python tools/demotecheck.py TIP [--against master | --base REV] [--brief PATH]... [--task ID]... [--tip-id tNNN]
                                            [--find-tip] [--allow NAME]... [--queue mml] [--json] [--repo DIR]

Compares every game function's tier (ASM < FUNCTIONAL < PS1EXACT < FAKEMATCH < MATCHING, `tools/progress.py`'s classifier: `progress.source_tiers`,
the build's cpp with each unit's flags, once as the matching build and once with `-DNON_MATCHING`, FAKEMATCH markers from
`tools/fakematch.py`) at TIP with the merge base of TIP and `--against` (default `master`; `--base REV` names the base itself). Only the
unit C files the range affects are read: a unit whose own `.c` changed, and every unit that includes, directly or through other files, a
changed header (`include/**`, `src/**/*.h`), `.inc.c` fragment or other non-unit file under `src/` (not `src/pc/`). When
`config/compilers.yaml` differs, every source whose effective cpp flags differ between the revisions is read (unit and per-file blocks replace default keys, including the
whole `cpp` block; per-file overrides affect only their file). Which units include a changed file is asked of the preprocessor (`cpp -M` with each unit's flags, matching and `-DNON_MATCHING`) in each revision's own tree, only
when such a file changed (m7-demtrip1fix: a header macro can switch an unchanged unit's `#if` arm). Each side is read from a `git archive`
of that revision's `src/`, `include/` and `config/` in a temporary folder, so no checkout is touched.

Each revision has its own unit index (m7-demtrip1fix): the source -> unit map and each unit's cpp flags come from that revision's
`config/` (`units.us.yaml`, `overlays.us.yaml`, the units' splat yamls' `c` subsegments, `compilers.yaml` with its per-file overrides),
the same inputs configure.py turns into `objdiff.json`; no `objdiff.json` is read. Functions are matched across the revisions by link unit
and name, not by path, so a renamed unit file whose functions keep their tiers is no demotion. A changed game `.c` that is no unit of its
revision and that no unit includes is named on stderr (`not read`), never dropped silently.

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
revision is TIP: the newest open one, from `servbot tip ls --json`; only when none is open the newest closed one, from the slow
`servbot tip ls --all --json`). A lookup that fails or times out is an error (exit 2), never "no tip". A brief that cannot be read is said on stderr and names nothing.

Servbot is asked for the briefs only when a demotion is found. Exit: 0 no unnamed demotion, 1 at least one, 2 an error (a revision,
its unit config, the preprocessor, servbot). Test:
tests/test_demotecheck.py. Hooked into tools/orch/mergetip.sh (the MJS worker checks the lane against the first parent before integration advances).
"""
from branches import integration_branch
import argparse
import json
import os
import re
import subprocess
import sys
import tarfile
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import progress  # noqa: E402  (also puts the project root on the path for configure)
import configure  # noqa: E402
import gitrec  # noqa: E402

YAML_LOADER = getattr(yaml, "CSafeLoader", yaml.SafeLoader)
VERSION = "us"
JOBS = min(16, int(os.environ.get("MJS_CPUS", 16)))                                                # CLAUDE.md: at most 16 jobs

# PS1EXACT ([P21], 2026-12-15) sits between FUNCTIONAL and FAKEMATCH: its PC build is still the FUNCTIONAL C. HANDASM (the
# hand-written assembly tier, tools/handasm.py; TAIL-Q2b 2026-12-16) ranks with FUNCTIONAL: the same source form, only counted apart.
RANK = {"asm": 0, "functional": 1, "handasm": 1, "ps1exact": 2, "fakematch": 3, "matching": 4}
LABEL = {"asm": "ASM", "functional": "FUNCTIONAL", "handasm": "HANDASM", "ps1exact": "PS1EXACT", "fakematch": "FAKEMATCH",
         "matching": "MATCHING", None: "MISSING"}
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


def servbot_json(*args, timeout=60):
    try:
        r = subprocess.run(["servbot", *args, "--json"], capture_output=True, text=True, timeout=timeout)
    except (OSError, subprocess.SubprocessError) as e:
        raise Error(f"servbot {' '.join(args)}: {e}")
    # A missing task supplies no allowances. Keep looking at the other
    # briefs and leave the actual tier decision to the worker.
    if (r.returncode == 2 and len(args) == 2 and args[0] == "show"
            and r.stderr.strip() == f"servbot: no such task: {args[1]}"):
        print(r.stderr.strip(), file=sys.stderr)
        return None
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


def list_tips(queue, *every):
    """The queue's open tips, or with `--all` the closed ones too. That listing took 58 s for 1,400 tips on 2026-12-29 (Servbot works
    out every closed tip's reviews) and grows with each tip: 300 s, the limit the other readers of it have."""
    args = ("tip", "ls", *every, "--queue", queue)
    tips = servbot_json(*args, timeout=300 if every else 60)
    if not isinstance(tips, list) or any(not isinstance(t, dict) or not isinstance(t.get("rev"), str) for t in tips):
        raise Error(f"servbot {' '.join(args)}: not a list of tips")
    return tips


def find_tip(sha, queue):
    """The newest open tip of revision `sha`, else the newest closed one, else None. A merge is of an open tip, so its own briefs decide,
    also when a newer tip of the same revision was dropped or superseded (m7-tiplookup20a; before, that closed one's briefs did)."""
    for every in ((), ("--all",)):
        tips = [t for t in list_tips(queue, *every) if t["rev"] == sha]
        if tips:
            return sorted(tips, key=lambda t: t.get("created") or 0)[-1]
    return None


# --- tiers at a revision ---------------------------------------------------------------------------------------------------------

class Units:
    """One revision's unit index: {source path: (objdiff unit name, link unit)} and each source's cpp flags, from that revision's
    `config/` (read from `tree`, its extracted copy) the way configure.py builds `objdiff.json` and progress.unit_cpp_flags the flags."""

    def __init__(self, tree, version=VERSION):
        self.tree = Path(tree)
        self.index, self.compiler = {}, {}
        cfg = self.load(f"config/units.{version}.yaml")
        links = {n: (u["splat"], u["compiler"]) for n, u in (cfg.get("units") or {}).items()}
        tmpl = cfg.get("overlays")
        if tmpl:
            for inv in (self.load(f"config/overlays.{version}.yaml") or {}).get("units") or []:
                links[inv["id"]] = (tmpl["splat"].format(version=version, id=inv["id"]), tmpl["compiler"])
        for link, (splat, comp) in links.items():
            sp = self.load(splat)
            src_path = (sp.get("options") or {}).get("src_path")
            for name in self.c_segments(sp.get("segments") or [], splat):
                src = f"{src_path}/{name}.c"
                self.index[src] = (f"{link}/{Path(name).name}", link)
                self.compiler[src] = comp
        self.compilers = self.load("config/compilers.yaml")

    def load(self, rel):
        p = self.tree / rel
        try:
            return yaml.load(p.read_text(), YAML_LOADER) or {}
        except OSError:
            raise Error(f"{rel} is missing at this revision")
        except yaml.YAMLError as e:
            raise Error(f"{rel}: {e}")

    @staticmethod
    def c_segments(segs, splat):
        """The names of the `c` subsegments of a splat yaml's segments (list or dict form, nested)."""
        out = []
        for s in segs:
            if isinstance(s, list):
                if len(s) >= 2 and s[1] == "c":
                    if len(s) < 3:
                        raise Error(f"{splat}: a c subsegment without a name ({s})")
                    out.append(str(s[2]))
            elif isinstance(s, dict):
                if s.get("type") == "c":
                    if not s.get("name"):
                        raise Error(f"{splat}: a c subsegment without a name ({s})")
                    out.append(f"{s['dir']}/{s['name']}" if s.get("dir") else str(s["name"]))
                out += Units.c_segments(s.get("subsegments") or [], splat)
        return out

    def __contains__(self, src):
        return src in self.index

    def flags(self, src):
        """progress.unit_cpp_flags for `src`, from this revision's compilers.yaml (its `files:` override on top)."""
        units = self.compilers.get("units") or {}
        name = self.compiler[src]
        if name not in units or "default" not in self.compilers:
            raise Error(f"config/compilers.yaml has no unit '{name}' (or no default block) at this revision")
        comp = {**self.compilers["default"], **units[name]}
        over = (comp.get("files") or {}).get(src)
        if over:
            comp = {**comp, **over}
        return configure.cpp_flags(comp, comp["g"])


def changed_files(base, tip, cwd=ROOT):
    """[(status, base path or None, tip path or None)] under src/ (not src/pc/) and include/ between two revisions, renames followed."""
    out = []
    diff = git("diff", "--name-status", "-z", "-M", base, tip, "--", "src", "include", cwd=cwd).stdout
    for st, _score, a, b in gitrec.name_status(diff):
        if any(p and p.startswith("src/pc/") for p in (a, b)):
            continue
        out.append((st, a if st != "C" else None, b))
    return out


def extract(sha, dest, cwd=ROOT):
    """src/, include/ and config/ of revision `sha` into `dest` (a `git archive`, no checkout)."""
    dest.mkdir(parents=True, exist_ok=True)
    with subprocess.Popen(["git", "archive", sha, "--", "src", "include", "config"], cwd=cwd, stdout=subprocess.PIPE) as p:
        with tarfile.open(fileobj=p.stdout, mode="r|") as tf:
            tf.extractall(dest, filter="data")
        if p.wait():
            raise Error(f"git archive {sha} failed")


def deps(tree, units, src):
    """The tree-relative files the preprocessor reads for unit `src` (both builds: matching and `-DNON_MATCHING`)."""
    out = set()
    for extra in ([], ["-DNON_MATCHING"]):
        cmd = [configure.CPP, *units.flags(src), *extra, "-M", src]
        try:
            r = subprocess.run(cmd, cwd=tree, capture_output=True, text=True)
        except FileNotFoundError:
            raise Error(f"{cmd[0]} not found (apt: cpp-mipsel-linux-gnu, or cpp-12 on Ubuntu 26.04; MML_CPP overrides)")
        if r.returncode:
            raise Error(f"{src}: cpp -M failed: {r.stderr.strip()[:300]}")
        text = r.stdout.replace("\\\n", " ")
        for p in text.split(":", 1)[1].split() if ":" in text else ():
            if not os.path.isabs(p):
                out.add(os.path.normpath(p))
    return out


def includers(tree, units, paths, seen=None):
    """The unit sources of `units` (in revision tree `tree`) whose preprocessing reads one of `paths`. `seen` (a set) gets the
    members of `paths` some unit reads."""
    paths = set(paths)
    if not paths:
        return set()
    srcs = sorted(s for s in units.index if (tree / s).exists())
    out = set()
    with ThreadPoolExecutor(JOBS) as ex:
        for s, d in zip(srcs, ex.map(lambda s: deps(tree, units, s), srcs)):
            hit = d & paths
            if hit:
                out.add(s)
                if seen is not None:
                    seen |= hit
    return out


def tiers_in(tree, sources, units):
    """{(link unit, name): tier} for the unit sources of `units` (paths relative to `tree`, its revision's tree) that exist in it."""
    srcs = sorted(s for s in sources if s in units and (tree / s).exists())

    def one(src):
        try:
            return units.index[src][1], progress.source_tiers(src, units.flags(src), tree, fakematch_tier=True)
        except progress.ScanError as e:
            raise Error(str(e))
    out = {}
    with ThreadPoolExecutor(JOBS) as ex:
        for link, tiers in ex.map(one, srcs):
            for name, tier in tiers.items():
                out[(link, name)] = tier                 # (a static name in two files of one link unit: the later file's, as before)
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


def measure(tip, base, cwd=ROOT, workdir=None, notes=None):
    """Both revisions' tiers of the unit files the range affects -> (pairs as `compare` gives them, unit files read). A range that
    changes nothing under src/ (but src/pc/), include/ or config/compilers.yaml reads nothing. `notes` (a list) gets the changed game
    `.c` files read on neither side (no unit of their revision, included by no unit); they are also said on stderr."""
    files = changed_files(base, tip, cwd)
    flags_changed = bool(git("diff", "--name-only", base, tip, "--", "config/compilers.yaml", cwd=cwd).stdout.strip())
    if not files and not flags_changed:
        return [], 0
    with tempfile.TemporaryDirectory(prefix="demotecheck-", dir=workdir) as tmp:
        tb, tt = Path(tmp) / "base", Path(tmp) / "tip"
        extract(base, tb, cwd)
        extract(tip, tt, cwd)
        ub, ut = Units(tb), Units(tt)
        # a unit's own source changed (on its side, by that side's index); everything else changed is followed through includes
        srcs_b = {a for _, a, _ in files if a and a in ub}
        srcs_t = {b for _, _, b in files if b and b in ut}
        if flags_changed:
            # Compare effective flags, not YAML blocks: an override can shield a file from a changed default,
            # and compiler-only settings (opt, absolute_externs) do not affect preprocessing.
            for src in sorted(ub.index.keys() | ut.index.keys()):
                bf = ub.flags(src) if src in ub else None
                tf = ut.flags(src) if src in ut else None
                if bf != tf:
                    if src in ub:
                        srcs_b.add(src)
                    if src in ut:
                        srcs_t.add(src)
        other = {p for _, a, b in files for p in (a, b) if p and p not in ub and p not in ut}
        included = set()                         # the members of `other` some unit reads, at either revision
        if other:
            srcs_b |= includers(tb, ub, other, included)
            srcs_t |= includers(tt, ut, other, included)
        # a unit read on one side is read on the other too (a function may move between a changed and an unchanged file)
        srcs_b |= {s for s in srcs_t if s in ub}
        srcs_t |= {s for s in srcs_b if s in ut}
        bt = tiers_in(tb, srcs_b, ub)
        tpt = tiers_in(tt, srcs_t, ut)
    for p in sorted(other):
        if p.endswith(".c") and not p.endswith(".inc.c") and p not in included:
            # a .c that is neither a unit nor read by one: the build does not compile it either; said, never silently dropped
            print(f"demotecheck: {p} is no unit at either revision and no unit includes it: not read", file=sys.stderr)
            if notes is not None:
                notes.append(p)
    links = {k[0] for k in bt} | {k[0] for k in tpt}
    pairs = compare(bt, tpt, {l: symbol_addrs(base, l, cwd) for l in links}, {l: symbol_addrs(tip, l, cwd) for l in links})
    return pairs, len(srcs_b | srcs_t)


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
    g.add_argument("--against", default=integration_branch(), help="the base is the merge base of TIP and this revision (default: the configured integration branch)")
    g.add_argument("--base", help="the base revision itself")
    ap.add_argument("--brief", action="append", default=[])
    ap.add_argument("--task", action="append", default=[])
    ap.add_argument("--tip-id")
    ap.add_argument("--find-tip", action="store_true")
    ap.add_argument("--list-named", action="store_true", help="only read brief names for the publisher, one per line")
    ap.add_argument("--allow", action="append", default=[], help="a demotion accepted without a brief line (NAME or unit:NAME)")
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--repo", default=str(ROOT), help="the git repository whose revisions are read (default: this one; tests)")
    a = ap.parse_args(argv)
    repo = Path(a.repo)
    try:
        tip = rev(a.tip, repo)
        if a.list_named:
            _, named = brief_names(a, tip)
            for name in sorted(f"{u}:{n}" if u else n for u, n in named):
                print(name)
            return 0
        base = rev(a.base, repo) if a.base else git("merge-base", tip, rev(a.against, repo), cwd=repo).stdout.strip()
        unread = []
        pairs, nfiles = measure(tip, base, cwd=repo, notes=unread)
        briefs, named = [], set()
        if any(how is None for *_, how in judge(pairs, set(), a.allow)[0]):
            briefs, named = brief_names(a, tip)
        dem, promo = judge(pairs, named, a.allow)
    except Error as e:
        print(f"demotecheck: ERROR {e}")
        return 2
    unnamed = [d for d in dem if d[5] is None]
    if a.json:
        print(json.dumps({"base": base, "tip": tip, "files": nfiles, "promotions": promo, "briefs": briefs, "unread": unread,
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
