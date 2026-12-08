#!/usr/bin/env python3
"""protectlint.py --range BASE[..TIP] [TIP] [--brief BRIEF] : the protected lines of `src/**` a range changes (m7-retrotool23 r1,
retro 2026-12-06 #3).

Typing sweeps keep editing lines their brief protects. A line is protected when, at BASE, it matches a pattern of
`config/protectlint.txt` (data, case-insensitive):
  - `comment` patterns (a codegen warning: "NEEDED", "codegen", "changes the code", ...) are matched against comment text. A hit
    protects its line; a hit in a comment-only line protects its whole comment block and the first code line after the block (the
    warning written above a statement).
  - `function` patterns do the same, and a hit in the leading comment of a function definition protects the whole function
    (header to closing brace: "keep ... the direct casts at the other accesses").
  - `line` patterns (a frozen symbol, `D_800B51C4`) are matched against the whole line, code included, and protect that line.

The range is walked commit by commit along the first parent. Each commit's diff (`git diff -U0 C^1 C -- src`) moves the protected
lines it does not touch; a protected line inside a hunk is a finding unless the same text (whitespace collapsed) is among the
lines the commit adds to that file (a moved but unchanged line: it is followed to its new place). A protected line a merge
commit changes came from the merged branch: it is printed as `via merge` and not counted. Limits: a file renamed or moved to
another file reads as deleted lines (findings); a protected line that is changed and later restored still counts (the commit
that changed it is named); lines added in the range are never protected.

Escape: a brief that unfreezes a pattern (e.g. a task that types the `D_800B51C4` sites) says so on its own line,
`Protect-allow: NAME[, NAME...]`; `--brief BRIEF` reads those lines (reportlint [X3] passes the task's brief). `--allow NAME` is
the same for a run by hand. Exit 0 clean, 1 on any finding, 2 on a usage or git error.

`--protected REV [PATH...]` prints the protected lines of the files at REV (all of `src/**` without PATHs) instead.
Stdlib only; reads git objects only, so any checkout holding both commits will do.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = "config/protectlint.txt"
SCOPES = ("comment", "function", "line")
ALLOW_RE = re.compile(r"^\s*[-*]?\s*`?Protect-allow:\s*(.+?)`?\s*$", re.M)
HUNK_RE = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")
SRC_RE = re.compile(r"^src/.*\.[ch]$")


def git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True, check=True).stdout


def load_patterns(text):
    """[(name, scope, compiled regex)] from the config text; ValueError on a malformed line."""
    out = []
    for n, raw in enumerate(text.splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        parts = [p.strip() for p in raw.split("|", 2)]
        if len(parts) != 3 or parts[1] not in SCOPES or not parts[0]:
            raise ValueError(f"{CONFIG}:{n}: want `NAME | {'|'.join(SCOPES)} | REGEX`: {raw.strip()}")
        out.append((parts[0], parts[1], re.compile(parts[2], re.I)))
    return out


def brief_allows(brief_text):
    """The pattern names the brief's `Protect-allow:` lines unfreeze."""
    names = set()
    for m in ALLOW_RE.finditer(brief_text or ""):
        names.update(x.strip(" `") for x in m.group(1).split(",") if x.strip(" `"))
    return names


def scan(text):
    """Per line (0-based): (code text, comment text, in comment), C comments and string/char literals understood. `in comment`
    is lexical membership: the line opens a comment or starts inside a block comment, so a line holding only `*/` or an empty
    interior line of a block comment counts although its comment text is empty (m7-retrotool23fix1)."""
    code, comm, lex = [[]], [[]], [False]
    i, n, state = 0, len(text), None
    while i < n:
        c = text[i]
        if c == "\n":
            if state == "line":
                state = None
            code.append([])
            comm.append([])
            lex.append(state == "block")
            i += 1
            continue
        if state == "block":
            if text.startswith("*/", i):
                state = None
                i += 2
                continue
            comm[-1].append(c)
        elif state == "line":
            comm[-1].append(c)
        elif state in ('"', "'"):
            code[-1].append(c)
            if c == "\\" and i + 1 < n and text[i + 1] != "\n":
                code[-1].append(text[i + 1])
                i += 1
            elif c == state:
                state = None
        elif text.startswith("/*", i):
            state = "block"
            lex[-1] = True
            comm[-1].append(" ")
            i += 2
            continue
        elif text.startswith("//", i):
            state = "line"
            lex[-1] = True
            i += 2
            continue
        else:
            if c in "\"'":
                state = c
            code[-1].append(c)
        i += 1
    return [("".join(a), "".join(b), c) for a, b, c in zip(code, comm, lex)]


def protected_lines(text, patterns, allow=frozenset()):
    """{1-based line: sorted pattern names} of the lines TEXT protects."""
    lines = text.split("\n")
    rows = scan(text)
    prot = {}

    def mark(ln, name):
        if 0 <= ln < len(lines):
            prot.setdefault(ln + 1, set()).add(name)

    # a comment-only line: lexically in a comment (delimiter-only and empty interior lines included) with no code
    comment_only = [inc and not cd.strip() for cd, _cm, inc in rows]
    # function spans {header line: [its lines]}: a code line at column 0 holding '(' and no ';' at depth 0, to the closing brace
    spans, depth, start, opened = {}, 0, None, False
    for k, (cd, _cm, _inc) in enumerate(rows):
        if depth == 0 and start is None and re.match(r"[A-Za-z_]", lines[k]) and "(" in cd and not cd.rstrip().endswith(";"):
            start, opened = k, False
            spans[k] = []
        if start is not None:
            spans[start].append(k)
        for ch in cd:
            if ch == "{":
                depth += 1
                opened = True
            elif ch == "}":
                depth -= 1
        if depth < 0:
            depth = 0
        if start is not None and ((opened and depth == 0) or (not opened and cd.rstrip().endswith(";"))):
            start = None
    for name, scope, rx in patterns:
        if name in allow:
            continue
        for k, (cd, cm, _inc) in enumerate(rows):
            hit = rx.search(lines[k]) if scope == "line" else rx.search(cm)
            if not hit:
                continue
            mark(k, name)
            if scope == "line" or not comment_only[k]:
                continue
            a = k
            while a > 0 and comment_only[a - 1]:
                a -= 1
            b = k
            while b + 1 < len(rows) and comment_only[b + 1]:
                b += 1
            for j in range(a, b + 1):
                mark(j, name)
            nxt = b + 1
            if nxt < len(rows) and rows[nxt][0].strip():
                mark(nxt, name)
                if scope == "function" and nxt in spans:
                    for j in spans[nxt]:
                        mark(j, name)
    return {ln: sorted(v) for ln, v in prot.items()}


def norm(s):
    return " ".join(s.split())


def parse_diff(diff):
    """{path: [(old_start, old_count, new_start, new_count, [- lines], [+ lines])]} of a `git diff -U0` output."""
    files, path, hunk, head = {}, None, None, False
    for line in diff.split("\n"):
        if line.startswith("diff --git "):
            path, hunk, head = None, None, True
        elif head and line.startswith("--- "):
            old = line[4:]
            path = old[2:] if old.startswith("a/") else None
        elif head and line.startswith("+++ "):
            new = line[4:]
            if path is None and new.startswith("b/"):
                path = new[2:]
            files.setdefault(path, [])
        elif (m := HUNK_RE.match(line)) and path is not None:
            head = False
            os_, oc, ns, nc = int(m.group(1)), int(m.group(2) or 1), int(m.group(3)), int(m.group(4) or 1)
            hunk = (os_, oc, ns, nc, [], [])
            files[path].append(hunk)
        elif hunk is not None and not head and line[:1] in ("-", "+"):
            (hunk[4] if line[0] == "-" else hunk[5]).append(line[1:])
    return files


def subject(cwd, sha):
    return git(cwd, "log", "-1", "--format=%s", sha).strip()


def range_findings(base, tip, cwd=ROOT, allow=frozenset(), patterns=None):
    """(findings, merged, stats) of BASE..TIP: findings and merge-carried changes as dicts (path, line, patterns, commit, subject,
    text); stats {'files': tracked files, 'protected': protected BASE lines in them, 'commits': first-parent commits walked}."""
    if patterns is None:
        patterns = load_patterns((Path(cwd) / CONFIG).read_text() if (Path(cwd) / CONFIG).exists()
                                 else git(cwd, "show", f"{tip}:{CONFIG}"))
    commits = git(cwd, "rev-list", "--first-parent", "--reverse", f"{base}..{tip}").split()
    track, texts = {}, {}          # path -> {current line: base line}; path -> base lines
    prot_of, findings, merged = {}, [], []
    for sha in commits:
        parents = git(cwd, "rev-list", "--parents", "-n", "1", sha).split()[1:]
        if not parents:
            continue
        is_merge = len(parents) > 1
        diff = git(cwd, "diff", "-U0", "--no-renames", "--no-color", "--no-ext-diff", parents[0], sha, "--", "src")
        for path, hunks in parse_diff(diff).items():
            if not SRC_RE.match(path or ""):
                continue
            if path not in track:
                try:
                    text = git(cwd, "show", f"{base}:{path}")
                except subprocess.CalledProcessError:
                    text = ""
                prot_of[path] = protected_lines(text, patterns, allow) if text else {}
                texts[path] = text.split("\n")
                track[path] = {ln: ln for ln in prot_of[path]}
            cur = track[path]
            if not cur:
                continue
            added = {}
            for h in hunks:
                for k, x in enumerate(h[5]):
                    added.setdefault(norm(x), []).append(h[2] + k)
            new, moved = {}, []
            for line, bl in sorted(cur.items()):
                shift, hit = 0, None
                for os_, oc, ns, nc, _m, _p in hunks:
                    old_end = os_ + oc - 1 if oc else os_
                    if oc and os_ <= line <= old_end:
                        hit = (os_, oc, ns, nc, _m, _p)
                        break
                    if (oc and old_end < line) or (not oc and os_ < line):
                        shift += nc - oc
                if hit is None:
                    new[line + shift] = bl
                    continue
                text = hit[4][line - hit[0]] if line - hit[0] < len(hit[4]) else ""
                spots = added.get(norm(text))
                if spots:
                    moved.append((spots.pop(0), bl))
                    continue
                rec = {"path": path, "line": bl, "patterns": prot_of[path][bl], "commit": sha, "subject": subject(cwd, sha),
                       "text": texts[path][bl - 1].strip() if bl - 1 < len(texts[path]) else ""}
                (merged if is_merge else findings).append(rec)
            for nl, bl in moved:
                new[nl] = bl
            track[path] = new
    stats = {"files": len(track), "protected": sum(len(v) for v in prot_of.values()), "commits": len(commits)}
    return findings, merged, stats


def fmt(rec, tag=""):
    return (f"{rec['path']}:{rec['line']} (BASE){tag}: [{', '.join(rec['patterns'])}] changed in {rec['commit'][:10]} "
            f"({rec['subject'][:70]}): {rec['text'][:120]}")


def split_range(args_range, tip):
    if ".." in args_range:
        base, _, t = args_range.partition("..")
        return base, t or tip or "HEAD"
    return args_range, tip or "HEAD"


def main(argv=None):
    ap = argparse.ArgumentParser(prog="protectlint.py", description=__doc__.split("\n\n")[0])
    ap.add_argument("--range", metavar="BASE[..TIP]", help="the range to check (TIP defaults to the positional TIP, else HEAD)")
    ap.add_argument("tip", nargs="?", help="the tip of the range")
    ap.add_argument("--head", help="the tip of the range (as devicelint)")
    ap.add_argument("--brief", help="the task's brief: its `Protect-allow: NAME[, NAME...]` lines unfreeze those patterns")
    ap.add_argument("--allow", action="append", default=[], metavar="NAME", help="unfreeze one pattern (by hand; briefs use --brief)")
    ap.add_argument("--protected", metavar="REV", help="print the protected lines at REV instead (positional PATHs after it)")
    ap.add_argument("paths", nargs="*", help=argparse.SUPPRESS)
    ap.add_argument("--tree", default=str(ROOT), help="the git checkout to read (default: this repo)")
    args, extra = ap.parse_known_args(argv)
    try:
        allow = set(args.allow)
        if args.brief:
            allow |= brief_allows(Path(args.brief).read_text())
        cfg = Path(args.tree) / CONFIG
        patterns = load_patterns(cfg.read_text())
        unknown = sorted(allow - {p[0] for p in patterns})
        if unknown:
            print(f"protectlint: unknown pattern name(s) to allow: {', '.join(unknown)} (names: {CONFIG})", file=sys.stderr)
            return 2
        if args.protected:
            paths = ([args.tip] if args.tip else []) + args.paths + extra
            if not paths:
                paths = [p for p in git(args.tree, "ls-tree", "-r", "--name-only", args.protected, "--", "src").split() if SRC_RE.match(p)]
            total = 0
            for p in paths:
                text = git(args.tree, "show", f"{args.protected}:{p}")
                for ln, names in sorted(protected_lines(text, patterns, allow).items()):
                    print(f"{p}:{ln}: [{', '.join(names)}] {text.split(chr(10))[ln - 1].strip()[:120]}")
                    total += 1
            print(f"protectlint --protected: {total} protected line(s) in {len(paths)} file(s)", file=sys.stderr)
            return 0
        if not args.range or extra or args.paths:
            ap.print_usage(sys.stderr)
            return 2
        base, tip = split_range(args.range, args.head or args.tip)
        findings, merged, stats = range_findings(base, tip, args.tree, allow, patterns)
    except (subprocess.CalledProcessError, OSError, ValueError) as e:
        msg = e.stderr.strip() if isinstance(e, subprocess.CalledProcessError) and e.stderr else str(e)
        print(f"protectlint --range: error: {msg[:300]}", file=sys.stderr)
        return 2
    for rec in findings:
        print(fmt(rec))
    for rec in merged:
        print(fmt(rec, " via merge, not counted"))
    allowed = f"; allowed: {', '.join(sorted(allow))}" if allow else ""
    print(f"protectlint --range: {len(findings)} finding(s) ({stats['protected']} protected BASE line(s) in {stats['files']} "
          f"changed file(s), {stats['commits']} commit(s){allowed})", file=sys.stderr)
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
