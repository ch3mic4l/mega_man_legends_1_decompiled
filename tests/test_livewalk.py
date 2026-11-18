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


# ---- m7-segroute62: shots= and the DODGE leg -------------------------------------------------------------------------------

def dline(pas, x=0, z=0, yaw=2048, boss=(0, -1, 2300, 0), shots="-", hp=112):
    recs = "b0:19:10240:{}:{}:{}:1:{}:1".format(*boss) if boss else "-"
    return jev_run.parse_state_line(line(pas=pas, x=x, z=z, yaw=yaw, recs=recs, lk="b0", hp=hp) + f" shots={shots}")


def test_parse_shots():
    s = dline(42900, shots="s4:48:0:-142:-200:-103:1:0:1,t0:141:0:-200:-117:-424:1:0:1")
    assert s["shots"][0] == {"pool": "s", "index": 4, "kind": 48, "life": 0, "x": -142, "y": -200, "z": -103, "mode": 1, "sub": 0,
                             "run": 1}
    assert s["shots"][1]["pool"] == "t" and s["recs"][0]["pool"] == "b"
    assert dline(1)["shots"] == [] and "shots" not in state()


def test_dodge_fires_runs_across_a_jump_and_jumps_on_its_way_down():
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "jump": [5], "jy": -100}])
    assert w(dline(42900)) == "A R2+TRIANGLE 4"                                   # sub 0: fire
    # the boss jumps at the player from +z (yaw 2048 faces +z): run across its line, the side kept for the whole jump
    r = w(dline(42910, boss=(0, -383, 1174, 5)))
    assert r in ("A LEFT 4", "A RIGHT 4")
    assert w(dline(42912, x=32 if r == "A RIGHT 4" else -32, boss=(0, -523, 1164, 5))) == r
    assert w(dline(42914, boss=(0, -263, 454, 5))) == r                           # coming down, but still above -100
    assert w(dline(42916, boss=(0, -1, 99, 5))) == "A CROSS 6"                     # down past -100: jump (once)
    assert w(dline(42918, boss=(0, -1, 99, 5))) == r                              # landed (y stays): re-armed for the next hop
    assert w(dline(42920, boss=(0, -300, 300, 5))) == r                           # the next hop goes up
    assert w(dline(42922, boss=(0, -90, 200, 5))) == "A CROSS 6"                  # and down: its own jump
    assert w(dline(43000, boss=(0, -1, 99, 0))) == "A R2+TRIANGLE 4"
    assert w(dline(43002, boss=None)) == "A - 4" and w.i == 1                      # the boss record is gone: the leg ends


def test_dodge_windows_shots_and_the_end_by_a_move():
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "shot": [48], "r": 700, "windows": {"6": [[50, 60]]}, "seq": ["R2+TRIANGLE 6"]}])
    assert w(dline(43000, boss=(0, -258, 600, 6))) == "A R2+TRIANGLE 6"           # sub 6 entered at 43000
    assert w(dline(43049, boss=(0, -258, 600, 6))) == "A R2+TRIANGLE 6"
    assert w(dline(43050, boss=(0, -258, 600, 6))) in ("A LEFT 4", "A RIGHT 4")     # its shot window
    assert w(dline(43061, boss=(0, -258, 600, 6))) == "A R2+TRIANGLE 6"
    # a shot that comes nearer (two lines) within 700: run across its motion (it flies along -z, so LEFT or RIGHT)
    assert w(dline(43062, boss=(0, -258, 600, 6), shots="s4:48:0:0:-200:600:1:0:1")) == "A R2+TRIANGLE 6"
    assert w(dline(43064, boss=(0, -258, 600, 6), shots="s4:48:0:0:-200:400:1:0:1")) in ("A LEFT 4", "A RIGHT 4")
    assert w(dline(43066, x=4000, boss=(0, -258, 600, 6))) == "A - 4" and w.i == 1 and w.arrived   # moved 4000: an area change



def test_two_dodge_legs_apart_each_fight_their_own_boss():
    # segroute62 review P2: the second fight starts 2000 units from where the first ended; it must not end at once
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19]}, {"act": "DODGE", "boss": [19]}])
    assert w(dline(100)) == "A R2+TRIANGLE 4" and w.i == 0
    assert w(dline(102, boss=None)) == "A - 4" and w.i == 1                        # the first boss is gone
    assert w(dline(104, x=2000)) == "A R2+TRIANGLE 4" and w.i == 1 and not w.arrived  # a live boss: the second fight goes on
    assert w(dline(106, x=2000)) == "A R2+TRIANGLE 4" and w.i == 1
    assert w(dline(108, x=6000)) == "A - 4" and w.i == 2                           # its own move of 4000: that leg's area change

def test_dodge_heal_plays_its_presses_once_past_the_message_taps():
    # m7-segroute68: below 40 life the leg plays its heal presses as written, once, also while a menu question is up (the taps
    # would answer it), then fights on
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "heal": {"below": 40, "seq": ["START 6", "- 2", "DOWN 4", "CROSS 4"]}}])
    assert w(dline(100, hp=48)) == "A R2+TRIANGLE 4"
    assert w(dline(102, hp=36)) == "A START 6"
    asked = jev_run.parse_state_line(line(pas=104, yaw=2048, recs="b0:19:10240:0:-1:2300:1:0:1", lk="b0", hp=36)
                                     .replace("msg=0 ask=0", "msg=1 ask=1") + " shots=-")
    assert w(asked) == "A - 2"
    assert w(dict(asked, **{"pass": 106})) == "A DOWN 4"
    assert w(dict(asked, **{"pass": 108})) == "A CROSS 4"
    assert w(dline(110, hp=84)) == "A R2+TRIANGLE 4"
    assert w(dline(112, hp=20)) == "A R2+TRIANGLE 4"                               # once only
    # m7-segroute78: the player moved 1,200 + 600 units while the heal presses played (a knock-back, in steps under 1,500): the
    # leg fights on (the area-change test compares with the position at the last heal press, not with the one before the menu)
    wk = lw.LiveWalker([{"act": "DODGE", "boss": [19], "heal": {"below": 40, "seq": ["START 6", "- 2", "- 2"]}}])
    assert wk(dline(100, hp=36)) == "A START 6"
    assert wk(dline(102, x=1200, hp=36)) == "A - 2"
    assert wk(dline(104, x=1200, z=600, hp=84)) == "A - 2"
    assert wk(dline(106, x=1300, z=600, hp=84)) == "A R2+TRIANGLE 4" and wk.i == 0
    # a second fight leg starts with its own heal unplayed
    w2 = lw.LiveWalker([{"act": "DODGE", "boss": [19]}, {"act": "DODGE", "boss": [19], "heal": {"below": 40, "seq": ["START 6"]}}])
    assert w2(dline(100, hp=20)) == "A R2+TRIANGLE 4"                              # no heal on the first leg
    assert w2(dline(102, boss=None)) == "A - 4" and w2.i == 1
    assert w2(dline(104, hp=20)) == "A START 6"


def sline(pas, x=0, z=0, yaw=0, recs="-", shots="-", hp=112):
    return jev_run.parse_state_line(line(pas=pas, x=x, z=z, yaw=yaw, recs=recs, hp=hp) + f" shots={shots}")


def way(ux, uz, yaw=0):
    return "A " + lw.doorroute.steer(ux, uz, 1, yaw)


def test_hunt_dodge_steps_away_from_the_shot_line_and_flips_at_a_wall():
    # m7-segroute62: Main Gate's turret shots (kind 9, pool s) coming along -x at z 0; the player at z 50 steps to +z (away from the line)
    leg = {"act": "HUNT", "kinds": [67], "fire": 3000, "aim": 0, "seq": ["TRIANGLE 6"], "dodge": {"shot": [9], "r": 600}}
    w = lw.LiveWalker([leg])
    foe = rec(0, 67, 640, 2000, 0)
    assert w(sline(100, z=50, recs=foe)) == "A TRIANGLE 6"                     # no shot yet: fire
    assert w(sline(102, z=50, recs=foe, shots="s1:9:0:600:-200:0:0:0:1")) == "A TRIANGLE 6"   # first sight: no motion known yet
    assert w(sline(104, z=50, recs=foe, shots="s1:9:0:528:-200:0:0:0:1")).startswith(way(0, 1) + " ")
    # the step did not move the player (a wall on +z): the next one goes to -z
    assert w(sline(106, z=50, recs=foe, shots="s1:9:0:456:-200:0:0:0:1")).startswith(way(0, -1) + " ")
    # a shot going away is no threat
    assert w(sline(108, z=10, recs=foe, shots="s1:9:0:-600:-200:0:0:0:1")) == "A TRIANGLE 6"


def test_hunt_dodge_jump_adds_cross_once_the_shot_is_near():
    # m7-segroute78: "jump": D also presses CROSS with the step once the shot is within D (Main Gate area 1's corridor, x up to 479)
    leg = {"act": "HUNT", "kinds": [87], "fire": 3000, "aim": 0, "seq": ["R2+SQUARE 6"], "dodge": {"shot": [1], "r": 600, "jump": 300}}
    w = lw.LiveWalker([leg])
    foe = rec(3, 87, 2560, 2000, 0)
    assert w(sline(100, z=50, recs=foe, shots="s1:1:0:600:-200:0:0:0:1")) == "A R2+SQUARE 6"
    far = w(sline(102, z=50, recs=foe, shots="s1:1:0:500:-200:0:0:0:1"))
    assert far.startswith(way(0, 1) + " ") and "CROSS" not in far              # within r, not yet within jump: the step alone
    near = w(sline(104, z=50, recs=foe, shots="s1:1:0:250:-200:0:0:0:1"))
    assert "+CROSS " in near and near.startswith("A ")


def test_hunt_spot_back_and_a_walking_leg_dodge():
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [61], "fire": 1500, "back": 600, "aim": 0, "seq": ["TRIANGLE 6"],
                        "spot": {"x": 0, "z": 0, "r": 60}}])
    assert w(sline(100, x=0, z=300, recs=rec(2, 61, 512, 0, -1000))) == way(0, -1) + " 4"   # off the spot: back to it first
    assert w(sline(102, recs=rec(2, 61, 512, 0, -1000))) == "A TRIANGLE 6"
    assert w(sline(104, recs=rec(2, 61, 512, 0, -400))) == way(0, 1) + " 6"              # closer than "back": walk away
    w = lw.LiveWalker([{"x": 0, "z": -3000, "r": 50, "dodge": {"shot": [9], "r": 500, "side": -1}}])
    assert w(sline(100, shots="s0:9:0:0:-200:-500:0:0:1")) == "A UP 6"                       # first sight
    assert w(sline(102, shots="s0:9:0:0:-200:-430:0:0:1")).startswith(way(1, 0) + " ")       # coming along +z: side -1 = +x


def test_dodge_timed_jump_still_window_and_flee():
    # m7-segroute64: a jump T passes into a sub-mode (once per entry), a still window (fire, no dodge), a flee window (run away to R)
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "shot": [48], "jumps": {"5": 28}, "still": {"3": [[0, 40]]},
                        "flee": {"4": [[10, 60, 1500]]}}])
    assert w(dline(100, boss=(0, -187, 600, 5))) == "A R2+TRIANGLE 4"             # sub 5 entered at 100
    assert w(dline(126, boss=(0, -187, 600, 5))) == "A R2+TRIANGLE 4"
    assert w(dline(128, boss=(0, -187, 600, 5))) == "A CROSS 6"                    # 28 passes in: jump
    assert w(dline(130, boss=(0, -1, 600, 5))) == "A R2+TRIANGLE 4"               # once per entry
    assert w(dline(200, boss=(0, -1, 600, 3))) == "A R2+TRIANGLE 4"               # sub 3 entered at 200
    # a shot coming at the player in sub 3's still window: no dodge, keep firing
    assert w(dline(202, boss=(0, -1, 600, 3), shots="s4:48:0:0:-200:400:1:0:1")) == "A R2+TRIANGLE 4"
    assert w(dline(204, boss=(0, -1, 600, 3), shots="s4:48:0:0:-200:300:1:0:1")) == "A R2+TRIANGLE 4"
    assert w(dline(300, boss=(0, -187, 600, 4))) == "A R2+TRIANGLE 4"             # sub 4 entered at 300, flee from 310
    r = w(dline(310, boss=(0, -187, 600, 4)))
    assert r not in ("A R2+TRIANGLE 4", "A CROSS 6") and r.startswith("A ")       # 600 from the boss: run away from it
    assert w(dline(312, z=-1000, boss=(0, -187, 600, 4))) == "A R2+TRIANGLE 4"    # 1600 away: fire again
    assert w(dline(372, boss=(0, -187, 600, 4))) == "A R2+TRIANGLE 4"             # past the window


def test_dodge_sseq_per_sub_mode():
    # m7-segroute82: "sseq" {sub: [...]} replaces "seq" in that boss sub-mode, in still windows too
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "shot": [48], "seq": ["R2+SQUARE 4"], "still": {"5": [[0, 60]]},
                        "sseq": {"6": ["R2+TRIANGLE 38", "UP+LEFT 4"], "5": ["R2+TRIANGLE 8"]}}])
    assert w(dline(100, boss=(0, -1, 600, 3))) == "A R2+SQUARE 4"
    assert w(dline(200, boss=(0, -1, 600, 6))) in ("A R2+TRIANGLE 38", "A UP+LEFT 4")
    assert w(dline(202, boss=(0, -1, 600, 6))) in ("A R2+TRIANGLE 38", "A UP+LEFT 4")
    assert w(dline(300, boss=(0, -1, 600, 5))) == "A R2+TRIANGLE 8"               # sub 5's still window


def test_dodge_mark_runs_away_from_a_still_shot():
    # m7-segroute86: "mark": listed shots within R that are still in the air (y above "air", default 0), moving or not, send the
    # player away from them, before the still window; one on the player's own spot sends it away from the boss; landed shots,
    # farther shots and other kinds leave the leg as it was
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "shot": [48], "still": {"5": [[0, 60]]}, "mark": {"shot": [50], "r": 300}}])
    assert w(dline(100, boss=(0, -1, 600, 5))) == "A R2+TRIANGLE 4"
    assert w(dline(102, boss=(0, -1, 600, 5), shots="s1:50:0:0:-900:500:1:0:1")) == "A R2+TRIANGLE 4"   # 500 away
    assert w(dline(104, boss=(0, -1, 600, 5), shots="s1:51:0:0:-900:100:1:0:1")) == "A R2+TRIANGLE 4"   # not a mark kind
    assert w(dline(105, boss=(0, -1, 600, 5), shots="s1:50:0:0:123:100:1:0:1")) == "A R2+TRIANGLE 4"    # landed
    away = w(dline(106, boss=(0, -1, 600, 5), shots="s1:50:0:0:-900:100:1:0:1"))                        # 100 north: run south
    on = w(dline(108, boss=(0, -1, 600, 5), shots="s1:50:0:0:-900:0:1:0:1"))                            # on the spot: from the boss
    assert away.startswith("A ") and "TRIANGLE" not in away and away == on
    assert w(dline(110, boss=(0, -1, 600, 5), shots="s1:50:0:0:-500:0:1:0:1")) == away                 # stays still: keeps running
    # two marks: the nearer one pushes harder (east of the player at 50, west at 250: run west)
    two = w(dline(112, boss=(0, -1, 600, 5), shots="s1:50:0:50:-900:0:1:0:1,s2:50:0:-250:-900:0:1:0:1"))
    west = w(dline(114, boss=(0, -1, 600, 5), shots="s1:50:0:100:-900:0:1:0:1"))
    assert two == west and two != away


def test_dodge_mark_keeps_a_timed_jump():
    # m7-segroute86: a timed jump due while a mark sends the player running is pressed with the run (direction + CROSS), once
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "shot": [48], "jumps": {"6": 56}, "mark": {"shot": [50], "r": 450}}])
    assert w(dline(100, boss=(0, -1, 600, 6))) == "A R2+TRIANGLE 4"                                      # sub 6 entered at 100
    run = w(dline(154, boss=(0, -1, 600, 6), shots="s1:50:0:0:-900:100:1:0:1"))
    jump = w(dline(156, boss=(0, -1, 600, 6), shots="s1:50:0:0:-900:100:1:0:1"))
    assert "CROSS" not in run and jump.startswith(run.split(" ")[0] + " " + run.split(" ")[1] + "+CROSS ")
    assert w(dline(158, boss=(0, -1, 600, 6), shots="s1:50:0:0:-900:100:1:0:1")) == run                # once per entry


def test_dodge_leg_acts_where_the_player_is():
    # m7-segroute86: a DODGE leg with no point acts at once, however far from 0, 0 the player is (its "r" is the shot radius;
    # it used to walk to within "r" of 0, 0 first)
    w = lw.LiveWalker([{"act": "SEQ", "seq": []}, {"act": "DODGE", "boss": [19], "shot": [48], "r": 900}])
    assert w(dline(100, x=129, z=1960, boss=(0, -1, 600, 3))) == "A - 4"                                   # the empty SEQ ends
    assert w(dline(102, x=129, z=1960, boss=(0, -1, 600, 3))) == "A R2+TRIANGLE 4"                        # fires, no walk
    assert w.phase == "act"


def test_hunt_shots_hunts_shot_items_by_presence():
    # m7-segroute90: "shots": true hunts `shots=` items (life 0 there) and counts one as killed when it leaves the list
    def st(pas, shots):
        return jev_run.parse_state_line(line(pas=pas) + f" shots={shots}")
    crawler = "t3:19:0:0:-1:-500:1:0:1"
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [19], "shots": True, "aim": 0, "seq": ["R2+SQUARE 4"]}])
    assert w(st(7044, crawler)) == "A R2+SQUARE 4" and w.target == ("t", 3, 19)   # life 0, still a target
    assert w(st(7050, "-")) == "A - 4" and w.i == 1 and w.kills == [(7050, ("t", 3, 19), 0)]
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [19], "aim": 0}])                 # without it a shot item is no target
    assert w(st(7044, crawler)) == "A - 4" and w.i == 1


def test_walking_dodge_rec_steps_out_of_a_charging_record():
    # m7-pcplay68: Lake area 1's kind-61 records charge the player; a walking leg's dodge with "rec": [61] steps out of one like a shot
    # (records of other kinds, and shots of kinds not in "shot", are not threats)
    leg = {"x": 0, "z": -3000, "r": 50, "dodge": {"shot": [], "rec": [61], "r": 500, "side": -1}}
    w = lw.LiveWalker([dict(leg)])
    assert w(sline(100, recs=rec(3, 61, 512, 0, -500))) == "A UP 6"                         # first sight: no motion known yet
    assert w(sline(102, recs=rec(3, 61, 512, 0, -430))).startswith(way(1, 0) + " ")         # coming along +z: side -1 = +x
    w = lw.LiveWalker([dict(leg)])
    assert w(sline(100, recs=rec(3, 53, 160, 0, -500))) == "A UP 6"
    assert w(sline(102, recs=rec(3, 53, 160, 0, -430))) == "A UP 6"                         # kind 53 is not in "rec"
    w = lw.LiveWalker([dict(leg)])
    assert w(sline(100, shots="s0:61:0:0:-200:-500:0:0:1")) == "A UP 6"
    assert w(sline(102, shots="s0:61:0:0:-200:-430:0:0:1")) == "A UP 6"                     # a shot of kind 61 is not in "shot"


def test_turn_hold_and_settle():
    # m7-pcplay68: TURN's "hold" sets the press length and "settle" a wait after each press; "n" bounds the steps
    w = lw.LiveWalker([{"act": "TURN", "yaw": 3104, "tol": 4, "hold": 6, "settle": 10, "n": 5}])
    assert w(state(yaw=3000)) == "A R1 6"
    assert w(state(yaw=3040)) == "A - 10"
    assert w(state(yaw=3200)) == "A L1 6"
    assert w(state(yaw=3150)) == "A - 10"
    assert w(state(yaw=3150)) == "A L1 6"
    assert w(state(yaw=3150)).startswith("Q the turn")
    w = lw.LiveWalker([{"act": "TURN", "yaw": 3104, "tol": 4}, {"act": "UNTIL", "n": 1}])
    assert w(state(yaw=3000)) == "A R1 4" and w(state(yaw=3102)) == "A - 4" and w.i == 1


def test_check_route_refuses_a_live_hold_below_four():
    # m7-pcplay69: src/pc/game/jev_link.c refuses a live hold under JEV_MIN_HOLD (4) with `bad reply`; walk refuses the route first
    lw.check_route([{"act": "SEQ", "seq": ["CROSS 4"]}, {"act": "DODGE", "seq": ["R2 12"], "sseq": {"6": ["- 6"]},
                                                          "heal": {"below": 20, "seq": ["START 4"]}}, {"x": 1, "z": 2}])
    for bad, where in (({"act": "DODGE", "seq": ["R2 2"]}, r"seq\[0\] 'R2 2': hold 2"),
                       ({"act": "DODGE", "sseq": {"6": ["R2+SQUARE 4", "R2 3"]}}, r"sseq\.6\[1\] 'R2 3': hold 3"),
                       ({"act": "DODGE", "heal": {"below": 9, "seq": ["START 1"]}}, r"heal\.seq\[0\] 'START 1': hold 1"),
                       ({"act": "SEQ", "seq": ["CROSS"]}, r"not \"BUTTONS HOLD\"")):
        with pytest.raises(lw.LiveError, match=where):
            lw.check_route([{"x": 0, "z": 0}, bad])
    with pytest.raises(lw.LiveError, match="leg 1"):
        lw.check_route([{"x": 0, "z": 0}, {"act": "DODGE", "seq": ["R2 2"]}])


def test_walk_refuses_the_route_before_it_runs(tmp_path, capsys):
    route = tmp_path / "r.json"
    route.write_text('[{"act": "DODGE", "seq": ["R2 2"]}]')
    rc = lw.main(["walk", str(route), str(tmp_path / "o"), "--card1", "x.mcd", "--preamble", "p.press", "--from-pass", "1", "--end-pass", "2"])
    assert rc == 2 and "hold 2 is below 4" in capsys.readouterr().err
    assert not (tmp_path / "o").exists()


# ---- m7-pcplay69: the DODGE leg's "lob" and "near", the ORBIT leg -----------------------------------------------------------

def lob(i, x, z, kind=2):
    return f"s{i}:{kind}:0:{x}:-300:{z}:1:0:1"


def test_lob_threat_needs_a_thrown_shot_whose_line_passes_the_player():
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19]}])
    lb = {"shot": [2]}
    assert w.lob_threat(dline(100, shots=lob(0, 0, 2000)), lb) is None               # first sight: no speed yet
    assert w.lob_threat(dline(102, shots=lob(0, 0, 1820)), lb) == (0, -90, 0, 1820, ("s", 0))   # 90 a pass at the player
    assert w.lob_threat(dline(104, shots=lob(0, 0, 1810)), lb) is None               # held (5 a pass): left alone
    assert w.lob_threat(dline(106, shots=lob(0, 0, 1990)), lb) is None               # going away
    w.lob_threat(dline(108, shots=lob(0, 2000, 2000)), lb)
    assert w.lob_threat(dline(110, shots=lob(0, 2000, 1820)), lb) is None            # its line misses by 2000
    w.lob_threat(dline(112, shots=lob(1, 0, 2000, kind=7)), lb)
    assert w.lob_threat(dline(114, shots=lob(1, 0, 1820, kind=7)), lb) is None       # not a lob selector


def test_dodge_lob_strafes_across_without_r2_and_fires_every_other_step():
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "lob": {"shot": [2], "fire": "SQUARE"}}])
    assert w(dline(100, shots=lob(0, 0, 2000))) == "A R2+TRIANGLE 4"                 # no threat yet: the leg's own fire
    r1 = w(dline(102, shots=lob(0, 0, 1820)))
    r2 = w(dline(104, shots=lob(0, 0, 1640)))
    assert {r1, r2} in ({"A LEFT 4", "A LEFT+SQUARE 4"}, {"A RIGHT 4", "A RIGHT+SQUARE 4"})   # dead on: one side kept
    r3 = w(dline(106, x=-200 if "LEFT" in r1 else 200, shots=lob(0, 0, 1460)))       # crossed nothing: still that side
    assert r3.split()[1].split("+")[0] == r1.split()[1].split("+")[0]
    wl = lw.LiveWalker([{"act": "DODGE", "boss": [19], "lob": {"shot": [2], "lock": True}}])
    wl(dline(100, shots=lob(0, 0, 2000)))
    assert wl(dline(102, shots=lob(0, 0, 1820))).startswith("A R2+")


def test_dodge_lob_side_is_given_up_when_its_shot_leaves_the_pool():
    # pcplay69 review P2: s0 along -z with the player at x=100 takes one side; after s0 is gone, a new s0 with the player at x=-100
    # takes the side away from its own line, not the old shot's
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "lob": {"shot": [2]}}])
    lb = w.route[0]["lob"]
    w.lob_threat(dline(100, x=100, shots=lob(0, 0, 2000)), lb)
    s1 = dline(102, x=100, shots=lob(0, 0, 1820))
    first = w.lob_side(s1, lb, w.lob_threat(s1, lb))
    w.lob_threat(dline(104, x=100, shots="-"), lb)                                   # the shot is gone
    assert w.lob_sides == {}
    w.lob_threat(dline(106, x=-100, shots=lob(0, 0, 2000)), lb)
    s2 = dline(108, x=-100, shots=lob(0, 0, 1820))
    assert w.lob_side(s2, lb, w.lob_threat(s2, lb)) == -first
    w.next_leg()                                                                     # a new leg: no lob or orbit state left
    assert not any(hasattr(w, k) for k in ("lobprev", "lob_sides", "lob_n", "orb_side", "orb_n"))


def test_dodge_near_walks_to_a_far_boss_and_fires_from_near():
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "near": 1500, "near_fire": "SQUARE"}])
    far = [w(dline(100 + 2 * k, boss=(0, -1, 2300, 0))) for k in range(2)]
    assert {far[0], far[1]} == {"A UP 4", "A UP+SQUARE 4"}                           # yaw 2048 faces +z: the boss is ahead
    assert w(dline(110, boss=(0, -1, 1000, 0))) == "A R2+TRIANGLE 4"                  # near enough: the leg's fire


def test_orbit_circles_pulls_in_turns_at_a_wall_and_ends_with_the_boss():
    leg = {"act": "ORBIT", "boss": [19], "fire": "SQUARE"}
    a, b = lw.LiveWalker([dict(leg)]), lw.LiveWalker([dict(leg, side=-1)])
    ra = a(dline(100, boss=(0, -1, 1200, 0)))                                       # in the band: a sideways step
    rb = b(dline(100, boss=(0, -1, 1200, 0)))
    assert {ra, rb} == {"A LEFT 4", "A RIGHT 4"}
    assert a(dline(102, x=60, boss=(0, -1, 1200, 0))).endswith("+SQUARE 4")         # fire on every other step
    assert "UP" in a(dline(104, x=120, boss=(0, -1, 3000, 0)))                       # far: pulled in
    assert "DOWN" in a(dline(106, x=180, boss=(0, -1, 600, 0)))                      # close: pushed out
    w = lw.LiveWalker([dict(leg)])
    first = w(dline(100, boss=(0, -1, 1200, 0)))
    w(dline(102, boss=(0, -1, 1200, 0)))                                             # did not move: once
    assert w(dline(104, boss=(0, -1, 1200, 0))).split()[1].split("+")[0] != first.split()[1]   # twice: the other way round
    assert w(dline(106, boss=None)) == "A - 4" and w.i == 1                          # the boss is gone: the leg ends


def test_orbit_lock_makes_every_kth_step_an_r2_shot():
    # m7-pcplay70: "lock": 3 stands and fires with R2 on every third step (the strafes keep the old facing); 0 or absent never does
    w = lw.LiveWalker([{"act": "ORBIT", "boss": [19], "fire": "SQUARE", "lock": 3}])
    got = [w(dline(100 + 2 * k, x=60 * k, boss=(0, -1, 1200, 0))) for k in range(6)]
    assert [g for g in got if "R2" in g] == ["A R2+SQUARE 4", "A R2+SQUARE 4"] and "R2" not in got[0] + got[1] + got[3]
    w0 = lw.LiveWalker([{"act": "ORBIT", "boss": [19], "fire": "SQUARE", "lock": 0}])
    assert not any("R2" in w0(dline(100 + 2 * k, x=60 * k, boss=(0, -1, 1200, 0))) for k in range(6))



def test_a_kill_leg_walks_to_the_last_hunt_kill_plus_its_offset():
    # m7-segroute100: the "kill" leg's point is the last HUNT target's last seen point plus its offset (its zenny drops)
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [87], "fire": 2000, "aim": 0, "seq": ["R2+SQUARE 6"]},
                       {"kill": [100, -50], "r": 40, "x": 9999, "z": 9999}])
    assert w(state(recs=rec(3, 87, 40, -1434, -800))) == "A R2+SQUARE 6"
    assert w(state(pas=7050, recs=rec(3, 87, 0, -1434, -800))) == "A - 4"         # life 0: killed (find() needs life > 0)
    assert w.i == 1 and w.kills == [(7050, ("f", 3, 87), 0)] and w.kill_at == (-1434, -800)
    assert (w.route[1]["x"], w.route[1]["z"]) == (-1334, -850)
    assert w(state()) == "A UP+RIGHT 6"                                             # a walking press toward (-1334, -850)
    w2 = lw.LiveWalker([{"kill": [0, 0], "r": 40, "x": 5, "z": 6}])                 # no kill yet: the leg keeps its own point
    assert (w2.route[0]["x"], w2.route[0]["z"]) == (5, 6) and w2.kill_at is None


def test_a_legs_yawoff_turns_the_yaw_it_steers_from():
    # m7-segroute100: the Main Gate's area 8 moved the player as if he faced yaw + 0x800; "yawoff" steers from that yaw
    assert lw.LiveWalker([{"x": 0, "z": -1000, "r": 40}])(state(yaw=0)) == "A UP 6"             # yaw 0 faces -z
    assert lw.LiveWalker([{"x": 0, "z": -1000, "r": 40, "yawoff": 0x800}])(state(yaw=0)) == "A DOWN 6"


def test_dodge_heal_waits_for_a_canteen():
    # m7-segroute100: with an empty canteen (canteen=0 on the state line) the heal is not played: the START menu would stay open
    w = lw.LiveWalker([{"act": "DODGE", "boss": [19], "heal": {"below": 40, "seq": ["START 6", "- 2", "DOWN 4", "CROSS 4"]}}])
    assert w(dict(dline(102, hp=36), canteen=0)) == "A R2+TRIANGLE 4"
    assert w(dict(dline(104, hp=36), canteen=3)) == "A START 6"


def test_log_facts_fills_the_route_facts_of_the_live_line_from_the_probe_log(tmp_path):
    # m7-segroute100: the live FIFO line has no `canteen`; the probe log's line of the same pass has it (written first)
    log = tmp_path / "probe.log"
    log.write_text(line(pas=100, hp=16) + " canteen=3 canteen_max=3\n" + line(pas=102, hp=16) + " canteen=0 canteen_max=3 hp_max=112\n")
    s = lw.log_facts(log, state(pas=102, hp=16))
    assert (s["canteen"], s["canteen_max"], s["hp_max"]) == (0, 3, 112)
    assert "canteen" not in lw.log_facts(log, state(pas=104, hp=16))         # no line of that pass yet: unchanged
    assert lw.log_facts(tmp_path / "none.log", state(pas=102))["pass"] == 102  # no log: unchanged


def test_a_kill_leg_after_a_hunt_dodge_or_steer_back_uses_the_targets_real_last_point():
    # m7-segroute96mergefix: the HUNT records its target's point before the dodge and steer-back returns; a target first acquired on a
    # dodge sample, moving on another dodge sample and then leaving the pool, puts the "kill" leg at its last seen point
    leg = {"act": "HUNT", "kinds": [67], "fire": 3000, "aim": 0, "seq": ["TRIANGLE 6"], "dodge": {"shot": [9], "r": 600}}
    w = lw.LiveWalker([leg, {"kill": [0, 0], "r": 40, "x": 9999, "z": 9999}])
    w.last_t[("f", 0, 67)] = (5, 5)                                                 # a stale point left by an earlier hunt
    assert w(sline(100, z=50, shots="s1:9:0:600:-200:0:0:0:1")) == "A - 4"         # no foe yet: the hunt ends at once
    # m7-segroute96mergefix2: the walker's shot history is seeded (the shot's previous point), so the FIRST sample that has the
    # target is already a dodge sample: the target is acquired and its point recorded on the dodge return itself
    def seeded():
        w = lw.LiveWalker([leg, {"kill": [0, 0], "r": 40, "x": 9999, "z": 9999}])
        w.last_t[("f", 0, 67)] = (5, 5)
        w.shotprev = {("s", "s", 1): (600, 0)}                                      # the shot one sample earlier, 602 away
        assert w(sline(100, z=50, recs=rec(0, 67, 640, 2000, 0), shots="s1:9:0:528:-200:0:0:0:1")).startswith(way(0, 1) + " ")
        assert w.target == ("f", 0, 67) and w.last_t[w.target] == (2000, 0)           # acquired on the dodge sample
        return w
    w = seeded()                                                                    # acquired on a dodge sample, then gone
    assert w(sline(102, z=50, shots="s1:9:0:456:-200:0:0:0:1")) == "A - 4"
    assert w.kill_at == (2000, 0) and (w.route[1]["x"], w.route[1]["z"]) == (2000, 0) and w.last_t == {}
    w = seeded()                                                                    # acquired, moved on a second dodge sample, gone
    assert w(sline(102, z=60, recs=rec(0, 67, 640, 1800, 40), shots="s1:9:0:456:-200:0:0:0:1")).startswith(way(0, 1) + " ")  # stepped +z
    assert w.last_t[w.target] == (1800, 40)                                         # moved on the dodge sample: recorded
    assert w(sline(104, z=70, shots="s1:9:0:384:-200:0:0:0:1")) == "A - 4"          # gone from the pool: killed
    assert w.kill_at == (1800, 40) and (w.route[1]["x"], w.route[1]["z"]) == (1800, 40) and w.last_t == {}
    # the steer-back return: off the spot, the target's point is still recorded
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [61], "fire": 1500, "aim": 0, "seq": ["TRIANGLE 6"], "spot": {"x": 0, "z": 0, "r": 60}},
                       {"kill": [10, 0], "r": 40, "x": 9999, "z": 9999}])
    assert w(sline(100, x=0, z=300, recs=rec(2, 61, 512, 0, -1000))) == way(0, -1) + " 4"
    assert w(sline(102, x=0, z=200, recs=rec(2, 61, 512, 70, -900))) == way(0, -1) + " 4"
    assert w(sline(104, x=0, z=100)) == "A - 4"
    assert w.kill_at == (70, -900) and (w.route[1]["x"], w.route[1]["z"]) == (80, -900)


def test_kite_dodge_keeps_the_jump_rule_position_current():
    # m7-segroute113: a KITE leg's dodge steps skip the leg's own step; the leg's "moved more than 1,500 units in one step" arrival
    # rule must compare with the last dodge step's point, not the one before the dodge (st05's boss: the leg ended mid-fight)
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 800, "far": 3000, "turn": 150, "hold": "TRIANGLE",
           "dodge": {"shot": [1], "r": 2000, "side": 1}}
    w = lw.LiveWalker([leg])
    foe = lambda s: jev_run.parse_state_line(s.replace("foe=-1", "foe=4096 fx=0 fz=2000"))
    st = lambda pas, x, shots="-": foe(line(pas=pas, x=x, z=0) + f" shots={shots}")
    assert not w(st(100, 0)).startswith("Q")
    assert not w(st(102, 0, "s0:1:0:0:-80:-500:1:0:1")).startswith("Q")      # first sight of the shot: the KITE step
    for pas, x, sz in ((104, 0, -430), (106, 900, -300), (108, 1800, -200)):
        assert w.fpos is not None
        r = w(st(pas, x, f"s0:1:0:0:-80:{sz}:1:0:1"))
        assert r.startswith("A ") and w.fpos == (x, 0)                     # a dodge step keeps the leg's position current
    r = w(st(110, 1810))
    assert w.i == 0 and not r.startswith("Q")                              # still the fight leg: no false arrival


@pytest.mark.parametrize("await_", [False, True])
def test_dodge_does_not_swallow_a_fight_arrival(await_):
    # m7-segroute113fix (segroute113 review P1): a threat sample that is also the armed KITE / FIGHT leg's arrival (moved more than
    # 1,500 units in one step) goes to the leg, not to a dodge: the leg advances
    for act in ("KITE", "FIGHT"):
        leg = {"x": 0, "z": 0, "r": 100000, "act": act, "near": 800, "far": 3000, "turn": 150, "hold": "TRIANGLE",
               "dodge": {"shot": [1], "r": 2000, "side": 1}}
        if await_:
            leg["await"] = True
        w = lw.LiveWalker([leg, {"x": 9999, "z": 9999, "r": 40}])
        foe = lambda s: jev_run.parse_state_line(s.replace("foe=-1", "foe=4096 fx=0 fz=2000"))
        st = lambda pas, x, z=0, shots="-": foe(line(pas=pas, x=x, z=z) + f" shots={shots}")
        assert not w(st(100, 0)).startswith("Q")
        assert not w(st(102, 0, 0, "s0:1:0:5000:-80:-900:1:0:1")).startswith("Q")  # the leg's own step (the shot far off: no threat)
        assert w.i == 0 and w.fpos == (0, 0)
        w(st(104, 5000, 0, "s0:1:0:5000:-80:-500:1:0:1"))                   # moved 5,000 units on a threat sample
        assert w.i == 1 and w.arrived[-1] == (0, 104)                       # the leg's arrival, not a dodge


def test_await_kite_unarmed_jump_still_dodges():
    # m7-segroute113fix: before the foe was seen, an "await" KITE leg's jump is no arrival, so the threat sample is still a dodge
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 800, "far": 3000, "turn": 150, "await": True,
           "dodge": {"shot": [1], "r": 2000, "side": 1}}
    w = lw.LiveWalker([leg, {"x": 9999, "z": 9999, "r": 40}])
    st = lambda pas, x, shots="-": jev_run.parse_state_line(line(pas=pas, x=x, z=0) + f" shots={shots}")
    w(st(100, 0)); w(st(102, 0, "s0:1:0:5000:-80:-900:1:0:1"))
    assert not w.foe_seen and w.k > 0
    r = w(st(104, 5000, "s0:1:0:5000:-80:-500:1:0:1"))
    assert w.i == 0 and r.startswith("A ") and w.fpos == (5000, 0)        # a dodge; the leg's position kept current


def test_parse_pieces():
    # m7-segroute114: --jev-recs' pieces= (src/pc/game/jev_link.c append_pieces): index, x, z, live d of each piece the save would clear
    s = jev_run.parse_state_line(line() + " shots=- pieces=p79:-1024:5632:75,p82:-2560:6144:0")
    assert s["pieces"] == [{"rec": 79, "x": -1024, "z": 5632, "d": 75}, {"rec": 82, "x": -2560, "z": 6144, "d": 0}]
    assert jev_run.parse_state_line(line() + " pieces=-")["pieces"] == [] and "pieces" not in state()
    assert "p79" not in s                                       # the item is not read as a key of its own


def test_keep_clear_and_discs():
    # m7-segroute114: the ray from the source through the player, and on past it, against the discs
    assert lw.keep_clear((0, 0), (0, 100), [[0, 1000, 300]]) == -300          # dead ahead, past the player: crossed
    assert lw.keep_clear((0, 0), (0, 100), [[500, 1000, 300]]) == 200         # 500 to the side, radius 300
    assert lw.keep_clear((0, 0), (0, 100), [[0, -1000, 300]]) == 700          # behind the source: measured from it
    s = jev_run.parse_state_line(line() + " pieces=p79:-1024:5632:75,p82:-2560:6144:0")
    assert lw.keep_discs(s, {"pts": [[1, 2, 3]], "pieces": {"off": 384, "r": 800}}) == [[1, 2, 3], [-640, 6016, 800]]   # 82 worn: none


def test_keep_steps_the_line_of_fire_off_a_piece_and_picks_the_dodge_side():
    # m7-segroute114: a KITE leg whose foe (0, 0) has the player at (0, -1000) and a piece beyond at (0, -3000): the ray from the foe
    # through the player crosses it, so the player steps across (no shot yet: the source is the foe point)
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 500, "keep": {"pts": [[0, -3000, 500]], "hold": 4}}
    foe = " foe=100 fx=0 fy=0 fz=0 fm=0"
    w = lw.LiveWalker([leg])
    w(jev_run.parse_state_line(line(pas=100, z=-1000) + foe))                 # arrives: the act phase
    r = w(jev_run.parse_state_line(line(pas=102, z=-1000) + foe))
    assert r.startswith(way(1, 0) + " ") and r.endswith(" 4")
    # the piece well off the ray: the leg's own step (locked on, firing)
    w = lw.LiveWalker([dict(leg, keep={"pts": [[3000, -3000, 500]]})])
    w(jev_run.parse_state_line(line(pas=100, z=-1000) + foe))
    assert w(jev_run.parse_state_line(line(pas=102, z=-1000) + foe)) == "A R2 4"
    # a dodge (shot kind 9 seen first at (0, -500), coming along +z at the player at (0, 0)): without keep it steps to -x (side 0:
    # the player's side of the line), with a piece north-west the step goes to +x, which aims the next shots north-east
    walk = {"x": 0, "z": -3000, "r": 50, "dodge": {"shot": [9], "r": 500}}
    w = lw.LiveWalker([walk])
    w(sline(100, shots="s0:9:0:0:-200:-500:0:0:1"))
    assert w(sline(102, shots="s0:9:0:0:-200:-430:0:0:1")).startswith(way(-1, 0) + " ")
    w = lw.LiveWalker([dict(walk, keep={"pts": [[-1000, 2000, 300]], "shot": [9]})])
    w(sline(100, shots="s0:9:0:0:-200:-500:0:0:1"))
    assert w(sline(102, shots="s0:9:0:0:-200:-430:0:0:1")).startswith(way(1, 0) + " ")


def test_keep_runs_after_the_kite_legs_end_message_and_step_budget():
    # m7-segroute114fix (segroute114 review P1): the keep step is the leg's own step, after its end, menu and step-budget checks
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 500, "keep": {"pts": [[0, -3000, 500]], "hold": 4}}
    foe = " foe=100 fx=0 fy=0 fz=0 fm=0"
    shot = " shots=s0:1:0:0:-1:0:0:0:1"                        # a boss shot first seen at (0, 0): keep_src, kept from now on
    nxt = {"x": 9000, "z": 9000, "r": 50}

    def st(pas, tail, z=-1000, msg=0):
        return jev_run.parse_state_line(line(pas=pas, z=z).replace("msg=0", f"msg={msg}") + tail)
    # the first sample with the foe gone (after a sighting), the ray still crossing the piece: the leg ends, no keep step
    for gone in (" foe=-1", " foe=0 fx=0 fy=0 fz=0 fm=0"):
        w = lw.LiveWalker([dict(leg), dict(nxt)])
        w(st(100, foe + shot))
        assert w(st(102, foe + shot)).startswith(way(1, 0) + " ")          # keeping: steps across the line
        w(st(104, gone + " shots=-"))
        assert w.i == 1 and w.phase == "walk"
    # a message pending: decide's tap, not a keep step
    w = lw.LiveWalker([dict(leg)])
    w(st(100, foe + shot))
    r = w(st(102, foe + shot, msg=1))
    assert r in ("A CROSS 4", "A - 4")
    # a keep at a wall (the player never moves): keep steps are inserted, none counts against leg['n'] (m7-segroute114fix4);
    # after "max" keep steps in a row the leg takes its own step, so its n own steps still end it
    def run(w):
        got = []
        for p in range(100, 200, 2):
            got.append(w(st(p, foe + shot)))
            if w.i == 1:
                return got
        raise AssertionError(got)
    kp2 = dict(leg["keep"], max=2)
    for lg, own in ((dict(leg, n=3, keep=kp2), "A R2+SQUARE 4"),
                    ({"x": 0, "z": 0, "r": 100000, "act": "FIGHT", "n": 3, "keep": kp2}, "A R2+SQUARE+LEFT 6")):
        got = run(lw.LiveWalker([lg, dict(nxt)]))
        k = way(1, 0) + " "
        assert [g[:len(k)] == k for g in got[:-1]] == [True, True, False] * 3       # K K own, three times; then the end
        assert got[2] == own


def test_keep_in_a_wait_leg_and_the_keep_before_acts():
    # m7-segroute114fix2 (segroute114fix review P2): a WAIT leg with "keep" steps across the line of fire after its end check (each
    # keep step one of its n steps); a SEQ leg takes the keep step before its next press (after its end check, m7-segroute114fix3)
    kp = {"pts": [[0, -3000, 500]], "hold": 4}
    foe = " foe=100 fx=0 fy=0 fz=0 fm=0"
    nxt = {"x": 9000, "z": 9000, "r": 50}

    def st(pas, tail=foe, z=-1000):
        return jev_run.parse_state_line(line(pas=pas, z=z) + tail)
    # m7-segroute114fix4: keep steps are inserted (k stays); two in a row ("max": 2), then the leg's own idle step; n 3 ends it
    w = lw.LiveWalker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 3, "keep": dict(kp, max=2)}, dict(nxt)])
    got = [w(st(100 + 2 * j)) for j in range(7)]
    assert [g.startswith(way(1, 0) + " ") for g in got[:6]] == [True, True, False] * 2 and got[2] == "A - 4"
    assert w.i == 1                                                      # the 7th sample: k 3 = n, the leg ends
    # the piece off the ray: the WAIT leg's own idle press
    w = lw.LiveWalker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 4, "keep": {"pts": [[3000, -3000, 500]]}}])
    assert w(st(100)) == "A - 4"
    # a SEQ leg: the keep step first, the press still played once the ray is clear
    w = lw.LiveWalker([{"x": 0, "z": 0, "r": 100000, "act": "SEQ", "seq": ["CROSS 4"], "keep": kp}, dict(nxt)])
    assert w(st(100)).startswith(way(1, 0) + " ") and w.si == 0
    w2 = lw.LiveWalker([{"x": 0, "z": 0, "r": 100000, "act": "SEQ", "seq": ["CROSS 4"], "keep": {"pts": [[3000, -3000, 500]]}}])
    assert w2(st(100)) == "A CROSS 4"


def test_keep_never_blocks_a_dodge_legs_end():
    # m7-segroute114fix3 (segroute114fix2 review P1, its probe): a DODGE leg with n=1 fires at a live boss; then the boss is gone
    # and a cached boss shot's ray (first seen at (0, 0)) through the player crosses a keep disc: the leg ends, no keep step
    kp = {"pts": [[0, -3000, 500]], "hold": 4}
    nxt = {"x": 9000, "z": 9000, "r": 50}
    leg = {"act": "DODGE", "boss": [19], "n": 1, "keep": kp}
    shot = "s0:1:0:0:-1:0:0:0:1"
    w = lw.LiveWalker([dict(leg), dict(nxt)])
    assert w(dline(100, z=-1000, yaw=0)) == "A R2+TRIANGLE 4" and w.k == 1
    w(dline(102, z=-1000, yaw=0, boss=None, shots=shot))
    assert w.i == 1                                                      # the boss gone: the leg ended
    # the boss alive: a keep step is inserted (k stays, m7-segroute114fix4); after "max" 1 the leg's own fire press; n still ends it
    w = lw.LiveWalker([dict(leg, n=2, keep=dict(kp, max=1)), dict(nxt)])
    w(dline(100, z=-1000, yaw=0))
    assert w(dline(102, z=-1000, yaw=0, shots=shot)).startswith(way(1, 0) + " ") and w.k == 1
    assert w(dline(104, z=-1000, yaw=0, shots=shot)) == "A R2+TRIANGLE 4" and w.k == 2
    assert w(dline(106, z=-1000, yaw=0, shots=shot)) == "Q the dodge leg's boss is alive"
    # an area change (moved more than 1,500 units) still ends it, the ray crossing the disc or not
    w = lw.LiveWalker([dict(leg, n=9), dict(nxt)])
    w(dline(100, z=-1000, yaw=0, shots=shot))
    w(dline(102, x=4000, z=-1000, yaw=0, shots=shot))
    assert w.i == 1
    # a shot coming at the player is dodged first (the threat), the keep step only with no threat
    w = lw.LiveWalker([dict(leg, n=9, shot=[9], r=600)])
    w(dline(100, z=-1000, yaw=0, shots=shot + ",s1:9:0:600:-1:-1000:0:0:1"))
    r = w(dline(102, z=-1000, yaw=0, shots=shot + ",s1:9:0:500:-1:-1000:0:0:1"))
    assert r.startswith((way(0, 1) + " ", way(0, -1) + " "))             # across the shot's line (it comes along -x)


def _keep_case(pas=100, tail=" foe=100 fx=0 fy=0 fz=0 fm=0", recs="-", yaw=0):
    return jev_run.parse_state_line(line(pas=pas, z=-1000, yaw=yaw, recs=recs) + tail)


KP = {"pts": [[0, -3000, 500]], "hold": 4}       # the ray from the foe point (0, 0) through the player (0, -1000) crosses it
NXT = {"x": 9000, "z": 9000, "r": 50}


def _shoot_at():
    # a point whose yaw from the player (0, -1000) is 0, the player's own: SHOOT's aim is done at once
    return next([dx, -1000 + dz] for dx, dz in ((0, 1000), (0, -1000), (1000, 0), (-1000, 0)) if lw.doorroute.yaw_to(dx, dz) == 0)


@pytest.mark.parametrize("act, leg, ends, goes_on", [
    # act, the leg, a leg whose end check holds on its first sample (the result: "next" or the Q text), one that goes on (keep step)
    ("THROUGH", {"act": "THROUGH", "to": [0, 5000], "n": 9}, ({"arrive": [0, -1000]}, "next"), {"arrive": [0, 9000]}),
    ("EXPLORE", {"act": "EXPLORE", "seed": 1}, ({"n": 0}, "next"), {"n": 9}),
    ("SHOOT", {"act": "SHOOT"}, ({"n": 0}, "next"), {"n": 9}),
    ("HUNT", {"act": "HUNT", "kinds": [67]}, ({}, "next"), None),
    ("AIMAT", {"act": "AIMAT", "at": [0, 0], "seq": ["SQUARE 4"]}, ({"n": 0}, "next"), {"n": 9}),
    ("SEQ", {"act": "SEQ"}, ({"seq": []}, "next"), {"seq": ["CROSS 4"]}),
    ("UNTIL", {"act": "UNTIL"}, ({}, "next"), None),
    ("TURN", {"act": "TURN"}, ({"yaw": 0}, "next"), {"yaw": 2048}),
])
def test_keep_runs_after_each_acts_end_checks(act, leg, ends, goes_on):
    # m7-segroute114fix3 (segroute114fix2 review P2): in every act the keep step comes after the act's end checks: a leg whose end
    # holds ends on that sample though the ray crosses a keep disc; one that goes on takes the keep step
    base = dict(leg, x=0, z=-1000, r=100000, keep=KP)
    if act == "SHOOT":
        base["at"] = _shoot_at()
    w = lw.LiveWalker([dict(base, **ends[0]), dict(NXT)])
    r = w(_keep_case())
    assert (w.i == 1) if ends[1] == "next" else r == ends[1]
    if goes_on is not None:
        w = lw.LiveWalker([dict(base, **goes_on), dict(NXT)])
        assert w(_keep_case()).startswith(way(1, 0) + " ") and w.i == 0


def test_keep_in_hunt_until_orbit_and_circle_legs():
    # m7-segroute114fix3: HUNT and UNTIL with a live record take the keep step (after their checks); their budgets still end them
    foe = rec(0, 67, 640, 5000, 5000)
    # (m7-segroute114fix4: a keep step counts against no budget; "max" 1: one keep step, then the leg's own step)
    kp1 = dict(KP, max=1)
    w = lw.LiveWalker([{"act": "HUNT", "kinds": [67], "n": 1, "keep": kp1, "soft": True}, dict(NXT)])
    assert w(_keep_case(recs=foe)).startswith(way(1, 0) + " ") and w.i == 0 and w.k == 0
    assert not w(_keep_case(pas=102, recs=foe)).startswith(way(1, 0) + " ") and w.k == 1
    w(_keep_case(pas=104, recs=foe))
    assert w.i == 1                                                      # k 2 > n: the soft hunt ends
    w = lw.LiveWalker([{"act": "UNTIL", "n": 1, "keep": kp1}])
    assert w(_keep_case(recs=foe)).startswith(way(1, 0) + " ")
    assert w(_keep_case(pas=102, recs=foe)) == "A - 6"
    assert w(_keep_case(pas=104, recs=foe)) == "Q the pools did not empty"
    # ORBIT: the keep step while its boss lives; the boss gone ends the leg
    boss = rec(0, 19, 640, 0, 0, pool="b")
    w = lw.LiveWalker([{"act": "ORBIT", "boss": [19], "keep": KP}, dict(NXT)])
    assert w(_keep_case(recs=boss)).startswith(way(1, 0) + " ")
    w(_keep_case(pas=102))
    assert w.i == 1
    # CIRCLE (no "arrive"): the three CIRCLE presses are never keep steps; the wait's steps take them in between (two in a row,
    # then one own wait step, m7-segroute114fix4), and its 11 own steps (k 34..44) still end it at k 45
    w = lw.LiveWalker([{"act": "CIRCLE", "x": 0, "z": -1000, "r": 100000, "yaw": 0, "keep": dict(KP, max=2)}, dict(NXT)])
    got = [w(_keep_case(pas=100 + 2 * j)) for j in range(37)]
    assert got[:3] == ["A CIRCLE 4"] * 3
    assert [g.startswith(way(1, 0) + " ") for g in got[3:36]] == [True, True, False] * 11 and w.i == 1


def test_hunt_dodge_side_follows_keep():
    # m7-segroute114fix3 (segroute114fix2 review P3): a HUNT leg's own dodge picks its side with the leg's "keep", as a walking
    # leg's (test_keep_steps_the_line_of_fire_off_a_piece_and_picks_the_dodge_side): kind 9 seen at (0, -500), coming along +z
    foe = rec(0, 67, 640, 5000, 5000)
    leg = {"act": "HUNT", "kinds": [67], "fire": 100000, "aim": 0, "seq": ["TRIANGLE 6"], "dodge": {"shot": [9], "r": 500}}
    w = lw.LiveWalker([leg])
    w(sline(100, recs=foe, shots="s0:9:0:0:-200:-500:0:0:1"))
    assert w(sline(102, recs=foe, shots="s0:9:0:0:-200:-430:0:0:1")).startswith(way(-1, 0) + " ")
    w = lw.LiveWalker([dict(leg, keep={"pts": [[-1000, 2000, 300]], "shot": [9]})])
    w(sline(100, recs=foe, shots="s0:9:0:0:-200:-500:0:0:1"))
    assert w(sline(102, recs=foe, shots="s0:9:0:0:-200:-430:0:0:1")).startswith(way(1, 0) + " ")
