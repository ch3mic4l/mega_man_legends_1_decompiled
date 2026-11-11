"""tools/pc/libsnd_bgm.py (D9 S21, the `make pc-libsnd` R5 step): a clean SKIP without the local recording, a setup error for a path
outside build/ or a recording without its frame-probe log. No recording, no programs run."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import libsnd_bgm  # noqa: E402


def test_no_recording_is_a_clean_skip(capsys, monkeypatch):
    monkeypatch.setattr(libsnd_bgm, "run", lambda *a, **k: (_ for _ in ()).throw(AssertionError("ran a program")))
    assert libsnd_bgm.main(["--json", "build/pc/no-such-r5/libsnd.json"]) == 0
    out = capsys.readouterr().out.splitlines()[-1]
    assert out.startswith("pc-libsnd-bgm: SKIP (no R5 recording build/pc/no-such-r5/libsnd.json")
    assert "--press-file config/pc_r5_bgm.press" in out


def test_a_recording_outside_build_is_a_setup_error(capsys):
    assert libsnd_bgm.main(["--json", "config/pc_r5_bgm.press"]) == 2
    assert "is not under build/" in capsys.readouterr().out


def test_a_recording_without_its_frame_log_is_a_setup_error(capsys, monkeypatch, tmp_path):
    monkeypatch.setattr(libsnd_bgm, "ROOT", tmp_path)
    monkeypatch.setattr(libsnd_bgm, "run", lambda *a, **k: (_ for _ in ()).throw(AssertionError("ran a program")))
    d = tmp_path / "build" / "pc" / "libsnd-bgm"
    d.mkdir(parents=True)
    (d / "libsnd.json").write_text("{}")
    assert libsnd_bgm.main(["--json", "build/pc/libsnd-bgm/libsnd.json"]) == 2
    assert "frame.log is missing" in capsys.readouterr().out


def recorded(tmp_path, monkeypatch, live_line=None):
    """A recording with its frame.log under a fake ROOT; the replay passes, and the live comparison prints `live_line` (if run)."""
    monkeypatch.setattr(libsnd_bgm, "ROOT", tmp_path)
    d = tmp_path / "build" / "pc" / "libsnd-bgm"
    d.mkdir(parents=True)
    (d / "libsnd.json").write_text("{}")
    (d / "frame.log").write_text("frame 1\n")
    ran = []

    def fake(cmd, timeout):
        ran.append(str(cmd[1]))
        if "libsnd_check.py" in str(cmd[1]):
            return 0, "pc-libsnd: PASS (19501 equal)\n"
        if "game_run.py" in str(cmd[1]):
            return 0, "presses: all 17\n"
        return (0 if "PASS" in live_line else 1), live_line + "\n"
    monkeypatch.setattr(libsnd_bgm, "run", fake)
    return ran


def test_a_recording_without_pc_game_is_a_skip_not_a_pass(capsys, monkeypatch, tmp_path):
    # m7-sndbgm1 r1 review, P2: this path printed `pc-libsnd-bgm: PASS` with none of the S21 live checks run
    ran = recorded(tmp_path, monkeypatch)
    assert libsnd_bgm.main([]) == 0
    last = capsys.readouterr().out.splitlines()[-1]
    assert last.startswith("pc-libsnd-bgm: SKIP (the live comparison did not run;") and "pc_game is not built" in last
    assert "PASS (" not in last.split(";")[0] and ran == ["tools/pc/libsnd_check.py"]
    assert libsnd_bgm.main(["--no-live"]) == 0
    assert capsys.readouterr().out.splitlines()[-1].startswith("pc-libsnd-bgm: SKIP (the live comparison did not run; replay: ")


def test_pass_needs_a_live_comparison_that_passed(capsys, monkeypatch, tmp_path):
    for line, rc, verdict in (("libsnd-live: bgm PASS (2 plays)", 0, "pc-libsnd-bgm: PASS ("),
                              ("libsnd-live: bgm FAIL (a rewind displaced)", 1, "pc-libsnd-bgm: FAIL (")):
        sub = tmp_path / str(rc)
        recorded(sub, monkeypatch, live_line=line)
        (sub / "build" / "pc" / "pc_game").write_text("")
        assert libsnd_bgm.main([]) == rc
        assert capsys.readouterr().out.splitlines()[-1].startswith(verdict)


def test_the_route_and_the_acknowledged_list_are_where_the_step_reads_them():
    assert (ROOT / libsnd_bgm.PRESSES).is_file()
    assert libsnd_bgm.ACK.startswith("config/")
