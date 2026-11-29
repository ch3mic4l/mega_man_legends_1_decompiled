"""Synthetic coverage for the standalone ENVX runner."""
from pathlib import Path
import sys
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import r4_envx_end as envx_end  # noqa: E402


@pytest.mark.parametrize("endx_clears", [True, False])
def test_standalone_endx_transition_after_kon(endx_clears, tmp_path, capsys):
    rows = ["envx-end: 65535 1 0"]
    for offset in envx_end.OFFSETS[1:]:
        ticks = offset * envx_end.TICKS_PER_SAMPLE + int(offset == 0)
        endx = int(not endx_clears or offset == 0 or offset >= 36)
        envx = 0x3fff if offset >= 8 else 0
        rows.append(f"envx-end: {ticks} {endx} {envx}")
    rows.extend((
        "envx-end: 35 rows",
        "spu-wav: begin cycle=1000 rate=44100",
        "spu-store: cycle=1768 sample=1 phase=0 pc=0x8000 reg=0xd88 old=0 value=1",
        "spu-key: sample=1 voice=0 start=0",
        "spu-wav: complete frames=513 rate=44100 cycle=394984 cd_frames=0 cd_used=0 cd_max_depth=0",
    ))
    capture = tmp_path / "spu.voices"
    mixer = bytearray(513 * envx_end.FRAME_SIZE)
    envx_end.VOICE.pack_into(mixer, (1 + 59) * envx_end.FRAME_SIZE, 1, 0, 0, 0)
    capture.write_bytes(mixer)

    result = envx_end.measure("\n".join(rows), capture)
    verdict = capsys.readouterr().out.splitlines()[-1]
    if endx_clears:
        assert result == 0
        assert "PASS, 35 CPU rows, first ENDX +36, mixer silent +60" in verdict
    else:
        assert result == 1
        assert verdict == "envx-end: inconclusive (ENDX never cleared after KON)"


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
