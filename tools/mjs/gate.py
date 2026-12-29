#!/usr/bin/env python3
"""Build and submit a lane's standard gate job to MJS (m7-slmjs1; session-log review 2026-12-07 item 1d).

    .venv/bin/python tools/mjs/gate.py --task ID --kind commit|tip|final [--base BASE] [--rev REV] [--also CMD]... [--dry-run]

One command instead of a hand-built `tools/mjs/run.py` line (1,845 of those in a week, 109 jobs dead within 60 s from broken
commands). It submits the committed REV (default HEAD) through `tools/mjs/run.py REV --game-data -d` with honest sizes, a
`--key` that names task, kind, revision and a digest of the job script (the same plan at the same revision is the same job; a
changed BASE, `--also` or other-tip list is a new key, since MJS refuses one key with another command: `KeyConflict`;
m7-slmjs1fix1), and one bash script that runs
each check in order, keeps going after a failure and prints one `gate: <check>: PASS|WARN|FAIL (exit N)` line per check and a last
`gate: N/M passed` line; the job exits non-zero when any check failed.

Kinds (quick checks first, the long suites last: the 2026-12-01 evidence rule):
  commit  `make check` (configure, ninja, byte-compare; -c 4 -m 8G -t 15m), on the code-only route when it can (below), and
          `tab-split guard` (the scan of tests/test_gitrec_guard.py, about a second) when REV has that file. When REV is a merge:
          `mergeloss` (tools/mergeloss.py --commit REV: what a parent added and the result lacks; m7-mergeguard20a).
          Submit it and keep working: do not park on it.
  tip     commit + `make pc-check`, `make hygiene`, `git diff --check BASE REV`, `claimslint --range BASE..REV --task ID`,
          `mergeloss --range BASE..REV` (without the merges the integration branch brought in), `branchclash` against the integration branch and the other open lane branches (their SHAs are published to the
          mirror first and fetched in the job: a job clone holds only its own revision), the changed `tests/test_*.py` files
          present at REV with pytest (a deleted test file is left out), the function tests' objects compiled (no link, no run) when the
          range touches a file of FUNCTEST_INPUTS, `vk compile` (`make pc-vk-compile`: the Vulkan renderer, its shaders and its
          tests' C programs compiled with MML_VK=1, nothing run; m7-gatevk20a) when the range touches what that compiles
          (vk_needed; in `final` too), and `make mergetests-range BASE=BASE` when the range touches `config/` or `tests/`
          ([C7]); -c 4 -m 12G -t 90m (40m timed out on a farm host once the plain route could leave home, m7-dualpath1), or
          -c 8 -m 16G -t 150m when that selection holds LARGE_FROM test files or more or cannot be counted (tip_size; a
          `gate: size:` line says which and why; m7-gatecarry20a).
  final   tip + `make pc-test` and `make pc-san-test` (-c 8 -m 16G -t 4h as one home job; on the split route below their parts
          spread over the halves, m7-homeshrink1).
`--also CMD` appends a brief's own check (runs after the kind's quick checks, before the long suites). Its `--brief PATH`
with a host path is staged into the job (stage_briefs; docs/mjs.md, "Gate jobs").
`make expected` (the original objects in expected/) runs once per job, as its own check right before the first check that reads
expected/ (pytest, formlint, demotecheck, diff.py, ...: NEEDS_EXPECTED); a job with none of them does not build it (m7-gatexp1). `--dry-run` prints the
run.py command line and the job script and submits nothing (no publication either). `--priority N` passes MJS's priority.

Routing (m7-gatecode1): a tip or final gate whose REV has a code-only snapshot (its own, or the split snapshot of its split
digest: tools/mjs/codesnap.py) runs as two jobs. The CODE half (`run.py --code-portable`, m7-gatefarm2: a real `--portable`
job whose staged inputs are a git bundle of REV and the compared tips, the submodule archives, a native tool closure and the
verified snapshot, tools/mjs/portable_code.py; no /mjs path and no image, so MJS may place it on the farm) builds the code graph and runs the checks that read only code: `make pc-check`, `git diff --check`,
claimslint, mergeloss, branchclash and the pytest files `config/gate_pytest.tsv` classes `farm`. The HOME half
(`--game-data`) keeps everything that reads disc data, LOGO or is not classified: `make check` whole (byte-identical rebuild
incl. the archives, disc verify, -G tripwire, absrefs census), `make hygiene` in a tip gate (code-only since m7-homeshrink1, but
its lint_accepted.py load needs the reviewer verdict files, published only to image jobs), the other pytest files, `make mergetests-range`, every `--also`
command and, for `final`, only pc-san-test's disc part (`make pc-san` + `tools/mjs/sanparts.py disc`). A FINAL gate's third
half, SUITE (`run.py --code-only`: an image job on the code-only snapshot, which MJS may place off the home hosts; -c 8 -m 16G
-t 3h), runs `make hygiene` and the rest of `make pc-test` and `make pc-san-test` as tools/mjs/tip_test.py splits them (`routed`): `make pc`,
the runtime programs, pc_cardtest, `make pc-san`, `sanparts.py code`, and both suites' function batches inside the job
(`functest_farm.py --local`, plain and `--san`: a job never submits children, so gate.py stays a submit-and-return tool).
Without a snapshot, or with `--route home`, one home job runs everything (a `gate: route:` line says why).
Since m7-dualpath1 (user 2026-12-13) that split is OPTIONAL, not default: `--route split` (alias `auto`) asks for it. The default
`--route plain` submits every gate kind as one `--game-data` job (the full `make check` in a commit gate), which MJS may place
on the farm: the job's entry finds the disc and the tools on the home share or the farm's copy (docs/mjs.md, "Data paths").
A COMMIT gate (GATECODE-Q1 (b), user 2026-12-09) is one code-only job of `make check`'s code parts (the 45 code payloads, gprobe,
absrefs, functest_names, dataclash, dualentry; `--also` commands in a home half) unless the commit touches a packer input
(`PACKER_INPUTS`, LOGO's headers) or no snapshot matches: then the full home `make check` as before. The tab-split guard runs in
whichever job holds make check's parts.

Plans (m7-gatecode1fix1): before submitting, the gate writes a plan (`.team/gate-plans/*.json`; tools/mjs/gateplan.py): task,
kind, revision, plan id and each half's key, filled with each job ID as it is submitted, `complete` after the last. Every job
prints the plan's `gate: plan ...` line first. `gate.py --verdict PLAN` is PASS only when every half of that plan finished with
its own job, key, plan line and all its checks passed; a missing or repeated half, another revision or plan, or a partial
submission is FAIL or no verdict.
`--verdict PLAN` then records each finished half's sections as the task's checksummary records (checksummary.record_gate,
m7-gaterecords1; `--no-record` skips it).

Prints the MJS job id (`gate: job ID`), the waiter line and the `tools/checksummary.py record` lines to paste once the job is
finished. Exit 0 on a submit, 2 on a usage error or a failed submit (the plan then stays incomplete).
"""
import argparse
import ast
from contextlib import redirect_stdout
import fcntl
import hashlib
import io
import re
import shlex
import subprocess
import sys
import tempfile
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gitrec  # noqa: E402
import rangebase  # noqa: E402

# honest -t per kind (jobs are killed at -t; MJS starts a -c <= 4 job with -t <= 15m ahead of same-priority jobs): a commit gate
# ran 147-155 s (MJS 261209-094132-e8ff3f, 261209-095008-1fd4e4), a tip gate's home half 923-1,044 s (261209-095053-ce6a36,
# 261209-095110-70d1df), its code half 346 s (261209-095055-299ef9); the final gate's suites take hours
SIZES = {"commit": ("4", "8G", "15m"), "tip": ("4", "12G", "90m"), "final": ("8", "16G", "4h")}
# m7-gatecarry20a: a tip gate whose merge tests are many. Of the 163 tip gates with that step in the 48 h before 2026-12-25 18:00,
# the 108 with fewer than 100 selected files took at most 61 min; of the 55 with 100 or more 17 took 60 min or longer, and those killed
# at 90 min had 246 to 286 (MJS 261225-144145-fb7c9f, 261225-100702-712acc, 261223-222222-c3c4af). 150m: the tip's and BASE's run of the
# selection each to MERGETESTS_CAP, and an hour for the other checks; the selection's peak was 12,240 MiB of 16G (261225-161333-aa1eee)
TIP_LARGE = ("8", "16G", "150m")
LARGE_FROM = 100
MERGETESTS_CAP = 2700  # seconds; the merge-test selection's cap inside a gate job (m7-dualpath1fix1)
PY = ".venv/bin/python"
# m7-sigintflake1: the full output to a file; the traceback lines of a new failure (`mergetests| `, tools/orch/mergetests.py
# print_tracebacks) are kept whole, then the last 30 other lines as before; the status is make's
OLD_MERGETESTS_KEEP = ('>"${TMPDIR:-/tmp}/gate-mergetests.log" 2>&1; rc=$?; grep -E "^mergetests\\| " "${TMPDIR:-/tmp}/gate-mergetests.log" '
                   '| head -n 1200 || true; { grep -v -E "^mergetests\\| " "${TMPDIR:-/tmp}/gate-mergetests.log" || true; } | tail -n 30; '
                   'exit $rc')
MERGETESTS_KEEP = ('>"${TMPDIR:-/tmp}/gate-mergetests.log" 2>&1; rc=$?; '
                   "awk '/^mergetests\\| / {print; next} {tail[n++ % 30]=$0} "
                   "END {for(i=(n>30?n-30:0);i<n;i++) print tail[i%30]}' "
                   '"${TMPDIR:-/tmp}/gate-mergetests.log" || exit 2; exit $rc')
WAKE = "/home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py"
# the full output goes to a file; the summary line checksummary reads (`make check: all N files byte-identical`) is printed first, then the
# tail without it (a plain `| tail` cut that line: 40 lines of absrefs notes follow it; job 261208-144308-1eac98), the status is make's
MAKE_CHECK = ('f="${TMPDIR:-/tmp}/gate-make-check.log"; make check >"$f" 2>&1; rc=$?; grep -E "^make check: all [0-9]+ files" "$f"; '
              'tail -n 30 "$f" | grep -v -E "^make check: all [0-9]+ files"; exit $rc')


def git(*args, check=True):
    r = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise SystemExit(f"gate: git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip() if r.returncode == 0 else None


def slug(task):
    """`mml-m7-x-r1`, `m7-x-r1` or `m7-x r1` -> `m7-x-r1` (key and name safe), via claimslint.task_key."""
    import claimslint
    key = claimslint.task_key(task)
    if key is None:
        raise SystemExit(f"gate: --task {task}: want mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN'")
    return key.replace(" ", "-")


def changed(base, rev):
    """Every path the range touches, deletions included (the mergetests trigger); a renamed file is both its names, as in deleted()
    (with git's rename detection the old name, which an include may still use, was never seen; m7-gatevk20afix1)."""
    return [p for p in (git("diff", "--no-renames", "--name-only", rangebase.comparison_base(ROOT, base, rev), rev) or "").splitlines() if p]


def deleted(base, rev):
    """The paths the range deletes (not at REV: never handed to pytest; m7-slmjs1fix1)."""
    return [p for p in (git("diff", "--no-renames", "--name-only", "--diff-filter=D", rangebase.comparison_base(ROOT, base, rev), rev) or "").splitlines() if p]


def other_tips(current):
    """[(name, sha)] of the integration branch and every other open lane branch present here (branchclash's list)."""
    import branchclash
    from branches import integration_branch
    names = [integration_branch()] + [b for b in branchclash.OPEN_BRANCHES if b != current]
    out = []
    for n in dict.fromkeys(names):
        sha = git("rev-parse", "--verify", "-q", f"refs/heads/{n}^{{commit}}", check=False)
        if sha:
            out.append((n, sha))
    if out and out[0][0] != names[0]:
        raise SystemExit("gate: GAP: missing integration ref")
    return out


# an `--also` command that runs tools/namepreflight.py itself (main() refuses it: namepreflight_job.py is its MJS route)
NAMEPREFLIGHT = re.compile(r"(?:^|[\s/;&|(])namepreflight\.py(?=[\s;&|)]|$)")


# a bare `tools/X.py` / `./tools/X.py` as a stage's first word (the tools' `env python3` shebang starts system Python: exit 126)
# an unquoted `<` or `>` ends the word too (`tools/x.py>out`, `tools/x.py<in`, `tools/x.py>>log`; gatepy2 review P2)
BARE_TOOL = re.compile(r"(?:\./)?tools/[\w./-]+\.py(?=[ \t\n|&;<>]|$)")
# unquoted text the stage scanner does not follow (subshells, groups, command and process substitution, here-docs, comments,
# ANSI-C `$'...'` quoting with its `\'` escapes): a command holding one is rewritten only up to it, the rest is left verbatim
# (m7-gatepy2)
UNPARSED = ("(", ")", "{", "}", "`", "<<", "#", "$'")
# inside "...": a command substitution (`$(`, a backtick) or a `${...}` expansion opens its own quoting context, whose quotes the
# double-quote scan would mistake for the end of the string (`"$(printf '%s' "a|tools/x.py b")"`; gatepy2 review P2): the
# scan stops there like at UNPARSED, so nothing from that point on is rewritten (m7-gatepy2fix1)
QUOTED_UNPARSED = ("$(", "${", "`")


def stage_starts(cmd):
    """The offsets in CMD where a pipeline or list stage's first word begins: offset 0 and after each unquoted `|`, `|&`, `||`,
    `&&`, `&`, `;` or newline (redirects such as `2>&1`, `&>` and `>|` are not separators). Quotes ('...', "...") and backslash escapes
    are skipped whole, so a separator inside an argument never starts a stage. The scan stops at the first unquoted construct of
    UNPARSED, a QUOTED_UNPARSED one inside "..." or an unterminated quote: no stage after it is returned, which leaves those
    stages unchanged (conservative)."""
    starts, i, n = [0], 0, len(cmd)
    while i < n:
        c = cmd[i]
        if c == "\\":
            i += 2
            continue
        if c in "'\"":
            j = cmd.find(c, i + 1) if c == "'" else i + 1
            if c == '"':
                while j < n and cmd[j] != '"' and not cmd.startswith(QUOTED_UNPARSED, j):
                    j += 2 if cmd[j] == "\\" else 1
            if j < 0 or j >= n or cmd[j] != c:
                break
            i = j + 1
            continue
        if any(cmd.startswith(u, i) for u in UNPARSED):
            break
        redirect = i and cmd[i - 1] in "<>" or cmd.startswith("&>", i)  # 2>&1, >&2, >|, &>: not separators
        if c in ";\n" or (c in "|&" and not redirect):
            i += 2 if cmd.startswith(("||", "|&", "&&", ";;"), i) else 1
            starts.append(i)
            continue
        i += 1
    return starts


def pair(also):
    """An `--also` item: a command (its own check name) or a (check name, command) pair from stage_briefs(). Each stage whose
    first word is a bare `tools/X.py` / `./tools/X.py` gets the project interpreter in front (m7-gatepy1; every stage of a
    pipe or list since m7-gatepy2); other stages, quoted text and an already-prefixed `.venv/bin/python ...` stay as they are.
    The check name stays as submitted."""
    name, cmd = (also, also) if isinstance(also, str) else also
    for at in reversed(stage_starts(cmd)):
        lead = len(cmd[at:]) - len(cmd[at:].lstrip(" \t"))
        if BARE_TOOL.match(cmd, at + lead):
            cmd = f"{cmd[:at + lead]}{PY} {cmd[at + lead:]}"
    return name, cmd


GITREC_GUARD = "tests/test_gitrec_guard.py"
# m7-toolfix20afix1: the guard's scan of the whole tree without pytest (a commit gate has no BASE or file list, and pytest would
# bring `make expected` along); it prints each finding and exits 1 on any
GUARD_STEP = ("tab-split guard", f"{PY} -c 'import sys; sys.path.insert(0, \"tests\"); import test_gitrec_guard as g; "
              "bad = g.findings(g.scan(g.ROOT), g.ALLOWED); print(*bad or [\"tab-split guard: clean\"], sep=\"\\n\"); sys.exit(bool(bad))'")


def has_guard(rev):
    """True when REV holds the guard (a lane that has not merged it yet has none to run)."""
    return bool(git("ls-tree", "--name-only", rev, "--", GITREC_GUARD, check=False))


MERGELOSS = "tools/mergeloss.py"


def has_mergeloss(rev):
    """True when REV holds tools/mergeloss.py (main() says so when it does not: its merges are then not read)."""
    return bool(git("ls-tree", "--name-only", rev, "--", MERGELOSS, check=False))


def is_merge(rev):
    return bool(git("rev-parse", "--verify", "-q", f"{rev}^2", check=False))


def merge_step(rev):
    """The commit gate's check of the merge commit REV (m7-mergeguard20a). commitgate leaves merges out, so a red one is repaired by
    a later commit that puts the lines back or gives the reason; the tip gate reads the whole range."""
    return "mergeloss", f"{PY} {MERGELOSS} --commit {rev}"


# m7-mergeguard20a: a range that touches one of these can break the compile of the function tests, which no quick check builds (merge
# 8934d0bccb: only the 30 minute pc-test failed). Objects only: no link, no run.
FUNCTEST_INPUTS = re.compile(r"src/pc/runtime/hooks\.[^/]+|include/pc_hooks\.h|src/pc/game/pc_main\.c|tools/pc/configure_pc\.py")
FUNCTEST_STEP = ("functest objects", f"{PY} tools/pc/functest_mjs.py --prepare-checkout && {PY} tools/pc/configure_pc.py && "
                 "ninja -f build/pc/build.ninja -t inputs build/pc/pc_functest | grep -E '^build/pc/obj/src/pc/functest/.*[.]o$' | "
                 'xargs ninja -f build/pc/build.ninja -j"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))" 2>&1 | tail -n 40')


# m7-gatevk20a: without MML_VK=1 the renderer's files are empty translation units and its tests are skipped, so no other check
# compiles them (mml1-2.0 at e1ccf0837a held a test program that did not compile). `make pc-vk-compile` compiles the renderer,
# its shaders and every C program of its tests with the test's own build function; it runs nothing and leaves build/pc as the
# ordinary build (tools/pc/vk_compile.py). Only for a range that touches what it compiles; a tree that cannot be read: it runs.
VK_STEP = ("vk compile", "make pc-vk-compile 2>&1 | tail -n 60")
VK_TARGET = "pc-vk-compile"
# m7-wingate20a: cross-compile and link the Windows PC port with MML_VK=1 (release pc_game.exe among the programs; runs nothing
# on Windows; tools/pc/win/win_compile.py). Only when the range touches a Windows build input; left out with a note otherwise.
WIN_STEP = ("windows build", "make pc-win-compile 2>&1 | tail -n 60")
WIN_TARGET = "pc-win-compile"


def has_make_target(rev, target, label, show=None):
    """True when REV's Makefile defines TARGET, or when Makefile cannot be read (fail closed:
    an unreadable Makefile is no reason to leave the step out). Mirrors has_guard(rev) / has_mergeloss(rev)."""
    text = (show or (lambda r: git("show", f"{r}:Makefile", check=False)))(rev)
    if text is None:
        print(f"gate: {label}: cannot read {rev[:10]}'s Makefile; the step runs", file=sys.stderr)
        return True
    unfolded = re.sub(r"\\\r?\n[ \t]*", " ", text)
    for raw in unfolded.splitlines():
        if not raw or raw[0] in "\t#":
            continue
        line = raw.split("#", 1)[0]
        colon = line.find(":")
        if colon <= 0 or line[colon:colon + 2] == ":=" or line[colon:colon + 3] == "::=":
            continue
        before = line[:colon]
        if "=" in before:
            continue
        if target in before.split():
            return True
    return False


def has_vk_target(rev, show=None):
    return has_make_target(rev, VK_TARGET, "vk compile", show=show)


def has_win_target(rev, show=None):
    return has_make_target(rev, WIN_TARGET, "windows build", show=show)


def vk_omitted_note(rev):
    return f"gate: note: vk compile left out ({rev[:10]}'s Makefile has no {VK_TARGET} target)"


def win_omitted_note(rev):
    return f"gate: note: windows build left out ({rev[:10]}'s Makefile has no {WIN_TARGET} target)"


def win_not_needed_note():
    return "gate: note: windows build left out (range touches no Windows build input)"
# the kept kits the script names (`VAR=NAME ... make pc-vk-compile`) and the options of run.py that stage them
KIT_OPTIONS = (("--vk-kit", re.compile(r"\bMML_VK_KIT_NAME=(tools-vkkit-[0-9a-f]{16}) ")),
               ("--fsr-kit", re.compile(r"\bMML_FSR_KIT_NAME=(tools-fsrkit-[0-9a-f]{16}) ")))


def vk_kit(rev, show=None, store=None):
    """The kept Vulkan kit's name for REV's tools/tools.lock when the store holds it (tools/pc/vk_sdk.py keep; docs/mjs.md,
    "The kept Vulkan kit"), else None: the job then downloads and builds the kit, or is red without a network."""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import vk_sdk
    text = (show or (lambda r: git("show", f"{r}:tools/tools.lock", check=False)))(rev)
    if not text:
        return None
    try:
        return vk_sdk.kept_in_store(text, store)
    except vk_sdk.Problem as e:
        print(f"gate: vk compile: no kept kit looked up ({e}); the job downloads and builds it", file=sys.stderr)
        return None


def fsr_kit(rev, store=None):
    """The same for AMD's FSR kit (tools/pc/fsr_kept.py): REV's own script names it, run in an unpacked copy of REV's tools/pc."""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import fsr_kept
    import vk_sdk
    with tempfile.TemporaryDirectory(prefix="gate-fsr-") as tmp:
        try:
            tar = subprocess.run(["git", "archive", "--format=tar", rev, "--", "tools/pc", "tools/tools.lock"], cwd=ROOT, capture_output=True)
            if tar.returncode != 0:
                raise vk_sdk.Problem(tar.stderr.decode(errors="replace").strip()[:200])
            subprocess.run(["tar", "-x", "-C", tmp], input=tar.stdout, check=True, capture_output=True)
            return fsr_kept.kept_in_store(tmp, store)
        except (vk_sdk.Problem, OSError, subprocess.CalledProcessError) as e:
            print(f"gate: vk compile: no kept FSR kit looked up ({e}); the job downloads and builds it", file=sys.stderr)
            return None


def vk_step(rev, kit=None, fsr=None):
    """VK_STEP for REV, naming each kept kit there is: the names are in the job's script, so the plan's key and run.py's
    `--vk-kit` and `--fsr-kit` (run_argv) follow them."""
    names = (("MML_VK_KIT_NAME", (kit or vk_kit)(rev)), ("MML_FSR_KIT_NAME", (fsr or fsr_kit)(rev)))
    return (VK_STEP[0], "".join(f"{var}={name} " for var, name in names if name) + VK_STEP[1])


def vk_needed(files, base, rev, touched=None):
    """True when the range's changed FILES can break what only the Vulkan build compiles (vk_compile.touched: the static
    paths, or an input of the census at BASE, at REV or, in a range that merged the integration branch, at the commit its files
    are compared with). Unsure (a revision that cannot be read, a range that cannot be compared) is True, and said."""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import vk_compile
    try:
        compared = rangebase.comparison_base(ROOT, base, rev) if base and any(map(vk_compile.CANDIDATE.fullmatch, files)) else None
        return bool((touched or vk_compile.touched)(files, [r for r in dict.fromkeys((base, compared, rev)) if r], ROOT))
    except (vk_compile.Unsure, subprocess.CalledProcessError, RuntimeError) as e:     # the last two: rangebase.comparison_base
        print(f"gate: vk compile: cannot tell whether the range needs it ({e}); the step runs", file=sys.stderr)
        return True


def win_step(rev, kit=None):
    """WIN_STEP for REV, naming the kept Vulkan kit when the store holds it (run_argv stages --vk-kit from it)."""
    name = (kit or vk_kit)(rev)
    return (WIN_STEP[0], (f"MML_VK_KIT_NAME={name} " if name else "") + WIN_STEP[1])


def win_needed(files, base, rev, touched=None):
    """True when the range's changed FILES can break the Windows build (win_compile.touched). Unsure fails closed (True)."""
    sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
    import win_compile
    try:
        compared = rangebase.comparison_base(ROOT, base, rev) if base and any(map(win_compile.CANDIDATE.fullmatch, files)) else None
        return bool((touched or win_compile.touched)(files, [r for r in dict.fromkeys((base, compared, rev)) if r], ROOT))
    except (win_compile.Unsure, subprocess.CalledProcessError, RuntimeError) as e:
        print(f"gate: windows build: cannot tell whether the range needs it ({e}); the step runs", file=sys.stderr)
        return True


def steps(kind, task, base, rev, files, tips, also, gone=(), side=None, notes=None):
    """[(check name, shell command)] for KIND at REV, quick checks first and the long suites last. FILES: the range's changed
    paths (deletions too); GONE: those deleted at REV (out of the pytest selection, still a mergetests trigger)."""
    out = [("make check", MAKE_CHECK)]
    if kind == "commit":
        return out + ([GUARD_STEP] if has_guard(rev) else []) + (
            [merge_step(rev)] if has_mergeloss(rev) and is_merge(rev) else []) + [pair(c) for c in also]
    # Recreate the comparison tree inside the job. A synthetic tree object
    # in the submitting repo is not part of the published commit history.
    whitespace = f"git diff --check {base} {rev}"
    if side:
        whitespace = (f"before=$({PY} tools/rangebase.py {base} {rev} {side}) && "
                      f'git diff --check "$before" {rev}')
    out += [("make pc-check", "make pc-check 2>&1 | tail -n 30"),
            ("make hygiene", "make hygiene 2>&1 | tail -n 30"),
            ("git diff --check", whitespace),
            ("claimslint", f"{PY} tools/claimslint.py --range {base}..{rev} --task {shlex.quote(task)}")]
    if has_mergeloss(rev):
        out.append(("mergeloss", f"{PY} {MERGELOSS} --range {base}..{rev}" + (f" --integration {side}" if side else "")))
    if tips:
        shas = [s for _n, s in tips]
        out.append(("branchclash",
                    f"git fetch -q --no-tags origin {' '.join(shas)} && {PY} tools/branchclash.py --base {base} "
                    f"--master {shas[0]} --branches {','.join(shas[1:]) or shas[0]}"))
    tests = {p for p in files if re.fullmatch(r"tests/test_[^/]+\.py", p) and p not in set(gone)}
    # m7-toolfix20a: a tools-only range runs no mergetests here, so the scan of tools/ for tab splits of git output is named
    if any(p.startswith("tools/") and p.endswith(".py") for p in files) and has_guard(rev):
        tests.add(GITREC_GUARD)
    tests = sorted(tests)
    if tests:
        out.append(("pytest", pytest_cmd(tests)))
    if kind == "tip" and any(FUNCTEST_INPUTS.fullmatch(p) for p in files):      # a final gate runs the whole pc-test
        out.append(FUNCTEST_STEP)
    if vk_needed(files, base, rev):                                             # tip and final: no suite builds with MML_VK=1
        if has_vk_target(rev):
            out.append(vk_step(rev))
        else:
            note = vk_omitted_note(rev)
            print(note, file=sys.stderr)
            if notes is not None:
                notes.append(note)
    if win_needed(files, base, rev):                                            # tip and final: cross-compile Windows (MML_VK=1)
        if has_win_target(rev):
            out.append(win_step(rev))
        else:
            note = win_omitted_note(rev)
            print(note, file=sys.stderr)
            if notes is not None:
                notes.append(note)
    else:
        note = win_not_needed_note()
        print(note, file=sys.stderr)
        if notes is not None:
            notes.append(note)
    if any(p.startswith(("config/", "tests/")) for p in files):
        # This bounds a hung lane check within the tip job. A timeout fails
        # make and therefore the gate, even with no earlier failed test.
        out.append(("make mergetests-range", f"MERGETESTS_CAP={MERGETESTS_CAP} make mergetests-range BASE={base} {MERGETESTS_KEEP}"))
    for name, cmd in map(pair, also):
        out.append((name, f"export MML_RANGE_INTEGRATION={side}\n{cmd}" if side else cmd))
    if kind == "final":
        out += [("make pc-test", "make pc-test 2>&1 | tail -n 40"),
                ("make pc-san-test", "make pc-san-test 2>&1 | tail -n 40")]
    return out


def picked(paths, tests):
    """The keys of tools/orch/mergetests.py's select(PATHS, TESTS), by its own patterns, folders and lists. A path is searched only in
    the tests that hold its name without `.py`, which each of its patterns needs: under a second where select() takes up to 40."""
    import mergetests as mt
    out = {p for p in paths if p in tests}
    rest = {t: text for t, text in tests.items() if t not in mt.EXCLUDED}
    for p in paths:
        stem, pats = Path(p).name.removesuffix(".py"), mt.patterns(p)
        out |= {t for t, text in rest.items() if t not in out and stem in text and any(r.search(text) for r in pats)}
    folders = {str(d) for p in paths for d in Path(p).parents}
    return out | {t for t, text in rest.items() if t not in out and (
        folders & mt.dir_tokens(text) or any(p.startswith(q) for q in mt.SCANS.get(t, ()) for p in paths))}


def selected_tests(base, rev):
    """The test files `make mergetests-range BASE=base` runs at REV, read from git."""
    sys.path.insert(0, str(ROOT / "tools" / "orch"))
    import mergetests as mt

    def raw(*args, **kw):
        return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, check=True, **kw).stdout
    paths = [p for p in raw("diff", "--name-only", "--no-renames", "-z", base, rev).decode().split("\0") if p]
    blobs = [e for e in gitrec.tree_entries(raw("ls-tree", "-r", "-z", rev, "--", "tests/").decode()) if mt.TEST.fullmatch(e.path)]
    data, at, tests = raw("cat-file", "--batch", input="".join(e.oid + "\n" for e in blobs).encode()), 0, {}
    for e in blobs:
        end = data.index(b"\n", at)
        _oid, _kind, size = data[at:end].split()
        at = end + 1 + int(size)
        tests[e.path] = data[end + 1:at].decode(errors="replace")
        at += 1
    return picked(paths, tests)


def tip_size(checks, base, rev, select=None):
    """(run.py's size or None for the kind's own, the `gate: size:` line) of a tip gate: from BASE and REV alone, which the job
    script and so the key hold, as MJS refuses one key with two sizes. A selection that cannot be counted is a large one."""
    if not any("mergetests-range" in cmd for _name, cmd in checks):
        size, why = None, "no make mergetests-range in this gate"
    else:
        try:
            n = len((select or selected_tests)(base, rev))
            size = TIP_LARGE if n >= LARGE_FROM else None
            why = f"make mergetests-range selects {n} test files, large from {LARGE_FROM}"
        except (OSError, ValueError, subprocess.CalledProcessError) as e:
            size, why = TIP_LARGE, f"cannot count the test files of make mergetests-range: {e}"
    c, m, t = size or SIZES["tip"]
    return size, f"gate: size: {'large' if size else 'ordinary'} (-c {c} -m {m} -t {t}): {why}"


def argv_size(argv):
    """The (-c, -m, -t) of a run.py command line."""
    opts = argv[:argv.index("--")]
    return tuple(opts[opts.index(o) + 1] for o in ("-c", "-m", "-t"))


def saved_size(half, argv):
    """ARGV with the size HALF of a saved plan was submitted with: its key is taken, and MJS refuses that key with another size
    (KeyConflict), so a plan saved before the size or the selection's rule changed keeps the size it had."""
    old = half.get("submit_argv")
    if not old or argv_size(old) == argv_size(argv):
        return argv
    print(f"gate: size: the saved plan's {half['half']} half keeps -c {{}} -m {{}} -t {{}} (its key was submitted with it; a new commit "
          "gets the new size)".format(*argv_size(old)))
    out = list(argv)
    for option, value in zip(("-c", "-m", "-t"), argv_size(old)):
        out[out.index(option) + 1] = value
    return out


def script(checks, head=None, *, legacy=False, notes=()):
    """One bash script: every check runs (pipefail), one verdict line each, a summary line, exit 1 if any failed. HEAD: the
    plan's `gate: plan ...` line (gateplan.header), printed first. NOTES: diagnostic lines printed in the job's log right after HEAD."""
    lines = ([f"echo {shlex.quote(head)}"] if head else []) + [f"echo {shlex.quote(n)}" for n in notes] + ["fail=0; n=0",
             'run() { n=$((n+1)); echo "gate: >>> $1"; if bash -o pipefail -c "$2"; then echo "gate: $1: PASS"; '
             'else e=$?; echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1)); fi; }']
    # Only the two policy-aware checks send a verdict on fd 3. stdout stays live.
    # Any child failure wins, even after a complete WARN. Keep ordinary scripts
    # byte-identical for commitorder's exact command allowlist.
    policy = not legacy and any(name in ("branchclash", "mergeloss") for name, _ in checks)
    if policy:
        lines[-2:] = [
            'fail=0; n=0; warn=0; exec 4>&1',
            'run() { n=$((n+1)); echo "gate: >>> $1"; e=0; case "$1" in '
            'branchclash|mergeloss) result=$(MML_GATE_RESULT="$1" bash -o pipefail -c "$2" 3>&1 >&4) || e=$?;; '
            '*) result=PASS; bash -o pipefail -c "$2" || e=$?;; esac; '
            'if [ "$e" = 0 ]; then case "$result" in PASS) ;; WARN) warn=$((warn+1));; *) '
            'echo "gate: $1: no valid verdict on fd 3 (older tool at this revision?)"; e=2;; esac; fi; '
            'if [ "$e" = 0 ]; then echo "gate: $1: $result"; else echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1)); fi; }']
    lines += [f"run {shlex.quote(name)} {shlex.quote(cmd)}" for name, cmd in checks]
    lines.append('echo "gate: $((n-fail))/$n passed"; [ "$fail" -eq 0 ]')
    if policy:
        lines[-1] = 'suffix=""; if [ "$warn" -gt 0 ]; then suffix=", $warn WARN"; fi; echo "gate: $((n-fail))/$n passed$suffix"; [ "$fail" -eq 0 ]'
    return "\n".join(lines)


def plan_digest(body):
    """12 hex digits of the job script: it holds BASE, the `--also` commands and the other tips' SHAs."""
    return hashlib.sha256(body.encode()).hexdigest()[:12]


# the code half's checks (each reads only tracked files, the venv, bin/ and the code graph a snapshot installs); anything else,
# `--also` commands included, is home: an unclassified check never leaves home
# (`make hygiene` failed code-only only in tools/pc/untested_functional.py, which read build/us/logo.ld, MJS 261209-094201-466a6d;
# since m7-homeshrink1 its --check takes LOGO's C files from the tracked config/splat.us.logo.yaml when MML_CODE_ONLY is set. It
# still stays out of this --code-portable half: its lint_accepted.py load needs the reviewer verdict files config/lint_accepted.yaml
# names, which run.py publishes (MML_VERDICTS) only for image jobs, never into a portable job's inputs; measured MJS
# 261211-175301-209541 `no reviewer verdict file`. A final gate runs it in the suite half (an image job), a tip gate at home.)
CODE_CHECKS = ("make pc-check", "git diff --check", "claimslint", "mergeloss", "branchclash")
SUITE_CHECKS = ("make hygiene",)   # m7-homeshrink1: a final gate's image-job (suite) half takes these from the home half
CODE_BUILD = ("code build", 'ninja -j"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))" 2>&1 | tail -n 20')
# The portable code half first unpacks and hashes its ~623 MB of inputs (bootstrap 273 s on big-box, MJS 261209-193736-37578d) and
# builds from scratch: a commit code half ran 22 min (261209-221531-50abd0), a tip code half hit -t 20m on chris-lap-win11 with no
# output (261209-221437-88677c). So the time limits cover a slow host's bootstrap plus the full build (m7-gatefarm2 fix).
CODE_SIZES = {"commit": ("4", "8G", "30m"), "tip": ("4", "8G", "45m"), "final": ("4", "8G", "45m")}
# m7-homeshrink1: a final gate on the split route. The two whole suites leave the home half: their parts are tip_test.routed's
# (the one split of them), the function batches run inside the suite job. The home half keeps `make check`, the home pytest,
# mergetests, `--also` and pc-san-test's disc part (the sanitized build + sanparts.py disc: 525 s + the disc runs at 4 cpus);
# the suite half sizes as tip_test's sanitizer code half plus both function-batch runs (the whole home final ran 1-2 h at -c 8).
SUITES = ("make pc-test", "make pc-san-test")
FINAL_HOME_SIZE = ("4", "12G", "2h")
SUITE_SIZE = ("8", "16G", "3h")


def suite_parts():
    """(home checks, suite checks) of `make pc-test` + `make pc-san-test` on the split route: tip_test.routed's halves, its
    host function batches replaced by in-job runs (functest_farm.py --local, the backend `make pc-test` itself uses in a
    job; the sanitized one with tip_test's options). The suite list starts with the code build."""
    import tip_test
    home, code, host = tip_test.routed(["pc-test", "pc-san-test"])
    batches = {"functest": ("pc-functest", f"{PY} tools/pc/functest_farm.py --local -j {J} 2>&1 | tail -n 30"),
               "functest-san": ("pc-functest (san)",
                                f"{PY} tools/pc/functest_farm.py --local --san --binary build/pc-san/pc_functest -j {J} "
                                "--timeout 1800 --deadline 14400 2>&1 | tail -n 30")}
    return home, code + [batches[h] for h, _t in host]
GATE_PYTEST = ROOT / "config" / "gate_pytest.tsv"


def farm_tests(path=GATE_PYTEST):
    """The pytest files config/gate_pytest.tsv classes `farm` (they pass in a game-free copy with no skips)."""
    out = set()
    for line in path.read_text().splitlines():
        cells = line.split("\t")
        if len(cells) >= 2 and cells[1] == "farm" and cells[0].startswith("tests/"):
            out.add(cells[0])
    return out


def split_routes(checks, farm=frozenset()):
    """(home checks, code checks): `make check` and every unclassified check stay home; a pytest check is split by file into the
    `farm` files (code) and the rest (home). The code half starts with the code build."""
    home, code = [], []
    for name, cmd in checks:
        if name in CODE_CHECKS:
            code.append((name, cmd))
        elif name == "pytest":
            files = cmd.split(" -n 4 ", 1)[1].split(" 2>&1", 1)[0].split()
            here = [f for f in files if f not in farm]
            away = [f for f in files if f in farm]
            if away:
                code.append(("pytest (code)", pytest_cmd(away)))
            if here:
                home.append(("pytest", pytest_cmd(here)))
        else:
            home.append((name, cmd))
    return home, ([CODE_BUILD, *code] if code else [])


# m7-retrotool29 (retro 2026-12-09 #3): a job's clone cannot read a host brief (`--also "tools/protectlint.py ... --brief
# /home/chris/MML1/.team/<task>-task.md"`: MJS GAP in subrec90 and subrec92). Every `--brief PATH` argument of an `--also` command
# whose PATH is absolute (or `~/...`) is staged write-once and content-addressed in the verdict store the jobs read
# (`<store>/briefs/<sha256>.md`, beside the reviewer verdict files and Servbot snapshots: docs/mjs.md), and the argument is
# rewritten to that copy; the job re-hashes the copy before the check runs. A brief that cannot be staged (missing, unreadable, the
# store not writable) makes THAT check fail in the job with a `gate: brief not staged:` line, never a silent skip. A relative path
# (a file inside the clone) is left as it is.
BRIEF_ARG_RE = re.compile(r"""--brief(=|[ \t]+)('[^']*'|"[^"$`\\]*"|[^\s;&|<>()'"`$]+)""")
BRIEF_KIND = "briefs"


def _unquote(token):
    return token[1:-1] if token[:1] in ("'", '"') and token[-1:] == token[:1] and len(token) > 1 else token


def stage_briefs(also, publish=True, store=None, read=None):
    """([(check name, command)], [notes]): each `--also` command keeps its own text as its check name; its command has each host
    `--brief PATH` rewritten to the staged copy. PUBLISH False (a dry run)
    computes the staged path without writing it. STORE: the verdict store (default verdicts.STORE); READ(path) -> bytes (default:
    the file's bytes; OSError when it cannot be read). A failure replaces that command with a failing one naming the reason."""
    import verdicts
    store = Path(store) if store is not None else verdicts.STORE
    read = read or (lambda p: Path(p).read_bytes())
    out, notes = [], []
    for cmd in also:
        guards, failed = [], None

        def swap(m):
            nonlocal failed
            raw = _unquote(m[2])
            path = str(Path(raw).expanduser()) if raw.startswith("~") else raw
            if not path.startswith("/"):
                return m[0]
            try:
                data = read(path)
                digest = verdicts.sha256(data)
                staged = store / BRIEF_KIND / (digest + ".md")
                if publish:
                    verdicts.write_once(staged, data)
            except (OSError, verdicts.VerdictError) as e:
                failed = failed or f"{path}: {e}"
                return m[0]
            guards.append(f"printf '%s  %s\\n' {digest} {shlex.quote(str(staged))} | sha256sum -c --quiet - >/dev/null 2>&1 "
                          f"|| {{ echo {shlex.quote(f'gate: brief not staged: {path}: the staged copy {staged} is missing or changed in the job')}; exit 1; }}")
            notes.append(f"gate: brief: {path} -> {staged} (sha256 {digest[:12]}{'' if publish else ', dry run: not written'})")
            return f"--brief{m[1] if m[1] == '=' else ' '}{shlex.quote(str(staged))}"
        new = BRIEF_ARG_RE.sub(swap, cmd)
        if failed:
            line = f"gate: brief not staged: {failed} (this check fails; give a readable brief path)"
            notes.append(line)
            out.append((cmd, f"echo {shlex.quote(line)}; exit 1"))
        else:
            # Apply the interpreter before checksum guards hide the command's first word.
            out.append((cmd, "; ".join(guards + [pair(new)[1]]) if guards else cmd))
    return out, notes


def pytest_cmd(tests):
    return f"{PY} -m pytest -q -n 4 {' '.join(tests)} 2>&1 | tail -n 30"


# m7-gatexp1: the checks that read expected/ (the original objects `make expected` builds; a missing one fails with "run `make
# expected`"): pytest (its fixtures), and the tools that compare with or scan the expected objects, by name in the check's command
# (an `--also` line too: formlint failed a tip gate 13/14, MJS 261208-194505-8f9ac8, while `make expected` ran inside the pytest
# check only), and `make mergetests-range` (it runs its test selection with pytest); `make report`/`make progress` build it themselves
NEEDS_EXPECTED = re.compile(r"(?:^|[\s/;&|(])(?:pytest|(?:formlint|demotecheck|diff|decompile|families|permute|permute_farm|rename"
                            r"|reportfill|reportlint|progress|next|functriage|retrypool)\.py)(?=[\s;&|)]|$)"
                            r"|\bmake\s+mergetests-range\b")
# m7-gatexp1fix1 (gatexp1 review P3 #2): lint_accepted.py reads expected/ in one mode only: `--baseline REV ... --tool formlint`
# (gen_formlint compiles every MATCHING function in the checkout's build, its expected/ objects included). `--check` validates the
# two lists, `--body-hash`/`--history-key`/`--marker-body-key` read source text and history, `--stale` runs devicelint and
# extentlint on git text, and `--baseline` without `--tool formlint` runs devicelint, extentlint and fakematch (whose linked-bytes
# proof builds in its own private archive): none of them is a reader.
LINT_ACCEPTED_READER = re.compile(r"(?:^|[\s/;&|(])lint_accepted\.py\s+--baseline\s[^;&|]*?--tool\s+formlint(?=[\s;&|)]|$)")
EXPECTED_STEP = ("make expected", "make expected 2>&1 | tail -n 5")
# a check that is itself the expected build (the gate's own step, or an `--also 'make expected'`, with make options or a pipe)
# (a pure build only: a compound `make expected && X` is an ordinary check, never moved or dropped)
IS_EXPECTED_STEP = re.compile(r"^\s*make\s+((?:-\S+\s+)*)expected\s*(?:2>&1\s*)?(?:\|[^;&|]*)?$")
# m7-gatexp1fix2 (gatexp1fix1 review P2): only make options that still BUILD the target count, by an allow-list (fail closed: any
# other option, e.g. -n/--dry-run/--just-print/--recon, -q/--question, -t/--touch, or a short group holding one of them such as
# -kn, leaves the command an ordinary check, and the real `make expected` is inserted before the first reader)
BUILDING_SHORT = re.compile(r"^-(?:[ksBrRw]+|[ksBrRw]*j\d*|[ksBrRw]*l[\d.]*|[ksBrRw]*O(?:none|line|target|recurse)?)$")
BUILDING_LONG = re.compile(r"^--(?:keep-going|silent|quiet|always-make|no-builtin-rules|no-builtin-variables|print-directory"
                           r"|no-print-directory|jobs(?:=\d+)?|load-average(?:=[\d.]+)?|output-sync(?:=(?:none|line|target|recurse))?)$")


def reads_expected(text):
    """True when the check (its name or command) reads expected/: NEEDS_EXPECTED, or lint_accepted's formlint census."""
    return bool(NEEDS_EXPECTED.search(text) or LINT_ACCEPTED_READER.search(text))


def is_expected_step(name, cmd):
    """True when CMD itself builds expected/ (NAME is not trusted: a dry-run under the name `make expected` builds nothing)."""
    m = IS_EXPECTED_STEP.match(cmd)
    return bool(m) and all(BUILDING_SHORT.match(o) or BUILDING_LONG.match(o) for o in m.group(1).split())


def expected_first(checks):
    """CHECKS with exactly one `make expected` step before the first check that reads expected/ (once per job: each half of a
    split gate is its own clone). Existing expected steps (an `--also 'make expected'`) become one (the first, kept as given): it
    stays where it is when it already precedes every reader, else it moves to right before the first reader (m7-gatexp1fix1,
    gatexp1 review P2 #1); with no existing one the gate's own step is inserted there. No reader: the checks unchanged but for
    duplicate expected steps (the first is kept)."""
    given = [i for i, c in enumerate(checks) if is_expected_step(*c)]
    rest = [c for i, c in enumerate(checks) if i not in given]
    reader = next((i for i, (name, cmd) in enumerate(rest) if reads_expected(name) or reads_expected(cmd)), None)
    step = checks[given[0]] if given else EXPECTED_STEP
    place = given[0] if given else None  # the first expected step's place among the other checks (none comes before it)
    if reader is not None and (place is None or place > reader):
        place = reader
    return list(rest) if place is None else [*rest[:place], step, *rest[place:]]


def run_argv(kind, task, sha, body, half=None, priority=None, refs=(), rerun=False, size=None):
    """run.py's argv for one job. HALF None: the single home job (today's key); "home"/"code"/"suite": one half of a routed
    gate. The code half is a real --portable job (m7-gatefarm2: `run.py --code-portable`, tools/mjs/portable_code.py) whose
    bundle also holds REFS (the other tips branchclash compares; BASE is an ancestor of SHA); the suite half (final only,
    m7-homeshrink1) an image job on the code-only snapshot (`run.py --code-only`, as tip_test's code half). RERUN adds MJS F75's
    --rerun-failed (m7-rerunfail1): the key stays the same; a half whose newest job under it failed is queued again. SIZE: the
    tip gate's (tip_size), for the job that runs the merge tests (the single or the home one); it is not part of the key."""
    if half == "code":
        c, m, t = CODE_SIZES[kind]
    elif half == "suite":
        c, m, t = SUITE_SIZE
    elif half == "home" and kind == "final":
        c, m, t = FINAL_HOME_SIZE
    else:
        c, m, t = size or SIZES[kind]
    name = f"mml-{task}-gate-{kind}" + (f"-{half}" if half else "")
    route = ["--code-portable", *(a for r in refs for a in ("--code-ref", r))] if half == "code" else \
        ["--code-only"] if half == "suite" else ["--game-data"]
    extra = (["--priority", str(priority)] if priority is not None else []) + (["--rerun-failed"] if rerun else [])
    for option, form in KIT_OPTIONS if route == ["--game-data"] else ():    # m7-gatevk20a: stage the kits the script names
        extra += [option, m_kit.group(1)] if (m_kit := form.search(body)) else []
    return [PY, "tools/mjs/run.py", sha, *route, "-d", "-c", c, "-m", m, "-t", t, *extra, "-n", name,
            "--key", f"{name}-{sha[:12]}-{plan_digest(body)}", "--", "bash", "-c", body]


# GATECODE-Q1 (b), user 2026-12-09: a commit gate takes the code-only route. Its checks are the parts of `make check` that read only
# code (measured MJS 261209-094201-466a6d): the 45 code payloads of config/check.us.sha1 (ROCK_NEO.EXE + 44 overlay BINs), the -G
# tripwire (gprobe), the shift census (absrefs), functest_names, dataclash and dualentry. The rest of `make check` (LOGO's
# SLUS_006.03, the 205 rebuilt archives, the disc verify) can change only when a PACKER INPUT changes, so a commit touching one runs
# the full home `make check` as before; the full `make check` stays required in the home half of every tip and final gate.
J = '"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))"'
PAYLOADS = ('t="${TMPDIR:-/tmp}/gate-code-payloads.sha1"; grep -E " build/us/(ROCK_NEO\\.EXE|ovl/[^/ ]+\\.bin)$" '
            'config/check.us.sha1 >"$t"; n=$(grep -c . "$t"); [ "$n" -ge 45 ] && sha1sum -c --quiet "$t" '
            '&& echo "make check (code): all $n code payloads byte-identical (ROCK_NEO.EXE, overlays)"')
COMMIT_CODE = [("code payloads", PAYLOADS),
               ("gprobe", f"ninja -j{J} gprobe 2>&1 | tail -n 5 && {PY} tools/gprobe.py --version us --summary"),
               ("absrefs", f"{PY} tools/absrefs.py --version us --check --summary 2>&1 | tail -n 5"),
               ("functest_names", f"{PY} tools/pc/functest_names.py"),
               ("dataclash", f"{PY} tools/dataclash.py --version us"),
               ("dualentry", f"{PY} tools/dualentry.py --version us --quiet")]
# The packer inputs (the one list; GATECODE-Q1 (b)): what builds the archives, LOGO or the disc image, what `make check` compares them
# with, and the build recipe itself. An entry ending in `/` is a folder; any other entry matches the path and every path it prefixes.
# LOGO's headers and build tools are added per revision (logo_inputs): a header or an assembler include LOGO's sources pull in
# (logo_headers), every assembler include configure.py makes a dependency of each assembled object (macro_includes: `include/*.inc`),
# and every tool script configure.py's build graph names or imports, with the project modules those import (configure_tools: e.g.
# tools/psxexe.py, which packages LOGO's SLUS_006.03) can change LOGO's bytes, which the code-only route never compares.
PACKER_INPUTS = ("tools/build_arc.py", "tools/mmlarc.py", "tools/disc/", "tools/extract_ovl.py", "config/overlays.us.yaml",
                 "config/disc.us.yaml", "config/check.us.sha1", "src/logo/", "config/splat.us.logo.yaml",
                 "config/symbols.us.logo", "config/units.us.yaml", "config/compilers.yaml", "tools/maspsx/",
                 "tools/maspsx-patches/", "configure.py", "Makefile")


def packer_input(path, extra=()):
    for e in (*PACKER_INPUTS, *extra):
        if path == e.rstrip("/") or path.startswith(e):
            return True
    return False


def logo_headers(rev, show=None, listing=None):
    """The headers and assembler includes LOGO's sources pull in at REV, transitively (`#include "x"` and `.include "x"` against
    include/ and the file's own folder: `.include "macro.inc"` and its nested `gte_macros.inc`). SHOW(path) -> text or None
    and LISTING (LOGO's source paths) default to git at REV."""
    show = show or (lambda path: git("show", f"{rev}:{path}", check=False))
    if listing is None:
        listing = (git("ls-tree", "-r", "--name-only", rev, "src/logo/", check=False) or "").splitlines()
    todo = [p for p in listing if p.endswith((".c", ".h", ".s", ".inc"))]
    seen, out = set(todo), set()
    while todo:
        path = todo.pop()
        text = show(path) or ""
        for inc in re.findall(r'^\s*(?:#\s*include|\.include)\s+"([^"]+)"', text, re.M):
            for cand in (f"include/{inc}", str(Path(path).parent / inc)):
                if cand not in seen and show(cand) is not None:
                    seen.add(cand)
                    out.add(cand)
                    todo.append(cand)
                    break
    return sorted(out)


TOOL_PATH_RE = re.compile(r"tools/[A-Za-z0-9_./-]+\.py")


def configure_tools(rev, show=None):
    """The tool scripts configure.py's build graph uses at REV, read from its own text (never a hand list): every module-level
    constant naming a `tools/...py` script (the ninja rules' commands: PSXEXE, MASPSX, MERGEDEPS, EXTERN_ABSOLUTE, SPLAT, ...),
    every module configure.py imports at module level from tools/ (build_arc, extract_ovl, ...; its function-local imports
    serve other trees: tests/test_gatecode.py lists them), and, transitively, the tools/ modules those scripts import anywhere. A configure.py that does not parse yields None (the caller fails closed).
    SHOW(path) -> text or None defaults to git at REV."""
    show = show or (lambda path: git("show", f"{rev}:{path}", check=False))
    text = show("configure.py")
    if text is None:
        return []
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return None
    todo, named = [], set()
    for node in tree.body:
        if isinstance(node, ast.Assign) and isinstance(node.value, ast.Constant) and isinstance(node.value.value, str):
            if TOOL_PATH_RE.fullmatch(node.value.value):
                named.add(node.value.value)     # a rule's script counts even where git cannot show it (a submodule's file)
        todo += [f"tools/{m}.py" for m in top_imports(node)]
    todo += sorted(named)
    seen, out = set(), set(named)
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen.add(path)
        body = show(path)
        if body is None:
            continue
        out.add(path)
        try:
            mods = [m for node in ast.walk(ast.parse(body)) for m in top_imports(node)]
        except SyntaxError:
            continue
        here = str(Path(path).parent)
        todo += [f"{d}/{m}.py" for m in mods for d in dict.fromkeys((here, "tools"))]
    return sorted(out)


def top_imports(node):
    """The plain module names an `import x` / `from x import y` statement NODE names (a dotted name is a package's: skipped)."""
    if isinstance(node, ast.Import):
        return [a.name for a in node.names if "." not in a.name]
    if isinstance(node, ast.ImportFrom) and node.module and not node.level and "." not in node.module:
        return [node.module]
    return []


def macro_includes(rev, listing=None):
    """include/*.inc at REV: configure.py's macro_includes(), the dependencies of every assembled object (LOGO's too)."""
    if listing is None:
        listing = (git("ls-tree", "--name-only", rev, "include/", check=False) or "").splitlines()
    return sorted(p for p in listing if re.fullmatch(r"include/[^/]+\.inc", p))


def logo_inputs(rev):
    """Every per-revision LOGO input the fixed PACKER_INPUTS list does not name: logo_headers, macro_includes and configure_tools
    at REV. A configure.py that does not parse makes every path an input (["" ]: fail closed to the home route)."""
    tools = configure_tools(rev)
    if tools is None:
        return [""]
    return sorted({*logo_headers(rev), *macro_includes(rev), *tools})


def commit_paths(sha):
    """The paths the commit at SHA changes against its first parent (all of its tree for a root commit)."""
    out = git("diff", "--name-only", f"{sha}^", sha, check=False)
    if out is None:
        out = git("ls-tree", "-r", "--name-only", sha, check=False) or ""
    return [p for p in out.splitlines() if p]


def packer_commit(sha):
    """The packer inputs the commit at SHA touches ([] for an ordinary commit): the one test plan(), commitorder and
    commitgate share."""
    extra = logo_inputs(sha)
    return sorted(p for p in commit_paths(sha) if packer_input(p, extra))


HEADER_RE = re.compile(r"gate: plan ([0-9a-f]{12}) task ([A-Za-z0-9][A-Za-z0-9._-]*) kind commit rev ([0-9a-f]{40}) half code")


def code_commit_gate(argv):
    """SHA when ARGV is exactly the job command of a code-only commit gate at SHA, else None: the portable form
    (portable_code.job_argv(STAGED, DIGEST, TOOLS, SNAPSHOT, ["bash", "-c", BODY]); m7-gatefarm2) or the image form before it
    (code_entry.bootstrap(SHA, FOLDER, DIGEST, ["bash", "-c", BODY])), with BODY this module's commit code-half script for SHA
    (every check runs, and the job exits non-zero when one fails), with the tab-split guard or, as before m7-toolfix20afix1
    and at a revision without the guard, without it, and at a merge with its mergeloss check. The allowlist commitorder and commitgate use (GATECODE-Q1 (b))."""
    import code_entry
    import portable_code
    if not isinstance(argv, list) or len(argv) != 9 or not all(isinstance(a, str) for a in argv):
        return None
    body = argv[8]
    parsed = portable_code.parse_argv(argv)
    if parsed is not None:
        if parsed[4] != ["bash", "-c", body]:
            return None
        sha = None  # the header names it (the staged manifest the job checks out binds it; the job prints it)
    else:
        sha = argv[3]
        if not re.fullmatch(r"[0-9a-f]{40}", sha) or argv[6:8] != ["bash", "-c"]:
            return None
        if code_entry.bootstrap(sha, argv[4], argv[5], ["bash", "-c", body]) != argv:
            return None
    try:
        # run.py adds this exact prologue. Older retained jobs lack it.
        body = body.removeprefix("set -o pipefail\n")
        first = shlex.split(body.split("\n", 1)[0])
    except ValueError:
        return None
    m = HEADER_RE.fullmatch(first[1]) if len(first) == 2 and first[0] == "echo" else None
    forms = [script([CODE_BUILD, *COMMIT_CODE, *guard], first[1]) for guard in ([GUARD_STEP], [], [GUARD_STEP, merge_step(m[3])])] if m else []
    if m:
        forms.append(script([CODE_BUILD, *COMMIT_CODE, GUARD_STEP, merge_step(m[3])], first[1], legacy=True))
    if not m or (sha is not None and m[3] != sha) or body not in forms:
        return None
    return m[3]


HOME_HEADER_RE = re.compile(r"gate: plan ([0-9a-f]{12}) task ([A-Za-z0-9][A-Za-z0-9._-]*) kind commit rev ([0-9a-f]{40}) "
                            r"half single")
MOVES_RE = re.compile(r"\bgit\s+(?:-C\s+\S+\s+)?(?:checkout|switch|reset|worktree)\b")   # = commitgate.MOVES_RE


def home_commit_gate(argv):
    """SHA when ARGV is exactly the job command of a HOME commit gate at SHA (m7-homegate1): `/opt/mml/entry.sh SHA bash -c
    BODY`, BODY this module's script() of a one-job commit plan whose checks are `make check` (MAKE_CHECK) first, then the
    brief's `--also` commands, none of which moves the tree (MOVES_RE). BODY either starts with the plan line of that very
    plan (half `single`, rev SHA, plan id rebuilt with gateplan.plan_id: today's form) or has no plan line at all (the form
    gate.py built before m7-gatecode1, e.g. MJS 261209-075713-eeb080; parked lanes still hold only those; the SHA is then
    bound by entry.sh's argument alone). Every check runs and the job exits non-zero when one fails. Else None (fail
    closed). The form golden rule 3 requires at a packer-input commit and the fallback without a code-only snapshot;
    commitorder and commitgate accept it next to code_commit_gate()."""
    import gateplan
    if not isinstance(argv, list) or len(argv) != 5 or not all(isinstance(a, str) for a in argv):
        return None
    sha, body = argv[1], argv[4]
    if argv[0] not in ("/opt/mml/entry.sh", "./game/entry.sh") or argv[2:4] != ["bash", "-c"] or not re.fullmatch(r"[0-9a-f]{40}", sha):
        return None
    body = body.removeprefix("set -o pipefail\n")
    lines = body.split("\n")
    m = None
    if lines[0].startswith("echo "):
        try:
            first = shlex.split(lines[0])
        except ValueError:
            return None
        m = HOME_HEADER_RE.fullmatch(first[1]) if len(first) == 2 and first[0] == "echo" else None
        if not m or m[3] != sha:
            return None
        lines = lines[1:]
    if len(lines) < 4:
        return None
    try:
        # the run lines (a check may span lines inside its quotes); the exact-body comparison below settles the layout
        words = shlex.split("\n".join(lines[2:-1]))
    except ValueError:
        return None
    if not words or len(words) % 3 or any(w != "run" for w in words[0::3]):
        return None
    checks = list(zip(words[1::3], words[2::3]))
    if checks[0] != ("make check", MAKE_CHECK) or any(MOVES_RE.search(n + "\n" + c) for n, c in checks):
        return None
    legacy = body != script(checks, m[0] if m else None)
    if m and m[1] != gateplan.plan_id(m[2], "commit", sha, [("single", script(checks, legacy=legacy))]):
        return None
    if body != script(checks, m[0] if m else None, legacy=legacy):
        return None
    return sha


# m7-gateroute1: the code job runs the GATED revision's own tools/mjs/code_entry.py (code_entry.bootstrap: `git show
# REV:tools/mjs/code_entry.py`), so the snapshot form must be one that file accepts. Read statically (never imported or run):
# the exact folder test in its main(). A revision from before m7-gatecode1 (5b5ed505c6) knows only its own revision snapshot.
ENTRY = "tools/mjs/code_entry.py"
ENTRY_FORMS = {
    "split": "re.fullmatch('/mjs/runs/mml-codesnap/split-[0-9a-f]{64}', folder)",
    "revision": "'/mjs/runs/mml-codesnap/' + rev",
}


def entry_refusal(sha, form, entry=None):
    """None when SHA's own code_entry.py accepts a snapshot of FORM ("split"/"revision"), else the reason. ENTRY(sha) -> the
    file's text or None (default: git show). A missing or unreadable file refuses (fail closed)."""
    text = (entry or (lambda r: git("show", f"{r}:{ENTRY}", check=False)))(sha)
    if not text:
        return f"{sha[:10]} has no readable {ENTRY}"
    if ENTRY_FORMS[form] not in text:
        if form == "split":
            from branches import integration_branch
            return f"{sha[:10]}'s code_entry.py predates split snapshots; merge {integration_branch()}"
        return f"{sha[:10]}'s code_entry.py does not accept its revision snapshot"
    return None


def plan(kind, checks, sha, route="auto", resolve=None, farm=None, paths=None, headers=None, entry=None):
    """[(half, checks)] to submit and one `gate: route:` line. ROUTE "plain" (the CLI default since m7-dualpath1): one
    --game-data job, which MJS may place on the farm (the job finds the disc and tools on home or farm paths); "home" the same
    single job (its pre-dualpath1 name); "auto"/"split" the optional code-prep split below. RESOLVE(sha) -> snapshot or None
    (codesnap.resolve); PATHS: a commit gate's changed paths (default: the commit's own); HEADERS: LOGO's per-revision inputs
    at SHA (default logo_inputs); ENTRY(sha) -> SHA's tools/mjs/code_entry.py text or None (default git show; entry_refusal)."""
    if route == "plain":
        return [(None, checks)], ("gate: route: plain (one --game-data job; MJS may place it on the farm, where the job finds "
                                  "the disc and tools: docs/mjs.md \"Data paths\")")
    if route == "home":
        return [(None, checks)], "gate: route: home (--route home)"
    suite = []
    if kind == "commit":
        if paths is None and headers is None:
            hit = packer_commit(sha)
        else:
            paths = commit_paths(sha) if paths is None else paths
            hit = sorted(p for p in paths if packer_input(p, logo_inputs(sha) if headers is None else headers))
        if hit:
            return [(None, checks)], (f"gate: route: home (the commit touches a packer input, full make check: "
                                      f"{', '.join(hit[:5])}{' ...' if len(hit) > 5 else ''})")
        guard = [c for c in checks if c in (GUARD_STEP, merge_step(sha))]
        home = [c for c in checks if c[0] != "make check" and c not in guard]
        code = [CODE_BUILD, *COMMIT_CODE, *guard]
    else:
        # m7-homeshrink1: a final gate's whole suites split as tip_test splits them (their home part joins the home half)
        rest = [c for c in checks if not (kind == "final" and c[0] in SUITES)]
        home, code = split_routes(rest, farm_tests() if farm is None else farm)
        if len(rest) != len(checks):
            suite_home, suite = suite_parts()
            # the quick check first, right after the code build (the 2026-12-01 evidence rule)
            suite = suite[:1] + [c for c in home if c[0] in SUITE_CHECKS] + suite[1:]
            home = [c for c in home if c[0] not in SUITE_CHECKS] + suite_home
        if not code:
            return [(None, checks)], "gate: route: home (no code-only check in this gate)"
    import codesnap
    try:
        found = (resolve or (lambda r: codesnap.resolve(r, ROOT)))(sha)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        return [(None, checks)], f"gate: route: home (code-only snapshot unusable: {e})"
    if found is None:
        return [(None, checks)], ("gate: route: home (no code-only snapshot for this revision or its split digest; produce one: "
                                  "docs/mjs.md, \"Gate routing\")")
    # resolve() already prefers the revision's own snapshot, so a refused split form has no snapshot left to fall back to
    refused = entry_refusal(sha, found[2], entry)
    if refused:
        return [(None, checks)], f"gate: route: home ({refused})"
    if codesnap.needs_home(script(code)) or (suite and codesnap.needs_home(script(suite))):
        return [(None, checks)], "gate: route: home (a code check names LOGO, whose data holds pictures)"
    halves = ([("home", home)] if home else []) + [("code", code)] + ([("suite", suite)] if suite else [])
    return halves, f"gate: route: {'split' if home else 'code'} (code half on the {found[2]} snapshot {found[0]})"


def build_plan(task, kind, sha, halves, why, priority=None, refs=(), rerun=False, size=None, notes=()):
    """(plan record, [(half, checks, run.py argv)]): every half's script carries the plan's header line; the plan names each
    half's key. A one-job home gate is the explicit half `single`."""
    import gateplan
    named = [(half or "single", expected_first(part)) for half, part in halves]
    note_half = next((h for h, _p in named if h in ("single", "home")), named[0][0] if named else None)
    def half_notes(h):
        return tuple(notes) if notes and h == note_half else ()
    pid = gateplan.plan_id(task, kind, sha, [(h, script(part, notes=half_notes(h))) for h, part in named])
    out = []
    for h, part in named:
        body = script(part, gateplan.header(pid, task, kind, sha, h), notes=half_notes(h))
        argv = run_argv(kind, task, sha, body, None if h == "single" else h, priority, refs if h == "code" else (), rerun, size)
        out.append((h, part, argv))
    rec = gateplan.new(task, kind, sha, why, [(h, argv[argv.index("--key") + 1], [n for n, _c in part], False)
                                              for h, part, argv in out], pid)
    return rec, out


def verdict(path, fetch=None, tree=None, record=True):
    """`--verdict PLAN`: the combined verdict over exactly the plan's halves (gateplan.evaluate); exit 0 PASS, 1 FAIL, 2 none.
    RECORD (m7-gaterecords1, retro 2026-12-13 #2): then retain each finished half's sections as the task's checksummary
    records in TREE (record_sections), so a report's PASS claims meet the job's own per-section result; only with a TREE
    (main() passes ROOT), so a caller that only wants the verdict writes nothing."""
    import gateplan
    try:
        rec = gateplan.load(path)
    except (OSError, ValueError) as e:
        print(f"gate: --verdict {path}: {e}; give the plan file gate.py printed (`gate: plan PATH`)", file=sys.stderr)
        return 2
    seen = {}
    def cached(job):
        if job not in seen:
            seen[job] = (fetch or gateplan.mjs_fetch)(job)
        return seen[job]
    rc, lines = gateplan.evaluate(rec, cached)
    print("\n".join(lines))
    if record and tree is not None:
        record_sections(rec, cached, tree)
    return rc


def record_sections(rec, fetch, tree="."):
    """m7-gaterecords1: for each MJS half of plan REC whose job finished, write `tools/checksummary.py record` for every check
    the half ran (checksummary.record_gate: a section of a job that did not pass with no result of its own is recorded failed
    closed; newer retained evidence is kept; a log without the half's exact plan line records nothing: m7-gaterecords1fix1).
    One `gate: recorded ...` / `gate: not recorded ...` line per check."""
    import checksummary
    import gateplan
    for h in rec.get("halves") or []:
        if h.get("host") or not h.get("job"):
            continue
        job, log = fetch(h["job"])
        if not isinstance(job, dict) or job.get("id") != h["job"] or not gateplan.key_matches(job.get("key"), h.get("key")):
            print(f"gate: not recorded: {h.get('half')} half {h['job']}: no MJS record with the plan's key")
            continue
        want = gateplan.header(rec["plan"], rec["task"], rec["kind"], rec["rev"], h["half"])
        for check, rc, text in checksummary.record_gate(tree, rec["task"], job, log or "", rec["rev"], h.get("checks") or [],
                                                        header=want):
            word = "recorded" if rc is not None else "not recorded"
            print(f"gate: {word}: {check} ({h.get('half')} half {h['job']}): {text.splitlines()[-1] if text else ''}")


def publish_tips(tips):
    """Put each other branch's SHA in the job mirror under a private ref (as run.py does for REV); a refused one blocks submission (the share's pre-push hook refuses, e.g., a tip that still tracks a `.team/` file). Each tip is first tested
    OUTSIDE the submit lock (`run.published`: the mirror holds it already, the usual case, since its own lane submits
    gates); the lock is taken only for the ones that need a real push, each tested again inside it (run.py `publish_all`'s
    pattern; m7-mirrorpush1: before, every tip's test and push ran under the lock)."""
    import run
    mirror = run.SHARE / "mml.git"
    kept, missing = [], []
    for name, sha in tips:
        try:
            ready = run.published(ROOT, mirror, sha, "refs/mjs/" + uuid.uuid4().hex)
        except (OSError, subprocess.CalledProcessError, ValueError) as e:
            print(f"gate: note: branch {name} ({sha[:10]}) not published, branchclash incomplete: {e}", file=sys.stderr)
            continue
        (kept if ready else missing).append((name, sha))
    if missing:
        with run.submit_lock(run.SHARE):
            for name, sha in missing:
                try:
                    run.publish(ROOT, mirror, sha, "refs/mjs/" + uuid.uuid4().hex)
                    kept.append((name, sha))
                except (OSError, subprocess.CalledProcessError, ValueError) as e:
                    print(f"gate: note: branch {name} ({sha[:10]}) not published, branchclash incomplete: {e}",
                          file=sys.stderr)
    if not tips or len(kept) != len(tips):
        raise SystemExit("gate: GAP: cannot publish all branchclash refs")
    return list(tips)


def submit_saved(path, defer=False, refresh_prep=False):
    """Resume a durable plan under one host lock. Keys cover a crash after submit but before save.

    DEFER submits the home half and code prep without waiting; --finish later waits on that exact prep.
    Only a fresh submit refreshes a failed prep (--rerun-failed); a completed plan is always a no-op.
    """
    import gateplan
    import run as runner
    path = Path(path)
    with path.with_suffix('.lock').open('a') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | (fcntl.LOCK_NB if defer else 0))
        except BlockingIOError:
            show_resume(gateplan.load(path), path)
            return 0
        rec = gateplan.load(path)
        if rec['complete']:
            show_resume(rec, path)
            return 0
        for h in rec['halves']:
            if h.get('job'):
                continue
            argv_run = h['submit_argv']
            try:
                if h['half'] == 'code' and (defer or h.get('preparation')):
                    if not h.get('preparation') or refresh_prep:
                        sep = argv_run.index('--')
                        opts = argv_run[3:sep]
                        refs = []
                        opts.remove('--code-portable')
                        while '--code-ref' in opts:
                            i = opts.index('--code-ref')
                            refs.append(opts[i + 1])
                            del opts[i:i + 2]
                        h['preparation'] = runner.code_portable_prepare(rec['rev'], opts, argv_run[sep + 1:], refs)
                        gateplan.save(rec, path)
                    if not h['preparation']:
                        return 2
                    if defer and not h['preparation'].get('plain'):
                        print(f"gate: preparation {h['preparation']['job']} ({h['half']} half)")
                        continue
                    out = io.StringIO()
                    with redirect_stdout(out):
                        rc = runner.code_portable_finish(h['preparation'])
                    stdout = out.getvalue()
                else:
                    r = subprocess.run(argv_run, cwd=ROOT, stdin=subprocess.DEVNULL, text=True, stdout=subprocess.PIPE)
                    rc, stdout = r.returncode, r.stdout or ''
            except (OSError, ValueError, subprocess.SubprocessError) as e:
                print(f'MJS GAP: gate submission incomplete: {e}', file=sys.stderr)
                return 2
            sys.stdout.write(stdout)
            job = stdout.strip().splitlines()[-1:] if rc == 0 else []
            if not job or not re.fullmatch(r'[A-Za-z0-9][\w.-]*', job[0]):
                print(f'MJS GAP: gate submit failed (run.py exit {rc}); the plan stays incomplete: {path}', file=sys.stderr)
                return 2
            h['job'] = job[0]
            gateplan.save(rec, path)
            print(f"gate: job {h['job']} ({rec['kind']}, {h['half']} half, {rec['rev'][:10]}, {len(h['checks'])} checks)")
        rec['complete'] = all(h.get('job') for h in rec['halves'])
        gateplan.save(rec, path)
    show_resume(rec, path)
    return 0


def show_resume(rec, path):
    task = rec['task'] if rec['task'].startswith('mml-') else 'mml-' + rec['task']
    if not rec['complete']:
        # Servbot may start in a different checkout from the submitting lane.
        finish = shlex.join([str(ROOT / PY), str(ROOT / 'tools/mjs/gate.py'), '--finish', str(path.resolve())])
        print(f'gate: wait: servbot job launch --kind local --task {task} -- timeout 7200 '
              f'{finish}')
    elif rec['kind'] == 'commit':
        print('gate: keep working; collect it before the tip gate (tools/commitgate.py --collect-only)')
    else:
        ids = ' '.join(h['job'] for h in rec['halves'])
        print(f'gate: wait: servbot job launch --kind local --task {task} -- python3 {WAKE} {ids}')
    print(f'gate: verdict: {PY} tools/mjs/gate.py --verdict {shlex.quote(str(path))}')
    for h in rec['halves']:
        if h.get('job'):
            for name in h['checks']:
                print(f"gate: record: {PY} tools/checksummary.py record --task {task} --check {shlex.quote(name)} "
                      f"--mjs-job {h['job']} --rev {rec['rev']}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--verdict", metavar="PLAN", help="print the combined verdict of the plan file a submit printed (`gate: plan PATH`) "
                    "and exit (0 PASS, 1 FAIL, 2 no verdict)")
    ap.add_argument("--no-record", action="store_true", help="with --verdict: do not write the per-section checksummary records")
    ap.add_argument('--finish', metavar='PLAN', help='wait for saved preparation and submit missing children; completed plans are no-ops')
    ap.add_argument('--no-wait', action='store_true', help='submit prep without waiting and print a resumable --finish waiter')
    ap.add_argument("--task", help="the queue task id (mml-m7-NAME-rN)")
    ap.add_argument("--kind", choices=sorted(SIZES))
    ap.add_argument("--route", choices=("plain", "split", "auto", "home"), default="plain",
                    help="plain (default, m7-dualpath1): one --game-data job MJS may place anywhere; split (alias auto): the "
                         "optional code-prep route, code-only checks on the code-only snapshot when one exists; home: = plain")
    ap.add_argument("--priority", type=int, help="MJS --priority for the job(s)")
    ap.add_argument("--base", help="the task's BASE (required for tip and final)")
    ap.add_argument("--rev", default="HEAD", help="the committed revision to check (default HEAD)")
    ap.add_argument("--also", action="append", default=[], metavar="CMD", help="a brief's own extra check (repeatable)")
    ap.add_argument("--dry-run", action="store_true", help="print the command and the job script; submit nothing")
    ap.add_argument("--rerun-failed", action="store_true",
                    help="resubmit the same plan with MJS F75 --rerun-failed: a half whose keyed job ended failed, cancelled or "
                    "lost is queued again (the plan names the new job); a done, queued or running one keeps its job")
    a = ap.parse_args(argv)
    if a.verdict:
        return verdict(a.verdict, tree=ROOT, record=not a.no_record)
    if a.finish:
        try:
            return submit_saved(a.finish)
        except (OSError, ValueError, KeyError) as e:
            print(f'MJS GAP: cannot finish gate plan {a.finish}: {e}', file=sys.stderr)
            return 2
    if a.task is None or not a.kind:
        ap.error("--task and --kind are required (or --verdict PLAN)")
    task = slug(a.task)
    bad = [c for c in a.also if NAMEPREFLIGHT.search(c)]
    if bad:
        # m7-scratchwork1fix2: a gate job's clone holds only REV (no integration branch, no lane refs, no Servbot), so namepreflight
        # there fails `mml1-1.0: not a commit` (MJS 261213-072523-a76b87); its MJS route is the pane-side client namepreflight_job.py
        print(f"gate: --also {bad[0]!r}: namepreflight cannot run in a gate job (its clone has no integration branch, lane refs or "
              "Servbot); run `.venv/bin/python tools/mjs/namepreflight_job.py BASE..TIP` from the pane instead (docs/mjs.md, "
              "\"Name preflight in MJS\")", file=sys.stderr)
        return 2
    if a.kind != "commit" and not a.base:
        ap.error(f"--kind {a.kind} needs --base")
    sha = git("rev-parse", "--verify", a.rev + "^{commit}")
    base = git("rev-parse", "--verify", a.base + "^{commit}") if a.base else None
    if base and not gitrec.known_ancestor(ROOT, base, sha, "gate"):
        print(f"gate: --base {a.base} is not an ancestor of {sha[:10]}", file=sys.stderr)
        return 2
    if a.kind != "commit" and not a.dry_run and git("status", "--porcelain", "--untracked-files=no"):
        print("gate: note: uncommitted changes are not in the job (it checks the committed revision)", file=sys.stderr)
    files = changed(base, sha) if base else []
    gone = deleted(base, sha) if base else []
    tips = []
    if a.kind != "commit":
        tips = other_tips(git("rev-parse", "--abbrev-ref", "HEAD", check=False) or "")
        if not a.dry_run:
            tips = publish_tips(tips)
    also, notes = stage_briefs(a.also, publish=not a.dry_run)
    for n in notes:
        print(n)
    side = rangebase.integration_parent(ROOT, base, sha) if base else None
    if not has_mergeloss(sha):
        print(f"gate: note: {sha[:10]} has no {MERGELOSS}: its merges are not read for lost lines", file=sys.stderr)
    job_notes = []
    checks = steps(a.kind, a.task, base, sha, files, tips, also, gone, side, notes=job_notes)
    halves, why = plan(a.kind, checks, sha, "auto" if a.route == "split" else a.route)
    print(why)
    size = None
    if a.kind == "tip":
        size, line = tip_size(checks, base, sha)
        print(line)
    import gateplan
    rec, argvs = build_plan(task, a.kind, sha, halves, why, a.priority, [s for _n, s in tips], a.rerun_failed, size,
                            notes=job_notes)
    if a.dry_run:
        print(f"gate: dry run, nothing submitted (plan {rec['plan']})")
        for half, part, argv_run in argvs:
            print(shlex.join(argv_run[:-1]) + " \\\n  " + shlex.quote(argv_run[-1]))
            for name, _cmd in part:
                print(f"gate: check {name} [{half}]")
        return 0
    # the plan is written before the first submit and after each one: a submit that fails leaves it incomplete (never a PASS)
    path = gateplan.path_for(rec, ROOT)
    path.parent.mkdir(parents=True, exist_ok=True)
    # Preserve progress on resubmission. The same lock also serialises simultaneous --finish callers.
    with path.with_suffix('.lock').open('a') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | (fcntl.LOCK_NB if a.no_wait else 0))
        except BlockingIOError:
            print(f'gate: plan {path}')
            # The first submitter may still be writing the initial plan.
            show_resume(gateplan.load(path) if path.exists() else rec, path)
            return 0
        rerun_from = None
        if path.exists():
            rec = gateplan.load(path)
            if a.rerun_failed and any(h.get('job') for h in rec['halves']):
                # m7-thinbundle1fix1: a saved plan is otherwise a no-op, so --rerun-failed resubmits each half under its own
                # key (MJS F75: a failed, cancelled or lost job is queued again, a live or passed one comes back unchanged)
                rerun_from = (path.read_bytes(), [h.get('job') for h in rec['halves']])
                for h, (_half, _part, argv_run) in zip(rec['halves'], argvs):
                    h['submit_argv'] = saved_size(h, argv_run)
                    h.pop('job', None)
                rec['complete'] = False
                gateplan.save(rec, path)
        # Older partial plans have job IDs but lack the arguments needed to resume.
        if not rec['complete'] and any('submit_argv' not in h for h in rec['halves']):
            for h, (_half, _part, argv_run) in zip(rec['halves'], argvs):
                h['submit_argv'] = argv_run
            gateplan.save(rec, path)
    print(f"gate: plan {path}")
    rc = submit_saved(path, defer=a.no_wait, refresh_prep=True)
    if rerun_from and [h.get('job') for h in gateplan.load(path)['halves']] == rerun_from[1]:
        path.write_bytes(rerun_from[0])                    # nothing was queued again: the plan stays byte-identical
    return rc


if __name__ == "__main__":
    sys.exit(main())
