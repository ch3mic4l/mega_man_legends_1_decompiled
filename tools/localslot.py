#!/usr/bin/env python3
"""Machine-wide slots for the heavy local test phase (m7-localload1; docs/commands.md).

The parallel `pc_functest` phase (tools/pc/functest_par.py's pool: `make pc-test`, `make pc-san-test`, servbot tip tests, ci_local steps,
functest_farm's explicit or inside-MJS backend) takes one of N slots before it starts any child, so at most N such runs share this machine at once
(32 cores, each run at -j16). A slot is an exclusive `flock` on `slot-K.lock` under `~/.cache/mml-tmp/localslots/` ($MML_TMPDIR moves the
root, $MML_LOCAL_SLOT_DIR the folder itself); the kernel drops the lock when its holder dies, so there is no stale state. Next to each lock,
`slot-K.info` names the holder (pid, cwd, command) for the waiting line.
Heavy suites run in MJS; these slots do not authorize automatic local fallback.

  $MML_LOCAL_SLOTS   N slots (default 2); 0 = no gate.
  $MML_LOCAL_SLOT_HOLDER  set by a holder for its children: a nested caller whose ancestor holds a slot takes none (one slot per run).

Under pytest ($PYTEST_CURRENT_TEST) without $MML_LOCAL_SLOT_DIR the gate is off: a test never waits on, or takes, a real suite's slot.

  .venv/bin/python tools/localslot.py      # list the slots and their holders (exit 0)
"""
import fcntl
import os
import sys
import time
from contextlib import contextmanager
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from mml_temp import temp_root  # noqa: E402

DEFAULT_SLOTS = 2
ENV_SLOTS = "MML_LOCAL_SLOTS"
ENV_DIR = "MML_LOCAL_SLOT_DIR"
ENV_HOLDER = "MML_LOCAL_SLOT_HOLDER"
REMIND = 300.0          # seconds between "still waiting" lines


class Cancelled(Exception):
    """The caller's cancel test turned true while it waited."""


def slot_count():
    raw = os.environ.get(ENV_SLOTS, "").strip()
    if not raw:
        return DEFAULT_SLOTS
    try:
        return max(0, int(raw))
    except ValueError:
        print(f"localslot: ${ENV_SLOTS}={raw!r} is not a number; using {DEFAULT_SLOTS}", file=sys.stderr)
        return DEFAULT_SLOTS


def slot_dir():
    d = os.environ.get(ENV_DIR)
    return Path(d).expanduser() if d else temp_root() / "localslots"


def gate_off_reason():
    """Why no slot is taken ("" = take one)."""
    if slot_count() == 0:
        return f"${ENV_SLOTS}=0"
    if os.environ.get("PYTEST_CURRENT_TEST") and not os.environ.get(ENV_DIR):
        return "under pytest"
    holder = os.environ.get(ENV_HOLDER, "")
    if holder.isdigit() and int(holder) in ancestors():
        return f"ancestor {holder} holds one"
    return ""


def ancestors(pid=None):
    """This process and its ancestors' pids (Linux /proc; elsewhere only this pid and its parent)."""
    pid = pid or os.getpid()
    seen = []
    while pid > 1 and pid not in seen:
        seen.append(pid)
        try:
            stat = Path(f"/proc/{pid}/stat").read_text()
            pid = int(stat.rsplit(")", 1)[1].split()[1])
        except (OSError, ValueError, IndexError):
            if len(seen) == 1:
                seen.append(os.getppid())
            break
    return seen


def holders(d, n):
    """The info text of each slot that is held now (a lock we cannot take), slot order."""
    res = []
    for k in range(n):
        lock = d / f"slot-{k}.lock"
        try:
            fd = os.open(lock, os.O_RDWR | os.O_CREAT | os.O_CLOEXEC, 0o600)
        except OSError:
            continue
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            fcntl.flock(fd, fcntl.LOCK_UN)
        except BlockingIOError:
            try:
                res.append((d / f"slot-{k}.info").read_text().strip() or "?")
            except OSError:
                res.append("?")
        finally:
            os.close(fd)
    return res


def _try(d, n):
    for k in range(n):
        fd = os.open(d / f"slot-{k}.lock", os.O_RDWR | os.O_CREAT | os.O_CLOEXEC, 0o600)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return k, fd
        except BlockingIOError:
            os.close(fd)
    return None, None


def describe(pid=None):
    pid = pid or os.getpid()
    try:
        cmd = Path(f"/proc/{pid}/cmdline").read_bytes().replace(b"\0", b" ").decode("utf-8", "replace").strip()
    except OSError:
        cmd = " ".join(sys.argv)
    return f"{pid} in {os.getcwd()}: {cmd}"[:240]


@contextmanager
def hold(who, cancelled=lambda: False, poll=1.0, remind=REMIND, out=None):
    """Hold one slot for the block; yields the slot number (None when the gate is off for this caller). Waits as long as it takes,
    printing one line when it starts waiting and one every `remind` seconds; raises Cancelled when `cancelled()` turns true while waiting.
    While held, $MML_LOCAL_SLOT_HOLDER = this pid (children inherit it, so a nested caller takes none)."""
    out = out or sys.stderr
    off = gate_off_reason()
    if off:
        yield None
        return
    n, d = slot_count(), slot_dir()
    d.mkdir(parents=True, exist_ok=True)
    k, fd = _try(d, n)
    if fd is None:
        t0 = time.monotonic()
        print(f"{who}: waiting for a local test slot ({n} in use: {'; '.join(holders(d, n))})", file=out, flush=True)
        next_say = t0 + remind
        while fd is None:
            if cancelled():
                raise Cancelled()
            time.sleep(poll)
            k, fd = _try(d, n)
            if fd is None and time.monotonic() >= next_say:
                print(f"{who}: still waiting for a local test slot after {time.monotonic() - t0:.0f} s ({n} in use: {'; '.join(holders(d, n))})",
                      file=out, flush=True)
                next_say += remind
        print(f"{who}: got local test slot {k} after {time.monotonic() - t0:.0f} s", file=out, flush=True)
    old = os.environ.get(ENV_HOLDER)
    try:
        (d / f"slot-{k}.info").write_text(describe() + "\n")
        os.environ[ENV_HOLDER] = str(os.getpid())
        yield k
    finally:
        if old is None:
            os.environ.pop(ENV_HOLDER, None)
        else:
            os.environ[ENV_HOLDER] = old
        os.close(fd)        # releases the lock; the info file stays until the next holder overwrites it (only a held lock's info is read)


def main():
    n, d = slot_count(), slot_dir()
    off = gate_off_reason()
    print(f"localslot: {n} slot(s) in {d}" + (f"; gate off for this process ({off})" if off else ""))
    if n and d.is_dir():
        held = holders(d, n)
        print(f"localslot: {len(held)} in use" + "".join(f"\n  {h}" for h in held))
    return 0


if __name__ == "__main__":
    sys.exit(main())
