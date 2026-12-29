#!/usr/bin/env python3
"""The PC sanitizer run: every test and check program of the ASan+UBSan tree (`make pc-san-test`; docs/pc-port/sanitizers.md, "Sanitizers").

    .venv/bin/python tools/pc/san_test.py [--build-dir build/pc-san] [--gte-count N] [--no-disc] [--timeout S]

`make pc-san` (tools/pc/configure_pc.py --sanitize, then `nice -n 19 ninja -j16`) builds the programs in build/pc-san/: every PC-built
object compiled with `-fsanitize=address,undefined -fno-sanitize-recover=undefined` (so a UBSan report stops the program, exit
nonzero), every link with the same, SDL3 not instrumented (the normal tree's static install is linked). This runs them:

  1. the negative controls (`pc_santest CONTROL`, src/pc/santest/): a heap and a stack and a global and a scratchpad overrun, a heap
     use after free, a leak, an out-of-bounds index, a shift by the type's width, a division by zero, a misaligned load and an overrun inside a
     coroutine must each
     FAIL with the report they name, and the `none` control must pass: a tree where the sanitizers found nothing proves nothing unless
     they are live in it;
  2. the programs `make pc-test` runs (pc_selftest, pc_gputest, pc_gpusoft, pc_gtetest, pc_cdtest, pc_xatest, pc_xaplay --dummy,
     pc_padtest, pc_padinput, pc_datatest, pc_threadtest, pc_libgtetest, pc_sndtest, pc_sputest, pc_videotest, pc_functest, pc_cardtest), each must exit 0 with its own PASS line and no sanitizer report.
     `pc_functest` is one program in the count but runs one function per process through `functest_par.py` (the scheduler `make pc-test` uses; `run_functest`):
     up to `--functest-jobs` (default the PC_JOBS cap, 16) children at once at nice 19, longest first (the sanitized timings are kept in
     build/pc-san/functest-times.json, apart from the normal build's), the sanitizer environment inherited, no RLIMIT_AS (ASan reserves ~14 TiB of address
     space; a child peaks at 40-65 MB resident), and a child fails on any sanitizer report in its output as well as on functest_par's own rules. A UBSan
     halt therefore stops one function, not the run: every failing function is named in the FAIL line and its whole output printed;
  3. `pc_gtetest --replay` on the vector stream of `make pc-gte` (seed 1, `--gte-count` vectors, default all 60,000: 11.7 million
     operations; written under build/pc-san/gte/), and its output must equal the normal build's replay of the same stream byte for byte
     (build/pc/pc_gtetest, when built; else only the sanitizer run counts, and the line says so);
  4. the check programs on the disc image, through their wrappers (`tools/pc/{cd,xa,data,gtelib}_check.py --program build/pc-san/...`, output
     under build/pc-san/): `make pc-cd`, `make pc-xa`, `make pc-data` and `make pc-gtelib` on the sanitized programs. Needs disks/us/MML.cue and
     extract/us/disc.xml (`make extract`); without them the step is skipped and the last line says so. `--no-disc` skips it on purpose;
  5. the game itself, `pc_game` through `tools/pc/game_run.py --program build/pc-san/pc_game` (scratch card, own process group, log
     build/pc-san/game/pc_game.log) on the scripted path (START at `cd:9+400`, CROSS at `cd:9+700`, at most 9,000 passes): it must end as the
     normal build does, at a `pc_missing_*` stop line or by returning (`game_run.py` exit 0, both presses down), with no sanitizer report in
     its output or its log. Same disc condition as 4. Then the same run with `--chd disks/us/MEGAMAN_LEGENDS.chd` (log
     build/pc-san/game-chd/pc_game.log), so libchdr's decoder runs under the sanitizers too; it needs only the CHD (`--no-disc` skips it).

Every output directory (gte, cdtest-work, xatest-work, padtest-work and the wrappers' cd, xa, data under the build directory) is checked
and made fresh before anything runs: a symbolic link among its components or inside it, a hard-linked file, or a path outside build/
is a setup error (exit 2) and nothing is written. The wrappers' logs (cdcheck.log, xacheck.log, datacheck.log: where the check programs'
stderr goes, also in the CD check's expected-failure runs) are scanned for sanitizer reports. Each program runs in a process group of its
own that is stopped as a whole (SIGINT, SIGKILL after 5 s on a timeout; after a signal, 0.75 s) on a timeout or when SIGINT/SIGTERM/SIGHUP reaches this script (exit
128+signal), so a wrapper's child programs never outlive a stopped run; `ci_local.sh`'s kill of its step's group reaches this script,
which forwards it and has the group SIGKILLed 0.75 s later (ci_local's SIGKILL follows its TERM after 2 s), also when a child ignores SIGINT.

ASAN_OPTIONS / UBSAN_OPTIONS are set here (leak detection on, strict string checks, stack-use-after-return, UBSan stack traces); a value
already in the environment wins. Programs run under `nice -n 10`. One line per program, `pc-san: <name> ok|FAIL (...)`, a failing
program's stderr tail after it; last line `pc-san: PASS (...)` / `pc-san: FAIL (...)`. Exit 0 / 1 a program failed / 2 setup error (a
program not built: run `make pc-san`; an unsafe output path) / 128+n a terminating signal. No game data is read except through the check wrappers; everything written is under build/.
"""
import argparse
import math
import os
import re
import shlex
import shutil
import signal
import stat
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
from jobs import PC_JOBS as JOBS_MAX  # noqa: E402    (the one parallel-job cap)
import cd_check  # noqa: E402    (under_build: the no-symlink containment rule the other wrappers use)
from mml_temp import scratch  # noqa: E402
import smoke     # noqa: E402    (process-group kill and the terminating-signal guard)

PYTHON = str(ROOT / ".venv" / "bin" / "python")
DEFAULT_DIR = "build/pc-san"
TIMEOUT = 900
FUNCTEST_FACTOR = 4  # the whole parallel pc_functest run may take this many times the per-program timeout (it took 1038 s as one serial process, 145 functions, 23.6 million checks)
FUNCTEST_FARM_FACTOR = 32  # on the farm the whole run may take this many (8 h at the default; 4 h before m7-fttimeout4, user 2026-11-19): a busy farm or a queue must not fail it (user 2026-10-24: longer runs are fine)
FUNCTEST_CHILD_FACTOR = 2   # one sanitized function's own timeout, in per-program timeouts (functest_par's default, 1800 s, at the default --timeout)
FUNCTEST_FARM_HEADROOM = 1800  # seconds beyond functest_farm's own --deadline (the whole 32x) for its setup (--list, upload) and cleanup (review r1 of m7-fttimeout4)
FUNCTEST_FALLBACK_FACTOR = 16  # legacy protocol cap only: 0.9 x this x timeout (12960 s); no automatic local fallback in the MJS CLI
FUNCTEST_FARM_CHILD_FACTOR = 4  # the same on the farm: 3600 s at the default (m7-fttimeout4, user 2026-11-19: a loaded newfarm node ran Camera_scene_step over 3600 s)
FUNCTEST_JOBS = JOBS_MAX   # sanitized pc_functest children at once: the PC_JOBS cap (16); a child peaks at 40-65 MB RSS (docs/pc-port/sanitizers.md, "Sanitizers"), so memory does not limit it, the CPU does (children run at nice 19)
CUE = "disks/us/MML.cue"
CHD = "disks/us/MEGAMAN_LEGENDS.chd"   # step 5's second run: the same path read from the CHD (libchdr's decoder under the sanitizers)
DISC_XML = "extract/us/disc.xml"
NORMAL_REPLAY = "build/pc/pc_gtetest"
ASAN_DEFAULT = "detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1"
UBSAN_DEFAULT = "print_stacktrace=1:halt_on_error=1"

# (control, the report it must produce, or None when it must pass)
CONTROLS = [
    ("none", None),
    ("heap-overflow", r"AddressSanitizer: heap-buffer-overflow"),
    ("heap-use-after-free", r"AddressSanitizer: heap-use-after-free"),
    ("stack-overflow", r"AddressSanitizer: stack-buffer-overflow"),
    ("global-overflow", r"AddressSanitizer: global-buffer-overflow"),
    ("scratch-overflow", r"AddressSanitizer: global-buffer-overflow"),
    ("index-bounds", r"runtime error: index 8 out of bounds"),
    ("leak", r"LeakSanitizer: detected memory leaks"),
    ("shift", r"runtime error: shift exponent 32 is too large"),
    ("divide-by-zero", r"runtime error: division by zero"),
    ("misaligned", r"runtime error: load of misaligned address"),
    ("coro-overrun", r"AddressSanitizer: stack-buffer-overflow"),
]
SANITIZER_REPORT = re.compile(r"AddressSanitizer|LeakSanitizer|runtime error:|UndefinedBehaviorSanitizer")


class SetupError(Exception):
    """Environment or usage error (exit status 2)."""


def environment():
    env = dict(os.environ)
    env.setdefault("ASAN_OPTIONS", ASAN_DEFAULT)
    env.setdefault("UBSAN_OPTIONS", UBSAN_DEFAULT)
    # the SDL3 programs run headless on the dummy drivers; the pad-input test sets its own, the player is told --dummy
    return env


def tail(text, n=30):
    lines = [l for l in text.splitlines() if l.strip()]
    return "\n".join("    " + l for l in lines[-n:])


def prepare_dir(path):
    """A fresh, empty output directory `path` (a name under the repository's build/), made safe before any program runs or any file is
    written: no symbolic link among its components (below the repository root) and none inside it, no regular file with another
    hard link, nothing but files and directories; an existing one is emptied (a leftover of an earlier run), so a program cannot
    follow a planted link out of build/ and every output below is created new. Anything unsafe is a SetupError (exit 2) and
    nothing is touched."""
    try:
        p = cd_check.under_build(path, ROOT)
    except cd_check.SetupError as e:
        raise SetupError(str(e)) from e
    if p.exists():
        if not p.is_dir():
            raise SetupError(f"{path}: not a directory")
        for dirpath, dirs, files in os.walk(p, followlinks=False):
            for name in dirs + files:
                st = os.lstat(os.path.join(dirpath, name))
                if stat.S_ISLNK(st.st_mode):
                    raise SetupError(f"{os.path.join(dirpath, name)}: a symbolic link (remove it, then rerun)")
                if stat.S_ISREG(st.st_mode) and st.st_nlink != 1:
                    raise SetupError(f"{os.path.join(dirpath, name)}: a file with another hard link (remove it, then rerun)")
                if not (stat.S_ISREG(st.st_mode) or stat.S_ISDIR(st.st_mode)):
                    raise SetupError(f"{os.path.join(dirpath, name)}: neither a plain file nor a directory")
        try:
            shutil.rmtree(p)
        except OSError as e:
            raise SetupError(f"{path}: cannot empty it: {e}") from e
    try:
        p.mkdir(parents=True)
    except OSError as e:
        raise SetupError(f"{path}: cannot create it: {e}") from e
    return p


def read_log(path):
    """The text of a wrapper's log, opened without following a link; None when it is missing or not a plain file."""
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW)
    except OSError:
        return None
    with os.fdopen(fd, "rb") as f:
        if not stat.S_ISREG(os.fstat(f.fileno()).st_mode):
            return None
        return f.read().decode("utf-8", "replace")


SIGNAL_GRACE = 0.75     # seconds from a forwarded signal to the SIGKILL of the group; `ci_local.sh` kills this script 2 s after its TERM


def stop_group(pgid, grace, guard, signal_grace=SIGNAL_GRACE, poll=0.05):
    """SIGINT every process of group `pgid`, SIGKILL what is left `grace` seconds later, but no later than `signal_grace` seconds after a
    terminating signal reached this script (`guard.signum`, seen at a poll): the group must be forcibly gone before `ci_local.sh`'s
    SIGKILL can end this script (TERM, 2 s, KILL; the group is in a session of its own, nothing else would stop it). A child that
    ignores SIGINT is killed at the deadline, and so is every descendant of the group then, whatever its session (`descendants`:
    m7-harden6 r1)."""
    def members():
        return smoke.permute_guard.group_members(pgid)
    if not members():
        return
    try:
        os.killpg(pgid, signal.SIGINT)
    except ProcessLookupError:
        return
    deadline = time.monotonic() + grace
    while members():
        now = time.monotonic()
        if guard.signum is not None:
            deadline = min(deadline, now + signal_grace)
            signal_grace = float("inf")          # the signal's deadline is set once, at the first poll that sees it
        if now >= deadline:
            break
        time.sleep(poll)
    if members():
        # m7-harden6 r1: the descendants first, read while the group still holds them (a SIGKILLed parent's children go to the
        # subreaper and the link is lost): a supervisor in the group (game_run.py) that a loaded host has not let finish its own
        # cleanup by the deadline would otherwise leave its program's group, in a session of its own, running forever
        tree = descendants(pgid)
        for pid in tree:
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
        try:
            os.killpg(pgid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        end = time.monotonic() + 5
        while (members() or any(alive_pid(p) for p in tree)) and time.monotonic() < end:
            time.sleep(poll)


def proc_table():
    """{pid: (ppid, pgid, state)} of every process /proc lists now (one that exits mid-read is left out)."""
    table = {}
    for name in os.listdir("/proc"):
        if not name.isdigit():
            continue
        try:
            with open(f"/proc/{name}/stat") as f:
                fields = f.read().rsplit(")", 1)[1].split()
        except (OSError, IndexError):
            continue
        table[int(name)] = (int(fields[1]), int(fields[2]), fields[0])
    return table


def descendants(pgid):
    """Pids of every live process descended from a member of group `pgid` but outside it, whatever its group or session (one
    /proc snapshot; zombies left out). A grandchild in a session of its own is still a descendant as long as its parent lives."""
    table = proc_table()
    kids = {}
    for pid, (ppid, _pg, _st) in table.items():
        kids.setdefault(ppid, []).append(pid)
    todo = [pid for pid, (_pp, pg, _st) in table.items() if pg == pgid]
    seen = set(todo)
    out = []
    while todo:
        for k in kids.get(todo.pop(), []):
            if k not in seen:
                seen.add(k)
                todo.append(k)
                if table[k][1] != pgid and table[k][2] not in "ZX":
                    out.append(k)
    return out


def alive_pid(pid):
    """True while `pid` exists and is no zombie."""
    try:
        with open(f"/proc/{pid}/stat") as f:
            return f.read().rsplit(")", 1)[1].split()[0] not in "ZX"
    except (OSError, IndexError):
        return False


def run(argv, env, timeout, cwd=None, grace=5.0, poll=0.1, signal_grace=SIGNAL_GRACE):
    """(exit code or None for a timeout, stdout, stderr, seconds). The program runs in a process group of its own; on a timeout, and
    on SIGINT/SIGTERM/SIGHUP reaching this script (then `smoke.Terminated` is raised after the cleanup), the whole group is stopped
    (SIGINT, then SIGKILL `grace` seconds later, or `signal_grace` after a signal, whichever is first: `stop_group`), so a wrapper's
    own child cannot outlive it. A terminal's Ctrl-C and `ci_local.sh`'s group kill reach this script, not the child's session: the
    handler does the forwarding, and finishes before ci_local's SIGKILL."""
    t0 = time.monotonic()
    cwd = ROOT if cwd is None else cwd
    with smoke.terminate_guard() as guard:
        guard.check()
        try:
            child = subprocess.Popen(["nice", "-n", "10"] + argv, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                     text=True, errors="replace", start_new_session=True)
        except OSError as e:
            raise SetupError(f"cannot run {argv[0]}: {e}") from e
        out = err = ""
        timed_out = False
        try:
            while True:
                guard.check()
                try:
                    out, err = child.communicate(timeout=poll)
                    break
                except subprocess.TimeoutExpired:
                    if time.monotonic() - t0 >= timeout:
                        timed_out = True
                        break
        finally:
            # also when the program exited: a descendant it left in the group is not allowed to live on
            stop_group(child.pid, grace, guard, signal_grace)
            if child.poll() is None:
                try:
                    child.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    pass
        if timed_out:
            try:
                out, err = child.communicate(timeout=5)
            except (subprocess.TimeoutExpired, ValueError):
                pass
        guard.check()
    return (None if timed_out else child.returncode), out or "", err or "", time.monotonic() - t0


def last_line(text):
    lines = [l for l in text.splitlines() if l.strip()]
    return lines[-1] if lines else ""


class Report:
    def __init__(self):
        self.programs = 0
        self.controls = 0
        self.failed = []

    def ok(self, name, secs, detail):
        print(f"pc-san: {name} ok ({secs:.1f} s): {detail}")

    def fail(self, name, why, out="", err=""):
        self.failed.append(name)
        print(f"pc-san: {name} FAIL: {why}")
        if err.strip():
            print(tail(err))
        elif out.strip():
            print(tail(out, 10))


def check_program(rep, name, argv, env, timeout, summary=None):
    """One program: exit 0, no sanitizer report, a PASS line (`summary`: a regex of the line it must print, default `PASS`)."""
    rep.programs += 1
    code, out, err, secs = run(argv, env, timeout)
    if code is None:
        rep.fail(name, f"timeout after {timeout} s", out, err)
    elif code != 0:
        rep.fail(name, f"exit {code}", out, err)
    elif SANITIZER_REPORT.search(err):
        rep.fail(name, "exit 0 but a sanitizer report on stderr", out, err)
    elif not re.search(summary or r"\bPASS\b", last_line(out)):
        rep.fail(name, f"no PASS line (last: {last_line(out)[:100]!r})", out, err)
    else:
        rep.ok(name, secs, last_line(out)[:110])


def run_functest(rep, build, env, timeout, jobs, farm=False, local_in_window=False, mjs=False):
    """The sanitized `pc_functest` as one program of the count, run one function per process by `functest_par.py` (the scheduler `make pc-test`
    uses: `--list`, `--only F`, longest first, process groups, timeouts, nice 19, the PC_JOBS cap). Differences from the normal run: the children
    inherit `env` (ASAN_OPTIONS/UBSAN_OPTIONS), `--mem-gb 0` (ASan reserves terabytes of address space, so RLIMIT_AS cannot bound a child; `jobs` bounds
    the memory instead), `--times` is a file of the sanitized timings under the build directory, and a child also fails on any sanitizer report in its
    output (`--fail-on`), so one function's finding does not hide the others (UBSan halts the child, not the run) and every failing function is listed
    with its whole output. The program passes only on functest_par's own PASS line."""
    rel = build.relative_to(ROOT).as_posix()
    rep.programs += 1
    name = "pc_functest"
    argv = [PYTHON, str(ROOT / "tools" / "pc" / "functest_par.py"), "-j", str(jobs), "--binary", f"{rel}/pc_functest",
            "--times", f"{rel}/functest-times.json", "--mem-gb", "0", "--timeout", str(int(timeout * FUNCTEST_CHILD_FACTOR)),
            "--fail-on", SANITIZER_REPORT.pattern, "--deadline", str(int(timeout * FUNCTEST_FACTOR))]
    if mjs:
        argv = [PYTHON, str(ROOT / "tools/pc/functest_farm.py"), "--san", "--binary", f"{rel}/pc_functest",
                "-j", str(min(16, max(1, jobs))), "--timeout", str(int(timeout * FUNCTEST_CHILD_FACTOR)),
                "--deadline", str(min(14400, int(timeout * FUNCTEST_FARM_FACTOR)))]
        if os.environ.get('MJS_NODE') or os.environ.get('MJS_JOB_ID'):
            argv.append('--local')
    if farm:        # the same verdict rules, computed from the result files of jobs on the compute farm (tools/pc/functest_farm.py: --san sets the options and pattern above)
        argv = [PYTHON, str(ROOT / "tools" / "pc" / "functest_farm.py"), "--san", "--binary", f"{rel}/pc_functest",
                "--timeout", str(int(timeout * FUNCTEST_FARM_CHILD_FACTOR)), "--cap-times", "build/pc/functest-farm-times.json", "--deadline", str(int(timeout * FUNCTEST_FARM_FACTOR))]
        if local_in_window:     # legacy protocol arguments; --local-in-window is not local opt-in in the MJS CLI
            # Historical cap values are retained here; this branch is not an MJS routing substitute.
            argv += ["--local-in-window", "--local-timeout", str(int(timeout * FUNCTEST_CHILD_FACTOR)),
                     "--local-deadline", str(int(timeout * FUNCTEST_FALLBACK_FACTOR * 0.9))]
    # local: the whole-run cap is functest_par's --deadline, counted from its machine-wide slot (tools/localslot.py) and raised by each rerun's cap
    # (m7-localload1), so the wait for a slot and the reruns never count against it here: no second clock
    total = (min(14400, timeout * FUNCTEST_FARM_FACTOR) + FUNCTEST_FARM_HEADROOM if mjs else
             timeout * FUNCTEST_FARM_FACTOR + FUNCTEST_FARM_HEADROOM if farm else math.inf)
    code, out, err, secs = run(argv, env, total)
    line = last_line(out)
    pattern = (r"pc-functest(?: MJS)?: PASS" if mjs else
               r"pc-functest (?:FARM|LOCAL)(?: QUICK)?: PASS" if farm else r"pc-functest: PASS")
    if code == 0 and re.match(pattern, line):
        # the farm line whole, never clipped (m7-farmid1: its group ids and rev end it, the `Tested:` line quotes them; m7-farmid1fix: 24 groups pass 300 characters)
        rep.ok(name, secs, line if farm or mjs else f"{line[:80]}; {jobs} at once")
        return
    # functest_par prints a `--- NAME: FAIL (...)` heading and the whole output of each failing function as it finishes, so those headings name the
    # failures also when the run was cut short (the total timeout, a signal) and there is no summary line
    funcs = re.findall(r"^--- (\S+): FAIL\b", out, re.M)
    m = re.search(r"; failed: (.*)$", line)
    if not funcs and m:
        funcs = re.findall(r"(\w+) \(", m.group(1))
    funcs = sorted(set(funcs))              # the headings come in completion order, which varies with the jobs: one fixed order for the label
    label = f"{name} [{', '.join(funcs)}]" if funcs else name
    rep.failed.append(label)
    if not farm and "; whole-run deadline: " in line:      # functest_par's own --deadline (local): the same words as the farm's total timeout
        code, total = None, timeout * FUNCTEST_FACTOR
    why = f"timeout after {total:g} s (the failures found before it are below)" if code is None else f"exit {code}: {line[:200]}"
    print(f"pc-san: {label} FAIL: {why}")
    if out.strip():
        print(out.rstrip("\n"))             # every failing function's whole output, as functest_par printed it
    if err.strip():
        print(tail(err, 10))


def run_controls(rep, build, env, timeout):
    prog = str(build / "pc_santest")
    for control, report in CONTROLS:
        rep.controls += 1
        name = f"control {control}"
        code, out, err, secs = run([prog, control], env, timeout)
        if report is None:
            if code == 0 and "PASS" in out and not SANITIZER_REPORT.search(err):
                rep.ok(name, secs, "ran clean")
            else:
                rep.fail(name, f"the clean control did not pass (exit {code})", out, err)
        elif code in (0, None):
            rep.fail(name, "the sanitizer did not stop it: the tree is not instrumented for this", out, err)
        elif not re.search(report, err):
            rep.fail(name, f"failed (exit {code}) but without the expected report /{report}/", out, err)
        else:
            rep.ok(name, secs, f"stopped by /{report}/ (exit {code})")


def gte_stream(path, count):
    import gte_vectors as gv     # noqa: PLC0415
    n_ops = 0
    with open(path, "wb") as f:
        for v in gv.generate(gv.DEFAULT_SEED, count):
            f.write(gv.pack_ops(v.ops))
            n_ops += len(v.ops)
    return n_ops


def run_replay(rep, build, env, timeout, count):
    work = build / "gte"                     # prepared (fresh, link-free) by main()
    vec, ours, theirs = work / "vectors.bin", work / "san.out", work / "normal.out"
    t0 = time.monotonic()
    n_ops = gte_stream(vec, count)
    gen_s = time.monotonic() - t0
    prog = str(build / "pc_gtetest")
    rep.programs += 1
    name = "pc_gtetest --replay"
    code, out, err, secs = run([prog, "--replay", str(vec), str(ours)], env, timeout)
    if code is None or code != 0:
        rep.fail(name, "timeout" if code is None else f"exit {code}", out, err)
        return
    if SANITIZER_REPORT.search(err):
        rep.fail(name, "exit 0 but a sanitizer report on stderr", out, err)
        return
    if ours.stat().st_size != 4 * n_ops:
        rep.fail(name, f"wrote {ours.stat().st_size} bytes, expected {4 * n_ops}")
        return
    normal = ROOT / NORMAL_REPLAY
    if not normal.is_file():
        rep.ok(name, secs, f"{n_ops} operations replayed (stream {gen_s:.0f} s); the normal build's replay is not built: output not compared")
        return
    code, out, err, _ = run([str(normal), "--replay", str(vec), str(theirs)], env, timeout)
    if code != 0:
        rep.fail(name, f"the normal build's replay failed (exit {code})", out, err)
    elif ours.read_bytes() != theirs.read_bytes():
        rep.fail(name, "the sanitized replay's output differs from the normal build's")
    else:
        rep.ok(name, secs, f"{n_ops} operations (stream {gen_s:.0f} s), output identical to the normal build's")


# (wrapper, check program, its --out directory, label, the log the wrapper writes there: the check program's stdout and stderr go
# there, not to the wrapper's own output, so a sanitizer report in a child can only be seen in it)
WRAPPERS = (("cd_check.py", "pc_cdcheck", "cd", "pc-cd", "cdcheck.log"),
            ("xa_check.py", "pc_xacheck", "xa", "pc-xa", "xacheck.log"),
            ("data_check.py", "pc_datacheck", "data", "pc-data", "datacheck.log"),
            ("gtelib_check.py", "pc_libgtetest", "gtelib", "pc-gtelib", "gtelib.log"))


def run_wrappers(rep, build, env, timeout):
    """`make pc-cd/pc-xa/pc-data/pc-gtelib` on the sanitized check programs. The output directories were made fresh by main(), so a log that
    exists afterwards is this run's: it is scanned for sanitizer reports even when the wrapper's verdict is PASS or the wrapper
    judged an expected failure (the CD check's negative runs) as the pass it wants."""
    rel = build.relative_to(ROOT).as_posix()
    for tool, prog, out_dir, label, log_name in WRAPPERS:
        rep.programs += 1
        name = f"{label} on {prog}"
        code, out, err, secs = run([PYTHON, str(ROOT / "tools" / "pc" / tool), "--program", f"{rel}/{prog}",
                                    "--out", f"{rel}/{out_dir}", "--no-build"], env, timeout)
        line = last_line(out)
        log = read_log(build / out_dir / log_name)
        if code is None:
            rep.fail(name, f"timeout after {timeout} s", out, err)
        elif code != 0:
            rep.fail(name, f"exit {code}: {line[:120]}", out, err)
        elif SANITIZER_REPORT.search(err + out):
            rep.fail(name, "exit 0 but a sanitizer report", out, err)
        elif log is None:
            rep.fail(name, f"exit 0 but no log {rel}/{out_dir}/{log_name}: the child programs' stderr cannot be checked", out, err)
        elif SANITIZER_REPORT.search(log):
            rep.fail(name, f"a sanitizer report in {rel}/{out_dir}/{log_name} (the wrapper said: {line[:60]!r})", "", tail(log, 20))
        elif not line.startswith(f"{label}: PASS"):
            rep.fail(name, f"no PASS line (last: {line[:100]!r})", out, err)
        else:
            rep.ok(name, secs, line[:110])


GAME_PRESSES = ("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS")
GAME_FRAMES = "9000"


def run_game(rep, build, env, timeout, chd=None):
    """The sanitized `pc_game` on the scripted path (docs/pc-port/sanitizers.md, "Sanitizers"): `game_run.py` runs it on the disc image with a scratch
    card; a stop at a `pc_missing_*` stub or a return with the frame bound is a pass (exit 0), a sanitizer report in the program's output
    or its log is not (a UBSan report stops the program, so it is also a nonzero exit; an ASan leak report at exit is only text).
    Three groups nest here (this script, `game_run.py`, the game in a session of its own): a signal to this script reaches `game_run.py`
    only, and `game_run.py` stops the game's group itself within its SIGNAL_GRACE, inside `run()`'s 0.75 s."""
    rel = build.relative_to(ROOT).as_posix()
    rep.programs += 1
    name = "pc_game (scripted path) via game_run.py" + (" --chd" if chd else "")
    sub = "game-chd" if chd else "game"     # `chd`: the same run with `--chd`, the disc read through libchdr
    log_rel = f"{rel}/{sub}/pc_game.log"
    code, out, err, secs = run([PYTHON, str(ROOT / "tools" / "pc" / "game_run.py"), "--program", f"{rel}/pc_game", "--log", log_rel,
                                *(["--chd", chd] if chd else []),
                                *GAME_PRESSES, "--frames", GAME_FRAMES, "--timeout", str(int(timeout))], env, timeout + 30)
    log = read_log(build / sub / "pc_game.log")
    stop = next((l for l in out.splitlines() if l.startswith("pc-game: stopped at pc_missing_")
                 or l.startswith("pc-game: exited with status 0")), None)
    if code is None:
        rep.fail(name, f"timeout after {timeout} s", out, err)
    elif code != 0:
        rep.fail(name, f"exit {code}: {last_line(out)[:120]}", out, err)
    elif SANITIZER_REPORT.search(err + out):
        rep.fail(name, "exit 0 but a sanitizer report", out, err)
    elif log is None:
        rep.fail(name, f"exit 0 but no log {log_rel}: the program's stderr cannot be checked", out, err)
    elif SANITIZER_REPORT.search(log):
        rep.fail(name, f"a sanitizer report in {log_rel}", "", tail(log, 20))
    elif stop is None:
        rep.fail(name, f"no pc_missing_* stop and no return (last: {last_line(out)[:100]!r})", out, err)
    elif "pc-game: presses: all 2 went down" not in out:
        rep.fail(name, "the scripted presses did not all go down", out, err)
    else:
        rep.ok(name, secs, stop[:110])


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run every PC test and check program of the ASan+UBSan tree.")
    ap.add_argument("--build-dir", default=DEFAULT_DIR, help="the sanitizer tree (default %(default)s)")
    ap.add_argument("--gte-count", type=int, default=None, help="vectors of the GTE replay stream (default: all, 60,000)")
    ap.add_argument("--no-disc", action="store_true", help="skip the check programs on the disc image")
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help="wall-clock seconds per program (default %(default)s; pc_functest: each function twice that, the whole run four times; with --functest-farm each function four times that, the whole run 32 times)")
    ap.add_argument("--functest-mjs", action="store_true", help="fan out sanitized functions on MJS from clean committed HEAD; dirty/unavailable/custom-binary gaps stop with exit 2 (report it); inside MJS use its backend")
    ap.add_argument("--functest-farm", action="store_true", help="legacy compatibility path; use --functest-mjs or whole-suite make pc-san-test-mjs; report MJS gaps")
    ap.add_argument("--functest-local-in-window", action="store_true", help="legacy compatibility arguments with --functest-farm; does not opt into local execution; report MJS gaps")
    ap.add_argument("--functest-jobs", type=int, default=FUNCTEST_JOBS, help="pc_functest children at once (default %(default)s, clamped by functest_par to 1..PC_JOBS)")
    args = ap.parse_args(argv)
    if args.functest_farm:
        import farm_gate
        farm_gate.require()
    try:
        build = (ROOT / args.build_dir).resolve()
        if not build.is_relative_to((ROOT / "build").resolve()):
            raise SetupError(f"--build-dir {args.build_dir}: not under build/")
        try:
            cd_check.under_build(args.build_dir, ROOT)             # and no symbolic link on the way
        except cd_check.SetupError as e:
            raise SetupError(str(e)) from e
        names = ["pc_selftest", "pc_gputest", "pc_gpusoft", "pc_gtetest", "pc_cdtest", "pc_xatest", "pc_xaplay", "pc_padtest",
                 "pc_padinput", "pc_datatest", "pc_threadtest", "pc_libgtetest", "pc_sndtest", "pc_sputest", "pc_videotest", "pc_functest", "pc_cardtest",
                 "pc_santest", "pc_launcher_demo",
                 "pc_cdcheck", "pc_xacheck", "pc_datacheck", "pc_game"]
        missing = [n for n in names if not (build / n).is_file()]
        if missing:
            raise SetupError(f"not built in {args.build_dir}: {', '.join(missing)} (run `make pc-san`)")
        import gte_vectors as gv     # noqa: PLC0415
        count = args.gte_count if args.gte_count is not None else gv.DEFAULT_COUNT
        if count < 1:
            raise SetupError("--gte-count must be at least 1")
        wrappers_run = not args.no_disc and (ROOT / CUE).is_file() and (ROOT / DISC_XML).is_file()
        chd_run = not args.no_disc and (ROOT / CHD).is_file()
        # every output directory is checked and made fresh before anything runs or is written
        w = build.relative_to(ROOT).as_posix()
        for d in ["gte", "cdtest-work", "xatest-work", "padtest-work"] + ([o for _, _, o, _, _ in WRAPPERS] + ["game"] if wrappers_run else []) + (["game-chd"] if chd_run else []):
            prepare_dir(f"{w}/{d}")
        env = environment()
        rep = Report()
        t0 = time.monotonic()
        t = args.timeout

        run_controls(rep, build, env, t)
        check_program(rep, "pc_selftest", [str(build / "pc_selftest")], env, t, r"pc-selftest: PASS")
        check_program(rep, "pc_gputest", [str(build / "pc_gputest")], env, t, r"pc-gputest: PASS")
        check_program(rep, "pc_gpusoft", [str(build / "pc_gpusoft")], env, t, r"pc-gpusoft: PASS")
        check_program(rep, "pc_gtetest", [str(build / "pc_gtetest")], env, t, r"pc-gtetest: PASS")
        check_program(rep, "pc_cdtest", [str(build / "pc_cdtest"), f"{w}/cdtest-work"], env, t, r"pc-cdtest: PASS")
        check_program(rep, "pc_xatest", [str(build / "pc_xatest"), f"{w}/xatest-work"], env, t, r"pc-xatest: PASS")
        play_args = ROOT / w / "xatest-work" / "play.args"
        if play_args.is_file():
            check_program(rep, "pc_xaplay --dummy", [str(build / "pc_xaplay"), "--dummy"] + shlex.split(play_args.read_text()),
                          env, t, r"pc-xaplay: PASS")
        else:
            rep.programs += 1
            rep.fail("pc_xaplay --dummy", f"{w}/xatest-work/play.args is missing (pc_xatest writes it)")
        check_program(rep, "pc_padtest", [str(build / "pc_padtest"), f"{w}/padtest-work"], env, t, r"pc-padtest: PASS")
        check_program(rep, "pc_padinput", [str(build / "pc_padinput")], env, t, r"pc-padinput: PASS")
        check_program(rep, "pc_datatest", [str(build / "pc_datatest")], env, t, r"pc-datatest: PASS")
        check_program(rep, "pc_threadtest", [str(build / "pc_threadtest")], env, t, r"pc-threadtest: PASS")
        check_program(rep, "pc_libgtetest", [str(build / "pc_libgtetest")], env, t, r"pc-libgtetest: PASS")
        with scratch("pc") as work:
            sound_env = dict(env, MML_TMPDIR=str(work), TMPDIR=str(work))
            check_program(rep, "pc_sndtest", [str(build / "pc_sndtest")], sound_env, t, r"pc-sndtest: PASS")
        check_program(rep, "pc_sputest", [str(build / "pc_sputest")], env, t, r"pc-sputest: PASS")
        check_program(rep, "pc_videotest", [str(build / "pc_videotest"), f"{w}/videotest-work"], env, t, r"pc-videotest: PASS")
        with scratch("pc") as work:
            launcher_env = dict(env, TMPDIR=str(work))
            check_program(rep, "pc_launcher_demo", [str(build / "pc_launcher_demo"), "--test"],
                          launcher_env, t, r"pc-launcher-demo: PASS")
        run_functest(rep, build, env, t, args.functest_jobs, args.functest_farm, args.functest_local_in_window, mjs=args.functest_mjs)
        check_program(rep, "pc_cardtest", [str(build / "pc_cardtest")], env, t, r"pc-cardtest: PASS")
        run_replay(rep, build, env, t, count)

        disc = "ran"
        if args.no_disc:
            disc = "skipped (--no-disc)"
        elif not wrappers_run:
            disc = f"SKIPPED (no {CUE} or {DISC_XML}: make extract)"
            print(f"pc-san: the check programs on the disc image are skipped: {disc}")
        else:
            run_wrappers(rep, build, env, t)
            run_game(rep, build, env, t)
        chd = "ran" if chd_run else ("skipped (--no-disc)" if args.no_disc else f"SKIPPED (no {CHD})")
        if chd_run:
            run_game(rep, build, env, t, chd=CHD)
        elif not args.no_disc:
            print(f"pc-san: the game run on the CHD is skipped: {chd}")
        secs = time.monotonic() - t0
    except SetupError as e:
        print(f"pc-san: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-san: stopped by signal {e.signum}; the running program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    summary = (f"{rep.programs} programs, {rep.controls} negative controls, ASAN_OPTIONS={env['ASAN_OPTIONS']}, "
               f"disc checks {disc}, CHD game run {chd}, {secs:.0f} s")
    if rep.failed:
        print(f"pc-san: FAIL ({len(rep.failed)} failed: {', '.join(rep.failed)}; {summary})")
        return 1
    print(f"pc-san: PASS ({summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
