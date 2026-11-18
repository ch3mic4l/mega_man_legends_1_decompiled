#!/usr/bin/env python3
"""Run `pc_functest`'s functions in parallel: `pc_functest --list`, then every function as its own `pc_functest --only F` process
(docs/pc-port.md, "FUNCTIONAL equivalence tests"; docs/commands.md). `make pc-test` runs this in place of the serial full run.

  .venv/bin/python tools/pc/functest_par.py [-j N] [--timeout S] [--list-timeout S] [--mem-gb G] [-v] [--times FILE] [--binary PATH]
                                            [--fail-on REGEX] [--quick [--since REF] [--slow-over S]]

At most N processes at once (default and cap: `tools/pc/jobs.py`'s PC_JOBS, 16; the Makefile passes its clamped `$(PC_JOBS)`), each niced to 19,
in its own process group, with an address-space cap (RLIMIT_AS, default 4 GiB) and a wall-clock timeout (default 1800 s). The longest
functions start first (seconds of the last run, kept in `build/pc/functest-times.json`; a function with no recorded time goes first).
A failing function's whole output is printed, the others' only with `-v`. The last line is the same summary the serial program prints:
`pc-functest: PASS (N checks, M function(s))` or `pc-functest: FAIL (F of N checks, M function(s)); failed: ...`.
`--fail-on REGEX` (`make pc-san-test` passes the sanitizers' report pattern, with `--binary build/pc-san/pc_functest`, `--times build/pc-san/functest-times.json`
and `--mem-gb 0`: ASan reserves terabytes of address space, so RLIMIT_AS cannot bound it) fails a child whose output (stdout and stderr merged) matches
REGEX at all, whatever its exit status and PASS line say; the reason names the first matching line. The children inherit the environment, so
`ASAN_OPTIONS`/`UBSAN_OPTIONS` reach them.
A child passes only with exit 0, no `pc-functest: FAIL` line at all, and exactly one `pc-functest: PASS (N checks, 1 function(s))` line with
N > 0 (every real test makes checks); anything else is a failure with the reason.
`--quick` (`make pc-test-quick`) runs a subset (`functest_select.py`): the functions that depend (by the compiler's own dependency lists) on a file
changed since `--since REF` (default the merge-base with master, plus uncommitted changes) and every function whose last full run took
`--slow-over` seconds (default 30) or less or has no recorded time; the rest are listed as skipped. If git cannot say what changed, or a changed
file is shared code (runtime, harness, a header they include), every function runs. Its last line says what was done: `pc-functest QUICK: PASS
(N checks, M of T functions; K skipped, full run: make pc-test)` (or `FAIL`; `0 skipped, all run because ...`), never the full run's `pc-functest: PASS` line.
Exit 0 PASS, 1 FAIL (a child that fails, crashes, times out, or breaks that rule), 2 setup error (no binary, no usable or timely `--list`, a
`--times` file outside this checkout's `build/`, a child that cannot be started), 130 cancelled.
`--list` and every child run in their own process group; what is left of a group is killed when its leader exits (success, crash or timeout)
and on every exit of the runner. Ctrl-C and SIGTERM only set a flag that the run loop notices, so no started child is ever untracked.
"""
import argparse
import json
import os
import re
import resource
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / "tools"))
from mml_temp import scratch  # noqa: E402
from jobs import PC_JOBS as JOBS_MAX  # noqa: E402
import functest_select  # noqa: E402

BUILD_DIR = ROOT / "build"          # the only place the times file (and its .tmp) may live; tests point it elsewhere
DEFAULT_BINARY = BUILD_DIR / "pc/pc_functest"
DEFAULT_TIMES = BUILD_DIR / "pc/functest-times.json"
TIMEOUT = 1800.0
LIST_TIMEOUT = 60.0
MEM_GB = 4.0
SLOW_OVER = 30.0                    # --quick skips the functions whose last full run took longer than this many seconds

PASS_LINE_RE = re.compile(r"^pc-functest: PASS.*$", re.M)
PASS_RE = re.compile(r"^pc-functest: PASS \((\d+) checks?, (\d+) function\(s\)\)\s*$")
FAIL_LINE_RE = re.compile(r"^pc-functest: FAIL.*$", re.M)
FAIL_RE = re.compile(r"^pc-functest: FAIL \((\d+) of (\d+) checks?, (\d+) function\(s\)\)\s*$")


def clamp_jobs(value):
    """1..JOBS_MAX; above the cap becomes the cap, anything below 1 becomes 1 (the Makefile's PC_JOBS rule, for a number)."""
    return max(1, min(JOBS_MAX, int(value)))


def order(names, times):
    """Longest first by the recorded seconds; a function with no record first (its time is unknown, so it may be long); ties by name."""
    unknown = sorted(n for n in names if n not in times)
    known = sorted((n for n in names if n in times), key=lambda n: (-times[n], n))
    return unknown + known


def confine_times(path):
    """The resolved times file if it and its `.tmp` sibling both resolve (symlinks followed) to a file inside BUILD_DIR, else None."""
    build = BUILD_DIR.resolve()
    p = Path(path).resolve()
    tmp = p.with_name(p.name + ".tmp").resolve()
    if p == build or p.is_dir() or not p.is_relative_to(build) or not tmp.is_relative_to(build):
        return None
    return p


def load_times(path):
    try:
        data = json.loads(Path(path).read_text())
        return {k: float(v) for k, v in data.items()}
    except (OSError, ValueError, AttributeError, TypeError):
        return {}


def save_times(path, times):
    """`path` is the result of confine_times()."""
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_name(path.name + ".tmp")
        tmp.write_text(json.dumps(times, indent=0, sort_keys=True) + "\n")
        tmp.replace(path)
    except OSError as e:
        print(f"functest_par: cannot write {path}: {e}", file=sys.stderr)


def child_setup(mem_bytes):
    def setup():
        os.nice(19)
        if mem_bytes:
            resource.setrlimit(resource.RLIMIT_AS, (mem_bytes, mem_bytes))
    return setup


class Supervisor:
    """Owns every started child (`live`), the cancellation flag and the scratch directory. A context manager: SIGINT/SIGTERM handlers that
    only set `signum` (they never raise, so nothing can fire between a Popen and its registration), and on every exit, normal or not, the
    process group of each child still registered is killed and reaped and its output closed."""

    def __init__(self):
        self.live = []
        self.signum = None
        self.tmp = None

    def __enter__(self):
        self._tmp = scratch("functest")
        self.tmp = self._tmp.__enter__()
        self._old = {s: signal.signal(s, self._handler) for s in (signal.SIGINT, signal.SIGTERM)}
        return self

    def _handler(self, signum, frame):
        if self.signum is None:
            self.signum = signum

    def __exit__(self, *exc):
        try:
            for c in list(self.live):
                c.close()
        finally:
            for s, h in self._old.items():
                signal.signal(s, h)
            self._tmp.__exit__(*exc)
        return False


class Child:
    """One program in its own session and process group (pgid == pid), its output in a file. Registers itself in `sup.live` the moment
    Popen returns."""

    def __init__(self, sup, argv, label, mem_bytes):
        self.label = label
        self.sup = sup
        self.timed_out = False
        self.reaped = False
        self.seconds = None
        self.out = open(Path(sup.tmp) / (label + ".out"), "w+b")
        try:
            self.proc = subprocess.Popen(argv, stdout=self.out, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                         start_new_session=True, preexec_fn=child_setup(mem_bytes))
        except BaseException:
            self.out.close()
            raise
        sup.live.append(self)
        self.start = time.monotonic()

    def leader_exited(self):
        """True once the leader has exited, without reaping it (its pid, and so the pgid, cannot be reused until it is reaped)."""
        try:
            return os.waitid(os.P_PID, self.proc.pid, os.WEXITED | os.WNOHANG | os.WNOWAIT) is not None
        except ChildProcessError:
            return True

    def kill_group(self):
        if not self.reaped:
            try:
                os.killpg(self.proc.pid, signal.SIGKILL)
            except (ProcessLookupError, PermissionError):
                pass

    def reap(self):
        """Kill what is left of the group (before the leader is reaped, so the pgid is still ours), reap the leader, return its status."""
        self.kill_group()
        try:
            rc = self.proc.wait(timeout=30)
        except subprocess.TimeoutExpired:
            rc = -signal.SIGKILL
        self.reaped = True
        self.seconds = time.monotonic() - self.start
        return rc

    def text(self):
        self.out.flush()
        self.out.seek(0)
        return self.out.read().decode("utf-8", "replace")

    def close(self):
        """Unconditional cleanup: kill the group, reap the leader, close the output, forget the child."""
        try:
            if not self.reaped:
                self.reap()
        finally:
            if not self.out.closed:
                self.out.close()
            if self in self.sup.live:
                self.sup.live.remove(self)

    def poll(self, timeout):
        """None while running, else the exit status (the group is gone by then). Past `timeout` seconds the group is killed."""
        if not self.leader_exited():
            if time.monotonic() - self.start <= timeout:
                return None
            self.timed_out = True
        return self.reap()


def classify(rc, out, timed_out, seconds, fail_on=None):
    """(ok, checks, failed_checks, reason) of a finished one-function child. A pass is rc 0, no FAIL line at all, exactly one PASS line,
    naming exactly 1 function, with more than 0 checks, and (with `fail_on`, a compiled regex) no line matching it."""
    if timed_out:
        return False, 0, 0, f"timeout after {seconds:.0f} s"
    if rc < 0:
        try:
            sig = signal.Signals(-rc).name
        except ValueError:
            sig = str(-rc)
        return False, 0, 0, f"killed by {sig}"
    hit = fail_on.search(out) if fail_on else None
    if hit:
        line = next((l for l in out.splitlines() if fail_on.search(l)), hit.group(0)).strip()
        return False, 0, 0, f"output matches /{fail_on.pattern}/: {line[:150]}" if rc == 0 else f"exit {rc}, output matches /{fail_on.pattern}/: {line[:150]}"
    fail_lines, pass_lines = FAIL_LINE_RE.findall(out), PASS_LINE_RE.findall(out)
    if rc != 0:
        m = FAIL_RE.match(fail_lines[-1]) if fail_lines else None
        if m:
            return False, int(m.group(2)), int(m.group(1)), f"exit {rc}"
        return False, 0, 0, f"exit {rc}"
    if fail_lines:
        return False, 0, 0, "exit 0 with a FAIL line"
    if not pass_lines:
        return False, 0, 0, "exit 0 without a PASS line"
    if len(pass_lines) > 1:
        return False, 0, 0, f"exit 0 with {len(pass_lines)} PASS lines"
    m = PASS_RE.match(pass_lines[0])
    if not m:
        return False, 0, 0, "exit 0 with an unparsable PASS line"
    checks, funcs = int(m.group(1)), int(m.group(2))
    if funcs != 1:
        return False, 0, 0, f"exit 0 but the PASS line names {funcs} functions, not 1"
    if checks == 0:
        return False, 0, 0, "exit 0 but the PASS line has 0 checks"
    return True, checks, 0, ""


class Job(Child):
    def __init__(self, sup, name, binary, mem_bytes, fail_on=None):
        super().__init__(sup, [str(binary), "--only", name], name, mem_bytes)
        self.name = name
        self.fail_on = fail_on
        self.status = None
        self.output = ""

    def finish(self, rc):
        self.output = self.text()
        self.status = classify(rc, self.output, self.timed_out, self.seconds, self.fail_on)
        self.close()


def discover(sup, binary, timeout, mem_bytes, poll=0.05):
    """`binary --list` supervised like a job. Returns (names, "") or (None, reason); None with sup.signum set means cancelled."""
    c = Child(sup, [str(binary), "--list"], "list", mem_bytes)
    rc = None
    while rc is None:
        if sup.signum:
            return None, ""
        time.sleep(poll)
        rc = c.poll(timeout)
    if sup.signum:                      # a signal that landed in the iteration the list finished in still cancels
        return None, ""
    names = c.text().split()
    c.close()
    if c.timed_out:
        return None, f"`{binary} --list` timed out after {timeout:g} s"
    if rc != 0 or not names or len(set(names)) != len(names):
        return None, f"`{binary} --list` gave no usable list (exit {rc})"
    return names, ""


def quick_tail(quick, full="make pc-test"):
    """The end of the QUICK line: what was skipped, or why nothing was, and where the full run is (`full`: functest_farm.py names its own)."""
    _, skipped, why = quick
    return f"{skipped} skipped, " + (f"all run because {why}, " if why else "") + f"full run: {full}"


def run(sup, names, binary, jobs, timeout, mem_bytes, verbose, times_file, poll=0.05, out=None, quick=None, fail_on=None, full="make pc-test", caps=None):
    """Run every function of `names`; returns (exit code, summary line); (130, None) when cancelled. `quick` is None for a full run, else
    (listed, skipped, why): the number of functions `--list` gave, the number left out and, when the quick tier ran everything, the reason, for the
    summary line (`full`: the full run it names)."""
    out = out or sys.stdout
    times = load_times(times_file)
    pending = order(names, times)
    running, done = [], []
    while pending or running:
        if sup.signum:
            return 130, None
        while pending and len(running) < jobs and not sup.signum:
            running.append(Job(sup, pending.pop(0), binary, mem_bytes, fail_on))
        time.sleep(poll)
        for j in list(running):
            rc = j.poll(caps.get(j.name, timeout) if caps else timeout)      # caps: functest_farm.py --cap-times, a function's own timeout
            if rc is None:
                continue
            running.remove(j)
            j.finish(rc)
            done.append(j)
            ok, checks, _, reason = j.status
            if verbose:
                print(f"--- {j.name}: {'PASS' if ok else 'FAIL'} ({checks} checks, {j.seconds:.1f} s){'; ' + reason if reason else ''}", file=out)
                print(j.output, end="" if j.output.endswith("\n") else "\n", file=out)
            elif not ok:
                print(f"--- {j.name}: FAIL ({reason})", file=out)
                print(j.output, end="" if j.output.endswith("\n") else "\n", file=out)
            out.flush()
    if sup.signum:                      # a signal that landed in the last iteration still cancels: no times file, no PASS
        return 130, None
    for j in done:
        times[j.name] = round(j.seconds, 1)
    save_times(times_file, times)
    checks = sum(j.status[1] for j in done)
    failed = [j for j in done if not j.status[0]]
    if failed:
        bad = sum(j.status[2] for j in failed)
        names_ = ", ".join(f"{j.name} ({j.status[3]})" for j in sorted(failed, key=lambda j: j.name))
        if quick:
            return 1, f"pc-functest QUICK: FAIL ({bad} of {checks} checks, {len(done)} of {quick[0]} functions; {quick_tail(quick, full)}); failed: {names_}"
        return 1, f"pc-functest: FAIL ({bad} of {checks} checks, {len(done)} function(s)); failed: {names_}"
    if quick:
        return 0, f"pc-functest QUICK: PASS ({checks} checks, {len(done)} of {quick[0]} functions; {quick_tail(quick, full)})"
    return 0, f"pc-functest: PASS ({checks} checks, {len(done)} function(s))"


def quick_names(names, times, since, slow_over, root=ROOT, who="functest_par"):
    """The quick tier: (the names to run, the number skipped, why everything runs or ""). Prints what was selected because it changed, what changed
    but selects nothing and what was skipped (name and last seconds), to stderr, before anything runs. When it cannot tell what changed (git fails,
    a bad `--since`) or a changed file cannot be ruled out for any test (`functest_select.changed_tests`), every function runs and `why` says so."""
    base = since or functest_select.default_base(root)
    try:
        changed = functest_select.changed_files(root, base)
    except RuntimeError as e:
        why = f"cannot tell what changed since {base[:12]} ({' '.join(str(e).split())[:120]})"      # one line: it ends up in the summary
        print(f"{who}: --quick: {why}; every function runs", file=sys.stderr)
        return list(names), 0, why
    hit, unmapped, why = functest_select.changed_tests(root, names, changed)
    if why:
        print(f"{who}: --quick: {len(changed)} file(s) changed since {base[:12]}; every function runs: {why}", file=sys.stderr)
        return list(names), 0, why
    run_, skipped = functest_select.select(names, times, hit, slow_over)
    shown = sorted(hit)[:12]
    print(f"{who}: --quick: {len(changed)} file(s) changed since {base[:12]}; {len(hit)} function(s) selected as changed: "
          f"{', '.join(shown) or 'none'}{', ...' if len(hit) > len(shown) else ''}", file=sys.stderr)
    if unmapped:
        print(f"{who}: --quick: {len(unmapped)} changed file(s) select no test (only the full run covers them): {', '.join(unmapped[:8])}"
              f"{', ...' if len(unmapped) > 8 else ''}", file=sys.stderr)
    print(f"{who}: --quick: skipped (last full run over {slow_over:g} s, not changed): "
          f"{', '.join(f'{n} {t:.0f}s' for n, t in sorted(skipped, key=lambda x: -x[1])) or 'none'}", file=sys.stderr)
    return run_, len(skipped), ""


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("-j", "--jobs", type=int, default=JOBS_MAX, help="processes at once (clamped to 1..%d; default %d)" % (JOBS_MAX, JOBS_MAX))
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help="wall-clock seconds per function (default %(default)s)")
    ap.add_argument("--list-timeout", type=float, default=LIST_TIMEOUT, help="wall-clock seconds for `--list` (default %(default)s)")
    ap.add_argument("--mem-gb", type=float, default=MEM_GB, help="address-space cap per process in GiB, 0 = none (default %(default)s)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every function's output, not only a failure's")
    ap.add_argument("--times", default=str(DEFAULT_TIMES), help="file of the last run's seconds per function, must be inside build/ (default %(default)s)")
    ap.add_argument("--binary", default=str(DEFAULT_BINARY), help="the pc_functest program (default %(default)s)")
    ap.add_argument("--fail-on", default=None, metavar="REGEX", help="a child whose output matches this regular expression fails (default: none)")
    ap.add_argument("--quick", action="store_true", help="the quick tier: changed functions, and those the last full run took --slow-over seconds or less to run")
    ap.add_argument("--since", default=None, metavar="REF", help="with --quick: the base ref of 'changed' (default the merge-base of HEAD with master)")
    ap.add_argument("--slow-over", type=float, default=SLOW_OVER, metavar="S", help="with --quick: skip functions whose last recorded time is over S seconds (default %(default)s)")
    a = ap.parse_args(argv)
    if (a.since is not None or a.slow_over != SLOW_OVER) and not a.quick:
        ap.error("--since and --slow-over need --quick")
    try:
        fail_on = re.compile(a.fail_on) if a.fail_on else None
    except re.error as e:
        ap.error(f"--fail-on: {e}")
    binary = Path(a.binary)
    if not os.access(binary, os.X_OK):
        print(f"functest_par: {binary} is not built (make pc)", file=sys.stderr)
        return 2
    times_file = confine_times(a.times)
    if times_file is None:
        print(f"functest_par: --times {a.times} (or its .tmp) is not a file inside {BUILD_DIR.resolve()}; nothing was run", file=sys.stderr)
        return 2
    jobs = clamp_jobs(a.jobs)
    mem_bytes = int(a.mem_gb * (1 << 30))
    t0 = time.monotonic()
    try:
        with Supervisor() as sup:
            names, why = discover(sup, binary, a.list_timeout, mem_bytes)
            if names is None:
                if sup.signum:
                    print("functest_par: interrupted", file=sys.stderr)
                    return 130
                print(f"functest_par: {why}", file=sys.stderr)
                return 2
            listed, quick = len(names), None
            if a.quick:
                names, skipped, why = quick_names(names, load_times(times_file), a.since, a.slow_over)
                quick = (listed, skipped, why)
            code, line = run(sup, names, binary, jobs, a.timeout, mem_bytes, a.verbose, times_file, quick=quick, fail_on=fail_on)
            if line is None:
                print("functest_par: interrupted", file=sys.stderr)
                return code
    except OSError as e:
        print(f"functest_par: cannot start a test program: {e}; every running child was killed", file=sys.stderr)
        return 2
    print(line)
    print(f"functest_par: {len(names)} function(s) run, {jobs} at once, {time.monotonic() - t0:.0f} s wall", file=sys.stderr)
    return code


if __name__ == "__main__":
    sys.exit(main())
