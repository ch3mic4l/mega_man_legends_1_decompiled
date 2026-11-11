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

import hashlib  # noqa: E402

import seq_build as sb  # noqa: E402

BGM = live.BGM_OPEN
LIVE_SHIFT = 10                       # live vblank = Redux frame + 10 (a constant boot offset; vblanks stay positive)
NOTES = {60: (0, 0x1010, 0x1000), 61: (1, 0x2020, 0x1000), 62: (2, 0x3030, 0x0800)}     # note: Redux's voice, start, pitch
SE_REC = dict(voice=20, addr=0x5000, pitch=0x05CE, adsr1=0x80FF, adsr2=0x1FC0, vl=0x0F1D, vr=0x0F3C)


def bgm_score():
    """A SEP of two sequences at one score tick per MIDI tick (resolution 6, tempo 100000): sequence 0 keys note 60 at tick 4, then
    loops forever from tick 6 (CC99 20, CC6 127) to the CC99 30 at tick 76: the chord 61 + 62 at tick 10, note 60 at tick 40. Its
    timetable: key ons at 4, 10, 40, 80, 110, 150, 180, ..., loop ends at 76, 146, 216, ..."""
    E = sb.Event
    seq0 = sb.Seq(resolution=6, tempo=100000, events=[
        E(4, "note_on", 0, 60, 100), E(2, "control", 6, 99, 20), E(0, "control", 6, 6, 127),
        E(4, "note_on", 0, 61, 100), E(0, "note_on", 0, 62, 100), E(30, "note_on", 0, 60, 100), E(36, "control", 6, 99, 30),
        E(0, "end")])
    seq1 = sb.Seq(resolution=6, tempo=100000, events=[E(1, "note_on", 0, 60, 100), E(0, "end")])
    body = bytearray(b"pQES\x00\x00")
    for n, s in enumerate((seq0, seq1)):
        data = sb.build(s)[sb.HEADER_SIZE:]
        body += n.to_bytes(2, "big") + (6).to_bytes(2, "big") + (100000).to_bytes(3, "big") + bytes((4, 2)) + len(data).to_bytes(4, "big")
        body += data
    return bytes(body)


def test_the_score_timetable_follows_the_delays_and_the_loop():
    ons, ends = live.score_schedule(bgm_score(), 0, 222)
    assert sorted(ons.items()) == [(4, 1), (10, 2), (40, 1), (80, 2), (110, 1), (150, 2), (180, 1), (220, 2)]
    assert ends == [76, 146, 216]
    # two MIDI ticks a sound tick (R5's resolution 48 at tempo 400000): an odd time rounds up, delta 0 at the start is tick 1
    E = sb.Event
    s = sb.Seq(resolution=48, tempo=400000, events=[E(0, "note_on", 0, 60, 1), E(3, "note_on", 0, 61, 1), E(1, "note_on", 0, 62, 1),
                                                    E(0, "end")])
    data = sb.build(s)[sb.HEADER_SIZE:]
    sep = b"pQES\x00\x00" + bytes(2) + (48).to_bytes(2, "big") + (400000).to_bytes(3, "big") + bytes((4, 2)) + len(data).to_bytes(4, "big") + data
    assert sorted(live.score_schedule(sep, 0, 10)[0].items()) == [(1, 1), (2, 2)]


def bgm_world(tmp_path, monkeypatch, *, late_keys=0, live_voices=None, pause_extra=False, reopen_args=None, markers=None, marker_shift=0,
              extra_marker=None, stop_args=None, se_live=None, redux_first_late=False, bind=True, acks=(), offs=None, se_records=True,
              trust=True):
    """A synthetic R5: pass p at Redux frame 2p (live 2p + 10), the score (bgm_score) opened and played at pass 10 and 150, its key ons
    on both sides at the timetable's tick + 1 (the voices of NOTES; `live_voices` {(play, tick, note): voice} moves live ones;
    `late_keys` moves the live key ons after play 1's first loop end; `redux_first_late` keys Redux's first chord a frame later, rule T),
    the live `snd rewind` markers at the loop ends (`markers` the play-1 loop ends that get one, `marker_shift` moves only marker 1,
    `extra_marker` adds one at that score tick), the pause screen (press 12 down at pass 60, press 13 up at pass 80) with an
    SsUtKeyOffV and an SE (SpuSetKeyOnWithAttr; `se_live` changes the live key on's fields, `se_records=False` drops its voice record
    on both sides), and the stop at pass 120 (`stop_args`: the live stop's) with a bank reload. `offs` {(play, tick): voice mask} keys
    those voices off on both sides in that tick, before its key ons. Redux's presses are bound into the JSON (`bind`) or left to
    frame.log alone (then listed as a trusted pair unless `trust` is false)."""
    monkeypatch.setattr(live, "score_bytes", lambda args: bgm_score())
    ack = tmp_path / "voices.yaml"
    ack.write_text("".join(f"- play {p} tick {t} redux {r} live {lv}\n" for p, t, r, lv in acks))
    monkeypatch.setattr(live, "VOICE_ACK", str(ack))
    r_calls, l_lines, voices, keys = [], [], [], []
    seq = [0]
    live_voices = live_voices or {}

    def call(p, fn, args, frame=None, largs=None):
        seq[0] += 1
        f = 2 * p if frame is None else frame
        r_calls.append({"seq": seq[0], "frame": f, "from": "game", "fn": fn, "args": list(args) + [0] * (4 - len(args)),
                        "ra": 0x80015000, "v0": 0})
        la = list(args if largs is None else largs) + [0] * (4 - len(args if largs is None else largs))
        if fn == "SsVabOpenHeadSticky":
            la = la[1:] + [0]            # the PC stub records no pointer: the arguments move one slot left
        lf = f + LIVE_SHIFT
        l_lines.append((lf, f"pc_game: snd call vblank={lf} tick={lf} in=0 {fn} " + " ".join(str(x if x < 0x80000000 else x - (1 << 32))
                                                                                             for x in la)))

    def lib_key(f, ra, on, mask):
        seq[0] += 1
        r_calls.append({"seq": seq[0], "frame": f, "from": "lib", "fn": "SpuSetKey", "args": [on, mask, 0, 0], "ra": ra, "v0": 0})
        return seq[0]

    def score_tick(f, notes, off=0):
        lib_key(f, lc.SEP_RA_TICK_OFF, 0, off)
        inner = lib_key(f, lc.SEP_RA_TICK_ON, 1, sum(1 << NOTES[n][0] for n in notes))
        keys.append({"frame": f, "inner": inner, "mask": sum(1 << NOTES[n][0] for n in notes), "on": True, "pc": 0})
        for n in notes:
            v, addr, pitch = NOTES[n]
            voices.append({"frame": f, "voice": v, "addr": addr, "pitch": pitch, "adsr1": 0x80FF, "adsr2": 0x1FC0, "vl": 0, "vr": 0,
                           "key": len(keys) - 1})

    def live_tick(lf, play, t, notes, off=0):
        vs = {n: live_voices.get((play, t, n), NOTES[n][0]) for n in notes}
        if off:
            l_lines.append((lf, f"pc_game: snd key vblank={lf} tick={lf - 1} in=1 off mask=0x{off:06x}"))
        l_lines.append((lf, f"pc_game: snd key vblank={lf} tick={lf - 1} in=1 on mask=0x{sum(1 << v for v in vs.values()):06x}"))
        for n in notes:
            _, addr, pitch = NOTES[n]
            l_lines.append((lf, f"pc_game: snd voice vblank={lf} tick={lf - 1} v={vs[n]} start=0x{addr:x} pitch=0x{pitch:04x} "
                                "adsr1=0x80ff adsr2=0x1fc0 vl=0x0000 vr=0x0000"))

    timetable = dict([(4, [60])] + [(t + 70 * k, n) for k in range(4) for t, n in ((10, [61, 62]), (40, [60]))])
    for p in range(1, 201):
        call(p, "SsSetMVol", (127, 127))
        if p == 61:
            call(p, "SsUtKeyOffV", (16,))
            if pause_extra:              # a live call more
                f = 2 * p + LIVE_SHIFT
                l_lines.append((f, f"pc_game: snd call vblank={f} tick={f} in=0 SsUtKeyOffV 17 0 0 0"))
        if p == 62:                      # the pause SE: Redux records the pointer, the key write after it and the voice it keyed
            call(p, "SpuSetKeyOnWithAttr", (0x801FF000,), largs=(1 << 20, 0x60093))
            inner = lib_key(2 * p, lc.SEP_RA_SE_ON, 1, 1 << SE_REC["voice"])
            keys.append({"frame": 2 * p, "inner": inner, "mask": 1 << SE_REC["voice"], "on": True, "pc": 0})
            if se_records:
                voices.append(dict(SE_REC, frame=2 * p, key=len(keys) - 1))
            lr = dict(SE_REC, **(se_live or {}))
            lf = 2 * p + LIVE_SHIFT
            l_lines.append((lf, f"pc_game: snd key vblank={lf} tick={lf} in=0 on mask=0x{1 << lr['voice']:06x}"))
            if se_records:
                l_lines.append((lf, f"pc_game: snd voice vblank={lf} tick={lf} v={lr['voice']} start=0x{lr['addr']:x} "
                                    f"pitch=0x{lr['pitch']:04x} adsr1=0x{lr['adsr1']:04x} adsr2=0x{lr['adsr2']:04x} vl=0x{lr['vl']:04x} "
                                    f"vr=0x{lr['vr']:04x}"))
        if p == 120:
            call(p, "_SsSndPlay_8007013c", (0, 0), largs=stop_args)
            call(p, "SsVabClose", (0,))
            call(p, "SsVabOpenHeadSticky", (0x80100000, 0, 4112))
        if p in (10, 150):
            if p == 150:
                call(p, "_SsSndPlay_8007013c", (0, 0))
                call(p, "SsSepClose", (0,))
            call(p, "SsSepOpen", BGM, largs=reopen_args if p == 150 else None)
            call(p, "SsSepPlay", (0, 0, 1, 1))
            base, play = 2 * p, 1 if p == 10 else 2
            end = 220 if p == 10 else 100
            ticks = sorted(timetable.items())
            first = True
            for t, notes in ticks:
                if t + 1 > end:
                    continue
                off = (offs or {}).get((play, t), 0)
                score_tick(base + t + 1 + (1 if redux_first_late and first else 0), notes, off)
                live_tick(base + t + 1 + LIVE_SHIFT + (late_keys if play == 1 and t > 76 else 0), play, t, notes, off)
                first = False
            for k, t in enumerate(x for x in (76, 146, 216) if x + 1 <= end):
                if play == 1 and markers is not None and t not in markers:
                    continue
                m = base + LIVE_SHIFT + t + (marker_shift if play == 1 and k == 0 else 0)
                l_lines.append((m, f"pc_game: snd rewind vblank={m} tick={m} acc=0 seq=0 n={k + 1}"))
            if play == 1 and extra_marker is not None:
                m = base + LIVE_SHIFT + extra_marker
                l_lines.append((m, f"pc_game: snd rewind vblank={m} tick={m} acc=0 seq=0 n=9"))
    for k, p, what in ((12, 60, "down"), (12, 66, "up"), (13, 74, "down"), (13, 80, "up")):
        l_lines.append((2 * p + LIVE_SHIFT - 2, f"pc_game: press {k} cd:14+1 START {what} at pass={p} cd=14 since=1 vblank={2 * p + LIVE_SHIFT - 2} "
                                                "stage=0 window=0x00000013"))
    l_lines.sort(key=lambda x: x[0])
    lp, jp = tmp_path / "live.log", tmp_path / "libsnd.json"
    lp.write_text("\n".join(t for _, t in l_lines) + "\n")
    presses = [(12, 60, "down"), (12, 66, "up"), (13, 74, "down"), (13, 80, "up")]
    flog = "\n".join(["frame 1"] + [f"press {k} cd:14+1 START {what} pass={p} cd=14 since=1 frame={2 * p - 1} stage=0 window=0x00000013"
                                    for k, p, what in presses] +
                     ["moment 1 pass:201 pass=201 cd=14 since=1 frame=401 stage=0 window=0x00000013 buf=0 counter=0 db=0x80098934 "
                      "off=0 sx=0 sy=0 mode=0 w=320 h=240 bpp=16 bytes=153600", "end errors=0 moments=1"]) + "\n"
    (tmp_path / "frame.log").write_text(flog)
    doc = {"schema": 2, "vabs": [], "calls": r_calls, "voices": voices, "keys": keys, "eos": []}
    if bind:
        doc["frame_log"] = {"sha256": hashlib.sha256(flog.encode()).hexdigest(),
                            "presses": [{"k": k, "spec": "cd:14+1", "what": what, "pass": p, "frame": 2 * p - 1} for k, p, what in presses]}
    jp.write_text(json.dumps(doc))
    trusted = tmp_path / "recordings.yaml"
    trusted.write_text(f"- json {hashlib.sha256(jp.read_bytes()).hexdigest()} frame {hashlib.sha256(flog.encode()).hexdigest()}\n"
                       if trust and not bind else "")
    monkeypatch.setattr(live, "TRUSTED", str(trusted))
    return lp, jp


def bgm_run(tmp_path, capsys, monkeypatch, **kw):
    lp, jp = bgm_world(tmp_path, monkeypatch, **kw)
    rc = live.main(["--bgm", str(lp), str(jp)])
    return rc, capsys.readouterr().out


def last(out):
    return out.splitlines()[-1]


def test_bgm_an_equal_run_passes(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch)
    assert rc == 0, out
    assert last(out).startswith("libsnd-live: bgm PASS (2 plays, 4 of 4 rewinds on Redux's tick, 16 of 16 score key ons with the same "
                                "note on Redux's voice")
    assert "Redux's 7 groups on tick +1 (0 off it), live's 7 on tick +1 (0 off it)" in out
    assert "rewind: Redux's loop end at score tick 76 (frame 77), live marker 1 at score tick 76: on Redux's tick (+0)" in out
    assert "stage change (from the first stop to the reopen): Redux 7 calls, live 7: equal in order and arguments" in out
    assert "pause screen: Redux passes 60..110" in out and "equal in order and arguments" in out
    assert "SE key on: Redux mask 0x100000 [(20, 20480, 1486, 33023, 8128, 3869, 3900)], live mask 0x100000" in out


def test_bgm_rule_t_lets_redux_key_the_first_chord_a_frame_later(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, redux_first_late=True)
    assert rc == 0, out
    assert "(0 off it; the first one frame later, rule T)" in out and "T x2" in out


# finding 1: the rewinds, one to one on Redux's tick derived from the score

def test_bgm_a_marker_moved_alone_fails(tmp_path, capsys, monkeypatch):
    # only the live marker moves, one tick, inside the gap between key ons (77 .. 81): the key ons stay where they are
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, marker_shift=1)
    assert rc == 1 and "rewind 1 (score tick 77) not on Redux's tick 76 (+1)" in last(out)
    assert "Redux's 7 groups on tick +1 (0 off it), live's 7 on tick +1 (0 off it)" in out       # the key ons alone still agree
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, marker_shift=-3)
    assert rc == 1 and "(-3)" in last(out)


def test_bgm_a_missing_or_extra_marker_fails(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, markers=(76, 216))
    assert rc == 1 and "Redux's loop end at score tick 146 has no live rewind" in last(out)
    assert "missing: no live marker" in out
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, extra_marker=100)
    assert rc == 1 and "live rewind 9 at score tick 100 has no loop end on Redux" in last(out)
    # m7-sndbgm1 r2 review, P1: a marker between the first stop (live vblank 250) and the reopen (310), outside every compared
    # window: r2 dropped it and passed with 4 of 4 rewinds
    lp, jp = bgm_world(tmp_path, monkeypatch)
    lp.write_text(lp.read_text() + "pc_game: snd rewind vblank=280 tick=280 acc=0 seq=0 n=4\n")
    assert live.main(["--bgm", str(lp), str(jp)]) == 1
    out = capsys.readouterr().out
    assert "1 live rewind marker(s) not on any play's compared loop ends (first: marker 4 at vblank 281)" in last(out)
    assert "live rewind marker 4 (tick 280, vblank 281, access 0 sequence 0): outside every live play of the score (play 1 30..250, " \
           "play 2 310..410)" in out
    # one before the first open fails the same way
    lp, jp = bgm_world(tmp_path, monkeypatch)
    lp.write_text("pc_game: snd rewind vblank=5 tick=5 acc=0 seq=0 n=7\n" + lp.read_text())
    assert live.main(["--bgm", str(lp), str(jp)]) == 1 and "(first: marker 7 at vblank 6)" in last(capsys.readouterr().out)


def test_bgm_key_ons_off_the_timetable_fail(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, late_keys=1)
    # four of play 1's seven groups a frame late: the late ones set the phase, so the three on time are off it and so is a marker
    assert rc == 1 and "live key-on group(s) off the score's timetable" in last(out) and "the live key ons +1 frame(s)" in last(out)


def test_bgm_one_rewind_is_not_enough(tmp_path, capsys, monkeypatch):
    # a timetable with one loop end in play 1 and none in play 2 (play 2's live marker is then extra)
    monkeypatch.setattr(live, "score_schedule", lambda body, seq, limit: (lambda o, e: (o, e[:1] if limit > 150 else []))(
        *SCHEDULE(body, seq, limit)))
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, markers=(76,))
    assert rc == 1 and "loop rewind(s) compared (R5 needs at least two)" in last(out)


SCHEDULE = live.score_schedule


# finding 2: notes matched by identity within each score-tick group, unexplained differences fail

def test_bgm_a_swapped_chord_fails(tmp_path, capsys, monkeypatch):
    # the same voice mask (1 and 2) with the chord's two notes swapped between the voices: the r1 metric scored it 100 %
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices={(1, 10, 61): 2, (1, 10, 62): 1})
    assert rc == 1 and "1 voice difference(s) from the same state not in" in last(out)
    assert "14 of 16 score key ons" not in out and "14 with the same note on Redux's voice" in out
    assert "not listed: play 1 tick    +10" in out


def test_bgm_a_listed_same_state_difference_passes_and_a_stale_line_fails(tmp_path, capsys, monkeypatch):
    swap = {(1, 10, 61): 2, (1, 10, 62): 1}
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices=swap, acks=((1, 10, "1,2", "2,1"),))
    assert rc == 0, out
    assert "1 listed in" in out and "rule E" in out
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, acks=((1, 10, "1,2", "2,1"),))
    assert rc == 1 and "1 group(s) of" in last(out) and "did not occur (first: play 1 tick 10)" in last(out)


def test_bgm_a_swapped_chord_after_an_acknowledged_difference_fails(tmp_path, capsys, monkeypatch):
    # m7-sndbgm1 r2 review, P1: the listed difference (note 60 of tick 4 on live voice 5) leaves voices 0 and 5 differing; the chord
    # of tick 10 then swapped on voices 1 and 2 touches neither: r2 called it rule B's cascade and passed
    moved = {(1, 4, 60): 5}
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices=moved, acks=((1, 4, "0", "5"),))
    assert rc == 0, out                                       # the listed difference alone passes
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices={**moved, (1, 10, 61): 2, (1, 10, 62): 1}, acks=((1, 4, "0", "5"),))
    assert rc == 1 and "1 voice difference(s) on voices the earlier difference does not reach, not in" in last(out)
    assert "not listed: play 1 tick    +10" in out and "(moves R1/L2, R2/L1 touch no voice whose state differed)" in out
    # a move that does touch the differing voices is the cascade: note 60 of tick 40 on voice 5 too (voice 5 differed)
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices={**moved, (1, 40, 60): 5}, acks=((1, 4, "0", "5"),))
    assert rc == 0, out
    assert "from a state left different on the voices it left different: 1 (B)" in out


def test_bgm_a_key_off_ends_a_difference_so_the_next_one_is_its_own(tmp_path, capsys, monkeypatch):
    # the listed swap of tick 10 leaves voices 1 and 2 holding other notes; both sides key them off in tick 80, so before that tick's
    # chord every voice is in the same state again: the same swap there is its own cause (r2 kept the old notes and called it B)
    swap = {(1, 10, 61): 2, (1, 10, 62): 1, (1, 80, 61): 2, (1, 80, 62): 1}
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices=swap, acks=((1, 10, "1,2", "2,1"),), offs={(1, 80): 0b110})
    assert rc == 1 and "1 voice difference(s) from the same state not in" in last(out)
    assert "not listed: play 1 tick    +80" in out
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices=swap, acks=((1, 10, "1,2", "2,1"), (1, 80, "1,2", "2,1")),
                      offs={(1, 80): 0b110})
    assert rc == 0, out


def test_bgm_a_key_on_without_its_voice_record_fails(tmp_path, capsys, monkeypatch):
    lp, jp = bgm_world(tmp_path, monkeypatch)
    lines = lp.read_text().splitlines()
    drop = next(i for i, ln in enumerate(lines) if "snd voice" in ln and "v=0 " in ln)
    lp.write_text("\n".join(lines[:drop] + lines[drop + 1:]) + "\n")
    assert live.main(["--bgm", str(lp), str(jp)]) == 1
    assert "records x1" in last(capsys.readouterr().out)


def test_bgm_too_few_key_ons_on_redux_voice_fails(tmp_path, capsys, monkeypatch):
    moved = {**{(1, t, 60): 5 for t in (4, 40, 110, 180)}, **{(2, t, 60): 5 for t in (4, 40)}}     # 6 of the 16 key ons
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, live_voices=moved)
    assert rc == 1 and "% of the score key ons on Redux's voice" in last(out)


# finding 3: the stop's target and the pause SE's effective key on

def test_bgm_a_stop_of_another_sequence_fails(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, stop_args=(0, 1))
    assert rc == 1 and "the stage change's score and bank calls differ" in last(out)
    assert "differs: Redux ('_SsSndPlay_8007013c', (0, 0, None, None)) live ('_SsSndPlay_8007013c', (0, 1, None, None))" in out


@pytest.mark.parametrize("change", [dict(voice=21), dict(pitch=0x05CF), dict(addr=0x5010), dict(vl=0x0F1E)])
def test_bgm_another_pause_se_with_the_same_call_order_fails(tmp_path, capsys, monkeypatch, change):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, se_live=change)
    assert rc == 1 and "the pause screen's calls differ" in last(out)
    assert "SpuSetKeyOnWithAttr      Redux     1 live     1\n" in out          # the same calls, the same order: only the key on differs
    assert "<- differs" in next(ln for ln in out.splitlines() if ln.strip().startswith("SE key on:"))


def test_bgm_a_pause_se_without_its_voice_records_on_both_sides_fails(tmp_path, capsys, monkeypatch):
    # m7-sndbgm1 r2 review, P1: the call order and both masks intact, the keyed voice's record gone on both sides: r2 compared
    # `mask 0x100000 []` with itself and passed
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, se_records=False)
    assert rc == 1, out
    assert "SE key on: Redux mask 0x100000 [], live mask 0x100000 []" in out
    assert "Redux SE key on mask 0x100000: voice records for no voice, not one for each voice of the mask" in out
    assert ("1 Redux pause SE key on(s) without a voice record for each voice of the mask; 1 live pause SE key on(s) without a voice "
            "record for each voice of the mask") in last(out)


def test_bgm_a_pause_call_more_fails(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, pause_extra=True)
    assert rc == 1 and "the pause screen's calls differ" in last(out)
    assert "SsUtKeyOffV              Redux     1 live     2   <- differs" in out


def test_bgm_a_reopen_with_other_arguments_fails(tmp_path, capsys, monkeypatch):
    rc, out = bgm_run(tmp_path, capsys, monkeypatch, reopen_args=(BGM[0], 4, 1, 0))
    # the live side opens another count: the anchor is missing there, so the plays and the stage change differ
    assert rc == 1 and "libsnd-live: bgm FAIL" in last(out)


# finding 4: the press events belong to the recording

def test_bgm_a_frame_log_of_another_run_is_a_setup_error(tmp_path, capsys, monkeypatch):
    lp, jp = bgm_world(tmp_path, monkeypatch)
    fl = tmp_path / "frame.log"
    fl.write_text(fl.read_text().replace("pass=60 cd=14 since=1 frame=119", "pass=60 cd=14 since=1 frame=123"))
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    assert "is not the frame-probe log recorded with" in capsys.readouterr().out


def test_bgm_a_recording_without_a_binding_takes_frame_log_only_as_a_trusted_pair_on_its_pass_clock(tmp_path, capsys, monkeypatch):
    lp, jp = bgm_world(tmp_path, monkeypatch, bind=False)
    assert live.main(["--bgm", str(lp), str(jp)]) == 0, capsys.readouterr().out
    capsys.readouterr()
    fl = tmp_path / "frame.log"
    good = fl.read_text()
    # m7-sndbgm1 r2 review, P2: a sidecar whose changed press stamps still satisfy the pass clock (press 12 down one pass later, on a
    # frame inside that pass): r2 took it and moved the pause; the pair is no longer the trusted one
    moved = good.replace("press 12 cd:14+1 START down pass=60 cd=14 since=1 frame=119", "press 12 cd:14+1 START down pass=61 cd=14 since=1 frame=121")
    assert moved != good
    fl.write_text(moved)
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    out = capsys.readouterr().out
    assert "binds no frame-probe log" in out and "does not name it with" in out and "record again" in out
    # the right frame.log but no trusted pair listed: refused as well
    fl.write_text(good)
    lp, jp = bgm_world(tmp_path, monkeypatch, bind=False, trust=False)
    assert live.main(["--bgm", str(lp), str(jp)]) == 2 and "does not name it with" in capsys.readouterr().out
    # a listed pair still has to sit on the recording's own pass clock (another run's timing, then a longer run's endpoint)
    for change, what in ((("pass=60 cd=14 since=1 frame=119", "pass=60 cd=14 since=1 frame=123"), "press 12 down at pass 60 frame 123"),
                         (("pass:201 pass=201", "pass:301 pass=301"), "the endpoint")):
        fl.write_text(good.replace(*change))
        (tmp_path / "recordings.yaml").write_text(f"- json {hashlib.sha256(jp.read_bytes()).hexdigest()} frame "
                                                  f"{hashlib.sha256(fl.read_bytes()).hexdigest()}\n")
        assert live.main(["--bgm", str(lp), str(jp)]) == 2
        out = capsys.readouterr().out
        assert "does not belong to" in out and what in out


def test_bgm_without_the_frame_log_or_the_anchor_is_a_setup_error(tmp_path, capsys, monkeypatch):
    lp, jp = bgm_world(tmp_path, monkeypatch, bind=False)
    (tmp_path / "frame.log").unlink()
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    lp, jp = bgm_world(tmp_path, monkeypatch)
    doc = json.loads(jp.read_text())
    doc["calls"] = [c for c in doc["calls"] if c["fn"] != "SsSepOpen"]
    jp.write_text(json.dumps(doc))
    assert live.main(["--bgm", str(lp), str(jp)]) == 2
    assert "setup error" in capsys.readouterr().out
