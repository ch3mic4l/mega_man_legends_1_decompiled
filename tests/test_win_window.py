"""win_window.py stops the program it started on every way out (m7-winwindow1fix1): remote calls are stubbed, nothing runs."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
import win_window as ww  # noqa: E402

WDIR = "C:\\MML1\\mml-test"


class Probe:
    """In-memory stand-in for the PC: records each start and stop; `starts` gives interactive()'s results in order."""

    def __init__(self, monkeypatch, starts, wait=None):
        self.calls = []
        self.starts = list(starts)
        self.wait = wait
        monkeypatch.setattr(ww, "put_text", lambda *a: None)
        monkeypatch.setattr(ww.rr, "ssh", lambda dest, cmd, **kw: (0, []))
        monkeypatch.setattr(ww.time, "sleep", lambda s: None)
        monkeypatch.setattr(ww, "interactive", self.interactive)
        monkeypatch.setattr(ww, "wait_for", self.wait_for)
        monkeypatch.setattr(ww, "stop_mine", self.stop_mine)

    def interactive(self, dest, wdir, task, bat):
        self.calls.append(("start", bat))
        return self.starts.pop(0)

    def wait_for(self, dest, path, seconds):
        self.calls.append(("wait", path))
        if isinstance(self.wait, Exception):
            raise self.wait
        return self.wait

    def stop_mine(self, dest, wdir):
        assert wdir == WDIR
        self.calls.append(("stop", wdir))
        return ["stopped pid 1234"]

    def stops(self):
        return sum(1 for c in self.calls if c[0] == "stop")


def test_launcher_stopped_when_probe_start_fails(monkeypatch):
    pc = Probe(monkeypatch, starts=[True, False])
    assert ww.run_launcher("pc", WDIR, "mml-test", 1) == 1
    assert pc.calls[-1] == ("stop", WDIR) and pc.stops() == 1


def test_launcher_stopped_when_wait_for_raises(monkeypatch):
    pc = Probe(monkeypatch, starts=[True, True], wait=RuntimeError("ssh dropped"))
    with pytest.raises(RuntimeError):
        ww.run_launcher("pc", WDIR, "mml-test", 1)
    assert pc.calls[-1] == ("stop", WDIR) and pc.stops() == 1


def test_launcher_stopped_after_probe_timeout(monkeypatch):
    pc = Probe(monkeypatch, starts=[True, True], wait=None)
    assert ww.run_launcher("pc", WDIR, "mml-test", 1) == 1
    assert pc.stops() == 1


def test_launcher_not_stopped_when_never_started(monkeypatch):
    pc = Probe(monkeypatch, starts=[False])
    assert ww.run_launcher("pc", WDIR, "mml-test", 1) == 1
    assert pc.stops() == 0


def test_game_stopped_when_wait_for_raises(monkeypatch):
    pc = Probe(monkeypatch, starts=[True], wait=RuntimeError("ssh dropped"))
    with pytest.raises(RuntimeError):
        ww.run_game("pc", WDIR, "mml-test", 400, [300])
    assert pc.calls[-1] == ("stop", WDIR) and pc.stops() == 1


def test_game_stopped_on_timeout_not_after_exit(monkeypatch):
    monkeypatch.setattr(ww, "ROOT", Path("/nonexistent"))  # no Linux build: run_game returns before the local run
    pc = Probe(monkeypatch, starts=[True], wait=None)
    assert ww.run_game("pc", WDIR, "mml-test", 400, [300]) == 1
    assert pc.stops() == 1
    pc = Probe(monkeypatch, starts=[True], wait="0")
    assert ww.run_game("pc", WDIR, "mml-test", 400, [300]) == 1
    assert pc.stops() == 0
