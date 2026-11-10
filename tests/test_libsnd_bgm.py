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


def test_the_route_and_the_acknowledged_list_are_where_the_step_reads_them():
    assert (ROOT / libsnd_bgm.PRESSES).is_file()
    assert libsnd_bgm.ACK.startswith("config/")
