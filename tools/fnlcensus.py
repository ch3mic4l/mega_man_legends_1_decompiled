#!/usr/bin/env python3
"""The live FUNCTIONAL census as one command (m7-censustool1).

    .venv/bin/python tools/fnlcensus.py [REV] [--md | --summary] [--holds [--why] [--tasks FILE]] [--lanes A,B=REV,...]

One row per FUNCTIONAL function at REV (default HEAD), read from git objects only (no checkout, no build):
- A row is an `INCLUDE_ASM("dir", Name)` in the PS1 arm of a `#ifdef NON_MATCHING` block (`#else`; the `#if` arm of
  `#ifndef NON_MATCHING`) in a game C file (`src/**.c` outside `src/pc/`). Its key is `unit/file-stem:Name`
  (`main/game_800485E4:Hud_step`, `st09/text_801178B4:Stg_watch_update`), as in the census table.
- A *helper* is a C definition in a NON_MATCHING C arm with no INCLUDE_ASM of its own (`static inline Pose_slot`, `static
  Bdc8_clear`, `static __inline__ Stg_copy_position`): a piece of a FUNCTIONAL body, never a row; skipped with a count (and
  listed with `--md`). Rows come from INCLUDE_ASM, never from the first definition in a block, so a helper standing before its
  function cannot hide it (the m7-backlogplan2 hand census lost 10 rows that way: 209 instead of 219 at `ca63dca0a1`).
- Census ID and disposition: `docs/hard/hard-m7-fnlcensus1.md` "Full inventory coverage" at REV. A row with no census ID is
  counted as `uncensused` (FUNCTIONAL since the census), never dropped.
- Excluded: disposition `R` (`R`, `R; N`: an exact refused form, FC-Q1) or a `main/game_80017618` row (R4, user 2026-11-30 FM8-R).
- Newest form pass: the newest table row in `docs/hard/hard-m7-*.md` at REV (the census itself left out) naming the row, by F-id
  (any `F\\d{3}` in the row's first cell) or else by name (the function name as a word in the first two cells; a name that several
  rows share also needs the row's unit or file stem in those cells). Cells split on unescaped `|` only (`\\|` stays in the cell).
  Newest = the doc git added last (ties: path), then the last such row in it. Shown as `doc:line figure` (the third cell).

Effort (m7-censustool2): per row, each form pass's minutes and form count, from every `docs/hard/hard-m7-*.md` table whose
header has a minutes column (the astrapass, fablepass, opusform and astrafar layouts) and whose row's first cell holds the
row's F-id; a task's logs are one pass (`opusform1` and `opusform1-variants`). Forms: a `Trials`/`Forms` column, else the
largest `N forms`/`variants`/`trials` in the row (`?` when none). `exhausted`: at least two passes with >= 25 min and >= 5
forms each. Without `--holds` only REV's logs count; with it also the logs a lane ref has and REV has not (a pass not merged).

`--holds` (reads Servbot and lane refs; read-only: `servbot ls --json`, or `--tasks FILE`, a saved copy of it, and git
objects) marks open rows held:
- `task:ID` a queued, ready, running or parked code task whose brief's `## Rows` section names the row (F-id, or the name as
  above); a brief with no `## Rows` section is read in its title and `## Do` section instead, by F-id only, skipping an
  F-id that follows another task's name on its line (`astrafar3: F002` in a naming brief); marked `task-do:ID`.
- `task-why:ID` any such brief whose `## Why` or `## Do` prose names the row by F-id with the row's function in backticks in
  the same paragraph and sentence (`F101 main `Camera_build_eye` 63 -> 6`; slash families `Model_split_quad`/`_copy` and
  `Map_walk_models_mode01/23` written out); a bare F-id or a backticked name alone is context, not a hold.
- `claim:LANE` a LIVE row (state `live...`, or open by claimslint's test) of `docs/claims.md` at a lane ref whose scope names it (same match).
- `promoted:LANE` FUNCTIONAL at REV and at the merge base of REV and the lane ref, but not at the lane ref (promoted there, not
  merged yet).
`--why` adds a column naming the brief line (`m7-opusform1-r1-task.md:13`) of each task hold.
Lane refs: `--lanes` (comma list; `NAME=REV` pins a lane's tip; a missing one is named on stderr), or the refs of the default
list below that exist (silently); plus every live Servbot task's lane: its `run_lane`/`lane` when that is a ref, else the
branch checked out in its worktree (a queue lane such as `lane1` names none), else skipped silently.

Output: one tab-separated row per function then the summary line (default), a Markdown table then the summary (`--md`), or the
summary line alone (`--summary`). Columns: ID, key, disposition, state, holds, newest form pass, effort, exhausted[, why].
Summary: `fnlcensus: REV SHA: N census rows / X excluded (R a, R4 b) / O open[ / H held / F open not held]; U uncensused; K
helpers skipped; E open exhausted`. Exit 0, 2 on a usage or git error.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CENSUS = "docs/hard/hard-m7-fnlcensus1.md"
R4_UNIT = "main/game_80017618"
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
    """`src/ovl/st09/text_801178B4.c` -> `st09/text_801178B4`; `src/main/game.c` -> `main/game`."""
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
        cols, measured = [2], []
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
            fig = next((cells[i] for i in cols if i < len(cells) and cells[i]), "")
            fig = re.sub(r"\s+", " ", fig)[:40]
            for k in keys:
                if k not in best or (rank, ln) >= best[k][0]:
                    best[k] = ((rank, ln), f"{Path(p).name}:{ln} {fig}".rstrip())
    return {k: v[1] for k, v in best.items()}


MINUTES = re.compile(r"\bmin(?:ute)?s?\b", re.I)
COUNT = re.compile(r"\b(?:trials?|forms?|attempts?|variants?)\b", re.I)
NUMBER_WORDS = ("zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen "
                "seventeen eighteen nineteen twenty").split()
FORMS = re.compile(r"\b(\d+|" + "|".join(NUMBER_WORDS) + r")\s+(?:[a-z-]+\s+){0,2}?(?:forms?|variants?|trials?|candidates?)\b",
                   re.I)
EXHAUSTED = (2, 25, 5)          # passes, minutes, forms (m7-backlogplan3: two passes, each >= 25 min and >= 5 forms)
# Minutes that are no active form work (m7-censustool2fix1): a column labelled queue/wait/wall/run/runtime/elapsed, or a table
# whose prose before it says its minutes include queued/running job time (`Minutes approximate elapsed row work including
# queued and running farm time`, docs/hard/hard-m7-astrapass9.md).
NOT_ACTIVE = re.compile(r"\b(?:queue\w*|queuing|wait\w*|wall|runs?|running|run-?time|elapsed)\b", re.I)
NOT_ACTIVE_PROSE = re.compile(
    r"\b(?:minutes?|times?)\b[^.]*?\binclud\w*\b(?:(?!\bexclud\w*\b|\bnot\b|\bwithout\b)[^.])*?"
    r"\b(?:queue\w*|queuing|wait\w*|running|run[ -]?time|wall|elapsed)\b"
    r"|\bminutes?\s+(?:are|is|approximate|measure|count)\s+(?:\w+\s+){0,2}?(?:wall|elapsed|queue\w*)\b", re.I)


def active_minutes_header(h):
    """True when header cell H is a minutes column of active form work (no clock span, no queue/wall/runtime label)."""
    return bool(MINUTES.search(h)) and not CLOCK.search(MINUTES.sub("", h)) and not NOT_ACTIVE.search(h)


def pass_label(path):
    """`docs/hard/hard-m7-opusform1-variants.md` -> `opusform1` (a task's appendix is the same pass)."""
    m = re.match(r"hard-m7-([a-z0-9]+)", Path(path).name)
    return m.group(1) if m else Path(path).stem


def lead_int(cell):
    m = re.match(r"\W*?(\d+)", cell or "")
    return int(m.group(1)) if m else None


def effort_rows(path, text, matcher):
    """[(key, label, minutes, forms or None)] of one hard log: every row of a table whose header has a minutes column (the
    astrapass, fablepass, opusform and astrafar layouts) and whose first cell holds a census F-id. Minutes: the first number of
    that cell (`25 + permuter` is 25); a row without one is no pass. Forms: the first count column (`Trials`, `Forms`) with a
    number, else the largest `N forms`/`variants`/`trials`/`candidates` in the row's later cells, the number in digits or words
    and up to two words before the noun (`about 55 forms`, `(11 forms, best 4)`, `Twelve forms`, `24 scratch trials`), else
    None (shown `?f`; such a pass never counts toward `exhausted`). Only active form-work minutes count: a minutes column
    labelled queue/wait/wall/run/runtime/elapsed, or any table whose prose since the last heading or table says its minutes
    include queued/running/elapsed time (`NOT_ACTIVE_PROSE`), gives no row (m7-censustool2fix1)."""
    out, lines, mcol, ccols, prose = [], text.splitlines(), None, [], []
    for ln, line in enumerate(lines, 1):
        cells = split_row(line)
        if not cells:
            if line.lstrip().startswith("#"):
                prose = []
            elif line.strip():
                prose.append(line)
            continue
        nxt = split_row(lines[ln]) if ln < len(lines) else None
        if nxt and all(re.fullmatch(r":?-+:?", c) for c in nxt):
            mcol = None
            if not NOT_ACTIVE_PROSE.search(" ".join(prose)):
                mcol = next((i for i, h in enumerate(cells) if i and active_minutes_header(h)), None)
            prose = []
            ccols = [i for i, h in enumerate(cells) if i and i != mcol and COUNT.search(h)]
            continue
        prose = []
        if mcol is None or mcol >= len(cells) or not FID.search(cells[0]):
            continue
        minutes = lead_int(cells[mcol])
        if minutes is None:
            continue
        forms = next((lead_int(cells[i]) for i in ccols if i < len(cells) and lead_int(cells[i]) is not None
                      and re.match(r"\W*\d", cells[i])), None)
        if forms is None:
            found = [int(n) if n.isdigit() else NUMBER_WORDS.index(n.lower()) for c in cells[1:] for n in FORMS.findall(c)]
            forms = max(found) if found else None
        for k in matcher.keys_in(cells[0], names=False):
            out.append((k, pass_label(path), minutes, forms))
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
            om, of = cur.get(label, (0, None))
            cur[label] = (max(m, om), f if of is None else (of if f is None else max(f, of)))
    return {k: [(lab, m, f) for lab, (m, f) in v.items()] for k, v in out.items()}


def exhausted(passes):
    n, mins, forms = EXHAUSTED
    return sum(1 for _, m, f in passes if m >= mins and (f or 0) >= forms) >= n


def effort_text(passes):
    return "; ".join(f"{lab} {m}m/{'?' if f is None else f}f" for lab, m, f in passes) or "-"


IDENTITY = re.compile(r"^\W*(?:id|f-?id|rows?|units?|functions?|files?|names?|family|symbols?|overlays?|copies|stages?)\b"
                      r"|^\s*(?:#|no\.?)\s*$|\bunit and function\b|\bunit:function\b", re.I)
SIZE = re.compile(r"^\W*(?:size|bytes?|b)\W*(?:b|bytes?)?\W*$", re.I)      # a bare size column is no result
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
    best or before/after figure (an arrow that is no clock span), then lines, then result/outcome/stopping reason, then the
    first later column that is no bare size (`Bytes`); the first non-empty one is shown. So a two-column table (`Unit and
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
    rest = [i for i in range(n_id, len(header)) if not SIZE.search(header[i])]
    return cols + [rest[0] if rest else n_id], measured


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


def task_stem(tid):
    """`mml-m7-astrafar3-r1` -> `astrafar3`."""
    return re.sub(r"-r\d+$", "", re.sub(r"^(mml-)?(m7-)?", "", tid))


def own_fids(text, own, stems):
    """The F-ids of TEXT a brief claims as its own: on each line, an F-id after another task's name (`astrafar3: F002`) belongs
    to that task, not to OWN; the name of OWN, or a line start, gives it back."""
    names = sorted(stems, key=len, reverse=True)
    tok = re.compile(r"\b(?:m7-)?(" + "|".join(map(re.escape, names)) + r")\b|\b(F\d{3})\b") if names else FID
    out = set()
    for line in text.splitlines():
        owner = own
        for m in tok.finditer(line):
            if names and m.group(1):
                owner = m.group(1)
            elif owner == own:
                out.add(m.group(2) if names else m.group(0))
    return out


ITEM = re.compile(r"^\s*(?:\d+[.)]|[-*+])\s+|^\|")
STRETCH = re.compile(r"^\s*(?:(?:\d+[.)]|[-*+])\s+)?[*_]*stretch\b", re.I)
LABEL = re.compile(r"^[*_]*[A-Za-z][\w' /-]{0,30}:")        # an unindented "Not yours:", "Per row:" starts a new paragraph
NEGATIVE = re.compile(r"\bnot (?:yours|ours|this task'?s?)\b|\btaken by\b|\btook\b|\bholds?\b|\bheld by\b|\bwaits? for\b"
                      r"|\bbelongs? to\b|\bowned by\b|\blater batch\b|\bdo not\b|\bdon't\b", re.I)


def rows_items(text):
    """The list items of a `## Rows` section (numbered or bulleted, table rows, a `Stretch` line), each joined with its
    indented or unlabelled continuation lines; prose paragraphs and labelled lines (`Not yours: ...`) are not items."""
    items, cur = [], None
    for line in text.splitlines():
        if not line.strip():
            cur = None
        elif ITEM.match(line) or STRETCH.match(line):
            if line.startswith("|") and all(re.fullmatch(r":?-+:?", c) for c in split_row(line) or ["x"]):
                cur = None
                continue
            cur = [line]
            items.append(cur)
        elif LABEL.match(line):
            cur = None
        elif cur is not None:
            cur.append(line)
    return [" ".join(x.strip() for x in it) for it in items]


TASKLIKE = re.compile(r"(?=(?:.*[a-z]){4})[a-z][a-z0-9]{4,}\d")   # `astrafar2`, `fablepass6`; never a unit (`st07`) or a word


def kept_clauses(text, other):
    """TEXT's clauses (split at `;`, parentheses and sentence ends) minus the negative ones: a clause that is negative or names
    another task drops itself and the rest of its parenthesis, or of its sentence outside parentheses (`Not yours: F217 (st19)
    and F202 ...` drops the whole sentence; `F002 (...; fablepass6 took F037)` keeps F002)."""
    out, depth, skip = [], 0, None
    for tok in re.split(r"([;()]|\.\s|\.$|\n)", text):
        if tok == "(":
            depth += 1
        elif tok == ")":
            depth = max(depth - 1, 0)
            if skip is not None and depth < skip:
                skip = None
        elif tok in (";", "\n") or (tok and tok[0] == "." and not tok[1:].strip()):
            if depth == 0 and tok != ";" and skip == 0:
                skip = None
        elif skip is None and tok.strip():
            if NEGATIVE.search(tok) or (other and other.search(tok)):
                skip = depth
            else:
                out.append(tok)
    return out


def assigned_keys(text, own, stems, matcher):
    """The rows a brief's `## Rows` section assigns to its own task (m7-censustool1fix1): every key its items name, minus the
    clauses `kept_clauses` drops (`Not yours: F217`, `astrafar2 holds F040`, `taken by ...`, `fablepass6 took ...`); a Stretch
    item gives only the row(s) of its first clause that names one. Prose and labelled lines outside items are not
    assignments; a section without items falls back to its whole text, filtered the same way."""
    others = sorted((s for s in stems if s != own and TASKLIKE.fullmatch(s)), key=len, reverse=True)
    other = re.compile(r"(?<![\w/.-])(?:m7-)?(?:" + "|".join(map(re.escape, others)) + r")(?![\w/-]|\.\w)") if others else None
    items = rows_items(text) or [text]
    out = set()
    for it in items:
        clauses = kept_clauses(it, other)
        if not STRETCH.match(it):
            out |= matcher.keys_in(" ".join(clauses))
            continue
        for i, c in enumerate(clauses):
            ctx = matcher.keys_in(c + " " + (clauses[i + 1] if i + 1 < len(clauses) else ""))
            first = {k for k in ctx if k in matcher.keys_in(c, names=False) or word(k.split(":", 1)[1], c)}
            if first:
                out |= first
                break
    return out


BACKTICK = re.compile(r"`([^`\n]+)`")


def paragraphs(text, first):
    """[(first line number, text)] of TEXT (starting at line FIRST): split at blank lines and at each list item's start."""
    out, cur = [], None
    for ln, line in enumerate(text.splitlines(), first):
        if not line.strip():
            cur = None
            continue
        if cur is None or re.match(r"^\s*(?:\d+[.)]|[-*+])\s+", line):
            cur = [ln, line]
            out.append(cur)
        else:
            cur[1] += "\n" + line
    return [tuple(p) for p in out]


def ticked_names(para):
    """The words in PARA's backticks, with slash families written out: `Map_walk_models_mode01/23` also gives
    `Map_walk_models_mode23`, and `Model_split_quad`/`_copy` (or `Model_split_quad/_copy`) gives `Model_split_quad_copy`."""
    para = re.sub(r"`(\w+)`\s*/\s*`(\w+)`", r"`\1/\2`", para)
    out = set()
    for span in BACKTICK.findall(para):
        out |= set(re.findall(r"\w+", span))
        for fam in re.findall(r"\w+(?:/\w+)+", span):
            head, *rest = fam.split("/")
            for r in rest:
                if r.startswith("_"):
                    out.add(head + r)
                elif len(r) < len(head):
                    out.add(head[:-len(r)] + r)
    return out


def prose_holds(text, stems, own, matcher):
    """{key: line} of the rows a brief names in its `## Why` and `## Do` prose (m7-censustool2): an F-id counts only when the
    same paragraph (a list item is its own), and within it the same sentence (split after `.` or `;`), also names that row's
    function in backticks (`F101 main `Camera_build_eye` 63 -> 6`), both the F-id and the name in clauses `kept_clauses` keeps (not `held
    by`, `not yours`, another task's name). A bare F-id (`fablepass5's F233 method`), or a backticked name with no F-id of its
    own in its sentence (`Stg_watch_update` cited as context), is no hold. LINE: the brief line of the F-id."""
    others = sorted((x for x in stems if x != own and TASKLIKE.fullmatch(x)), key=len, reverse=True)
    other = re.compile(r"(?<![\w/.-])(?:m7-)?(?:" + "|".join(map(re.escape, others)) + r")(?![\w/-]|\.\w)") if others else None
    lines = text.splitlines()
    out = {}
    for title in ("Why", "Do"):
        m = re.search(r"^## " + title + r"\b.*$", text, re.M)
        if not m:
            continue
        body = section(text, title)
        first = text[:m.start()].count("\n") + 1      # the body starts with the heading line's own newline
        for start, para in paragraphs(body, first):
            pairs = set()
            for sent in re.split(r"(?<=[.;])\s+", para):
                kept = " ".join(kept_clauses(sent, other))     # both halves from kept text (m7-censustool2fix1)
                ticked = ticked_names(kept)
                if ticked:
                    pairs |= {(f, n) for f in FID.findall(kept) for n in ticked}
            for k, fid in matcher.ids.items():
                if (fid, k.split(":", 1)[1]) in pairs:
                    ln = next((i for i in range(start, start + para.count("\n") + 1)
                               if re.search(r"\b" + fid + r"\b", lines[i - 1])), start)
                    out.setdefault(k, ln)
    return out


def source_line(text, key, matcher):
    """The first brief line naming KEY (its F-id, else its function name as a word), or 0."""
    fid, name = matcher.ids.get(key), key.split(":", 1)[1]
    for ln, line in enumerate(text.splitlines(), 1):
        if (fid and re.search(r"\b" + fid + r"\b", line)) or word(name, line):
            return ln
    return 0


def task_holds(tasks, matcher, why=None):
    """{key: [hold]} from the live code tasks' briefs: `## Rows` (`task:`), else the title and `## Do` by F-id (`task-do:`),
    and in every brief the `## Why`/`## Do` prose (`task-why:`, `prose_holds`). WHY (a dict) gets {(key, hold): brief:line}."""
    stems = {task_stem(t["id"]) for t in tasks if t.get("id")}
    out = {}
    for t in tasks:
        if t.get("state") not in LIVE_STATES or t.get("role") != "code" or not t.get("brief"):
            continue
        try:
            text = Path(t["brief"]).read_text(errors="replace")
        except OSError:
            continue
        rows = section(text, "Rows")
        if rows is not None:
            keys, tag = assigned_keys(rows, task_stem(t["id"]), stems, matcher), "task:"
        else:                 # no row list: the title and Do section, by the brief's own census F-ids only
            fids = own_fids(text.splitlines()[0] + "\n" + (section(text, "Do") or ""), task_stem(t["id"]), stems)
            keys, tag = {k for k, i in matcher.ids.items() if i in fids}, "task-do:"
        tid, name = t["id"].removeprefix("mml-"), Path(t["brief"]).name
        found = {k: (tag + tid, source_line(text, k, matcher)) for k in keys}
        for k, ln in prose_holds(text, stems, task_stem(t["id"]), matcher).items():
            found.setdefault(k, ("task-why:" + tid, ln))
        for k, (hold, ln) in found.items():
            out.setdefault(k, []).append(hold)
            if why is not None:
                why[(k, hold)] = f"{name}:{ln}"
    return out


def claim_live(state, claimslint):
    """A claims row is LIVE when its state's first clause starts with `live` (the rows lanes write today) or claimslint calls it
    open (in progress, in review, queued, parked, ...); `released`, `done` and the rest are over."""
    first = re.split(r"[:;(]", state.lower(), maxsplit=1)[0].strip(" *_`")
    return first.startswith("live") or not claimslint.is_closed(state)


def claim_holds(lane, rev, matcher, root=ROOT):
    sys.path.insert(0, str(ROOT / "tools"))
    import claimslint
    text = read_blobs(rev, ["docs/claims.md"], root).get("docs/claims.md", "")
    out = {}
    for _, line in claimslint.table_rows(text):
        cells = claimslint.split_cells(line)
        if not cells or len(cells) != 3 or not claim_live(cells[2], claimslint):
            continue
        for k in matcher.keys_in(cells[1]):
            out.setdefault(k, set()).add(f"claim:{cells[0]}")
    return out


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
    ids = {k: table[k][0] for k in rows if k in table}
    matcher = Matcher(rows, ids)
    passes = newest_pass(sha, matcher, root)
    out = []
    for k in sorted(rows, key=lambda k: (ids.get(k, "F999"), k)):
        fid, disp = table.get(k, ("-", "-"))
        excl = ("R" if disp.startswith("R") else "") + (";R4" if k.split(":")[0] == R4_UNIT else "")
        out.append({"key": k, "id": fid, "disp": disp, "r4": k.split(":")[0] == R4_UNIT,
                    "excluded": excl.lstrip(";"), "newest": passes.get(k, "-"), "holds": [], "why": []})
    notes, why, lane_list = [], {}, []
    if holds:
        tasks = servbot_tasks(tasks_file) if tasks is None else tasks
        th = task_holds(tasks, matcher, why)
        lane_list, missing = resolve_lanes(lanes, tasks, root)
        notes += [f"fnlcensus: lane ref {n} missing, skipped" for n in missing]
        ch, prom = {}, {}
        for name, lane in lane_list:
            for k, v in claim_holds(lane, lane, matcher, root).items():
                ch.setdefault(k, set()).update(v)
            for k in lane_promotions(sha, lane, rows, root):
                prom.setdefault(k, set()).add(f"promoted:{name}")
        for r in out:
            k = r["key"]
            r["holds"] = sorted(set(th.get(k, []))) + sorted(ch.get(k, ())) + sorted(prom.get(k, ()))
            r["why"] = [why[(k, h)] for h in r["holds"] if (k, h) in why]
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
        s += f" / {len(held)} held / {len(opn) - len(held)} open not held"
    n_ex = sum(1 for r in opn if r.get("exhausted"))
    return s + f"; {len(rows) - len(cen)} uncensused; {len(helpers)} helpers skipped; {n_ex} open exhausted"


def state_of(r):
    return "excluded " + r["excluded"] if r["excluded"] else ("held" if r["holds"] else "open")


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
        print("| ID | Unit:function | Disposition | State | Holds | Newest form pass | Effort | Exhausted |"
              + (" Why |" if a.why else ""))
        print("|---|---|---|---|---|---|---|---|" + ("---|" if a.why else ""))
        for r in rows:
            cells = [r["id"], f"`{r['key']}`", r["disp"], state_of(r), ", ".join(r["holds"]) or "-", r["newest"],
                     effort_text(r["effort"]), "yes" if r["exhausted"] else "-"] + ([", ".join(r["why"]) or "-"] if a.why else [])
            print("| " + " | ".join(c.replace("|", "\\|") for c in cells) + " |")
        print()
        if helpers:
            print("Helpers skipped: " + ", ".join(f"`{h[1]}` ({h[0]}:{h[2]})" for h in helpers))
            print()
    elif not a.summary:
        for r in rows:
            print("\t".join([r["id"], r["key"], r["disp"], state_of(r), ",".join(r["holds"]) or "-", r["newest"],
                             effort_text(r["effort"]), "yes" if r["exhausted"] else "-"]
                            + ([",".join(r["why"]) or "-"] if a.why else [])))
    print(summary(sha, rows, helpers, a.holds))
    return 0


if __name__ == "__main__":
    sys.exit(main())
