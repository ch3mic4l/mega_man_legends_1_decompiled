"""Synthetic runner coverage for missing ENVX capture evidence."""
from pathlib import Path
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import r4_envx_end as envx_end  # noqa: E402


def test_missing_wav_frame_count_is_setup_error(tmp_path, monkeypatch, capsys):
    redux = tmp_path / "redux"
    redux.touch()
    monkeypatch.setattr(sys, "argv", ["r4_envx_end.py", "--redux", str(redux)])
    monkeypatch.setattr(envx_end, "build_guest", lambda work, *args: (work / "guest.exe", {}))
    monkeypatch.setattr(envx_end, "redux_command", lambda *args: [str(redux)])

    def run(cmd, *, log, **kwargs):
        assert cmd == [str(redux)]
        rows = ["envx-end: 65535 0 0"]
        rows.extend(f"envx-end: {offset * 96} 0 0" for offset in envx_end.OFFSETS[1:])
        rows.extend((
            "envx-end: 35 rows",
            "spu-wav: begin cycle=1000 rate=44100",
            "spu-store: cycle=1768 sample=1 phase=0 pc=0x8000 reg=0xd88 old=0 value=1",
            "spu-key: sample=1 voice=0 start=0",
        ))
        log.write_text("\n".join(rows) + "\n")
        return SimpleNamespace(returncode=0, exception=None, timed_out=False)

    monkeypatch.setattr(envx_end.smoke, "run_group", run)

    assert envx_end.main() == 2
    assert capsys.readouterr().err == "envx-end: error: no spu-wav frame count\n"
