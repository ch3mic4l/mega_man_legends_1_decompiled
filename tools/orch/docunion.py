#!/usr/bin/env python3
"""Refuse a `git merge-file --union` result for docs/naming.md or docs/naming-log.md that copies a section (m7-uniondup1).

usage: docunion.py [--resolve OUT] BASE OURS THEIRS UNION [BASE2 ...]   (the merge stages and the merged file; exit 0 ok, 1 refused, 2 usage/read error)

Since m7-namesplit1 the same check runs on each part of docs/naming/ and docs/naming-log/ (tools/orch/mergetip.sh); the text is
read the same way.

`tools/orch/mergetip.sh` resolves a conflict in these files with `git merge-file --union`, which keeps both sides of every conflict
hunk. When both sides hold the same lines in a hunk (a section the lane already merged from master, next to new text that differs),
the union keeps both copies: t353 (2026-11-24 12:30, merged as 42fe69e015) put `### m7-stgapply38 r1` into docs/naming.md a second
time, 8aaec1e227 a third, and each lane's Step 0 merge then carried the copies on.

The count is by section (m7-uniondup1fix r1). Each text is split into units: a heading line (`#` to `######`) with its body, up to
the next heading of the same or a higher level (so a unit holds its sub-sections), and the text before the first heading as one
more unit. A unit's key is its whole text, normalized: trailing spaces cut, blank lines dropped. A unit the merged file holds more
often than max(OURS, THEIRS, 1) is refused. The 1 is there because every merge makes new units (the parents of the place each side
wrote, now holding both sides' text): such a unit is in neither side, and one copy of it is what a merge produces. A section kept
in **two versions** is counted by its cluster instead (m7-uniondup1fix2 r1): a unit's path is its heading line after those of the
units holding it (`## m7-a r1 > ### Fix round 1`, so a generic sub-heading keeps its task), and under one path the units that are
versions of one section (one a strict prefix of the other, which takes in a stray heading; or at least half of the shorter one's
body lines, table headers and separators left out, also in the longer one; joined through each other) form a cluster. A cluster the
merged file holds more members of (repeats counted) than OURS or THEIRS does (a side's unit at that path counts when it equals a
member or is a version of one) is refused. A unit that is a version of no other unit is in no cluster, so a similar pair both sides
inherit unchanged never makes unrelated new sections fail (the m7-uniondup1fix r1 review's probe: the heading-count rule refused
it). t353 (42fe69e015) left `### m7-stgapply38 r1` once in full and once as its heading alone; t360 (e0af70ba6b) kept
`### m7-stgapply43 r1` from both sides, the lane's 12 lines and master's 18, in two places, each one a side's unit, so only the
cluster count shows the copy; 14c79c4711 kept `### m7-stgapply28 r1` twice, 18 lines each, differing in rows. A section's body
put under **another heading** is refused too (kind "moved"): a merged unit that no side holds at its path, of which no side's
unit at its path is a version, while it holds at least half of the own body lines (two or more, before its first sub-heading) of a
side's unit at an unrelated path (neither path holding the other) under another heading line; only the outermost such unit is named (a heading of a side's under
another parent is not a move: appends of the two sides re-parent each other's sections). 344f697a76 (a clean naming-log.md merge) left
`## m7-mainname14 r1` as its heading alone and put a stray `## m7-fnname10 r1` over mainname14's body; the heading-count rule
caught it only by chance, through fnname10's two versions already on OURS. Two different
sections under one boilerplate heading (two tasks' `### Fix round 1`) have different paths and stay apart, however alike (the
cost: a version copied under another parent heading, or two versions under one path that share under half their body lines, are
not caught). Lines are never counted on
their own, so a table header or a `### Fix round 1` heading that both sides add in different sections is never refused; a copied
row outside a copied section is not caught either (the cost: a lone row copy, or rows copied into another section, are left for
the cleanup). A unit already
repeated on a side keeps that count (a copy a lane's own merge made is the cleanup's business, not this merge's). BASE (and any
further merge base) is read but not used: a section's count in the merged file is held to the larger side alone.

A **heading path** the merged file holds more often than max(OURS, THEIRS, 1) is refused too (kind "heading", m7-uniondup4) when
the merged units at that path are not all, repeats counted, units of OURS or THEIRS at that path (a stray heading over text that is
no side's copy of that section). bbc2c7eafe (a clean naming-log.md merge: .gitattributes merges the file with `merge=union`) kept
`## m7-stgapply65 r1` once as OURS' unit and once as a stray heading over stgapply68's body and THEIRS' text, with stgapply68's
heading alone; that copy was a version of THEIRS' bloated stgapply65 (already holding a third mainname27 copy), so neither the
cluster count nor the moved-body check saw it. Two sides that each add the same boilerplate heading under one parent keep their own
units and pass. Only the outermost such path is named, and none already named by another kind. Replayed over the 2,528 file-merges
of the three files in this repo's history that changed a parent's text (2026-11-25), it finds bbc2c7eafe alone.

mergetip.sh runs it twice: on the union of a conflicted file (stage 1 is BASE), and on the staged result of every merge that changed
docs/naming.md, docs/naming-log.md or (since m7-uniondup4) docs/claims.md, conflicted or clean (a clean three-way merge copied the
naming-log.md sections: m7-uniondup1 measured 23 such merges), with every merge base.

`--resolve OUT` (m7-uniondup3) writes the file to stage to OUT and exits 0 when it is ok as is, or when it is ok after one fix: a
**moved section** (t393, t400, t402: earlier union merges placed one section differently on master and on the lane, so the merge kept
it at both places). A heading path the merged file holds two or more times while OURS and THEIRS hold it once each is resolved to
OURS' copy at OURS' place (the merged copy between the headings OURS has around it), the other copies dropped, when every line of
THEIRS' copy and of each merged copy is in OURS' copy or is a table row whose first cell (the addresses) is the first cell of an OURS
row in that section (OURS, master, is newer: t400 and t402 carried family 426's old proposal row, which master's applied row for
the same addresses replaced). Each dropped superseded row is printed (`docunion: dropped superseded row ...`) for the merge commit's
note. Any other THEIRS-only line refuses as before, and the resolved file must pass the checks above."""
import re
import sys
from collections import Counter

HEADING = re.compile(r"(#{1,6})(?:\s|$)")
PREAMBLE = "(text before the first heading)"


def spans(lines):
    """[(path, start, end, level)] for every heading unit of LINES (right-stripped): its heading path (see marked) and its line span,
    from the heading to the next heading of the same or a higher level (or the end)."""
    marks = [(i, len(m.group(1))) for i, line in enumerate(lines) if (m := HEADING.match(line))]
    out = []
    stack = []
    for k, (i, level) in enumerate(marks):
        end = next((j for j, lv in marks[k + 1:] if lv <= level), len(lines))
        while stack and stack[-1][0] >= level:
            stack.pop()
        stack.append((level, lines[i]))
        out.append((" > ".join(h for _, h in stack), i, end, level))
    return out


def marked(text):
    """[(path, unit)] for every unit: the text before the first heading (path PREAMBLE), then one unit per heading, nested ones
    included. A unit's path is its own heading line after those of the units that hold it (` > ` between), so a generic sub-heading
    (`### Fix round 1`) keeps the task it sits under."""
    lines = [line.rstrip() for line in text.split("\n")]
    sp = spans(lines)
    out = []
    first = sp[0][1] if sp else len(lines)
    pre = [line for line in lines[:first] if line]
    if pre:
        out.append((PREAMBLE, "\n".join(pre)))
    for path, i, end, _ in sp:
        out.append((path, "\n".join(line for line in lines[i:end] if line)))
    return out


def units(text):
    """The normalized text of every unit (see marked)."""
    return [x for _, x in marked(text)]


def label(unit):
    head = unit.split("\n", 1)[0]
    return head if HEADING.match(head) else PREAMBLE


SEPARATOR = re.compile(r"\|?(\s*:?-+:?\s*\|)+\s*(:?-+:?\s*)?")


def body(lines):
    """A unit's body lines without its heading, table separators and table header rows (a row right above a separator)."""
    out = []
    for k, line in enumerate(lines[1:], 1):
        if SEPARATOR.fullmatch(line) or (k + 1 < len(lines) and SEPARATOR.fullmatch(lines[k + 1])):
            continue
        out.append(line)
    return set(out)


def versions(a, b):
    """True when units A and B (line lists, the same heading) are two versions of one section."""
    short, long_ = sorted((a, b), key=len)
    if len(short) < len(long_) and long_[:len(short)] == short:
        return True
    sa, sb = body(a), body(b)
    return bool(sa and sb) and 2 * len(sa & sb) >= min(len(sa), len(sb))


def clusters(us):
    """The union's version clusters: under each heading path, the units joined by versions() (directly or through each other), each
    cluster as (path, its distinct units as line lists, its member count with repeats). A unit that is a version of no other unit is
    in no cluster."""
    by_path = {}
    for path, x in us:
        if path != PREAMBLE:
            by_path.setdefault(path, Counter())[x] += 1
    out = []
    for path, cnt in by_path.items():
        texts = list(cnt)
        split = [t.split("\n") for t in texts]
        root = list(range(len(texts)))

        def find(k):
            while root[k] != k:
                root[k] = root[root[k]]
                k = root[k]
            return k
        for a in range(len(texts)):
            for b in range(a + 1, len(texts)):
                if versions(split[a], split[b]):
                    root[find(a)] = find(b)
        groups = {}
        for k in range(len(texts)):
            groups.setdefault(find(k), []).append(k)
        for ks in groups.values():
            if len(ks) > 1:
                out.append((path, [split[k] for k in ks], sum(cnt[texts[k]] for k in ks)))
    return out


def members(side, path, group):
    """How many units of SIDE ([(path, unit)]) at PATH belong to the cluster GROUP: equal to one of its units, or a version of
    one."""
    n = 0
    for p, x in side:
        if p == path:
            lines = x.split("\n")
            n += any(lines == g or versions(lines, g) for g in group)
    return n


def related(p, q):
    """True when heading paths P and Q are one path or one holds the other (a unit holds its sub-sections' lines)."""
    return p == q or p.startswith(q + " > ") or q.startswith(p + " > ")


def moved(mo, mt, mu):
    """[(heading line, the side's heading line)] for every unit of the merged file whose body went under a heading no side gave it:
    the unit is not on a side at its path, no side's unit at its path is a version of it, and at least half of the body lines (two
    or more) of a side's unit at an unrelated path with another heading line are in it (its own body: the lines before its first
    sub-heading). The same heading under another parent is
    left alone: each side appends after its own last section, so a merge puts THEIRS' new `### X` under OURS' new `## Y`
    (f75b2088b2, a7654d6f05, dfdf445f2b, fd40baa3ef, ad60419892: nothing copied). Only the outermost such unit is named (its
    sub-sections moved with it). 344f697a76 (a clean naming-log.md merge) left `## m7-mainname14 r1`
    as its heading alone and put a stray `## m7-fnname10 r1` above mainname14's body."""
    sides = mo + mt
    have = set(sides)
    out = []
    done = []
    for path, x in mu:
        if path == PREAMBLE or (path, x) in have or any(path.startswith(d + " > ") for d in done):
            continue
        lines = x.split("\n")
        if any(p == path and versions(lines, y.split("\n")) for p, y in sides):
            continue
        bx = body(lines)
        head = path.rsplit(" > ", 1)[-1]
        for p, y in sides:
            if p == PREAMBLE or related(p, path) or p.rsplit(" > ", 1)[-1] == head:
                continue
            ys = y.split("\n")
            by = body(next((ys[:k] for k in range(1, len(ys)) if HEADING.match(ys[k])), ys))
            if len(by) >= 2 and 2 * len(by & bx) >= len(by):
                out.append((path.rsplit(" > ", 1)[-1], p.rsplit(" > ", 1)[-1]))
                done.append(path)
                break
    return out


def excess(base, ours, theirs, union, *more_bases):
    """[(kind, unit's first line, count, allowed)] for every unit the union holds more often than max(OURS, THEIRS, 1) (kind
    "section", the unit counted), and every cluster of versions of one section (same heading path) whose members the union holds
    more often than OURS or THEIRS does (kind "versions", the members counted; m7-uniondup1fix2 r1); then ("moved", heading
    line, the side's heading line) for every body put under another heading (see moved); then ("heading", heading line, count,
    allowed) for every heading path held more often than max(OURS, THEIRS, 1) whose merged units are not all side units at that
    path (m7-uniondup4; the outermost such path, and none named above)."""
    mo, mt, mu = marked(ours), marked(theirs), marked(union)
    o, t, u = (Counter(x for _, x in m) for m in (mo, mt, mu))
    out = []
    for unit, n in u.items():
        if n > max(o[unit], t[unit], 1):
            out.append(("section", label(unit), n, max(o[unit], t[unit], 1)))
    for path, group, n in clusters(mu):
        allowed = max(members(mo, path, group), members(mt, path, group))
        if n > allowed:
            out.append(("versions", path.rsplit(" > ", 1)[-1], n, allowed))
    for head, src in moved(mo, mt, mu):
        out.append(("moved", head, src))
    po, pt, pu = (Counter(p for p, _ in m if p != PREAMBLE) for m in (mo, mt, mu))
    named = {h for _, h, *_ in out}
    stray = []
    for path, n in pu.items():
        allowed = max(po[path], pt[path], 1)
        if n <= allowed or any(path.startswith(q + " > ") for q in stray):
            continue
        given = Counter(x for p, x in mo + mt if p == path)
        if Counter(x for p, x in mu if p == path) - given:
            stray.append(path)
            if path.rsplit(" > ", 1)[-1] not in named:
                out.append(("heading", path.rsplit(" > ", 1)[-1], n, allowed))
    return out


CELL_DELIMITER = re.compile(r"(?<!\\)\|")


def first_cell(line):
    """The first cell of a table row (stripped), or None when LINE is no table row. Cells split at unescaped pipes only, as GFM
    does (a `|` right after a backslash is never a delimiter): `` `a` \\| `b` `` is one cell, so two rows whose first cells differ
    after an escaped pipe keep different keys and neither supersedes the other (m7-uniondup3fix r1)."""
    if not line.startswith("|"):
        return None
    cells = CELL_DELIMITER.split(line)
    return cells[1].strip() if len(cells) > 2 and cells[1].strip() else None


def neighbours(lines, sp, k):
    """The heading lines just before and just after unit K of SP at its level or higher (None at either end of the file): where the
    unit sits."""
    _, start, end, level = sp[k]
    before = next((lines[i] for _, i, _, lv in reversed(sp[:k]) if lv <= level and i < start), None)
    after = lines[end] if end < len(lines) else None
    return before, after


def resolve(ours, theirs, merged):
    """Resolve the moved sections of MERGED (m7-uniondup3): a heading path the merged file holds two or more times while OURS and THEIRS
    hold it once each (each side had the section at its own place, so the merge kept it at both). The merged file keeps OURS' copy at
    OURS' place (the merged copy whose neighbouring headings are OURS'; the first such copy) and drops the others, but only when every
    line of THEIRS' copy and of every merged copy is a line of OURS' copy, or is a table row whose first cell (the addresses) is the
    first cell of an OURS row of that section (OURS, master, is newer and supersedes it). Only the outermost such path is resolved (its
    sub-sections go with it).

    Returns (text, notes, refusals): TEXT the resolved file (None when there was nothing to resolve or a refusal), NOTES one line per
    resolved section and per dropped superseded row, REFUSALS one line per section that cannot be resolved this way (a THEIRS-only
    line that is not a superseded row)."""
    raw = merged.split("\n")
    lo, lt, lm = ([x.rstrip() for x in t.split("\n")] for t in (ours, theirs, merged))
    so, st, sm = spans(lo), spans(lt), spans(lm)
    co, ct, cm = (Counter(p for p, *_ in sp) for sp in (so, st, sm))
    todo = [p for p in cm if cm[p] >= 2 and co[p] == 1 and ct[p] == 1]
    todo = [p for p in todo if not any(p.startswith(q + " > ") for q in todo)]
    notes, refusals, edits = [], [], []
    for path in todo:
        ko = next(k for k, x in enumerate(so) if x[0] == path)
        _, os_, oe, _ = so[ko]
        _, ts, te, _ = next(x for x in st if x[0] == path)
        own = [line for line in lo[os_:oe] if line]
        keep = set(own)
        cells = {c for c in map(first_cell, own) if c}
        copies = [k for k, x in enumerate(sm) if x[0] == path]
        dropped, bad = [], []
        for line in [x for x in lt[ts:te] if x] + [x for k in copies for x in lm[sm[k][1]:sm[k][2]] if x]:
            if line in keep:
                continue
            if first_cell(line) in cells:
                if line not in dropped:
                    dropped.append(line)
            elif line not in bad:
                bad.append(line)
        head = path.rsplit(" > ", 1)[-1]
        if bad:
            refusals.append(f"docunion: cannot resolve the moved section {head[:120]}: {len(bad)} THEIRS line(s) not in OURS' copy, "
                            f"first: {bad[0][:160]}")
            continue
        where = neighbours(lo, so, ko)
        score = [2 * (neighbours(lm, sm, k)[0] == where[0]) + (neighbours(lm, sm, k)[1] == where[1]) for k in copies]
        kept = copies[score.index(max(score))]
        body = raw[sm[kept][1]:sm[kept][2]]
        trail = 0
        while body and not body[-1].strip():
            body.pop()
            trail += 1
        text = ours.split("\n")[os_:oe]
        while text and not text[-1].strip():
            text.pop()
        for k in copies:
            _, a, b, _ = sm[k]
            edits.append((a, b, text + [""] * trail if k == kept else []))
        notes.append(f"docunion: moved section {head[:160]}: kept OURS' copy at OURS' place, dropped {len(copies) - 1} other "
                     f"copy(ies) (every THEIRS line in OURS' copy{', or superseded' if dropped else ''})")
        notes += [f"docunion: dropped superseded row (OURS has a row for {first_cell(r)[:120]}): {r}" for r in dropped]
    if refusals or not edits:
        return None, notes, refusals
    out = raw[:]
    for a, b, repl in sorted(edits, reverse=True):
        out[a:b] = repl
    text = "\n".join(out)
    if max(b for _, b, _ in edits) == len(raw):  # a copy reached the end of the file: end it as the merged file did
        text = text.rstrip("\n") + "\n" * (len(merged) - len(merged.rstrip("\n")))
    return text, notes, refusals


def report(bad):
    """The refusal lines for EXCESS's findings BAD."""
    out = []
    for kind, head, *rest in bad:
        if kind == "moved":
            out.append(f"docunion: a section's body under another heading: {head[:120]} holds the body of {rest[0][:120]}")
            continue
        what = {"section": "section", "versions": "versions of one section (members of its cluster)",
                "heading": "heading (its path)"}[kind]
        out.append(f"docunion: {what} {rest[0]} times in the union, at most {rest[1]} allowed: {head[:160]}")
    return out


def write(path, text):
    try:
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
    except OSError as e:
        print(f"docunion: cannot write {path}: {e}", file=sys.stderr)
        return False
    return True


def main(argv):
    out = None
    if len(argv) > 2 and argv[1] == "--resolve":
        out, argv = argv[2], argv[:1] + argv[3:]
    if len(argv) < 5:
        print(__doc__.split("\n")[2], file=sys.stderr)
        return 2
    try:
        texts = [open(p, encoding="utf-8").read() for p in argv[1:]]
    except (OSError, UnicodeDecodeError) as e:
        print(f"docunion: cannot read: {e}", file=sys.stderr)
        return 2
    bad = excess(*texts)
    why = []
    if bad and out is not None:
        text, notes, why = resolve(*texts[1:4])
        if text is not None:
            after = excess(texts[0], texts[1], texts[2], text, *texts[4:])
            if not after:
                if not write(out, text):
                    return 2
                print("\n".join(notes + [f"docunion: ok after resolving the moved section(s) (written to {out})"]))
                return 0
            why = ["docunion: the resolution of the moved section(s) is still refused:"] + report(after)
        elif not why:
            why = ["docunion: nothing to resolve (no heading held once by each side and more often by the merge)"]
    if bad:
        print("\n".join(report(bad) + why + [f"docunion: REFUSED: {len(bad)} section(s) copied by the union"]))
        return 1
    if out is not None and not write(out, texts[3]):
        return 2
    print("docunion: ok (no section copied by the union)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
