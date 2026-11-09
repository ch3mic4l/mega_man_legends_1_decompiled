"""Whether a ninja target is out of date, for the tests that read build output: a stale output is the worktree's state, not a defect the test should report."""
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def out_of_date(target, ninja_file="build.ninja"):
    """True only when ninja says `target` has work to do; False when it cannot tell (no ninja, no build file)."""
    if shutil.which("ninja") is None or not (ROOT / ninja_file).is_file():
        return False
    r = subprocess.run(["ninja", "-f", ninja_file, "-n", target], cwd=ROOT, capture_output=True, text=True)
    return r.returncode == 0 and "no work to do" not in r.stdout
