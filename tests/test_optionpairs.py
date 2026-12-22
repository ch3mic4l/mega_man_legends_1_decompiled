"""tools/pc/optionpairs.py without the game: the option list, what can be used, the pairs, and that nothing it cannot see passes as clean. The
runs of the real program are `make pc-options-test`; its wrong options are test_wrong_options_are_found (skipped without the disc and build)."""
import itertools
from pathlib import Path
import subprocess
import sys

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
    "version: 1\noptions: {g.a: {kind: draws only, why: x, quiet: 1}}"])
def test_a_checks_file_that_is_not_sure_stops(tmp_path, text):
    path = tmp_path / "c.yaml"
    path.write_text(text)
    with pytest.raises(op.SetupError):
        op.load_checks(path)


def test_a_route_with_a_pass_moment_stops(tmp_path):
    (tmp_path / "p.press").write_text("pass:5 START\n")
    (tmp_path / "r.yaml").write_text("version: 1\ncard: {}\nwaits: {}\nroutes: {a: {press: p.press, frames: 9, marks: ['cd:1+1']}}")
    with pytest.raises(op.SetupError, match="cd:N"):
        op.load_routes(tmp_path / "r.yaml", tmp_path)


RECORD = "O g.a off off\nP pass=1 cd=0 since=0 ram=1\nP pass=2 cd=1 since=1 ram=2\nE 2 9 3 abc\n"


def test_a_record_is_whole_or_refused():
    options, passes, end = op.parse_record(RECORD)
    assert options == {"g.a": ("off", "off")} and [p["ram"] for p in passes] == ["1", "2"] and end["pictures"] == 3
    lines = RECORD.splitlines(keepends=True)
    for bad in ("", "".join(lines[:-1]), "".join(lines[1:]), "".join([lines[0], *lines[2:]]), RECORD + "x\n", RECORD.replace("E 2", "E 3"),
                "".join([lines[0], lines[2], lines[1], lines[3]]), RECORD.replace("P pass=2", "Q pass=2"), lines[0] + "E 0 0 0 x\n"):
        with pytest.raises((ValueError, KeyError)):
            op.parse_record(bad)


# --- the judging, on made-up runs ---------------------------------------------------------------------------------------------------------------

ROUTES = {"r": {"marks": ["cd:1+1"], "unequal": {"rng": "why"}}}
WAITS = {"pass": "w", "vblank": "w"}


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
                                   {f"g.{k}": "on" for k in row}, ["r"], [{f"g.{s}": "on"} for s in singles])]


def test_what_holds_is_clean():
    assert judged([]) == judged(["draw"]) == judged(["time"]) == []
    assert judged(["draw", "time"], ["draw", "time"], draw_time=made(vblank=5, pictures="p1")) == []


@pytest.mark.parametrize("row,runs,says", [
    (["draw"], {"draw": made(ram="8", pictures="p1")}, "pass 1: ram 7 -> 8"),
    (["draw"], {"draw": made(vblank=8, pictures="p1")}, "vblank"),
    (["draw"], {"draw": made(wav="v", pictures="p1")}, "sound"),
    (["draw"], {"draw": made(card="d", pictures="p1")}, "memory card"),
    (["draw"], {"draw": made()}, "changed no picture"),
    (["draw"], {"none": {"found": ["x"], "passes": None}}, "nothing to compare"),
    (["time"], {"time": made(ram="8", vblank=5)}, "mark cd:1+1: ram"),
    (["time"], {"time": made(vblank=5, cd="2")}, "was not reached with the options"),
    (["time"], {"none": made(cd="2"), "time": made(vblank=5)}, "was not reached without"),
    (["time"], {"time": made()}, "nothing shows that the options ran"),
    (["time"], {"time": made(vblank=5, found=["exit status 1"])}, "exit status 1"),
    (["draw", "time"], {"draw_time": made(vblank=5)}, "changed no picture"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", rng="2")}, "not as without its drawing options"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=4), "draw": made(dropped=3)}, None),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1", dropped=4), "time": made(vblank=5, dropped=1)}, "4 sound frames dropped, 1 at"),
    (["draw", "time"], {"draw_time": made(vblank=5, pictures="p1"), "draw": {"found": ["x"], "passes": None}}, "no count of dropped sound"),
])
def test_what_does_not_hold_is_found(row, runs, says):
    found = judged(row, ["draw", "time"] if len(row) > 1 else [], **runs)
    assert any(says in f for f in found) if says else found == []


def test_a_run_that_breaks_is_a_gap(tmp_path):
    card = tmp_path / "card"
    card.write_bytes(bytes(128 * 1024))
    runner = op.Runner("no-such-program", "disc", tmp_path / "missing", {"r": {"press": "p", "marks": []}}, tmp_path, 1)
    assert runner.get({}, "r")["found"][0].startswith("GAP: the run stopped")


def test_the_tests_of_an_option_that_changes_play(tmp_path):
    test = tmp_path / "test_x.py"
    test.write_text("import pytest\ndef test_good(): pass\ndef test_bad(): assert 0\ndef test_not_run(): pytest.skip('x')\n")
    assert op.named_tests([f"{test}::test_good"]) == []
    assert len(op.named_tests([f"{test}::{n}" for n in ("test_bad", "test_not_run", "test_none")])) == 3


def test_the_shortest_set(monkeypatch):
    bad = {"g.b": "y", "g.c": "on"}
    monkeypatch.setattr(op, "judge", lambda runner, checks, waits, row, names, singles: [("r", "x")] if bad.items() <= row.items() else [])
    assert op.shortest(None, {}, {}, {**bad, "g.a": "on"}, ["r"], [], ask)[0] == bad
    monkeypatch.setattr(op, "judge", lambda *a: [])
    assert op.shortest(None, {}, {}, bad, ["r"], [], ask) == (bad, [])


@pytest.mark.skipif(not (ROOT / "build/pc/pc_game").is_file() or not (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file(),
                    reason="needs build/pc/pc_game and the disc image")
def test_wrong_options_are_found():
    p = subprocess.run([sys.executable, "tools/pc/optionpairs.py", "--mutant", "--routes", "start",
                        "--only", "game.mash_text=on", "game.save_anywhere=on", "game.skip_cutscenes=on",
                        "game.save_anywhere=on,game.skip_cutscenes=on,game.fast_loading=on"], cwd=ROOT, capture_output=True, text=True, timeout=1800)
    out = p.stdout
    assert p.returncode == 1, out + p.stderr
    assert "FAIL game.mash_text=on" in out and "pass 1200: ram" in out
    for alone in ("game.save_anywhere=on", "game.skip_cutscenes=on"):      # alone they do nothing at all, which is all that is said of them
        assert out.partition(f"FAIL {alone} |")[2].splitlines()[1].endswith("so nothing shows that the options ran")
    assert "shortest set that fails: game.save_anywhere=on game.skip_cutscenes=on\n" in out
