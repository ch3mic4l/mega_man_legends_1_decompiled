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
open("env.txt", "a").write(os.environ.get("SSWEEP_MARK", "-") + "\n")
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


SPAWN_STUB = r'''#!%(py)s
import os, sys
argv = sys.argv[1:]
open("spawn_calls.txt", "a").write(" ".join(argv) + "\n")
if argv[0] == "args":
    if os.environ.get("SPAWN_MODE") == "bad":
        print("stage_spawns: stage 5: no candidate 9", file=sys.stderr)
        sys.exit(2)
    print("--save-entry 1 --save-pos 100,-1,-200,2048")
    sys.exit(0)
print("STANDS (stub verdict on " + argv[1] + ")")
'''


def _spawn_tree(tmp_path):
    root = _tree(tmp_path)
    stub = root / "tools" / "pc" / "stage_spawns.py"
    stub.write_text(SPAWN_STUB % {"py": sys.executable})
    return root


def test_spawn_mode_forges_the_spawn_and_logs_the_verdict(tmp_path, monkeypatch):
    """SSWEEP_SPAWN (m7-stagecard1): the generation gets stage_spawns.py's --save-entry/--save-pos, the Continue run a --jev-log and a dump, the line the verdict"""
    root = _spawn_tree(tmp_path)
    monkeypatch.setenv("SSWEEP_SPAWN", "auto")
    r, calls = _run(root, "ssweep.sh", ["5", "1000", "77"], "ok")
    assert len(calls) == 2, (r.stdout, r.stderr)
    assert "--save-stage 5 --save-entry 1 --save-pos 100,-1,-200,2048" in calls[0]
    assert "--card1" in calls[1] and "-- --no-audio --jev-log" in calls[1] and "ss5.jev" in calls[1] and "--dump-at pass:975" in calls[1]
    assert (root / "spawn_calls.txt").read_text().splitlines()[0] == "args 5 auto"
    assert "spawn --save-entry 1 --save-pos 100,-1,-200,2048; STANDS (stub verdict on" in r.stdout


def test_spawn_mode_without_a_candidate_runs_nothing(tmp_path, monkeypatch):
    root = _spawn_tree(tmp_path)
    monkeypatch.setenv("SSWEEP_SPAWN", "9")
    monkeypatch.setenv("SPAWN_MODE", "bad")
    r, calls = _run(root, "ssweep.sh", ["5", "1000", "77"], "ok")
    assert calls == [] and "FAIL: no spawn candidate 9" in r.stdout


def test_without_spawn_mode_the_card_is_the_old_one(tmp_path, monkeypatch):
    root = _spawn_tree(tmp_path)
    monkeypatch.delenv("SSWEEP_SPAWN", raising=False)
    r, calls = _run(root, "ssweep.sh", ["5", "1000", "77"], "ok")
    assert len(calls) == 2 and "--save-pos" not in calls[0] and "--jev-log" not in calls[1]
    assert not (root / "spawn_calls.txt").exists() and "spawn" not in r.stdout


def test_the_continue_environment_reaches_the_continue_run_only(tmp_path, monkeypatch):
    """SSWEEP_CONTINUE_ENV (m7-shadowscope20a): its words are in the Continue run's environment and not in the card generation's (a
    census hook that writes one table a run would write the generation's too); unset, neither run gets anything."""
    root = _tree(tmp_path)
    monkeypatch.setenv("SSWEEP_CONTINUE_ENV", "SSWEEP_MARK=here OTHER=1")
    r, calls = _run(root, "ssweep.sh", ["5", "1000", "77"], "ok")
    assert r.returncode == 0 and len(calls) == 2, r.stdout + r.stderr
    assert (root / "env.txt").read_text().splitlines() == ["-", "here"]
    (root / "env.txt").unlink()
    monkeypatch.delenv("SSWEEP_CONTINUE_ENV")
    r, calls = _run(root, "ssweep.sh", ["5", "1000", "77"], "ok")
    assert r.returncode == 0 and len(calls) == 2, r.stdout + r.stderr
    assert (root / "env.txt").read_text().splitlines() == ["-", "-"]
