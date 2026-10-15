#!/usr/bin/env python3
"""Run `pc_functest`'s functions in parallel: `pc_functest --list`, then every function as its own `pc_functest --only F` process
(docs/pc-port.md, "FUNCTIONAL equivalence tests"; docs/commands.md). `make pc-test` runs this in place of the serial full run.

  .venv/bin/python tools/pc/functest_par.py [-j N] [--timeout S] [--mem-gb G] [-v] [--times FILE] [--binary PATH]

At most N processes at once (default and cap: `tools/pc/jobs.py`'s PC_JOBS, 12; the Makefile passes its clamped `$(PC_JOBS)`), each niced to 19,
in its own process group, with an address-space cap (RLIMIT_AS, default 4 GiB) and a wall-clock timeout (default 1800 s). The longest
functions start first (seconds of the last run, kept in `build/pc/functest-times.json`; a function with no recorded time goes first).
A failing function's whole output is printed, the others' only with `-v`. The last line is the same summary the serial program prints:
`pc-functest: PASS (N checks, M function(s))` or `pc-functest: FAIL (F of N checks, M function(s)); failed: ...`.
Exit 0 PASS, 1 FAIL (a child that fails, crashes, times out, or exits 0 without a parsable PASS line), 2 setup error (no binary, no list).
Ctrl-C (or SIGTERM) kills every child's process group and exits 130.
"""
import argparse
import json
import os
import re
import resource
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from jobs import PC_JOBS as JOBS_MAX  # noqa: E402

DEFAULT_BINARY = ROOT / "build/pc/pc_functest"
DEFAULT_TIMES = ROOT / "build/pc/functest-times.json"
TIMEOUT = 1800.0
MEM_GB = 4.0

PASS_RE = re.compile(r"^pc-functest: PASS \((\d+) checks?, (\d+) function\(s\)\)\s*$", re.M)
FAIL_RE = re.compile(r"^pc-functest: FAIL \((\d+) of (\d+) checks?, (\d+) function\(s\)\)\s*$", re.M)


def clamp_jobs(value):
    """1..JOBS_MAX; above the cap becomes the cap, anything below 1 becomes 1 (the Makefile's PC_JOBS rule, for a number)."""
    return max(1, min(JOBS_MAX, int(value)))


def order(names, times):
    """Longest first by the recorded seconds; a function with no record first (its time is unknown, so it may be long); ties by name."""
    unknown = sorted(n for n in names if n not in times)
    known = sorted((n for n in names if n in times), key=lambda n: (-times[n], n))
    return unknown + known


def load_times(path):
    try:
        data = json.loads(Path(path).read_text())
        return {k: float(v) for k, v in data.items()}
    except (OSError, ValueError, AttributeError, TypeError):
        return {}


def save_times(path, times):
    try:
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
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


class Job:
    def __init__(self, name, binary, mem_bytes, tmpdir):
        self.name = name
        self.out = open(Path(tmpdir) / (name + ".out"), "w+b")
        self.start = time.monotonic()
        self.timed_out = False
        self.proc = subprocess.Popen([str(binary), "--only", name], stdout=self.out, stderr=subprocess.STDOUT,
                                     stdin=subprocess.DEVNULL, start_new_session=True, preexec_fn=child_setup(mem_bytes))
        self.seconds = None
        self.status = None  # (ok, checks, failed_checks, reason)

    def kill(self):
        try:
            os.killpg(self.proc.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass

    def text(self):
        self.out.flush()
        self.out.seek(0)
        return self.out.read().decode("utf-8", "replace")

    def finish(self, rc):
        """Classify a finished child (a timed-out one's group was already killed; a normal exit leaves no group to kill)."""
        self.seconds = time.monotonic() - self.start
        out = self.text()
        self.out.close()
        if self.timed_out:
            self.status = (False, 0, 0, f"timeout after {self.seconds:.0f} s")
        elif rc < 0:
            try:
                sig = signal.Signals(-rc).name
            except ValueError:
                sig = str(-rc)
            self.status = (False, 0, 0, f"killed by {sig}")
        else:
            p, f = PASS_RE.findall(out), FAIL_RE.findall(out)
            if rc == 0 and len(p) == 1 and not f:
                self.status = (True, int(p[0][0]), 0, "")
            elif f and rc != 0:
                self.status = (False, int(f[-1][1]), int(f[-1][0]), f"exit {rc}")
            elif rc == 0:
                self.status = (False, 0, 0, "exit 0 without a PASS line")
            else:
                self.status = (False, 0, 0, f"exit {rc}")
        self.output = out


def run(names, binary, jobs, timeout, mem_bytes, verbose, times_file, poll=0.05, out=None):
    """Run every function; returns (exit code, summary line)."""
    out = out or sys.stdout
    times = load_times(times_file)
    pending = order(names, times)
    running, done = [], []

    def kill_all(*_):
        for j in running:
            j.kill()
        raise KeyboardInterrupt

    old = signal.signal(signal.SIGTERM, kill_all)
    try:
        with tempfile.TemporaryDirectory(prefix="functest-par-") as tmp:
            while pending or running:
                while pending and len(running) < jobs:
                    running.append(Job(pending.pop(0), binary, mem_bytes, tmp))
                time.sleep(poll)
                now = time.monotonic()
                for j in list(running):
                    rc = j.proc.poll()
                    if rc is None and now - j.start > timeout:
                        j.timed_out = True
                        j.kill()
                        rc = j.proc.wait()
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
    except KeyboardInterrupt:
        for j in running:
            j.kill()
        print("functest_par: interrupted", file=sys.stderr)
        raise
    finally:
        signal.signal(signal.SIGTERM, old)
    for j in done:
        times[j.name] = round(j.seconds, 1)
    save_times(times_file, times)
    checks = sum(j.status[1] for j in done)
    failed = [j for j in done if not j.status[0]]
    if failed:
        bad = sum(j.status[2] for j in failed)
        names_ = ", ".join(f"{j.name} ({j.status[3]})" for j in sorted(failed, key=lambda j: j.name))
        return 1, f"pc-functest: FAIL ({bad} of {checks} checks, {len(done)} function(s)); failed: {names_}"
    return 0, f"pc-functest: PASS ({checks} checks, {len(done)} function(s))"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("-j", "--jobs", type=int, default=JOBS_MAX, help="processes at once (clamped to 1..%d; default %d)" % (JOBS_MAX, JOBS_MAX))
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help="wall-clock seconds per function (default %(default)s)")
    ap.add_argument("--mem-gb", type=float, default=MEM_GB, help="address-space cap per process in GiB, 0 = none (default %(default)s)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every function's output, not only a failure's")
    ap.add_argument("--times", default=str(DEFAULT_TIMES), help="file of the last run's seconds per function (default %(default)s)")
    ap.add_argument("--binary", default=str(DEFAULT_BINARY), help="the pc_functest program (default %(default)s)")
    a = ap.parse_args(argv)
    binary = Path(a.binary)
    if not os.access(binary, os.X_OK):
        print(f"functest_par: {binary} is not built (make pc)", file=sys.stderr)
        return 2
    r = subprocess.run([str(binary), "--list"], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    names = r.stdout.split()
    if r.returncode != 0 or not names or len(set(names)) != len(names):
        print(f"functest_par: `{binary} --list` gave no usable list (exit {r.returncode})", file=sys.stderr)
        return 2
    jobs = clamp_jobs(a.jobs)
    t0 = time.monotonic()
    try:
        code, line = run(names, binary, jobs, a.timeout, int(a.mem_gb * (1 << 30)), a.verbose, a.times)
    except KeyboardInterrupt:
        return 130
    print(line)
    print(f"functest_par: {len(names)} function(s), {jobs} at once, {time.monotonic() - t0:.0f} s wall", file=sys.stderr)
    return code


if __name__ == "__main__":
    sys.exit(main())
