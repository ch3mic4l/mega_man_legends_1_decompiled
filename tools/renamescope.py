#!/usr/bin/env python3
"""Pre-commit check of a rename-only task (m7-renametool20a; retro 2026-12-21: rename-only briefs kept growing tool edits).

    python3 tools/renamescope.py --staged          (.githooks/pre-commit)

The task is the one Servbot runs in this pane (`servbot current`), its brief the file `servbot show --json` names. When the brief has
the line `Scope: rename-only` (tools/orch/mkbrief.py scope=), a staged change under src/ or tools/ may differ from HEAD only in
identifiers and paths; anything else refuses the commit: "move to a tools task". Other paths (claim rows, naming documents, config/,
tests/) are free. Compared token by token, a renamed file with its old text. The commit proves two kinds of rename:
- a renamed file's path, or its name without the extension;
- an identifier that becomes the same new one at every place in all the changed files, and no other name becomes or was that new one.
  Never a keyword, a basic type or a Python builtin. A name that changes in one function or file only is not proven.
What may differ, by these renames only:
- C (.c .h .inc): identifiers and the words of strings. Comments and layout are free in code. A preprocessor line stays one line with the
  same directive, tokens and gaps between them (backslash-continued lines are joined, a comment is a gap); in #pragma, #error and the
  like nothing changes. Character literals never change. A form this file does not read (a stray quote, a trigraph, `%:`, a backslash
  followed by spaces at a line's end) refuses.
- Python: identifiers and the words of strings; comments and line breaks inside a statement are free.
- any other file: the words of its whole text.
- In strings and other files an identifier of one or two letters is never proven (`"r"`, `"%s"`), and an escape (`\\n`) is no word.
- A file added, deleted, changed in type or mode only, or that cannot be read as such text is more than a rename.
When it is not sure it refuses. It sees tokens, not meaning: `memcpy` made `memmove` everywhere passes (make check and the reviewer see it).

No verdict, so the commit is allowed and stderr says `renamescope: the check did not run (why)`: no Servbot, no running task, no brief,
or a Scope line that only resembles the one above. Silent: nothing staged under src/ or tools/, a merge in progress, another task.
Once the task is known to be rename-only, a git failure refuses. Exit 0 allowed, 1 refused, 2 usage. Tests: tests/test_renamescope.py.
"""
import argparse
import builtins
import io
import json
import keyword
import os
import re
import subprocess
import sys
import tokenize
from bisect import bisect_right
from collections import defaultdict
from itertools import accumulate, zip_longest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402

SCOPED = ("src/", "tools/")
SCOPE_LINE = re.compile(r"^\W*scope\W+rename[-_ ]only\W*$", re.I | re.M)
LIKE_SCOPE = re.compile(r"^\W*scope\W+rename[-_ ]only\b.*$", re.I | re.M)
TASK = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]*")
WAIT = 20                                               # seconds for one servbot call
C_RESERVED = frozenset("""auto break case char const continue default do double else enum extern float for goto if inline int long
    register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while asm __asm__
    __attribute__ __volatile__ define undef include ifdef ifndef elif endif defined pragma error line
    s8 u8 s16 u16 s32 u32 s64 u64 sint8 uint8 sint16 uint16 sint32 uint32 sint64 uint64
    int8_t uint8_t int16_t uint16_t int32_t uint32_t int64_t uint64_t size_t intptr_t uintptr_t""".split())
PY_RESERVED = frozenset(keyword.kwlist) | frozenset(dir(builtins))
C_TOKEN = re.compile(r"""(?P<nl>\n)|(?P<gap>(?:[^\S\n]|/\*.*?\*/|//[^\n]*)+)
    |(?P<str>(?:u8|[LuU])?"(?:\\.|[^"\\\n])*")|(?P<chr>(?:u8|[LuU])?'(?:\\.|[^'\\\n])*')
    |(?P<id>[^\W\d]\w*)|(?P<num>\.?\d(?:[eEpP][+-]|[\w.])*)
    |(?P<op><<=|>>=|\.\.\.|->|\+\+|--|<<|>>|&&|\|\||\#\#|[-+*/%&|^=!<>]=|%:|/\*|.)""", re.S | re.X)
C_HEADER = re.compile(r"(?P<str><[^>\n]*>)")            # the file name of `#include <...>`
C_UNREAD = re.compile(r"\\[^\S\n]+\n|\?\?[=/'()!<>-]")
INCLUDES = ("include", "include_next", "import")
NAMED_DIRECTIVES = frozenset(("define", "undef", "if", "ifdef", "ifndef", "elif", *INCLUDES))     # their lines may hold renamed names
WORDS = re.compile(r"\\(?:x[0-9a-fA-F]+|[0-7]{1,3}|u[0-9a-fA-F]{4}|U[0-9a-fA-F]{8}|.)|\w+|\s+|[^\w\s]", re.S)


class Unread(ValueError):
    """A C form this check does not read: the change is refused."""


class NoVerdict(Exception):
    """The task or its scope is unknown: the commit is allowed, and the reason printed."""


def c_tokens(text):
    if C_UNREAD.search(text):
        raise Unread("a trigraph, or a backslash and spaces at a line's end")
    parts = text.split("\\\n")
    text, joints = "".join(parts), list(accumulate(map(len, parts)))[:-1]
    line, pos, fresh, gap = 1, 0, True, False           # fresh: nothing but gaps on this line so far
    directive = None                                    # None in code, "" after the `#`, then the directive's name
    while pos < len(text):
        m = (directive in INCLUDES and C_HEADER.match(text, pos)) or C_TOKEN.match(text, pos)
        kind, tok, at = m.lastgroup, m[0], line + bisect_right(joints, pos)
        line, pos = line + tok.count("\n"), m.end()
        if kind == "gap":
            gap = True
        elif kind == "nl":
            if directive is not None:
                yield "op", "(end of line)", at
            directive, fresh, gap = None, True, False
        elif kind == "op" and tok in ('"', "'", "\\", "/*", "%:"):
            raise Unread(f"line {at}: a stray {tok}")
        elif fresh and tok == "#":
            directive, fresh, gap = "", False, False
        elif directive == "":
            directive, gap = tok, False
            yield "op", "#" + tok, at
        else:
            if directive is not None and gap:
                yield "op", " ", at
            yield kind if directive is None or directive in NAMED_DIRECTIVES else "op", tok, at
            fresh = gap = False
    if directive is not None:
        yield "op", "(end of line)", line + len(joints)


def py_tokens(text):
    skip = (tokenize.COMMENT, tokenize.NL, tokenize.ENCODING, tokenize.ENDMARKER)
    for t in tokenize.generate_tokens(io.StringIO(text).readline):
        if t.type in skip:
            continue
        kind = tokenize.tok_name[t.type]
        if kind in ("NEWLINE", "INDENT", "DEDENT"):
            yield "op", kind, t.start[0]
        else:
            yield "id" if kind == "NAME" else "str" if "STRING" in kind else "op", t.string, t.start[0]


def tokens(path, text):
    if path.endswith((".c", ".h", ".inc")):
        return list(c_tokens(text)), C_RESERVED
    if path.endswith(".py"):
        return list(py_tokens(text)), PY_RESERVED
    return [("str", line, n) for n, line in enumerate(text.split("\n"), 1)], frozenset()


def words_differ(old, new, moved, renamed):
    """True when the texts OLD and NEW differ in more than MOVED {old path: new path} and RENAMED {(old word, new word)}."""
    if moved:
        paths = "|".join(re.escape(a) for a in sorted(moved, key=len, reverse=True))
        old = re.sub(rf"(?<![\w.-])(?:{paths})(?![\w-])", lambda m: moved[m[0]], old)
    return any(a != b and (a, b) not in renamed for a, b in zip_longest(WORDS.findall(old), WORDS.findall(new)))


def proven(pairs, reserved):
    """{(old, new)} of the identifiers renamed one to one among PAIRS, every identifier's (old, new) at its place, unchanged ones too."""
    news, olds = defaultdict(set), defaultdict(set)
    for a, b in pairs:
        news[a].add(b)
        olds[b].add(a)
    return {(a, b) for a, b in pairs if a != b and len(news[a]) == len(olds[b]) == 1 and b not in news and not {a, b} & reserved}


def compare(files, moved):
    """The first difference beyond proven renames of each file: [(path, line, old, new)]. FILES: [(path, old text, new text)]."""
    texts, bad, ids = [], [], []
    for path, old, new in files:
        if old == new:
            continue
        try:
            (was, reserved), (now, _r) = tokens(path, old), tokens(path, new)
        except (tokenize.TokenError, SyntaxError) as e:
            bad.append((path, 1, "", f"not readable as Python: {e}"))
            continue
        except Unread as e:
            bad.append((path, 1, "", f"not readable as C: {e}"))
            continue
        texts.append((path, was, now))
        ids += [(a[1], b[1], reserved) for a, b in zip(was, now) if a[0] == b[0] == "id"]
    names = proven([(a, b) for a, b, _r in ids], frozenset().union(*({a, b} & r for a, b, r in ids)))
    stems = {(os.path.splitext(os.path.basename(a))[0], os.path.splitext(os.path.basename(b))[0]) for a, b in moved.items()}
    words = stems | {(a, b) for a, b in names if min(len(a), len(b)) > 2}
    for path, was, now in texts:
        for a, b in zip_longest(was, now, fillvalue=("end", "(end of file)", 0)):
            if a[:2] == b[:2]:
                continue
            if a[0] == b[0] == "id" and (a[1], b[1]) in names:
                continue
            if a[0] == b[0] == "str" and not words_differ(a[1], b[1], moved, words):
                continue
            bad.append((path, b[2] or a[2], a[1], b[1]))
            break
    return bad


def servbot(*args):
    what = "servbot " + args[0]
    try:
        r = subprocess.run(["servbot", *args], capture_output=True, text=True, timeout=WAIT, stdin=subprocess.DEVNULL)
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        raise NoVerdict(f"{what}: {type(e).__name__}") from e
    if r.returncode:
        raise NoVerdict(f"{what} exited {r.returncode}: no running task here?")
    return r.stdout


def rename_only():
    """The running task's id when its brief says `Scope: rename-only`, else None; NoVerdict when that cannot be told."""
    task = servbot("current").strip()
    if not TASK.fullmatch(task):
        raise NoVerdict(f"servbot current printed no task id: {task[:60]!r}")
    try:
        brief = json.loads(servbot("show", "--json", task))["task"]["brief"]
        text = Path(brief).read_text(encoding="utf-8")
    except (OSError, ValueError, KeyError, TypeError) as e:
        raise NoVerdict(f"no readable brief of {task}: {type(e).__name__}") from e
    if SCOPE_LINE.search(text):
        return task
    like = LIKE_SCOPE.search(text)
    if like:
        raise NoVerdict(f"the brief of {task} has `{like[0].strip()[:80]}`, not `Scope: rename-only`")
    return None


def staged_changes(cwd):
    return gitrec.changes(cwd, "--cached", "--no-ext-diff", "-M20%", "-l0")


def findings(cwd, changes):
    """The refusals of the staged CHANGES, one line each."""
    out, files = [], []
    moved = {c.old: c.new for c in changes if c.status == "R"}
    for c in changes:
        path = c.new or c.old
        if not any(p and p.startswith(SCOPED) for p in (c.old, c.new)):
            continue
        if c.status not in ("M", "R"):
            out.append(f"{path}: {dict(A='a new file', D='a deleted file', T='another file type').get(c.status, c.status)}")
            continue
        old, new = (gitrec.git(cwd, "cat-file", "blob", spec) for spec in (f"HEAD:{c.old}", f":0:{c.new}"))
        if old == new:
            if c.status == "M":
                out.append(f"{path}: another file mode")
            continue
        try:
            files.append((path, old.decode("utf-8"), new.decode("utf-8")))
        except UnicodeDecodeError:
            out.append(f"{path}: changed, and no UTF-8 text")
    out += [f"{path}:{line}: `{a[:80]}` -> `{b[:80]}`" for path, line, a, b in compare(files, moved)]
    return out


def staged(cwd=None):
    """(code, message or None) for the commit being made."""
    try:
        if gitrec.ancestor(subprocess.run(["git", "rev-parse", "-q", "--verify", "MERGE_HEAD"], cwd=cwd, capture_output=True).returncode,
                           "git rev-parse MERGE_HEAD"):
            return 0, None                              # a merge brings other tasks' commits
        changes, error = staged_changes(cwd), None
        if not any(p and p.startswith(SCOPED) for c in changes for p in (c.old, c.new)):
            return 0, None
    except (OSError, gitrec.GitRecordError) as e:
        changes, error = [], e
    try:
        task = rename_only()
    except NoVerdict as e:
        return 0, f"renamescope: the check did not run ({e})"
    if task is None:
        return 0, None
    try:
        if error:
            raise error
        bad = findings(cwd, changes)
    except (OSError, gitrec.GitRecordError) as e:
        return 1, f"renamescope: GAP: {task} is rename-only and the staged change cannot be read ({e}); commit refused"
    if not bad:
        return 0, None
    shown = "\n".join("  " + b for b in bad[:20]) + (f"\n  ... and {len(bad) - 20} more" if len(bad) > 20 else "")
    return 1, (f"renamescope: commit refused: the brief of {task} says `Scope: rename-only`, and this is more than identifiers and "
               f"paths:\n{shown}\nmove to a tools task (name it in the report); rename commits hold only the renames.")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--staged", action="store_true", required=True, help="HEAD against the index (the pre-commit hook)")
    ap.parse_args(argv)
    code, message = staged()
    if message:
        print(message, file=sys.stderr)
    return code


if __name__ == "__main__":
    sys.exit(main())
