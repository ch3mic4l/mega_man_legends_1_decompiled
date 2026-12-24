"""CLI tests for `pc_game --pad-phase-trace FILE` (malformed trace and usage errors)."""
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC_GAME = ROOT / "build/pc/pc_game"


def _run(*args):
    if not PC_GAME.exists():
        pytest.skip("build/pc/pc_game not built")
    return subprocess.run(
        [str(PC_GAME), *args],
        cwd=ROOT,
        capture_output=True,
        text=True,
        timeout=120,
    )


def test_malformed_trace_exits_2(tmp_path):
    bad = tmp_path / "bad.trace"
    bad.write_text("Z bogus line\n")
    p = _run("--pad-phase-trace", str(bad), "--frames", "1")
    assert p.returncode == 2
    assert "pc_game: setup error: --pad-phase-trace" in p.stderr
    assert "unexpected trace record" in p.stderr


def test_empty_trace_exits_2(tmp_path):
    empty = tmp_path / "empty.trace"
    empty.write_text("T 1 cd=0 since=0 stage=0 win=0\n")
    p = _run("--pad-phase-trace", str(empty), "--frames", "1")
    assert p.returncode == 2
    assert "no pad sample" in p.stderr


def test_missing_trace_exits_2(tmp_path):
    p = _run("--pad-phase-trace", str(tmp_path / "missing.trace"), "--frames", "1")
    assert p.returncode == 2
    assert "cannot read" in p.stderr


def test_duplicate_flag_exits_2(tmp_path):
    ok = tmp_path / "ok.trace"
    ok.write_text("P pass=1 raw=0xffff vbl=2\n")
    p = _run("--pad-phase-trace", str(ok), "--pad-phase-trace", str(ok), "--frames", "1")
    assert p.returncode == 2
    assert "--pad-phase-trace given twice" in p.stderr


def test_window_and_record_refused(tmp_path):
    ok = tmp_path / "ok.trace"
    ok.write_text("P pass=1 raw=0xffff vbl=2\n")
    p_win = _run("--window", "--pad-phase-trace", str(ok))
    assert p_win.returncode == 2
    assert "--pad-phase-trace needs a headless run" in p_win.stderr

    p_rec = _run("--jev-log", "build/pc/tmp-rec.log", "--jev-record", "--pad-phase-trace", str(ok))
    assert p_rec.returncode == 2
    assert "--pad-phase-trace cannot be used with --jev-record" in p_rec.stderr
