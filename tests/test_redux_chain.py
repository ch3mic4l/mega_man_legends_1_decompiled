"""Release-leg comparison with a fake PC runner and a fake Redux runner."""
import hashlib
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import redux_chain as chain


@pytest.mark.parametrize("split", [False, True])
def test_replay_uses_one_card_and_compare_samples(tmp_path, monkeypatch, split):
    entry = {
        "id": "leg", "start": "parent", "frames": 5,
        "card": {"generate": True, "chain": "copy", "at": 4},
        "checks": [{"pass": 2, "facts": {"flag521": 1}}],
        "windows": [1], "_presses": [{"spec": "cd:1+1", "button": "START", "hold": 1}],
    }
    options = SimpleNamespace(program=tmp_path / "pc_game", cue=tmp_path / "disc.cue", elf=None, exe=None,
                              redux=None, pc_timeout=5, timeout=5, cd_timing="cpu", chd=None, unlimited=False)
    options.cue.touch()
    data = b"fake parent card"
    card = tmp_path / "parent.mcd"
    card.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()

    def ensure(start, program, cue, root, timeout):
        assert (start, program, cue) == ("parent", options.program, options.cue)
        return card, digest, False

    def state(p, cd=0, stage=3, x=-42):
        extra = dict.fromkeys(set(chain.END_FIELDS) - {"stage", "win", "x"}, 0)
        keys = " ".join(f"{k}={v}" for k, v in sorted(extra.items()))
        return f"S pass={p} cd={cd} stage={stage} win=1 x={x} flag521=1 {keys}\n"

    def pc(cmd, cwd, env, timeout, log):
        assert Path(cmd[cmd.index("--card1") + 1]).read_bytes() == data
        assert "--card1-scratch" in cmd and "--save-at" not in cmd
        assert cmd[cmd.index("--frames") + 1] == "4"
        assert Path(cmd[cmd.index("--press-file") + 1]).read_text() == "cd:1+1 START,1\n"
        Path(cmd[cmd.index("--jev-log") + 1]).write_text(
            state(1) + state(2, 1) + state(3, 1) + state(4, 1) + state(5, 1))
        log.write_text("pc_game: press 1 cd:1+1 START down at pass=2 cd=1 since=1 vblank=0 stage=3 window=0x01\n"
                       "pc_game: press 1 cd:1+1 START up at pass=3 cd=1 since=2 vblank=0 stage=3 window=0x01\n"
                       "pc_game: frames 4 reached\n")
        return SimpleNamespace(returncode=0, timed_out=False, exception=None)

    def redux(index, moments, cue, elf, exe, timeout, out, binary, *, log, presses, trace, card, route_samples, route_unlimited):
        assert card == data and presses == entry["_presses"]
        assert moments == [{"spec": "pass:4"}] and route_samples == [2, 4]
        assert not route_unlimited
        rows = ["T 1 cd=0 since=0 stage=3 win=1"]
        event_pass = 3 if split else 2
        for p in range(2, 5):
            if p == event_pass:
                rows.append("C frame=0")
            cd, since = int(p >= event_pass), max(0, p - event_pass + 1)
            stage = 4 if split and p == 4 else 3
            rows.append(f"T {p} cd={cd} since={since} stage={stage} win=1")
            if p in route_samples:
                rows.append(state(p, cd, stage).rstrip())
        rows.append("E lines=7 tops=4 cds=1 pass=4")
        trace.write_text("\n".join(rows) + "\n")
        probe_log = (
            "frame 1\n"
            f"press 1 cd:1+1 START down pass={event_pass} cd=1 since=1 frame=0 stage=3 window=0x00000001\n"
            f"press 1 cd:1+1 START up pass={event_pass + 1} cd=1 since=2 frame=0 stage={stage} window=0x00000001\n"
            "end errors=0 moments=0\n")
        return True, "finished", probe_log, [], "fake BIOS"

    monkeypatch.setattr(chain.frame_card, "ensure_release", ensure)
    monkeypatch.setattr(chain.smoke, "run_group", pc)
    monkeypatch.setattr(chain.rf, "run_once", redux)
    result = chain.replay(entry, options, tmp_path)
    assert result["start_sha256"] == digest and result["endpoint_pass"] == 4
    assert result["pc_line"] == 4 and result["redux_line"] == 7
    assert result["pc_end"]["x"] == result["redux_end"]["x"] == -42
    assert result["pc_end"]["flag521"] == result["redux_end"]["flag521"] == 1
    assert result["endpoint_differences"] == ({"stage": [3, 4]} if split else {})
    if split:
        assert result["first_split"] == {
            "pass": 2, "pc": dict(cd=1, since=1, stage=3, win=1, line=2),
            "redux": dict(cd=0, since=0, stage=3, win=1, line=2),
        }
        assert result["first_cd_catchup"] == 3 and result["first_stage_split"]["pass"] == 4
        assert [event["pass"] for event in result["first_moved_press"]] == [2, 3]
    else:
        assert result["first_split"] is result["first_moved_press"] is None


def test_incomplete_trace_cannot_count_as_an_endpoint():
    with pytest.raises(ValueError, match="expected 2 phase rows"):
        chain.sample_rows(["T 1 cd=0 since=0 stage=0 win=0"], 2, {2}, redux=True)


def test_cd_trigger_reached_then_missing_is_an_error_but_skipped_phase_is_evidence():
    presses = [{"spec": "cd:1+1", "button": "START", "hold": 1}]
    assert chain.rf.press_event_problems([], presses, 2, cd_tops={(2, 1): 2}) == []
    assert chain.rf.press_event_problems([], presses, 2, cd_tops={(1, 1): 2}) == ["press 1 (cd:1+1 START) never went down"]
