#!/usr/bin/env python3
"""Merge config/release_milestones.yaml entry by entry, not hunk by hunk (orchestrator and lanes, 2026-11-17).

    msmerge.py report  [--base REV] [--ours REV] [--theirs REV] [--file PATH]
    msmerge.py resolve [--base REV] [--ours REV] [--theirs REV] [--file PATH]
                       [--take ours|theirs ID [ID ...]] ... [--order ours|theirs]

Defaults: THEIRS = MERGE_HEAD of the open merge, OURS = HEAD, BASE = their merge base. The file is cut into its header (everything
before the first `- id:` line) and one text block per entry (from its `- id:` line to the next one; a run of column-0 `#` comment
lines right before an entry belongs to that entry). Each id is compared across the three versions by its text:

  report   lists the ids changed on one side only, changed on both sides identically, CHANGED ON BOTH SIDES DIFFERENTLY (the real
           conflicts, also an entry one side removed and the other changed, or both added differently), added and removed on
           either side, the ids each side moved (order changed against BASE), and the press files (`press_file:`, `press_files:`)
           one side added or deleted that the other side's entries name. Exit 0 no conflict, 1 conflicts, 2 error.
  resolve  writes the file in the working tree from the three versions: one-sided changes, additions and removals taken, identical
           ones once, a both-sided one only from the side `--take` names for it (the header is the id `@header`). It refuses
           (exit 1, nothing written) while a conflict is undecided, and `--take` on an id that is no conflict is an error (exit 2).
           Each entry's text is spliced byte for byte as the chosen side has it (no YAML re-dump). Order: the `--order` side's
           (default: the side whose revision is in `master`, else ours), with the other side's additions after their nearest
           preceding entry. The result is parsed back and each entry checked against its side. `git add` stays yours.

Why: git's hunks cut across entries; on 2026-11-17 (master 2f41fecd6) one entry got three conflict hunks plus a line git
auto-merged from the other side, so "ours" per hunk gave an entry that was neither side's. Tests: tests/test_msmerge.py.
"""
import argparse
import difflib
import re
import subprocess
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import gitrec
from branches import integration_branch

import yaml

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = "config/release_milestones.yaml"
HEADER = "@header"
ID_RE = re.compile(r"^- id: *(.*?)\s*$")


class MergeError(Exception):
    pass


def split(text):
    """(header, [(id, block)]): ''.join of the pieces is the text again."""
    lines = text.splitlines(keepends=True)
    starts = [i for i, ln in enumerate(lines) if ID_RE.match(ln)]
    cuts = []
    for s in starts:                    # pull the comment lines right above an entry into it
        c = s
        while c > 0 and lines[c - 1].startswith("#"):
            c -= 1
        cuts.append(c)
    if not cuts:
        return text, []
    header = "".join(lines[:cuts[0]])
    blocks = []
    for k, c in enumerate(cuts):
        end = cuts[k + 1] if k + 1 < len(cuts) else len(lines)
        raw = ID_RE.match(lines[starts[k]]).group(1)
        blocks.append((raw.strip("'\""), "".join(lines[c:end])))
    seen = set()
    for i, _ in blocks:
        if i in seen:
            raise MergeError(f"id {i!r} appears twice")
        seen.add(i)
    assert header + "".join(b for _, b in blocks) == text
    return header, blocks


def versions(text):
    header, blocks = split(text)
    d = {HEADER: header}
    d.update(blocks)
    return d, [i for i, _ in blocks]


def classify(base, ours, theirs):
    """{category: [ids]} over the three texts; categories in CATEGORIES order."""
    (b, bo), (o, oo), (t, to) = versions(base), versions(ours), versions(theirs)
    cat = {k: [] for k in CATEGORIES}
    ids = [HEADER] + bo + [i for i in oo + to if i not in b]
    seen = set()
    for i in ids:
        if i in seen:
            continue
        seen.add(i)
        bv, ov, tv = b.get(i), o.get(i), t.get(i)
        if bv is None:
            if ov is not None and tv is not None:
                cat["added-both-same" if ov == tv else "conflict"].append(i)
            else:
                cat["added-ours" if ov is not None else "added-theirs"].append(i)
        elif ov == bv and tv == bv:
            cat["unchanged"].append(i)
        elif ov == tv:
            cat["removed-both" if ov is None else "changed-both-same"].append(i)
        elif tv == bv:
            cat["removed-ours" if ov is None else "changed-ours"].append(i)
        elif ov == bv:
            cat["removed-theirs" if tv is None else "changed-theirs"].append(i)
        else:
            cat["conflict"].append(i)
    return cat


CATEGORIES = ["unchanged", "changed-ours", "changed-theirs", "changed-both-same", "conflict",
              "added-ours", "added-theirs", "added-both-same", "removed-ours", "removed-theirs", "removed-both"]


def moved(base, side):
    """Ids whose place among the ids common with BASE changed on this side."""
    _, bo = versions(base)
    _, so = versions(side)
    common = set(bo) & set(so)
    a, b = [i for i in bo if i in common], [i for i in so if i in common]
    kept = set()
    for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        kept.update(a[m.a:m.a + m.size])
    return [i for i in b if i not in kept]


def press_names(text):
    """{press path: [entry ids naming it]}."""
    out = {}
    for e in (yaml.safe_load(text) or {}).get("milestones") or []:
        names = [e.get("press_file")] + list(e.get("press_files") or [])
        for n in names:
            if n:
                out.setdefault(n, []).append(e["id"])
    return out


def resolve(base, ours, theirs, take=None, order="ours"):
    """The merged text. take: {id: 'ours'|'theirs'} for the conflicts. Raises MergeError (undecided, or a take on no conflict)."""
    take = dict(take or {})
    cat = classify(base, ours, theirs)
    (b, _), (o, oo), (t, to) = versions(base), versions(ours), versions(theirs)
    stray = sorted(set(take) - set(cat["conflict"]))
    if stray:
        raise MergeError(f"--take on ids that are no conflict: {', '.join(stray)}")
    open_ = [i for i in cat["conflict"] if i not in take]
    if open_:
        raise MergeError(f"undecided conflicts (give --take ours|theirs ID): {', '.join(open_)}")
    res, src = {}, {}
    for i in set(b) | set(o) | set(t):
        if i in take:
            side = take[i]
        elif o.get(i) == b.get(i):          # ours left it alone (or both added the same / neither has it)
            side = "theirs"
        else:
            side = "ours"
        v = (o if side == "ours" else t).get(i)
        if v is not None:
            res[i], src[i] = v, side
    first, second = (oo, to) if order == "ours" else (to, oo)
    seq = [i for i in first if i in res]
    placed = set(seq)
    for k, i in enumerate(second):
        if i in res and i not in placed:
            prev = next((j for j in reversed(second[:k]) if j in placed), None)
            seq.insert(0 if prev is None else seq.index(prev) + 1, i)
            placed.add(i)
    header = res.get(HEADER, "")
    pieces = ([(HEADER, header)] if header else []) + [(i, res[i]) for i in seq]
    for (i, piece), (nxt, _) in zip(pieces, pieces[1:]):
        if not piece.endswith("\n"):       # a side's last entry may lack the final newline: adding one would change its bytes
            raise MergeError(f"{i} ({src.get(i, 'both')}) ends without a newline but {nxt} must follow it: "
                             f"add the newline on that side first (resolve never changes an entry's bytes)")
    text = "".join(p for _, p in pieces)
    check_raw(text, dict(pieces))
    check(text, {i: src[i] for i in seq if i != HEADER}, {"ours": ours, "theirs": theirs})
    return text


def check_raw(text, chosen):
    """Each piece of the merged text, split again, is byte for byte the chosen side's block (header included)."""
    header, blocks = split(text)
    got = ({HEADER: header} if header else {}) | dict(blocks)
    if list(got) != list(chosen) or any(got[i] != chosen[i] for i in chosen):
        bad = [i for i in chosen if got.get(i) != chosen[i]] or ["(order)"]
        raise MergeError(f"merged text changes the bytes of: {', '.join(bad)}")


def check(text, chosen, sides):
    """The merged text parses, its ids are the chosen ones in order, and each entry equals that entry in its side's whole file
    (parsed in its file, so an alias to an anchor in another entry is followed; a lost anchor fails the parse)."""
    doc = yaml.safe_load(text) or {}
    got = doc.get("milestones") or []
    if [e["id"] for e in got] != list(chosen):
        raise MergeError("merged ids differ from the chosen ones (a block boundary was misread)")
    parsed = {name: {e["id"]: e for e in (yaml.safe_load(t) or {}).get("milestones") or []} for name, t in sides.items()}
    for e in got:
        if parsed[chosen[e["id"]]].get(e["id"]) != e:
            raise MergeError(f"entry {e['id']} parses differently in the merged file than in {chosen[e['id']]}")


def git(root, *args, check=True):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    if check and r.returncode:
        raise MergeError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r


def revs(root, a):
    theirs = a.theirs or "MERGE_HEAD"
    ours = a.ours or "HEAD"
    base = a.base or git(root, "merge-base", ours, theirs).stdout.strip()
    return base, ours, theirs


def show(root, rev, path):
    r = git(root, "show", f"{rev}:{path}", check=False)
    if r.returncode:
        raise MergeError(f"{rev}:{path} not readable: {r.stderr.strip()}")
    return r.stdout


def press_changes(root, base, rev):
    changes = gitrec.name_status(git(root, "diff", "--name-status", "-z", "--no-renames", base, rev, "--", "*.press").stdout)
    added = [c.new for c in changes if c.status == "A"]
    deleted = [c.old for c in changes if c.status == "D"]
    return added, deleted


def default_order(root, ours, theirs):
    def in_master(r):
        return gitrec.is_ancestor(root, r, integration_branch())
    try:
        return "theirs" if in_master(theirs) and not in_master(ours) else "ours"
    except gitrec.GitRecordError as e:
        raise MergeError(f"cannot choose the entry order ({e}): give --order") from e


def main(argv=None, root=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("cmd", choices=["report", "resolve"])
    ap.add_argument("--base")
    ap.add_argument("--ours")
    ap.add_argument("--theirs")
    ap.add_argument("--file", default=MANIFEST)
    ap.add_argument("--take", nargs="+", action="append", default=[], metavar=("SIDE", "ID"))
    ap.add_argument("--order", choices=["ours", "theirs"])
    a = ap.parse_args(argv)
    if root is None:                        # the checkout the command runs in (a scratch worktree, a lane), not this script's
        r = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True)
        root = r.stdout.strip() if r.returncode == 0 else ROOT
    root = Path(root)
    try:
        base, ours, theirs = revs(root, a)
        tb, to, tt = (show(root, r, a.file) for r in (base, ours, theirs))
        if a.cmd == "report":
            return report(root, base, ours, theirs, tb, to, tt)
        take = {}
        for group in a.take:
            side, ids = group[0], group[1:]
            if side not in ("ours", "theirs") or not ids:
                raise MergeError("--take wants ours|theirs and at least one id")
            for i in ids:
                if take.get(i, side) != side:
                    raise MergeError(f"--take names {i} for both sides")
                take[i] = side
        order = a.order or default_order(root, ours, theirs)
        text = resolve(tb, to, tt, take, order)
    except MergeError as e:
        print(f"msmerge: {e}", file=sys.stderr)
        return 1 if str(e).startswith("undecided") else 2
    except yaml.YAMLError as e:
        print(f"msmerge: YAML: {e}", file=sys.stderr)
        return 2
    (root / a.file).write_text(text)
    n = len(split(text)[1])
    print(f"msmerge: wrote {a.file}: {n} entries, order: {order}, takes {take or 'none'}; check it, then git add {a.file}")
    return 0


def report(root, base, ours, theirs, tb, to, tt):
    cat = classify(tb, to, tt)
    print(f"msmerge: base {base[:12]}  ours {ours}  theirs {theirs}")
    for k in CATEGORIES:
        if k == "unchanged":
            print(f"  unchanged: {len(cat[k])}")
            continue
        label = "CHANGED ON BOTH SIDES DIFFERENTLY" if k == "conflict" else k
        print(f"  {label} ({len(cat[k])}): {', '.join(cat[k]) or '-'}")
    for name, side in (("ours", to), ("theirs", tt)):
        m = moved(tb, side)
        print(f"  moved on {name} ({len(m)}): {', '.join(m) or '-'}")
    for name, rev, other_name, other in (("ours", ours, "theirs", tt), ("theirs", theirs, "ours", to)):
        added, deleted = press_changes(root, base, rev)
        names = press_names(other)
        for verb, files in (("deleted", deleted), ("added", added)):
            for f in files:
                if f in names:
                    print(f"  press {f}: {verb} on {name}, named by {other_name}'s {', '.join(names[f])}")
    return 1 if cat["conflict"] else 0


if __name__ == "__main__":
    sys.exit(main())
