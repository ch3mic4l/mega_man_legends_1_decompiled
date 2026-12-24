#!/usr/bin/env python3
"""Per-commit `make check` gate (SR7-Q1 (b), user 2026-12-06): every code commit's own MJS `make check` was started before
the next code commit was built on it.

    .venv/bin/python tools/commitgate.py --range BASE..TIP [--tree PATH] [--task ID] --collect-only [FILE]   (host)
    .venv/bin/python tools/commitgate.py --range BASE..TIP [--tree PATH] [--task ID] --jobs FILE [--time submitted|started]
                                                                                                      (MJS job)

The commits are BASE..TIP's first-parent non-merge commits (merges from master and master's own commits are exempt, as in
reportlint [H1]). A commit is a code commit when it changes a make-check input: the `covered()` test of tools/reportaudit.py,
so a commit of documents only is exempt (RETRO-Q1). For each code commit:

- it needs a green `make check` at its own SHA (no such run: `missing`, as [H1]);
- unless it is the range's last code commit, the earliest green run's start time must be at or before the committer time of
  its first descendant code commit in the range (`late` otherwise; a run that started in time but ended later is fine: the rule
  is "started before building on it"); a green run with no recorded start time is `untimed`. Times compare at git's
  resolution (m7-h6gate1): a run whose time falls in the SAME whole second as the descendant's committer time is a `tie`, a
  `commitgate: note tie:` line naming both SHAs and times, never a FAIL and never a pass; a later second is `late`;
- a late green run is a `retry` note instead (never a FAIL, never a pass) only when an earlier job at the same SHA was
  submitted in time (a tie counts) and an accepted proof (abort_proof(): today only `configure`, make's configure error as
  the log's last step line with no check-recipe or build line) shows it ended before its check started; the log is read
  only for a command that is a single `make check` attempt in the entry checkout with its whole output in the log
  (abort_shape(); review m7-h6gate1 r1 #1), any other shape stays `late`.

Evidence (each run: revision, exit status, start time, source), read from a snapshot (`--jobs FILE`) only:
- MJS jobs. A job counts when its state is `done` and it gives an attributable per-check result for a revision it names:
  (1) a log line in the lanes' form `CHECK [HEAD] SHA exit N` (or `make check SHA: exit N`; `make check` itself prints
  `CHECK HEAD <sha> exit <rc>` as its last line on a clean tracked tree since m7-h6gate1); such lines always win over the
  job's exit status, and a failing line for a revision makes that job red for it; else (2) the job's own exit status, only
  for a job at one revision (`/opt/mml/entry.sh SHA ...`, no `git checkout`/`switch`/`reset`/`worktree`) whose command
  demonstrably propagates the check's status (`propagates()`): `make check` run as the whole command, or as a top-level step
  of a bash script where a failure ends the script non-zero (`bash -e`/`set -e` and a step of its own, or the last
  `&&`-chain of the script, or an `&&`-chain ending in `|| { ...; exit N; }` with N > 0, or `|| false` under errexit),
  only with make options that still run every recipe (no -n/-q/-t/-i or their long forms, alone or combined) and only when
  nothing before it can end the script successfully or replace `make` (no `exit 0`/bare `exit`/`exec`/`return`, function
  definition, alias, MAKEFLAGS, PATH=; review commitgate1fix1 r1 #1: anything else fails closed to explicit per-check
  evidence); never inside a pipe (without
  `pipefail`), a conditional, a loop, a group, after `!` or in the background, and never a mere mention (echo, grep, comment,
  an argument of another tool). A job that names a range revision and mentions `make check` but proves nothing for it is an
  `unattributed` note, never a pass. A job in state `failed` is the scheduler's failure verdict: its exit status proves
  nothing (tools/checksummary.py), but its explicit `CHECK` lines count (m7-h6gate1: a batched job whose other step fails
  ends `failed`, while make check's own line still states its result at that SHA).
- Code-only commit gates (GATECODE-Q1 (b), user 2026-12-09; m7-gatecode1fix1): a job whose argv is exactly
  `tools/mjs/gate.py`'s code-only commit gate at one SHA (code_commit_gate()) counts at that SHA by its own summary line
  (`gate: N/N passed`, done, exit 0: green; `gate: n/N passed` with n < N: red), unless the commit touches a packer input
  (gate.py packer_commit()): such a commit needs the full home `make check`, and the code gate is a note, never a pass.
- Home commit gates (m7-homegate1): a job whose argv is exactly `tools/mjs/gate.py`'s one-job home commit gate at one SHA
  (home_commit_gate(): `make check` first, then `--also` commands, the plan line of that plan at SHA) counts at that SHA
  by the same summary line, at any commit (packer-input commits included: it is their required form).
- tools/checksummary.py records of the task (`.team/<stem>-*` in the tree with `--task ID`, and the copies a snapshot
  embeds) whose check is `make check`, exit 0 and clean tree; their start time comes from the MJS job they name, else they
  are untimed.

Start time: MJS job records carry `submitted` (when the coder's submit reached MJS), `started` (when a host picked it up) and
`ended`. The default `--time submitted` takes the submission as the run's start: the coder rule is "submit each code commit's
MJS make check before your next code commit", and a queue wait is not the coder's doing. `--time started` uses the host start
(falling back to `submitted` when a record has no `started`). Both times are printed on a failure line. A loop job's revisions
all take the job's time (the earliest time the records carry for them).

Collection and evaluation are separate (user 2026-12-02: every computation is an MJS job; an MJS job has no MJS client):
- `--collect-only [FILE]` (alias `--save [FILE]`; default `.team/commitgate-<stem>.txt` with --task) runs on the submitting
  host as an MJS client call: it takes the range's revision IDs from git (no commit classification: `covered()` runs only in
  the evaluation) and writes the raw records of the `done` jobs that mention `make check` and name a revision of
  the range (`mjs ls -a --json`; `$CHECKSUMMARY_MJS` names another client, for tests), the `failed` ones too (abort
  proofs only), the job each retained record names (whatever its command), their logs (`mjs logs ID`) and the
  task's checksummary records, as JSON, and evaluates nothing (no verdict, no FAIL line; exit 0 written, 2 no client).
- `--jobs FILE` evaluates that snapshot: run it as an MJS job (or let reportlint [H6] do it in its MJS job). Without
  `--jobs` and without `--collect-only` the tool refuses (exit 2): no verdict is ever computed from a live client.

Output: one `commitgate: FAIL ...` line per failing commit, `commitgate: note tie|retry: ...` lines, `commitgate: note: ...`
lines for unattributed jobs, then `commitgate: N code commit(s) in BASE..TIP (D documents-only exempt): P pass, F fail (L
late, M missing, U untimed), T tie, R retry; evidence: J MJS job(s), R record(s)`. Exit 0 when nothing fails, 1 when something does, 2 usage or git errors.
Tests: tests/test_commitgate.py. reportlint [H6] runs the same evaluation (tools/reportaudit.py commit_gate).
"""
import argparse
import collections
import io
import json
import os
import re
import select
import shlex
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import checksummary  # noqa: E402
import filenames  # noqa: E402
import reportaudit  # noqa: E402

# A command that mentions `make check` anywhere: candidates() keeps it for its `CHECK SHA exit N` log lines, so wrapped
# checks count (`run make check`, `checksummary.py run ... -- make check`; real jobs, 2026-12-08)
MAKE_CHECK_RE = re.compile(r"\bmake\s+(?:-[-\w=]+\s+)*check\b(?![-\w])")
# `make [-opts] check` with `make` as a COMMAND WORD (review m7-h6gate1fix1 r1 #1): at the start, after an operator, an
# opening quote/group/newline, `entry.sh SHA`, a shell keyword or `nice [-n N]`; never operands of another command (`| tee
# make check` names two files). abort_proof()'s text prefilter; abort_shape() then reads the command's own words.
MAKE_CHECK_CMD_RE = re.compile(r"(?:^|[;&|({'\"\n]|\bentry\.sh\s+[0-9a-f]+\s|\b(?:then|do|else|time)\s|\bnice\s+(?:-n\s*[+-]?\d+\s+"
                           r"|-n?\d+\s+)?)\s*make\s+(?:-[-\w=]+\s+)*check\b(?![-\w])")
MOVES_RE = re.compile(r"\bgit\s+(?:-C\s+\S+\s+)?(?:checkout|switch|reset|worktree)\b")
LOG_RE = re.compile(r"^(?:CHECK|make check)(?:\s+HEAD)?\s+([0-9a-f]{40}):?\s+exit\s*[:=]?\s*(-?\d+)\b", re.M)
HEX_RE = re.compile(r"(?<![0-9a-f])[0-9a-f]{7,40}(?![0-9a-f])")


def code_commits(tree, base, tip):
    """[(sha, committer time, is_code)] of BASE..TIP's first-parent non-merge commits, oldest first."""
    out = []
    for line in reportaudit.git(tree, "log", "--first-parent", "--no-merges", "--format=%H %ct",
                                f"{base}..{tip}").splitlines()[::-1]:
        sha, ct = line.split()
        paths = reportaudit.git(tree, "diff-tree", "--no-commit-id", "--name-only", "-r", sha).splitlines()
        out.append((sha, int(ct), any(reportaudit.covered(p) for p in paths)))
    return out


def range_revs(tree, base, tip):
    """BASE..TIP's first-parent non-merge revision IDs from git alone, no classification: what host collection needs
    (review commitgate1fix1 r1 #2: `covered()` runs only in the MJS evaluation)."""
    return set(reportaudit.git(tree, "log", "--first-parent", "--no-merges", "--format=%H", f"{base}..{tip}").split())


def job_time(job, which):
    t = job.get(which) if which == "started" else None
    t = t if isinstance(t, (int, float)) and not isinstance(t, bool) else job.get("submitted")
    return float(t) if isinstance(t, (int, float)) and not isinstance(t, bool) else None


def entry_rev(job):
    argv = job.get("argv") if isinstance(job.get("argv"), list) else None
    if argv is None or len(argv) == 1:
        try:
            argv = shlex.split(str(job.get("cmd") or (argv or [""])[0]))
        except ValueError:
            argv = []
    if len(argv) > 1 and Path(str(argv[0])).name == "entry.sh" and re.fullmatch(r"[0-9a-f]{40}", str(argv[1])):
        return str(argv[1])
    return None


SEPS = {";", "&", "&&", "||", "|", "|&", ";;"}
REDIRS = {">", ">>", "<", ">&", "<&", "&>", "&>>", ">|", "<>", "<<", "<<-", "<<<"}
HEREDOC_RE = re.compile(r"<<-?\s*(['\"]?)(\w+)\1")


def shell_tokens(script):
    """SCRIPT's shell words and operators (newline = `;`); None when it cannot be read or holds a heredoc marker: the grammar
    accepts no heredoc, and skipping a body by pattern let a quoted `'<<X'` hide the lines up to `X`, an `exit 0` among
    them, that bash runs (review commitgate1fix3 r1 sweep)."""
    if HEREDOC_RE.search(script):
        return None
    lx = shlex.shlex(script, posix=True, punctuation_chars="();<>|&\n")
    lx.whitespace, lx.whitespace_split = " \t\r", True
    # shlex starts a comment at a `#` inside a word, bash only at a word's start (review commitgate1fix3 r1 sweep): no
    # shlex comments, so `x#` stays one word as in bash, and a word that starts with `#` fails closed in script_propagates
    lx.commenters = ""
    try:
        raw = list(lx)
    except ValueError:
        return None
    toks = []
    for t in raw:
        if "\n" in t and not t.strip("();<>|&\n"):
            for piece in re.split(r"(\n)", t):
                if piece == "\n":
                    if not (toks and toks[-1] in ("&&", "||", "|", "|&")):
                        toks.append(";")
                elif piece:
                    toks.append(piece)
        else:
            toks.append(t)
    return toks


def nice_prefix(words):
    """The index of the command after WORDS' leading `nice [-n N | -N | -nN]` (N plain decimal, `-n` may sign it), 0 without
    `nice`, None for any other nice option: `nice --version make check` prints a version and never runs make (review
    commitgate1fix3 r1 sweep)."""
    if words[:1] != ["nice"]:
        return 0
    if words[1:2] == ["-n"]:
        return 3 if len(words) > 2 and re.fullmatch(r"[+-]?[0-9]+", words[2]) else None
    if len(words) > 1 and words[1].startswith("-"):
        return 2 if re.fullmatch(r"-n?[0-9]+", words[1]) else None
    return 1


# the only `VAR=VAL` words accepted after `make check`: any other variable can change what the check runs (SHELL=true,
# PYTHON=true, VERSION=...; review commitgate1fix3 r1 sweep), MAKEFLAGS & co. can make it a dry run; values plain decimal
MAKE_SAFE_VARS = {"JOBS", "PC_JOBS"}


def is_make_check(words):
    """WORDS (one simple command) runs `make check` itself: [nice [-n N]] make [-opts] check [JOBS=N] [redirections]."""
    i = nice_prefix(words)
    if i is None:
        return False
    if words[i:i + 1] != ["make"]:
        return False
    i += 1
    while i < len(words) and words[i].startswith("-") and len(words[i]) > 1:
        if not safe_make_option(words[i]):
            return False
        i += 1
    if words[i:i + 1] != ["check"]:
        return False
    i += 1
    while i < len(words):
        w = words[i]
        if w in REDIRS:
            i += 2
        elif w.isdigit() and i + 1 < len(words) and words[i + 1] in REDIRS:
            i += 1
        elif re.fullmatch(r"([A-Za-z_]\w*)=[0-9]+", w) and w.split("=", 1)[0] in MAKE_SAFE_VARS:
            i += 1
        else:
            return False
    return True


# make options that still run every recipe and still end make non-zero when one fails (review commitgate1fix1 r1 #1): a
# whitelist, so a dry-run/question/touch/ignore-errors option (-n --dry-run --just-print --recon -q --question -t --touch
# -i --ignore-errors, alone, abbreviated or inside combined short flags like -sn) fails closed. A COMPLETE list
# (review m7-h6gate1fix1 r1 #1): no option takes a free suffix, so `-O$IFS-C$IFS../x` (bash splits it into `-O -C ../x`)
# or `--output-sync=...` fails closed; no real make-check job uses -O/--output-sync (MJS job list, 2026-12-08: only -jN)
SAFE_SHORT = set("skwBS")
SAFE_LONG = {"--silent", "--quiet", "--keep-going", "--no-keep-going", "--stop", "--print-directory",
             "--no-print-directory", "--always-make", "--jobs"}


def safe_make_option(w):
    """W (one make option word) keeps `make check` a real run whose failure ends make non-zero."""
    if w.startswith("--"):
        name, _eq, val = w.partition("=")
        if name == "--jobs":
            return not _eq or val.isdigit()
        return not _eq and name in SAFE_LONG
    body = w[1:]
    for n, ch in enumerate(body):
        if ch == "j":
            return body[n + 1:].isdigit() or body[n + 1:] == ""
        if ch not in SAFE_SHORT:
            return False
    return True


# Status-only attribution is an ALLOWLIST, not a shell analysis. Three review rounds (commitgate1 r1, commitgate1fix1 r1,
# commitgate1fix2 r1) each found another shell form that turned a failed or skipped check into a green job status
# (`|| false` without -e, `exit 0` before the check, grouped handlers `|| { set +e; false; }` / `|| { true || exit 1; }`,
# `eval 'exit 0'` before the check), so only this small, exact grammar counts; anything else (eval, source/`.`, exit/exec/
# trap/export, functions, subshells, conditionals, loops, background jobs, command substitution, assignments, other
# groups, `||` inside a chain, unknown commands) fails closed and needs an explicit `CHECK SHA exit N` log line:
#   script   := [set -e|-u|-x|-o pipefail|errexit|nounset ;]... list (; list)...   (`set` only enabling, only leading)
#   list     := pipeline (&& pipeline)... [|| handler]
#   pipeline := simple (| sink)...            (pipes only under pipefail; sink = tail/head/tee/cat)
#   simple   := [nice [-n N]] CMD words [> >> < >& &> word]...   CMD from ALLOWED_CMDS or a tools/*.py|*.sh script; no word
#               starts with `#` (a comment in bash), no heredoc anywhere
#   handler  := exit N  |  { cat|tail words ; exit N ; }  (N plain decimal 1..255)  |  false (under errexit only)
#               |  true (only after a list with no check and no `cd`: it neutralises that list, m7-h6gate1)
# The check is the first simple command is_make_check() accepts; its status reaches the job's when its list ends in a
# handler, or is the script's last list, or (under errexit) is the check alone (its pipe sinks aside).
ALLOWED_CMDS = {"make", "ninja", "cd", "echo", "cat", "tail", "head", "tee", "true", "mkdir",
                "python3", ".venv/bin/python", ".venv/bin/python3"}
TOOL_RE = re.compile(r"(?:\./)?tools/[\w./-]+\.(?:py|sh)")
PIPE_SINKS = {"tail", "head", "tee", "cat"}
HANDLER_CMDS = {"cat", "tail"}
OK_REDIRS = {">", ">>", "<", ">&", "&>"}
BAD_WORD_RE = re.compile(r"\$\(|`|[<>]\(|^[{}()!]$")


def simple_cmd(words):
    """WORDS as an allowlisted simple command: its command name, or None."""
    if not words or any(BAD_WORD_RE.search(w) for w in words):
        return None
    if any(w.startswith("#") for w in words):
        return None                     # bash reads the rest of the line as a comment (shell_tokens keeps it as words)
    i = nice_prefix(words)
    if i is None or i >= len(words) or not (words[i] in ALLOWED_CMDS or TOOL_RE.fullmatch(words[i])):
        return None
    j = i + 1
    while j < len(words):
        w = words[j]
        if w in REDIRS:
            if w not in OK_REDIRS or j + 1 >= len(words) or words[j + 1] in REDIRS or words[j + 1] in SEPS:
                return None
            j += 2
            continue
        if w in SEPS:
            return None
        j += 1
    return words[i]


def split_script(toks):
    """TOKS as `;`-separated lists [(items, ops)]: items are word lists (a `{ ... }` group is one item, braces kept), ops the
    `&&`/`||`/`|` between them; None for any other operator, a nested or unclosed group, or an empty command."""
    lists, items, ops, cur, i = [], [], [], [], 0
    while i < len(toks):
        t = toks[i]
        if t == "{" and not cur:
            if "}" not in toks[i:]:
                return None
            k = toks.index("}", i)
            if "{" in toks[i + 1:k]:
                return None
            cur, i = toks[i:k + 1], k + 1
            if i < len(toks) and toks[i] not in (";", "&&", "||", "|"):
                return None
            continue
        if t == ";":
            items.append(cur)
            lists.append((items, ops))
            items, ops, cur = [], [], []
        elif t in ("&&", "||", "|"):
            items.append(cur)
            ops.append(t)
            cur = []
        elif t in SEPS:
            return None
        else:
            cur.append(t)
        i += 1
    items.append(cur)
    lists.append((items, ops))
    out = []
    for items, ops in lists:
        if items == [[]] and not ops:
            continue
        if any(not it for it in items):
            return None
        out.append((items, ops))
    return out


def exit_n(words):
    """WORDS is `exit N` with N plain decimal 1..255: bash keeps only the low 8 bits, so `exit 256`/`exit 512` end the
    script 0 (review commitgate1fix3 r1 #1); 0, leading zeros, signs, hex, variables and `$?` fail closed too."""
    return (len(words) == 2 and words[0] == "exit" and re.fullmatch(r"[1-9][0-9]{0,2}", words[1]) is not None
            and int(words[1]) <= 255)


def handler_ok(item, errexit):
    """ITEM (the command after a list's final `||`) is an allowlisted handler that always ends the script non-zero."""
    if item == ["false"]:
        return errexit
    if exit_n(item):
        return True
    if item[:1] != ["{"] or item[-2:] != [";", "}"]:
        return False
    body = item[1:-2]
    if body.count(";") != 1:
        return False
    k = body.index(";")
    return simple_cmd(body[:k]) in HANDLER_CMDS and exit_n(body[k + 1:])


def set_enable(words, flags):
    """WORDS is a `set` that only enables options (-e -u -x, -o errexit|pipefail|nounset): apply it to FLAGS, True."""
    if words[:1] != ["set"] or len(words) < 2:
        return False
    i = 1
    while i < len(words):
        w = words[i]
        if not re.fullmatch(r"-[eux]*o?", w) or w == "-":
            return False
        if "e" in w:
            flags["errexit"] = True
        if w.endswith("o"):
            if i + 1 >= len(words) or words[i + 1] not in ("errexit", "pipefail", "nounset"):
                return False
            if words[i + 1] in flags:
                flags[words[i + 1]] = True
            i += 1
        i += 1
    return True


def script_propagates(toks, flags):
    """True when TOKS (a shell script) matches the allowlisted grammar above, so a run of it that ends with status 0 must
    have run a `make check` that passed. FLAGS {errexit, pipefail} are the shell's options."""
    lists = split_script(toks) if toks is not None else None
    if not lists:
        return False
    while lists and not lists[0][1] and set_enable(lists[0][0][0], flags):
        lists = lists[1:]
    check = None
    for n, (items, ops) in enumerate(lists):
        handler = items[-1] if ops and ops[-1] == "||" else None
        body, bops = (items[:-1], ops[:-1]) if handler is not None else (items, ops)
        # `|| true` after a list that holds no check (and no `cd`) only neutralises that list's status, e.g. a warm-up
        # `ninja >/dev/null 2>&1 || true`: it cannot end the script or skip the check (m7-h6gate1, subrec35fix1 5aea4862a8)
        neutral = (handler == ["true"] and not any(is_make_check(it) for it in body)
                   and all(simple_cmd(it) not in (None, "cd") for it in body))
        if (handler is not None and not neutral and not handler_ok(handler, flags["errexit"])) or "||" in bops:
            return False
        for k, it in enumerate(body):
            name = simple_cmd(it)
            if name is None or (k and bops[k - 1] == "|" and (name not in PIPE_SINKS or not flags["pipefail"])):
                return False
        hits = [k for k, it in enumerate(body) if is_make_check(it)]
        if check is None and hits:
            check = (n, hits[0], bops, handler)
    if check is None:
        return False
    n, k, bops, handler = check
    if k and bops[k - 1] == "|":
        return False
    return handler is not None or n == len(lists) - 1 or (flags["errexit"] and all(o == "|" for o in bops))


def shell_option_start(rest):
    """run.py rewrites sh -c to bash --posix -c."""
    return 2 if Path(rest[0]).name == "bash" and rest[1:2] == ["--posix"] else 1


def propagates(job):
    """True when JOB's exit status is its `make check`'s: the command after `entry.sh SHA` is that check itself, or a
    `bash`/`sh -[euxc]... [-o pipefail]` script of the allowlisted grammar (script_propagates); anything else fails closed."""
    argv = job.get("argv") if isinstance(job.get("argv"), list) else None
    if argv is None or len(argv) == 1:
        try:
            argv = shlex.split(str(job.get("cmd") or (argv or [""])[0]))
        except ValueError:
            return False
    argv = [str(a) for a in argv]
    if len(argv) < 3 or Path(argv[0]).name != "entry.sh":
        return False
    rest = argv[2:]
    if is_make_check(rest):
        return True
    if Path(rest[0]).name not in ("bash", "sh"):
        return False
    flags = {"errexit": False, "pipefail": False}
    i = shell_option_start(rest)
    while i < len(rest):
        w = rest[i]
        if w == "-o" and i + 1 < len(rest) and rest[i + 1] in ("errexit", "pipefail", "nounset"):
            if rest[i + 1] in flags:
                flags[rest[i + 1]] = True
            i += 2
            continue
        if not re.fullmatch(r"-[euxc]+", w):
            return False
        if "e" in w:
            flags["errexit"] = True
        if "c" in w:
            return i + 2 == len(rest) and script_propagates(shell_tokens(rest[i + 1]), flags)
        i += 1
    return False


def mjs_jobs():
    """Every MJS job record (`mjs ls -a --json`), or None when the client cannot be read."""
    out = checksummary.mjs_out("ls", "-a", "--json")
    try:
        data = json.loads(out) if out else None
    except ValueError:
        return None
    jobs = data.get("jobs") if isinstance(data, dict) else data
    return [j for j in jobs if isinstance(j, dict)] if isinstance(jobs, list) else None


def job_cmd(job):
    return str(job.get("cmd") or " ".join(map(str, job.get("argv") or [])))


def candidates(jobs, revs, states=("done",)):
    """The jobs that may hold evidence for REVS: in STATES (`done`; collection adds `failed` for abort_proof()), mentioning
    `make check`, naming a revision of REVS, or a code-only commit gate at a revision of REVS (code_gate_rev)."""
    out = []
    for job in jobs:
        cmd = job_cmd(job)
        if job.get("state") in states and (gate_rev(job)[0] in revs or MAKE_CHECK_RE.search(cmd) and any(
                r.startswith(tok) for tok in HEX_RE.findall(cmd) for r in revs)):
            out.append(job)
    return out


def _gate():
    sys.path.insert(0, str(Path(__file__).resolve().parent / "mjs"))
    import gate  # noqa: PLC0415
    return gate


def code_gate_rev(job):
    """The SHA of a code-only commit gate job (tools/mjs/gate.py code_commit_gate(): exactly its argv), else None."""
    argv = job.get("argv")
    return _gate().code_commit_gate(argv) if isinstance(argv, list) and len(argv) == 9 else None


def home_gate_rev(job):
    """The SHA of a home commit gate job (tools/mjs/gate.py home_commit_gate(): exactly its argv; m7-homegate1), else None."""
    argv = job.get("argv")
    return _gate().home_commit_gate(argv) if isinstance(argv, list) and len(argv) == 5 else None


def gate_rev(job):
    """(SHA, "code gate" | "home gate") of a commit gate job gate.py builds, else (None, None)."""
    at = code_gate_rev(job)
    if at:
        return at, "code gate"
    at = home_gate_rev(job)
    return (at, "home gate") if at else (None, None)


def packer_commit(sha):
    """The packer inputs the commit at SHA touches (gate.py packer_commit()): such a commit needs the full home make check."""
    return _gate().packer_commit(sha)


GATE_SUM_RE = checksummary.gateresult.TOTAL


def _cut_tail(log, jid, cut_info):
    """Return the portion of LOG after the exact cut marker `collect()` wrote for JID, or None if cut metadata is missing,
    malformed, or the exact marker does not appear uniquely on its own line."""
    if not isinstance(cut_info, dict):
        return None
    omitted = cut_info.get("omitted")
    total = cut_info.get("bytes")
    if (not isinstance(omitted, int) or isinstance(omitted, bool) or omitted <= 0
            or not isinstance(total, int) or isinstance(total, bool) or total <= 0):
        return None
    marker = _cut_marker(str(jid), omitted, total).rstrip("\n")
    lines = (log or "").split("\n")
    hits = [i for i, ln in enumerate(lines) if ln == marker]
    if len(hits) != 1:
        return None
    return "\n".join(lines[hits[0] + 1:])


def code_gate_run(job, log, *, cut=False, cut_info=None):
    """The run a commit gate job (code-only or home) proves, or None: done, exit 0 and `gate: N/N passed` is green; a `gate: n/N
    passed` line with n < N is red (done or failed); anything else proves nothing. On a cut log only the tail after the exact
    cut marker `collect()` wrote for this job is read (the tail runs to EOF, so its last summary is the log's last summary;
    a summary only in the head, or a cut log without its exact unique marker, proves nothing)."""
    if cut:
        text = _cut_tail(log, job.get("id"), cut_info)
        if text is None:
            return None
    else:
        text = log or ""
    sums = GATE_SUM_RE.findall(text)
    if not sums:
        return None
    n, m = map(int, sums[-1][:2])
    if (sums[-1][2] and int(sums[-1][2]) > n) or ("gate: >>>" in text and checksummary.gateresult.warning_count(text) is None):
        return None
    if job.get("state") == "done" and job.get("exit") == 0 and n == m and m > 0:
        return 0
    if n < m:
        return 1
    return None


# Accepted proofs that a job at one revision ended before its `make check` recipe started (m7-h6gate1, cause 4). The only
# one so far: `configure` -- make's own error line for the configure target is the log's last step line (only `mjs-entry:`
# lines and blank lines after it), and no line of the check recipe (its `make check:` lines, a `CHECK` line, a
# `byte-identical` line) or of the build (a ninja `[N/M]` line) is anywhere in the log. `check` depends on `disc`, which
# depends on configure, so make cannot have reached the check once configure failed.
CONFIGURE_ERR_RE = re.compile(r"^make(?:\[\d+\])?: \*\*\* \[Makefile:\d+: configure\] Error \d+$")
CHECK_OUTPUT_RE = re.compile(r"^(?:make check:|CHECK\s)|byte-identical|^\[\d+/\d+\]", re.M)


# The command shapes whose log can prove where their check stopped (review m7-h6gate1 r1 #1): the log is read only when the
# command after `entry.sh SHA` is a single `make check` attempt in the entry checkout whose whole output reaches the log, so
# its last step line is that attempt's own. An ALLOWLIST, anything else fails closed (the finding stays `late`):
#   argv   := [nice [-n N]] make [-opts] check [JOBS=N]               (no redirection: argv words are not the shell's)
#   bash   := bash|sh -[euxc]... [-o pipefail|errexit|nounset] -c SCRIPT
#   SCRIPT := [set -e|-u|-x|-o pipefail|errexit|nounset ;]... CHECK [2>&1] (| tail [-n N|-N] | tee FILE... | cat)...
# so no second step at all: no earlier check (or one with its output redirected away), no later step that could print a
# configure error of its own (`make check >log 2>&1; make configure`), no `cd`, no script file or other opaque command, no
# `head` (it drops the end of the log), no redirection other than stderr into the pipe, and in SCRIPT no shell expansion
# at all (SHELL_EXPANSION_RE) and only the listed make options (safe_make_option), so the words make gets are the ones read.
# shell expansions of any kind (review m7-h6gate1fix1 r1 #1): parameter/arithmetic/command expansion and ANSI-C quotes
# (`$`), backticks, globs (`* ? [`), brace expansion (`{ }`), tilde (`~`). shlex drops quotes, so a quoted one fails closed
# too; argv-form words reach make as they are and are not checked for these.
SHELL_EXPANSION_RE = re.compile(r"[$`*?\[\]{}~]")
ABORT_SINK_ARGS = {"tail": re.compile(r"-n?[0-9]+"), "tee": re.compile(r"[\w./-]+"), "cat": re.compile(r"(?!)")}


def abort_check(words, merge_ok):
    """WORDS is `make check` (is_make_check) with no redirection but, when MERGE_OK, one trailing `2>&1`."""
    if not is_make_check(words):
        return False
    if merge_ok and words[-3:] == ["2", ">&", "1"]:
        words = words[:-3]
    return not any(w in REDIRS for w in words)


def abort_sink(words):
    """WORDS is a pipe sink that passes the end of its input on whole: `tail [-n] N`, `tee FILE...`, plain `cat`."""
    name = words[0] if words else None
    if name not in ABORT_SINK_ARGS or any(w in REDIRS or w in SEPS for w in words):
        return False
    args = words[1:]
    if name == "tail" and len(args) == 2 and args[0] == "-n":
        return args[1].isdigit()
    return len(args) <= (0 if name == "cat" else 1 if name == "tail" else 8) and all(
        ABORT_SINK_ARGS[name].fullmatch(a) and not (name == "tee" and a.startswith("-")) for a in args)


def abort_shape(job):
    """True when JOB's command is one of the allowlisted single-check shapes above."""
    argv = job.get("argv") if isinstance(job.get("argv"), list) else None
    if argv is None or len(argv) == 1:
        try:
            argv = shlex.split(str(job.get("cmd") or (argv or [""])[0]))
        except ValueError:
            return False
    argv = [str(a) for a in argv]
    if len(argv) < 3 or Path(argv[0]).name != "entry.sh" or entry_rev(job) is None:
        return False
    rest = argv[2:]
    if Path(rest[0]).name not in ("bash", "sh"):
        return abort_check(rest, merge_ok=False)
    flags, i, script = {"errexit": False, "pipefail": False}, shell_option_start(rest), None
    while i < len(rest):
        w = rest[i]
        if w == "-o" and i + 1 < len(rest) and rest[i + 1] in ("errexit", "pipefail", "nounset"):
            i += 2
            continue
        if not re.fullmatch(r"-[euxc]+", w):
            return False
        if "c" in w:
            if i + 2 != len(rest):
                return False
            script = rest[i + 1]
            break
        i += 1
    toks = shell_tokens(script) if script is not None else None
    lists = split_script(toks) if toks is not None else None
    if not lists:
        return False
    while lists and not lists[0][1] and set_enable(lists[0][0][0], flags):
        lists = lists[1:]
    if len(lists) != 1:
        return False
    items, ops = lists[0]
    if any(o != "|" for o in ops) or any(w.startswith("#") or BAD_WORD_RE.search(w) or SHELL_EXPANSION_RE.search(w)
                                         for it in items for w in it):
        return False
    return abort_check(items[0], merge_ok=True) and all(abort_sink(it) for it in items[1:])


def abort_proof(job, log, *, cut=False):
    """The name of the accepted proof that JOB (failed, at one revision, a make-check job) never started its check, or None.
    A cut log cannot prove no check/build/failure line appeared in the omitted part."""
    if cut:
        return None
    if job.get("state") not in ("failed", "done") or not isinstance(job.get("exit"), int) or job["exit"] == 0:
        return None
    cmd = job_cmd(job)
    if entry_rev(job) is None or MOVES_RE.search(cmd) or not MAKE_CHECK_CMD_RE.search(cmd) or not abort_shape(job):
        return None
    log = log or ""
    if CHECK_OUTPUT_RE.search(log) or LOG_RE.search(log):
        return None
    steps = [x.rstrip() for x in log.splitlines() if x.strip() and not x.startswith("mjs-entry:")]
    if steps and CONFIGURE_ERR_RE.match(steps[-1]):
        return "configure"
    return None


def job_runs(jobs, revs, logs=None, cut=None):
    """(runs, notes) from MJS job records: each run {rev, exit, submitted, started, job, source}; REVS the range's full SHAs.
    LOGS(job_id) returns a job's log text (default: `mjs logs ID`). CUT is the map {job_id: cut_info} (or set/list of job
    IDs) whose logs were cut in the snapshot: a cut log never proves an abort proof, a 'no failure line' exit-status
    fallback, or a green `CHECK` line (kept red `CHECK` lines still count as red; green-only revisions stay missing with
    'not proven: log cut'). For commit gates on a cut log, `code_gate_run()` reads only the tail after this job's exact cut
    marker. Per job and revision on an uncut log an explicit `CHECK SHA exit N` log line decides (a red one wins); else the
    job's exit status counts only at its own revision when propagates() holds."""
    logs = logs or (lambda jid: checksummary.mjs_out("logs", jid))
    cut_map = {str(k): v for k, v in cut.items()} if isinstance(cut, dict) else {str(j): None for j in (cut or ())}
    runs, notes = [], []
    for job in candidates(jobs, revs, ("done", "failed")):
        jid = str(job.get("id"))
        at = entry_rev(job)
        if jid in cut_map:
            if (at in revs and job.get("state") in ("failed", "done")
                    and isinstance(job.get("exit"), int) and job["exit"] != 0
                    and not MOVES_RE.search(job_cmd(job))
                    and MAKE_CHECK_CMD_RE.search(job_cmd(job))
                    and abort_shape(job)):
                notes.append(f"MJS job {job.get('id')} at {at[:10]}: abort proof not proven: log cut")
            continue
        proof = abort_proof(job, logs(job.get("id")))
        if at in revs and proof:
            runs.append({"rev": at, "exit": job.get("exit"), "aborted": proof, "submitted": job.get("submitted"),
                         "started": job.get("started"), "job": job.get("id"), "source": "mjs", "via": "abort proof"})
    for job in candidates(jobs, revs, ("done", "failed")):
        cmd = job_cmd(job)
        jid = str(job.get("id"))
        is_cut = jid in cut_map
        at, via = gate_rev(job)
        if at in revs:                                  # a commit gate gate.py builds: its own summary decides
            code = code_gate_run(job, logs(job.get("id")), cut=is_cut, cut_info=cut_map.get(jid))
            what = "a code-only" if via == "code gate" else "a home"
            if code is None:
                cut_why = " (not proven: log cut)" if is_cut else ""
                notes.append(f"MJS job {job.get('id')} is {what} commit gate at {at[:10]} without a finished summary"
                             f"{cut_why}: unattributed, no pass")
            else:
                runs.append({"rev": at, "exit": code, "submitted": job.get("submitted"), "started": job.get("started"),
                             "job": job.get("id"), "source": "mjs", "via": via})
            continue
        named = {r for tok in HEX_RE.findall(cmd) for r in revs if r.startswith(tok)}
        base = {"submitted": job.get("submitted"), "started": job.get("started"), "job": job.get("id"), "source": "mjs"}
        at = entry_rev(job)
        lines = {}
        for sha, code in LOG_RE.findall(logs(job.get("id")) or ""):
            if sha in revs and (sha in named or sha == at):
                lines.setdefault(sha, []).append(int(code))
        attributed = set()
        for sha, codes in lines.items():
            fail_code = next((c for c in codes if c != 0), None)
            if fail_code is not None:
                runs.append({**base, "rev": sha, "exit": fail_code, "via": "log line"})
                attributed.add(sha)
            elif not is_cut:
                runs.append({**base, "rev": sha, "exit": 0, "via": "log line"})
                attributed.add(sha)
        if (not is_cut and job.get("state") == "done" and at in revs and at not in lines and not MOVES_RE.search(cmd)
                and isinstance(job.get("exit"), int) and propagates(job)):
            runs.append({**base, "rev": at, "exit": job["exit"], "via": "exit status"})
            attributed.add(at)
        missing = sorted((named | ({at} if at in revs else set())) - attributed) if is_cut else sorted(named - attributed)
        if missing:
            if is_cut:
                notes.append(f"MJS job {job.get('id')} mentions make check and names {', '.join(m[:10] for m in missing)} "
                             "but its log was cut (not proven: log cut): unattributed, no pass")
            else:
                notes.append(f"MJS job {job.get('id')} mentions make check and names {', '.join(m[:10] for m in missing)} but "
                             "gives no attributable result for it (no `CHECK SHA exit N` log line, and its command does not "
                             "propagate the check's own status): unattributed, no pass")
    return runs, notes


def record_runs(tree, task, revs, jobs_by_id, texts=None):
    """Runs from tools/checksummary.py records at the range's revisions (make check, exit 0 or not, clean tree): TASK's
    `.team/<stem>-*` files in TREE, and TEXTS {name: text} (the copies a snapshot embeds)."""
    found = {}
    if task:
        for p in checksummary.retained_files(tree, task):
            found[checksummary.rel(tree, p)] = Path(p).read_text(errors="replace")
    for name, text in (texts or {}).items():
        found.setdefault(name, text)
    runs = []
    for name, text in found.items():
        o = checksummary.parse_output(name, text, tree, None)
        if o["kind"] != "make check" or not o["recorded"] or str(o.get("dirty")) != "0" or o.get("failed_closed"):
            continue
        rev = checksummary.resolve(tree, o["rev"]) if o.get("rev") else None
        if rev not in revs or o.get("exit") is None:
            continue
        job = jobs_by_id.get(o.get("mjs_job")) or {}
        runs.append({"rev": rev, "exit": o["exit"], "submitted": job.get("submitted"), "started": job.get("started"),
                     "job": o.get("mjs_job"), "source": name})
    return runs


NOTE_KINDS = ("tie", "retry")


def drop_packer_code_gates(runs, packer):
    """(runs, notes): a code-only commit gate proves nothing for a commit that touches a packer input (PACKER(sha) -> paths):
    that commit needs the full home make check (GATECODE-Q1 (b))."""
    kept, notes, memo = [], [], {}
    for r in runs:
        if r.get("via") == "code gate":
            hit = memo.setdefault(r["rev"], packer(r["rev"]))
            if hit:
                notes.append(f"MJS job {r.get('job')} is a code-only commit gate at {r['rev'][:10]}, which touches a packer "
                             f"input ({', '.join(hit[:3])}): it needs the full make check; no pass")
                continue
        kept.append(r)
    return kept, notes


def evaluate(commits, runs, which="submitted"):
    """[(kind, sha, message)] for each code commit of COMMITS (code_commits()) that does not pass, from RUNS. Failures:
    late|missing|untimed; notes (never a FAIL, never a pass; NOTE_KINDS): `tie`, the earliest green run's time falls in the
    same whole second as the descendant's committer time (git's whole seconds cannot order them); `retry`, a late green run
    whose own SHA had an earlier job submitted in time (or in a tie) that abort_proof() shows ended before its check started."""
    code = [(sha, ct) for sha, ct, is_code in commits if is_code]
    green, aborted = {}, {}
    for r in runs:
        if r.get("aborted"):
            aborted.setdefault(r["rev"], []).append(r)
        elif r.get("exit") == 0:
            green.setdefault(r["rev"], []).append(r)
    out = []
    for i, (sha, _ct) in enumerate(code):
        own = green.get(sha, [])
        if not own:
            out.append(("missing", sha, f"{sha[:10]} changes make-check inputs but has no green `make check` at its own SHA"))
            continue
        if i + 1 == len(code):
            continue
        nxt, nct = code[i + 1]
        timed = [(job_time(r, which), r) for r in own if job_time(r, which) is not None]
        if not timed:
            out.append(("untimed", sha, f"{sha[:10]} has a green `make check` ({describe(own[0])}) but no recorded start time, "
                        f"so it cannot show it started before {nxt[:10]} was committed {stamp(nct)}"))
            continue
        t, r = min(timed, key=lambda x: x[0])
        sec = int(t // 1)                       # git's resolution: whole seconds
        if sec < nct:
            continue
        if sec == nct:
            out.append(("tie", sha, f"{sha[:10]}'s earliest green `make check` was {which} {stamp(t, True)} ({describe(r)}), "
                        f"in the same whole second as its first code descendant {nxt[:10]}'s commit {stamp(nct)}: git's "
                        "whole-second committer time cannot order them (no pass, no FAIL)"))
            continue
        early = sorted(((job_time(a, which), a) for a in aborted.get(sha, []) if job_time(a, which) is not None
                        and int(job_time(a, which) // 1) <= nct and job_time(a, which) < t), key=lambda x: x[0])
        if early:
            ta, a = early[0]
            out.append(("retry", sha, f"{sha[:10]}'s green `make check` was {which} {stamp(t, True)} ({describe(r)}), after its "
                        f"first code descendant {nxt[:10]} was committed {stamp(nct)}; an earlier job at the same SHA was "
                        f"{which} {stamp(ta, True)} ({describe(a)}) and ended before its check started (proof: "
                        f"{a['aborted']}): a retry at the exact SHA (no pass, no FAIL)"))
            continue
        out.append(("late", sha, f"{sha[:10]}'s earliest green `make check` was {which} {stamp(t, True)} ({describe(r)}), after "
                    f"its first code descendant {nxt[:10]} was committed {stamp(nct)}"))
    return out


def describe(r):
    parts = [f"MJS {r['job']}" if r.get("job") else None, r.get("source") if r.get("source") != "mjs" else None]
    times = [f"{k} {stamp(r[k])}" for k in ("submitted", "started") if isinstance(r.get(k), (int, float))]
    return "; ".join(x for x in parts + times if x) or "unrecorded"


def stamp(t, frac=False):
    """T as local time; FRAC adds tenths of a second (MJS times are fractional, git's whole seconds)."""
    out = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))
    return out + f".{int((t % 1) * 10)}" if frac else out


def default_snapshot(tree, task, *, writing=False):
    team = Path(tree) / ".team"
    stem = f"commitgate-{checksummary.task_stem(task)}"
    current = team / filenames.cap(stem, ".txt")
    if not writing and not current.exists():
        legacy = team / filenames.cap(stem, ".txt", limit=filenames.LEGACY_CAP)
        if legacy.is_file():
            return legacy
        if filenames.size(stem + ".txt") <= 255 and (team / (stem + ".txt")).is_file():
            return team / (stem + ".txt")
    return current


SNAPSHOT_VERSION = 2
MAX_LOG_BYTES = 4 << 20           # 4 MiB cap per job log in a --collect-only snapshot
MAX_SNAPSHOT_BYTES = 60 << 20     # 60 MiB cap for the whole snapshot (under reportlint_job's 64 MiB limit)
LOG_CHUNK_BYTES = 64 << 10
LOG_CUT_MARKER = "commitgate: log cut"


def _cut_marker(jid, omitted, total):
    return f"{LOG_CUT_MARKER}: job {jid}: {omitted} bytes omitted (of {total})\n"


def _tail_window(tail_chunks, tail_limit):
    raw = b"".join(tail_chunks)
    if len(raw) > tail_limit + 1:
        raw = raw[-(tail_limit + 1):]
    return raw


def cap_log_stream(stream, jid, max_bytes=MAX_LOG_BYTES):
    """Stream raw bytes from STREAM without holding a huge log in memory twice (or whole).
    At or under MAX_BYTES: returns (full_text, None).
    Over MAX_BYTES: keeps whole-line head and tail with ONE marker line between them,
    returning (cut_text, {'bytes': total, 'kept': kept, 'omitted': omitted})."""
    if max_bytes < 0:
        raise ValueError(f"max_bytes must be non-negative, got {max_bytes}")
    head_limit = max_bytes // 2
    tail_limit = max_bytes - head_limit
    buf = bytearray()
    head_raw = None
    tail_chunks = collections.deque()
    tail_len = 0
    total = 0

    def push_tail(data):
        nonlocal tail_len
        if not data or tail_limit <= 0:
            return
        tail_chunks.append(data)
        tail_len += len(data)
        keep = tail_limit + 1
        while len(tail_chunks) > 1 and tail_len - len(tail_chunks[0]) >= keep:
            tail_len -= len(tail_chunks.popleft())

    while True:
        chunk = stream.read(LOG_CHUNK_BYTES)
        if not chunk:
            break
        total += len(chunk)
        if head_raw is None:
            buf.extend(chunk)
            if total > max_bytes:
                head_raw = bytes(buf[:head_limit])
                push_tail(bytes(buf[-(tail_limit + 1):]) if tail_limit > 0 else b"")
                buf.clear()
        else:
            push_tail(chunk)

    if head_raw is None:
        return buf.decode("utf-8", errors="replace"), None

    head_nl = head_raw.rfind(b"\n")
    head_bytes = head_raw[:head_nl + 1] if head_nl >= 0 else b""

    tail_raw = _tail_window(tail_chunks, tail_limit)
    if not tail_raw or tail_limit <= 0:
        tail_bytes = b""
    elif len(tail_raw) == tail_limit + 1 and tail_raw[0:1] == b"\n":
        tail_bytes = tail_raw[1:]
    else:
        tail_nl = tail_raw.find(b"\n")
        tail_bytes = tail_raw[tail_nl + 1:] if tail_nl >= 0 else b""

    def make_marker():
        omitted = total - len(head_bytes) - len(tail_bytes)
        return omitted, _cut_marker(jid, omitted, total).encode("utf-8")

    omitted, marker_bytes = make_marker()
    while len(head_bytes) + len(marker_bytes) + len(tail_bytes) > max_bytes and (head_bytes or tail_bytes):
        if len(head_bytes) >= len(tail_bytes) and head_bytes:
            prev_nl = head_bytes.rfind(b"\n", 0, len(head_bytes) - 1)
            head_bytes = head_bytes[:prev_nl + 1] if prev_nl >= 0 else b""
        elif tail_bytes:
            nxt_nl = tail_bytes.find(b"\n")
            tail_bytes = tail_bytes[nxt_nl + 1:] if nxt_nl >= 0 else b""
        omitted, marker_bytes = make_marker()

    kept = len(head_bytes) + len(tail_bytes)
    text = (head_bytes + marker_bytes + tail_bytes).decode("utf-8", errors="replace")
    return text, {"bytes": total, "kept": kept, "omitted": omitted}


def stream_mjs_log(jid, max_bytes=MAX_LOG_BYTES, timeout=120):
    """Stream `mjs logs JID` without holding a huge log in memory. Fails closed on non-zero exit or timeout."""
    cmd = [*checksummary.mjs_client(), "logs", str(jid)]
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL)
    deadline = time.monotonic() + timeout

    class _TimedReader:
        def read(self, n):
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                proc.kill()
                proc.wait()
                raise subprocess.TimeoutExpired(cmd, timeout)
            ready, _, _ = select.select([proc.stdout], [], [], remaining)
            if not ready:
                proc.kill()
                proc.wait()
                raise subprocess.TimeoutExpired(cmd, timeout)
            return os.read(proc.stdout.fileno(), n)

    try:
        text, cut_info = cap_log_stream(_TimedReader(), jid, max_bytes=max_bytes)
        rc = proc.wait(timeout=max(0.1, deadline - time.monotonic()))
    except BaseException:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        raise
    finally:
        if proc.stdout is not None:
            proc.stdout.close()
    if rc != 0:
        raise RuntimeError(f"mjs logs {jid} exited {rc}")
    return text, cut_info


def collect(tree, base, tip, task, jobs, logs=None, *, max_log_bytes=None):
    """The raw evidence snapshot (host side, MJS client calls only): candidate job records, their logs, the task's records."""
    cap = MAX_LOG_BYTES if max_log_bytes is None else max_log_bytes
    revs = range_revs(tree, base, tip)
    cache = {}

    def fetch_log(jid):
        key = str(jid)
        if key not in cache:
            if logs is None:
                cache[key] = stream_mjs_log(key, max_bytes=cap)
            else:
                raw = logs(jid)
                data = raw if isinstance(raw, bytes) else (raw or "").encode("utf-8")
                cache[key] = cap_log_stream(io.BytesIO(data), key, max_bytes=cap)
        return cache[key]

    cand = candidates(jobs, revs, ("done", "failed"))
    texts = {}
    if task:
        record_plans(tree, task, set(reportaudit.git(tree, "rev-list", f"{base}..{tip}").split()), jobs, fetch_log)
        for p in checksummary.retained_files(tree, task):
            texts[checksummary.rel(tree, p)] = Path(p).read_text(errors="replace")
    # the job each retained record names (`# mjs job:`), whatever its command: the evaluation times the record from it
    # (m7-h6gate1, cause 3); a record naming a job the client does not list stays untimed
    by_id, have = {str(j.get("id")): j for j in jobs}, {str(j.get("id")) for j in cand}
    for name, text in texts.items():
        jid = checksummary.parse_output(name, text, tree, None).get("mjs_job")
        if jid and str(jid) in by_id and str(jid) not in have:
            cand.append(by_id[str(jid)])
            have.add(str(jid))
    collected_logs = {}
    cut = {}
    for j in cand:
        jid = str(j.get("id"))
        text, cut_info = fetch_log(jid)
        collected_logs[jid] = text
        if cut_info is not None:
            cut[jid] = cut_info
    return {"version": SNAPSHOT_VERSION, "task": task, "range": f"{base}..{tip}", "collected": time.time(), "jobs": cand,
            "logs": collected_logs, "cut": cut, "records": texts}


def record_plans(tree, task, revs, jobs, logs):
    """m7-gaterecords1 (retro 2026-12-13 #2): collection writes the per-section checksummary records. Every gate plan of TASK
    in TREE's `.team/gate-plans/` (tools/mjs/gate.py writes one per gate) at a revision of REVS (merges too): each finished MJS half's
    sections are recorded (checksummary.record_gate; a section of a job that did not pass with no result of its own is
    recorded failed closed; a log without the half's exact plan line records nothing: m7-gaterecords1fix1; a cut log records
    nothing: m7-gatecut20a), oldest
    submission first, so a later gate's record replaces an earlier one and an earlier never replaces a later revision's.
    One `commitgate: recorded|not recorded ...` line per check."""
    sys.path.insert(0, str(Path(__file__).resolve().parent / "mjs"))
    import gateplan  # noqa: PLC0415
    stem = checksummary.task_stem(task)
    by_id = {str(j.get("id")): j for j in jobs if isinstance(j, dict)}
    work = []
    for p in sorted((Path(tree) / ".team" / "gate-plans").glob("*.json")):
        try:
            rec = gateplan.load(p)
        except (OSError, ValueError):
            continue
        if checksummary.task_stem(str(rec.get("task") or "")) != stem or rec.get("rev") not in revs:
            continue
        for h in rec.get("halves") or []:
            if not h.get("host") and h.get("job"):
                work.append((str(h["job"]), rec, h))
    for jid, rec, h in sorted(work, key=lambda w: w[0]):
        job = by_id.get(jid)
        if job is None or (job.get("key") is not None and not gateplan.key_matches(job.get("key"), h.get("key"))):
            print(f"commitgate: not recorded: {rec['kind']} gate {h.get('half')} half {jid}: no MJS record with the plan's key")
            continue
        raw = logs(jid)
        if isinstance(raw, tuple):
            log_text, cut_info = raw
        else:
            log_text, cut_info = raw or "", None
        if cut_info is not None:
            for check in h.get("checks") or []:
                print(f"commitgate: not recorded: {check} ({rec['kind']} gate {h.get('half')} half {jid}): "
                      "not proven: log cut")
            continue
        want = gateplan.header(rec.get("plan"), rec.get("task"), rec.get("kind"), rec["rev"], h.get("half"))
        for check, rc, text in checksummary.record_gate(tree, task, job, log_text or "", rec["rev"], h.get("checks") or [],
                                                        header=want):
            word = "recorded" if rc is not None else "not recorded"
            print(f"commitgate: {word}: {check} ({rec['kind']} gate {h.get('half')} half {jid}): "
                  f"{text.splitlines()[-1] if text else ''}")


def load_snapshot(path, revs, tree=".", task=None, packer=None):
    """(runs, notes) evaluated from a --collect-only snapshot at REVS. An older snapshot of pre-evaluated runs is refused.
    An older v2 snapshot without `cut` reads as before. PACKER(sha) -> the packer inputs the commit touches (default
    packer_commit; drop_packer_code_gates)."""
    packer = packer or packer_commit
    data = json.loads(Path(path).read_text())
    if not isinstance(data, dict) or data.get("version") != SNAPSHOT_VERSION or not isinstance(data.get("jobs"), list):
        raise ValueError("not a raw evidence snapshot (version 2); collect it again with `tools/commitgate.py --range "
                         "BASE..TIP --task ID --collect-only`")
    logs = data.get("logs")
    if logs is None:
        logs = {}
    if not isinstance(logs, dict) or not all(isinstance(k, str) and isinstance(v, str) for k, v in logs.items()):
        raise ValueError("invalid `logs` field in snapshot")
    raw_cut = data.get("cut")
    if raw_cut is None:
        cut = {}
    elif isinstance(raw_cut, dict) and all(isinstance(k, str) for k in raw_cut):
        cut = dict(raw_cut)
    elif isinstance(raw_cut, list) and all(isinstance(k, str) for k in raw_cut):
        cut = {k: None for k in raw_cut}
    else:
        raise ValueError("invalid `cut` field in snapshot")
    records = data.get("records")
    if records is None:
        records = {}
    if not isinstance(records, dict) or not all(isinstance(k, str) and isinstance(v, str) for k, v in records.items()):
        raise ValueError("invalid `records` field in snapshot")
    jobs = [j for j in data["jobs"] if isinstance(j, dict)]
    runs, notes = job_runs(jobs, revs, lambda jid: logs.get(str(jid), ""), cut=cut)
    runs, dropped = drop_packer_code_gates(runs, packer)
    runs += record_runs(tree, task, revs, {j.get("id"): j for j in jobs}, records)
    return runs, notes + dropped


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--range", required=True, metavar="BASE..TIP")
    ap.add_argument("--tree", default=".")
    ap.add_argument("--task", help="servbot task id: its checksummary records count, and --collect-only's default path")
    ap.add_argument("--jobs", metavar="FILE", help="evaluate a --collect-only snapshot (run this as an MJS job)")
    ap.add_argument("--collect-only", "--save", dest="collect", nargs="?", const="", metavar="FILE",
                    help="host side: write the raw evidence snapshot and evaluate nothing")
    ap.add_argument("--time", choices=("submitted", "started"), default="submitted")
    a = ap.parse_args(argv)
    if ".." not in a.range:
        ap.error("--range takes BASE..TIP")
    if a.collect is not None and a.jobs:
        ap.error("--collect-only collects; --jobs evaluates: one at a time")
    if a.collect is None and not a.jobs:
        print("commitgate: no --jobs snapshot: evaluation reads one (collect it on the host with --collect-only, then run "
              "`--jobs FILE` as an MJS job); no verdict", file=sys.stderr)
        return 2
    if a.collect == "" and not a.task:
        ap.error("--collect-only without FILE needs --task")
    tree = Path(a.tree).resolve()
    base, tip = a.range.split("..", 1)
    try:
        base, tip = (reportaudit.git(tree, "rev-parse", "--verify", x + "^{commit}").strip() for x in (base, tip or "HEAD"))
    except (ValueError, subprocess.SubprocessError) as error:
        print(f"commitgate: {error}", file=sys.stderr)
        return 2
    if a.collect is not None:
        jobs = mjs_jobs()
        if jobs is None:
            print("commitgate: no MJS client could be read: nothing collected", file=sys.stderr)
            return 2
        try:
            snap = collect(tree, base, tip, a.task, jobs)
        except (ValueError, RuntimeError, OSError, subprocess.SubprocessError) as error:
            print(f"commitgate: {error}", file=sys.stderr)
            return 2
        path = Path(a.collect) if a.collect else default_snapshot(tree, a.task, writing=True)
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("w", encoding="utf-8") as fh:
            json.dump(snap, fh, indent=1)
            fh.write("\n")
        size = path.stat().st_size
        cut_note = f", {len(snap['cut'])} cut" if snap.get("cut") else ""
        print(f"commitgate: collected {len(snap['jobs'])} job record(s), {len(snap['logs'])} log(s){cut_note}, "
              f"{len(snap['records'])} record(s) ({size} bytes) for {base[:10]}..{tip[:10]} to {path}; no verdict here: "
              f"evaluate with `--jobs {path}` in an MJS job (or reportlint [H6])")
        if size > MAX_SNAPSHOT_BYTES:
            largest = sorted(((len(text.encode("utf-8")), jid) for jid, text in snap["logs"].items()),
                             key=lambda pair: (-pair[0], pair[1]))[:5]
            top = ", ".join(f"{jid} ({n} bytes)" for n, jid in largest) if largest else "(none)"
            print(f"commitgate: snapshot {path} is {size} bytes, over the {MAX_SNAPSHOT_BYTES}-byte limit; "
                  f"largest logs: {top}", file=sys.stderr)
            return 1
        return 0
    try:
        commits = code_commits(tree, base, tip)        # classification (covered()): evaluation only, in the MJS job
    except (ValueError, subprocess.SubprocessError) as error:
        print(f"commitgate: {error}", file=sys.stderr)
        return 2
    revs = {sha for sha, _ct, _c in commits}
    try:
        runs, notes = load_snapshot(a.jobs, revs, tree, a.task)
    except (ValueError, OSError) as error:
        print(f"commitgate: snapshot {a.jobs}: {error}", file=sys.stderr)
        return 2
    found = evaluate(commits, runs, a.time)
    fails = [f for f in found if f[0] not in NOTE_KINDS]
    for kind, _sha, msg in fails:
        print(f"commitgate: FAIL {kind}: {msg}")
    for kind, _sha, msg in found:
        if kind in NOTE_KINDS:
            print(f"commitgate: note {kind}: {msg}")
    for n in notes:
        print(f"commitgate: note: {n}")
    ncode = sum(1 for c in commits if c[2])
    count = lambda k: sum(1 for f in found if f[0] == k)
    njobs = len({r["job"] for r in runs if r.get("source") == "mjs" and r.get("job") and not r.get("aborted")})
    nrec = sum(1 for r in runs if r.get("source") != "mjs")
    print(f"commitgate: {ncode} code commit(s) in {base[:10]}..{tip[:10]} ({len(commits) - ncode} documents-only exempt): "
          f"{ncode - len(found)} pass, {len(fails)} fail ({count('late')} late, {count('missing')} missing, "
          f"{count('untimed')} untimed), {count('tie')} tie, {count('retry')} retry; evidence: {njobs} MJS job(s), "
          f"{nrec} record(s); start = {a.time}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
