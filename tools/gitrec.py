"""The one decoder of git's record output for tools/ and tests/ (m7-toolfix20a; retro 2026-12-21 Tier A #2).

Every function takes the text or bytes one successful git child printed and returns plain records, or raises GitRecordError on any
form it does not list: never a skipped record, never a silent default. Bytes are read as UTF-8 with surrogateescape, so a path
keeps its exact bytes (`os.fsencode(path)`). The accepted and refused forms are the corpus's `git-*` families
(tests/data/foreign_syntax.yaml); tests/test_gitrec_guard.py refuses a new hand-written tab split of git output elsewhere.

  name_status(out)     `git diff|diff-tree|show --name-status -z`: A, D, M, T with one path; R, C with a score 000-100 and two paths
  log_records(out, n)  `git log -z --format=F1%x00F2...` (n fields; z=False: one record per line, the last ending in a newline)
  tree_entries(out)    `git ls-tree [-r] -z` (z=False: one per line; a C-quoted path is refused)
  stage_entries(out)   `git ls-files --stage -z`
  remote_refs(out)     `git ls-remote` (no --symref)
  ancestor(code)       the exit status of `git merge-base --is-ancestor`: 0 yes, 1 no, anything else is an error
"""
import re
import subprocess
import sys
from typing import NamedTuple

SHA = r"(?:[0-9a-f]{40}|[0-9a-f]{64})"
SHA_RE = re.compile(SHA)
SCORED_RE = re.compile(r"([RC])([0-9]{3})")
TREE_RE = re.compile(rf"([0-7]{{6}}) (blob|tree|commit) ({SHA})\t(.+)", re.S)
STAGE_RE = re.compile(rf"([0-7]{{6}}) ({SHA}) ([0-3])\t(.+)", re.S)
REMOTE_RE = re.compile(rf"({SHA})\t(\S+)")


class GitRecordError(ValueError):
    """A git child failed, or printed a record outside the accepted forms."""


class Change(NamedTuple):
    status: str             # A D M T R C
    score: int | None       # R and C only
    old: str | None         # None for A
    new: str | None         # None for D


class TreeEntry(NamedTuple):
    mode: str
    kind: str               # blob tree commit
    oid: str
    path: str


class StageEntry(NamedTuple):
    mode: str
    oid: str
    stage: int
    path: str


def _text(out):
    return out.decode("utf-8", "surrogateescape") if isinstance(out, bytes) else out


def _records(out, end, what):
    """The END-terminated records of OUT; an output whose last record lacks its terminator was cut off."""
    text = _text(out)
    if not text:
        return []
    if not text.endswith(end):
        raise GitRecordError(f"{what}: output cut off (no terminator after its last record)")
    return text[:-1].split(end)


def name_status(out):
    """[Change] of `--name-status -z` output (git-diff(1), "Raw output format")."""
    what = "git name-status"
    fields, at, changes = _records(out, "\0", what), 0, []
    while at < len(fields):
        status = fields[at]
        scored = SCORED_RE.fullmatch(status)
        if scored and int(scored[2]) <= 100:
            paths = fields[at + 1:at + 3]
            want = 2
        elif status in ("A", "D", "M", "T"):
            paths = fields[at + 1:at + 2]
            want = 1
        else:
            raise GitRecordError(f"{what} record with an unknown status {status[:80]!r}")
        if len(paths) != want or not all(paths):
            raise GitRecordError(f"{what} record {status} without its {want} path(s): {paths!r}")
        if scored:
            changes.append(Change(scored[1], int(scored[2]), *paths))
        else:
            changes.append(Change(status, None, None if status == "A" else paths[0], None if status == "D" else paths[0]))
        at += 1 + want
    return changes


def log_records(out, fields, z=True):
    """[(field, ...)] of a `git log` whose format joins FIELDS placeholders by %x00, the first of them %H. Z: `-z`, each record
    ends in NUL; else each ends in a newline, so no field may hold one (%s never does, %B can)."""
    what = "git log"
    if z:
        flat = _records(out, "\0", what)
        if len(flat) % fields:
            raise GitRecordError(f"{what}: {len(flat)} fields, not a multiple of {fields}")
        rows = [tuple(flat[i:i + fields]) for i in range(0, len(flat), fields)]
    else:
        rows = [tuple(line.split("\0")) for line in _records(out, "\n", what)]
    for i, row in enumerate(rows, 1):
        if len(row) != fields:
            raise GitRecordError(f"{what}: record {i} has {len(row)} fields, want {fields}: {row!r:.120}")
        if not SHA_RE.fullmatch(row[0]):
            raise GitRecordError(f"{what}: record {i} does not start with a full commit sha: {row[0][:80]!r}")
    return rows


def tree_entries(out, z=True):
    entries = []
    for record in _records(out, "\0" if z else "\n", "git ls-tree"):
        m = TREE_RE.fullmatch(record)
        if not m or not z and m[4].startswith('"'):
            raise GitRecordError(f"git ls-tree: not `mode type oid TAB path`: {record[:120]!r}")
        entries.append(TreeEntry(*m.groups()))
    return entries


def stage_entries(out):
    entries = []
    for record in _records(out, "\0", "git ls-files --stage"):
        m = STAGE_RE.fullmatch(record)
        if not m:
            raise GitRecordError(f"git ls-files --stage: not `mode oid stage TAB path`: {record[:120]!r}")
        entries.append(StageEntry(m[1], m[2], int(m[3]), m[4]))
    return entries


def remote_refs(out):
    """[(oid, ref)] of `git ls-remote`."""
    refs = []
    for record in _records(out, "\n", "git ls-remote"):
        m = REMOTE_RE.fullmatch(record)
        if not m:
            raise GitRecordError(f"git ls-remote: not `oid TAB ref`: {record[:120]!r}")
        refs.append((m[1], m[2]))
    return refs


def ancestor(code, what="git merge-base --is-ancestor", stderr=""):
    """The answer in the exit status CODE: 0 True, 1 False; any other (a bad revision, a signal) is no answer."""
    if code not in (0, 1):
        raise GitRecordError(f"{what} exited {code}: {_text(stderr or '').strip()[:200]}")
    return code == 0


# --- children ----------------------------------------------------------------------------------------------------------------

def git(cwd, *args, timeout=None):
    """stdout (bytes) of one git child; GitRecordError when it cannot start, times out or exits non-zero."""
    what = "git " + " ".join(map(str, args[:3]))
    try:
        r = subprocess.run(["git", *map(str, args)], cwd=cwd, stdin=subprocess.DEVNULL, capture_output=True, timeout=timeout)
    except (OSError, subprocess.SubprocessError) as e:
        raise GitRecordError(f"{what}: {type(e).__name__}: {e}") from e
    if r.returncode:
        raise GitRecordError(f"{what} exited {r.returncode}: {_text(r.stderr).strip()[:200]}")
    return r.stdout


def changes(cwd, *args):
    """[Change] of `git diff --name-status -z ARGS`."""
    return name_status(git(cwd, "diff", "--name-status", "-z", *args))


def log(cwd, placeholders, *args):
    """[(field, ...)] of `git log ARGS` with PLACEHOLDERS (the first `%H`), e.g. log(tree, ("%H", "%P", "%s"), "A..B")."""
    return log_records(git(cwd, "log", "-z", "--format=" + "%x00".join(placeholders), *args), len(placeholders))


def is_ancestor(cwd, older, newer, timeout=60):
    """True or False as git answers; GitRecordError when it cannot."""
    what = f"git merge-base --is-ancestor {str(older)[:12]} {str(newer)[:12]}"
    try:
        r = subprocess.run(["git", "merge-base", "--is-ancestor", older, newer], cwd=cwd, stdin=subprocess.DEVNULL,
                           capture_output=True, timeout=timeout)
    except (OSError, subprocess.SubprocessError) as e:
        raise GitRecordError(f"{what}: {type(e).__name__}: {e}") from e
    return ancestor(r.returncode, what, r.stderr)


def known_ancestor(cwd, older, newer, tool, timeout=60):
    """is_ancestor for a caller whose False is its refusing answer: an error is a `GAP:` line on stderr, then False."""
    try:
        return is_ancestor(cwd, older, newer, timeout)
    except GitRecordError as e:
        print(f"{tool}: GAP: {e}; taken as no ancestor", file=sys.stderr)
        return False
