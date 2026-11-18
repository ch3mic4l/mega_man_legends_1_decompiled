"""The keep invariant (m7-segroute114fix4): a leg's "keep" step (tools/pc/livewalk.py) never changes an act's exits or its press
schedule. Made-up state lines only (no disc, no build).

Each case drives one act (and one phase of it) with a sample stream indexed by the act's own steps: the sample for own step j is
offered until the walker returns an own press for it, so a keep step is a detour that comes back to the same situation. Each case runs
twice, with a keep disc the line of fire crosses on every sample (a boss shot first seen at (0, 0), the player on the -z axis, the
disc at (0, -3000)) and with the disc off the ray. Asserted:
- the act ends on the same own step, with the same result (the next leg, a Q, a retry), and on that sample's first offer: no keep
  step comes before an end (an end is checked first);
- the act's own presses (fire, release, turn, menu taps, walking, idle) are the same, in the same order: keep presses only interleave.
The acts are read from the code (the act dispatchers' `act == "X"` tests) and every `self.keep_step` call site from the two files'
syntax trees: an act or a call site no case covers fails test_every_act_and_keep_site_is_covered."""
import ast
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "tools" / "pc"
sys.path.insert(0, str(PC))
import jev_run  # noqa: E402
import livewalk as lw  # noqa: E402

doorroute = lw.doorroute

SRC = "s0:1:0:0:-1:0:0:0:1"                                    # a boss shot first seen at (0, 0): the keep source
CROSS = {"pts": [[0, -3000, 500]], "hold": 4, "max": 2}       # on the -z axis: every ray from (0, 0) through a -z point crosses it
CLEAR = {"pts": [[3000, -3000, 500]], "hold": 4, "max": 2}    # off every such ray
NXT = {"x": 9000, "z": 9000, "r": 50}
LIMIT = 3000
HITS = set()                                                   # (file name, line) of each keep_step call that returned a press


def sample(pas, x=0, z=-1000, yaw=0, recs="-", shots=SRC, foe=None, msg=0, ask=0):
    t = (f"S pass={pas} cd=15 stage=29 win=48 x={x} y=-1 z={z} yaw={yaw} hp=96 gmode=3 mode=0 msg={msg} ask={ask} sel=0 txt=0 "
         f"stun=0 lock=0 fire=0 rand_calls=1 area=0 foe=-1 lk=- recs={recs} shots={shots}")
    if foe is not None:
        t = t.replace("foe=-1", f"foe={foe[0]} fx={foe[1]} fy=0 fz={foe[2]} fm=0")
    return jev_run.parse_state_line(t)


class Probe(lw.LiveWalker):
    """LiveWalker that records which keep_step call site returned a press on the last call."""

    def keep_step(self, s, leg):
        r = super().keep_step(s, leg)
        if r is not None:
            f = sys._getframe(1)
            HITS.add((Path(f.f_code.co_filename).name, f.f_lineno))
            self.keep_probe = True
        return r


def rec(i, kind, x, z, pool="f", life=640):
    return f"{pool}{i}:{kind}:{life}:{x}:-1:{z}:1:0:1"


FOE = rec(0, 67, 5000, -5000)
BOSS = rec(0, 19, 0, 2300, pool="b", life=10240)
AT = [0, 0]


def _aimed_at():
    # a point whose yaw from the player (0, -1000) is 0, the player's own: SHOOT's aim is done at once
    return next([dx, -1000 + dz] for dx, dz in ((0, 1000), (0, -1000), (1000, 0), (-1000, 0)) if doorroute.yaw_to(dx, dz) == 0)


def at(n, before, after):
    """A stream: `before` (sample fields) for own steps j < n, `after` from n on."""
    return lambda j: before if j < n else after


CONST = lambda j: {}                                           # noqa: E731
LEG = {"x": 0, "z": -1000, "r": 100000}

# (case, act, phase, end conditions, the leg, the stream, keep steps expected)
CASES = [
    ("circle-wait", "CIRCLE", "presses, wait", "k 45", {"act": "CIRCLE", "yaw": 0}, CONST, True),
    ("circle-turn", "CIRCLE", "turn, presses, wait", "k 45 (the turn takes no keep)", {"act": "CIRCLE", "yaw": 2048}, CONST, True),
    ("circle-arrive", "CIRCLE", "wait (arrive)", "arrival", {"act": "CIRCLE", "yaw": 0, "arrive": [0, -1500]},
     at(20, {}, {"z": -1450}), True),
    ("circle-arrive-turn", "CIRCLE", "turn at the arrival point", "arrival after the presses",
     {"act": "CIRCLE", "yaw": 2048, "arrive": [0, -1100]}, CONST, False),
    ("circle-retry", "CIRCLE", "wait (arrive), retry", "k 120 three times: Q", {"act": "CIRCLE", "yaw": 0, "arrive": [0, -9000]},
     CONST, True),
    ("through-arrive", "THROUGH", "steer", "arrival", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -1500], "n": 50},
     at(10, {}, {"z": -1450}), True),
    ("through-budget", "THROUGH", "steer", "n: Q", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -9000], "n": 10}, CONST, True),
    ("explore", "EXPLORE", "walk, bump", "n", {"act": "EXPLORE", "seed": 3, "n": 40}, CONST, True),
    ("shoot-shots", "SHOOT", "shots", "2n shots", {"act": "SHOOT", "at": _aimed_at(), "n": 2}, CONST, True),
    ("shoot-aim", "SHOOT", "aim turn, shots", "2n shots", {"act": "SHOOT", "at": [1000, -1000], "n": 1}, CONST, True),
    ("fight-budget", "FIGHT", "seq", "n", {"act": "FIGHT", "n": 6}, CONST, True),
    ("fight-jump", "FIGHT", "seq", "moved > 1,500", {"act": "FIGHT", "n": 60}, at(4, {}, {"z": -2700}), True),
    ("fight-jump-first", "FIGHT", "seq", "moved > 1,500 on own step 1", {"act": "FIGHT", "n": 60}, at(1, {}, {"z": -2700}), True),
    ("kite-gone", "KITE", "fire", "foe gone", {"act": "KITE", "near": 500, "n": 60},
     at(5, {"foe": (100, 0, 0)}, {"foe": None}), True),
    ("kite-zero", "KITE", "fire", "foe life 0", {"act": "KITE", "near": 500, "n": 60},
     at(5, {"foe": (100, 0, 0)}, {"foe": (0, 0, 0)}), True),
    ("kite-budget", "KITE", "fire", "n", {"act": "KITE", "near": 500, "n": 6}, lambda j: {"foe": (100, 0, 0)}, True),
    ("kite-jump", "KITE", "fire", "moved > 1,500", {"act": "KITE", "near": 500, "n": 60},
     at(1, {"foe": (100, 0, 0)}, {"foe": (100, 0, 0), "z": -2700}), True),
    ("wait", "WAIT", "idle", "n", {"act": "WAIT", "n": 6}, CONST, True),
    ("wait-menu", "WAIT", "idle, message", "n (message taps between)", {"act": "WAIT", "n": 8},
     lambda j: {"msg": 1, "ask": 1} if j in (2, 3, 4) else {}, True),
    ("hunt-gone", "HUNT", "walk", "target gone", {"act": "HUNT", "kinds": [67]}, at(5, {"recs": FOE}, {}), True),
    ("hunt-fire", "HUNT", "aim, fire", "target gone",
     {"act": "HUNT", "kinds": [67], "fire": 100000, "seq": ["SQUARE 4", "- 4"]}, at(9, {"recs": FOE}, {}), True),
    ("hunt-none", "HUNT", "pick", "no target", {"act": "HUNT", "kinds": [67]}, CONST, False),
    ("hunt-budget", "HUNT", "walk", "n: Q", {"act": "HUNT", "kinds": [67], "n": 5}, lambda j: {"recs": FOE}, True),
    ("aimat-until", "AIMAT", "aim, seq", "until record gone",
     {"act": "AIMAT", "at": AT, "seq": ["SQUARE 4", "- 4"], "until": {"kinds": [67], "near": [5000, -5000]}},
     at(6, {"recs": FOE}, {}), True),
    ("aimat-budget", "AIMAT", "aim, seq", "n", {"act": "AIMAT", "at": AT, "seq": ["SQUARE 4"], "n": 5}, CONST, True),
    ("aimat-once", "AIMAT", "aim, seq", "sequence played once", {"act": "AIMAT", "at": AT, "seq": ["SQUARE 4", "CROSS 4"],
                                                                  "once": True}, CONST, True),
    ("seq", "SEQ", "presses", "sequence end", {"act": "SEQ", "seq": ["CROSS 4", "SQUARE 4", "- 4"]}, CONST, True),
    ("until-empty", "UNTIL", "idle", "pools empty", {"act": "UNTIL", "n": 50}, at(5, {"recs": FOE}, {}), True),
    ("until-budget", "UNTIL", "idle", "n: Q", {"act": "UNTIL", "n": 4}, lambda j: {"recs": FOE}, True),
    ("dodge-gone", "DODGE", "fire", "boss gone", {"act": "DODGE", "boss": [19], "n": 60}, at(5, {"recs": BOSS}, {}), True),
    ("dodge-gone-first", "DODGE", "fire", "boss gone on own step 1", {"act": "DODGE", "boss": [19], "n": 60},
     at(1, {"recs": BOSS}, {}), True),
    ("dodge-budget", "DODGE", "fire", "n: Q", {"act": "DODGE", "boss": [19], "n": 5}, lambda j: {"recs": BOSS}, True),
    ("dodge-area", "DODGE", "fire", "moved > 1,500", {"act": "DODGE", "boss": [19], "n": 60},
     at(4, {"recs": BOSS}, {"recs": BOSS, "z": -2700}), True),
    ("orbit-gone", "ORBIT", "orbit", "boss gone", {"act": "ORBIT", "boss": [19]}, at(5, {"recs": BOSS}, {}), True),
    ("orbit-gone-first", "ORBIT", "orbit", "boss gone on own step 1", {"act": "ORBIT", "boss": [19]}, at(1, {"recs": BOSS}, {}), True),
    ("orbit-budget", "ORBIT", "orbit", "n: Q", {"act": "ORBIT", "boss": [19], "n": 5}, lambda j: {"recs": BOSS}, True),
    ("turn-reach", "TURN", "turn", "facing reached", {"act": "TURN", "yaw": 400, "tol": 40}, lambda j: {"yaw": 50 * j}, True),
    ("turn-budget", "TURN", "turn", "n: Q", {"act": "TURN", "yaw": 2048, "n": 5}, CONST, True),
]


def run(case, keep):
    _name, _act, _phase, _ends, leg, stream, _want = case
    w = Probe([dict(LEG, **leg, keep=dict(CROSS if keep else CLEAR)), dict(NXT)])
    own, keeps, j, pas = [], [], 0, 100
    for _ in range(LIMIT):
        w.keep_probe = False
        r = w(sample(pas, **stream(j)))
        pas += 2
        if w.keep_probe:
            keeps.append(j)
            continue
        own.append(r)
        j += 1
        if w.i != 0 or r.startswith("Q"):
            return own, keeps, (r if r.startswith("Q") else f"leg {w.i}", j - 1)
    raise AssertionError(f"{case[0]}: no end in {LIMIT} samples")


@pytest.mark.parametrize("case", CASES, ids=[c[0] for c in CASES])
def test_keep_never_changes_an_acts_end_or_presses(case):
    own0, keeps0, end0 = run(case, False)
    own1, keeps1, end1 = run(case, True)
    assert keeps0 == []                                              # the disc off the ray: no keep step
    assert end1 == end0                                              # the same end, on the same own step
    assert end1[1] not in keeps1                                     # ... on that sample's first offer (no keep step before it)
    assert own1 == own0                                              # the own presses, in order: keep presses only interleave
    assert bool(keeps1) == case[6]


def keep_sites():
    """Every `self.keep_step(...)` call in doorroute.py and livewalk.py: (file name, line)."""
    out = set()
    for f in ("doorroute.py", "livewalk.py"):
        for n in ast.walk(ast.parse((PC / f).read_text())):
            if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr == "keep_step":
                out.add((f, n.lineno))
    return out


def code_acts():
    """The act names the act dispatchers (doorroute Walker.act, livewalk LiveWalker.act) compare against."""
    out = set()
    for f, cls in (("doorroute.py", "Walker"), ("livewalk.py", "LiveWalker")):
        tree = ast.parse((PC / f).read_text())
        c = next(n for n in tree.body if isinstance(n, ast.ClassDef) and n.name == cls)
        fn = next(n for n in c.body if isinstance(n, ast.FunctionDef) and n.name == "act")
        for n in ast.walk(fn):
            if (isinstance(n, ast.Compare) and isinstance(n.left, ast.Name) and n.left.id in ("act", "a")
                    and isinstance(n.comparators[0], ast.Constant)):
                out.add(n.comparators[0].value)
    return out


def test_every_act_and_keep_site_is_covered():
    HITS.clear()
    for case in CASES:
        run(case, True)
    acts = code_acts()
    assert len(acts) >= 14
    assert acts == {c[1] for c in CASES}                              # each act of the code has a case
    assert acts == set(lw.KEEP_AT)                                    # and a KEEP_AT row
    sites = keep_sites()
    assert sites and sites <= HITS, sorted(sites - HITS)              # each keep_step call site returned a keep press in a case


# ---- the segroute114fix3 review's probes ------------------------------------------------------------------------------------------

def test_review_probe_shoot_keeps_its_only_shot():
    # finding 1: SHOOT n=1, the player already aimed; the ray crosses a keep disc on the first sample, then is clear. The keep step
    # must leave the shot index: the fire press, the release, then the next leg (BASE: keep, release, next: the shot was lost)
    w = lw.LiveWalker([dict(LEG, act="SHOOT", at=_aimed_at(), n=1, keep=dict(CROSS)), dict(NXT)])
    got = [w(sample(100))]
    w.route[0]["keep"] = dict(CLEAR)
    got += [w(sample(102)), w(sample(104)), w(sample(106))]
    assert got[0].startswith("A ") and got[0] not in ("A R2+SQUARE 4", "A R2 4")    # the keep step
    assert got[1:3] == ["A R2+SQUARE 4", "A R2 4"]
    assert w.i == 1


def test_review_probe_circle_turn_at_the_arrival_point():
    # finding 2: a CIRCLE leg at its arrival point with a facing error, the ray crossing a keep disc: the turn takes no keep step
    # (it does not check the arrival); the turn press goes out, and the wait after the presses sees the arrival and ends the leg
    leg = dict(LEG, act="CIRCLE", yaw=1024, arrive=[0, -1000], keep=dict(CROSS))
    w = lw.LiveWalker([leg, dict(NXT)])
    assert w(sample(100)) == "A R1 4"
    w = lw.LiveWalker([leg, dict(NXT)])
    got = []
    for p in range(100, 300, 2):
        got.append(w(sample(p)))
        if w.i == 1:
            break
    assert got[:30] == ["A R1 4"] * 30 and got[30:33] == ["A CIRCLE 4"] * 3 and w.i == 1 and len(got) == 34
    assert w.arrived == [(0, 166)]
