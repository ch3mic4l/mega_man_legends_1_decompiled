"""The sweep wrappers tools/pc/ssweep.sh and tools/pc/swalk.sh against a stub game_run.py: a failed card generation (a bad exit status, an exit 0 with no card
saved, a log without the save line) prints an explicit `FAIL: card generation` verdict and never launches the Continue run; the generation gets the sweep's
timeout and its output is kept; a good generation goes on to the Continue run. (The review of m7-sweep76: the old script discarded the generator's status.)"""
import os
import shutil
import stat
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]

STUB = r'''#!%(py)s
import os, sys
argv = sys.argv[1:]
open("calls.txt", "a").write(" ".join(argv) + "\n")
mode = os.environ.get("STUB_MODE", "ok")
log = argv[argv.index("--log") + 1]
os.makedirs(os.path.dirname(log), exist_ok=True)
if "--save-card" in argv:
    name = argv[argv.index("--save-card") + 1]
    if mode == "fail":
        print("pc-game: FAIL: stub generation failed")
        sys.exit(3)
    if mode == "nocard":
        open(log, "w").write("pc_game: no save\n")
        print("pc-game: exited with status 0")
        sys.exit(0)
    os.makedirs("build/pc/cards", exist_ok=True)
    open("build/pc/cards/" + name, "wb").write(b"card")
    open(log, "w").write("pc_game: saved BASLUS on card 1 at pass=8000: result 0\n")
    print("pc-game: exited with status 0")
    sys.exit(0)
open(log, "w").write("")
print("pc-game: exited with status 0 (pc_game: frames reached)")
'''


def _tree(tmp_path):
    root = tmp_path / "repo"
    (root / "tools" / "pc").mkdir(parents=True)
    (root / ".venv" / "bin").mkdir(parents=True)
    (root / ".venv" / "bin" / "python").symlink_to(sys.executable)
    for name in ("ssweep.sh", "swalk.sh", "walkgen.py"):
        shutil.copy(ROOT / "tools" / "pc" / name, root / "tools" / "pc" / name)
    stub = root / "tools" / "pc" / "game_run.py"
    stub.write_text(STUB % {"py": sys.executable})
    stub.chmod(stub.stat().st_mode | stat.S_IXUSR)
    return root


def _run(root, script, args, mode):
    env = dict(os.environ, STUB_MODE=mode, SSWEEP_OUT=str(root / "out"))
    (root / "calls.txt").unlink(missing_ok=True)
    r = subprocess.run(["bash", str(root / "tools" / "pc" / script), *args], cwd=root, env=env, capture_output=True, text=True, timeout=60)
    calls = (root / "calls.txt").read_text().splitlines() if (root / "calls.txt").exists() else []
    return r, calls


CASES = [("ssweep.sh", ["5", "1000", "77"]), ("swalk.sh", ["5", "3", "7000", "77"])]


@pytest.mark.parametrize("script,args", CASES)
@pytest.mark.parametrize("mode", ["fail", "nocard"])
def test_failed_generation_stops_the_sweep(tmp_path, script, args, mode):
    root = _tree(tmp_path)
    r, calls = _run(root, script, args, mode)
    assert r.returncode == 0, r.stderr
    assert "FAIL: card generation" in r.stdout
    assert len(calls) == 1 and "--save-card" in calls[0]
    assert not any("--card1" in c for c in calls)
    assert list((root / "out").glob("*.gen.out"))


@pytest.mark.parametrize("script,args", CASES)
def test_generation_gets_the_timeout_and_the_good_run_continues(tmp_path, script, args):
    root = _tree(tmp_path)
    r, calls = _run(root, script, args, "ok")
    assert "FAIL" not in r.stdout, r.stdout
    assert len(calls) == 2
    assert "--save-card" in calls[0] and "--timeout 77" in calls[0]
    assert "--card1" in calls[1] and "--timeout 77" in calls[1]
