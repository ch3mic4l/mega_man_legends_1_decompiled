"""tools/pc/routesearch.py: the shared route search (sweep, climb, beam, score, hits, cut, splice), against a toy game in place of pc_game."""
import json
import random
import sys
import threading
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import routesearch as rs  # noqa: E402

# The toy game: a hit lands at passes 200, 400 and 600 unless a CROSS press of the script went down in the 150 passes before it. A
# candidate with dodge=1 presses CROSS 10 passes after its from-pass. State lines start at the from-pass, as --jev-from makes them.
FAKE = r'''
import json, sys, time
from pathlib import Path
params, out, end, pre, frm = json.loads(sys.argv[1]), Path(sys.argv[2]), int(sys.argv[3]), sys.argv[4], int(sys.argv[5])
if params.get("crash"):
    sys.exit(3)
if params.get("hang"):
    time.sleep(30)
lines = [l for l in Path(pre).read_text().splitlines() if l and not l.startswith("#")]
if params.get("dodge"):
    lines.append(f"pass:{frm + 10} CROSS,6")
dodges = [int(l.split()[0][5:]) for l in lines if l.startswith("pass:") and "CROSS" in l]
hp, rows = 100 + params.get("bonus", 0), []
for q in range(10, end + 1, 10):
    if q in (200, 400, 600) and not any(n <= q < n + 150 for n in dodges):
        hp = max(0, hp - params.get("dmg", 20))
    if q >= frm:
        rows.append(f"S pass={q} hp={hp} stage=1 area=2 f68={int(q >= 700)} lk=- recs=b0:19:{max(0, 1000 - 2 * q)}:0:0:0:1:0:1")
out.mkdir(parents=True, exist_ok=True)
(out / "probe.log").write_text("\n".join(rows) + "\n")
(out / "script.txt").write_text("\n".join(lines) + "\n")
(out / "pc_game.log").write_text("".join(f"pc_game: press {i} {l.split()[0]} {l.split()[1].split(',')[0]} down at pass={l.split()[0][5:]} cd=1\n"
                                         for i, l in enumerate(lines, 1) if l.startswith("pass:")))
print("livewalk: route done: leg 1 of 1" if hp > 0 else "livewalk: route not done")
'''


@pytest.fixture
def toy(tmp_path, monkeypatch):
    monkeypatch.setenv("ROUTESEARCH_SLOTS", str(tmp_path / "slots"))
    fake = tmp_path / "fake.py"
    fake.write_text(FAKE)
    spec = {"runner": {"cmd": ["{py}", str(fake), "{params}", "{out}", "{end}", "{pre}", "{from}"]}, "score": "hp", "columns": ["hp", "hits", "foe_min(19)"],
            "goal": "last('f68') == 1 and hp > 0", "timeout": 60}
    pre = tmp_path / "pre.press"
    pre.write_text("# the toy's start\ncd:9+400 START,6\npass:50 UP,6\n")

    def write(**change):
        (tmp_path / "spec.json").write_text(json.dumps(dict(spec, **change)))
        return str(tmp_path / "spec.json")
    return tmp_path, write, str(pre)


def states(*rows):
    return [rs.jev_run.parse_state_line(r) for r in rows]


def test_hit_passes_and_names():
    st = states("S pass=10 hp=100 stage=1 area=2 flag604=0 lk=- recs=b0:19:500:0:0:0:1:0:1,b1:7:30:0:0:0:1:0:1",
                "S pass=20 hp=80 stage=1 area=2 flag604=1 lk=- recs=b0:19:200:0:0:0:1:0:1 shots=s0:52:9:0:0:0:1:0:1",
                "S pass=30 hp=80 stage=1 area=3 flag604=1 lk=- recs=b0:19:0:0:0:0:1:0:1",
                "S pass=40 hp=0 stage=1 area=3 flag604=1 lk=- recs=-",
                "S pass=50 hp=0 stage=1 area=3 flag604=1 lk=- recs=b0:19:-5:0:0:0:1:0:1")
    assert rs.hit_passes(st) == [20, 40] and rs.hit_passes(st, after=20) == [40]
    env = rs.names(st, {"jy": -100}, "pass:15 START,6\npass:35 START+UP,6\ncd:9+1 START,6\n", done=True, rc=0)
    assert (env["hp"], env["hp_min"], env["last_pass"], env["area"], env["hits"], env["died_at"], env["done"]) == (0, 0, 50, 3, 2, 40, True)
    assert env["foe_min"](19) == 0 and env["foe_min"](7) == 30 and env["foe_min"](52) == 9 and env["foe_min"](99) is None
    assert env["foe_dead"](19) == 30 and env["foe_dead"](7) is None             # the -5 at pass 50 came after the player died
    assert env["foe_gone"](7) == 20 and env["foe_gone"](19) is None and env["foe_gone"](99) is None
    assert env["foe_dmg"](19) == 500 and env["foe_dmg"](7) == 30 and env["foe_dmg"](19, 7) == 530 and env["foe_dmg"](99) == 0   # 7 left: all of it
    assert env["last"]("flag604") == 1 and env["last"]("nope", 7) == 7 and env["first_pass"]("flag604", 1) == 20
    assert env["min_of"]("hp") == 0 and env["max_of"]("area") == 3 and env["min_of"]("nope") is None
    assert env["at"]("hp", 25) == 80 and env["at"]("hp", 40) == 0 and env["at"]("hp", 5, -1) == -1 and env["at"]("hp", None, 9) == 9
    assert env["at"]("hp", env["foe_dead"](19)) == 80 and env["at"]("nope", 30) is None
    assert env["hit_list"] == [20, 40] and env["foe_min"](19, 20) == 500 and env["foe_min"](19, 21) == 200 and env["foe_min"](19, 10) is None
    assert env["foe_min"](19, next((h for h in env["hit_list"] if env["at"]("hp", h) < 50), None)) == 0
    assert env["first_below"]("hp", 90) == 20 and env["first_below"]("hp", 100) == 20 and env["first_below"]("hp", 0) is None
    assert rs.evaluate("foe_min(19, next((h for h in hit_list if at('hp', h) < 50), None))", env) == (0, None)   # next in a spec
    assert env["presses_after"]("START", 20) == 1 and env["presses_after"]("START", 0) == 2 and env["p"]("jy") == -100 and env["p"]("x", 3) == 3


def test_a_run_from_a_card_starts_at_hp_0_which_is_no_death():
    # m7-pcplay63: a replay from a memory card has hp 0 on the title and the Continue; that start is not a death, the hits come after
    st = states("S pass=6 hp=0 stage=0 area=0", "S pass=12 hp=80 stage=1 area=0", "S pass=20 hp=0 stage=1 area=0",
                "S pass=138 hp=36 stage=29 area=2 R0l=40",
                "S pass=200 hp=36 stage=29 area=2 R0l=0", "S pass=260 hp=4 stage=29 area=2 R0l=0")
    assert rs.hit_passes(st) == [260] and rs.hit_passes(st, after=260) == []
    env = rs.names(st)
    assert (env["hp"], env["hp_min"], env["hits"], env["died_at"]) == (4, 4, 1, None)
    assert env["min_of"]("R0l") == 0 and env["first_pass"]("stage", 29) == 138
    never = rs.names(states("S pass=6 hp=0 stage=0", "S pass=12 hp=0 stage=0"))
    assert (never["hp"], never["hits"], never["died_at"], never["last_pass"]) == (0, 0, None, 12)
    dead = states("S pass=6 hp=0 stage=0", "S pass=138 hp=36 stage=29", "S pass=300 hp=36 stage=29", "S pass=400 hp=0 stage=29",
                  "S pass=600 hp=80 stage=7")
    assert rs.hit_passes(dead, start=300) == [400] and rs.names(dead, start=300)["died_at"] == 400
    assert rs.hit_passes(dead) == []                                  # without a start, the title's life after the death looks like play


def test_evaluate():
    env = rs.names(states("S pass=10 hp=60 stage=1 area=2"), {"evade": {"1": 600}})
    assert rs.evaluate("20000 + hp if hp > 0 else -1", env) == (20060, None)
    assert rs.evaluate("sum(v for v in params['evade'].values()) + hp", env) == (660, None)      # a comprehension sees the names
    value, err = rs.evaluate("hp + nothing", env)
    assert value is None and err.startswith("NameError")
    assert rs.evaluate("__import__('os')", env)[0] is None and rs.evaluate("open('/etc/passwd')", env)[0] is None


def test_cut_press_by_pass_and_by_the_game_log():
    text = "# head one\n# head two\ncd:9+400 START,6\ncd:70+5 CROSS,4\npass:100 UP,6\npass:300 DOWN+CROSS,2\n"
    out, kept, dropped, unknown = rs.cut_press(text, 200)
    assert (kept, dropped, unknown) == (3, 1, 2) and out == "# head one\n# head two\ncd:9+400 START,6\ncd:70+5 CROSS,4\npass:100 UP,6\n"
    log = ("pc_game: press 1 cd:9+400 START down at pass=40 cd=9 since=400\npc_game: press 2 cd:70+5 CROSS down at pass=250 cd=70\n"
           "pc_game: press 4 pass:300 DOWN+CROSS down at pass=301 cd=77\n")
    out, kept, dropped, unknown = rs.cut_press(text, 200, log)
    assert (kept, dropped, unknown) == (2, 2, 0) and out.splitlines()[2:] == ["cd:9+400 START,6", "pass:100 UP,6"]
    assert rs.cut_press(text, 301, log)[1:] == (3, 1, 0)                         # the press that went down at 301 goes, 250 stays


def test_splice_press_moves_the_child_onto_the_parents_run():
    parent = "# parent head\ncd:9+400 START,6\npass:900 UP,6\npass:1000 LEFT,6\n"
    plog = "pc_game: press 1 cd:9+400 START down at pass=40 cd=9\n"
    child = "# child head\ncd:9+400 START,6\ncd:10+20 UP,6\ncd:12+10 RIGHT,4\npass:600 CROSS,2\ncd:13+5 DOWN,6\n"
    clog = ("pc_game: press 1 cd:9+400 START down at pass=40 cd=9\npc_game: press 2 cd:10+20 UP down at pass=480 cd=10\n"
            "pc_game: press 3 cd:12+10 RIGHT down at pass=510 cd=12\npc_game: press 5 cd:13+5 DOWN down at pass=700 cd=13\n")
    out, kept, moved, dropped = rs.splice_press(parent, 1000, child, clog, 500, 12, 21, plog)
    assert (kept, moved, dropped) == (2, 3, 2)
    assert out.splitlines() == ["# parent head", "cd:9+400 START,6", "pass:900 UP,6", "pass:1010 RIGHT,4", "pass:1100 CROSS,2",
                                "cd:22+5 DOWN,6"]
    with pytest.raises(ValueError):                                              # a press with no down line cannot be placed
        rs.splice_press(parent, 1000, "cd:12+10 RIGHT,4\n", "", 500, 12, 21)
    assert rs.main(["splice", "/nonexistent", "1", "/nonexistent", "--child-log", "/x", "--ready", "1", "--child-cd", "1",
                    "--parent-cd", "1", "-o", "/tmp/x"]) == 2


def test_grid_draw_and_patch():
    assert rs.parse_grid(["evade.1=0,600", "jy=-100,null", "act=DODGE"]) == [
        {"evade.1": 0, "jy": -100, "act": "DODGE"}, {"evade.1": 0, "jy": None, "act": "DODGE"},
        {"evade.1": 600, "jy": -100, "act": "DODGE"}, {"evade.1": 600, "jy": None, "act": "DODGE"}]
    with pytest.raises(rs.SpecError):
        rs.parse_grid(["novalue"])
    d = rs.draw(random.Random(3), {"a": [1, 2, 3], "b": {"int": [5, 9]}, "c": {"float": [0.0, 1.0]}, "d": "fixed"})
    assert d["a"] in (1, 2, 3) and 5 <= d["b"] <= 9 and 0.0 <= d["c"] <= 1.0 and d["d"] == "fixed"
    assert rs.draw(random.Random(3), {"a": [1, 2, 3], "b": {"int": [5, 9]}}) == {k: d[k] for k in ("a", "b")}       # the seed decides
    route = [{"act": "SEQ", "seq": []}, {"act": "DODGE", "jy": -100, "evade": {"1": 600}}]
    out = rs.patch_leg(route, -1, {"evade.1": 900, "evade.6": 3000, "jy": None, "n": 3000, "_note": "label only"})
    assert out == [{"act": "SEQ", "seq": []}, {"act": "DODGE", "evade": {"1": 900, "6": 3000}, "n": 3000}] and route[1]["jy"] == -100
    walk = [{"x": 1, "dodge": {"r": 500}}, {"act": "TURN"}, {"x": 2, "dodge": {"r": 500, "hold": 4}}]
    assert rs.patch_leg(walk, "*", {"dodge.r": 800}) == [{"x": 1, "dodge": {"r": 800}}, {"act": "TURN"}, {"x": 2, "dodge": {"r": 800, "hold": 4}}]
    assert rs.patch_leg(walk, [0, 1], {"n": 5}) == [{"x": 1, "dodge": {"r": 500}, "n": 5}, {"act": "TURN", "n": 5}, walk[2]]


def test_a_hold_below_the_games_minimum_is_refused():
    assert rs.check_holds(rs.parse_grid(["hold=4,8", "dodge.hold=5"]), "--grid")
    for bad in (["hold=3,4"], ["dodge.hold=2"]):
        with pytest.raises(rs.SpecError):
            rs.check_holds(rs.parse_grid(bad), "--grid")
    with pytest.raises(rs.SpecError):
        rs.check_holds([{"hold": {"int": [2, 8]}}], "params")
    assert rs.check_holds([{"hold": [4, 6], "r": [1, 2]}], "params")


def test_livewalk_command_patches_the_route_and_names_the_card(tmp_path, monkeypatch):
    monkeypatch.setenv("ROUTESEARCH_SLOTS", str(tmp_path / "slots"))
    spec = {"card1": "build/pc/cards/a.mcd", "route": [{"act": "SEQ", "seq": []}, {"act": "DODGE", "jy": -100}], "score": "hp", "step": 2, "fight": True}
    run = rs.Runner(spec, tmp_path / "o", 99)
    assert run.jobs == rs.jobs.PC_JOBS                                           # never above the host's job cap
    cmd = run.command({"label": "r1/P160_v00", "pre": str(tmp_path / "p.press"), "from": 160, "end": 700, "params": {"jy": -200}})
    route_file = tmp_path / "o/r1/P160_v00.route.json"
    assert cmd[:5] == ["nice", sys.executable, str(ROOT / "tools/pc/livewalk.py"), "walk", str(route_file)]
    assert cmd[5:] == [str(tmp_path / "o/r1/P160_v00"), "--card1", "build/pc/cards/a.mcd", "--preamble", str(tmp_path / "p.press"), "--from-pass", "160",
                       "--end-pass", "700", "--step", "2", "--timeout", "2400", "--fight"]
    assert json.loads(route_file.read_text())[1] == {"act": "DODGE", "jy": -200}
    # m7-uptown2: spec "wrec" goes to livewalk's --wrec (pc_game --jev-wrec), and its fields are names like any state field
    run = rs.Runner(dict(spec, wrec="3:59"), tmp_path / "o", 99)
    cmd = run.command({"label": "r1/P160_v01", "pre": str(tmp_path / "p.press"), "from": 160, "end": 700, "params": {}})
    assert cmd[-2:] == ["--wrec", "3:59"]
    # m7-segroute111: no card1 is a walk from New Game (the preamble starts at pass 0): no --card1 word
    run = rs.Runner({k: v for k, v in spec.items() if k != "card1"}, tmp_path / "o", 99)
    cmd = run.command({"label": "r1/P160_v02", "pre": str(tmp_path / "p.press"), "from": 160, "end": 700, "params": {}})
    assert "--card1" not in cmd and cmd[6:8] == ["--preamble", str(tmp_path / "p.press")]
    states =[rs.jev_run.parse_state_line(f"S pass={p} hp=96 wr3_59=3 wd3_59={d}") for p, d in ((1, 20), (3, 20), (5, 0))]
    assert rs.evaluate("min_of('wd3_59') != 0", rs.names(states)) == (False, None)
    assert rs.evaluate("min_of('wd3_59') != 0", rs.names(states[:2])) == (True, None)
    for bad in ({"score": "hp"}, {"runner": "nope", "score": "hp"}, {"runner": {"cmd": ["x"]}}):
        with pytest.raises(rs.SpecError):
            rs.Runner(bad, tmp_path / "o", 1)


def test_slots_are_shared_and_freed(tmp_path):
    slots, stop = rs.Slots(count=1, where=tmp_path / "s"), threading.Event()
    held = slots.take(stop)
    assert held is not None
    stop.set()
    assert rs.Slots(count=1, where=tmp_path / "s").take(stop) is None            # another search on this host waits (here: is told to stop)
    held.close()
    again = slots.take(threading.Event())
    assert again is not None
    again.close()


def test_sweep_ranks_prunes_and_writes_the_table(toy, capsys):
    tmp, write, pre = toy
    rc = rs.main(["sweep", write(), str(tmp / "o"), "--pre", pre, "--from", "100", "--end", "500", "--grid", "dodge=0,1", "--grid", "bonus=0,5,7",
                  "--jobs", "4", "--top", "2", "--keep", "1"])
    out = capsys.readouterr().out.splitlines()
    assert rc == 0 and out[0].startswith("routesearch sweep: 6 candidates in ") and ", 0 without a score" in out[0] and "pruned" not in out[0]
    assert len(out) == 5 and out[1].split()[:4] == ["rank", "score", "label", "alive"]       # the header, --top 2 rows, the best line
    assert out[2].split()[:7] == ["1", "87", "v005", "yes", "87", "1", "0"]                  # dodge at 110 misses the hit at 200, not 400
    assert out[-1].startswith("best: v005 score 87  press ") and out[-1].endswith("o/v005/script.txt")
    table = (tmp / "o/summary.tsv").read_text().splitlines()
    assert len(table) == 7 and table[0].split("\t") == ["rank", "score", "label", "alive", "hp", "hits", "foe_min(19)", "params", "note"]
    assert [r.split("\t")[2] for r in table[1:]] == ["v005", "v004", "v003", "v002", "v001", "v000"]
    best = json.loads((tmp / "o/best.json").read_text())
    assert best["params"] == {"dodge": 1, "bonus": 7} and best["score"] == 87 and best["goal"] is False and best["from"] == 100
    assert (tmp / "o/v005/probe.log").exists() and not (tmp / "o/v004/probe.log").exists() and (tmp / "o/v004/script.txt").exists()
    cand = json.loads((tmp / "o/v004/cand.json").read_text())
    assert cand["score"] == 85 and cand["rc"] == 0 and cand["hit_passes"] == [400]


def test_sweep_reports_a_crash_a_timeout_and_a_bad_expression(toy, capsys):
    tmp, write, pre = toy
    (tmp / "v.json").write_text(json.dumps([{"dodge": 1}, {"crash": 1}, {"hang": 1}]))
    rc = rs.main(["sweep", write(timeout=-119), str(tmp / "o"), "--pre", pre, "--from", "100", "--end", "300", "--variants", str(tmp / "v.json"), "--keep", "all"])
    out = capsys.readouterr().out
    assert rc == 0 and "3 candidates" in out and "2 without a score" in out and "best: v000 score 100" in out
    rows = [r.split("\t") for r in (tmp / "o/summary.tsv").read_text().splitlines()[1:]]
    assert rows[1][2:4] == ["v001", "no"] and rows[1][-1].startswith("no state lines; its .log ends: nothing in its .log") and rows[2][-1] == "timeout"
    rc = rs.main(["sweep", write(score="hp + nothing"), str(tmp / "o2"), "--pre", pre, "--from", "100", "--end", "300", "--grid", "dodge=1"])
    assert rc == 1 and "NameError" in (tmp / "o2/summary.tsv").read_text() and "best:" not in capsys.readouterr().out


def test_climb_branches_before_each_hit_until_none_is_left(toy, capsys):
    tmp, write, pre = toy
    assert rs.main(["sweep", write(), str(tmp / "base"), "--pre", pre, "--from", "100", "--end", "700", "--grid", "dodge=0", "--keep", "all"]) == 0
    capsys.readouterr()
    rc = rs.main(["climb", write(), str(tmp / "c"), "--parent", str(tmp / "base/v000"), "--end", "700", "--backs", "40", "--grid", "dodge=0,1", "--keep", "all"])
    out = capsys.readouterr().out.splitlines()
    assert rc == 0
    assert out[0] == "round 1: 6 children of parent (score 40, 3 hits): best r1/P160_v01 60"       # the hit at 200 dodged from pass 160
    assert out[1] == "round 2: 4 children of r1/P160_v01 (score 60, 2 hits): best r2/P360_v01 80"
    assert out[2] == "round 3: 2 children of r2/P360_v01 (score 80, 1 hits): best r3/P560_v01 100"
    assert out[3] == "round 4: the parent takes no hit after pass 560; nothing to branch before"
    assert out[-1].startswith("best: r3/P560_v01 score 100 GOAL  press ")
    script = (tmp / "c/r3/P560_v01/script.txt").read_text().splitlines()
    assert script == ["cd:9+400 START,6", "pass:50 UP,6", "pass:170 CROSS,6", "pass:370 CROSS,6", "pass:570 CROSS,6"]
    assert (tmp / "c/r2/P360.pre.press").read_text().splitlines() == ["cd:9+400 START,6", "pass:50 UP,6", "pass:170 CROSS,6"]


def test_climb_stops_when_no_child_is_better_and_needs_a_parent(toy, capsys):
    tmp, write, pre = toy
    rs.main(["sweep", write(), str(tmp / "base"), "--pre", pre, "--from", "100", "--end", "700", "--grid", "dodge=0", "--keep", "all"])
    capsys.readouterr()
    rc = rs.main(["climb", write(), str(tmp / "c"), "--parent", str(tmp / "base/v000"), "--end", "700", "--backs", "40", "--grid", "dodge=0"])
    out = capsys.readouterr().out.splitlines()
    assert rc == 0 and out[0].endswith("best r1/P160_v00 40: no improvement, stopping") and out[-1].startswith("best: parent score 40")
    rc = rs.main(["climb", write(), str(tmp / "c2"), "--parent", str(tmp / "nowhere"), "--end", "700", "--grid", "dodge=0"])
    assert rc == 2 and "needs probe.log" in capsys.readouterr().err


def test_beam_walks_the_slices_and_stops_at_the_goal(toy, capsys):
    tmp, write, pre = toy
    rc = rs.main(["beam", write(params={"dodge": [0, 1], "dmg": 100}), str(tmp / "b"), "--pre", pre, "--start", "100", "--stop", "700", "--seg", "200",
                  "--k", "4", "--width", "2", "--seed", "5", "--jobs", "4"])
    out = capsys.readouterr().out.splitlines()
    assert rc == 0 and out[-2] == "goal reached at pass 700"
    assert out[-1].startswith("routesearch beam: ") and "reached pass 700 GOAL; best s500" in out[-1]
    slices = (tmp / "b/beam.log").read_text().splitlines()
    assert [s.split(":")[0] for s in slices] == ["100-300", "300-500", "500-700"] and all("score 100 hp=100" in s for s in slices)
    best = json.loads((tmp / "b/best.json").read_text())
    assert best["goal"] is True and best["last_pass"] == 700 and [x for x in Path(best["press"]).read_text().splitlines() if "CROSS" in x] == [
        "pass:110 CROSS,6", "pass:310 CROSS,6", "pass:510 CROSS,6"]


def test_beam_with_nothing_alive_says_so(toy, capsys):
    tmp, write, pre = toy
    rc = rs.main(["beam", write(params={"dodge": [0], "dmg": 100}), str(tmp / "b"), "--pre", pre, "--start", "100", "--stop", "700", "--seg", "200", "--k", "2"])
    out = capsys.readouterr().out.splitlines()
    assert rc == 1 and out[0] == "100-300: 0/2 alive; no earlier slice to go back to, stopping" and out[1] == "routesearch beam: nothing lived through the first slice"


def test_beam_backs_off_further_when_a_slice_fails_again(toy, capsys):
    # m7-uptown2: a lineage that always lives through 300-500 and always dies in 500-700 is left: the second failure at 500 backs off
    # two slices, to 100, not back to 300 forever
    tmp, write, pre = toy
    rc = rs.main(["beam", write(params={"dodge": [1], "dmg": 100}, alive="last_pass <= 500"), str(tmp / "b"), "--pre", pre, "--start", "100",
                  "--stop", "700", "--seg", "200", "--k", "1", "--width", "1", "--max-back", "2", "--jobs", "1"])
    backs = [x.split("; ")[1] for x in capsys.readouterr().out.splitlines() if x.startswith("500-700")]
    assert rc == 0 and backs == ["back to the slice at 300", "back to the slice at 100", "went back 2 times, stopping"]


def test_score_hits_and_cut_commands(toy, capsys):
    tmp, write, pre = toy
    rs.main(["sweep", write(), str(tmp / "o"), "--pre", pre, "--from", "100", "--end", "700", "--grid", "dodge=0,1", "--keep", "all"])
    capsys.readouterr()
    assert rs.main(["score", write(score="-hits"), str(tmp / "o/v000"), str(tmp / "o/v001")]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith("routesearch score: 2 candidates") and out[2].split()[:2] == ["1", "-2"] and out[2].split()[2] == "o/v001"
    assert rs.main(["hits", str(tmp / "o/v000/probe.log"), "--after", "200"]) == 0
    assert capsys.readouterr().out == "2 hits after pass 200: 400 600; hp 40 at pass 700\n"
    assert rs.main(["cut", str(tmp / "o/v001/script.txt"), "100", "--game-log", str(tmp / "o/v001/pc_game.log"), "-o", str(tmp / "cut.press")]) == 0
    assert capsys.readouterr().out == "cut at pass 100: kept 2, dropped 1, 1 cd: presses kept without a pc_game.log line\n"
    assert (tmp / "cut.press").read_text() == "cd:9+400 START,6\npass:50 UP,6\n"
    assert rs.main(["hits", str(tmp / "none.log")]) == 2 and rs.main(["sweep", str(tmp / "nospec.json"), str(tmp / "x"), "--pre", pre, "--from", "1", "--end", "2"]) == 2


def test_livewalk_spec_refuses_a_hold_below_four(tmp_path, monkeypatch):
    # m7-pcplay69: a DODGE `seq` press held under 4 passes made the live probe answer `bad reply` mid-run; the spec check refuses it
    monkeypatch.setenv("ROUTESEARCH_SLOTS", str(tmp_path / "slots"))
    spec = {"card1": "build/pc/cards/a.mcd", "route": [{"act": "DODGE", "seq": ["R2+TRIANGLE 4", "R2 2"]}], "score": "hp"}
    with pytest.raises(rs.SpecError, match=r"leg 0 \(DODGE\) seq\[1\] 'R2 2': hold 2 is below 4"):
        rs.Runner(spec, tmp_path / "o", 1)
    spec["route"][0]["seq"][1] = "R2 4"
    rs.Runner(spec, tmp_path / "o", 1)
