#!/usr/bin/env python3
"""Split docs/naming.md and docs/naming-log.md into one file per unit (m7-namesplit1, user 2026-11-26 speedup items 5.2 and 12.1).

The two files had grown to 3.3 MB and 1.4 MB: every lane read, edited and merged them. After the split:

  docs/naming.md               the hub: the rules (Rules, The naming pass, File names, Where names live, Renaming a symbol)
                               and an index of the parts
  docs/naming/<unit>.md        the name-table rows of one unit (logo, support, stNN, shl_NN; main in two parts by address,
                               main-80010000 and main-80040000; `other` for a row whose Address cell names no unit), each
                               under its original section heading and table header
  docs/naming/notes.md         the prose of those sections (headings and text, the tables left out), in the old order
  docs/naming-log.md           the hub: the title, the old head text and an index of the parts
  docs/naming-log/<unit>.md    the per-task `## ` sections, each in the file of the unit it names most (`general` for none;
                               main's sections by the main addresses they name, main-80010000 or main-80040000)

Why per unit and not per month for the log: 473 of its 594 sections carry no date, and the whole log spans 2026-10-30 to
2026-11-27, so a month split gives two files, November's 1.35 MB; per unit the largest part is under 250 KB.

Both splits are pure functions of the file text, so a lane branch that still has the old single files merges through
the same function (`merge`): its merge base and its tip are split, and each part's change is merged three ways into the
split file in the working tree (as tools/playthrough_split.py does for docs/pc-playthrough.md).

  split                    split both files in place (once; refused when a file is already split)
  check [FILE...]          print the parts each old-format FILE (default: both, at HEAD) would give, change nothing
  verify OLD [NEW]         prove the split of OLD's two old files: the parts in the working tree (or at revision NEW) are
                           what `split` gives, and, by an independent reading, every old row line is in exactly one part,
                           in the old order (and the prose in the hub or notes.md, in order)
  merge BASE THEIRS        (in a merge of THEIRS into HEAD, after `git merge --no-commit`) when one side has the old single
                           files and the other the split ones: route the old side's changes since BASE into the split files
                           (the hub is the split side's, with the old side's edits to its retained text, the rules, the
                           File names table and the log's head, merged three ways; its index kept) and stage them; exit
                           10 when a part or a hub has conflicts (markers left, the file left unmerged in the index), 0 when
                           nothing needs routing. The orchestrator's merge of an old-format tip (tools/orch/mergetip.sh)
                           and a lane's Step 0 merge of the split master alike (`git merge --no-ff --no-commit master`,
                           this, then the commit: a merge already committed has both sides split and routes nothing)
Exit 2 on a handled error.
"""
import argparse
import collections
import os
import re
import subprocess
import sys
import tempfile

NAMES = "docs/naming.md"
NAMES_DIR = "docs/naming"
LOG = "docs/naming-log.md"
LOG_DIR = "docs/naming-log"
MARKER = "<!-- naming-split: the name rows live in docs/naming/<unit>.md (tools/namingsplit.py) -->"
LOG_MARKER = "<!-- naming-split: the per-task sections live in docs/naming-log/<unit>.md (tools/namingsplit.py) -->"
MERGE_CONFLICT = 10
NOTES = "notes"
OTHER = "other"
GENERAL = "general"

# the hub's `## ` sections (rules); their `### ` sub-sections are name records and go to the parts
HUB_H2 = ("## Rules", "## The naming pass", "## File names", "## Where names live", "## Renaming a symbol")
UNIT_WORD = r"(?:main|logo|support|st[0-9a-f]{2}|shl_[0-9a-f]{2})"
ROW_UNIT = re.compile(rf"^`?({UNIT_WORD})\b")
MAIN_ADDR = re.compile(r"^`?(?:0x|func_|D_)800[0-9A-Ca-c]")
SEPARATOR = re.compile(r"^\|(?:\s*:?-+:?\s*\|)+\s*$")
HEADING = re.compile(r"^#{2,4} ")


def is_heading(line):
    return bool(HEADING.match(line))


def is_hub_h2(line):
    return line.startswith("## ") and line.startswith(HUB_H2)


MAIN_SPLIT = 0x80040000   # main's rows are two parts (one would be 570 KB, over check_hygiene's 512 KiB): below and from here
ANY_UNIT = re.compile(rf"\b({UNIT_WORD})\b")
ADDR = re.compile(r"\b(?:0x|func_|D_)(80[0-9A-Fa-f]{6})\b")


def main_part(cell):
    m = ADDR.search(cell)
    return "main-80040000" if m and int(m.group(1), 16) >= MAIN_SPLIT else "main-80010000"


def row_unit(line):
    """The part a data row belongs to: the unit word its first cell starts with, else the one unit word the cell holds
    (`0x... / st1a`, `LOGO 0x...`), else main for a main address (`0x800...`, `func_800...` below 0x800D0000), else OTHER.
    A main row goes to main-80010000 or main-80040000 by the cell's first address."""
    cell = line.split("|")[1].strip() if line.count("|") >= 2 else ""
    m = ROW_UNIT.match(cell)
    unit = m.group(1) if m else None
    if unit is None:
        words = set(ANY_UNIT.findall(cell)) | ({"logo"} if re.search(r"\bLOGO\b", cell) else set())
        if len(words) == 1:
            unit = words.pop()
        elif not words and MAIN_ADDR.match(cell):
            unit = "main"
    if unit is None:
        return OTHER
    return main_part(cell) if unit == "main" else unit


def unit_order(name):
    """main, logo, support, the stages, the shells, then other and notes."""
    if name.startswith("main"):
        return (0, name)
    if name == "logo":
        return (1, name)
    if name == "support":
        return (2, name)
    if name.startswith("st"):
        return (3, name)
    if name.startswith("shl_"):
        return (4, name)
    return (5 if name in (OTHER, GENERAL) else 6, name)


# --- docs/naming.md ----------------------------------------------------------------------------------------------------------

def names_part_head(unit):
    if unit == NOTES:
        return ("# Naming notes\n\n"
                "Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the headings and prose of the name "
                "sections, in the old order. Their tables are in `docs/naming/<unit>.md`, each row under the same heading.\n")
    return (f"# Names: {unit}\n\n"
            f"Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of {unit}, each under the "
            "heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under "
            "its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a "
            "row names a section now in `docs/naming-log/<unit>.md`.\n")


def split_names(text):
    """(hub, {part: text}) for an old-format docs/naming.md. Raises ValueError when TEXT is split already."""
    if MARKER in text:
        raise ValueError(f"{NAMES} is split already")
    lines = text.split("\n")
    final = lines.pop() if lines else ""  # "" when the text ends in a newline
    if final != "":
        lines.append(final)
    hub, notes = [], []
    rows = collections.defaultdict(list)     # unit -> [(section id, table id, line)]
    heads = {}                               # section id -> heading line
    tables = {}                              # table id -> (header, separator) or None
    body = False
    section = None
    table = None
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("## "):
            body = not is_hub_h2(line)
        elif line.startswith(("### ", "#### ")):
            body = True
        if not body:
            hub.append(line)
            i += 1
            continue
        if is_heading(line):
            section = len(heads)
            heads[section] = line
            notes.append(line)
            table = None
            i += 1
            continue
        if line.startswith("|"):
            if i == 0 or not lines[i - 1].startswith("|"):
                table = len(tables)
                if i + 1 < len(lines) and SEPARATOR.match(lines[i + 1]):
                    tables[table] = (line, lines[i + 1])
                    i += 2
                    continue
                tables[table] = None
            rows[row_unit(line)].append((section, table, line))
            i += 1
            continue
        notes.append(line)
        i += 1
    parts = {}
    for unit, items in rows.items():
        out = [names_part_head(unit).rstrip("\n")]
        last_section = last_table = object()
        for sec, tab, line in items:
            if sec != last_section:
                out += ["", heads[sec] if sec is not None else "## Names"]
                last_table = object()
            if tab != last_table:
                out.append("")
                if tables[tab] is not None:
                    out += list(tables[tab])
            out.append(line)
            last_section, last_table = sec, tab
        parts[unit] = "\n".join(out) + "\n"
    while notes and notes[-1] == "":
        notes.pop()
    parts[NOTES] = names_part_head(NOTES) + "\n" + "\n".join(notes) + ("\n" if notes else "")
    while hub and hub[-1] == "":
        hub.pop()
    hub_text = "\n".join(hub) + "\n\n" + names_index(parts) + "\n"
    return hub_text, parts


def names_index(parts):
    units = sorted((p for p in parts if p != NOTES), key=unit_order)
    return ("## Names\n\n" + MARKER + "\n"
            "The name table is split per unit (m7-namesplit1, 2026-11-27; it had reached 3.3 MB): the rows of a unit are in "
            "`docs/naming/<unit>.md` (main's in `main-80010000.md` and `main-80040000.md`, by address), each under the section "
            "heading and table header it had here, and the prose of those "
            "sections is in `docs/naming/notes.md`. Find a row with `grep -rn 'ADDRESS\\|NAME' docs/naming/`. A row whose "
            "Address cell names no unit is in `docs/naming/other.md`. Parts: "
            + ", ".join(f"[{u}](naming/{u}.md)" for u in units) + ", [notes](naming/notes.md).")


# --- docs/naming-log.md ------------------------------------------------------------------------------------------------------

LOG_UNITS = (
    (re.compile(r"\b(st[0-9a-f]{2}|shl_[0-9a-f]{2})\b"), None),
    (re.compile(r"\bsrc/main/|\bmain(?= 0x|:|/)|`main`|\b(?:func|D)_800[0-9A-C][0-9A-F]{4}\b"), "main"),
    (re.compile(r"\bsrc/logo/|\blogo(?= 0x|:|/)|`logo`|\bLOGO\b"), "logo"),
    (re.compile(r"\bsrc/ovl/support/|\bsupport(?= 0x|:|/)|`support`|\bSUPPORT\b"), "support"),
)


def log_section_unit(text):
    """The unit a per-task section names most (a tie: the one it names first); GENERAL when it names none."""
    count, first = collections.Counter(), {}
    for rx, unit in LOG_UNITS:
        for m in rx.finditer(text):
            u = unit or m.group(1)
            count[u] += 1
            first[u] = min(first.get(u, m.start()), m.start())
    if not count:
        return GENERAL
    unit = min(count, key=lambda u: (-count[u], first[u]))
    if unit != "main":
        return unit
    # main's sections are two parts, like its name rows: by the main addresses the section names most (a tie: the lower part)
    lo = hi = 0
    for m in ADDR.finditer(text):
        a = int(m.group(1), 16)
        if 0x80010000 <= a < 0x800D0000:
            lo, hi = (lo + 1, hi) if a < MAIN_SPLIT else (lo, hi + 1)
    return "main-80040000" if hi > lo else "main-80010000"


def log_part_head(unit):
    return (f"# Naming log: {unit}\n\n"
            f"Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name "
            f"{unit} most ({GENERAL}: none), in the old order. A new section goes at the end of the part of the unit the task "
            "changed most.\n")


def split_log(text):
    """(hub, {part: text}) for an old-format docs/naming-log.md. Raises ValueError when TEXT is split already."""
    if LOG_MARKER in text:
        raise ValueError(f"{LOG} is split already")
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    first = next((i for i, ln in enumerate(lines) if ln.startswith("## ")), len(lines))
    head = lines[:first]
    sections, cur = [], None
    for ln in lines[first:]:
        if ln.startswith("## "):
            cur = [ln]
            sections.append(cur)
        else:
            cur.append(ln)
    parts = collections.defaultdict(list)
    for sec in sections:
        while len(sec) > 1 and sec[-1] == "":
            sec.pop()
        parts[log_section_unit("\n".join(sec))].append(sec)
    out = {}
    for unit, secs in parts.items():
        body = [log_part_head(unit).rstrip("\n")]
        for sec in secs:
            body += [""] + sec
        out[unit] = "\n".join(body) + "\n"
    while head and head[-1] == "":
        head.pop()
    hub = "\n".join(head) + "\n\n" + log_index(out)
    return hub, out


def log_index(parts):
    units = sorted(parts, key=unit_order)
    return (LOG_MARKER + "\n"
            "The per-task sections are split per unit (m7-namesplit1, 2026-11-27; the file had reached 1.4 MB): "
            "`docs/naming-log/<unit>.md` holds the sections that name that unit most (`general.md`: sections that name none; "
            "main's are in `main-80010000.md` and `main-80040000.md`, by the main addresses a section names most). "
            "Add a new section at the end of the part of the unit your task changed most. Find one with "
            "`grep -rn '^## TASK' docs/naming-log/`. Parts: " + ", ".join(f"[{u}](naming-log/{u}.md)" for u in units) + ".\n")


# --- files -------------------------------------------------------------------------------------------------------------------

def split_all(names_text, log_text):
    """{path: text} of the split layout for the two old-format texts."""
    files = {}
    hub, parts = split_names(names_text)
    files[NAMES] = hub
    files.update({f"{NAMES_DIR}/{u}.md": t for u, t in parts.items()})
    hub, parts = split_log(log_text)
    files[LOG] = hub
    files.update({f"{LOG_DIR}/{u}.md": t for u, t in parts.items()})
    return files


def split_one(path, text):
    """{path: text} for one old-format file (NAMES or LOG)."""
    if path == NAMES:
        hub, parts = split_names(text)
        d = NAMES_DIR
    else:
        hub, parts = split_log(text)
        d = LOG_DIR
    return {path: hub, **{f"{d}/{u}.md": t for u, t in parts.items()}}


def is_split(path, text):
    return (MARKER if path == NAMES else LOG_MARKER) in text


def git(*args, check=True):
    return subprocess.run(["git", *args], check=check, capture_output=True, text=True)


def git_show(rev, path):
    r = git("show", f"{rev}:{path}", check=False)
    if r.returncode != 0:
        raise ValueError(f"{rev}:{path}: {r.stderr.strip() or 'missing'}")
    return r.stdout


def root():
    return git("rev-parse", "--show-toplevel").stdout.strip()


# --- verify: an independent reading of the old files ---------------------------------------------------------------------

def old_rows(text, hub_sections):
    """The old file's row lines in order: every `|` line that is not a table header or separator (naming.md: outside the
    hub's rule sections; naming-log.md: every one)."""
    lines = text.split("\n")
    out, body = [], not hub_sections
    for i, ln in enumerate(lines):
        if hub_sections:
            if ln.startswith("## "):
                body = not ln.startswith(HUB_H2)
            elif ln.startswith(("### ", "#### ")):
                body = True
        if not body or not ln.startswith("|"):
            continue
        if SEPARATOR.match(ln) or (i + 1 < len(lines) and SEPARATOR.match(lines[i + 1]) and not lines[i - 1].startswith("|")):
            continue
        out.append(ln)
    return out


def part_rows(text):
    lines = text.split("\n")
    return [ln for i, ln in enumerate(lines) if ln.startswith("|") and not SEPARATOR.match(ln)
            and not (i + 1 < len(lines) and SEPARATOR.match(lines[i + 1]))]


def subsequence(sub, seq):
    it = iter(seq)
    return all(any(x == y for y in it) for x in sub)


def split_files(top, rev=None):
    """{path: text} of the two hubs and their parts in the working tree, or at REV."""
    out = {}
    if rev is None:
        for d in (NAMES_DIR, LOG_DIR):
            for f in sorted(os.listdir(os.path.join(top, d))) if os.path.isdir(os.path.join(top, d)) else []:
                if f.endswith(".md"):
                    out[f"{d}/{f}"] = open(os.path.join(top, d, f), encoding="utf-8").read()
        for p in (NAMES, LOG):
            out[p] = open(os.path.join(top, p), encoding="utf-8").read()
        return out
    names = git("ls-tree", "-r", "--name-only", rev, "--", NAMES_DIR, LOG_DIR).stdout.split()
    for p in [NAMES, LOG] + [n for n in names if n.endswith(".md")]:
        out[p] = git_show(rev, p)
    return out


def verify(rev, top, new=None):
    names_old, log_old = git_show(rev, NAMES), git_show(rev, LOG)
    want = split_all(names_old, log_old)
    problems = []
    on_disk = split_files(top, new)
    def eof(t):  # blank lines at the end aside (the split commit's notes.md kept the old file's; `git diff --check` refuses them)
        return None if t is None else t.rstrip("\n") + "\n"
    for p in sorted(set(want) | set(on_disk)):
        if eof(want.get(p)) != eof(on_disk.get(p)):
            problems.append(f"{p}: differs from `split` of {rev}")
    report = []
    for old, d, hub_sections, label in ((names_old, NAMES_DIR, True, NAMES), (log_old, LOG_DIR, False, LOG)):
        rows = old_rows(old, hub_sections)
        parts = {p: part_rows(t) for p, t in on_disk.items() if p.startswith(d + "/")}
        got = collections.Counter(r for rs in parts.values() for r in rs)
        if got != collections.Counter(rows):
            missing = collections.Counter(rows) - got
            extra = got - collections.Counter(rows)
            problems.append(f"{label}: the parts' row lines are not the old rows ({sum(missing.values())} missing, "
                            f"{sum(extra.values())} extra)")
        for p, rs in sorted(parts.items()):
            if not subsequence(rs, rows):
                problems.append(f"{p}: its rows are not in the old order")
        if label == LOG:
            # the log's whole text: each part's sections, in order, are the old file's lines kept for that part
            old_lines = [ln for ln in old.split("\n")]
            for p, t in sorted(on_disk.items()):
                if p.startswith(d + "/"):
                    body = [ln for ln in t.split("\n")[3:] if ln != ""]
                    if not subsequence(body, [ln for ln in old_lines if ln != ""]):
                        problems.append(f"{p}: its lines are not a subsequence of the old file's")
            head = on_disk[LOG].split("\n\n" + LOG_MARKER)[0].split("\n")
            got_lines = collections.Counter(ln for ln in head if ln != "")
            for p, t in on_disk.items():
                if p.startswith(d + "/"):
                    got_lines.update(ln for ln in t.split("\n")[3:] if ln != "")
            if got_lines != collections.Counter(ln for ln in old_lines if ln != ""):
                problems.append(f"{LOG}: the hub's head and the parts are not the old file's lines, each once")
            secs = sum(1 for ln in old.split("\n") if ln.startswith("## "))
            got_secs = sum(1 for p, t in on_disk.items() if p.startswith(d + "/") for ln in t.split("\n") if ln.startswith("## "))
            if secs != got_secs:
                problems.append(f"{LOG}: {secs} sections before, {got_secs} in the parts")
            report.append(f"{label}: {len(rows)} row lines and {secs} sections in {len(parts)} parts")
        else:
            # the prose: the old file's lines that are not table lines, in order, are the hub's (before its generated index)
            # followed by notes.md's (after its generated head), blank lines aside
            want_hub, want_notes, body = [], [], False
            for ln in old.split("\n"):
                if ln.startswith("## "):
                    body = not ln.startswith(HUB_H2)
                elif ln.startswith(("### ", "#### ")):
                    body = True
                if ln != "" and not (body and ln.startswith("|")):   # the rule sections keep their tables (File names)
                    (want_notes if body else want_hub).append(ln)
            prose = want_hub + want_notes
            hub = on_disk[NAMES].split("\n## Names\n\n" + MARKER)[0].split("\n")
            notes = on_disk[f"{NAMES_DIR}/{NOTES}.md"].split("\n")[3:]
            if [ln for ln in hub if ln != ""] != want_hub:
                problems.append(f"{label}: the hub (before its index) is not the old rule sections' lines in order")
            if [ln for ln in notes if ln != ""] != want_notes:
                problems.append(f"{label}: notes.md is not the old name sections' prose lines in order")
            report.append(f"{label}: {len(rows)} row lines in {len(parts) - 1} unit parts; {len(prose)} lines in the hub "
                          f"and notes.md")
    return problems, report


# --- merge: route an old-format side --------------------------------------------------------------------------------------

def hub_halves(path, text):
    """(retained text, generated index) of a split hub: the index starts at `## Names` + MARKER (naming.md) or at LOG_MARKER
    (naming-log.md) and runs to the end."""
    key = "## Names\n\n" + MARKER if path == NAMES else LOG_MARKER
    i = text.find(key)
    if i < 0:
        raise ValueError(f"{path}: a split hub without its index ({key.splitlines()[-1]})")
    return text[:i], text[i:]


def part_index(top, path):
    """The hub's index for the parts now in the working tree (after the merge created one)."""
    d = NAMES_DIR if path == NAMES else LOG_DIR
    units = {f[:-3]: "" for f in os.listdir(os.path.join(top, d)) if f.endswith(".md")}
    return names_index(units) + "\n" if path == NAMES else log_index(units)


def mark_unmerged(rel, base_text, split_text, old_text, split_is_head):
    """Leave REL unmerged in the index (stages 1-3: BASE's split, HEAD's side, THEIRS's side), so that `git commit` refuses
    until the markers in the working tree are resolved and the file is added."""
    def blob(text):
        return subprocess.run(["git", "hash-object", "-w", "--stdin"], input=text, text=True, check=True,
                              capture_output=True).stdout.strip()
    ours, theirs = (split_text, old_text) if split_is_head else (old_text, split_text)
    info = "".join(f"100644 {blob(t)} {n}\t{rel}\n" for n, t in ((1, base_text), (2, ours), (3, theirs)))
    subprocess.run(["git", "update-index", "--force-remove", "--", rel], check=True, capture_output=True)
    subprocess.run(["git", "update-index", "--index-info"], input=info, text=True, check=True, capture_output=True)


def merge(base, theirs, top):
    """Route the old-format side's changes since BASE into the split side's parts, in the working tree of a merge of THEIRS
    into HEAD: the orchestrator's merge of an old-format lane tip into master (THEIRS old) or a lane's Step 0 merge of the split
    master into its old-format branch (HEAD old). Both sides split, or both old: nothing to route."""
    routed, conflicted = [], False
    for path in (NAMES, LOG):
        htext, ttext = git_show("HEAD", path), git_show(theirs, path)
        if is_split(path, htext) == is_split(path, ttext):
            continue
        old, new = (theirs, "HEAD") if is_split(path, htext) else ("HEAD", theirs)
        btext, otext = git_show(base, path), git_show(old, path)
        if is_split(path, btext):
            raise ValueError(f"{base}:{path} is split but {old}:{path} is not: the branch went back to the old layout")
        bparts, oparts = split_one(path, btext), split_one(path, otext)
        created = False
        with tempfile.TemporaryDirectory() as tmp:
            for rel in sorted(set(bparts) | set(oparts)):
                if rel == path:
                    continue
                b, t = bparts.get(rel, ""), oparts.get(rel, "")
                if b == t:
                    continue
                bf, tf = os.path.join(tmp, "base"), os.path.join(tmp, "theirs")
                open(bf, "w", encoding="utf-8").write(b)
                open(tf, "w", encoding="utf-8").write(t)
                target = os.path.join(top, rel)
                if not os.path.exists(target):
                    os.makedirs(os.path.dirname(target), exist_ok=True)
                    open(target, "w", encoding="utf-8").write(b)
                    created = True
                split_text = open(target, encoding="utf-8").read()
                rc = subprocess.run(["git", "merge-file", "-L", "split", "-L", "base", "-L", "old-format", target, bf, tf]).returncode
                if not 0 <= rc <= 127:
                    raise ValueError(f"{rel}: git merge-file failed (exit {rc})")
                print(f"namingsplit: {rel}: {'merged' if rc == 0 else f'{rc} conflict(s)'} (old-format {path} of {old[:10]})")
                if rc == 0:
                    git("add", "--", rel)
                    routed.append(rel)
                else:
                    mark_unmerged(rel, b, split_text, t, new == "HEAD")
                conflicted |= rc != 0
            # the hub: the split side's, with the old side's edits to the retained text (the rules, the File names table, the
            # log's head) merged three ways (Git's merge of the old file into the hub is no merge: it is dropped); the index is
            # the split side's, regenerated only when a new part was created. A conflicting hub edit keeps its markers, unmerged
            n_ret, n_idx = hub_halves(path, git_show(new, path))
            b_ret, o_ret = hub_halves(path, bparts[path])[0], hub_halves(path, oparts[path])[0]
            rc = 0
            if b_ret != o_ret:
                files = {}
                for name, text in (("split", n_ret), ("base", b_ret), ("old", o_ret)):
                    files[name] = os.path.join(tmp, "hub-" + name)
                    open(files[name], "w", encoding="utf-8").write(text)
                rc = subprocess.run(["git", "merge-file", "-L", "split", "-L", "base", "-L", "old-format",
                                     files["split"], files["base"], files["old"]]).returncode
                if not 0 <= rc <= 127:
                    raise ValueError(f"{path}: git merge-file failed on the hub's retained text (exit {rc})")
                n_ret = open(files["split"], encoding="utf-8").read()
            if created:
                n_idx = part_index(top, path)
            with open(os.path.join(top, path), "w", encoding="utf-8") as f:
                f.write(n_ret + n_idx)
            if b_ret != o_ret:
                print(f"namingsplit: {path}: {'merged' if rc == 0 else f'{rc} conflict(s)'} in the hub's retained text "
                      f"(old-format {path} of {old[:10]})")
            if rc == 0:
                git("add", "--", path)
                if b_ret != o_ret:
                    routed.append(path)
            else:
                mark_unmerged(path, bparts[path], git_show(new, path), oparts[path], new == "HEAD")
            conflicted |= rc != 0
    if not routed and not conflicted:
        print("namingsplit: nothing to route")
    return MERGE_CONFLICT if conflicted else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("mode", choices=["split", "check", "verify", "merge"])
    ap.add_argument("args", nargs="*")
    a = ap.parse_args(argv)
    top = root()
    if a.mode == "check":
        paths = a.args or [NAMES, LOG]
        for p in paths:
            text = open(p, encoding="utf-8").read() if os.path.exists(p) else git_show("HEAD", p)
            kind = LOG if p.endswith("naming-log.md") else NAMES
            for rel, t in sorted(split_one(kind, text).items()):
                print(f"{rel}: {t.count(chr(10))} lines, {len(t.encode())} bytes")
        return 0
    if a.mode == "split":
        names_text = open(os.path.join(top, NAMES), encoding="utf-8").read()
        log_text = open(os.path.join(top, LOG), encoding="utf-8").read()
        files = split_all(names_text, log_text)
        for rel, t in files.items():
            os.makedirs(os.path.dirname(os.path.join(top, rel)), exist_ok=True)
            with open(os.path.join(top, rel), "w", encoding="utf-8") as f:
                f.write(t)
        print(f"namingsplit: wrote {len(files)} files")
        return 0
    if a.mode == "verify":
        if len(a.args) not in (1, 2):
            ap.error("verify takes OLD [NEW]")
        problems, report = verify(a.args[0], top, a.args[1] if len(a.args) == 2 else None)
        for ln in report:
            print(f"namingsplit: {ln}")
        for p in problems:
            print(f"namingsplit: FAIL {p}")
        print(f"namingsplit: verify {a.args[0]}: {'FAIL' if problems else 'OK'} ({len(problems)} problem(s))")
        return 1 if problems else 0
    if len(a.args) != 2:
        ap.error("merge takes BASE THEIRS")
    return merge(a.args[0], a.args[1], top)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print(f"namingsplit: {exc}", file=sys.stderr)
        sys.exit(2)
