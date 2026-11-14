"""tools/pc/livewalk.py and the `recs=` parser of tools/pc/jev_run.py on made-up state lines only (no disc, no build): the record legs'
decisions (HUNT, AIMAT with both kinds of "until", SEQ, TURN, UNTIL) and the pass-to-cd moment rewrite on a hand-written replay log."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import jev_run  # noqa: E402
import livewalk as lw  # noqa: E402


def line(pas=7044, x=0, z=0, yaw=0, recs="-", lk="-", hp=96):
    return (f"S pass={pas} cd=15 stage=29 win=48 x={x} y=-1 z={z} yaw={yaw} hp={hp} gmode=3 mode=0 msg=0 ask=0 sel=0 txt=0 stun=0 "
            f"lock=0 fire=0 rand_calls=1 area=0 foe=-1 lk={lk} recs={recs}")


def state(**kw):
    return jev_run.parse_state_line(line(**kw))


def rec(i, kind, life, x, z, run=1, pool="f"):
    return f"{pool}{i}:{kind}:{life}:{x}:-1:{z}:1:0:{run}"


def test_parse_recs():
    s = state(recs=",".join([rec(1, 14, 448, 2560, 2560), rec(9, 2, 480, -3200, -2300, run=0), rec(0, 17, 576, 5, 6, pool="b")]),
              lk="f9")
    assert s["lk"] == "f9" and s["hp"] == 96 and s["x"] == 0
    assert s["recs"][1] == {"pool": "f", "index": 9, "kind": 2, "life": 480, "x": -3200, "y": -1, "z": -2300, "mode": 1, "sub": 0,
                            "run": 0}
    assert s["recs"][2]["pool"] == "b" and s["recs"][2]["kind"] == 17
    assert state()["recs"] == []
    assert "recs" not in jev_run.parse_state_line("S pass=1 cd=0 x=1")           # a line without --jev-recs
    with pytest.raises(ValueError):
        jev_run.parse_recs("f1:2:3")


def test_hunt_walks_aims_fires_and_ends():
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [2], "fire": 700, "aim": 60, "seq": ["R2+SQUARE 4", "R2 4"]}])
    far = rec(9, 2, 480, 0, -2000)                    # straight ahead (yaw 0 faces -z), 2000 away: walk
    assert w(state(recs=far)) == "A UP 6"
    assert w.target == ("f", 9, 2)
    side = rec(9, 2, 480, -500, -100)                 # within 700, to the left (yaw 0x400 faces -x): turn with R1
    assert w(state(recs=side)).startswith("A R1 ")
    ahead = rec(9, 2, 480, 0, -500)
    assert w(state(recs=ahead)) == "A R2+SQUARE 4"
    assert w(state(recs=ahead)) == "A R2 4"
    r = w(state(pas=7100, recs=rec(1, 14, 448, 2560, 2560)))                     # the part left the pool: the leg ends
    assert r == "A - 4" and w.i == 1 and w.kills == [(7100, ("f", 9, 2), 0)]


def test_hunt_all_within_and_asleep():
    recs = ",".join([rec(7, 2, 480, 0, -300, run=0), rec(8, 2, 480, 0, -5000)])
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [2], "all": True, "within": 1000, "aim": 0, "seq": ["R2+TRIANGLE 12"]}])
    assert w(state(recs=recs)) == "A R2+TRIANGLE 12" and w.target == ("f", 7, 2)    # asleep counts; f8 is out of reach
    assert w(state(recs=rec(8, 2, 480, 0, -5000))) == "A - 4" and w.i == 1          # f7 gone, none left within 1000
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [2], "wake": False, "aim": 0}])
    assert w(state(recs=rec(7, 2, 480, 0, -300, run=0))) == "A - 4" and w.i == 1    # wake false: a sleeping part is no target
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [2], "n": 1, "aim": 0}])
    w(state(recs=rec(7, 2, 480, 0, -300)))
    assert w(state(recs=rec(7, 2, 480, 0, -300))).startswith("Q hunt")             # out of steps


def test_aimat_until_record_gone():
    roof = rec(1, 14, 448, 2560, 2560)
    w = lw.LiveWalker([{"act": "AIMAT", "at": [0, -1000], "aim": 20, "seq": ["R2+TRIANGLE 12"],
                        "until": {"kinds": [14], "near": [2560, 2560]}}])
    assert w(state(yaw=100, recs=roof)) == "A L1 4"                                  # yaw 100 -> 0
    assert w(state(yaw=0, recs=roof)) == "A R2+TRIANGLE 12"
    assert w(state(yaw=300, recs=roof)) == "A R2+TRIANGLE 12"                        # aimed once: a lock turning the player is not undone
    assert w(state(recs="-")) == "A - 4" and w.kills[0][1] == ("f", 1, 14)
    w = lw.LiveWalker([{"act": "AIMAT", "at": [0, -1000], "seq": ["R2 6"], "once": True, "until": {"kinds": [14], "near": [2560, 2560]}}])
    assert w(state(recs=roof)) == "A R2 6"
    assert w(state(recs=roof)).startswith("Q aim leg 0")                              # the sequence ended, the roof lives


def test_aimat_until_all_and_plain():
    parts = ",".join([rec(7, 2, 480, 100, 100), rec(9, 2, 480, 9000, 9000)])
    w = lw.LiveWalker([{"act": "AIMAT", "at": [0, -1000], "seq": ["R2+TRIANGLE 12"], "until": {"kinds": [2], "near": [0, 0], "r": 3000,
                                                                                               "all": True}}])
    assert w(state(recs=parts)) == "A R2+TRIANGLE 12"
    assert w(state(recs=rec(9, 2, 480, 9000, 9000))) == "A - 4" and w.i == 1          # the far one does not count
    w = lw.LiveWalker([{"act": "AIMAT", "at": [0, -1000], "seq": ["CROSS 6", "- 6"], "once": True}])
    assert [w(state()) for _ in range(3)] == ["A CROSS 6", "A - 6", "A - 4"] and w.i == 1


def test_seq_turn_until():
    w = lw.LiveWalker([{"act": "SEQ", "seq": ["LEFT 6", "UP 4"]}, {"act": "TURN", "yaw": 2976, "tol": 10}, {"act": "UNTIL", "n": 1}])
    assert w(state()) == "A LEFT 6" and w(state()) == "A UP 4" and w(state()) == "A - 4"
    assert w(state(yaw=2900)) == "A R1 4"
    assert w(state(yaw=2970)) == "A - 4" and w.i == 2
    assert w(state(recs=rec(1, 14, 448, 0, 0))) == "A - 6"
    assert w(state(recs=rec(1, 14, 448, 0, 0))).startswith("Q the pools")
    w = lw.LiveWalker([{"act": "UNTIL"}])
    assert w(state()) == "A - 4" and w.i == 1


def test_walking_legs_still_work():
    w = lw.LiveWalker([{"x": 0, "z": -1000, "r": 50}])
    assert w(state()) == "A UP 6"


LOG = """pc_game: press 1 cd:9+400 START down at pass=3817 cd=9 since=400 vblank=7639 stage=1 window=0x00000014
pc_game: press 1 cd:9+400 START up at pass=3823 cd=9 since=406 vblank=7651 stage=1 window=0x00000014
pc_game: press 2 pass:7044 DOWN+LEFT down at pass=7044 cd=15 since=1137 vblank=1 stage=29 window=0x00000014
pc_game: press 3 pass:7050 R2+TRIANGLE down at pass=7050 cd=16 since=0 vblank=1 stage=29 window=0x00000014
"""


def test_cd_moments():
    script = "# head\ncd:9+400 START,6\n\npass:7044 DOWN+LEFT,6\npass:7050 R2+TRIANGLE,12\n"
    text, changed, kept = lw.cd_moments(script, LOG)
    assert text == "# head\ncd:9+400 START,6\n\ncd:15+1137 DOWN+LEFT,6\npass:7050 R2+TRIANGLE,12\n"
    assert (changed, kept) == (1, 1)
    with pytest.raises(lw.LiveError):
        lw.cd_moments(script + "pass:8000 UP,6\n", LOG)                               # never fired
    with pytest.raises(lw.LiveError):
        lw.cd_moments("cd:9+400 START,6\npass:7045 DOWN+LEFT,6\n", LOG)              # fired at another pass
