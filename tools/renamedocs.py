#!/usr/bin/env python3
"""Rewrite the documents' references to renamed files, once, after the last rename set has landed (m7-renametool20a; retro 2026-12-21).

    .venv/bin/python tools/renamedocs.py BASE..TIP            # dry run: every change, every line kept, every reference left for review
    .venv/bin/python tools/renamedocs.py BASE..TIP --write    # the same, written; needs a docs/ without uncommitted changes

The renames are git's own (`git diff -M --name-status BASE..TIP`, decoded by tools/gitrec.py). TIP is HEAD or an ancestor of it. The
tracked files under docs/ are read; nothing else is. A second run changes nothing.

What counts as a reference: the longest run of letters, digits and `_ . / -` is one word, and a word is rewritten only as a whole:
- the whole old path, also after a prefix that ends in `/` (`../src/main/x.c`);
- a tail of it that names one file of BASE: `st05/text.c`, `text_80113E6C.c`, or without the extension `st05/text`;
- an address stem (`game_800485E4`), alone or as a part of a longer path between `/` and `.` (`asm/us/main/nonmatchings/game_800485E4/x.s`).
  Followed by another extension than DERIVED (`text_80105994.objdump`) it names the output of a past run and is left as written.
A plain stem alone (`text`, `museum`) is an ordinary word and never a reference. A reference that fits several files of BASE (`text.c`)
is left as written and printed as `review`.

Left as written, and printed as `kept`: a table row ending in `<!-- rename:keep -->` (tools/rename.py), a reference after `was`,
`formerly` or `renamed from`, and a line that names the new file too: it records the rename.

Dated records, never read (RECORDS): docs/claims.md, docs/claims-archive.md, docs/naming-log.md, docs/naming-log/, docs/hard/,
docs/hard-*.md, docs/progress.csv, docs/lane-rules-history.md, docs/release-notes-*, docs/release-audit-*, and the one-time studies
docs/fakematch-census.md, docs/g0-survey.md, docs/d7-study.md, docs/ruling-candidates.md.

A rename that cannot be trusted is a `GAP:` line and is not applied: a pair across folders whose text also changed (git may have paired
two look-alikes), an old path that exists again, a new path that is gone, a new name that is another file's old name.
Exit 0 done, 3 done with references left for review, 1 a GAP, 2 usage, a git failure or an uncommitted docs/ (nothing written).
Tests: tests/test_renamedocs.py.
"""
import argparse
import os
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
RECORDS = re.compile(r"docs/(?:claims\.md|claims-archive\.md|naming-log\.md|naming-log/.*|hard/.*|hard-[^/]*\.md|progress\.csv"
                     r"|lane-rules-history\.md|release-(?:notes|audit)-[^/]*|fakematch-census\.md|g0-survey\.md|d7-study\.md"
                     r"|ruling-candidates\.md)", re.S)
BINARY = (".png", ".jpg")
KEEP_ROW = re.compile(r"^\s*\|.*<!--\s*rename:keep\s*-->\s*\|?\s*$")       # tools/rename.py's marker
WAS = re.compile(r"\b(?:was|formerly|renamed from)[\s`\"'(]*$", re.I)
WORD = re.compile(r"[\w./-]+")
ADDRESS = re.compile(r"\w+_[0-9A-Fa-f]{8}")
DERIVED = ("c", "h", "inc", "s", "o", "dbl", "yaml")                       # NAME.<this>: a source, build or config file of today
RANGE = re.compile(r"([^\s.-](?:[^\s.]|\.(?!\.))*)\.\.([^\s.-](?:[^\s.]|\.(?!\.))*)")


def stem(path):
    return os.path.splitext(path)[0]


def tail_of(path, tail):
    return path == tail or path.endswith("/" + tail)


class Renames:
    """The trusted renames {old: new} of BASE..TIP, the GAP lines of the others, and BASE's files by name."""

    def __init__(self, changes, base_files, live):
        self.new, self.gaps = {}, []
        pairs = {c.old: c for c in changes if c.status == "R"}
        for old, c in pairs.items():
            why = None
            if os.path.dirname(old) != os.path.dirname(c.new) and c.score != 100:
                why = f"another folder and only {c.score}% alike: check that it is the same file"
            elif old in live:
                why = "the old path exists again"
            elif c.new not in live:
                why = "the new path is gone (renamed again? use a later TIP)"
            elif c.new in pairs or any(o != old and p.new == old for o, p in pairs.items()):
                why = "one file's new name is another's old name"
            if why:
                self.gaps.append(f"GAP: {old} -> {c.new}: {why}; not applied")
            else:
                self.new[old] = c.new
        self.by_name, self.by_stem = defaultdict(set), defaultdict(set)
        for path in base_files:
            name = os.path.basename(path)
            self.by_name[name].add(path)
            self.by_stem[stem(name)].add(path)

    def files(self, word):
        """(the files of BASE that WORD is a tail of, True when with their extension); without it WORD needs two parts or more."""
        name = os.path.basename(word)
        found = {p for p in self.by_name.get(name, ()) if tail_of(p, word)}
        if found or "/" not in word:
            return found, True
        return {p for p in self.by_stem.get(name, ()) if tail_of(stem(p), word)}, False

    def resolve(self, word):
        """(new word, {old paths used}, None), or (None, set(), candidates) when WORD is ambiguous; the word itself when no reference."""
        parts = word.split("/")
        for at in range(len(parts)):                                  # the whole path, after any prefix
            old = "/".join(parts[at:])
            if old in self.new and "/" in old:
                return "/".join([*parts[:at], self.new[old]]), {old}, None
        found, exact = self.files(word)
        if found:
            if not found & self.new.keys():
                return word, set(), None
            news = {self.new[p] if exact else stem(self.new[p]) for p in found if p in self.new}
            if all(tail_of(n, word) for n in news) and found <= self.new.keys():
                return word, set(), None                              # a moved file whose tail still fits
            tails = {"/".join(n.split("/")[-len(parts):]) for n in news}
            moved = any(os.path.dirname(p) != os.path.dirname(self.new[p]) for p in found if p in self.new)
            if moved or len(tails) != 1 or not found <= self.new.keys():
                return None, set(), sorted(found)
            return tails.pop(), found, None
        out, used = [], set()
        pieces = re.split(r"([/.])", word)
        for at, piece in enumerate(pieces):
            files = self.by_stem.get(piece, set()) if ADDRESS.fullmatch(piece) else set()
            if pieces[at + 1:at + 2] == ["."] and pieces[at + 2] not in DERIVED:
                files = set()                                         # `x_80105994.objdump`: the output of a past run
            if files & self.new.keys():
                if len(files) > 1:                                    # overlay addresses overlap: an earlier part names the folder
                    files = {p for p in files if os.path.basename(os.path.dirname(p)) in pieces[:at]} or files
                stems = {stem(os.path.basename(self.new.get(p, p))) for p in files}
                if len(stems) != 1:
                    return None, set(), sorted(files)
                piece = stems.pop()
                used |= files & self.new.keys()
            out.append(piece)
        return "".join(out), used, None

    def names_new(self, line, old):
        """LINE names OLD's new file: a tail with its extension or folder, or a stem no plain word has (with a `_`)."""
        new = self.new[old]
        for m in WORD.finditer(line):
            word = m[0].rstrip(".-")
            if "/" in word or "." in word:
                if tail_of(word, new) or tail_of(new, word) or "/" in word and tail_of(stem(new), word):
                    return True
            elif "_" in word and word == stem(os.path.basename(new)):
                return True
        return False


def rewrite(text, renames, say=lambda kind, line, what: None):
    """TEXT with its references rewritten; SAY gets ("change" | "kept" | "review", line number, text) for each reference."""
    lines = text.split("\n")
    for number, line in enumerate(lines, 1):
        out, at = [], 0
        for m in WORD.finditer(line):
            word = m[0].rstrip(".-")
            new, used, candidates = renames.resolve(word)
            if candidates:
                say("review", number, f"{word} (could be {', '.join(candidates[:4])}{', ...' if len(candidates) > 4 else ''})")
            elif new != word:
                if KEEP_ROW.match(line):
                    say("kept", number, f"{word} (rename:keep row)")
                elif WAS.search(line[:m.start()]):
                    say("kept", number, f"{word} (named as the old name)")
                elif any(renames.names_new(line, old) for old in used):
                    say("kept", number, f"{word} (the line names the new file too)")
                else:
                    say("change", number, f"{word} -> {new}")
                    out += [line[at:m.start()], new]
                    at = m.start() + len(word)
        lines[number - 1] = "".join(out) + line[at:]
    return "\n".join(lines)


def commit(root, name):
    return gitrec.git(root, "rev-parse", "--verify", "--quiet", "--end-of-options", name + "^{commit}").decode().strip()


def paths(out):
    return [os.fsdecode(p) for p in out.split(b"\0") if p]


def run(root, rng, write=False, out=sys.stdout):
    m = RANGE.fullmatch(rng)
    if not m:
        print(f"renamedocs: {rng!r} is not BASE..TIP", file=sys.stderr)
        return 2
    try:
        base, tip = commit(root, m[1]), commit(root, m[2])
        for older, newer in ((base, tip), (tip, commit(root, "HEAD"))):
            if not gitrec.is_ancestor(root, older, newer):
                print(f"renamedocs: {older[:12]} is not an ancestor of {newer[:12]}", file=sys.stderr)
                return 2
        if write and gitrec.git(root, "status", "--porcelain", "-z", "--", "docs"):
            print("renamedocs: docs/ has uncommitted changes: commit them (or, after a stopped run, `git checkout -- docs`) first",
                  file=sys.stderr)
            return 2
        changes = gitrec.changes(root, "--no-ext-diff", "-M", "-l0", base, tip)
        base_files = [e.path for e in gitrec.tree_entries(gitrec.git(root, "ls-tree", "-r", "-z", base))]
        live = paths(gitrec.git(root, "ls-files", "-z"))
    except gitrec.GitRecordError as e:
        print(f"renamedocs: {e}", file=sys.stderr)
        return 2
    renames = Renames(changes, base_files, set(live))
    gaps, edits, count = list(renames.gaps), {}, defaultdict(int)
    for rel in live:
        if not rel.startswith("docs/") or RECORDS.fullmatch(rel) or rel.endswith(BINARY):
            continue
        path = Path(root) / rel
        try:
            if path.is_symlink():
                raise ValueError("a symbolic link")
            text = path.read_bytes().decode("utf-8")
        except (OSError, ValueError) as e:
            gaps.append(f"GAP: {rel}: not read ({e})")
            continue

        def say(kind, line, what, rel=rel):
            count[kind] += 1
            print(f"{kind} {rel}:{line}: {what}", file=out)
        new = rewrite(text, renames, say)
        if new != text:
            if rewrite(new, renames) != new:
                gaps.append(f"GAP: {rel}: a second run would change it again; not written")
                continue
            edits[rel] = new
    for gap in gaps:
        print(gap, file=out)
    if write:
        for rel, text in edits.items():
            (Path(root) / rel).write_bytes(text.encode("utf-8"))
    print(f"renamedocs: {len(renames.new)} rename(s) of {base[:12]}..{tip[:12]}; {count['change']} reference(s) in {len(edits)} file(s) "
          f"{'rewritten' if write else 'to rewrite (dry run)'}, {count['kept']} kept, {count['review']} for review, {len(gaps)} GAP(s)", file=out)
    return 1 if gaps else 3 if count["review"] else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("range", metavar="BASE..TIP")
    ap.add_argument("--write", action="store_true", help="write the changes (default: a dry run)")
    a = ap.parse_args(argv)
    try:
        return run(ROOT, a.range, a.write)
    except OSError as e:
        print(f"renamedocs: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
