"""tools/pc/optionpairs.py without the game: the option list, what can be used, the pairs, and that nothing it cannot see passes as clean. The
runs of the real program are `make pc-options-test`; its wrong options are test_wrong_options_are_found (skipped without the disc and build)."""
from array import array
import itertools
from pathlib import Path
import subprocess
import sys
import wave

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import optionpairs as op  # noqa: E402

CHECKS = {"g.draw": {"kind": "draws only"}, "g.time": {"kind": "changes time"}, "g.play": {"kind": "changes play", "tests": ["t"]}}
OPTIONS = [("g.a", ["off", "on"], "off", "-"), ("g.b", ["x", "y", "z"], "x", "-"), ("g.c", ["off", "on"], "off", "Needs b"),
           ("g.d", ["off", "on"], "off", "Not included in this build"), ("g.e", ["1", "5", "10"], "5", "Needs c")]


def ask(row):
    """A program: c works with b=y or b=z only, e with c only, d never, a and b=z not together."""
    no = {}
    if "g.d" in row and row["g.d"] != "off":
        no["g.d"] = "Not included in this build"
    if row.get("g.c", "off") == "on" and row.get("g.b", "x") == "x":
        no["g.c"] = "Needs b"
    if row.get("g.e", "5") != "5" and (row.get("g.c", "off") != "on" or "g.c" in no):
        no["g.e"] = "Needs c"
    if row.get("g.a") == "on" and row.get("g.b") == "z":
        no["g.a"] = "Not with z"
    return no


def test_every_pair_of_usable_values_is_in_a_row():
    needs, greyed = op.usable(OPTIONS, ask)
    assert greyed == {("g.d", "on"): "Not included in this build"}
    assert needs["g.c", "on"] == {"g.b": "y"} and needs["g.e", "10"] == {"g.b": "y", "g.c": "on"}
    rows, never = op.cover(OPTIONS, needs, ask)
    assert rows == op.cover(OPTIONS, needs, ask)[0]     # a fixed seed
    default = {k: d for k, _, d, _ in OPTIONS}
    every = [{}, *({**more, k: v} for (k, v), more in needs.items()), *rows]
    held = set()
    for row in every:       # counted here by the program's rule alone
        full = {**default, **row}
        held |= {frozenset(p) for p in itertools.combinations([(k, v) for k, v in full.items() if k not in ask(full)], 2)}
    for (a, va, *_), (b, vb, *_) in itertools.combinations(OPTIONS, 2):
        for pair in itertools.product([(a, v) for v in va], [(b, v) for v in vb]):
            assert (frozenset(pair) in held) != (frozenset(pair) in never or ("g.d", "on") in pair), pair
    assert frozenset({("g.a", "on"), ("g.b", "z")}) in never and len(rows) < 12


def test_a_default_that_is_greyed():
    """As graphics.fix_flicker: on by default, greyed without another row. Its `off` alone is no row of the test."""
    options = [("g.r", ["low", "high"], "low", "-"), ("g.f", ["off", "on"], "on", "Needs high")]
    assert op.usable(options, lambda row: {"g.f": "Not included"} if row.get("g.f") == "on" else {})[0] == {("g.r", "low"): {}, ("g.r", "high"): {}}

    def ask(row):
        return {"g.f": "Needs high"} if row.get("g.f") == "on" and row.get("g.r", "low") == "low" else {}
    needs, greyed = op.usable(options, ask)
    assert not greyed and needs["g.f", "off"] == needs["g.f", "on"] == {"g.r": "high"}


def test_the_list_of_the_program():
    line = "g.a\toff|on\toff\tGame\tLabel\tnow\t-"
    options, left = op.listed(f"{line}\ng.r\t1..10\t5\tGame\tR\tnow\t-\ng.act\t-\t-\tGame\tA\tnow\t-")
    assert options == [("g.a", ["off", "on"], "off", "-"), ("g.r", ["1", "5", "10"], "5", "-")]
    assert set(left) == {"g.act", "g.r (the values between 1, 5, 10)"}
    for bad in ("", "g.a\toff|on\toff", line.replace("\toff\t", "\tmaybe\t"), f"{line}\n{line}", line.replace("off|on", "off|off")):
        with pytest.raises(op.SetupError):
            op.listed(bad)


@pytest.mark.parametrize("code,said", [
    (0, "pc_game: --option g.a has no effect: no\nno-disc.chd"),        # it ran, so it never looked for the disc
    (2, "pc_game: --option g.b has no effect: no\nno-disc.chd"),        # another option than asked
    (2, "pc_game: --option g.a is odd\nno-disc.chd"),
    (2, "pc_game: setup error: --option: not a value of g.a"),
    (2, "something else stopped it"),
])
def test_an_answer_of_the_program_that_is_not_understood_stops(tmp_path, code, said):
    program = tmp_path / "program"
    program.write_text(f"#!/bin/sh\ncat >&2 <<'X'\n{said}\nX\nexit {code}\n")
    program.chmod(0o755)
    with pytest.raises(op.SetupError):
        op.refusals(program, {"g.a": "on"})


def test_the_real_files_load():
    checks = op.load_checks()
    _, routes, waits = op.load_routes()
    assert checks and routes and waits
    assert all(e["why"] for e in checks.values())


@pytest.mark.parametrize("text", [
    "version: 1\noptions: {g.a: {kind: draws, why: x}}", "version: 1\noptions: {g.a: {kind: draws only}}",
    "version: 1\noptions: {g.a: {kind: changes play, why: x}}", "version: 2\noptions: {}", "version: 1", "options: [",
    "version: 1\noptions:\n  g.a: {kind: draws only, why: x}\n  g.a: {kind: changes time, why: x}",
    "version: 1\noptions: {g.a: {kind: changes play, why: x, tests: ['tests/test_optionpairs.py::test_no_such']}}",
    "version: 1\noptions: {g.a: {kind: draws only, why: x, quiet: 1}}",
    *(f"version: 1\noptions: {{g.a: {{kind: draws only, why: x, same: {same}}}}}" for same in ("{}", "auto", "{auto: ''}", "{on: x}", "{auto: 1}", ""))])
def test_a_checks_file_that_is_not_sure_stops(tmp_path, text):
    path = tmp_path / "c.yaml"
    path.write_text(text)
    with pytest.raises(op.SetupError):
        op.load_checks(path)


def test_a_route_with_a_pass_moment_stops(tmp_path):
    (tmp_path / "p.press").write_text("pass:5 START\n")
    (tmp_path / "r.yaml").write_text("version: 1\ncard: {press: p, saves: s, files: 1}\nwaits: {}\nroutes: {a: {press: p.press, frames: 9, marks: ['cd:1+1']}}")
    with pytest.raises(op.SetupError, match="cd:N"):
        op.load_routes(tmp_path / "r.yaml", tmp_path)


@pytest.mark.parametrize("change", [("cd:1+1", "cd:1"), ("cd:1+1", "cd:1+1 a"), ("cd:1+1", "pass:4"), ("['cd:1+1']", "[]"), ("waits: {}", "waits: {ram: ''}"),
                                    ("waits: {}", "waits: {player+0x9..0x8: x}"), ("waits: {}", "waits: {ram+0x1..0x2: x}"), ("press: p.", "pres: p."), ("frames: 9, ", ""),
                                    (", files: 1", "")])
def test_a_routes_file_that_is_not_sure_stops(tmp_path, change):
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    text = "version: 1\ncard: {press: p, saves: s, files: 1}\nwaits: {}\nroutes: {a: {press: p.press, frames: 9, marks: ['cd:1+1']}}"
    path = tmp_path / "r.yaml"
    path.write_text(text)
    assert op.load_routes(path, tmp_path)[1]["a"]["presses"] == 1
    path.write_text(text.replace(*change))
    with pytest.raises(op.SetupError):
        op.load_routes(path, tmp_path)


@pytest.mark.parametrize("unequal,good", [
    ("{at: ['cd:1+1'], fields: [ram, player+0x9..0xA], why: x}", True), ("{at: ['cd:1+2'], fields: [ram], why: x}", False),
    ("{at: [], fields: [ram], why: x}", False), ("{at: ['cd:1+1'], fields: [], why: x}", False), ("{at: ['cd:1+1'], fields: [ram], why: ''}", False),
    ("{at: ['cd:1+1'], fields: [player+0x9], why: x}", False), ("{at: ['cd:1+1'], fields: [ram]}", False), ("{fields: [ram], why: x}", False)])
def test_what_a_route_leaves_out_names_its_marks(tmp_path, unequal, good):
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    path = tmp_path / "r.yaml"
    path.write_text(f"version: 1\ncard: {{press: p, saves: s, files: 1}}\nwaits: {{}}\nroutes: {{a: {{press: p.press, frames: 9, marks: ['cd:1+1 area=1'], unequal: [{unequal}]}}}}")
    if good:
        assert op.load_routes(path, tmp_path)[1]["a"]["unequal"][0]["at"] == ["cd:1+1"]
    else:
        with pytest.raises(op.SetupError):
            op.load_routes(path, tmp_path)


def test_a_field_is_left_out_at_its_mark_only():
    a, b = made(rng="1", vblank=9), made(rng="2", vblank=9)
    for run in (a, b):
        run["passes"].append({**run["passes"][0], "pass": "2", "cd": "2"})
    found = op.at_marks(b, a, {**ROUTES["r"], "marks": ["cd:1+1", "cd:2+1"]}, WAITS)
    assert found == ["mark cd:2+1: 1 differ: rng 1 -> 2"]


def test_a_route_that_is_not_run_is_named():
    routes = {"a": {}, "b": {"after": "a"}, "c": {"after": None}}
    assert op.chosen(routes, None, False) == (["a", "b", "c"], {})
    names, left = op.chosen(routes, None, True)
    assert names == ["a", "c"] and list(left) == ["route b"]
    names, left = op.chosen(routes, ["b"], True)
    assert names == ["b"] and list(left) == ["route a", "route c"]
    with pytest.raises(op.SetupError):
        op.chosen(routes, ["d"], False)


def test_a_mark_and_what_it_shows():
    assert op.split_mark("cd:9+20 title=2 hp=-10") == ("cd:9+20", {"title": "2", "hp": "-10"})


RECORD = "O g.a off off\nP pass=1 cd=0 since=0 ram=1\nP pass=2 cd=1 since=1 ram=2\nE 2 9 3 abc\n"


def test_a_record_is_whole_or_refused():
    options, passes, end = op.parse_record(RECORD)
    assert options == {"g.a": ("off", "off")} and [p["ram"] for p in passes] == ["1", "2"] and end["pictures"] == 3
    lines = RECORD.splitlines(keepends=True)
    for bad in ("", "".join(lines[:-1]), "".join(lines[1:]), "".join([lines[0], *lines[2:]]), RECORD + "x\n", RECORD.replace("E 2", "E 3"),
                "".join([lines[0], lines[2], lines[1], lines[3]]), RECORD.replace("P pass=2", "Q pass=2"), lines[0] + "E 0 0 0 x\n"):
        with pytest.raises((ValueError, KeyError)):
            op.parse_record(bad)


def test_the_bytes_of_a_mark():
    text = RECORD.replace("E 2", "B player 0aff\nB game 01\nE 2")
    assert op.parse_record(text)[2]["parts"] == {"cd:1+1": {"player": b"\x0a\xff", "game": b"\x01"}}
    for bad in (text.replace("0aff", "0af"), text.replace("B player 0aff", "B player"), "B player 00\n" + text):
        with pytest.raises(ValueError):
            op.parse_record(bad)


# --- the judging, on made-up runs ---------------------------------------------------------------------------------------------------------------

ROUTES = {"r": {"marks": ["cd:1+1"], "unequal": [{"at": ["cd:1+1"], "fields": ["rng"], "why": "w"}]}}
WAITS = {"pass": "w", "vblank": "w"}


def free(row):
    return {}


def made(ram="7", pictures="p0", vblank=9, wav="w", card="c", dropped=0, found=(), **more):
    passes = [{"pass": "1", "cd": "1", "since": "1", "vblank": str(vblank), "ram": ram, "pictures": "x", "rng": "1", **more}]
    return {"found": list(found), "passes": passes, "wav": wav, "card": card, "dropped": dropped, "end": {"hash": pictures}, "seconds": 1}


class Runs:
    routes = ROUTES

    def __init__(self, **runs):
        self.runs = runs

    def get(self, row, name, again=False):
        return self.runs["_".join(sorted(k[2:] for k in row)) or "none"]


def judged(row, singles=(), **runs):
    return [f for _, f in op.judge(Runs(**{"none": made(), "draw": made(pictures="p1"), "time": made(vblank=5), **runs}), CHECKS, WAITS,
                                   {f"g.{k}": "on" for k in row}, ["r"], [{f"g.{s}": "on"} for s in singles], free)]


def test_what_holds_is_clean():
    assert judged([]) == judged(["draw"]) == judged(["time"]) == []
    assert judged(["draw", "time"], ["draw", "time"], draw_time=made(vblank=5, pictures="p1")) == []


@pytest.mark.parametrize("row,runs,says", [
    (["draw"], {"draw": made(ram="8", pictures="p1")}, "pass 1: ram 7 -> 8"),
    (["draw"], {"draw": made(vblank=8, pictures="p1")}, "vblank"),
    (["draw"], {"draw": made(wav="v", pictures="p1")}, "sound"),
    (["draw"], {"draw": made(card="d", pictures="p1")}, "memory card"),
    (["draw"], {"draw": made()}, "no picture is another one than with the defaults"),
    (["draw"], {"none": {"found": ["x"], "passes": None}}, "nothing to compare"),
    (["time"], {"time": made(ram="8", vblank=5)}, "mark cd:1+1: 1 differ: ram 7 -> 8"),
    (["time"], {"time": made(vblank=5, cd="2")}, "was not reached with the options"),
    (["time"], {"none": made(cd="2"), "time": made(vblank=5)}, "was not reached without"),
    (["time"], {"time": made()}, "nothing is another one than with the defaults, so nothing shows that g.time ran"),
    (["time"], {"time": made(vblank=5, dropped=1)}, "1 sound frames dropped, 0 at most"),
    (["time"], {"time": {**made(vblank=5), "heard": {"cd:1+1": False}}, "none": {**made(), "heard": {"cd:1+1": True}}}, "sound in the second before it: True -> False"),
    (["time"], {"time": made(vblank=5, foes="f1:2"), "none": made(foes="f1:3")}, "foes f1:3 -> f1:2"),
    (["time"], {"time": made(vblank=5, found=["exit status 1"])}, "exit status 1"),
    (["draw", "time"], {"draw_time": made(vblank=5)}, "no picture is another one than with g.time=on, so nothing shows that g.draw ran"),
    (["draw", "time"], {"draw_time": made(pictures="p1"), "time": made(vblank=5)}, "not as without its drawing options"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", rng="2")}, "not as without its drawing options"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=4), "draw": made(dropped=3)}, None),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=1)}, "4 sound frames dropped, 1 at"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=0), "time": {**made(vblank=5), "dropped": None}}, "no count of dropped sound"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1"), "draw": {"found": ["x"], "passes": None}}, "no count of dropped sound"),
    (["play", "time"], {"play_time": made(vblank=5, hp="1"), "play": made(hp="2")}, "mark cd:1+1: 1 differ: hp 2 -> 1"),
    (["play", "time"], {"play_time": made(vblank=5, hp="2"), "play": made(hp="2")}, None),
    (["play", "time"], {"play_time": made(hp="2"), "play": made(hp="2")}, "than with g.play=on, so nothing shows that g.time ran"),
    (["play", "time"], {"play_time": made(vblank=5), "play": made(hp="2"), "time": made(vblank=5)}, "hp 2 -> None"),
])
def test_what_does_not_hold_is_found(row, runs, says):
    found = judged(row, ["draw", "time"] if len(row) > 1 else [], **runs)
    assert any(says in f for f in found) if says else found == []


def test_two_that_draw_and_one_hides_the_other():
    """The pair's pictures are those of the first alone: the second's drawing is lost."""
    checks = {"g.a": {"kind": "draws only"}, "g.b": {"kind": "draws only"}}
    runs = {"none": made(), "a": made(pictures="pa"), "b": made(pictures="pb"), "a_b": made(pictures="pa")}
    row = {"g.a": "on", "g.b": "on"}
    assert [f for _, f in op.judge(Runs(**runs), checks, WAITS, row, ["r"], [], free)] == \
        ["GAP: no picture is another one than with g.a=on, so nothing shows that g.b ran"]
    assert op.judge(Runs(**{**runs, "a_b": made(pictures="pab")}), checks, WAITS, row, ["r"], [], free) == []


def test_two_that_change_play_and_one_hides_the_other():
    checks = {k: {"kind": "changes play"} for k in ("g.a", "g.b")}
    runs = {"none": made(), "a": made(hp="1"), "b": made(hp="2"), "a_b": made(hp="1")}
    assert [f for _, f in op.judge(Runs(**runs), checks, WAITS, {"g.a": "on", "g.b": "on"}, ["r"], [], free)] == \
        ["GAP: nothing is another one than with g.a=on, so nothing shows that g.b ran"]


@pytest.mark.parametrize("auto,both,says", [
    (made(), made(vblank=5), None), (made(pictures="p1"), made(vblank=5), "g.draw=auto has to be as the defaults here"),
    (made(), made(vblank=5, pictures="p1"), "g.draw=auto has to be as g.time=on here"), (made(ram="8"), made(vblank=5), "ram 7 -> 8")])
def test_a_value_that_is_the_same_here_has_to_be(auto, both, says):
    checks = {**CHECKS, "g.draw": {"kind": "draws only", "same": {"auto": "w"}}}
    runs = Runs(none=made(), draw=auto, time=made(vblank=5), draw_time=both)
    found = [f for row in ({"g.draw": "auto"}, {"g.draw": "auto", "g.time": "on"}) for _, f in op.judge(runs, checks, WAITS, row, ["r"], [], free)]
    assert any(says in f for f in found) if says else found == []
    assert op.judge(runs, checks, WAITS, {"g.draw": "on"}, ["r"], [], free) if says is None else True      # another value of it still has to show


@pytest.mark.parametrize("value,ends", [("'on'", 0), ("'off'", 2), ("maybe", 2)])
def test_a_value_that_is_the_same_here_is_named_as_not_covered(tmp_path, monkeypatch, capsys, value, ends):
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    (tmp_path / "checks.yaml").write_text(f"version: 1\noptions: {{g.a: {{kind: draws only, why: x, same: {{{value}: no controller}}}}}}\n")
    (tmp_path / "table.c").write_text('    [PC_OPT_A] = {.key = "g.a"},\n};\n')
    monkeypatch.setattr(op, "ROOT", tmp_path)
    monkeypatch.setattr(op, "OPTION_TABLE", tmp_path / "table.c")
    monkeypatch.setattr(op, "link", lambda build, out, mutant: stand_in(tmp_path, ""))
    assert op.main(["--list", "--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml")]) == ends
    assert ends or "not covered: g.a=on where it is not as the default: no controller" in capsys.readouterr().out


def test_the_sound_allowed_is_of_the_options_of_the_row():
    """Another option's dropped sound is no allowance."""
    runs = Runs(none=made(), draw=made(pictures="p1"), time=made(vblank=5), draw_time=made(vblank=5, pictures="p1", dropped=2), play=made(dropped=9))
    found = op.judge(runs, CHECKS, WAITS, {"g.draw": "on", "g.time": "on"}, ["r"], [{"g.draw": "on"}, {"g.time": "on"}, {"g.play": "on"}], free)
    assert [f for _, f in found] == ["2 sound frames dropped, 0 at most with fewer options"]


def test_what_is_taken_out_of_a_row():
    row = {"g.a": "on", "g.b": "y", "g.c": "on", "g.e": "10"}       # e needs c, c needs b
    assert op.without(row, {"g.a"}, ask) == {"g.b": "y", "g.c": "on", "g.e": "10"}
    assert op.without(row, {"g.b"}, ask) == row and op.without(row, {"g.b", "g.c", "g.e"}, ask) == {"g.a": "on"}
    assert op.drop(row, "g.c", ask) == {"g.a": "on", "g.b": "y"} and op.drop(row, "g.b", ask) == {"g.a": "on"}
    checks = {**{k: {"kind": "changes play"} for k in row}, "g.b": {"kind": "draws only"}}
    runs = type("R", (), {"routes": ROUTES, "get": lambda self, row, name: made(ram=str(len(row)))})()
    assert ("all", "GAP: g.b cannot be taken out, another option needs it, so it is not compared") in op.judge(runs, checks, WAITS, row, ["r"], [], ask)


def test_where_the_settings_file_keeps_an_option():
    source = '''rows = {
    [PC_OPT_A] = {.key = "g.a", TOGGLE},
    [PC_OPT_B] = {.key = "g.b",
        TOGGLE, .setting = "[x] y", .built = 1},
    [PC_OPT_C] = {.key = "g.c", TOGGLE, .game_byte = 4},
};
'''
    assert op.not_in_options(source, ["g.a", "g.b", "g.c"]) == {"g.b", "g.c"}
    for keys in (["g.a", "g.b"], ["g.b", "g.a", "g.c"], []):
        with pytest.raises(op.SetupError):
            op.not_in_options(source, keys)


def test_an_option_kept_elsewhere_is_set_by_the_command(tmp_path):
    runner = one_run(tmp_path, "")
    runner.by_command = {"g.a"}
    assert runner.get({"g.a": "on"}, "r")["found"] == []
    settings = (next(tmp_path.glob("work/run0/home/.config/mml-pc/config-2.0.ini"))).read_text()
    assert "g.a" not in settings and "--option g.a=on" in (tmp_path / "asked").read_text()


def test_what_is_heard_before_a_mark(tmp_path):
    path = tmp_path / "x.wav"
    with wave.open(str(path), "wb") as w:
        w.setparams((2, 2, 100, 0, "NONE", ""))
        w.writeframes(array("h", [0, 0] * 200 + [0, -900] * 100 + [0, 0] * 300).tobytes())     # heard in the third second of six
    passes = [{"cd": "1", "since": str(s), "vblank": str(100 + 10 * s)} for s in range(1, 7)]       # ten vblanks a second, the sound ends with the last
    assert op.heard(path, 10, passes, ["cd:1+1", "cd:1+2", "cd:1+3", "cd:1+4", "cd:9+9"]) == {"cd:1+1": False, "cd:1+2": False, "cd:1+3": True, "cd:1+4": False}
    with wave.open(str(path), "wb") as w:
        w.setparams((1, 2, 100, 0, "NONE", ""))
    with pytest.raises(ValueError):
        op.heard(path, 10, passes, ["cd:1+1"])


def test_the_games_clock_is_no_difference():
    a, b = bytes(16), bytes(12) + b"\1\1\1\1"
    runs = [{"end": {"parts": {"m": {n: x for n in ("game", "player")}}}} for x in (a, b)]
    assert op.parts_off(*runs, "m", "game", {}) == [] and len(op.parts_off(*runs, "m", "player", {})) == 4


def with_bytes(hashed, data, vblank=9):
    run = made(vblank=vblank, player=hashed)
    run["end"]["parts"] = {"cd:1+1": {"player": data}} if data is not None else {}
    return run


@pytest.mark.parametrize("data,left,says", [
    (b"\1\2\3", {}, "mark cd:1+1: 1 differ: player+0x1 05 -> 02"), (b"\1\2\3", {"player+0x1..0x1": "w"}, None),
    (b"\1\2\4", {"player+0x1..0x1": "w"}, "player+0x2 03 -> 04"), (b"\1\2\3", {"game+0x1..0x1": "w"}, "player+0x1"),
    (None, {"player+0x1..0x1": "w"}, "player a -> b"), (b"\1\2", {"player+0x1..0x1": "w"}, "player a -> b")])
def test_the_bytes_that_differ_are_named_and_only_the_listed_ones_left_out(data, left, says):
    """No bytes of a run, or another number of them: the whole record counts as different."""
    found = op.at_marks(with_bytes("b", data), with_bytes("a", b"\1\5\3"), ROUTES["r"], {**WAITS, **left})
    assert says in found[0] if says else found == []


@pytest.mark.parametrize("row", [[], ["draw"], ["time"]])
def test_a_route_that_is_not_where_it_says_is_found(monkeypatch, row):
    """The defaults too: a route that no longer comes to its door would compare nothing."""
    monkeypatch.setitem(ROUTES["r"], "marks", ["cd:1+1 area=2"])
    there = {"none": made(area="2"), "draw": made(area="2", pictures="p1"), "time": made(area="2", vblank=5)}
    assert judged(row, **there) == []
    assert any("area=1, but the route is there for area=2" in f for f in judged(row, **{k: {**r, "passes": [{**r["passes"][0], "area": "1"}]} for k, r in there.items()}))
    monkeypatch.setitem(ROUTES["r"], "marks", ["cd:5+5"])
    assert any("GAP: the mark cd:5+5 was not reached" in f for f in judged(row))


def test_a_run_that_breaks_is_a_gap(tmp_path):
    card = tmp_path / "card"
    card.write_bytes(bytes(128 * 1024))
    runner = op.Runner("no-such-program", "disc", tmp_path / "missing", {"r": {"press": "p", "marks": []}}, tmp_path, 1)
    assert runner.get({}, "r")["found"][0].startswith("GAP: the run stopped")


# --- one run and the card, with a stand-in for the program ------------------------------------------------------------------------------------------

STAND_IN = """#!{python}
import os, pathlib, random, sys, time, wave
mode, a = {mode!r}, sys.argv
if "--list-options" in a:
    print(chr(9).join(["g.a", "off|on", "off", "Game", "L", "now", "-"]))
    sys.exit(0)
if "no-disc.chd" in a:      # what can be used?
    print("no-disc.chd", file=sys.stderr)
    sys.exit(2)
home = pathlib.Path(os.environ["HOME"])
if "--save-card" in a:      # making the card
    for n in (1, 2):
        print("pc_game: saved X on card 1 at pass=1: result " + ("-1" if mode == "save" and n == 2 else "0"))
    if mode == "sanitizer":
        print("x.c:1:2: runtime error: shift", file=sys.stderr)
    if mode != "no card":
        pathlib.Path("build/pc/cards", a[a.index("--save-card") + 1]).write_bytes((bytes(128) + bytes([0x51]) + bytes(127) + bytes([0 if mode == "one save" else 0x51])).ljust(0x20000, bytes(1)))
    sys.exit(mode == "exit")
pathlib.Path({asked!r}).write_text(" ".join(a))
if mode == "slow":
    time.sleep(60)
data, config = home / ".local/share/mml-pc", home / ".config/mml-pc"
on = "g.a=on" in (config / "config-2.0.ini").read_text() or "g.a=on" in a
used = "on" if on and mode != "option" else "off"
ram = str(random.random()) if mode == "unsteady" else "2" if on and mode == "touches" else "1"
record = "O g.a " + ("on " if on else "off ") + used + chr(10) + "P pass=1 cd=0 since=0 vblank=1 pictures=0 ram=" + ram + chr(10)
record += "" if mode == "cut" else "E 1 2 " + ("0" if mode == "blind" else "1") + (" ff" if on else " fe") + chr(10)
if mode != "no record":
    pathlib.Path(os.environ["OPTIONPAIRS_LOG"]).write_text(record)
if mode != "no sound file":
    with wave.open(a[a.index("--audio-wav") + 1], "wb") as w:
        w.setparams((2, 2, 44100, 0, "NONE", ""))
        w.writeframes(bytes(400))
if mode != "no card":
    (data / "card1-2.0.mcd").write_bytes(bytes(9) if mode == "short card" else (bytes(128) + bytes([0x51 if mode != "saves" else 0])).ljust(0x20000, bytes(1)))
if mode == "old card":
    (data / "card1.mcd").write_bytes(b"x")
if mode == "old settings":
    (config / "config.ini").unlink()
if mode == "settings":
    (config / "config-2.0.ini").write_text("[options]" + chr(10) + "g.a=off" + chr(10))
if mode == "settings broken":
    (config / "config-2.0.ini").write_text("g.a")
if mode == "sanitizer":
    print("x.c:1:2: runtime error: shift")
if mode != "press":
    print("pc_game: press 1 cd:0+1 START down at pass=1")
if mode != "no sound":
    print("pc_game: audio: 100 frames over 9 ticks from tick 1 (2 vblanks); device 0 frames, " + ("3" if mode == "dropped" else "0") + " dropped; x cd_dropped 4")
if mode != "early":
    print("pc_game: frames 5 reached")
sys.exit(3 if mode == "exit" else 0)
"""


def stand_in(folder, mode):
    program = folder / "program"
    program.write_text(STAND_IN.format(python=sys.executable, mode=mode, asked=str(folder / "asked")))
    program.chmod(0o755)
    return program


def one_run(tmp_path, mode, routes=("r",)):
    (tmp_path / "p.press").write_text("cd:0+1 START\n")
    (tmp_path / "card").write_bytes(bytes(512))
    table = {}
    for n in routes:
        table[n] = {"press": tmp_path / "p.press", "presses": 1, "frames": 5, "marks": ["cd:0+0"], "card_files": 1, "after": routes[0] if table else None}
    (tmp_path / "work").mkdir()
    runner = op.Runner(stand_in(tmp_path, mode), "disc", tmp_path / "card", table, tmp_path / "work", 1)
    if mode == "slow":
        runner.timeout = 1
    return runner


@pytest.mark.parametrize("mode,says", [
    ("", None), ("exit", "exit status 3"), ("slow", "did not end in time"), ("early", "last pass was not reached"), ("sanitizer", "sanitizer: runtime error"),
    ("press", "1 of 1 presses never went down"), ("old card", "files of 1.0 changed"), ("old settings", "files of 1.0 changed"),
    ("settings", "not as it was written"), ("settings broken", "cannot be read back"), ("no sound", "GAP: no summary of the sound"),
    ("no record", "GAP: the record"), ("cut", "GAP: the record"), ("blind", "GAP: no picture"), ("option", "but the game has ('on', 'off')"),
    ("no sound file", "GAP: a result is missing"), ("no card", "GAP: a result is missing"), ("saves", "0 saves on the card, not 1"),
    ("short card", "GAP: a result is missing: card1-2.0.mcd is not a memory card")])
def test_one_thing_wrong_with_a_run(tmp_path, mode, says):
    found = one_run(tmp_path, mode).get({"g.a": "on"}, "r")["found"]
    assert any(says in f for f in found) if says else found == [], found


def test_dropped_sound_is_both_counts(tmp_path):
    assert one_run(tmp_path, "dropped").get({"g.a": "on"}, "r")["dropped"] == 7


def test_a_later_route_does_not_run_after_a_failure(tmp_path):
    runner = one_run(tmp_path, "exit", ("r", "s"))
    assert runner.get({"g.a": "on"}, "s")["found"] == ["GAP: not run, r before it failed"]


def test_a_run_is_used_again_only_for_the_same_row_route_and_turn(tmp_path):
    runner = one_run(tmp_path, "", ("r", "s"))
    runner.group["s"] = "s"
    first = runner.start({"g.a": "on"}, "r")
    assert runner.start({"g.a": "on"}, "r") is first
    others = [runner.start({"g.a": "off"}, "r"), runner.start({"g.a": "on", "g.b": "x"}, "r"), runner.start({"g.a": "on"}, "s"),
              runner.start({"g.a": "on"}, "r", again=True)]
    assert len({id(r) for r in [first, *others]}) == 5
    runner.pool.shutdown()


def test_an_answer_is_used_again_only_for_the_same_program_and_row(tmp_path):
    asked, programs = [], []
    for n in "ab":
        (tmp_path / n).mkdir()
        program = tmp_path / n / "program"
        program.write_text(f"#!/bin/sh\necho x >> {tmp_path / n / 'asked'}\necho no-disc.chd >&2\nexit 2\n")
        program.chmod(0o755)
        programs.append(program)
    for program, row in [(programs[0], {"g.a": "on"}), (programs[0], {"g.a": "on"}), (programs[0], {"g.a": "off"}), (programs[1], {"g.a": "on"})]:
        assert op.refusals(program, row) == {}
        asked.append(sum(len((tmp_path / n / "asked").read_text().split()) for n in "ab" if (tmp_path / n / "asked").exists()))
    assert asked == [1, 1, 2, 3]


@pytest.mark.parametrize("mode,good", [("", True), ("exit", False), ("save", False), ("one save", False), ("no card", False), ("sanitizer", False)])
def test_the_card_is_made_or_the_test_stops(tmp_path, monkeypatch, mode, good):
    (tmp_path / "build/pc/cards").mkdir(parents=True)
    monkeypatch.setattr(op, "ROOT", tmp_path)
    program = stand_in(tmp_path, mode)
    recipe = {"press": "p.press", "saves": "", "files": 2}
    if good:
        assert op.card_files(op.make_card(program, recipe, "disc", tmp_path)) == 2
    else:
        with pytest.raises((op.SetupError, OSError)):
            op.make_card(program, recipe, "disc", tmp_path)


@pytest.mark.parametrize("key,exit_status,ends", [("g.a", 0, 0), ("g.b", 0, 2), ("g.a", 1, 2), ("", 0, 2)])
def test_the_command_stops_when_the_program_or_an_entry_is_not_known(tmp_path, monkeypatch, capsys, key, exit_status, ends):
    """g.b has no entry in the checks file; an empty list, or one of a program that failed, is no list."""
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    program = tmp_path / "program"
    program.write_text(f"#!/bin/sh\n[ \"$1\" = --list-options ] || {{ echo no-disc.chd >&2; exit 2; }}\n"
                       f"[ -z '{key}' ] || printf '{key}\\toff|on\\toff\\tGame\\tL\\tnow\\t-\\n'\nexit {exit_status}\n")
    program.chmod(0o755)
    (tmp_path / "checks.yaml").write_text("version: 1\noptions: {g.a: {kind: draws only, why: x}}\n")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    monkeypatch.setattr(op, "link", lambda build, out, mutant: program)
    (tmp_path / "table.c").write_text(f'    [PC_OPT_A] = {{.key = "{key}"}},\n}};\n')
    monkeypatch.setattr(op, "OPTION_TABLE", tmp_path / "table.c")
    assert op.main(["--list", "--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml")]) == ends, capsys.readouterr()


@pytest.mark.parametrize("mode,only,ends,says", [
    ("", None, 0, "optionpairs: PASS: 2 rows over 1 routes, 0 failed"), ("touches", None, 1, "FAIL g.a=on | draws only"),
    ("unsteady", None, 1, "FAIL the defaults run twice are not the same: r: pass 1: ram"), ("exit", None, 2, "making the card"),
    ("early", None, 1, "last pass was not reached"), ("", "g.a=maybe", 2, "is no value of an option"), ("", "g.x=on", 2, "is no value of an option")])
def test_the_command_from_end_to_end(tmp_path, monkeypatch, capsys, mode, only, ends, says):
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    (tmp_path / "p.press").write_text("cd:1+1 START\n")
    (tmp_path / "r.yaml").write_text("version: 1\ncard: {press: p.press, saves: '', files: 2}\nwaits: {pass: x}\n"
                                     "routes: {r: {press: p.press, frames: 5, marks: ['cd:0+0 pass=1'], card_files: 1}}")
    (tmp_path / "checks.yaml").write_text("version: 1\noptions: {g.a: {kind: draws only, why: x}}\n")
    (tmp_path / "table.c").write_text('    [PC_OPT_A] = {.key = "g.a"},\n};\n')
    load = op.load_routes
    monkeypatch.setattr(op, "load_routes", lambda: load(tmp_path / "r.yaml", tmp_path))
    monkeypatch.setattr(op, "ROOT", tmp_path)
    monkeypatch.setattr(op, "OPTION_TABLE", tmp_path / "table.c")
    program = stand_in(tmp_path, mode)
    monkeypatch.setattr(op, "link", lambda build, out, mutant: program)
    args = ["--disc", str(tmp_path / "disc"), "--checks", str(tmp_path / "checks.yaml"), "--jobs", "2", *(["--only", only] if only else [])]
    code = op.main(args)
    said = capsys.readouterr()
    assert code == ends and says in said.out + said.err, said


@pytest.mark.parametrize("command,mutant", [("gcc a.o -o x", False), ("gcc $(pkg-config --static --libs sdl3) a.o", False),
                                            ("gcc $(pkg-config --static --libs sdl3) a.o -o x", True)])
def test_a_link_command_or_a_table_that_is_not_known_stops(tmp_path, monkeypatch, command, mutant):
    monkeypatch.setattr(op.subprocess, "check_output", lambda args, **_: command if args[0] == "ninja" else "-lSDL3")
    monkeypatch.setattr(op.subprocess, "run", lambda *a, **k: None)
    monkeypatch.setattr(op, "MUTANTS", ("PC_OPT_NONE",))
    with pytest.raises(op.SetupError):
        op.link("build/pc", tmp_path, mutant)


@pytest.mark.parametrize("bad", ["ninja", "pkg-config", "gcc -c", "gcc -o"])
def test_a_build_step_that_fails_stops_the_command(tmp_path, monkeypatch, capsys, bad):
    (tmp_path / "bin").mkdir()
    (tmp_path / "build/pc").mkdir(parents=True)
    for name in ("build/pc/pc_game", "disc"):
        (tmp_path / name).write_text("")
    for name, body in (("ninja", "echo 'gcc a.o $(pkg-config --static --libs sdl3) -o x'"), ("pkg-config", "echo -lx"), ("gcc", ":")):
        tool, _, flag = bad.partition(" ")
        fails = "exit 1" if not flag else 'case " $* " in *" -c "*) exit %d;; *) exit %d;; esac' % ((1, 0) if flag == "-c" else (0, 1))
        (tmp_path / "bin" / name).write_text(f"#!/bin/sh\n{body}\n{fails if name == tool else ''}\n")
        (tmp_path / "bin" / name).chmod(0o755)
    monkeypatch.setenv("PATH", str(tmp_path / "bin"), prepend=":")
    monkeypatch.setattr(op, "ROOT", tmp_path)
    assert op.main(["--list", "--disc", str(tmp_path / "disc")]) == 2
    said = capsys.readouterr().err
    assert f"'{bad.split()[0]}'" in said and "returned non-zero exit status 1" in said


def test_the_tests_of_an_option_that_changes_play(tmp_path):
    test = tmp_path / "test_x.py"
    test.write_text("import pytest\ndef test_good(): pass\ndef test_bad(): assert 0\ndef test_not_run(): pytest.skip('x')\n")
    assert op.named_tests([f"{test}::test_good"]) == []
    assert len(op.named_tests([f"{test}::{n}" for n in ("test_bad", "test_not_run", "test_none")])) == 3


def test_the_shortest_set(monkeypatch):
    bad = {"g.b": "y", "g.c": "on"}
    monkeypatch.setattr(op, "judge", lambda runner, checks, waits, row, names, singles, ask: [("r", "x")] if bad.items() <= row.items() else [])
    assert op.shortest(None, {}, {}, {**bad, "g.a": "on"}, ["r"], [], ask)[0] == bad
    monkeypatch.setattr(op, "judge", lambda *a: [])
    assert op.shortest(None, {}, {}, bad, ["r"], [], ask) == (bad, [])
    assert op.shortest(None, {}, {}, {f"g.{i}": "on" for i in range(7)}, ["r"], [], free) == (None, [])       # more than SHRINK sets


@pytest.mark.skipif(not (ROOT / "build/pc/pc_game").is_file() or not (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file(),
                    reason="needs build/pc/pc_game and the disc image")
def test_wrong_options_are_found():
    subprocess.run(["ninja", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)      # not an old one
    p = subprocess.run([sys.executable, "tools/pc/optionpairs.py", "--mutant", "--routes", "start",
                        "--only", "game.mash_text=on", "game.save_anywhere=on", "game.skip_cutscenes=on",
                        "game.save_anywhere=on,game.skip_cutscenes=on,game.fast_loading=on"], cwd=ROOT, capture_output=True, text=True, timeout=1800)
    out = p.stdout
    assert p.returncode == 1, out + p.stderr
    assert "FAIL game.mash_text=on" in out and "pass 1200: ram" in out
    for alone in ("game.save_anywhere=on", "game.skip_cutscenes=on"):      # alone they do nothing at all, which is all that is said of them
        assert out.partition(f"FAIL {alone} |")[2].splitlines()[1].endswith(f"so nothing shows that {alone[:-3]} ran")
    assert "shortest set that fails: game.save_anywhere=on game.skip_cutscenes=on\n" in out
