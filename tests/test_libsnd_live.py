"""tools/pc/libsnd_live.py: the live-against-Redux report stays a report (exit 0), and --require-evidence, the D9 S13 acceptance, cannot
succeed on a missing capture or an empty comparison. Synthetic logs and captures only."""
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import libsnd_check as lc  # noqa: E402
import libsnd_live as live  # noqa: E402

ANCHOR = (live.SEP_ADDR, live.SEP_VAB, live.SEP_COUNT, 0)
OPEN = f"pc_game: snd call vblank=50 tick=50 in=0 SsSepOpen {live.SEP_ADDR} {live.SEP_VAB} {live.SEP_COUNT} 0\n"
PLAY = "pc_game: snd call vblank=50 tick=50 in=0 SsSepPlay 0 0 1 1\n"
KEY_ON = "pc_game: snd key vblank=59 tick=59 in=1 on mask=0x000001\n"
VOICE = "pc_game: snd voice vblank=59 tick=59 v=0 start=0x1010 pitch=0x1000 adsr1=0x80ff adsr2=0x1fc0 vl=0x3fff vr=0x3fff\n"
ENDED = "pc_game: seq 0/0 playing 0 at pass=9 cd=27 since=2 vblank=70 stage=0 window=0x00000013\n"
WHOLE_LOG = OPEN + PLAY + KEY_ON + VOICE + ENDED


def game(seq, frame, fn, args):
    return {"seq": seq, "frame": frame, "from": "game", "fn": fn, "args": list(args), "ra": 0x80015000, "v0": 0}


def spu_key(seq, frame, ra, mask):
    return {"seq": seq, "frame": frame, "from": "lib", "fn": "SpuSetKey", "args": [1, mask, 0, 0], "ra": ra, "v0": 0}


def capture():
    return {"schema": 2, "vabs": [],
            "calls": [game(1, 100, "SsSepOpen", ANCHOR), game(2, 100, "SsSepPlay", (0, 0, 1, 1)),
                      spu_key(3, 110, lc.SEP_RA_TICK_OFF, 0), spu_key(4, 110, lc.SEP_RA_TICK_ON, 1)],
            "voices": [{"frame": 110, "voice": 0, "addr": 0x1010, "pitch": 0x1000, "adsr1": 0x80FF, "adsr2": 0x1FC0}],
            "eos": [{"frame": 120, "value": 0, "access": 0, "sequence": 0}]}


def run(tmp_path, capsys, log=WHOLE_LOG, doc=None, *extra):
    lp, jp = tmp_path / "live.log", tmp_path / "gover.json"
    lp.write_text(log)
    jp.write_text(json.dumps(capture() if doc is None else doc))
    rc = live.main([str(lp), str(jp), *extra])
    return rc, capsys.readouterr().out


REQ = "--require-evidence"


def test_a_complete_comparison_passes_and_names_the_counts(tmp_path, capsys):
    rc, out = run(tmp_path, capsys, WHOLE_LOG, None, REQ)
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("libsnd-live: evidence PASS (2 game calls compared, 1 Redux / 1 live voice records")
    assert "EOS Redux +20, live +20" in out


@pytest.mark.parametrize("flags", [[], [REQ]])
def test_a_missing_or_unreadable_capture_is_a_setup_error(tmp_path, capsys, flags):
    jp = tmp_path / "gover.json"
    jp.write_text(json.dumps(capture()))
    lp = tmp_path / "live.log"
    lp.write_text(WHOLE_LOG)
    assert live.main([str(tmp_path / "no.log"), str(jp), *flags]) == 2
    assert live.main([str(lp), str(tmp_path / "no.json"), *flags]) == 2
    jp.write_text("{ not json")
    assert live.main([str(lp), str(jp), *flags]) == 2
    jp.write_text("[1, 2]")
    assert live.main([str(lp), str(jp), *flags]) == 2
    assert "setup error" in capsys.readouterr().out


@pytest.mark.parametrize("flags", [[], [REQ]])
def test_a_log_or_capture_without_the_anchor_is_a_setup_error(tmp_path, capsys, flags):
    assert run(tmp_path, capsys, "nothing\n", None, *flags)[0] == 2                  # no `snd call` line
    assert run(tmp_path, capsys, PLAY, None, *flags)[0] == 2                         # no SsSepOpen on the live side
    d = capture()
    d["calls"] = d["calls"][1:]
    assert run(tmp_path, capsys, WHOLE_LOG, d, *flags)[0] == 2                       # none on Redux's


def anchor_only():
    d = capture()
    d.update(calls=d["calls"][:1], voices=[], eos=[])
    return d


def test_anchor_only_inputs_cannot_succeed_but_the_plain_report_still_exits_0(tmp_path, capsys):
    rc, out = run(tmp_path, capsys, OPEN, anchor_only())
    assert rc == 0 and "evidence" not in out
    rc, out = run(tmp_path, capsys, OPEN, anchor_only(), REQ)
    last = out.splitlines()[-1]
    assert rc == 1 and last.startswith("libsnd-live: evidence FAIL (missing:")
    for what in ("game call compared besides the anchor", "Redux sequencer key on", "live sequencer key on", "Redux key-on voice record",
                 "live key-on voice record", "Redux EOS after the anchor", "live EOS after the anchor"):
        assert what in last


def without(line):
    return WHOLE_LOG.replace(line, "")


def drop_redux(*fields):
    d = capture()
    for f in fields:
        d[f] = []
    return d


def no_redux_key():
    d = capture()
    d["calls"] = d["calls"][:2]
    return d


def eos_before_the_anchor():
    d = capture()
    d["eos"] = [{"frame": 90, "value": 0, "access": 0, "sequence": 0}]
    return d


@pytest.mark.parametrize("log,doc,what", [
    (without(PLAY), None, "game call compared besides the anchor"),
    (without(KEY_ON), None, "live sequencer key on"),
    (without(VOICE), None, "live key-on voice record"),
    (without(ENDED), None, "live EOS after the anchor"),
    (ENDED.replace("vblank=70", "vblank=40") + WHOLE_LOG.replace(ENDED, ""), None, "live EOS after the anchor"),
    (WHOLE_LOG, no_redux_key, "Redux sequencer key on"),
    (WHOLE_LOG, lambda: drop_redux("voices"), "Redux key-on voice record"),
    (WHOLE_LOG, lambda: drop_redux("eos"), "Redux EOS after the anchor"),
    (WHOLE_LOG, eos_before_the_anchor, "Redux EOS after the anchor"),
])
def test_each_missing_kind_of_evidence_fails_alone(tmp_path, capsys, log, doc, what):
    rc, out = run(tmp_path, capsys, log, doc() if doc else None, REQ)
    last = out.splitlines()[-1]
    assert rc == 1 and last == f"libsnd-live: evidence FAIL (missing: {what})", out
    assert run(tmp_path, capsys, log, doc() if doc else None)[0] == 0
