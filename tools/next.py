#!/usr/bin/env python3
"""Pick the next functions to decompile: the best still-`INCLUDE_ASM` functions of a segment, ranked
(docs/PLAN.md section 2.6, the first step of the per-function loop).

    tools/next.py [--segment main|logo|ovl-stage|ovl-shl|ovl-sup|<unit>] [-n N] [--explain] [--json] [--all]
                  [--rung boot|title|menu|stage-load|stage [--fncov FILE]]

Candidates are the functions that `tools/progress.py` classifies ASM (spliced by `INCLUDE_ASM`, not
FUNCTIONAL, not MATCHING), for the units of the segment: a progress category, or one unit (`main/game`, `st05/title_intro_raid_scenes`),
or all units of one link unit (`st05`, `main`). The default segment is `main`.

## Blocked functions (excluded unless --all)

Some functions cannot match in the C file they live in yet (docs/rodata.md). This is read from the function's own
splat `.s` (`migrate_rodata_to_functions`: its jump tables and strings sit in it), not from a list:

- **a jump table at 4 mod 8** relative to the start of its own C object's `.rodata`: cc1's `.align 3` puts the table
  of a C function at 0 mod 8 of that object, so the function must sit in a file whose `.rodata` start has the same
  parity as the original's. The minimal T8 split (13 `src/main/game*.c` files, docs/rodata.md) is done, so this
  now only blocks a function whose table is still at 4 mod 8 of its own file;
- **a string or const blob in its own `.s`, in a `-G` unit** (main, -G32): cc1 emits a C function's strings before
  everything else of the file's `.rodata`, ahead of every `INCLUDE_RODATA` blob and jump table, while the original has
  them behind the data that precedes them. So it is blocked when an `INCLUDE_RODATA` blob **of the same C file** sits
  at a lower address (the string would land ahead of it); with no blob below, it is allowed. The blobs are the
  live `INCLUDE_RODATA("folder", D_<addr>);` invocations of the unit's own source (read from the preprocessor's
  output: not a commented-out one), so each file sees only its own. Define the
  blob in C as well (or split the file) to lift the block. At `-G0` (LOGO, overlays) rodata is in source order and
  this never applies.

## Hard functions (excluded unless --all)

`docs/hard.md` (and the split `docs/hard/hard-m7-*.md` and legacy `docs/hard-*.md`) log the functions that already spent their time box without matching (CLAUDE.md, "Per-function
loop"), one `### func_XXXXXXXX (`src/<unit>.c`, ...)` heading each, under a `##` section per segment. A function with
such a heading is left out of the ranking, marked `HARD` under `--all` (and `hard` in `--json`). Only headings are read
(outside code fences), never free text that mentions a function. The C file named in backticks in the heading's
parentheses scopes the entry to that unit; a heading with no path matches the name in every unit (overlays share
names across units, so give the path). Remove the heading when the function matches or is worth another attempt.

Overlays keep their jump tables in the unit's data `.s`, not in the function's; a function that uses one
(`jtbl_*` it does not define) is not blocked but pays the `foreign_jtbl` penalty (docs/rodata.md, decompile.py).

## Score

`score = sum(WEIGHTS[f] * factor[f])`, every factor in 0..1 (`foreign_jtbl` is 0 or 1 with a negative weight). The
weights and the shape constants are at the top of this file, one place to tune. Higher is better.

  size      1 / (1 + instructions / SIZE_HALF_INSNS): smaller first
  leaf      1 if the function calls nothing (no `jal`, `jalr`, tail `j`)
  callees   the fraction of its game callees that are already C (MATCHING or FUNCTIONAL): callees in its own unit
            and, for an overlay, in main. Library and unknown callees do not count; no game callees = 1
  callers   n / (n + CALLERS_SAT), n = the callers in the still-ASM functions of the segment (C callers are
            not scanned, and neither are other segments' callers: an overlay calling a main function is not seen)
  dupes     n / (n + DUPES_SAT), n = the other copies of the function (tools/dupes.py, exact match, cross-unit or
            within the unit). The heuristic pieces of dupes.py are mapped to the function by start address; a
            function with no piece at its address gets 0 and the factor is off (with a note) if dupes cannot run
  roadmap   the tier from `config/roadmap.us.yaml` (format in that file): (tiers - tier) / (tiers - 1); no rule = 0.5
  tu        1 / (functions still ASM in its C file): finishing a translation unit
  foreign_jtbl   overlay function using a jump table of the data `.s`

The dupes result is cached in `build/us/next/dupes.json`, keyed by the inputs' size and mtime (dupes.py takes
~8 s); `--refresh-dupes` recomputes it, `--no-dupes` skips the factor. Output holds function names, addresses, sizes and
scores only, never asm (docs/legal.md).

Options:
  -n N            how many to list (default 10)
  --explain       one more line per function: every factor as value*weight
  --json          machine-readable output
  --all           also list the blocked and hard functions (after the others, marked BLOCKED with the reason / HARD)
  --rung NAME     only the functions the game enters up to that rung of the function-coverage run (`tools/pc/redux_fncov.py
                  --json`, default file build/pc/fncov/default.json, `--fncov FILE`; rungs are cumulative: `title` includes `boot`).
                  The ranking is the same, only the candidate set shrinks, so the decomp lane works the PC's ladder
                  (docs/pc-port/closure.md, "Closure"). Main only: the JSON lists names, not which overlay a name belongs to
                  (overlay names repeat), so an overlay segment is refused
  --roadmap FILE  another roadmap config (default config/roadmap.us.yaml)
  --no-dupes, --refresh-dupes
"""
import argparse
import dataclasses
import fnmatch
import hashlib
import inspect
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402  (puts tools/ on the path)
import progress  # noqa: E402
import yaml  # noqa: E402

# --- tunables (the one place) ---------------------------------------------------------------------

WEIGHTS = {"size": 3.0, "leaf": 1.0, "callees": 2.0, "callers": 1.5, "dupes": 2.0, "roadmap": 3.0,
           "tu": 1.0, "foreign_jtbl": -1.0}
SIZE_HALF_INSNS = 24        # a function of this many instructions gets size factor 0.5
CALLERS_SAT = 4             # this many callers = factor 0.5
DUPES_SAT = 4               # this many other copies = factor 0.5
ROADMAP_NEUTRAL = 0.5       # no rule for the function
DEFAULT_ROADMAP = "config/roadmap.us.yaml"
DEFAULT_FNCOV = "build/pc/fncov/default.json"
HARD_DOC = "docs/hard.md"
DUPES_CACHE = "build/us/next/dupes.json"
DUPES_VERSION = 1           # bump when the cached format changes
DONE_TIERS = ("matching", "functional")
SEGMENTS = progress.CATEGORIES


class NextError(Exception):
    """A usage or environment problem: exit status 2."""


# --- reading a function's .s ------------------------------------------------------------------------

INSN_RE = re.compile(r"^\s*/\*\s*[0-9A-Fa-f]+\s+([0-9A-Fa-f]{8})\s+[0-9A-Fa-f]{8}\s*\*/\s+([A-Za-z_][\w.]*)\s*(.*)$")
ROD_ADDR_RE = re.compile(r"^\s*/\*\s*[0-9A-Fa-f]+\s+([0-9A-Fa-f]{8})\b")
SECTION_RE = re.compile(r"^\s*\.section\s+(\S+)")
DLABEL_RE = re.compile(r"^\s*dlabel\s+(\w+)")
JTBL_USE_RE = re.compile(r"\bjtbl_[0-9A-Fa-f]{8}\b")
HEX_TAIL_RE = re.compile(r"_([0-9A-Fa-f]{8})$")


@dataclasses.dataclass
class AsmInfo:
    addr: int | None = None                 # vram of the first instruction
    insns: int = 0
    callees: tuple = ()                     # distinct `jal`/tail-`j` symbols, in order
    indirect_call: bool = False             # a `jalr`
    jtbls: tuple = ()                       # ((symbol, vram), ...) defined in its own rodata
    data: tuple = ()                        # ((symbol, vram), ...) other rodata it defines: strings, blobs
    foreign_jtbls: tuple = ()               # `jtbl_*` symbols it uses but does not define

    @property
    def leaf(self):
        return not self.callees and not self.indirect_call


def parse_asm(text, name=None):
    """AsmInfo for one splat function `.s`: instruction count, calls, rodata it defines, jump tables it uses."""
    info = AsmInfo()
    section, label, label_addr = None, None, None
    callees, jtbls, data, used = [], [], [], []
    labels = []                                     # (kind, symbol) in the order defined
    addr_of = {}
    for line in text.split("\n"):
        m = SECTION_RE.match(line)
        if m:
            section = m.group(1)
            continue
        if section == ".rodata":
            m = DLABEL_RE.match(line)
            if m:
                label = m.group(1)
                labels.append(label)
                addr_of[label] = None
                continue
            m = ROD_ADDR_RE.match(line)
            if m and label is not None and addr_of[label] is None:
                addr_of[label] = int(m.group(1), 16)
            continue
        m = INSN_RE.match(line)
        if not m or m.group(2).startswith("."):
            continue
        if section not in (".text", None):
            continue
        vram, op, rest = int(m.group(1), 16), m.group(2).lower(), m.group(3)
        if info.addr is None:
            info.addr = vram
        info.insns += 1
        used += JTBL_USE_RE.findall(rest)
        sym = re.split(r"[\s,#]", rest.strip(), maxsplit=1)[0] if rest.strip() else ""
        if op in ("jal", "j") and sym and not sym.startswith(".") and sym != name and sym not in callees:
            callees.append(sym)
        elif op == "jalr":
            info.indirect_call = True
    for sym in labels:
        addr = addr_of[sym]
        if addr is None:
            t = HEX_TAIL_RE.search(sym)
            addr = int(t.group(1), 16) if t else None
        (jtbls if sym.startswith("jtbl_") else data).append((sym, addr))
    info.callees = tuple(callees)
    info.jtbls, info.data = tuple(jtbls), tuple(data)
    defined = {s for s, _ in jtbls}
    info.foreign_jtbls = tuple(dict.fromkeys(s for s in used if s not in defined))
    return info


INCLUDE_ASM_RE = re.compile(r'^\s*INCLUDE_ASM\(\s*"([^"]+)"\s*,\s*(\w+)\s*\)\s*;', re.M)


def include_asm_folders(source_text):
    """{function: folder} of the `INCLUDE_ASM("folder", name);` lines of a C file."""
    return {name: folder for folder, name in INCLUDE_ASM_RE.findall(source_text)}


# --- units and candidates -----------------------------------------------------------------------------

@dataclasses.dataclass
class UnitData:
    name: str                       # objdiff unit, e.g. `main/game`
    category: str                   # progress category
    source: str                     # C file, relative to the project
    g: int                          # -G of the unit's C file
    tiers: dict                     # {function: (tier, size in bytes)}, every function of the unit
    folders: dict                   # {still-INCLUDE_ASM function: its asm folder}
    root: Path = ROOT

    @property
    def link(self):
        return self.name.split("/")[0]


@dataclasses.dataclass
class Cand:
    name: str
    unit: str
    category: str
    source: str
    size: int                       # bytes, from the expected object's symbol
    asm: AsmInfo
    blocked: list = dataclasses.field(default_factory=list)     # reasons; empty = matchable now
    hard: str = ""                  # the docs/hard*.md heading that logs it; empty = not logged
    callers: int = 0
    callee_frac: float = 1.0
    game_callees: int = 0
    dupes: int | None = None        # other copies; None = not known
    roadmap_tier: int | None = None
    tu_left: int = 1
    factors: dict = dataclasses.field(default_factory=dict)
    score: float = 0.0

    @property
    def insns(self):
        return self.asm.insns or self.size // 4

    @property
    def addr(self):
        return self.asm.addr


def unit_g(unit_name, source, version="us"):
    """`-G` of the unit's C file, from config/compilers.yaml like the build (a per-file override included)."""
    link = unit_name.split("/")[0]
    units = configure.load_units(version)
    if link not in units:
        raise NextError(f"{unit_name}: no link unit '{link}' in config/units.{version}.yaml")
    comp = configure.unit_compiler(configure.load_yaml("config/compilers.yaml"), units[link]["compiler"], source, version)
    return int(comp["g"])


def load_unit_data(project, unit):
    """UnitData of an objdiff unit (progress.py's classification and sizes, plus the INCLUDE_ASM folders)."""
    project = Path(project)
    measured = progress.measure_unit(project, unit)
    text = (project / unit["source"]).read_text(errors="surrogateescape")
    folders = include_asm_folders(text)
    asm_names = [n for n, (tier, _) in measured.items() if tier == "asm"]
    missing = [n for n in asm_names if n not in folders]
    if missing:
        raise NextError(f"{unit['source']}: {missing[0]} is ASM but has no plain INCLUDE_ASM line")
    return UnitData(unit["name"], unit["category"], unit["source"], unit_g(unit["name"], unit["source"]), measured,
                    {n: folders[n] for n in asm_names}, project)


def select_units(units, segment):
    """The objdiff units (dicts with name, category) a `--segment` value names: a progress category, a unit
    name (`main/game`) or a link unit (`st05`, all its units)."""
    if segment in SEGMENTS:
        chosen = [u for u in units if u["category"] == segment]
    else:
        chosen = [u for u in units if u["name"] == segment]
        if not chosen:
            chosen = [u for u in units if u["name"].split("/")[0] == segment]
    if not chosen:
        raise NextError(f"unknown segment {segment!r}: a category ({', '.join(SEGMENTS)}), a unit or a link unit")
    return chosen


def read_asm(unit, name):
    path = Path(unit.root) / unit.folders[name] / f"{name}.s"
    return parse_asm(path.read_text(errors="surrogateescape"), name)


# What `INCLUDE_RODATA(FOLDER, NAME)` expands to (include/include_asm.h), adjacent string literals already joined:
# in a -G unit the hack wrapper's `# mml-include-rodata NAME` marker, in a -G0 unit a file-scope `__asm__` that is
# `.section .rodata`, then `.include "<FOLDER>/NAME.s"` (the `\\n`s are the source's own backslash-n).
RODATA_MARKER_RE = re.compile(r"# mml-include-rodata (\w+)")
RODATA_PLAIN_RE = re.compile(r'\.section \.rodata\\n\s*\.include \\"[^"\\]*?(\w+)\.s\\"')


def blob_addresses(unit, flags=None):
    """Sorted vram addresses of the `INCLUDE_RODATA` blobs (`D_<addr>`) that are live in the unit's own C file:
    read from the real preprocessor's output for the unit's build flags (`flags`, default the unit's own), so a
    commented-out or `#if 0`'d invocation does not count and any spelling of a live one does. Not the `D_*.s` files
    of the folder: a stale one, or another file's, would mislead. No source file: no blobs."""
    path = Path(unit.root) / unit.source
    if not path.is_file():
        return []
    try:
        if flags is None:
            flags = progress.unit_cpp_flags(unit.name, unit.source)
        text = progress.c_source_text(progress.preprocess(unit.source, flags, unit.root))
    except progress.ScanError as e:
        raise NextError(str(e)) from None
    text = progress.ADJACENT_STRINGS_RE.sub("", text)
    names = {*RODATA_MARKER_RE.findall(text), *RODATA_PLAIN_RE.findall(text)}
    return sorted(int(m.group(1), 16) for m in map(HEX_TAIL_RE.search, names) if m)


def block_reasons(cand, unit, rodata_start, blobs):
    """Why the function cannot become C in its file yet (docs/rodata.md), from what its own `.s` defines and the
    `INCLUDE_RODATA` blobs (`blobs`, sorted vram addresses) of the same file."""
    reasons = []
    for sym, addr in cand.asm.jtbls:
        if rodata_start is not None and addr is not None and (addr - rodata_start) % 8:
            reasons.append(f"{sym} at 4 mod 8 in the unit's rodata: needs the T8 TU split")
    if unit.g and blobs:
        for sym, addr in cand.asm.data:
            if addr is None or blobs[0] < addr:
                reasons.append(f"{sym} (string/const data) behind an INCLUDE_RODATA blob of its -G{unit.g} file: "
                               f"cc1 would put it ahead of the blob (docs/rodata.md)")
    return reasons


HARD_HEADING_RE = re.compile(r"^###\s+`?([A-Za-z_]\w*)`?(?:\s*\((.*)\))?\s*$")
HARD_SOURCE_RE = re.compile(r"`([^`\s]+\.c)`")
FENCE_OPEN_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})(.*)$")
FENCE_CLOSE_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})\s*$")


def parse_hard(text):
    """[(function, C file or None, heading)] for the `### func (`file.c`, ...)` headings of docs/hard.md's text.
    Headings inside a fenced code block are not headings (CommonMark fences: up to 3 spaces of indent; the closing
    fence has the opening one's character, at least its length and nothing but whitespace after it)."""
    entries, fence = [], None
    for line in text.splitlines():
        if fence:
            m = FENCE_CLOSE_RE.match(line)
            if m and m.group(1)[0] == fence[0] and len(m.group(1)) >= fence[1]:
                fence = None
            continue
        m = FENCE_OPEN_RE.match(line)
        if m and not (m.group(1)[0] == "`" and "`" in m.group(2)):
            fence = (m.group(1)[0], len(m.group(1)))
            continue
        m = HARD_HEADING_RE.match(line.rstrip())
        if m:
            src = HARD_SOURCE_RE.search(m.group(2) or "")
            entries.append((m.group(1), src.group(1) if src else None, line[4:].strip()))
    return entries


def hard_docs(project):
    """[Path] of a checkout's hard-function logs: docs/hard.md, then legacy docs/hard-*.md and docs/hard/hard-m7-*.md in name order (those that exist)."""
    docs = Path(project) / "docs"
    return [p for p in [docs / Path(HARD_DOC).name, *sorted(docs.glob("hard-*.md")),
                       *sorted((docs / "hard").glob("hard-m7-*.md"))] if p.is_file()]


def load_hard(project):
    """[(function, C file or None, heading, log file)] of a checkout's docs/hard.md and its split logs ([] if none)."""
    return [(*e, p.relative_to(project).as_posix()) for p in hard_docs(project)
            for e in parse_hard(p.read_text(errors="surrogateescape"))]


def apply_hard(cands, entries):
    """Set `hard` on the candidates that a hard-log heading names (in its C file, if it gives one). `entries` are
    load_hard's (or parse_hard's, which are taken to come from docs/hard.md)."""
    for c in cands:
        for name, source, heading, *doc in entries:
            if name == c.name and source in (None, c.source):
                c.hard = f"logged in {doc[0] if doc else HARD_DOC}: {heading}"
                break


def build_candidates(units, external_tiers=None, only=None):
    """[Cand] for every ASM function of `units` (UnitData), with everything the score needs except dupes and the
    roadmap. `external_tiers`: {function: tier} of other units whose functions the segment calls (main, for an
    overlay). `only`: names of the units whose candidates to return (the rest of `units` still count as callers and
    callees)."""
    external_tiers = external_tiers or {}
    cands, by_key = [], {}
    tu_left = {}
    for u in units:
        infos = {n: read_asm(u, n) for n in u.folders}
        addrs = [a for i in infos.values() for _, a in (*i.jtbls, *i.data) if a is not None]
        blobs = blob_addresses(u)
        rodata_start = min([*addrs, *blobs]) if (addrs or blobs) else None
        tu_left[u.name] = len(infos)
        for n, info in infos.items():
            c = Cand(n, u.name, u.category, u.source, u.tiers[n][1], info)
            c.blocked = block_reasons(c, u, rodata_start, blobs)
            c.tu_left = len(infos)
            cands.append(c)
            by_key[(u.name, n)] = c
    unit_of = {u.name: u for u in units}
    # callers among the still-ASM functions of the segment (per unit: names repeat across overlays)
    callers = {}
    for c in cands:
        for callee in c.asm.callees:
            callers.setdefault((c.unit, callee), set()).add(c.name)
    # a link unit's files share function names: `main/game` and `main/game_envelope` call each other
    links = {}
    for u in units:
        links.setdefault(u.link, []).append(u)
    for c in cands:
        u = unit_of[c.unit]
        peers = links[u.link]
        c.callers = len({(p.name, x) for p in peers for x in callers.get((p.name, c.name), ())})
        done = total = 0
        for callee in c.asm.callees:
            tier = next((p.tiers[callee][0] for p in peers if callee in p.tiers), external_tiers.get(callee))
            if tier is None:
                continue
            total += 1
            done += tier in DONE_TIERS
        c.game_callees = total
        c.callee_frac = done / total if total else 1.0
    return cands if only is None else [c for c in cands if c.unit in only]


# --- roadmap config -------------------------------------------------------------------------------------

def load_roadmap(path):
    """(tiers, rules) from a roadmap YAML (format in config/roadmap.us.yaml). A rule is a dict with `tier` and
    one of `name` (fnmatch on the function name) or `range` ([lo, hi) vram), and optionally `segment` (a category,
    a unit or a link unit)."""
    path = Path(path)
    if not path.is_file():
        return 7, []
    try:
        cfg = yaml.safe_load(path.read_text())
    except yaml.YAMLError as e:
        mark = getattr(e, "problem_mark", None)
        where = f" at line {mark.line + 1}" if mark else ""
        raise NextError(f"{path}: invalid YAML{where}: {getattr(e, 'problem', None) or 'syntax error'}") from None
    if cfg is None:
        cfg = {}
    if not isinstance(cfg, dict):
        raise NextError(f"{path}: the top level must be a mapping (tiers, rules)")
    unknown = set(cfg) - {"tiers", "rules"}
    if unknown:
        raise NextError(f"{path}: unknown key {sorted(unknown, key=repr)[0]!r} (allowed: tiers, rules)")
    tiers = cfg.get("tiers", 7)
    if not isinstance(tiers, int) or isinstance(tiers, bool) or tiers < 2:
        raise NextError(f"{path}: tiers must be an integer >= 2")
    raw_rules = cfg.get("rules")
    if raw_rules is None:
        raw_rules = []
    if not isinstance(raw_rules, list):
        raise NextError(f"{path}: rules must be a list")
    rules = []
    for i, r in enumerate(raw_rules):
        where = f"{path}: rule {i + 1}"
        if not isinstance(r, dict):
            raise NextError(f"{where}: not a mapping")
        bad = set(r) - {"name", "range", "segment", "tier"}
        if bad:
            raise NextError(f"{where}: unknown key {sorted(bad, key=repr)[0]!r}")
        if not isinstance(r.get("tier"), int) or isinstance(r["tier"], bool) or not 1 <= r["tier"] <= tiers:
            raise NextError(f"{where}: tier must be an integer 1..{tiers}")
        if "segment" in r and not (isinstance(r["segment"], str) and r["segment"].strip()):
            raise NextError(f"{where}: segment must be a nonempty string")
        if ("name" in r) == ("range" in r):
            raise NextError(f"{where}: give exactly one of name, range")
        if "range" in r:
            rng = r["range"]
            if not (isinstance(rng, list) and len(rng) == 2
                    and all(isinstance(x, int) and not isinstance(x, bool) for x in rng)
                    and rng[0] < rng[1]):
                raise NextError(f"{where}: range must be [lo, hi] integers with lo < hi")
        elif not isinstance(r["name"], str):
            raise NextError(f"{where}: name must be a string")
        rules.append(dict(r))
    return tiers, rules


def roadmap_tier(rules, cand):
    """The tier of the first rule that matches the candidate, or None."""
    for r in rules:
        seg = r.get("segment")
        if seg and seg not in (cand.category, cand.unit, cand.unit.split("/")[0]):
            continue
        if "name" in r:
            if fnmatch.fnmatchcase(cand.name, r["name"]):
                return r["tier"]
        elif cand.addr is not None and r["range"][0] <= cand.addr < r["range"][1]:
            return r["tier"]
    return None


# --- duplicates (tools/dupes.py), cached ------------------------------------------------------------------

def dupes_producer():
    """What produced the cached result: DUPES_VERSION and this script's `compute_dupes` (its mapping and counting)."""
    src = inspect.getsource(compute_dupes) if "compute_dupes" in globals() else ""
    return f"{DUPES_VERSION}:{hashlib.sha1(src.encode()).hexdigest()}"


def dupes_inputs(project):
    """Files whose change invalidates the cached dupes result, or None if dupes cannot run (no extracted disc).
    The EXEs are the ones `psyq_detect.load_exe_text` reads (`extract_dir` of config/disc.us.yaml + `EXES`), the
    archives are those `psyq_detect.overlay_payload_bytes` reads."""
    import psyq_detect                  # heavy: only the dupes factor needs it
    project = Path(project)
    disc_cfg = project / "config" / "disc.us.yaml"
    if not disc_cfg.is_file():
        return None
    try:
        extract_dir = yaml.safe_load(disc_cfg.read_text())["extract_dir"]
    except (yaml.YAMLError, KeyError, TypeError):
        return None
    if not isinstance(extract_dir, str):
        return None
    exes = [project / extract_dir / name for name in psyq_detect.EXES.values()]
    dat_dir = project / "extract" / "us" / "disc" / "CDDATA" / "DAT"
    dat = sorted(dat_dir.glob("*")) if dat_dir.is_dir() else []
    if not all(p.is_file() for p in exes) or not dat:
        return None
    tools = project / "tools"
    return [*exes, *dat, disc_cfg, project / "config" / "overlays.us.yaml",
            *(tools / n for n in ("dupes.py", "psyq_detect.py", "exeinfo.py", "inventory.py", "mmlarc.py"))]


def dupes_key(files):
    key = {"producer": dupes_producer()}
    for p in files:
        st = p.stat()
        key[str(p)] = [st.st_size, st.st_mtime_ns]
    return key


def compute_dupes():
    """{"<unit>:<start>": other copies} for every certain piece of an exact duplicate group (cross-unit, else
    within-unit), by tools/dupes.py."""
    import dupes
    blobs, _ = dupes.gather_blobs("us")
    an = dupes.analyze(dupes.build_functions(blobs))
    out = {}
    for members in an.exact_groups.values():
        for f in members:
            out[f"{f.unit}:{f.start}"] = len(members) - 1
    for g in an.within_unit_groups:
        for f in g.members:
            out.setdefault(f"{f.unit}:{f.start}", len(g.members) - 1)
    return out


def load_dupes(project, refresh=False, log=None):
    """The dupes map (see `compute_dupes`) from the cache or recomputed; None if it cannot be had."""
    project = Path(project)
    files = dupes_inputs(project)
    if files is None:
        if log:
            log("dupes: no extracted disc (make extract): the dupes factor is off")
        return None
    key = dupes_key(files)
    cache = project / DUPES_CACHE
    if not refresh and cache.is_file():
        try:
            saved = json.loads(cache.read_text())
            if saved.get("key") == key:
                return saved["copies"]
        except (ValueError, KeyError):
            pass
    if project != ROOT:
        return None                     # dupes.py works on this checkout only
    try:
        copies = compute_dupes()
    except Exception as e:              # noqa: BLE001  (a broken optional factor must not stop the ranking)
        if log:
            log(f"dupes: failed ({type(e).__name__}: {e}): the dupes factor is off")
        return None
    cache.parent.mkdir(parents=True, exist_ok=True)
    cache.write_text(json.dumps({"key": key, "copies": copies}))
    return copies


def apply_dupes(cands, copies):
    """Set `dupes` on every candidate from the dupes map; returns how many candidates have a dupes piece at their
    address (dupes.py's boundaries are a heuristic: the rest count as no duplicates)."""
    if copies is None:
        return 0
    hit = 0
    for c in cands:
        if c.addr is None:
            c.dupes = 0
            continue
        n = copies.get(f"{c.unit.split('/')[0]}:{c.addr}")
        c.dupes = n or 0
        hit += n is not None
    return hit


# --- scoring -------------------------------------------------------------------------------------------

def saturate(n, sat):
    return n / (n + sat) if n > 0 else 0.0


def factors_of(cand, tiers=7):
    """{factor: 0..1} of a candidate (see the module docstring)."""
    f = {
        "size": 1.0 / (1.0 + cand.insns / SIZE_HALF_INSNS),
        "leaf": 1.0 if cand.asm.leaf else 0.0,
        "callees": cand.callee_frac,
        "callers": saturate(cand.callers, CALLERS_SAT),
        "dupes": saturate(cand.dupes or 0, DUPES_SAT),
        "roadmap": ROADMAP_NEUTRAL if cand.roadmap_tier is None else (tiers - cand.roadmap_tier) / (tiers - 1),
        "tu": 1.0 / max(cand.tu_left, 1),
        "foreign_jtbl": 1.0 if cand.asm.foreign_jtbls else 0.0,
    }
    return f


def score(cand, tiers=7, weights=None):
    """Fill `cand.factors` and `cand.score`; returns the score."""
    weights = WEIGHTS if weights is None else weights
    cand.factors = factors_of(cand, tiers)
    cand.score = sum(weights[k] * v for k, v in cand.factors.items())
    return cand.score


def rank(cands, include_blocked=False):
    """Candidates best first: matchable now, then (with `include_blocked`) the blocked and hard ones; each by
    score, then fewer instructions, then name."""
    pool = [c for c in cands if include_blocked or not (c.blocked or c.hard)]
    return sorted(pool, key=lambda c: (bool(c.blocked or c.hard), -c.score, c.insns, c.unit, c.name))


# --- output --------------------------------------------------------------------------------------------

def explain_line(c, weights=None):
    weights = WEIGHTS if weights is None else weights
    return "   " + "  ".join(f"{k} {v:.2f}*{weights[k]:g}" for k, v in c.factors.items() if weights[k])


def as_dict(c):
    return {"function": c.name, "unit": c.unit, "address": f"{c.addr:#010x}" if c.addr is not None else None,
            "bytes": c.size, "instructions": c.insns, "score": round(c.score, 4),
            "factors": {k: round(v, 4) for k, v in c.factors.items()}, "callers": c.callers,
            "callees_done": round(c.callee_frac, 4), "game_callees": c.game_callees, "dupes": c.dupes,
            "roadmap_tier": c.roadmap_tier, "tu_left": c.tu_left, "leaf": c.asm.leaf,
            "blocked": c.blocked, "hard": c.hard or None}


def format_table(cands, explain=False):
    lines = [f"{'#':>3} {'score':>6}  {'function':<16} {'unit':<14} {'bytes':>6} {'insns':>5}  notes"]
    for i, c in enumerate(cands, 1):
        notes = []
        if c.asm.leaf:
            notes.append("leaf")
        if c.callers:
            notes.append(f"{c.callers} caller{'s' * (c.callers != 1)}")
        if c.dupes:
            notes.append(f"{c.dupes} dupe{'s' * (c.dupes != 1)}")
        if c.blocked:
            notes.append("BLOCKED: " + "; ".join(c.blocked))
        if c.hard:
            notes.append("HARD: " + c.hard)
        lines.append(f"{i:>3} {c.score:6.2f}  {c.name:<16} {c.unit:<14} {c.size:6d} {c.insns:5d}  {', '.join(notes)}")
        if explain:
            lines.append(explain_line(c))
    return "\n".join(lines)


# --- main ----------------------------------------------------------------------------------------------

def load_rung(path, name):
    """The set of function names the game enters up to the rung `name` of a function-coverage JSON (asm and C ones: the rungs are
    cumulative in the file)."""
    try:
        data = json.loads(Path(path).read_text())
        rungs = {r["name"]: r for r in data["rungs"]}
    except OSError as e:
        raise NextError(f"{path}: {e.strerror} (run tools/pc/redux_fncov.py --json {path})") from None
    except (ValueError, KeyError, TypeError) as e:
        raise NextError(f"{path}: not a function-coverage JSON ({e})") from None
    if name not in rungs:
        raise NextError(f"no rung '{name}' in {path} (rungs: {', '.join(rungs)})")
    return set(rungs[name]["asm_names"]) | set(rungs[name]["c_names"])


def run(project, segment, n, include_blocked=False, roadmap=None, use_dupes=True, refresh_dupes=False, log=None, rung=None):
    """(ranked candidates, info dict) for a segment of a project checkout. `rung`: (name, function-coverage JSON path) to keep
    only the functions that rung enters."""
    project = Path(project)
    all_units = progress.load_units(project)
    chosen = select_units(all_units, segment)
    rung_names = None
    if rung is not None:
        if any(u["category"] != "main" for u in chosen):
            raise NextError("--rung applies to main only (the coverage JSON does not say which overlay a name belongs to)")
        rung_names = load_rung(rung[1], rung[0])
    # candidates come from the chosen units only, but callers and callee tiers see every unit of their link unit
    # (`main/game` and `main/game_envelope` call each other), so the score does not depend on how they were selected
    links = {u["name"].split("/")[0] for u in chosen}
    loaded = [u for u in all_units if u["name"].split("/")[0] in links]
    data = [load_unit_data(project, u) for u in loaded]
    external = {}
    if not any(u["category"] == "main" for u in loaded):
        # an overlay calls into main: its callees there count as done when they are C
        for u in all_units:
            if u["category"] == "main":
                external.update({k: t for k, (t, _) in progress.measure_unit(project, u).items()})
    cands = build_candidates(data, external, {u["name"] for u in chosen})
    if rung_names is not None:
        cands = [c for c in cands if c.name in rung_names]
    apply_hard(cands, load_hard(project))
    tiers, rules = load_roadmap(roadmap or project / DEFAULT_ROADMAP)
    for c in cands:
        c.roadmap_tier = roadmap_tier(rules, c)
    info = {"segment": segment if rung is None else f"{segment} (rung {rung[0]})", "candidates": len(cands), "blocked": sum(1 for c in cands if c.blocked),
            "hard": sum(1 for c in cands if c.hard), "dupes": None, "dupes_hit": 0}
    if use_dupes:
        copies = load_dupes(project, refresh_dupes, log)
        if copies is not None:
            info["dupes"] = len(copies)
            info["dupes_hit"] = apply_dupes(cands, copies)
    for c in cands:
        score(c, tiers)
    return rank(cands, include_blocked)[:n], info


def main(argv=None, project=ROOT):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--segment", default="main", help="category, unit or link unit (default main)")
    ap.add_argument("-n", type=int, default=10, help="how many functions to list (default 10)")
    ap.add_argument("--explain", action="store_true", help="show the factors of every function")
    ap.add_argument("--json", action="store_true", help="machine-readable output")
    ap.add_argument("--all", action="store_true", help="also list blocked functions, marked")
    ap.add_argument("--rung", help="only the functions the game enters up to this rung of the function-coverage JSON")
    ap.add_argument("--fncov", default=DEFAULT_FNCOV, help=f"the function-coverage JSON for --rung (default {DEFAULT_FNCOV})")
    ap.add_argument("--roadmap", help=f"roadmap config (default {DEFAULT_ROADMAP})")
    ap.add_argument("--no-dupes", action="store_true", help="skip the duplicate-count factor")
    ap.add_argument("--refresh-dupes", action="store_true", help="recompute the cached dupes result")
    ap.add_argument("--project", default=str(project), help=argparse.SUPPRESS)
    args = ap.parse_args(argv)
    if args.n < 1:
        ap.error("-n must be at least 1")

    def log(msg):
        print(f"next: {msg}", file=sys.stderr)

    try:
        top, info = run(args.project, args.segment, args.n, args.all, args.roadmap, not args.no_dupes,
                        args.refresh_dupes, log, (args.rung, Path(args.project) / args.fncov) if args.rung else None)
    except FileNotFoundError as e:
        print(f"next: {e.filename} is missing (run `make` and `make expected`)", file=sys.stderr)
        return 2
    except (NextError, progress.ScanError) as e:
        print(f"next: {e}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps({"info": info, "functions": [as_dict(c) for c in top]}, indent=1))
        return 0
    print(f"segment {info['segment']}: {info['candidates']} functions still INCLUDE_ASM, "
          f"{info['blocked']} blocked, {info['hard']} hard"
          + (" (--all lists them)" if (info["blocked"] or info["hard"]) and not args.all else ""))
    if args.explain:
        if info["dupes"] is None:
            print("dupes: factor off")
        else:
            print(f"dupes: {info['dupes_hit']} candidates have a dupes.py piece at their address")
    print(format_table(top, args.explain))
    return 0


if __name__ == "__main__":
    sys.exit(main())
