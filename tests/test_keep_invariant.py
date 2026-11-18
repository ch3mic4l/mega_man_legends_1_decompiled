"""The keep invariant (m7-segroute114fix4; scope cut m7-segroute114fix5): a leg's proactive "keep" step (tools/pc/livewalk.py) runs
only in acts whose presses no schedule picks (livewalk KEEP_AT), and there never changes an act's exits or its presses. Every other
act refuses "keep" when the route is loaded (KEEP_REFUSED). Made-up state lines only (no disc, no build).

Derived from the code (the two files' syntax trees), not listed by hand:
- the acts (the act dispatchers' `act == "X"` tests) and, for each, the code its branch reaches (its own lines and the walker methods
  it calls, without next_leg / keep_step);
- (a) the acts that call keep_step, and (b) the acts with a timed or scheduled press: a press that reads elapsed passes (s["pass"]),
  the step count other than against the step budget (self.k compared with anything but leg n, or computed with), a counter of its own
  (self.X += 1, an attribute modulo), or a queued press sequence (self.queue). Asserted: (a) and (b) are disjoint, (a) is KEEP_AT,
  (b) is KEEP_REFUSED, and each refused act raises at load;
- each allowed act's press branches and exits: its return statements (one press per return, no conditional expression in one) and
  every if / elif / else arm, in its own code and in the module-level helpers it calls (m7-segroute114fix6: steer()'s UP / DOWN /
  LEFT / RIGHT). The cases below must run every one of them in the act's own steps (lines run inside a keep step do not count), and
  every keep_step call site must return a keep press in a case, so a new press branch or exit fails
  test_every_branch_and_keep_site_is_covered even when it shares a keep call; removing a steering case fails it too.

Each case drives one allowed act with a sample stream indexed by the act's own steps: the sample for own step j is offered until the
walker returns an own press for it, so a keep step is a detour that comes back to the same situation. Each case runs twice, with a
keep disc the line of fire crosses on every sample (a boss shot first seen at (0, 0), the player on the -z axis, the disc at
(0, -3000)) and with the disc off the ray. Asserted: the act ends on the same own step with the same result and on that sample's first
offer (no keep step comes before an end), and the own presses are the same, in the same order (keep presses only interleave)."""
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

FILES = (("doorroute.py", "Walker"), ("livewalk.py", "LiveWalker"))
SRC = "s0:1:0:0:-1:0:0:0:1"                                    # a boss shot first seen at (0, 0): the keep source
CROSS = {"pts": [[0, -3000, 500]], "hold": 4, "max": 2}       # on the -z axis: every ray from (0, 0) through a -z point crosses it
CLEAR = {"pts": [[3000, -3000, 500]], "hold": 4, "max": 2}    # off every such ray
NXT = {"x": 9000, "z": 9000, "r": 50}
LIMIT = 3000
HITS = set()                                                   # (file name, line) of each keep_step call that returned a press
LINES = set()                                                  # (file name, line) run in the walker files by an act's own step
IN_KEEP = 0                                                    # > 0 inside keep_step: its keep press's lines (steer...) are not the act's


def sample(pas, x=0, z=-1000, yaw=0, recs="-", shots=SRC, foe=None, msg=0, ask=0):
    t = (f"S pass={pas} cd=15 stage=29 win=48 x={x} y=-1 z={z} yaw={yaw} hp=96 gmode=3 mode=0 msg={msg} ask={ask} sel=0 txt=0 "
         f"stun=0 lock=0 fire=0 rand_calls=1 area=0 foe=-1 lk=- recs={recs} shots={shots}")
    if foe is not None:
        t = t.replace("foe=-1", f"foe={foe[0]} fx={foe[1]} fy=0 fz={foe[2]} fm=0")
    return jev_run.parse_state_line(t)


class Probe(lw.LiveWalker):
    """LiveWalker that records which keep_step call site returned a press on the last call."""

    def keep_step(self, s, leg):
        global IN_KEEP
        IN_KEEP += 1
        try:
            r = super().keep_step(s, leg)
        finally:
            IN_KEEP -= 1
        if r is not None:
            f = sys._getframe(1)
            HITS.add((Path(f.f_code.co_filename).name, f.f_lineno))
            self.keep_probe = True
        return r


def rec(i, kind, x, z, pool="f", life=640):
    return f"{pool}{i}:{kind}:{life}:{x}:-1:{z}:1:0:1"


FOE = rec(0, 67, 5000, -5000)
BOSS = rec(0, 19, 0, 2300, pool="b", life=10240)


def at(n, before, after):
    """A stream: `before` (sample fields) for own steps j < n, `after` from n on."""
    return lambda j: before if j < n else after


CONST = lambda j: {}                                           # noqa: E731
LEG = {"x": 0, "z": -1000, "r": 100000}

# (case, act, the leg, the stream, keep steps expected); the allowed acts only (KEEP_AT)
CASES = [
    ("through-arrive", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -1500], "n": 50}, at(10, {}, {"z": -1450}), True),
    ("through-arrive-first", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -1500], "n": 50}, lambda j: {"z": -1450},
     False),
    ("through-budget", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -9000], "n": 10}, CONST, True),
    # m7-segroute114fix6: THROUGH's steering presses (steer()'s arms), each with the crossing disc and the clear one (run): the leg's
    # "to" is down -z from the player, so yaw 2048 (facing +z) steers DOWN, 1024 (facing -x) LEFT, 3072 (facing +x) RIGHT
    ("through-steer-down", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -9000], "n": 6}, lambda j: {"yaw": 2048},
     True),
    ("through-steer-left", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -9000], "n": 6}, lambda j: {"yaw": 1024},
     True),
    ("through-steer-right", "THROUGH", {"act": "THROUGH", "to": [0, -5000], "arrive": [0, -9000], "n": 6}, lambda j: {"yaw": 3072},
     True),
    ("through-at-to", "THROUGH", {"act": "THROUGH", "to": [0, -1010], "arrive": [0, -9000], "n": 6}, CONST, True),
    ("wait", "WAIT", {"act": "WAIT", "n": 6}, CONST, True),
    ("wait-first", "WAIT", {"act": "WAIT", "n": 1}, CONST, False),
    ("wait-menu", "WAIT", {"act": "WAIT", "n": 8}, lambda j: {"msg": 1, "ask": 1} if j in (2, 3, 4) else {}, True),
    ("until-empty", "UNTIL", {"act": "UNTIL", "n": 50}, at(5, {"recs": FOE}, {}), True),
    ("until-empty-first", "UNTIL", {"act": "UNTIL", "n": 50}, CONST, False),
    ("until-budget", "UNTIL", {"act": "UNTIL", "n": 4}, lambda j: {"recs": FOE}, True),
]


def _trace(frame, event, arg):
    name = Path(frame.f_code.co_filename).name
    if name not in ("doorroute.py", "livewalk.py") or IN_KEEP:
        return None

    def line(fr, ev, a):
        if ev == "line":
            LINES.add((name, fr.f_lineno))
        return line
    return line


def run(case, keep):
    _name, _act, leg, stream, _want = case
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
    assert bool(keeps1) == case[4]


# ---- the code's acts, derived ----------------------------------------------------------------------------------------------------

STOP = {"next_leg", "keep_step", "keep_hook", "act_step", "act"}     # not part of an act's own step


def _self_attr(n, name=None):
    return (isinstance(n, ast.Attribute) and isinstance(n.value, ast.Name) and n.value.id == "self"
            and (name is None or n.attr == name))


def _code():
    """(methods: name -> [(file, FunctionDef)], branches: act -> [(file, stmt)], helpers: (file, name) -> [(file, FunctionDef)]) of
    the two walker classes and the two files' module-level functions (m7-segroute114fix6: steer() and the other helpers an act
    calls are part of its branch inventory)."""
    methods, branches, helpers = {}, {}, {}
    for f, cls in FILES:
        tree = ast.parse((PC / f).read_text())
        for n in tree.body:
            if isinstance(n, ast.FunctionDef):
                helpers[(f, n.name)] = [(f, n)]
        c = next(n for n in tree.body if isinstance(n, ast.ClassDef) and n.name == cls)
        for n in c.body:
            if isinstance(n, ast.FunctionDef):
                methods.setdefault(n.name, []).append((f, n))
        fn = next(n for n in c.body if isinstance(n, ast.FunctionDef) and n.name == "act")
        for n in ast.walk(fn):
            if (isinstance(n, ast.If) and isinstance(n.test, ast.Compare) and isinstance(n.test.left, ast.Name)
                    and n.test.left.id in ("act", "a") and isinstance(n.test.comparators[0], ast.Constant)):
                branches[n.test.comparators[0].value] = [(f, s) for s in n.body]
    return methods, branches, helpers


def _helper(f, func):
    """The module-level function a call names: steer(...) in file f, or doorroute.steer(...) from livewalk."""
    if isinstance(func, ast.Name):
        return (f, func.id)
    if isinstance(func, ast.Attribute) and isinstance(func.value, ast.Name) and func.value.id in ("doorroute", "dr"):
        return ("doorroute.py", func.attr)
    return None


def reach(act):
    """Every AST node an act's dispatcher branch runs: its own statements, the walker methods they call (not STOP) and the
    module-level functions they call (steer, facing, ...; m7-segroute114fix6), followed transitively."""
    methods, branches, helpers = _code()
    out, todo, seen = [], list(branches[act]), set()
    while todo:
        f, node = todo.pop()
        for n in ast.walk(node):
            out.append((f, n))
            if not isinstance(n, ast.Call):
                continue
            if _self_attr(n.func) and n.func.attr not in STOP and n.func.attr not in seen:
                seen.add(n.func.attr)
                todo += methods.get(n.func.attr, [])
            h = _helper(f, n.func)
            if h in helpers and h not in seen:
                seen.add(h)
                todo += helpers[h]
    return out


def code_acts():
    return set(_code()[1])


def calls_keep(act):
    return any(isinstance(n, ast.Call) and _self_attr(n.func, "keep_step") for _f, n in reach(act))


def _budget(n):
    """leg.get("n", ...) or leg["n"]: the step budget."""
    if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr == "get" and n.args:
        return isinstance(n.args[0], ast.Constant) and n.args[0].value == "n"
    return isinstance(n, ast.Subscript) and isinstance(n.slice, ast.Constant) and n.slice.value == "n"


def schedule(act):
    """The timed or scheduled presses of an act, as (file, line, what) markers; empty when no schedule picks its presses."""
    out, nodes = [], reach(act)
    # a record of what happened (self.arrived.append((i, s["pass"])), self.kills...) is never a press
    rec = {id(m) for _f, n in nodes if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr == "append"
           and _self_attr(n.func.value) for a in n.args for m in ast.walk(a)}
    for f, n in nodes:
        if id(n) in rec:
            continue
        if isinstance(n, ast.Subscript) and isinstance(n.value, ast.Name) and n.value.id == "s" and \
                isinstance(n.slice, ast.Constant) and n.slice.value == "pass":
            out.append((f, n.lineno, "elapsed passes"))
        elif isinstance(n, ast.Compare):
            sides = [n.left] + n.comparators
            if any(_self_attr(x, "k") for x in sides) and not any(_budget(x) for x in sides):
                out.append((f, n.lineno, "the step count against a schedule"))
        elif isinstance(n, ast.BinOp):
            if _self_attr(n.left, "k") or _self_attr(n.right, "k"):
                out.append((f, n.lineno, "a press computed from the step count"))
            elif isinstance(n.op, ast.Mod) and _self_attr(n.left):
                out.append((f, n.lineno, f"self.{n.left.attr} modulo"))
        elif isinstance(n, ast.AugAssign) and _self_attr(n.target) and n.target.attr != "k":
            out.append((f, n.lineno, f"a counter self.{n.target.attr}"))
        elif isinstance(n, ast.Assign) and any(_self_attr(t, "queue") for t in n.targets):
            out.append((f, n.lineno, "a queued press sequence"))
    return out


def test_keep_acts_have_no_schedule_and_the_others_refuse_keep():
    acts = code_acts()
    assert len(acts) >= 14
    a = {x for x in acts if calls_keep(x)}                           # the acts that take a keep step
    b = {x for x in acts if schedule(x)}                             # the acts with a timed or scheduled press
    assert a and not a & b, {x: schedule(x) for x in a & b}
    assert a == set(lw.KEEP_AT)                                      # the allow-list, from the code
    assert b == acts - a == set(lw.KEEP_REFUSED)                     # every other act is scheduled, and refused
    assert {c[1] for c in CASES} == a                                # each allowed act has invariant cases


@pytest.mark.parametrize("act", sorted(lw.KEEP_REFUSED) + ["FOO"])
def test_a_refused_act_raises_on_keep(act):
    # TURN without "settle" too: a held turn speeds up, so a keep press between its presses moves where it lands
    leg = dict(LEG, act=act, yaw=0, at=[0, 0], seq=["CROSS 4"], boss=[19], kinds=[67], keep=dict(CROSS))
    with pytest.raises(lw.LiveError, match=f"act {act} refuses \"keep\""):
        lw.LiveWalker([dict(NXT), leg])
    lw.LiveWalker([dict(NXT), {k: v for k, v in leg.items() if k != "keep"}])     # the same leg without keep loads


def test_one_keep_check_for_every_loader():
    # m7-segroute114fix6 (segroute114fix5 review P1): doorroute's Walker, LiveWalker and check_route share doorroute.check_keep
    assert lw.KEEP_AT is doorroute.KEEP_AT and lw.KEEP_REFUSED is doorroute.KEEP_REFUSED
    assert doorroute.Walker.KEEP_ERROR is doorroute.RouteError and lw.LiveWalker.KEEP_ERROR is lw.LiveError


@pytest.mark.parametrize("act", sorted(lw.KEEP_REFUSED) + ["FOO"])
def test_every_loader_refuses_keep(act, tmp_path, capsys):
    # the fix5 review's probe: the same SHOOT (here: each refused act's) leg with "keep" in each entry point that loads legs
    leg = dict(LEG, act=act, yaw=0, at=[0, 0], seq=["CROSS 4"], boss=[19], kinds=[67], keep=dict(CROSS))
    route = [dict(NXT), leg]
    want = f"act {act} refuses \"keep\""
    with pytest.raises(doorroute.RouteError, match=want):
        doorroute.Walker(route)
    with pytest.raises(doorroute.RouteError, match=want):
        doorroute.check_keep(route)
    with pytest.raises(lw.LiveError, match=want):
        lw.LiveWalker(route)
    with pytest.raises(lw.LiveError, match=want):
        lw.check_route(route)                                          # routesearch's route check
    rp = tmp_path / "route.json"
    rp.write_text(__import__("json").dumps(route))
    for mod, tool in ((doorroute, "doorroute"), (lw, "livewalk")):     # `doorroute.py walk` and `livewalk.py walk`
        out = tmp_path / f"out-{tool}"
        rc = mod.main(["walk", str(rp), str(out), "--preamble", str(tmp_path / "none.txt"), "--from-pass", "0", "--end-pass", "1"])
        assert rc == 2 and want in capsys.readouterr().err and not out.exists()
    ok = [dict(NXT), {k: v for k, v in leg.items() if k != "keep"}]   # the same leg without keep loads in each
    doorroute.Walker(ok)
    lw.LiveWalker(ok)
    lw.check_route(ok)


def test_a_walking_leg_and_the_allowed_acts_accept_keep():
    lw.LiveWalker([dict(NXT, keep=dict(CROSS), dodge={"shot": [9]})] + [dict(LEG, act=a, keep=dict(CROSS)) for a in lw.KEEP_AT])
    doorroute.Walker([dict(NXT, keep=dict(CROSS))] + [dict(LEG, act=a, keep=dict(CROSS)) for a in lw.KEEP_AT])


def _returns(act):
    """The allowed act's press branches and exits: (file, line) of each return statement it reaches."""
    out = set()
    for f, n in reach(act):
        if isinstance(n, ast.Return):
            assert not isinstance(n.value, ast.IfExp), (act, f, n.lineno)   # one press per return: each branch is a line
            out.add((f, n.lineno))
    return out


def _arms(act):
    """The allowed act's branch arms (m7-segroute114fix6): (file, line) of the first statement of each if / elif / else arm in the
    code it reaches, helpers included: steer()'s UP / DOWN / LEFT / RIGHT appends are arms, so each steering press is a branch."""
    out = set()
    for f, n in reach(act):
        if isinstance(n, ast.If):
            out.add((f, n.body[0].lineno))
            if n.orelse:
                out.add((f, n.orelse[0].lineno))
    return out


def uncovered(cases):
    """What the cases leave unrun, each case run with the crossing disc and the clear one: the allowed acts' returns and branch arms
    (helpers included), and the keep_step call sites that never returned a keep press. Empty when the cases cover them all."""
    HITS.clear()
    LINES.clear()
    old = sys.gettrace()
    sys.settrace(_trace)
    try:
        for case in cases:
            run(case, True)
            run(case, False)
    finally:
        sys.settrace(old)
    missing = []
    for act in lw.KEEP_AT:
        rets = _returns(act)
        assert len(rets) >= 3, act
        missing += [(act, "return", f, ln) for f, ln in sorted(rets - LINES)]
        missing += [(act, "arm", f, ln) for f, ln in sorted(_arms(act) - LINES)]
    sites = {(f, n.lineno) for a in lw.KEEP_AT for f, n in reach(a)
             if isinstance(n, ast.Call) and _self_attr(n.func, "keep_step")}
    assert len(sites) == len(lw.KEEP_AT)
    missing += [("-", "keep site", f, ln) for f, ln in sorted(sites - HITS)]
    return missing


def test_every_branch_and_keep_site_is_covered():
    assert uncovered(CASES) == []


def _steer_arms():
    """steer()'s arms: line -> the d-pad button it appends."""
    fn = next(n for n in ast.parse((PC / "doorroute.py").read_text()).body if isinstance(n, ast.FunctionDef) and n.name == "steer")
    return {s.lineno: s.value.args[0].value for n in ast.walk(fn) if isinstance(n, ast.If) for s in n.body + n.orelse[:1]
            if isinstance(s, ast.Expr) and isinstance(s.value, ast.Call) and s.value.func.attr == "append"}


def test_the_gate_inventory_holds_the_steering_branches():
    # m7-segroute114fix5 review, finding 2: the THROUGH gate followed only self methods, so steer()'s DOWN and RIGHT went unrun
    arms = _steer_arms()
    assert sorted(arms.values()) == ["DOWN", "LEFT", "RIGHT", "UP"]
    assert {("doorroute.py", ln) for ln in arms} <= _arms("THROUGH")


@pytest.mark.parametrize("name", [c[0] for c in CASES if c[0].startswith("through-steer-")])
def test_the_gate_fails_without_a_steering_case(name):
    # each steering case is the only one that presses its button: removed, the gate names that steer() arm as unrun
    btn = name.rsplit("-", 1)[1].upper()
    line = next(ln for ln, b in _steer_arms().items() if b == btn)
    missing = uncovered([c for c in CASES if c[0] != name])
    assert ("THROUGH", "arm", "doorroute.py", line) in missing, missing


# ---- the earlier reviews' probes: each act refuses keep now ----------------------------------------------------------------------

def test_review_probe_dodge_scheduled_shot():
    # m7-segroute114fix4 review, finding 1: DODGE n=1, seq R2+SQUARE, a flee window at pass 4 of sub-mode 0, four-pass samples, a
    # stationary boss: a keep step took the only shot. DODGE now refuses keep; without it the act fires at 100, its budget ends it at 104
    leg = dict(LEG, act="DODGE", boss=[19], n=1, seq=["R2+SQUARE 4"], flee={"0": [[4, 4, 8000]]})
    with pytest.raises(lw.LiveError, match="act DODGE refuses"):
        lw.LiveWalker([dict(leg, keep=dict(CROSS)), dict(NXT)])
    w = lw.LiveWalker([leg, dict(NXT)])
    assert w(sample(100, recs=BOSS)) == "A R2+SQUARE 4"
    assert w(sample(104, recs=BOSS)) == "Q the dodge leg's boss is alive"


def test_review_probes_shoot_circle_turn_settle():
    # m7-segroute114fix3 review: SHOOT's only shot, CIRCLE's turn at the arrival point; fix4 review, finding 2: TURN's settle branch
    for leg in (dict(LEG, act="SHOOT", at=[0, 0], n=1), dict(LEG, act="CIRCLE", yaw=1024, arrive=[0, -1000]),
                dict(LEG, act="TURN", yaw=1024, settle=4)):
        with pytest.raises(lw.LiveError, match=f"act {leg['act']} refuses"):
            lw.LiveWalker([dict(leg, keep=dict(CROSS)), dict(NXT)])
