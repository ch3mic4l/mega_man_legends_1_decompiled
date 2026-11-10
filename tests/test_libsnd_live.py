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


# --- D9 S21: --bgm, the R5 stage-music run ---------------------------------------------------------------------------------------

BGM = live.BGM_OPEN
LIVE_SHIFT = 10                       # live vblank = Redux frame + 10 (a constant boot offset; vblanks stay positive)


def bgm_world(tmp_path, rewind_late=0, live_voice=None, pause_extra=False, reopen_args=None, rewinds=(12, 25)):
    """A synthetic R5: pass p at Redux frame 2p (live 2p + 10), the score opened at pass 10 and 150, three score key ons per play
    (relative ticks 5, 15, 28; voices 0, 1, 0; live on the same relative frame, BGM_STAMP), two loop rewinds in play 1 (relative
    ticks 12 and 25: the live `snd rewind` lines; `rewind_late` moves the live key ons after the first rewind), the pause screen
    (press 12 down at pass 60, press 13 up at pass 80) and the stop at pass 120 with a bank reload."""
    r_calls, l_lines, voices = [], [], []
    seq = [0]

    def call(p, fn, args, frame=None):
        seq[0] += 1
        f = 2 * p if frame is None else frame
        r_calls.append({"seq": seq[0], "frame": f, "from": "game", "fn": fn, "args": list(args) + [0] * (4 - len(args)),
                        "ra": 0x80015000, "v0": 0})
        largs = list(args) + [0] * (4 - len(args))
        if fn == "SsVabOpenHeadSticky":
            largs = largs[1:] + [0]      # the PC stub records no pointer: the arguments move one slot left
        if fn == "SsSepOpen" and reopen_args is not None and p == 150:
            largs = list(reopen_args)
        l_lines.append((f + LIVE_SHIFT, f"pc_game: snd call vblank={f + LIVE_SHIFT} tick={f + LIVE_SHIFT} in=0 {fn} "
                                        + " ".join(str(x if x < 0x80000000 else x - (1 << 32)) for x in largs)))

    def score_key(f, voice):
        seq[0] += 1
        r_calls.append({"seq": seq[0], "frame": f, "from": "lib", "fn": "SpuSetKey", "args": [0, 0, 0, 0], "ra": lc.SEP_RA_TICK_OFF, "v0": 0})
        seq[0] += 1
        r_calls.append({"seq": seq[0], "frame": f, "from": "lib", "fn": "SpuSetKey", "args": [1, 1 << voice, 0, 0], "ra": lc.SEP_RA_TICK_ON,
                        "v0": 0})
        voices.append({"frame": f, "voice": voice, "addr": 0x1010, "pitch": 0x1000, "adsr1": 0x80FF, "adsr2": 0x1FC0})

    def live_key(f, voice):
        lf = f + LIVE_SHIFT + live.BGM_STAMP
        l_lines.append((lf, f"pc_game: snd key vblank={lf} tick={lf} in=1 on mask=0x{1 << voice:06x}"))
        l_lines.append((lf, f"pc_game: snd voice vblank={lf} tick={lf} v={voice} start=0x1010 pitch=0x1000 adsr1=0x80ff adsr2=0x1fc0 "
                            "vl=0x3fff vr=0x3fff"))

    for p in range(1, 201):
        call(p, "SsSetMVol", (127, 127))
        if p == 61:
            call(p, "SsUtKeyOffV", (16,))
            if pause_extra:              # a live call more
                f = 2 * p + LIVE_SHIFT
                l_lines.append((f, f"pc_game: snd call vblank={f} tick={f} in=0 SsUtKeyOffV 17 0 0 0"))
        if p == 120:
            call(p, "_SsSndPlay_8007013c", (0, 0))
            call(p, "SsVabClose", (0,))
            call(p, "SsVabOpenHeadSticky", (0x80100000, 0, 4112))
        if p in (10, 150):
            if p == 150:
                call(p, "_SsSndPlay_8007013c", (0, 0))
                call(p, "SsSepClose", (0,))
            call(p, "SsSepOpen", BGM)
            call(p, "SsSepPlay", (0, 0, 1, 1))
            base = 2 * p
            for k, (t, v) in enumerate(((5, 0), (15, 1), (28, 0))):
                if p == 150 and t > 20:
                    continue
                score_key(base + t, v)
                lv = v if live_voice is None or k != 1 else live_voice
                live_key(base + t + (rewind_late if p == 10 and t > rewinds[0] else 0), lv)
            if p == 10:
                for n, t in enumerate(rewinds, 1):
                    lf = base + t + LIVE_SHIFT
                    l_lines.append((lf, f"pc_game: snd rewind vblank={lf} tick={lf} acc=0 seq=0 n={n}"))
    for k, p, what in ((12, 60, "down"), (12, 66, "up"), (13, 74, "down"), (13, 80, "up")):
        l_lines.append((2 * p + LIVE_SHIFT - 2, f"pc_game: press {k} cd:14+1 START {what} at pass={p} cd=14 since=1 vblank={2 * p + LIVE_SHIFT - 2} "
                                                "stage=0 window=0x00000013"))
    l_lines.sort(key=lambda x: x[0])
    lp, jp = tmp_path / "live.log", tmp_path / "libsnd.json"
    lp.write_text("\n".join(t for _, t in l_lines) + "\n")
    jp.write_text(json.dumps({"schema": 2, "vabs": [], "calls": r_calls, "voices": voices, "eos": []}))
    flog = ["frame 1"] + [f"press {k} cd:14+1 START {what} pass={p} cd=14 since=1 frame={4 * p} stage=0 window=0x00000013"
                          for k, p, what in ((12, 60, "down"), (12, 66, "up"), (13, 74, "down"), (13, 80, "up"))]
    (tmp_path / "frame.log").write_text("\n".join(flog) + "\n")
    return lp, jp


def bgm_run(tmp_path, capsys, **kw):
    lp, jp = bgm_world(tmp_path, **kw)
    rc = live.main(["--bgm", str(lp), str(jp)])
    return rc, capsys.readouterr().out


def test_bgm_an_equal_run_passes(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys)
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("libsnd-live: bgm PASS (2 plays, 2 rewinds on Redux's tick, 5 of 5 score key ons on Redux's voice")
    assert "rewind 1 of access 0 sequence 0 at native tick 12: " in out and "on Redux's tick (+0)" in out
    assert "stage change (from the first stop to the reopen): Redux 7 calls, live 7: equal in order and arguments" in out
    assert "pause screen: Redux passes 60..110" in out and "equal in order and arguments" in out


def test_bgm_a_rewind_off_by_a_tick_fails(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys, rewind_late=1)
    assert rc == 1 and "rewind 1 (live tick +12) not on Redux's tick" in out.splitlines()[-1]
    assert "Redux's tick +1" in out


def test_bgm_too_few_key_ons_on_redux_voice_fails(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys, live_voice=5)
    assert rc == 1 and "60.0 % of the score key ons on Redux's voice" in out.splitlines()[-1]
    assert "B x2" in out                     # each differing group is tagged with its rule


def test_bgm_a_pause_call_more_fails(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys, pause_extra=True)
    assert rc == 1 and "the pause screen's calls differ" in out.splitlines()[-1]
    assert "SsUtKeyOffV              Redux     1 live     2   <- differs" in out


def test_bgm_a_reopen_with_other_arguments_fails(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys, reopen_args=(BGM[0], 4, 1, 0))
    # the live side opens another count: the anchor is missing there, so the plays and the stage change differ
    assert rc == 1 and "libsnd-live: bgm FAIL" in out.splitlines()[-1]


def test_bgm_one_rewind_is_not_enough(tmp_path, capsys):
    rc, out = bgm_run(tmp_path, capsys, rewinds=(12,))
    assert rc == 1 and "1 loop rewind(s) compared (R5 needs at least two)" in out.splitlines()[-1]


def test_bgm_without_the_frame_log_or_the_anchor_is_a_setup_error(tmp_path, capsys):
    lp, jp = bgm_world(tmp_path)
    (tmp_path / "frame.log").unlink()
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    lp, jp = bgm_world(tmp_path)
    doc = json.loads(jp.read_text())
    doc["calls"] = [c for c in doc["calls"] if c["fn"] != "SsSepOpen"]
    jp.write_text(json.dumps(doc))
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    assert "setup error" in capsys.readouterr().out
