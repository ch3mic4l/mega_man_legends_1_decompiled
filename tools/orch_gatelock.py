"""The gate lock (m7-gatelock1, 2026-11-17): `tools/orch/gate.sh` holds `.team/orch/gate.lock` exclusively with flock(1) for its whole
run (the gate number, its pid and start time written inside for humans); `tools/orch/mergetip.sh` holds it shared while it merges, so a
gate and a merge never run in master's tree at once. `tools/orch_automerge.py` and `tools/orch_wake.py` ask `gate_running()`.
Tests: tests/test_orch_automerge.py, tests/test_orch_wake.py, tests/test_orch_gatelock.py.
"""
import fcntl
from pathlib import Path

LOCK = ".team/orch/gate.lock"


def gate_running(root):
    """-> the running gate's number ('?' when the file names none) while a gate holds the lock, else None. A merge's shared hold is
    not a gate: this probe takes the lock shared, which only an exclusive (gate) hold refuses. Takes nothing it keeps."""
    try:
        f = open(Path(root) / LOCK)
    except OSError:
        return None
    with f:
        try:
            fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
        except OSError:
            words = f.read().split()
            return words[0] if words else "?"
        fcntl.flock(f, fcntl.LOCK_UN)
        return None
