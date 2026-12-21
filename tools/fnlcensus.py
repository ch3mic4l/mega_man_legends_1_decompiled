#!/usr/bin/env python3
"""The live FUNCTIONAL census as one command (m7-censustool1).

    .venv/bin/python tools/fnlcensus.py [REV] [--md | --summary] [--holds [--why] [--tasks FILE]] [--lanes A,B=REV,...]

One row per FUNCTIONAL function at REV (default HEAD), read from git objects only (no checkout, no build):
- A row is an `INCLUDE_ASM("dir", Name)` in the PS1 arm of a `#ifdef NON_MATCHING` block (`#else`; the `#if` arm of
  `#ifndef NON_MATCHING`) in a game C file (`src/**.c` outside `src/pc/`). Its key is `unit/file-stem:Name`
  (`main/collide_moji_hud:Hud_step`, `st09/tile_triggers_and_shootables:Stg_watch_update`), as in the census table.
- A *helper* is a C definition in a NON_MATCHING C arm with no INCLUDE_ASM of its own (`static inline Pose_slot`, `static
  Bdc8_clear`, `static __inline__ Stg_copy_position`): a piece of a FUNCTIONAL body, never a row; skipped with a count (and
  listed with `--md`). Rows come from INCLUDE_ASM, never from the first definition in a block, so a helper standing before its
  function cannot hide it (the m7-backlogplan2 hand census lost 10 rows that way: 209 instead of 219 at `ca63dca0a1`).
- File cuts: an absent census key (including R) carries its ID only to a unique uncensused function of the same name
  in the same overlay (or main), after its old source no longer defines it or includes its assembly.
  Multiple old keys or new candidates remain uncensused with a reason; `Census origin / reason` prints the old unit.
- Census ID and disposition: `docs/hard/hard-m7-fnlcensus1.md` "Full inventory coverage" at REV. A row with no census ID is
  counted as `uncensused` (FUNCTIONAL since the census), never dropped.
- Excluded: disposition `R` (`R`, `R; N`: an exact refused form, FC-Q1) or a row of the hand-written assembly tier
  (`tools/handasm.py`: the nine of `main/cd_loader`, R4, user 2026-11-30 FM8-R, restored by TAIL-Q2b 2026-12-15; the scratchpad
  pair of `main/game_states`, TAILPLAN-Q2c 2026-12-17; the rest of each unit is open).
- Newest form pass: the newest table row in `docs/hard/hard-m7-*.md` at REV (the census itself left out) naming the row, by F-id
  (any `F\\d{3}` in the row's first cell) or else by name (the function name as a word in the first two cells; a name that several
  rows share also needs the row's unit or file stem in those cells). Cells split on unescaped `|` only (`\\|` stays in the cell).
  Newest = the doc git added last (ties: path), then the last such row in it. Shown as `doc:line figure` (the column its header names, or `unparsed`).

Facts come from fixed fields only (retro 2026-12-03 #2); text that names a row or holds a figure in another form is `unparsed`,
with a count in the summary, never a hold, a figure or an open row.

Effort: per row, each form pass's minutes and form count, from the `docs/hard/hard-m7-*.md` tables with a minutes column, by the
F-id in the first cell; a task's logs are one pass (`opusform1` and `opusform1-variants`). Minutes: a column labelled active form
work (`Active min`, `Form minutes`, `Minutes of form work`), never a plain `Minutes`, which some logs use for queue time. Forms: a
`Forms`/`Trials`/`Variants`/`Attempts` column. Each cell is a plain number, else `?` (unparsed). An explicit ≥ lower bound
is usable only at or above its exhaustion threshold; a smaller bound stays unparsed. `exhausted`: at least two passes
with >= 25 min and >= 5 forms each (`unparsed` when only a `?` could decide it). Without `--holds` only REV's logs count; with it
also the logs a lane ref has and REV has not (a pass not merged). The named watchfam1 summary
applies its explicit additive minutes/forms to every listed F-id as one pass; astrafar8's `Active C form work` gives minutes
only (its absent form count stays unparsed).

`--holds` (reads Servbot and lane refs; read-only: `servbot ls --json`, or `--tasks FILE`, a saved copy of it, and git
objects) marks open rows held:
- `task:ID` a queued, ready, running or parked code task whose brief's `## Rows` section has the item
  ``N. F248 `src/ovl/support/support_screen.c` `Name` `` (or `Stretch: F031 ...`).
- `claim:LANE` a LIVE row (state `live...`, or open by claimslint's test) of `docs/claims.md` at a lane ref whose scope has
  `file.c` (Name, Name[ only| body only]) or `file.c` `Name`.
- `promoted:LANE` FUNCTIONAL at REV and at the merge base of REV and the lane ref, but not at the lane ref (promoted there, not
  merged yet).
- `unparsed:task:ID`, `unparsed:claim:LANE`: the brief's or claim's text names the row in another form: read it (`--why`).
`--why` adds a column naming the brief line (`m7-opusform1-r1-task.md:13`) of each task hold and unparsed mention.
Lane refs: `--lanes` (comma list; `NAME=REV` pins a lane's tip; a missing one is named on stderr), or the refs of the default
list below that exist (silently); plus every live Servbot task's lane: its `run_lane`/`lane` when that is a ref, else the
branch checked out in its worktree (a queue lane such as `lane1` names none), else skipped silently.

Output: one tab-separated row per function then the summary line (default), a Markdown table then the summary (`--md`), or the
summary line alone (`--summary`). Columns: ID, key, disposition, state, holds, newest form pass, effort, exhausted[, why].
Summary: `fnlcensus: REV SHA: N census rows / X excluded (R a, R4 b) / O open[ / H held / P unparsed / F open not held]; U
uncensused; K helpers skipped; E open exhausted; unparsed: A newest figures, B pass efforts, C exhausted flags`. Exit 0, 2 on a usage or git error.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import handasm  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CENSUS = "docs/hard/hard-m7-fnlcensus1.md"
R4_UNITS = tuple(handasm.UNITS)  # the units holding the tier's functions; only handasm.census_key rows are excluded
DEFAULT_LANES = ("farmhits", "decomp", "lane3", "lane4", "lane6", "lane7", "lane8", "swfix")
LIVE_STATES = ("queued", "ready", "running", "parked")
FID = re.compile(r"\bF\d{3}\b")
ASM = re.compile(r'^\s*INCLUDE_ASM\(\s*"([^"]+)"\s*,\s*(\w+)\s*\)')
DEF = re.compile(r"^(?!typedef\b|extern\b|return\b|else\b)((?:[A-Za-z_][\w \t\*]*?[ \t\*])?)([A-Za-z_]\w*)\s*\(")
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "do", "case", "PS1_LAYOUT", "NATIVE_ONLY", "INCLUDE_ASM"}


class GitError(Exception):
    pass


def git(*args, root=ROOT, input=None):
    r = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, input=input,
                       stdin=None if input is not None else subprocess.DEVNULL)
    if r.returncode:
        raise GitError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout


def read_blobs(rev, paths, root=ROOT):
    """{path: text} of PATHS at REV, in one `git cat-file --batch`."""
    if not paths:
        return {}
    r = subprocess.run(["git", "-C", str(root), "cat-file", "--batch"], capture_output=True,
                       input="".join(f"{rev}:{p}\n" for p in paths).encode())
    if r.returncode:
        raise GitError(r.stderr.decode(errors="replace"))
    out, data, i = {}, r.stdout, 0
    for p in paths:
        nl = data.index(b"\n", i)
        head = data[i:nl].split()
        if head[-1] == b"missing":
            i = nl + 1
            continue
        size = int(head[2])
        out[p] = data[nl + 1:nl + 1 + size].decode(errors="replace")
        i = nl + 1 + size + 1
    return out


def unit_key(rel):
    """`src/ovl/st09/tile_triggers_and_shootables.c` -> `st09/tile_triggers_and_shootables`; `src/main/game.c` -> `main/game`."""
    parts = rel.split("/")
    unit = parts[2] if parts[1] == "ovl" else parts[1]
    return unit + "/" + Path(rel).stem


def scan_source(rel, text):
    """([(key, asm dir, line)] rows, [(key, line, signature)] helpers) of one C file."""
    unit = unit_key(rel)
    rows, defs, lines = [], [], text.splitlines()
    stack = []          # [head, in_else]
    for ln, line in enumerate(lines, 1):
        s = line.strip()
        if s.startswith("#"):
            d = s[1:].lstrip()
            if d.startswith("if"):
                stack.append([d, False])
            elif d.startswith("else") or d.startswith("elif"):
                if stack:
                    stack[-1][1] = True
            elif d.startswith("endif") and stack:
                stack.pop()
            continue
        if not stack:
            continue
        ps1_arm = c_arm = False
        for head, in_else in stack:
            nm_def = re.match(r"ifdef\s+NON_MATCHING\b", head)
            nm_ndef = re.match(r"ifndef\s+NON_MATCHING\b", head)
            if (nm_def and in_else) or (nm_ndef and not in_else):
                ps1_arm = True
            if (nm_def and not in_else) or (nm_ndef and in_else):
                c_arm = True
        m = ASM.match(line)
        if m and ps1_arm:
            rows.append((unit + ":" + m.group(2), m.group(1), ln))
            continue
        if c_arm:
            d = DEF.match(line)
            if d and d.group(2) not in KEYWORDS and is_definition(lines, ln - 1):
                defs.append((unit + ":" + d.group(2), ln, line.strip()))
    names = {k for k, _, _ in rows}
    helpers = [h for h in defs if h[0] not in names]
    return rows, helpers


def is_definition(lines, i):
    """True when the declarator starting on line I reaches `{` before `;` (a definition, not a prototype)."""
    for line in lines[i:i + 12]:
        code = re.sub(r"/\*.*?\*/|//.*", "", line)
        for c in code:
            if c == "{":
                return True
            if c == ";":
                return False
    return False


def functional_at(rev, root=ROOT):
    """({key: (asm dir, file, line)}, [helpers]) at REV."""
    r = subprocess.run(["git", "-C", str(root), "grep", "-l", "NON_MATCHING", rev, "--", "src"], capture_output=True,
                       text=True, stdin=subprocess.DEVNULL)
    if r.returncode not in (0, 1):          # 1: nothing matched
        raise GitError(f"git grep at {rev}: {r.stderr.strip()}")
    listed = r.stdout
    paths = sorted({ln.split(":", 1)[1] for ln in listed.splitlines() if ln})
    paths = [p for p in paths if p.endswith(".c") and not p.startswith("src/pc/")]
    rows, helpers = {}, []
    for p, text in read_blobs(rev, paths, root).items():
        r, h = scan_source(p, text)
        for key, asmdir, ln in r:
            rows[key] = (asmdir, p, ln)
        helpers += [(p,) + x for x in h]
    return rows, helpers


def split_row(line):
    """Cells of a Markdown table row split on unescaped `|` (a `\\|` stays in its cell, unescaped), or None."""
    s = line.strip()
    if not (s.startswith("|") and s.endswith("|")) or len(s) < 2:
        return None
    cells, cur, i, body = [], "", 0, s[1:-1] if not s.endswith("\\|") else s[1:]
    while i < len(body):
        c = body[i]
        if c == "\\" and i + 1 < len(body) and body[i + 1] == "|":
            cur += "|"
            i += 2
            continue
        if c == "|":
            cells.append(cur.strip())
            cur = ""
        else:
            cur += c
        i += 1
    cells.append(cur.strip())
    return cells


def census_table(text):
    """{key: (F-id, disposition)} from the "Full inventory coverage" table."""
    out, on = {}, False
    for line in text.splitlines():
        if line.startswith("## "):
            on = line.strip() == "## Full inventory coverage"
            continue
        cells = split_row(line) if on else None
        if cells and len(cells) >= 4 and re.fullmatch(r"F\d{3}", cells[0]):
            out[cells[1].strip("`")] = (cells[0], cells[3])
    return out


def census_presence(rev, keys, root=ROOT):
    """Census keys still defined as C or INCLUDE_ASM in their original source at REV."""
    paths = {}
    for key in keys:
        unit, name = key.split(":", 1)
        scope = unit.split("/", 1)[0]
        rel = f"src/{unit}.c" if scope in ("main", "logo") else f"src/ovl/{unit}.c"
        paths.setdefault(rel, {})[name] = key
    present = set()
    for rel, text in read_blobs(rev, sorted(paths), root).items():
        lines = text.splitlines()
        for i, line in enumerate(lines):
            asm, definition = ASM.match(line), DEF.match(line)
            name = asm.group(2) if asm else (
                definition.group(2) if definition and is_definition(lines, i) else None)
            if name in paths[rel]:
                present.add(paths[rel][name])
    return present


def carry_census(rows, table, present=()):
    """Carry an absent census key only across a unique same-scope name join.

    Existing census keys always win. Several old IDs or new copies with the same
    name are ambiguous; do not choose one by iteration order.
    """
    joined, origins, reasons = dict(table), {}, {}
    old, new = {}, {}
    for k in table:
        if k not in rows and k not in present and not handasm.census_key(k):
            old.setdefault((k.split("/", 1)[0], k.split(":", 1)[1]), []).append(k)
    for k in rows:
        if k not in table and not handasm.census_key(k):
            new.setdefault((k.split("/", 1)[0], k.split(":", 1)[1]), []).append(k)
    for (scope, name), candidates in new.items():
        previous = old.get((scope, name), [])
        if len(previous) == len(candidates) == 1:
            k, before = candidates[0], previous[0]
            joined[k] = table[before]
            origins[k] = before.split(":", 1)[0]
        elif previous:
            for k in candidates:
                reasons[k] = (f"ambiguous file cut: {len(previous)} missing census keys, "
                              f"{len(candidates)} uncensused candidates for {name}")
    return joined, origins, reasons


def word(w, text):
    return re.search(r"(?<![\w])" + re.escape(w) + r"(?![\w])", text) is not None


class Matcher:
    """Does a text name a row? By F-id, or by the function name (a shared name also needs the unit or file stem)."""

    def __init__(self, keys, ids):
        self.ids = ids                                  # {key: F-id}
        self.by_name = {}
        for k in keys:
            self.by_name.setdefault(k.split(":", 1)[1], []).append(k)

    def keys_in(self, text, fids=True, names=True):
        out = set()
        if fids:
            found = set(FID.findall(text))
            out |= {k for k, i in self.ids.items() if i in found}
        if names:
            for name, keys in self.by_name.items():
                if name not in text or not re.search(r"(?<![\w])" + re.escape(name) + r"(?![\w])", text):
                    continue
                if len(keys) == 1:
                    out.add(keys[0])
                else:
                    units = [k.split(":")[0].split("/")[0] for k in keys]
                    for k, unit in zip(keys, units):
                        full, stem = k.split(":")[0], k.split(":")[0].split("/")[1]
                        if word(full, text) or (stem != "text" and word(stem, text)) \
                                or (units.count(unit) == 1 and word(unit, text)):
                            out.add(k)
        return out


def doc_order(rev, root=ROOT):
    """{docs/hard/hard-m7-*.md: sort key}: the doc git added last sorts last."""
    log = git("log", rev, "--diff-filter=A", "--format=@%ct", "--name-only", "--", "docs/hard", root=root)
    out, t = {}, 0
    for line in log.splitlines():
        if line.startswith("@"):
            t = int(line[1:])
        elif line.strip():
            out[line.strip()] = t       # newest first: the last write is the oldest add
    return out


def newest_pass(rev, matcher, root=ROOT):
    """{key: 'doc:line figure'} from every hard-m7 table row naming a row (F-id rows by F-id, other rows by name)."""
    paths = [p for p in git("ls-tree", "-r", "--name-only", rev, "--", "docs/hard", root=root).split()
             if re.fullmatch(r"docs/hard/hard-m7-[^/]+\.md", p) and p != CENSUS]
    order = doc_order(rev, root)
    best = {}
    for p, text in read_blobs(rev, paths, root).items():
        rank = (order.get(p, 0), p)
        lines = text.splitlines()
        cols, measured = [], []
        for ln, line in enumerate(lines, 1):
            cells = split_row(line)
            if not cells:
                continue
            nxt = split_row(lines[ln]) if ln < len(lines) else None
            if nxt and all(re.fullmatch(r":?-+:?", c) for c in nxt):
                cols, measured = figure_columns(cells)      # a header row: the next line is the delimiter
                continue
            if all(re.fullmatch(r":?-+:?", c) for c in cells) or len(cells) < 2:
                continue
            if measured and all(i >= len(cells) or cells[i] in ("", "-", "—") for i in measured):
                continue
            if FID.search(cells[0]):
                keys = matcher.keys_in(cells[0], names=False)
            else:
                keys = matcher.keys_in(" | ".join(cells[:2]), fids=False)
            fig = next((cells[i] for i in cols if i < len(cells) and cells[i]), "unparsed")
            fig = re.sub(r"\s+", " ", fig)[:40]
            for k in keys:
                if k not in best or (rank, ln) >= best[k][0]:
                    best[k] = ((rank, ln), f"{Path(p).name}:{ln} {fig}".rstrip())
    return {k: v[1] for k, v in best.items()}


MINUTES = re.compile(r"\bmin(?:ute)?s?\b", re.I)
EXHAUSTED = (2, 25, 5)          # passes, minutes, forms (m7-backlogplan3: two passes, each >= 25 min and >= 5 forms)
NOT_ACTIVE = re.compile(r"\b(?:queue\w*|queuing|wait\w*|wall|runs?|running|run-?time|elapsed)\b", re.I)
ACTIVE = re.compile(r"\bactive\b|\bform\s+(?:work|min)", re.I)
COUNT_HEADER = re.compile(r"(?:forms?|trials?|attempts?|variants?)(?: tried)?", re.I)
NUMBER = re.compile(r"[~≈≥]?\s*(\d+)(?:\.\d+)?(?:\s*min)?")


def minutes_header(h):
    """Header cell H: None (no minutes column, or one labelled queue/wall/run/elapsed), True (labelled active form work:
    `Active min`, `Form minutes`, `Minutes of form work`), False (a plain `Minutes`: the label does not say which minutes)."""
    if re.fullmatch(r"Active C form work", h, re.I):
        return True
    if not MINUTES.search(h) or CLOCK.search(MINUTES.sub("", h)) or NOT_ACTIVE.search(h):
        return None
    return bool(ACTIVE.search(h))


def pass_label(path):
    """`docs/hard/hard-m7-opusform1-variants.md` -> `opusform1` (a task's appendix is the same pass)."""
    m = re.match(r"hard-m7-([a-z0-9]+)", Path(path).name)
    return m.group(1) if m else Path(path).stem


def number(cells, i, minimum=None):
    """Whole-cell number, or None; a ≥ bound must prove MINIMUM, otherwise it is unparsed."""
    m = NUMBER.fullmatch(cells[i].strip()) if i is not None and i < len(cells) else None
    if not m:
        return None
    value = int(m.group(1))
    # A lower bound below the exhaustion threshold cannot decide that test.
    if cells[i].strip().startswith("≥") and (minimum is None or value < minimum):
        return None
    return value


def effort_rows(path, text, matcher):
    """[(key, label, minutes or None, forms or None)] of one hard log: every row of a table with a minutes column whose first
    cell holds a census F-id. Fixed fields only (retro 2026-12-03 #2): minutes from a column labelled as active form work,
    forms from a `Forms`/`Trials`/`Variants`/`Attempts` column, each cell a plain number; anything else is None (unparsed)."""
    out, lines, on, mcol, ccol = [], text.splitlines(), False, None, None
    watch = False
    for ln, line in enumerate(lines, 1):
        cells = split_row(line)
        if not cells:
            on = False
            continue
        nxt = split_row(lines[ln]) if ln < len(lines) else None
        if nxt and all(re.fullmatch(r":?-+:?", c) for c in nxt):
            watch = (Path(path).name == "hard-m7-watchfam1.md" and cells ==
                     ["Row", "Function", "Lines off before -> best", "Minutes", "What was tried", "Result, and why it stops"])
            kinds = [minutes_header(h) if i else None for i, h in enumerate(cells)]
            on = any(k is not None for k in kinds)
            mcol = kinds.index(True) if True in kinds else None
            ccol = next((i for i, h in enumerate(cells) if i and COUNT_HEADER.fullmatch(h.strip("* "))), None)
            continue
        if watch and len(cells) == 6 and FID.search(cells[0]):
            # This named log labels these as C trials in its introduction. Only
            # its fixed additive cells supply effort; prose elsewhere is ignored.
            minutes = re.fullmatch(r"about (\d+) \+ (\d+)", cells[3])
            forms = re.match(r"^(\d+) \+ (\d+) forms in \d+ \+ \d+ batches(?:,|\.)", cells[4])
            out += [(k, pass_label(path),
                     sum(map(int, minutes.groups())) if minutes else None,
                     sum(map(int, forms.groups())) if forms else None)
                    for k in sorted(matcher.keys_in(cells[0], names=False))]
        elif on and FID.search(cells[0]):
            out += [(k, pass_label(path), number(cells, mcol, EXHAUSTED[1]), number(cells, ccol, EXHAUSTED[2]))
                    for k in sorted(matcher.keys_in(cells[0], names=False))]
    return out


def effort(rev, matcher, lanes=(), root=ROOT):
    """{key: [(label, minutes, forms)]} from the hard logs at REV, plus the logs a lane ref (`[(name, rev)]`) has that REV has
    not (a pass not merged yet). One entry per pass (a task's logs together; the largest figures of its rows), oldest first."""
    def listing(r):
        return [p for p in git("ls-tree", "-r", "--name-only", r, "--", "docs/hard", root=root).split()
                if re.fullmatch(r"docs/hard/hard-m7-[^/]+\.md", p) and p != CENSUS]
    at_rev = listing(rev)
    order = doc_order(rev, root)
    docs = [(order.get(p, 0), p, text) for p, text in read_blobs(rev, at_rev, root).items()]
    seen = set(at_rev)
    for i, (_, lrev) in enumerate(lanes):
        new = [p for p in listing(lrev) if p not in seen]
        seen |= set(new)
        docs += [(float("inf"), p, text) for p, text in read_blobs(lrev, new, root).items()]
    out = {}
    for _, p, text in sorted(docs, key=lambda d: (d[0], d[1])):
        for k, label, m, f in effort_rows(p, text, matcher):
            cur = out.setdefault(k, {})
            om, of = cur.get(label, (None, None))
            cur[label] = tuple(max((x for x in xs if x is not None), default=None) for xs in ((m, om), (f, of)))
    return {k: [(lab, m, f) for lab, (m, f) in v.items()] for k, v in out.items()}


def exhausted(passes):
    """True or False from the parsed figures; None when only unparsed ones could decide it."""
    n, mins, forms = EXHAUSTED
    if sum(1 for _, m, f in passes if (m or 0) >= mins and (f or 0) >= forms) >= n:
        return True
    open_ = sum(1 for _, m, f in passes if (m is None or m >= mins) and (f is None or f >= forms))
    return None if open_ >= n else False


def exhausted_text(x):
    return {True: "yes", False: "-", None: "unparsed"}[x]


def effort_text(passes):
    return "; ".join(f"{lab} {'?' if m is None else m}m/{'?' if f is None else f}f" for lab, m, f in passes) or "-"


IDENTITY = re.compile(r"^\W*(?:id|f-?id|rows?|units?|functions?|files?|names?|family|symbols?|overlays?|copies|stages?)\b"
                      r"|^\s*(?:#|no\.?)\s*$|\bunit and function\b|\bunit:function\b", re.I)
CLOCK = re.compile(r"\butc\b|\btimes?\b|\bstart\b|\bminutes?\b", re.I)     # `UTC start -> stop` is a time span, not a figure


def figure_kind(h):
    """0 best or before/after figure, 1 lines, 2 result/outcome/stopping reason, None: not a figure header."""
    if re.search(r"\bbest\b", h, re.I) or (re.search(r"→|->", h) and not CLOCK.search(h)):
        return 0
    if re.search(r"\blines?\b", h, re.I):
        return 1
    if re.search(r"\bresult\b|\boutcome\b|\bstop(?:ped|ping)\b", h, re.I):
        return 2
    return None


def figure_columns(header):
    """(figure columns, measured columns) of a table. The identity columns are the leading ones (at most two) whose header
    names a row (`ID`, `Unit and function`, `Function`, ...) and no figure. The figure columns are the later headers naming a
    best or before/after figure (an arrow that is no clock span), then lines, then result/outcome/stopping reason; the first
    non-empty one is shown, and a table with none of them has no figure (`unparsed`). So a two-column table (`Unit and
    function` | `Best observed and stopping reason`) shows its second cell. Measured: the best and lines columns; when a table
    has any, a row with all of them empty or a dash records no attempt (a ledger's "Excluded" or "Deferred" row) and is not a
    form-pass row."""
    n_id = 0
    while n_id < min(2, len(header) - 1) and IDENTITY.search(header[n_id]) and figure_kind(header[n_id]) is None:
        n_id += 1
    n_id = max(n_id, 1)
    found = [[i for i, h in enumerate(header[n_id:], n_id) if figure_kind(h) == g] for g in range(3)]
    measured = sorted(set(found[0] + found[1]))
    cols = []
    for group in found:
        cols += [i for i in group if i not in cols]
    return cols, measured


def section(text, title):
    """The body of the `## TITLE...` section, or None."""
    m = re.search(r"^## " + re.escape(title) + r"\b.*$", text, re.M)
    if not m:
        return None
    rest = text[m.end():]
    end = re.search(r"^## ", rest, re.M)
    return rest[:end.start()] if end else rest


def servbot_tasks(path=None):
    """The `servbot ls --json` task list, or a saved copy of it (PATH: a pinned fixture, never the live queue)."""
    if path:
        return json.loads(Path(path).read_text())
    r = subprocess.run(["servbot", "ls", "--json"], capture_output=True, text=True, timeout=300, check=True,
                       stdin=subprocess.DEVNULL)
    return json.loads(r.stdout)


ROW_ITEM = re.compile(r"^\s*(?:(?:\d+[.)]|[-*+])\s+)?(?:\*{0,2}Stretch:?\*{0,2}:?\s+)?(F\d{3}) `(src/[^`]+\.c)` `(\w+)`")


def row_fields(rows, matcher):
    """The keys a `## Rows` section assigns in its fixed item form, ``N. F248 `src/ovl/support/support_screen.c` `Name` ...`` (or
    `Stretch: F031 ...`), F-id, file and function agreeing with the census."""
    out = set()
    for line in rows.splitlines():
        m = ROW_ITEM.match(line)
        key = unit_key(m.group(2)) + ":" + m.group(3) if m and m.group(2).count("/") >= 2 else None
        if key and matcher.ids.get(key) == m.group(1):
            out.add(key)
    return out


def source_line(text, key, matcher):
    """The first brief line naming KEY (its F-id, else its function name as a word), or 0."""
    fid, name = matcher.ids.get(key), key.split(":", 1)[1]
    for ln, line in enumerate(text.splitlines(), 1):
        if (fid and re.search(r"\b" + fid + r"\b", line)) or word(name, line):
            return ln
    return 0


def task_holds(tasks, matcher, why=None):
    """({key: [hold]}, {key: [unparsed mention]}) from the live code tasks' briefs. A hold comes from the `## Rows` items alone
    (`row_fields`). Any other row the title, `## Rows`, `## Why` or `## Do` names is an unparsed mention. WHY (a dict) gets
    {(key, label): brief:line}."""
    out, unparsed = {}, {}
    for t in tasks:
        if t.get("state") not in LIVE_STATES or t.get("role") != "code" or not t.get("brief"):
            continue
        try:
            text = Path(t["brief"]).read_text(errors="replace")
        except OSError:
            continue
        rows = section(text, "Rows") or ""
        held = row_fields(rows, matcher)
        prose = "\n".join([text.partition("\n")[0], rows, section(text, "Why") or "", section(text, "Do") or ""])
        tid = t["id"].removeprefix("mml-")
        for keys, label, into in ((held, "task:" + tid, out), (matcher.keys_in(prose) - held, "unparsed:task:" + tid, unparsed)):
            for k in keys:
                into.setdefault(k, []).append(label)
                if why is not None:
                    why[(k, label)] = f"{Path(t['brief']).name}:{source_line(text, k, matcher)}"
    return out, unparsed


def split_scope(scope):
    """A claims scope's items: split at `,`, `;` and ` and ` outside backticks and parentheses."""
    out, cur, depth, tick = [], "", 0, False
    for tok in re.split(r"(`|[(),;]|\sand\s)", scope):
        if tok == "`":
            tick = not tick
        elif not tick and tok in ("(", ")"):
            depth = max(depth + (1 if tok == "(" else -1), 0)
        elif not tick and not depth and (tok in (",", ";") or tok.strip() == "and"):
            out.append(cur.strip())
            cur = ""
            continue
        cur += tok
    return [x for x in out + [cur.strip()] if x]


SCOPE_HEAD = re.compile(r"^\s*[\w-]+(?: r\d+)?\s*(?:\([^()]*\))?\s*[:,]\s*")
SCOPE_ITEM = re.compile(r"`([^`]+)`(?:\s+`(\w+)`|\s*\((.*)\))?")


def scope_fields(scope, keys):
    """The KEYS a claims scope names in its fixed form: `file.c` (Name, Name and Name[ only| body only]) or `file.c` `Name`.
    The first item of another form (free words, `everything except ...`) ends the parsed part."""
    out = set()
    for item in split_scope(SCOPE_HEAD.sub("", scope, count=1)):
        m = SCOPE_ITEM.fullmatch(item)
        if not m:
            break
        path, name, paren = m.groups()
        if not re.fullmatch(r"src/\w+/.+\.c", path):
            continue
        names = [name] if name else [re.sub(r"(?: bod(?:y|ies))?(?: only)?$", "", x.strip()).strip("`")
                                     for x in re.split(r",|\band\b", paren or "")]
        if all(re.fullmatch(r"\w+", n) for n in names):
            out |= {unit_key(path) + ":" + n for n in names} & set(keys)
    return out


def claim_live(state, claimslint):
    """A claims row is LIVE when its state's first clause starts with `live` (the rows lanes write today) or claimslint calls it
    open (in progress, in review, queued, parked, ...); `released`, `done` and the rest are over."""
    first = re.split(r"[:;(]", state.lower(), maxsplit=1)[0].strip(" *_`")
    return first.startswith("live") or not claimslint.is_closed(state)


def claim_holds(lane, rev, matcher, keys, root=ROOT):
    """({key: {hold}}, {key: {unparsed mention}}) from the LIVE rows of docs/claims.md at REV (`scope_fields`)."""
    sys.path.insert(0, str(ROOT / "tools"))
    import claimslint
    text = read_blobs(rev, ["docs/claims.md"], root).get("docs/claims.md", "")
    out, unparsed = {}, {}
    for _, line in claimslint.table_rows(text):
        cells = claimslint.split_cells(line)
        if not cells or len(cells) != 3 or not claim_live(cells[2], claimslint):
            continue
        held = scope_fields(cells[1], keys)
        for k in held:
            out.setdefault(k, set()).add(f"claim:{cells[0]}")
        for k in matcher.keys_in(cells[1]) - held:
            unparsed.setdefault(k, set()).add(f"unparsed:claim:{cells[0]}")
    return out, unparsed


def lane_promotions(rev, lane, rows, root=ROOT):
    """Keys FUNCTIONAL at REV and at merge-base(REV, LANE) but not at LANE."""
    base = git("merge-base", rev, lane, root=root).strip()
    at_lane, _ = functional_at(lane, root)
    at_base, _ = functional_at(base, root) if base else ({}, [])
    return {k for k in rows if k in at_base and k not in at_lane}


def is_commit(rev, root=ROOT):
    try:
        git("rev-parse", "--verify", "--quiet", rev + "^{commit}", root=root)
        return True
    except GitError:
        return False


def resolve_lanes(lanes, tasks, root=ROOT):
    """([(name, rev)], [missing names]) for --holds. LANES (`--lanes`): `NAME` or `NAME=REV` (a pinned tip), each named on
    stderr when missing. Without LANES: those of DEFAULT_LANES that exist, silently. Then every live task's lane not listed
    yet: its `run_lane`/`lane` when that is a ref, else the branch checked out in its `worktree` (a queue lane such as `lane1`
    names no branch), else skipped silently."""
    out, missing = [], []
    for item in lanes or ():
        name, _, rev = item.partition("=")
        if is_commit(rev or name, root):
            out.append((name, rev or name))
        else:
            missing.append(item)
    if lanes is None:
        out = [(n, n) for n in DEFAULT_LANES if is_commit(n, root)]
    names = {n for n, _ in out} | {m.partition("=")[0] for m in missing}
    for t in tasks:
        if t.get("state") not in LIVE_STATES:
            continue
        cand = [t.get("run_lane"), t.get("lane")]
        wt = t.get("worktree")
        if wt and Path(wt).is_dir():
            r = subprocess.run(["git", "-C", wt, "symbolic-ref", "--short", "-q", "HEAD"], capture_output=True, text=True,
                               stdin=subprocess.DEVNULL)
            cand.append(r.stdout.strip() if r.returncode == 0 else None)
        for c in cand:
            if c and c in names:
                break
            if c and is_commit(c, root):
                out.append((c, c))
                names.add(c)
                break
    return out, missing


def census(rev, holds=False, lanes=None, root=ROOT, tasks=None, tasks_file=None):
    sha = git("rev-parse", "--verify", rev + "^{commit}", root=root).strip()
    rows, helpers = functional_at(sha, root)
    table = census_table(read_blobs(sha, [CENSUS], root).get(CENSUS, ""))
    present = census_presence(sha, table.keys() - rows.keys(), root)
    table, origins, reasons = carry_census(rows, table, present)
    ids = {k: table[k][0] for k in rows if k in table}
    matcher = Matcher(rows, ids)
    passes = newest_pass(sha, matcher, root)
    out = []
    for k in sorted(rows, key=lambda k: (ids.get(k, "F999"), k)):
        fid, disp = table.get(k, ("-", "-"))
        excl = ("R" if disp.startswith("R") else "") + (";R4" if handasm.census_key(k) else "")
        out.append({"key": k, "id": fid, "disp": disp, "r4": handasm.census_key(k),
                    "excluded": excl.lstrip(";"), "newest": passes.get(k, "-"), "holds": [], "unparsed": [],
                    "why": [], "origin": origins.get(k, reasons.get(k, "-"))})
    notes, why, lane_list = [f"fnlcensus: {k}: {v}" for k, v in sorted(reasons.items())], {}, []
    if holds:
        tasks = servbot_tasks(tasks_file) if tasks is None else tasks
        th, tu = task_holds(tasks, matcher, why)
        lane_list, missing = resolve_lanes(lanes, tasks, root)
        notes += [f"fnlcensus: lane ref {n} missing, skipped" for n in missing]
        ch, cu, prom = {}, {}, {}
        for name, lane in lane_list:
            for found, into in zip(claim_holds(name, lane, matcher, rows, root), (ch, cu)):
                for k, v in found.items():
                    into.setdefault(k, set()).update(v)
            for k in lane_promotions(sha, lane, rows, root):
                prom.setdefault(k, set()).add(f"promoted:{name}")
        for r in out:
            k = r["key"]
            r["holds"] = sorted(set(th.get(k, []))) + sorted(ch.get(k, ())) + sorted(prom.get(k, ()))
            r["unparsed"] = sorted(set(tu.get(k, []))) + sorted(cu.get(k, ()))
            r["why"] = [why[(k, h)] for h in r["holds"] + r["unparsed"] if (k, h) in why]
    eff = effort(sha, matcher, lane_list, root)
    for r in out:
        r["effort"] = eff.get(r["key"], [])
        r["exhausted"] = exhausted(r["effort"])
    return sha, out, helpers, notes


def summary(sha, rows, helpers, holds):
    cen = [r for r in rows if r["id"] != "-"]
    excl = [r for r in cen if r["excluded"]]
    n_r = sum(1 for r in excl if r["disp"].startswith("R"))
    n_r4 = sum(1 for r in excl if r["r4"] and not r["disp"].startswith("R"))
    opn = [r for r in cen if not r["excluded"]]
    s = f"fnlcensus: REV {sha[:10]}: {len(cen)} census rows / {len(excl)} excluded (R {n_r}, R4 {n_r4}) / {len(opn)} open"
    if holds:
        held = [r for r in opn if r["holds"]]
        loose = [r for r in opn if r["unparsed"] and not r["holds"]]
        s += f" / {len(held)} held / {len(loose)} unparsed / {len(opn) - len(held) - len(loose)} open not held"
    n_ex = sum(1 for r in opn if r["exhausted"])
    n_un = sum(1 for r in opn if r["exhausted"] is None)
    n_new = sum(1 for r in opn if r["newest"].endswith(" unparsed"))
    n_eff = sum(1 for r in opn for _, m, f in r["effort"] if m is None or f is None)
    return s + (f"; {len(rows) - len(cen)} uncensused; {len(helpers)} helpers skipped; {n_ex} open exhausted; "
                f"unparsed: {n_new} newest figures, {n_eff} pass efforts, {n_un} exhausted flags")


def state_of(r):
    if r["excluded"]:
        return "excluded " + r["excluded"]
    return "held" if r["holds"] else "unparsed" if r["unparsed"] else "open"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("rev", nargs="?", default="HEAD")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--md", action="store_true", help="Markdown table, then the summary")
    g.add_argument("--summary", action="store_true", help="the summary line only")
    ap.add_argument("--holds", action="store_true", help="mark held rows (servbot ls, briefs, lane claims and tips)")
    ap.add_argument("--lanes", help="comma list of lane refs for --holds, each NAME or NAME=REV (default: those of %s that "
                    "exist)" % ",".join(DEFAULT_LANES))
    ap.add_argument("--why", action="store_true", help="add a column naming the brief line of each task hold (--holds)")
    ap.add_argument("--tasks", metavar="FILE", help="a saved `servbot ls --json` instead of the live queue (--holds)")
    a = ap.parse_args(argv)
    try:
        sha, rows, helpers, notes = census(a.rev, a.holds, a.lanes.split(",") if a.lanes else None,
                                           tasks_file=a.tasks)
    except (GitError, subprocess.SubprocessError, ValueError) as e:
        print(f"fnlcensus: {e}", file=sys.stderr)
        return 2
    for n in notes:
        print(n, file=sys.stderr)
    if a.md:
        print("| ID | Unit:function | Disposition | State | Holds | Newest form pass | Effort | Exhausted | Census origin / reason |"
              + (" Why |" if a.why else ""))
        print("|---|---|---|---|---|---|---|---|---|" + ("---|" if a.why else ""))
        for r in rows:
            cells = [r["id"], f"`{r['key']}`", r["disp"], state_of(r), ", ".join(r["holds"] + r["unparsed"]) or "-", r["newest"],
                     effort_text(r["effort"]), exhausted_text(r["exhausted"]), r["origin"]] + ([", ".join(r["why"]) or "-"] if a.why else [])
            print("| " + " | ".join(c.replace("|", "\\|") for c in cells) + " |")
        print()
        if helpers:
            print("Helpers skipped: " + ", ".join(f"`{h[1]}` ({h[0]}:{h[2]})" for h in helpers))
            print()
    elif not a.summary:
        for r in rows:
            print("\t".join([r["id"], r["key"], r["disp"], state_of(r), ",".join(r["holds"] + r["unparsed"]) or "-", r["newest"],
                             effort_text(r["effort"]), exhausted_text(r["exhausted"]), r["origin"]]
                            + ([",".join(r["why"]) or "-"] if a.why else [])))
    print(summary(sha, rows, helpers, a.holds))
    return 0


if __name__ == "__main__":
    sys.exit(main())
