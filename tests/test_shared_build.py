"""tests/shared_build.py: one make for all workers of a run, and none that failed or was cut off is taken for a result."""
import os
from pathlib import Path
import subprocess
import sys

import pytest

import shared_build

ROOT = Path(__file__).resolve().parents[1]


class Factory:
    def __init__(self, base):
        self.base = base

    def getbasetemp(self):
        return self.base


@pytest.fixture
def factory(tmp_path, monkeypatch):
    monkeypatch.delenv("PYTEST_XDIST_WORKER", raising=False)
    return Factory(tmp_path)


def maker(calls, text="made"):
    def make(folder):
        calls.append(folder)
        (folder / "out").write_text(text)
    return make


def test_the_second_caller_gets_the_first_ones_folder(factory):
    calls = []
    first, second = (shared_build.once(factory, "a", maker(calls)) for _ in range(2))
    assert first == second == calls[0] and len(calls) == 1 and (first / "out").read_text() == "made"


@pytest.mark.parametrize("change", ["name", "run"])
def test_another_name_or_another_run_is_made_anew(factory, tmp_path, change):
    calls = []
    first = shared_build.once(factory, "a", maker(calls))
    (tmp_path / "run2").mkdir()
    other = shared_build.once(factory, "b", maker(calls, "b")) if change == "name" else shared_build.once(Factory(tmp_path / "run2"), "a", maker(calls, "b"))
    assert len(calls) == 2 and first != other and (first / "out").read_text() == "made" and (other / "out").read_text() == "b"


def test_a_make_that_fails_is_no_result_for_the_next_caller(factory):
    def fails(folder):
        (folder / "out").write_text("half")
        raise AssertionError("no compiler")
    for _ in range(2):
        with pytest.raises(AssertionError, match="no compiler"):
            shared_build.once(factory, "a", fails)
    assert (shared_build.once(factory, "a", maker([])) / "out").read_text() == "made"


CHILD = """
import os, sys, time
from pathlib import Path
import shared_build
class Factory:
    def getbasetemp(self): return Path(sys.argv[1]) / os.environ["PYTEST_XDIST_WORKER"]
def make(folder):
    (folder / "out").write_text("half")
    with open(Path(sys.argv[1]) / "calls", "a") as f: f.write("x")
    if len(sys.argv) > 2: os._exit(9)
    time.sleep(.5)
    (folder / "out").write_text("made")
print((shared_build.once(Factory(), "a", make) / "out").read_text())
"""


def child(tmp_path, worker, *args):
    env = {**os.environ, "PYTEST_XDIST_WORKER": worker, "PYTHONPATH": str(ROOT / "tests")}
    return subprocess.Popen([sys.executable, "-c", CHILD, str(tmp_path), *args], env=env, stdout=subprocess.PIPE, text=True)


def test_workers_at_the_same_time_make_it_once_and_wait_for_the_whole(tmp_path):
    running = [child(tmp_path, f"gw{i}") for i in range(6)]
    assert [(p.communicate(timeout=60)[0], p.returncode) for p in running] == [("made\n", 0)] * 6
    assert (tmp_path / "calls").read_text() == "x"


def test_a_worker_killed_in_the_middle_leaves_no_result(tmp_path):
    dead = child(tmp_path, "gw0", "die")
    assert dead.communicate(timeout=60)[0] == "" and dead.returncode == 9
    p = child(tmp_path, "gw1")
    assert (p.communicate(timeout=60)[0], p.returncode) == ("made\n", 0) and (tmp_path / "calls").read_text() == "xx"
