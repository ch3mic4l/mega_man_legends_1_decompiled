#!/usr/bin/env python3
"""Check summaries from retained run records (retro 2026-11-24 #2): one canonical result line per required check, read from the
run outputs a task keeps, so a report pastes results instead of retyping them.

  .venv/bin/python tools/checksummary.py run --task ID --check NAME [--label base|tip] [--mem-max SIZE] [--tree DIR] -- COMMAND ARGS...
  .venv/bin/python tools/checksummary.py record --task ID --check NAME --mjs-job JOB_ID [--rev SHA] [--label base|tip] [--tree DIR]
  .venv/bin/python tools/checksummary.py summary --task ID [--tree DIR] [--brief BRIEF] [--report REPORT] [--range BASE..TIP]

`run` runs COMMAND in the tree (stdout and stderr together, in order) and retains its output as `.team/<task>-<check>[-<label>].txt`
under a record header: the check, label, command, cwd, the revision it checked (`--head SHA` in the command, else HEAD), the range
(`--range A [B]` or a positional `A..B` in the command, B defaulting to that revision), the lane refs (master and every branch a
worktree has checked out, read when the run starts), the uncommitted file count (untracked files too; `.team/` is ignored), the exit status and the seconds. It prints the canonical line and exits with
the command's status. A second run of the same check and label replaces the file (the file is always one run).

`record` (m7-checksumjob1 r1, retrodocs2 review P3 1) retains a check that ran as an MJS job, in the same file and under the
same record header a `run` writes: it reads the job through the `mjs` client (`mjs status ID --json`, else `mjs ls -a --json`;
`mjs logs ID`; `$CHECKSUMMARY_MJS` names another client, for tests) and records the job's state, exit code, command, the
revision it ran at (the `/opt/mml/entry.sh SHA` argument or the job log's `mjs-entry: rev=` / `code-entry: rev=` line; `--rev`
when the job names none, and it must agree when the job names one) and its log tail (`--tail N`, 400 lines). It refuses (exit 2,
nothing written) a job that is not finished (state `done` or `failed` with an exit code), a revision it cannot tell or that
disagrees with `--rev`, and a revision that is not HEAD or an ancestor of HEAD. Exit 0 only when the job is `done` with exit 0;
1 otherwise (the record is kept: a failed job is a result). A job in state `failed` is recorded failed closed whatever its exit
code, 0 included (MJS marks a job failed when it cannot collect its results; m7-checksumjob1fix1). A record whose `mjs state` is
not finished or is `failed`, or whose revision the tip does not contain, is no pass (`failed closed`) for `summary` and
tools/reportlint.py alike.
A multi-check gate log (tools/mjs/gate.py's job script: `gate: >>> CHECK` opens each check's section, `gate: CHECK: PASS|WARN|FAIL
(exit N)` ends it, `gate: N/M passed` ends the log; m7-slmjs2) gives `record` only the section of `--check` (the marker's name as
gate.py prints it, or the same canonical name): its lines are the record's body and its own PASS/FAIL line its exit code (the
job's state still applies: a `failed` job fails closed). A gate log without that check's section, with two sections of the same
name, or a section with no PASS/FAIL line is refused (exit 2, nothing written), never another check's line; a log without markers
is recorded whole, as before.
Gate collection records by itself (m7-gaterecords1, retro 2026-12-13 #2): `record_gate()` writes one record per section of a
finished gate half (tools/mjs/gate.py --verdict, tools/commitgate.py --collect-only); a section of a job that did not pass with no
PASS/FAIL line of its own is recorded failed closed instead of refused, and a retained record of a later revision (or, at the same
revision, of a later MJS job) is kept. Only a log carrying the half's exact plan line (plan, task, kind, revision, half) is
recorded at all, and only a section's own PASS line records a pass (m7-gaterecords1fix1): an empty or foreign log records
nothing, a green job's log without the section's result line records it failed closed.

m7-retrotool4 (retro 2026-11-25 #3): check names are canonical (CHECK_ALIASES: `pc-san-test-farm`, `farm-test`, `make pc-test-farm`
... are all `farm`; the quick farm run is `make pc-test-quick-farm`; `pc-check` is `make pc-check`), the same when recording, when
reading a hand-written header and when reading the brief. A farm run's identity is its tested `rev` and group(s) from the farm
line (one run retained twice prints once). `--mem-max SIZE` runs COMMAND under a memory cap (tools/orch/mergetests.py's mem_prefix:
a systemd user scope, else the memory.max of the cgroup it runs in (an MJS job's -m), else prlimit --as); when no cap can be
set the command is not started and the record says `failed closed` (exit 2). A mergetests
output whose worker line says it ran without its cap (not the explicit MERGETESTS_MEMMAX=0) is failed closed too, exit 0 or not.

`summary` reads every retained output of the task: `.team/<task>-*.txt|log|out` in the tree, plus each `.team/...` file the report
names. A recorded output gives every field from its header; an older file without one gives what its text and name hold (the
tool's summary line, a sha in the file name, a namepreflight heading's range, a `lane refs:` line) and prints the rest as
`unrecorded`, never a guess. The required checks are the brief's `Checks:` and `Also:` commands (backticked, and the bare lint
names), plus reportlint (the report's own last check); without a brief, the retained outputs alone. A required check with no
retained output is printed as MISSING. Each line:

  - KIND: `<the tool's summary line>`[ at BASE|at tip] (exit N; `COMMAND`; range A..B at REV; lane refs: L1 SHA, ...; output `PATH`)

Last line `checksummary: N required check(s): M retained, K missing; R output(s) read; F failed (non-zero exit or failed closed),
U inconclusive` (each required check's exit status counts on its own, with or without a count). Exit 0 when
nothing required is missing or failed, 1 when something is, 2 usage. tools/reportlint.py reads the same records ([K1]-[K3]: lane refs of one run, BASE and tip counts,
a stated count or exit status against its retained output). Tests: tests/test_checksummary.py.
"""
from branches import integration_branch
import argparse
import contextlib
import io
import os
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

import farm_gate
import gateresult
import filenames
import gitrec
import pathroot
import pytestargs

HEADER = "# checksummary: record v1"
HEADER_END = "# ---"
FIELD_RE = re.compile(r"^# ([a-z ]+): ?(.*)$")
SHA_RE = re.compile(r"(?<![0-9a-f])[0-9a-f]{7,40}(?![0-9a-f])")
LANE_PAIR_RE = re.compile(r"([A-Za-z][\w.-]*)\s+([0-9a-f]{7,40})\b")
UNRECORDED = "unrecorded"

# (kind, summary-line pattern, count group): the tool's own last line. The first integer the group holds is the count.
SUMMARY_PATTERNS = [
    ("fakematch", re.compile(r"^fakematch --check: (\d+) finding\(s\)"), 1),
    ("formlint", re.compile(r"^formlint: (\d+) functions? in the range: \w+"), 1),
    ("devicelint", re.compile(r"^devicelint --(?:range|tree): (\d+) finding\(s\)"), 1),
    ("extentlint", re.compile(r"^extentlint --(?:range|tree): (\d+) hit\(s\)"), 1),
    ("xdeclcheck", re.compile(r"^xdeclcheck --\w+: .*?(\d+) mismatch\(es\)"), 1),
    ("tablecheck", re.compile(r"^tablecheck: (?:(?:\d+) unit\(s\), \d+ C functions in tables or records, (\d+) mismatch\(es\)|.*: clean$)"), 1),
    # the count is the renames; a LIVE or UNRELEASED line counts claim rows instead, so it gives no count (its line is quoted whole)
    ("namepreflight --evidence", re.compile(r"^namepreflight: (?:OK evidence \((\d+) rename\(s\)|LIVE \d+ claim row\(s\))"), 1),
    ("namepreflight", re.compile(r"^namepreflight: (?:OK \((\d+) rename\(s\)|UNRELEASED \d+ claim row\(s\))"), 1),
    ("reportlint", re.compile(r"^reportlint: (?:pre-review: (\d+) not accounted for|(\d+) findings?$)"), 1),
    ("claimslint", re.compile(r"^claimslint: .*?(\d+) row\(s\)"), 1),
    ("branchclash", re.compile(r"^branchclash: (?:OK \((\d+) file\(s\)|CONFLICT)"), 1),
    ("make check", re.compile(r"^make check: all (\d+) files byte-identical"), 1),
    ("make pc-check", re.compile(r"^pc-check: (?:(\d+) files compile clean|lint only|FAIL)"), 1),
    ("make pc-test-quick", re.compile(r"^pc-functest MJS QUICK: (?:PASS|FAIL) \((\d+) checks"), 1),
    ("make pc-test", re.compile(r"^pc-functest MJS: (?:PASS|FAIL) \((\d+) checks"), 1),
    ("make pc-test-quick-farm", re.compile(r"pc-functest FARM QUICK: (?:(?:PASS|FAIL) \((\d+) checks|NO VERDICT)"), 1),
    ("farm", re.compile(r"pc-functest FARM: (?:(?:PASS|FAIL) \((\d+) checks|NO VERDICT)"), 1),
    ("make mergetests-range", re.compile(r"^mergetests: (\d+) test files passed"), 1),
    ("pytest", re.compile(r"^=*\s*(?:\d+ failed, )?(\d+) passed\b"), 1),
]
KNOWN_LINTS = ("formlint", "devicelint", "extentlint", "xdeclcheck", "tablecheck", "claimslint", "branchclash", "fakematch")


def git(tree, *args):
    try:
        r = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return r.stdout.strip() if r.returncode == 0 else None


def resolve(tree, rev):
    """The full sha of REV in TREE, or None."""
    return git(tree, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}") if tree and rev else None


def task_stem(task):
    """`mml-m7-x-r1` (the Servbot id) and `m7-x-r1` name the same files: `.team/m7-x-r1-*`."""
    return task[4:] if task.startswith("mml-") else task


TASK_CAP = 136          # leave a readable check, digest and -base.txt


def task_key(task):
    """The task part of its records' names, for the writer (output_name) and the reader (retained_files) alike: the stem, or a
    longer stem cut to TASK_CAP bytes and ended by its own hash, so two long tasks with one beginning stay apart."""
    return filenames.cap(task_stem(task), limit=TASK_CAP)


def _output_name(key, check, label, *, legacy=False):
    tail = f"-{label}.txt" if label else ".txt"
    if not legacy:
        if not check or len(check.splitlines()) != 1 or check != check.strip() or "\0" in check:
            raise ValueError("expected a nonempty, single-line check name without surrounding whitespace")
        if label not in (None, "", "base", "tip"):
            raise ValueError("expected a base or tip label")
        original, check = check, check_name(check)
        paths = []
        # Standard tool and test paths spell the canonical check. Keep the
        # positions of nonstandard paths even in a multi-file pytest run. The
        # selections and folders of a pytest run are in the canonical check.
        if "/" in original:
            try:
                words = shlex.split(original)
            except ValueError:
                words = [original]
            scope = pytestargs.scope_of(original)
            if scope:
                words = scope.files
            paths = [(i, w) for i, w in enumerate(words) if "/" in w
                     and not re.fullmatch(r"(?:tests/test_\w+|tools/\w+)\.py", w)]
    slug = re.sub(r"[^A-Za-z0-9]+", "-", check).strip("-")
    if legacy:
        return filenames.cap(f"{key}-{slug}", tail, limit=filenames.LEGACY_CAP)
    stem = f"{key}-{slug or 'check'}"
    if paths:
        return filenames.cap(stem, tail, identity="\0".join((key, check, repr(paths), label or "")))
    if check.isascii() and (check.isalnum() or check in ("git diff --check", "make hygiene") or check in {kind for kind, _, _ in SUMMARY_PATTERNS}):
        return filenames.cap(stem, tail)
    return filenames.cap(stem, tail, identity="\0".join((key, check, label or "")))


def output_name(task, check, label=None):
    """`<task key>-<check>[-<label>].txt`, capped (filenames.cap: a pytest check names every test file it ran)."""
    return _output_name(task_key(task), check, label)


def cut_stem_record(path, stem):
    """True when PATH is a record of the task STEM named before task_key (m7-toolfix20afix1), its name cut inside the stem: the
    check and label its header holds give exactly this name for STEM."""
    if not re.search(r"-[0-9a-f]{12}(?:-[^/]*)?\.txt$", path.name):
        return False
    fields, _body = read_header(path.read_text(errors="replace"))
    return bool(fields.get("check")) and path.name == _output_name(stem, fields["check"], fields.get("label"), legacy=True)


def farm_command(text):
    """True when TEXT runs the farm test (`make pc-test-farm`, `make pc-san-test-farm`): its check is `farm`, in a brief's
    `Checks:` line and in a recorded run alike (m7-retrotool2fix r1, retrotool2 review P2 #2)."""
    return "pc-test-farm" in text or "pc-san-test-farm" in text


# m7-retrotool4 r1 (retro 2026-11-25 #3, retrotool2 review P2 #2): one name per check, however a `--check` value, a record
# header, a brief or a command spells it, so a required check is never MISSING (or printed twice) by spelling alone. The
# farm's spellings are all `farm` (the quick farm run is its own check); the record headers lanes wrote by hand
# (m7-stgfamsw1 r1: `pc-check`, `hygiene`, `diff-check`, `mergetests-range` beside `make pc-check`, ...) name the make
# target or the git command.
CHECK_ALIASES = {
    "farm": "farm", "pc-test-farm": "farm", "pc-san-test-farm": "farm", "farm test": "farm", "farm-test": "farm",
    "farmtest": "farm", "pc-functest farm": "farm", "pc-functest-farm": "farm", "functest_farm": "farm",
    "functest-farm": "farm", "pc-san-farm": "farm", "san-farm": "farm",
    "pc-test-quick-farm": "make pc-test-quick-farm", "quick-farm": "make pc-test-quick-farm",
    "farm-quick": "make pc-test-quick-farm",
    "pc-test-mjs": "make pc-test", "pc-test-quick-mjs": "make pc-test-quick",
    "pc-san-test-mjs": "make pc-san-test", "pc-test": "make pc-test",
    "pc-test-quick": "make pc-test-quick", "pc-san-test": "make pc-san-test",
    "check": "make check", "make-check": "make check", "pc-check": "make pc-check", "make-pc-check": "make pc-check",
    "hygiene": "make hygiene", "make-hygiene": "make hygiene", "diff-check": "git diff --check",
    "git-diff-check": "git diff --check", "diff --check": "git diff --check", "mergetests": "make mergetests-range",
    "mergetests-range": "make mergetests-range", "make-mergetests-range": "make mergetests-range",
}


def check_name(name):
    """The one name of the check NAME spells (`--check pc-san-test-farm`, a header's `check: pc-check`, `make pc-test-farm`):
    `farm`, `make pc-check`, ...; any other name as it is (whitespace folded). None stays None."""
    if not name:
        return name
    n = " ".join(str(name).split())
    low = n.lower()
    bare = low[5:] if low.startswith("make ") else low
    if low in CHECK_ALIASES or bare in CHECK_ALIASES:
        return CHECK_ALIASES.get(low) or CHECK_ALIASES[bare]
    if re.fullmatch(r"(?:\S+/)?tests/test_\w+\.py", n):          # `--check tests/test_x.py` is the brief's `pytest test_x`
        return "pytest " + n.rsplit("/", 1)[1][:-3]
    if pytestargs.canonical(str(name)):
        return pytestargs.canonical(str(name))
    if low.startswith(("make ", "git ", "nice ", "servbot ")) or "/" in low:
        try:
            return kind_of_command(n) or n
        except ValueError:
            return n
    return n


FARM_GROUPS_RE = re.compile(r"\bin group\(s\) ([\w,-]+)|\bgroups? ([a-z0-9-]{6,}(?:,[a-z0-9-]{6,})*)\b")
FARM_REV_RE = re.compile(r"\brev ([0-9a-f]{7,40})(\+dirty)?")


def farm_identity(line):
    """(rev, groups, dirty) a farm line names (`pc-functest FARM: PASS (...; J job(s) in group(s) G1,G2, ..., rev SHA12)`);
    (None, (), False) for a line without them. The same identity is read from a retained output and from a report's `Tested:`
    line, so one farm run is one row however it was recorded."""
    m = FARM_REV_RE.search(line or "")
    g = FARM_GROUPS_RE.search(line or "")
    groups = tuple(x for x in (g.group(1) or g.group(2)).split(",") if x) if g else ()
    return (m.group(1) if m else None), groups, bool(m and m.group(2))


# m7-retrotool4 r1 (retro 2026-11-25 #3, m7-parpytest1 review P2 #2): a run that asked for a memory cap and could not get one
# failed closed, whatever its exit status: mergetests' SETUP FAILED line, or (before m7-parpytest1fix) a worker line that
# names no cap and no explicit `MERGETESTS_MEMMAX=0` opt-out.
MEMCAP_FAILED_RE = re.compile(r"^mergetests: (?:SETUP FAILED: (no memory cap[^\n]*)|\d+ xdist workers \([^)]*\), "
                              r"(?!memory cap \d)(?!no memory cap \(MERGETESTS_MEMMAX=0\))(?!no memory cap$)([^\n]*))$", re.M)


MJS_FINISHED = ("done", "failed")
MJS_PASSING = "done"     # m7-checksumjob1fix1: only `done` with exit 0 passes; `failed` is the scheduler's failure verdict


def record_red(fields):
    """The red steps a record names for its gate job (`# gate red steps:`), when the record is one a ruling can count: a
    gate section that itself passed (exit 0) in a job MJS marked failed, every named step one of gateresult.ACCEPTED_RED, none
    twice. Else [] (a field naming any other step, or on a record of a red step, counts for nothing)."""
    red = [x.strip() for x in (fields.get("gate red steps") or "").split(",") if x.strip()]
    if (not red or len(set(red)) != len(red) or any(x not in gateresult.ACCEPTED_RED for x in red) or fields.get("exit") != "0"
            or not fields.get("gate section") or fields.get("mjs state") != "failed" or not fields.get("mjs job")):
        return []
    return red


def failed_closed(fields, body):
    """Why the run failed closed (its record's `failed closed` field, a memory cap the output says was not set, an MJS job
    record with no finished result, or an MJS job the scheduler marked `failed`, whatever its exit code); None."""
    if fields.get("failed closed"):
        return fields["failed closed"]
    if fields.get("mjs job"):
        state = fields.get("mjs state") or UNRECORDED
        if state not in MJS_FINISHED or not re.fullmatch(r"-?\d+", fields.get("exit") or ""):
            return f"MJS job {fields['mjs job']} is {state} with no exit code, not a finished result"
        if state != MJS_PASSING:
            # m7-checksumjob1 r1 review P2 #1: MJS marks a job failed when it cannot collect its results or the exit file is
            # missing, so a zero exit with state `failed` is no pass (probe 261204-222336-73e011)
            why = (f"MJS job {fields['mjs job']} is {state} (recorded exit {fields['exit']}): the scheduler's verdict is a "
                   "failure, whatever the exit code")
            red = record_red(fields)
            if red:
                # m7-gatesteps20a: still failed closed here (this tool reads no report); reportlint lifts it for the tip's own
                # gate when the report quotes the ruling for each red step
                why += (f"; this step passed in a gate red only by {', '.join(red)}: it counts once the report quotes the "
                        f"ruling for each red step as `{gateresult.RULING_FORM}`")
            elif fields.get("gate red refused"):
                why += f"; its passed steps do not count: {fields['gate red refused']}"
            return why
    m = MEMCAP_FAILED_RE.search(body)
    if m:
        return f"memory cap not established ({(m.group(1) or m.group(2) or '').strip()[:160]})"
    return None


def command_input(words):
    """The check COMMAND runs when --check is omitted, with the paths and selections as typed, so that distinct runs never share
    a record: a pytest command keeps every word of it, another tool outside tools/ its path."""
    inner, _env, _gaps = pytestargs.unwrap(words)
    if not inner:
        return None
    if pytestargs.is_pytest(inner[0]):
        return shlex.join(words)
    if "/" in inner[0] and not re.fullmatch(r"tools/\w+\.py", inner[0]):
        return inner[0]
    return kind_of_command(words)


def kind_of_command(cmd):
    """The check a command line runs, by the same name the brief and the retained output use: `make check`, `git diff --check`,
    `formlint`, `namepreflight --evidence`, `pytest test_a test_b`, ...; None for an empty command."""
    typed = shlex.split(cmd) if isinstance(cmd, str) else list(cmd)
    words, _env, gaps = pytestargs.unwrap(typed)
    if not words:
        return None
    if gaps:
        return shlex.join(typed)              # a pytest run behind a wrapper the reader does not know: no known check
    if words[0] == "make" and len(words) > 1:
        return "farm" if farm_command(words[1]) else f"make {words[1]}"
    if Path(words[0]).name == "servbot" and "farmtest" in words:
        return "farm"                    # `servbot job launch --kind command --type farmtest ...` runs pc-check,pc-test-farm
    if words[0] == "git" and len(words) > 1:
        return "git diff --check" if words[1] == "diff" and "--check" in words else f"git {words[1]}"
    if pytestargs.is_pytest(words[0]):
        return pytestargs.scope_of(typed).name()
    stem = Path(words[0]).stem
    if stem == "namepreflight":
        for flag in ("--evidence", "--skipped"):
            if flag in words:
                return f"namepreflight {flag}"
    if stem == "pc_check":
        return "make pc-check"
    if stem in ("functest_farm",):
        return "make pc-test-quick" if "--quick" in words else "make pc-test"
    if stem == "mergetests":
        return "make mergetests-range"           # the target runs tools/orch/mergetests.py: one check
    return stem


def brief_required(brief_text):
    """[(kind, as the brief writes it)] for the brief's `Checks:` and `Also:` lines: each backticked command, and each bare lint
    name outside backticks; reportlint is always required (the report's last check)."""
    out = []
    def required_kind(k, cmd, line):
        # Preserve old records, but require local equivalents for old farm briefs.
        # A refusal probe is separate from a passing suite, scoped to its Checks line.
        if farm_gate.enabled() or k not in ("farm", "make pc-test-quick-farm"):
            return k
        if re.search(r"without MML_FARM", line):
            return "farm retirement refusal"
        return "make pc-san-test" if "san" in cmd else "make pc-test-quick" if "quick" in cmd else "make pc-test"

    for line in (brief_text or "").splitlines():
        if not re.match(r"\W*(Checks|Also):", line):
            continue
        for cmd in re.findall(r"`([^`]+)`", line):
            if re.match(r"\s*Tested:", cmd):
                k = "farm"                     # the brief's `Tested: <sha> (group <id>, PASS ...)` form: the farm's own line
            elif re.fullmatch(r"\s*tests/\S+\.py\s*", cmd):
                k = kind_of_command(f"pytest {cmd}")
            elif farm_command(cmd):
                k = "farm"
            else:
                try:
                    k = kind_of_command(cmd)
                except ValueError:
                    continue
            if k and not re.fullmatch(r"[A-Z_]+|\.\.\.", k):
                out.append((required_kind(check_name(k), cmd, line), cmd))
        bare = re.sub(r"`[^`]*`", " ", line)
        # a farm run the brief names outside backticks (`one make pc-test-farm on the final tip`, `a farm test`), never a
        # negated one (`No farm test unless ...`): the same `farm` check (m7-retrotool4 r1)
        m = re.search(r"(?<![\w-])(?:make )?pc-(?:san-)?test-farm\b", bare) or re.search(
                r"(?<!no )\b(?:one|a|the)\s+(?:final[- ]tip\s+)?farm\s+(?:test|run|check)\b", bare, re.I)
        if m:
            if not re.search(r"\bno\s+(?:\w+\s+)?farm\b", bare, re.I):
                out.append((required_kind("farm", m.group(0), line), "farm"))
        for name in KNOWN_LINTS:
            if re.search(rf"(?<![\w/.-]){name}(?![\w-])", bare):
                out.append((name, name))
    if not any(k == "reportlint" for k, _ in out):
        out.append(("reportlint", "tools/reportlint.py REPORT --brief BRIEF"))
    seen, uniq = set(), []
    for k, c in out:
        if k not in seen:
            seen.add(k)
            uniq.append((k, c))
    return uniq


def read_header(text):
    """({field: value}, body) of a recorded output; ({}, text) for a file without the record header."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != HEADER:
        return {}, text
    fields = {}
    for i, x in enumerate(lines[1:], 1):
        if x.strip() == HEADER_END:
            return fields, "\n".join(lines[i + 1:])
        m = FIELD_RE.match(x)
        if m:
            fields[m.group(1)] = m.group(2).strip()
    return fields, ""


def kind_matches(k, kind):
    """True when the summary line kind K is the check KIND (`pytest` stands for every `pytest FILE ...` check)."""
    return k == kind or k == "pytest" and kind.startswith("pytest")


def summary_lines(body, kind=None, spans=False):
    """[(kind, the tool's summary line, its count or None)] of BODY, every one of them in order; only KIND's when given. With
    SPANS, each backticked span of a line is read as a line too (a report that quotes the tool's line inside prose)."""
    out = []
    for x in body.splitlines():
        cands = [x.strip()] + ([y.strip() for y in re.findall(r"`([^`\n]+)`", x)] if spans else [])
        for s in cands:
            hit = next(((k, pat.search(s)) for k, pat, _g in SUMMARY_PATTERNS if (not kind or kind_matches(k, kind))
                        and pat.search(s)), None)
            if hit:
                m = hit[1]
                out.append((hit[0], s, next((int(v) for v in m.groups() if v is not None), None)))
                break
    return out


def lane_refs_of(text):
    """{branch: sha} named on the text's `lane refs:` lines (a record header's, or a line the output itself holds)."""
    out = {}
    for x in text.splitlines():
        m = re.search(r"lane refs?\s*:\s*(.*)$", x, re.I)
        if m:
            for b, s in LANE_PAIR_RE.findall(m.group(1)):
                out.setdefault(b, s)
    return out


def pytest_gap(kind, fields):
    """Why the record header FIELDS of a pytest check KIND is no evidence for it: a word the reader cannot place, a typed check
    that is not the header's, or a command that runs less than the check says (tools/pytestargs.py); None when there is no reason,
    or when KIND is no pytest check. A gate section's command is the whole gate's: its name is the marker's."""
    if not kind or not pytestargs.scope_of(kind):
        return None
    typed = fields.get("input") or kind
    try:
        words = [] if fields.get("gate section") else shlex.split(fields.get("command") or "")
    except ValueError as e:
        return f"its command cannot be split into words: {e}"
    why = pytestargs.mismatch(path_check(typed), words) or pytestargs.mismatch(kind, [])
    if not why and check_name(typed) != kind:
        why = f"the check typed as `{typed}` is `{check_name(typed)}`, not `{kind}`"
    return why


def path_check(text):
    """TEXT, with the one-file form `a/tests/test_x.py` written as the pytest run it stands for."""
    return f"pytest {text}" if re.fullmatch(r"(?:\S+/)?tests/test_\w+\.py", text or "") else text


def parse_output(path, text, tree=None, rng=None):
    """Every field one retained output gives, from the same run: {path, kind, label, command, exit, rev, range, lane_refs, line,
    count, recorded, runs, notes}. A field the file does not record is None (printed `unrecorded`)."""
    fields, body = read_header(text)
    name = Path(path).name
    kind = check_name(fields.get("check")) or None
    found = summary_lines(body, None)
    if kind:
        own = [f for f in found if kind_matches(f[0], kind)]
    else:
        own = found
        kinds = {f[0] for f in found}
        kind = found[-1][0] if len(kinds) == 1 else (sorted(kinds)[0] if kinds else None)
        own = [f for f in found if f[0] == kind]
    if kind == "namepreflight" and re.search(r"^## namepreflight \S+ \(lane [^)]*\) -- advisory evidence", body, re.M):
        kind = "namepreflight --evidence"
    if fields.get("command") and not fields.get("check"):
        kind = check_name(kind_of_command(fields["command"])) or kind
    notes = []
    distinct = list(dict.fromkeys(line for _k, line, _n in own))
    if len(distinct) > 1:
        notes.append(f"{len(distinct)} different summary lines in one file (two runs?): {' | '.join(distinct)}")
    line, count = (own[-1][1], own[-1][2]) if own else (None, None)
    # a recorded check with no summary line of its own (`make hygiene`, whose steps print theirs): its last output line, quoted as
    # such, never a count
    last = None
    if not own and fields:
        last = next((x.strip() for x in reversed(body.splitlines()) if x.strip()), None)
    rev = fields.get("rev") or None
    rev_from = "record" if rev else None
    nrange = None
    m = re.search(r"^## namepreflight (\S+?)\.\.(\S+?) \(lane", body, re.M)
    if m:
        nrange = (m.group(1), m.group(2))
    if not rev:
        for s in SHA_RE.findall(name):
            if resolve(tree, s) or not tree:
                rev, rev_from = s, "file name"
                break
    farm_rev, groups, farm_dirty = farm_identity(line) if kind in ("farm", "make pc-test-quick-farm", "make pc-test", "make pc-test-quick") else (None, (), False)
    if farm_rev:
        # the farm's identity is the revision it tested (its line's `rev`), not the worktree HEAD the run was started at
        if rev and not same(tree, rev, farm_rev):
            notes.append(f"the farm tested rev {farm_rev}, not the recorded HEAD {rev[:10]}")
        if not rev or not same(tree, rev, farm_rev):
            rev, rev_from = (resolve(tree, farm_rev) or farm_rev), "farm line"
        if farm_dirty:
            notes.append("the farm tested a dirty tree (+dirty): evidence for no commit")
    if not rev and nrange:
        rev, rev_from = nrange[1], "namepreflight heading"
    rec_range = fields.get("range") or None
    span = tuple(rec_range.split("..", 1)) if rec_range and ".." in rec_range else nrange
    label = (fields.get("label") or "").lower() or None
    label_from = "record" if label else None
    if not label:
        label = label_of(name, rev, rng, tree)
        label_from = None if not label else "revision" if rev and rng and (same(tree, rev, rng[0]) or same(tree, rev, rng[1])) \
            else "file name"
    if fields.get("gate result") == "WARN":
        notes.append("gate: WARN (1 warning)")
    exit_status = fields.get("exit")
    gap = pytest_gap(kind, fields) if fields else None
    scope = pytestargs.scope_of(fields.get("input") or "") if fields else None
    if scope and scope.stops and exit_status not in (None, "0"):
        notes.append("it stops at a failure (-x / --maxfail): red for every file it names, how far it got is unknown")
    refs = lane_refs_of("lane refs: " + fields["lane refs"]) if fields.get("lane refs") else lane_refs_of(body)
    return {
        "input": fields.get("input") or fields.get("check") or str(path),
        "path": str(path), "kind": kind, "label": label, "label_from": label_from, "command": fields.get("command") or None,
        "exit": int(exit_status) if exit_status and re.fullmatch(r"-?\d+", exit_status) else None,
        "rev": rev, "rev_from": rev_from, "range": span, "lane_refs": refs or None, "line": line, "count": count,
        "gate_result": fields.get("gate result"),
        "recorded": bool(fields), "dirty": fields.get("dirty"), "notes": notes, "empty": not body.strip(), "last": last,
        "groups": groups, "farm_dirty": farm_dirty, "failed_closed": failed_closed(fields, body) or gap, "pytest_gap": gap,
        "mjs_job": fields.get("mjs job") or None, "mjs_state": fields.get("mjs state") or None,
        "gate_red": record_red(fields),
        # what else fails this record closed once a ruling counts its job's red steps (reportlint Runs.gate_rulings)
        "closed_else": (failed_closed({**fields, "mjs state": MJS_PASSING}, body) or gap) if record_red(fields) else None,
    }


def mjs_foreign(tree, o, head):
    """Why the MJS job record O is not evidence for HEAD: it names no revision, or one HEAD does not contain (HEAD itself or an
    ancestor); None when it is, or O is no MJS job record. The caller marks such a record failed closed (no pass)."""
    if not o.get("mjs_job") or not tree or not head:
        return None
    if not o.get("rev"):
        return f"MJS job {o['mjs_job']} records no revision"
    if not is_ancestor(tree, o["rev"], head):
        return f"MJS job {o['mjs_job']} ran at {o['rev'][:10]}, which the tip {head[:10]} does not contain"
    return None


def is_ancestor(tree, older, newer):
    return gitrec.known_ancestor(tree, older, newer, "checksummary")


def passed(o):
    """True when the run passed on its own exit status (0, and not failed closed), False when it did not, None when the
    output records no exit status (an older plain output: unchecked, never a pass)."""
    if o.get("failed_closed"):
        return False
    return None if o.get("exit") is None else o["exit"] == 0


def same(tree, a, b):
    if not a or not b:
        return False
    ra, rb = resolve(tree, a), resolve(tree, b)
    if ra and rb:
        return ra == rb
    a, b = a.lower(), b.lower()
    return len(min(a, b, key=len)) >= 7 and (a.startswith(b) or b.startswith(a))


def label_of(name, rev, rng, tree):
    """`base` or `tip` for an output: the revision it checked against the review range's ends, else the one run word its file name
    holds (`-base`, `-tip`; `head` is the tip only when the name holds no sha); None when neither decides."""
    if rev and rng:
        if same(tree, rev, rng[0]):
            return "base"
        if same(tree, rev, rng[1]):
            return "tip"
    words = {w.lower() for w in re.findall(r"(?<![a-z])(tip|head|base)(?![a-z])", name, re.I)}
    if "head" in words and SHA_RE.search(name):
        words.discard("head")
    runs = {"tip" if w in ("tip", "head") else "base" for w in words}
    return runs.pop() if len(runs) == 1 else None


def record_prefixes(task):
    """Current and historical record prefixes, including the separator."""
    stem = task_stem(task)
    return tuple(key + "-" for key in (task_key(task), filenames.cap(stem, limit=160), stem))


def retained_files(tree, task, report_text=None):
    """The task's retained outputs: `.team/<task>-*.txt|log|out` in the tree (not its brief, report or review; a long task by its
    task_key, and by the two names its records had before it) and every `.team/` file the report names."""
    stem, key = task_stem(task), task_key(task)
    prefixes = record_prefixes(task)
    team = Path(tree) / ".team"
    out = []
    if team.is_dir():
        for p in sorted(team.iterdir()):
            if p.suffix in (".txt", ".log", ".out") and p.is_file() and (
                    p.name.startswith(prefixes) or key != stem and cut_stem_record(p, stem)):
                out.append(p)
    return with_report_files(tree, out, report_text)


def with_report_files(tree, files, report_text):
    out = list(files)
    for m in re.finditer(r"(?<![\w/.-])((?:~|/)?[\w./~-]*\.team/[\w./-]+\.(?:txt|log|out))", report_text or ""):
        p = m.group(1).rstrip(".")
        q = pathroot.expand(p) if p.startswith(("/", "~")) else Path(tree) / p
        if q.is_file() and q.resolve() not in {x.resolve() for x in out}:
            out.append(q)
    return out


def rel(tree, p):
    try:
        return str(Path(p).resolve().relative_to(Path(tree).resolve()))
    except ValueError:
        return str(p)


def canonical(o, tree):
    """One canonical result line for the parsed output O."""
    show = lambda v: v if v is not None else UNRECORDED
    result = f"`{o['line']}`" if o["line"] else "no output" if o.get("empty") else \
        f"no summary line; its last line `{o['last'][:160]}`" if o.get("last") else "no summary line in the output"
    lab = {"base": " at BASE", "tip": " at tip"}.get(o["label"], "")
    if lab and o.get("label_from") == "file name":
        lab += " (by its file name)"
    span = f"{o['range'][0][:10]}..{o['range'][1][:10]}" if o["range"] else UNRECORDED
    at = f"{o['rev'][:10]}" + (f" ({o['rev_from']})" if o["rev_from"] not in (None, "record") else "") if o["rev"] else UNRECORDED
    refs = ", ".join(f"{b} {s[:10]}" for b, s in sorted(o["lane_refs"].items())) if o["lane_refs"] else UNRECORDED
    cmd = f"`{o['command']}`" if o["command"] else f"command {UNRECORDED}"
    extra = "".join(f"; NOTE: {n}" for n in o["notes"])
    if o.get("dirty") not in (None, "0"):
        extra += f"; NOTE: {o['dirty']} uncommitted file(s) when it ran" if o["dirty"] != "unknown" else ""
    if o.get("failed_closed"):
        extra += f"; NOTE: FAILED CLOSED: {o['failed_closed']}"
    elif o.get("exit") not in (None, 0):
        extra += "; NOTE: FAILED (non-zero exit status)"
    job = f"; MJS job {o['mjs_job']} {o.get('mjs_state') or UNRECORDED}" if o.get("mjs_job") else ""
    return (f"- {o['kind'] or 'unknown'}: {result}{lab} (exit {show(o['exit'])}{job}; {cmd}; range {span} at {at}; "
            f"lane refs: {refs}; output `{rel(tree, o['path'])}`{extra})")


def lane_refs_now(tree):
    """`branch sha10, ...` for master and every branch a worktree of the repo has checked out (the open lanes), read now; `unknown`
    when git cannot list them: a part of the list would read as all of it."""
    wt = git(tree, "worktree", "list", "--porcelain")
    if wt is None:
        return "unknown"
    names = [integration_branch()] + [b for b in re.findall(r"^branch refs/heads/(\S+)$", wt, re.M) if b != integration_branch()]
    out = []
    for b in dict.fromkeys(names):
        sha = git(tree, "rev-parse", "--verify", "--quiet", f"refs/heads/{b}")
        if sha:
            out.append(f"{b} {sha[:10]}")
    return ", ".join(out)


def command_range(tree, words, rev):
    """(BASE, TIP) a command line runs on: `--range A [B]`, `--range=A`, or a positional `A..B`; TIP defaults to REV."""
    for i, w in enumerate(words):
        if w == "--range" and i + 1 < len(words):
            nxt = words[i + 2] if i + 2 < len(words) and not words[i + 2].startswith("-") else None
            return words[i + 1], nxt or rev
        if w.startswith("--range="):
            return w.split("=", 1)[1], rev
    for w in words:
        if re.fullmatch(r"[\w./^~-]+\.\.[\w./^~-]+", w) and not w.startswith("."):
            a, b = w.split("..", 1)
            return a, b
    if words[:2] == ["git", "diff"]:                  # `git diff --check A [B]`: A..B, B defaulting to the worktree's REV
        revs = [w for w in words[2:] if not w.startswith("-")]
        if revs:
            return revs[0], revs[1] if len(revs) > 1 else rev
    return None


def cmd_run(a):
    tree = Path(a.tree).resolve()
    words = a.command[1:] if a.command and a.command[0] == "--" else a.command
    if not words:
        print("checksummary: run: no command after --", file=sys.stderr)
        return 2
    supplied = a.check if a.check is not None else command_input(words)
    try:
        out = record_path(tree, a.task, supplied, a.label)
    except ValueError as e:
        print(f"checksummary: run: {e}; command not started", file=sys.stderr)
        return 2
    check = check_name(supplied)
    why = pytestargs.mismatch(path_check(supplied), words)
    brings = [n for n in pytestargs.ENV_OPTIONS if os.environ.get(n)]
    if not why and brings and (pytestargs.scope_of(path_check(supplied)) or pytestargs.runs_of(words)):
        why = f"{' and '.join(brings)} in the environment can bring any pytest option"
    if why:
        print(f"checksummary: run: GAP: {why}; command not started", file=sys.stderr)
        return 2
    head = git(tree, "rev-parse", "HEAD")
    rev = head
    if "--head" in words and words.index("--head") + 1 < len(words):
        rev = resolve(tree, words[words.index("--head") + 1]) or words[words.index("--head") + 1]
    span = command_range(tree, words, rev)
    if span:
        span = tuple(resolve(tree, x) or x for x in span)
    refs = lane_refs_now(tree)
    changes = git(tree, "status", "--porcelain")
    dirty = "unknown" if changes is None else len([x for x in changes.splitlines() if x.strip()])
    t0 = time.time()
    cap_lines, closed = [], None
    prefix, xenv = [], {}
    if a.mem_max is not None:
        # m7-retrotool4 r1 (retro 2026-11-25 #3): a run asked to be capped runs capped or not at all (fail closed), by
        # mergetests' own mechanism (a systemd user scope, else this cgroup's memory.max (an MJS job's -m; m7-mjsgap1), else prlimit --as)
        prefix, xenv, why = mem_cap(a.mem_max)
        if prefix is None:
            closed = f"no memory cap of {a.mem_max} could be set ({why}); the command was not started"
        cap_lines = [f"# memory cap: {why if prefix is not None else 'none (failed closed)'}"]
    if closed:
        output, status = f"checksummary: FAILED CLOSED: {closed}\n", 2
    else:
        try:
            r = subprocess.run([*prefix, *words], cwd=tree, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               stdin=subprocess.DEVNULL, env={**os.environ, **xenv} if xenv else None)
            output, status = r.stdout.decode("utf-8", errors="replace"), r.returncode
        except OSError as e:
            output, status = f"checksummary: cannot run {words[0]}: {e}\n", 127
    secs = time.time() - t0
    unread = "`git status` failed: whether the tree had uncommitted files is unknown" if changes is None else None
    out.parent.mkdir(exist_ok=True)
    head_lines = [HEADER, f"# check: {check}", f"# input: {a.check if a.check is not None else supplied}", f"# task: {a.task}", f"# label: {a.label or ''}", f"# command: {shlex.join(words)}", f"# cwd: {tree}",
                  f"# head: {head or ''}", f"# rev: {rev or ''}", f"# range: {'..'.join(span) if span else ''}",
                  f"# lane refs: {refs}", f"# dirty: {dirty}", f"# exit: {status}", f"# seconds: {secs:.1f}", *cap_lines,
                  *([f"# failed closed: {closed or unread}"] if closed or unread else []), HEADER_END]
    tmp = out.with_suffix(".tmp")
    tmp.write_text("\n".join(head_lines) + "\n" + output)
    os.replace(tmp, out)
    o = parse_output(out, out.read_text(errors="replace"), tree, span)
    print(canonical(o, tree))
    return status if status or not o["failed_closed"] else 1     # a run that failed closed is no pass, exit 0 or not


JOB_REV_RE = re.compile(r"^(?:mjs-entry|code-entry): .*?\brev=([0-9a-f]{40})\b", re.M)


def mjs_client():
    return shlex.split(os.environ.get("CHECKSUMMARY_MJS") or "mjs")


def mjs_out(*args):
    """The `mjs` client's stdout for ARGS, or None when it cannot run or exits non-zero."""
    try:
        r = subprocess.run([*mjs_client(), *args], capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=120)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return r.stdout if r.returncode == 0 else None


def mjs_job(job_id):
    """The job's MJS record (a dict: id, state, exit, argv, cmd, cwd, started, ended, ...) from `mjs status ID --json`, else
    from `mjs ls -a --json`; None when neither names it."""
    import json
    for args in (("status", job_id, "--json"), ("ls", "-a", "--json")):
        out = mjs_out(*args)
        try:
            data = json.loads(out) if out else None
        except ValueError:
            data = None
        if isinstance(data, dict) and data.get("id") == job_id:
            return data
        jobs = data.get("jobs") if isinstance(data, dict) else data
        if isinstance(jobs, list):
            hit = next((j for j in jobs if isinstance(j, dict) and j.get("id") == job_id), None)
            if hit:
                return hit
    return None


def job_revisions(job, log):
    """[sha] the job itself names as the revision it ran: `/opt/mml/entry.sh SHA ...`'s argument and the log's
    `mjs-entry: rev=` / `code-entry: rev=` lines, in order, each once."""
    out = []
    argv = job.get("argv") if isinstance(job.get("argv"), list) else None
    if argv is None and isinstance(job.get("cmd"), str):
        try:
            argv = shlex.split(job["cmd"])
        except ValueError:
            argv = []
    if argv and len(argv) > 1 and Path(str(argv[0])).name == "entry.sh" and re.fullmatch(r"[0-9a-f]{40}", str(argv[1])):
        out.append(str(argv[1]))
    out += JOB_REV_RE.findall(log or "")
    return list(dict.fromkeys(out))


GATE_MARK_RE = re.compile(r"^gate: >>> (.+?)\s*$")
GATE_TOTAL_RE = re.compile(r"^gate: \d+/\d+ passed\b")


def gate_section(log, check):
    """(lines, exit, name) of CHECK's section of a multi-check gate log (`gate: >>> NAME` ... `gate: NAME: PASS|WARN|FAIL (exit N)`);
    None when the log has no `gate: >>> ` marker (record it whole); a str saying why when it has markers but no single section of
    CHECK with a result line. A section runs to the next marker or the `gate: N/M passed` line."""
    lines = log.splitlines()
    marks = [(i, m.group(1)) for i, x in enumerate(lines) for m in [GATE_MARK_RE.match(x)] if m]
    if not marks:
        return None
    names = [n for _i, n in marks]
    exact = [k for k, n in enumerate(names) if n == check]
    hits = exact or [k for k, n in enumerate(names) if check_name(n) == check_name(check)]
    if not hits:
        return f"the gate log has no `gate: >>> {check}` section (its sections: {', '.join(names)})"
    if len(hits) > 1:
        return f"the gate log has {len(hits)} sections named {check!r}: give the marker's exact name (its sections: {', '.join(names)})"
    k = hits[0]
    start, name = marks[k]
    end = marks[k + 1][0] if k + 1 < len(marks) else next((j for j in range(start + 1, len(lines)) if GATE_TOTAL_RE.match(lines[j])),
                                                         len(lines))
    body = lines[start:end]
    result = [m for x in body if (m := gateresult.STEP.fullmatch(x)) and m[1] == name]
    if len(result) > 1 or gateresult.warning_count(log) is None:
        return f"invalid gate results or warning count for {name}"
    if not result:
        return f"the gate log's `{name}` section has no `gate: {name}: PASS|FAIL` line (the job ended inside it?)"
    word, code = result[0][2], result[0][3]
    return body, (0 if word in ("PASS", "WARN") else int(code or 1) or 1), name


GATE_ENTRIES = ("/opt/mml/entry.sh", "./game/entry.sh")
GATE_TIP_HEADER_RE = re.compile(r"gate: plan ([0-9a-f]{12}) task ([A-Za-z0-9][A-Za-z0-9._-]*) kind (tip|final) rev ([0-9a-f]{40}) "
                                r"half single")
GATE_LINE_RE = re.compile(r"^gate: (?:plan |>>> |\d+/\d+ passed)|" + gateresult.STEP.pattern)


# m7-stepnames20a / m7-neonsmall20e: gate.py names an `--also` step by its whole command, and briefs ask for
# `--also 'make mergetests-range BASE=SHA'` (about 40 of 705 real tip and final gates of 2026-12-17..24),
# `--also tools/pc/pc_check.py` (which gate.pair prefixes with `.venv/bin/python`), or a status-preserving `nice`
# wrapper (`--also 'nice -n 7 make check'`), its output cut at most (the job's pipefail keeps the status). A step of
# this form whose command is gate.pair(name)'s expansion is an extra run, not a disguised check.
ALSO_RUN_RE = re.compile(
    r"(?:MERGETESTS_CAP=\d+ )?"
    r"(?:nice (?:(?:-n -?\d+|-(?:n|-adjustment=)?-?\d+) )?)?"
    r"(?:make (?:check|pc-check|hygiene|mergetests-range BASE=([\w./-]+))"
    r"|(?:(?:\.venv/bin/python|python3) )?(?:\./)?tools/pc/pc_check\.py"
    r"|(?:(?:\.venv/bin/python|python3) )?(?:\./)?tools/orch/mergetests\.py --base ([\w./-]+))"
    r"(?: 2>&1)?(?: \| (?:tail|cut) [\w -]+)*"
)


def also_run(name, cmd, kind, names, pair=None):
    """True when step NAME running CMD is gate.py's `--also` run of check KIND: the command is gate.pair(NAME)'s own
    command (after the export line gate.py puts before it for a side-merge range) in ALSO_RUN_RE's form, and the job's
    step NAMES hold gate.py's own step of KIND, or (gate.py leaves its mergetests step out of a range without config/
    or tests/) it names its BASE by sha."""
    m = ALSO_RUN_RE.fullmatch(name)
    if not m:
        return False
    if pair is None:
        sys.path.insert(0, str(Path(__file__).resolve().parent / "mjs"))
        import gate  # noqa: PLC0415
        pair = gate.pair
    if re.sub(r"\Aexport MML_RANGE_INTEGRATION=[0-9a-f]{40}\n", "", cmd) != pair(name)[1]:
        return False
    return kind in names or bool(re.fullmatch(r"[0-9a-f]{7,40}", m[1] or m[2] or ""))


def gate_red_steps(job, log, rev, header=None):
    """m7-gatesteps20a: (red steps, None) when finished MJS JOB with LOG is a one-job tip or final gate that tools/mjs/gate.py
    started for exactly REV and that is red only by steps of gateresult.ACCEPTED_RED; else (None, why). All of this holds then:
    - the job's own command is `ENTRY REV bash -c BODY` with BODY gate.py's script() of the checks BODY itself lists (a step
      named make check, make pc-check, make hygiene or make mergetests-range runs gate.py's command of that name), under
      the plan line of that very plan (kind tip or final, rev REV, half `single`; the plan id rebuilt with gateplan.plan_id
      from the command, not read from the log); HEADER (the plan file's line), when given, is that same line;
    - MJS ended the job `failed` with exit 1 (the script's own status when a step failed; a timeout, a kill or a lost job is
      another state or status), and every revision the job or its log names is REV;
    - the log holds that one plan line, then for each check of the command, in the command's order, one `gate: >>> NAME` line
      followed by one result line of NAME, then one `gate: N/M passed` line and no gate line after it; M is the number of
      checks in the command and N the number of result lines that are not FAIL (the counts come from the command and the
      lines, never from the total they are compared with);
    - at least one step is FAIL and every FAIL step is one of ACCEPTED_RED.
    A split gate (home/code/suite halves) is not judged here: one job cannot prove the plan id of several."""
    sys.path.insert(0, str(Path(__file__).resolve().parent / "mjs"))
    import gate  # noqa: PLC0415
    import gateplan  # noqa: PLC0415
    jid = job.get("id")
    argv = job.get("argv")
    if not isinstance(argv, list) or len(argv) != 5 or not all(isinstance(a, str) for a in argv) \
            or argv[0] not in GATE_ENTRIES or argv[2:4] != ["bash", "-c"]:
        return None, f"MJS job {jid} was not started by gate.py as a one-job gate (its command is not `ENTRY REV bash -c SCRIPT`)"
    if not rev or argv[1] != rev:
        return None, f"MJS job {jid}'s command runs {argv[1][:10]}, not {str(rev)[:10]}"
    lines = argv[4].removeprefix("set -o pipefail\n").split("\n")
    try:
        first = shlex.split(lines[0])
    except ValueError:
        first = []
    m = GATE_TIP_HEADER_RE.fullmatch(first[1]) if len(first) == 2 and first[0] == "echo" else None
    if not m:
        return None, (f"MJS job {jid}'s command does not start with the plan line of a one-job tip or final gate "
                      "(`gate: plan ID task T kind tip|final rev SHA half single`)")
    head = m[0]
    if m[4] != rev:
        return None, f"MJS job {jid}'s plan line names rev {m[4][:10]}, not {rev[:10]}"
    if header is not None and header != head:
        return None, f"MJS job {jid}'s command carries the plan line `{head}`, not the plan's `{header}`"
    if lines[0] != f"echo {shlex.quote(head)}" or len(lines) < 5:
        return None, f"MJS job {jid}'s command is not gate.py's script"
    try:
        words = shlex.split("\n".join(lines[3:-1]))
    except ValueError:
        words = []
    if not words or len(words) % 3 or any(w != "run" for w in words[0::3]):
        return None, f"MJS job {jid}'s command is not gate.py's script (its check lines are not `run NAME COMMAND`)"
    checks = list(zip(words[1::3], words[2::3]))
    names = [n for n, _c in checks]
    if len(set(names)) != len(names):
        return None, f"MJS job {jid}'s command names a check twice"
    # the steps whose pass a red gate is cited for run gate.py's own command, word for word (as gate.home_commit_gate asks of
    # `make check`): a hand-made job whose `make check` step runs something else proves nothing; no step moves the tree
    own = {"make check": re.escape(gate.MAKE_CHECK), "make pc-check": re.escape("make pc-check 2>&1 | tail -n 30"),
           "make hygiene": re.escape("make hygiene 2>&1 | tail -n 30"),
           "make mergetests-range": r"MERGETESTS_CAP=\d+ make mergetests-range BASE=[0-9a-f]{40} " +
                                    "(?:" + re.escape(gate.MERGETESTS_KEEP) + "|" + re.escape(gate.OLD_MERGETESTS_KEEP) + ")"}
    # m7-stepnames20a: a step is held to that command under every name check_name folds into one of the four (`check`,
    # `make-check`, `Make Check`, `tools/pc_check.py`, ...: CHECK_ALIASES and the command forms), which are the names a record
    # and the summary credit; check_name answers each key with the key itself. Two steps meaning one of them: refused as a
    # check named twice. An honest `--also` run of one (also_run) is neither. (Other names are not folded here: an `--also` step's name is its whole command, and two lint runs of
    # one tool would fold to one name in a real gate.)
    try:
        held = [(n, check_name(n), c) for n, c in checks]
    except ValueError as e:
        return None, f"MJS job {jid}'s step names cannot be read ({e})"
    held = [(n, k, c) for n, k, c in held if k in own and (n == k or not also_run(n, c, k, names, gate.pair))]
    if len({k for _n, k, _c in held}) != len(held):
        return None, (f"MJS job {jid}'s command names a check twice (its steps "
                      f"{', '.join(repr(n) for n, _k, _c in held)} mean {', '.join(sorted({k for _n, k, _c in held}))})")
    other = [n for n, k, c in held if not re.fullmatch(own[k], c)]
    if other or any(gate.MOVES_RE.search(n + "\n" + c) for n, c in checks):
        return None, (f"MJS job {jid}'s command is not gate.py's: " + (f"its step(s) {', '.join(other)} do not run gate.py's "
                      "command of that name" if other else "a step moves the tree (git checkout/switch/reset/worktree)"))
    body = "\n".join(lines[1:])
    form = next((legacy for legacy in (False, True) if body == gate.script(checks, legacy=legacy)), None)
    if form is None:
        return None, f"MJS job {jid}'s command is not gate.py's script of its own checks"
    if m[1] != gateplan.plan_id(m[2], m[3], rev, [("single", body)]):
        return None, f"MJS job {jid}'s plan id {m[1]} is not the id of its own command"
    state, status = job.get("state"), job.get("exit")
    if state != "failed" or job.get("active") or status != 1 or isinstance(status, bool):
        return None, (f"MJS job {jid} ended {state} exit {status}, not `failed` exit 1 (a gate that ran to its end with a red "
                      "step)")
    named = job_revisions(job, log or "")
    if any(n != rev for n in named):
        return None, f"MJS job {jid} names the revision(s) {', '.join(n[:10] for n in named)}, not only {rev[:10]}"
    gl = [x for x in (log or "").splitlines() if GATE_LINE_RE.match(x)]
    if not gl or gl[0] != head or sum(x.startswith("gate: plan ") for x in gl) != 1:
        return None, f"MJS job {jid}'s log does not hold exactly the one plan line of its command, first"
    results, k = [], 1
    for name in names:
        if k >= len(gl) or gl[k] != f"gate: >>> {name}":
            got = gl[k] if k < len(gl) else "the end of the log"
            return None, f"MJS job {jid}'s log has {got!r} where the command's step `{name}` starts (cut, or another order)"
        r = gateresult.STEP.fullmatch(gl[k + 1]) if k + 1 < len(gl) else None
        if not r or r[1] != name or (r[2] == "FAIL") != (r[3] is not None) or (r[3] is not None and int(r[3]) == 0):
            got = gl[k + 1] if k + 1 < len(gl) else "the end of the log"
            return None, f"MJS job {jid}'s log has {got!r} where the one result line of step `{name}` belongs (cut inside it?)"
        results.append((name, r[2]))
        k += 2
    total = gateresult.TOTAL.fullmatch(gl[k]) if k < len(gl) else None
    if not total or k != len(gl) - 1:
        got = gl[k] if k < len(gl) else "the end of the log"
        return None, (f"MJS job {jid}'s log has {got!r} where its one last line `gate: N/M passed` belongs (the gate did not "
                      "run to its end, or gate lines follow it)")
    good = sum(w != "FAIL" for _n, w in results)
    if (int(total[1]), int(total[2])) != (good, len(names)) or gateresult.warning_count(log) is None:
        return None, (f"MJS job {jid}'s total `{total[0]}` disagrees with the command's {len(names)} step(s) and the "
                      f"{good} result line(s) that are not FAIL")
    red = [n for n, w in results if w == "FAIL"]
    if not red:
        return None, f"MJS job {jid} ended failed although no step of its log is FAIL"
    never = [n for n in red if n not in gateresult.ACCEPTED_RED]
    if never:
        return None, (f"MJS job {jid}'s red step(s) {', '.join(never)} are never accepted (only "
                      f"{', '.join(gateresult.ACCEPTED_RED)} can be)")
    return red, None


def cmd_record(a):
    """Retain MJS job A.mjs_job's result as check A.check (the record `run` writes; see the module docstring)."""
    tree = Path(a.tree).resolve()
    jid = a.mjs_job
    refuse = lambda why: (print(f"checksummary: record: {why}; nothing recorded", file=sys.stderr), 2)[1]
    try:
        record_path(tree, a.task, a.check, a.label)
    except ValueError as e:
        return refuse(e)
    job = mjs_job(jid)
    if job is None:
        return refuse(f"the mjs client names no job {jid} (`mjs status {jid} --json`, `mjs ls -a --json`)")
    state, status = job.get("state"), job.get("exit")
    if state not in MJS_FINISHED or job.get("active") or not isinstance(status, int) or isinstance(status, bool):
        return refuse(f"MJS job {jid} is {state or 'in an unknown state'} (exit {status}), not finished: record it once it "
                      "ends (`mjswake.py ID`)")
    log = mjs_out("logs", jid)
    if log is None:
        return refuse(f"`mjs logs {jid}` cannot be read")
    head = git(tree, "rev-parse", "HEAD")
    named = [resolve(tree, r) or r for r in job_revisions(job, log)]
    if a.rev:
        rev = resolve(tree, a.rev)
        if not rev:
            return refuse(f"--rev {a.rev} is no commit of {tree}")
        if named and any(n != rev for n in named):
            return refuse(f"MJS job {jid} ran at {', '.join(n[:10] for n in named)}, not --rev {rev[:10]}")
        rev_from = "job" if named else "--rev (the job names no revision)"
    elif len(named) == 1:
        rev, rev_from = named[0], "job"
    else:
        return refuse(f"MJS job {jid} names {'no revision' if not named else 'several revisions: ' + ', '.join(named)}; "
                      "give the revision it ran at with --rev SHA")
    if not head or not is_ancestor(tree, rev, head):
        return refuse(f"MJS job {jid} ran at {rev[:10]}, which is not HEAD {(head or '?')[:10]} or an ancestor of it")
    kept = kept_newer_record(tree, record_path(tree, a.task, a.check, a.label), rev, jid)
    if kept:
        return refuse(kept)
    return write_record(tree, a.task, a.check, job, log, rev, rev_from, label=a.label, tail=a.tail)


def record_path(tree, task, check, label=None):
    """The shared record file for CHECK and its aliases in TREE."""
    return Path(tree) / ".team" / output_name(task, check, label)


def script_line(cmd):
    """CMD on one line with its line ends as `;`, so that the parts of a recorded script are still apart."""
    return re.sub(r"\s*\n\s*", " ; ", re.sub(r"(?<=[ \t])\\\n", " ", str(cmd)).strip())


def write_record(tree, task, check_arg, job, log, rev, rev_from, label=None, tail=400, closed=None, need_section=False,
                 header=None):
    """Write the record of finished MJS JOB (its record dict) and LOG as check CHECK_ARG at REV; print its canonical line; exit
    0 pass, 1 no pass, 2 refused (nothing written). CLOSED: write the record failed closed with that reason instead of refusing
    when the gate log has no result line for CHECK_ARG (m7-gaterecords1: a section inside a job that failed). NEED_SECTION
    (gate collection; m7-gaterecords1fix1): a log without `gate: >>> ` markers is no section result either (never recorded
    whole as a pass): refused, or failed closed with CLOSED."""
    tree = Path(tree)
    jid, state, status = job.get("id"), job.get("state"), job.get("exit")
    refuse = lambda why: (print(f"checksummary: record: {why}; nothing recorded", file=sys.stderr), 2)[1]
    head = git(tree, "rev-parse", "HEAD")
    check = check_name(check_arg)
    section = gate_section(log, check_arg)
    if section is None and need_section:
        section = f"the gate log has no `gate: >>> {check_arg}` section (no section markers at all)"
    lines, gate_name = log.splitlines(), ""
    if isinstance(section, str):
        if not closed:
            return refuse(f"MJS job {jid}: {section}")
        lines, gate_name, closed = [], check_arg, f"{closed} ({section})"
    else:
        closed = None        # the section has its own result line (or the log no sections): CLOSED is only for a missing one
        if section is not None:
            lines, status, gate_name = section
    if not gate_name:
        argv = job.get("argv") if isinstance(job.get("argv"), list) else None
        try:
            words = list(map(str, argv)) if argv else shlex.split(str(job.get("cmd") or ""))
            why = pytestargs.mismatch(path_check(check_arg), words)
        except ValueError as e:
            why = f"its command cannot be split into words: {e}" if pytestargs.scope_of(check) else None
    else:
        why = pytestargs.mismatch(path_check(check_arg), [])
    if why:
        return refuse(f"GAP: MJS job {jid}: {why}")
    tail = lines[-tail:] if tail > 0 else lines
    secs = (job["ended"] - job["started"]) if isinstance(job.get("ended"), (int, float)) and \
        isinstance(job.get("started"), (int, float)) else None
    cmd = job.get("cmd") or (shlex.join(map(str, job["argv"])) if isinstance(job.get("argv"), list) else "")
    one = lambda v: " ".join(str(v).split())
    try:
        out = record_path(tree, task, check_arg, label)
    except ValueError as e:
        return refuse(e)
    out.parent.mkdir(exist_ok=True)
    head_lines = [HEADER, f"# check: {check}", f"# input: {check_arg}", f"# task: {task}", f"# label: {label or ''}", f"# command: {one(script_line(cmd))}",
                  f"# cwd: {one(job.get('cwd') or '')}", f"# head: {head}", f"# rev: {rev}", "# range: ",
                  f"# lane refs: {lane_refs_now(tree)}", "# dirty: 0", f"# exit: {status}",
                  f"# seconds: {'' if secs is None else f'{secs:.1f}'}", f"# mjs job: {jid}", f"# mjs state: {state}",
                  f"# mjs key: {one(job.get('key') or '')}", f"# mjs rev from: {rev_from}",
                  f"# mjs log lines: {len(tail)} of {len(log.splitlines())}"]
    if gate_name:
        head_lines.append(f"# gate section: {gate_name}")
        if f"gate: {gate_name}: WARN" in lines:
            head_lines.append("# gate result: WARN")
        if not closed and status == 0 and state == "failed":
            # m7-gatesteps20a: this step passed in a job that failed: name the red steps when they are only accepted ones
            # (gate_red_steps: a gate.py job of exactly REV that ran to its end), else why its passed steps do not count
            red, why = gate_red_steps(job, log, rev, header)
            head_lines.append(f"# gate red steps: {', '.join(red)}" if red else f"# gate red refused: {one(why)}")
    if closed:
        head_lines.append(f"# failed closed: {one(closed)}")
    head_lines.append(HEADER_END)
    tmp = out.with_suffix(".tmp")
    tmp.write_text("\n".join(head_lines) + "\n" + "\n".join(tail) + ("\n" if tail else ""))
    os.replace(tmp, out)
    o = parse_output(out, out.read_text(errors="replace"), tree, None)
    print(canonical(o, tree))
    return 0 if state == MJS_PASSING and status == 0 and not o["failed_closed"] else 1


JOB_ID_RE = re.compile(r"^\d{6}-\d{6}")


def job_stamp(jid):
    """The submit-second prefix (`YYMMDD-HHMMSS`) of an MJS job ID, or None."""
    m = JOB_ID_RE.match(str(jid or ""))
    return m.group(0) if m else None


def kept_newer_record(tree, path, rev, jid):
    """Reason to keep an existing record at PATH instead of replacing it with REV/JID, or None to replace.
    Fails closed (returns a GAP string) when the existing file cannot be read or ancestry cannot be decided."""
    if not path.exists():
        return None
    try:
        old = parse_output(path, path.read_text(errors="replace"), tree, None)
    except OSError as e:
        return f"GAP: kept `{rel(tree, path)}`: {e}"
    orev = (resolve(tree, old["rev"]) or (old["rev"] if old["rev"] == rev else None)) if old.get("rev") else None
    ojob = str(old.get("mjs_job") or "")
    try:
        newer = bool(orev and orev != rev and gitrec.is_ancestor(tree, rev, orev))
    except gitrec.GitRecordError as e:              # never overwrite a record that may be the later one
        return f"GAP: kept `{rel(tree, path)}`: {e}"
    if newer:
        return f"kept `{rel(tree, path)}`: it records {orev[:10]}, later than {rev[:10]}"
    ostamp, nstamp = job_stamp(ojob), job_stamp(jid)
    if orev == rev and ojob and ojob != str(jid) and ostamp and nstamp:
        if ostamp > nstamp:
            return f"kept `{rel(tree, path)}`: MJS job {ojob} at {rev[:10]} is later than {jid}"
        if ostamp == nstamp and passed(old) is False:
            return f"kept `{rel(tree, path)}`: MJS job {ojob} at {rev[:10]} shares submit second with {jid} and did not pass"
    return None


GATE_HEAD_RE = re.compile(r"^gate: plan .+$", re.M)


def record_gate(tree, task, job, log, rev, checks, label=None, header=None):
    """m7-gaterecords1 (retro 2026-12-13 #2): record each of CHECKS (a gate half's section names) of finished MJS JOB (record
    dict) with LOG at REV, as gate collection (gate.py --verdict, commitgate.py --collect-only) does by itself. HEADER is the
    half's exact plan line (gateplan.header: plan, task, kind, revision, half); m7-gaterecords1fix1: nothing is recorded unless
    the log carries exactly that one plan line (an empty or unreadable log, no plan line, another task's, revision's, plan's
    or half's line, or two lines), so a foreign job or missing evidence never becomes a record; the plan line is then the
    revision's evidence when the job names none. A section with no PASS/FAIL line of its own (or a log with no section
    markers) is never a pass: inside a job that did not pass (state `failed`, a non-zero exit, killed inside the section) it is
    recorded failed closed, never skipped; inside a green job it is failed closed too (the job's exit is no section result). A retained record of the same check is kept when it is of a later revision (a
    descendant of REV) or, at REV, of a later MJS job (job IDs start with their submit time): collection never replaces newer
    evidence with older. Returns [(check, exit or None when skipped, text)]; refuses nothing silently (a refusal's reason is
    the text)."""
    tree = Path(tree)
    out = []
    jid, state, status = job.get("id"), job.get("state"), job.get("exit")
    if state not in MJS_FINISHED or job.get("active") or not isinstance(status, int) or isinstance(status, bool):
        return [(c, None, f"MJS job {jid} is {state or 'in an unknown state'} (exit {status}), not finished: not recorded")
                for c in checks]
    head = git(tree, "rev-parse", "HEAD")
    if not head or not rev or not is_ancestor(tree, rev, head):
        return [(c, None, f"MJS job {jid} ran at {str(rev)[:10]}, not HEAD or an ancestor of it: not recorded") for c in checks]
    named = [resolve(tree, r) or r for r in job_revisions(job, log or "")]
    if named and any(n != rev for n in named):
        return [(c, None, f"MJS job {jid} ran at {', '.join(n[:10] for n in named)}, not {rev[:10]}: not recorded")
                for c in checks]
    heads = GATE_HEAD_RE.findall(log or "")
    if not header or heads != [header]:
        why = ("no plan line to check against" if not header else
               "its log is empty or unreadable" if not (log or "").strip() else
               "its log has no `gate: plan` line" if not heads else
               f"its plan line(s) {', '.join(repr(h) for h in heads[:2])} are not exactly `{header}`")
        return [(c, None, f"MJS job {jid}: {why}: not recorded") for c in checks]
    rev_from = "job" if named else "gate plan line"
    closed = None
    if state != MJS_PASSING or status != 0:
        closed = f"MJS job {jid} ended {state} exit {status} before this section's own result"
    for c in checks:
        path = record_path(tree, task, c, label)
        kept = kept_newer_record(tree, path, rev, jid)
        if kept:
            out.append((c, None, kept))
            continue
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            rc = write_record(tree, task, c, job, log or "", rev, rev_from, label=label, need_section=True, closed=closed or
                              f"MJS job {jid} ended {state} exit {status} with no result line for this section",
                              header=header)
        out.append((c, rc, buf.getvalue().strip()))
    return out


def mem_cap(size):
    """(prefix, env, description) of a memory cap of SIZE (`16G`, bytes) by tools/orch/mergetests.py's mem_prefix; prefix None
    when no cap could be set (or SIZE is no size). SIZE 0/none is no cap, asked for explicitly."""
    sys.path.insert(0, str(Path(__file__).resolve().parent / "orch"))
    try:
        import mergetests
    except ImportError as e:                                   # the mechanism itself is missing: fail closed
        return None, {}, f"cannot load tools/orch/mergetests.py: {e}"
    limit = mergetests.mem_bytes(str(size))
    if limit is None:
        return None, {}, f"{size!r} is no size (16G, 8192M, bytes, 0 or none)"
    return mergetests.mem_prefix(limit)


def covers(kind, okind):
    """True when an output of check OKIND answers the required check KIND: the same check, or a pytest run that holds every target
    KIND names (one full run of three test files answers `pytest test_a`; pytestargs.answers). A part of a run (`-k`, `--lf`, a
    `::` node, ...) answers only the same part, a word the reader cannot place nothing at all."""
    kind, okind = check_name(kind), check_name(okind)
    want, run = pytestargs.scope_of(kind or ""), pytestargs.scope_of(okind or "")
    if want is None or run is None:
        return kind == okind
    return pytestargs.answers(want, run)


def other_folder(kind, as_written, o):
    """True when O answers KIND by the names of its test files only: the files it ran are in another folder than the ones the brief
    writes. A red one still counts, a green one is no pass of the required files."""
    if not pytestargs.scope_of(kind or "") or not pytestargs.scope_of(o["kind"] or ""):
        return False
    want = pytestargs.scope_of(path_check(as_written)) or pytestargs.scope_of(kind)
    run = pytestargs.scope_of(path_check(o["input"])) or pytestargs.scope_of(o["kind"])
    return not pytestargs.answers(want, run)


def find_brief(tree, task):
    stem = task_stem(task)
    common = git(tree, "rev-parse", "--path-format=absolute", "--git-common-dir")
    roots = [Path(tree)] + ([Path(common).parent] if common else [])
    for r in roots:
        p = r / ".team" / f"{stem}-task.md"
        if p.is_file():
            return p
    return None


def latest_verdict(mine, wanted):
    """Order by MJS job ID when both records name MJS jobs, else retained write
    time; never filename order. Keep ties together so a green cannot break a
    tie with a red. Old records lack an input field."""
    by_key = {}
    gap = False
    for o in mine:
        if o["label"] == "base":
            continue
        if not wanted or not o["rev"] or o["label"] not in (None, "tip"):
            gap = True
            continue
        if o["rev"] != wanted:
            continue
        by_key.setdefault((o["kind"], o["input"]), []).append(o)
    results = []
    for recs in by_key.values():
        mjs_recs = [o for o in recs if job_stamp(o.get("mjs_job"))]
        other_recs = [o for o in recs if not job_stamp(o.get("mjs_job"))]
        if mjs_recs:
            best_job = max(job_stamp(o["mjs_job"]) for o in mjs_recs)
            top_mjs = [o for o in mjs_recs if job_stamp(o["mjs_job"]) == best_job]
        else:
            top_mjs = []
        if other_recs:
            best_mtime = max(o["mtime"] for o in other_recs)
            top_other = [o for o in other_recs if o["mtime"] == best_mtime]
        else:
            top_other = []
        if top_mjs and top_other:
            mjs_mtime = max(o["mtime"] for o in top_mjs)
            other_mtime = top_other[0]["mtime"]
            selected = top_mjs if mjs_mtime > other_mtime else top_other if other_mtime > mjs_mtime else top_mjs + top_other
        else:
            selected = top_mjs or top_other
        results.extend(passed(o) for o in selected)
    if False in results:
        return False
    return True if results and None not in results and not gap else None


def cmd_summary(a):
    tree = Path(a.tree).resolve()
    stem = task_stem(a.task)
    report = Path(a.report) if a.report else tree / ".team" / f"{stem}-report.md"
    report_text = report.read_text(errors="replace") if report.is_file() else ""
    brief = Path(a.brief) if a.brief else find_brief(tree, a.task)
    brief_text = brief.read_text(errors="replace") if brief and brief.is_file() else None
    if (a.brief and brief_text is None) or (a.report and not report.is_file()):
        print("checksummary: GAP: missing requested brief or report", file=sys.stderr)
        return 1
    rng = None
    if a.range:
        if ".." not in a.range:
            print("checksummary: --range wants BASE..TIP", file=sys.stderr)
            return 2
        rng = tuple(a.range.split("..", 1))
    elif report_text:
        m = re.search(r"review range[^\n]*?`?([0-9A-Za-z_./^~-]+)\.\.([0-9A-Za-z_./^~-]+?)`?(?=[\s.,;)`]|$)", report_text, re.I)
        if m:
            rng = (m.group(1), m.group(2))
    retained = retained_files(tree, a.task)
    own_files = set(retained)
    files = with_report_files(tree, retained, report_text)
    head = git(tree, "rev-parse", "HEAD")
    wanted = resolve(tree, rng[1]) if rng else head
    outs, file_gaps, unrecognized = [], [], []
    for p in files:
        try:
            with p.open(errors="replace") as f:
                text = f.read()
                stamp = os.fstat(f.fileno()).st_mtime_ns
        except OSError as e:
            print(f"checksummary: GAP: {p}: {e}", file=sys.stderr)
            return 1
        if not text.strip():
            file_gaps.append(f"checksummary: GAP: empty retained file `{rel(tree, p)}`")
            continue
        o = parse_output(p, text, tree, rng)
        if text.startswith(HEADER) and (not o["kind"] or HEADER_END not in text.splitlines()):
            print(f"checksummary: GAP: incomplete record {p}", file=sys.stderr)
            return 1
        if text.lstrip().startswith("# checksummary:") and not o["kind"]:
            file_gaps.append(f"checksummary: GAP: unknown record format `{rel(tree, p)}`")
            continue
        if o["kind"]:
            o["mtime"] = stamp
            if o["rev"] and not re.fullmatch(r"[0-9a-f]{40}", o["rev"]):
                o["rev"] = resolve(tree, o["rev"]) if re.fullmatch(r"[0-9a-f]{7,39}", o["rev"]) else None
            outs.append(o)
            if o["pytest_gap"]:
                file_gaps.append(f"checksummary: GAP: `{rel(tree, p)}`: {o['pytest_gap']}")
        else:
            unrecognized.append(f"checksummary: note: unrecognized retained file `{rel(tree, p)}` "
                                "(no record header or known summary line)")
    for o in outs:
        why = mjs_foreign(tree, o, head)
        if why and not o["failed_closed"]:
            o["failed_closed"] = why
    required = brief_required(brief_text) if brief_text is not None else []
    print(f"checksummary: {stem} in {tree} (HEAD {(git(tree, 'rev-parse', 'HEAD') or '?')[:10]}); review range "
          f"{'..'.join(x[:10] for x in rng) if rng else 'not given'}; brief {brief or 'none'}")
    missing, failed, unknown, shown = 0, 0, 0, set()
    # one farm run retained under two names (or named by the report and kept by the task) is one row (m7-retrotool4 r1)
    # (a group id names one farm run, so the key is its tested rev and groups; a recorded output is kept over a pasted copy)
    ident = {}
    for o in sorted(outs, key=lambda o: not o["recorded"]):
        if o["kind"] == "farm" and o["rev"] and o["groups"]:
            key = ((resolve(tree, o["rev"]) or o["rev"])[:12], o["groups"])
            if key in ident:
                shown.add(o["path"])
                ident[key]["notes"].append(f"the same farm run is retained as `{rel(tree, o['path'])}` too")
            else:
                ident[key] = o
    for kind, as_written in required:
        mine = [o for o in outs if covers(kind, o["kind"])]
        if not mine:
            missing += 1
            pasted = [i for i, x in enumerate(report_text.splitlines(), 1) if summary_lines(x, kind, spans=True)]
            where = (f"; the report pastes the tool's line at {report.name}:{','.join(map(str, pasted[:4]))}, which no retained "
                     "output backs") if pasted else ""
            print(f"- {kind}: MISSING (no retained output of this task: `.team/{stem}-*`; the brief writes `{as_written}`{where}; "
                  f"retain it with `tools/checksummary.py run --task {stem} --check '{kind}' -- COMMAND`)")
            continue
        verdict = latest_verdict(mine, wanted)
        if verdict:
            verdict = latest_verdict([o for o in mine if not other_folder(kind, as_written, o)], wanted)
        if verdict is False:
            failed += 1
        elif verdict is None:
            unknown += 1
            print(f"checksummary: GAP: {kind} has no conclusive result at {wanted or 'unresolved revision'}")
        for o in mine:
            if o["path"] not in shown:          # one pytest run answers several required test files: printed once
                shown.add(o["path"])
                print(canonical(o, tree))
    for o in outs:
        if o["path"] not in shown:
            own = Path(o["path"]) in own_files
            print(canonical(o, tree) + ("" if own else " (another task's output, named in the report)")
                  + ("" if brief_text is None else " (not a check the brief names)"))
    for line in file_gaps:
        print(line)
    for line in unrecognized:
        print(line)
    if not outs and brief_text is None:
        print(f"- no retained output of this task (`.team/{stem}-*`) and no brief: nothing to summarize")
    print(f"checksummary: {len(required)} required check(s): {len(required) - missing} retained, {missing} missing; "
          f"{len(outs)} output(s) read; {failed} failed (non-zero exit or failed closed), {unknown} inconclusive")
    return 1 if missing or failed or unknown or file_gaps or (brief_text is None and not outs) else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="mode", required=True)
    r = sub.add_parser("run", help="run a check and retain its output under a record header")
    r.add_argument("--task", required=True)
    r.add_argument("--check", help="the check's name (default: from the command)")
    r.add_argument("--label", choices=("base", "tip"))
    r.add_argument("--tree", default=".")
    r.add_argument("--mem-max", metavar="SIZE", help="run the command under a memory cap of SIZE (16G, bytes); when no cap can "
                   "be set the command is not started and the run is recorded as failed closed (exit 2)")
    r.add_argument("command", nargs=argparse.REMAINDER)
    m = sub.add_parser("record", help="retain a finished MJS job's result under the same record header")
    m.add_argument("--task", required=True)
    m.add_argument("--check", required=True, help="the check the job ran (`make check`, `make pc-check`, ...)")
    m.add_argument("--mjs-job", required=True, metavar="JOB_ID")
    m.add_argument("--rev", help="the revision the job ran at, when the job does not name it (else it must agree)")
    m.add_argument("--label", choices=("base", "tip"))
    m.add_argument("--tail", type=int, default=400, help="log lines kept (the last N; 0 = all)")
    m.add_argument("--tree", default=".")
    s = sub.add_parser("summary", help="one canonical line per required check, from the retained outputs")
    s.add_argument("--task", required=True)
    s.add_argument("--tree", default=".")
    s.add_argument("--brief")
    s.add_argument("--report")
    s.add_argument("--range")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    return {"run": cmd_run, "record": cmd_record, "summary": cmd_summary}[a.mode](a)


if __name__ == "__main__":
    sys.exit(main())
