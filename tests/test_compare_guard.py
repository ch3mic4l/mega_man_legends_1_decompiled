"""tools/pc/compare_guard.py: one planted fault for each refusal, and the nearest pair that has to go through."""
import os
from pathlib import Path
import random
import re

import pytest

from tools.pc.compare_guard import FALLBACK, Guard, Refused, Side, Started

ROOT = Path(__file__).resolve().parents[1]
MEANT = dict(same_program="the option differs", same_output="equal is right", acted="^acted$")


@pytest.fixture
def make(tmp_path):
    """make(name, ...): a good side, but for the changes; every side has a program and an output of its own."""
    def one(name, data=(1, 2, 3), code=None, before=None, write=True, **changes):
        program, output = tmp_path / f"{name}.exe", tmp_path / f"{name}.out"
        program.write_text(code or name)
        if before:
            before(output)
        began = Started(output)
        if write:
            output.write_text("written")
        return Side(**{**dict(name=name, data=list(data) if isinstance(data, tuple) else data, expect=len(data or ()), program=program, how=(name,), log="acted" if name == "new" else "ran",
                              output=output, began=began), **changes})
    return one


def refused(a, b, says, **meant):
    guard = Guard("t", "rows")
    with pytest.raises(Refused, match=says):
        guard.pair("p", a, b, **meant)
    with pytest.raises(Refused, match="nothing was compared: p"):       # and what was refused does not count
        guard.done(["p"])


def test_a_whole_pair_is_counted(make):
    guard = Guard("tool", "rows")
    guard.pair("p", make("old"), make("new", (1, 2, 4)))
    guard.pair("q", make("old"), make("new", (1, 2, 4), code="old"), same_program="the option differs")
    guard.pair("r", make("old"), make("new", code="old"), **MEANT)
    guard.pair("s", make("old"), make("new"), same_output="equal is right")
    assert guard.done("pqrs") == "tool: compared 12 rows in 4 pairs"
    guard.only("q", 1)
    with pytest.raises(Refused, match="unrequested"):
        guard.done("pq")
    with pytest.raises(Refused, match="duplicate"):
        guard.done("pqrss")
    assert guard.done("pqrs") == "tool: compared 10 rows in 4 pairs"


@pytest.mark.parametrize("side", ["old", "new"])
@pytest.mark.parametrize("changes, says", [
    (dict(data=None), "is missing or empty"),
    (dict(data=()), "is missing or empty"),
    (dict(data=b""), "is missing or empty"),
    (dict(expect=4), "has 3 rows of 4"),
    (dict(expect=None), "nothing says how long"),
    (dict(end=(99, 100)), "ended at 99, not at 100"),
    (dict(end=(None, 100)), "ended at None"),
    (dict(data=(7, 7, 7)), "is one value throughout"),
    (dict(data=bytes(9)), "is one value throughout"),
    (dict(program=None), "no program was named"),
    (dict(program=Path("/nowhere/game")), "no program /nowhere/game"),
    (dict(output=None), "no output file was named"),
    (dict(began=None), "no time its run began"),
    (dict(log=None), "no log"),
    (dict(log=""), "no log"),
    (dict(renderer="vulkan"), "does not name the renderer vulkan"),
    (dict(renderer="vulkan", log="pc_game: renderer=vulkanish"), "does not name the renderer vulkan"),
])
def test_what_is_wrong_with_one_side_is_refused_by_its_name(make, side, changes, says):
    sides = {name: make(name, **(changes if name == side else {"data": (4, 5, 6)})) for name in ("old", "new")}
    refused(*sides.values(), f"the {side} side.*{says}")


def test_different_lengths_and_sizes(make):
    refused(make("old"), make("new", (1, 2)), "the old side has 3 rows, the new side 2")
    refused(make("old", (1, 2)), make("new"), "the old side has 2 rows, the new side 3")
    pixels = bytes(range(24))
    refused(make("old", pixels, size=(4, 2)), make("new", pixels[::-1], size=(2, 4)), r"the old side is \(4, 2\), the new side \(2, 4\)")
    refused(make("old", pixels, size=(4, 2)), make("new", pixels[::-1]), "the new side None")
    refused(make("old", pixels, size=(5, 2)), make("new", pixels), "the old side: 24 bytes are no picture of 5x2")
    refused(make("old", b"\1\2\3" * 8, size=(4, 2)), make("new", pixels, size=(4, 2)), "the old side is one value throughout")
    guard = Guard("t", "bytes")
    guard.pair("p", make("old", pixels, size=(4, 2)), make("new", pixels[::-1], size=(4, 2)))
    guard.pair("black", make("old", bytes(24), size=(4, 2)), make("new", pixels, size=(4, 2)), blank="the scene is dark")
    assert guard.done(["p", "black"]) == "t: compared 48 bytes in 2 pairs"


def test_the_same_program_or_output_on_both_sides(make):
    """By contents: a copy at another path is the same program."""
    other = make("new", (1, 2, 4), code="old")
    refused(make("old"), other, "the new side ran the same program as the old side")
    refused(make("old"), make("new"), "the new side is the same as the old side")
    refused(make("old", how=("--x",)), make("new", (1, 2, 4), code="old", how=("--x",)), "the same run as the old side: --x", same_program="yes")
    refused(make("old", how=()), make("new", (1, 2, 4), code="old", how=()), "no argument differs", same_program="yes")
    refused(make("old"), make("new", code="old"), "nothing shows that new did anything", same_program="yes", same_output="yes")
    refused(make("old"), make("new", (1, 2, 4), code="old"), "nothing shows that", same_program="yes", same_output="yes")
    refused(make("old"), make("new", code="old", log="ran"), "has to be in the log of the new side", **MEANT)
    refused(make("old", log="acted"), make("new", code="old"), "and not of the old side", **MEANT)


def test_an_output_older_than_its_run(make):
    late = dict(same_output="yes")

    def leave(path):
        path.write_text("an earlier run")

    def gone(path):
        path.unlink(missing_ok=True)

    refused(make("old"), make("new", before=leave, write=False), "the new side: new.out is older than the run", **late)
    refused(make("old", before=leave, write=False), make("new"), "the old side: old.out is older than the run", **late)
    refused(make("old"), make("new", before=gone, write=False), "the new side: new.out is missing", **late)
    copied = make("new", before=leave)
    os.utime(copied.output, (1, 1))                                     # an old file put in its place, with its old time
    refused(make("old"), copied, "older than the run", **late)
    refused(make("old"), make("new", output=ROOT / "Makefile"), "nobody looked at Makefile before the run", **late)
    Guard("t", "rows").pair("p", make("old", before=leave), make("new", before=leave), **late)     # written over: this run's own


def test_a_run_shorter_than_a_step_of_the_clock(tmp_path):
    """Written, looked at and written again at once, with the same length: this run's own, every time; left alone: never."""
    path = tmp_path / "out"
    for i in range(200):
        path.write_text("same")
        began = Started(path)
        with pytest.raises(Refused, match="older than the run"):
            began.fresh("on", path)
        path.write_text("same")
        began.fresh("on", path)


def test_an_old_output_with_a_time_in_the_future(tmp_path):
    (tmp_path / "out").write_text("old")
    os.utime(tmp_path / "out", (4e9, 4e9))
    with pytest.raises(Refused, match="out has a time in the future"):
        Started(tmp_path / "out")


def test_one_file_that_both_runs_wrote(make, tmp_path):
    """Both sides read what the second run left; also through a link."""
    old = make("old")
    refused(old, make("new", output=old.output, began=old.began), "the new side wrote the same file as the old side: old.out", same_output="yes")
    (tmp_path / "link").symlink_to(old.output)
    began = Started(tmp_path / "link")
    old.output.write_text("again")
    refused(old, make("new", output=tmp_path / "link", began=began), "the new side wrote the same file as the old side: link", same_output="yes")


def test_a_folder_the_run_makes_holds_nothing_old(tmp_path):
    began = Started(tmp_path / "made/out")
    with pytest.raises(Refused, match="out is missing"):
        began.fresh("on", tmp_path / "made/out")
    (tmp_path / "made").mkdir()
    (tmp_path / "made/out").write_text("x")
    began.fresh("on", tmp_path / "made/out")


def test_a_reference_nobody_ran_here(make):
    guard = Guard("t", "rows")
    guard.pair("p", Side("recorded", [1, 2, 4], given="the console's own", expect=3), make("new"))
    assert guard.done("p") == "t: compared 3 rows in 1 pairs"
    guard.pair("q", Side("recorded", [1, 2, 4], given="the console's own", end=(3, 3)), make("new"))
    assert guard.done(["p", "q"]) == "t: compared 6 rows in 2 pairs"
    refused(Side("recorded", [1, 2, 4], given="the console's own"), make("new"), "the recorded side: nothing says how long")
    refused(Side("recorded", [1, 2], given="the console's own", expect=3), make("new", (1, 2)), "the recorded side has 2 rows of 3")
    refused(Side("recorded", [], given="the console's own", expect=3), make("new"), "the recorded side is missing or empty")


def test_nothing_compared_is_refused(make):
    guard = Guard("t", "rows")
    with pytest.raises(Refused, match="nothing was compared: no pair was asked for"):
        guard.done([])
    guard.pair("p", make("old"), make("new", (1, 2, 4)))
    with pytest.raises(Refused, match="nothing was compared: q"):
        guard.done(["p", "q"])
    with pytest.raises(Refused, match="p: compared twice"):
        guard.pair("p", make("old"), make("new", (1, 2, 4)))
    for bad in (-1, -100, True, False, 1.5, "1"):
        with pytest.raises(Refused, match="non-negative integer"):
            guard.only("p", bad)
    with pytest.raises(Refused, match="missing: was not compared"):
        guard.only("missing", 1)
    guard.only("p", 1)
    assert guard.done(["p"]) == "t: compared 1 rows in 1 pairs"
    guard.only("p", 0)
    with pytest.raises(Refused, match="nothing was compared: p"):
        guard.done(["p"])
    guard.count["p"] = -1
    with pytest.raises(Refused, match="nothing was compared: p"):
        guard.done(["p"])


# What the game says that is no lesser picture or sound: the window's place, a scene's skip, a recorder's end, words for a player.
NOT_A_FALLBACK = ("fullscreen unavailable", "using the primary display", "stopped at a menu", "logging stopped", "stopped by a write error",
                  "invalid %s; using default")
WORDS = re.compile(r"; using |, using |unavailable|has no effect|refused frames|(cannot (open|start) the audio)|Vulkan stopped|staying |fallbacks=")


def said():
    """Every string of src/pc printed or handed on as a message that has one of WORDS, with its adjoining strings and made-up values."""
    out = []
    for path in sorted((ROOT / "src/pc").rglob("*.c")):
        if "functest" in path.parts or "selftest" in path.parts:
            continue
        for m in re.finditer(r'(?:fprintf|printf|set_err|snprintf)\s*\([^;"]*((?:"(?:[^"\\\n]|\\.)*"\s*)+)', path.read_text()):
            text = "".join(re.findall(r'"((?:[^"\\\n]|\\.)*)"', m[1]))
            if WORDS.search(text):
                out.append((path.name, text))
    return out


def test_every_fallback_line_of_the_source_is_in_the_list(make):
    found = said()
    lines = [(name, re.sub(r"%-?[\d.]*[a-z]", "1", text)) for name, text in found if not any(n in text for n in NOT_A_FALLBACK)]
    assert {name for name, _ in lines} >= {"renderer_opt.c", "gpu_select.c", "video.c", "present.c", "render_scale.c", "pc_main.c", "audio.c"}
    for pattern in FALLBACK:
        assert any(re.search(pattern, line) for _, line in lines), f"nothing in src/pc says {pattern}"
    for name, line in lines:
        assert any(re.search(pattern, line) for pattern in FALLBACK), f"{name}: {line}"
        for side in ("old", "new"):
            sides = [make(n, d, log=f"start\n{line}\nend" if n == side else "ran") for n, d in (("old", (1, 2, 3)), ("new", (1, 2, 4)))]
            refused(*sides, f"the {side} side fell back: ")


def test_lines_of_a_good_run_are_no_fallback(make):
    log = ("pc_game: renderer=vulkan (llvmpipe)\npc_game: video=dummy renderer=vulkan (llvmpipe)\n"
           "gpu_select: renderer=vulkan (llvmpipe) frames=10 commands=20 fallbacks=0\npc_game: audio: 10 frames, 0 dropped\n")
    Guard("t", "rows").pair("p", make("old", log=log, renderer="vulkan"), make("new", (1, 2, 4), log=log, renderer="vulkan"))


def test_random_faults_are_never_counted(make):
    """2,000 pairs with up to three faults at once (seed 20): counted exactly when there is none."""
    rng = random.Random(20)
    faults = [dict(data=()), dict(data=(1, 2)), dict(data=(5, 5, 5)), dict(log=""), dict(log="pc_game: FSR 1 unavailable at 9x9, using Filter"),
              dict(program=None), dict(began=None), dict(expect=9), dict(expect=None), dict(end=(1, 2)), dict(size=(2, 1))]
    counted = 0

    def clear(path):                                    # no old file, no wait for the clock
        path.unlink(missing_ok=True)

    for i in range(2000):
        plan = {"old": {}, "new": {}}
        for _ in range(rng.choice((0, 0, 1, 2, 3))):
            plan[rng.choice(("old", "new"))].update(rng.choice(faults))
        guard = Guard("t", "rows")
        try:
            guard.pair("p", make("old", before=clear, **plan["old"]), make("new", before=clear, **{"data": (1, 2, 4), **plan["new"]}))
        except Refused:
            assert plan["old"] or plan["new"], i
        else:
            counted += 1
            assert not any(plan.values()), (i, plan)
    assert 500 < counted < 1100


def finish(**changes):
    from tools.pc.compare_guard import verdict
    options = dict(requested=[("a", 2), ("b", 1)], observed=[("a", 2), ("b", 1)],
                   children=[("run", 0), ("control", 1)], exits=[("run", 0), ("control", 1)], summary="complete", began=None)
    verdict("tool", **{**options, **changes})


def test_verdict_requires_began_keyword(capsys):
    from tools.pc.compare_guard import verdict
    with pytest.raises(TypeError, match="began"):
        verdict("tool", [("a", 1)], [("a", 1)], children=[("run", 0)], exits=[("run", 0)], summary="stale")
    assert not capsys.readouterr().out
    verdict("tool", [("a", 1)], [("a", 1)], children=[("run", 0)], exits=[("run", 0)], summary="in-memory", began=None)
    assert capsys.readouterr().out == "tool: PASS in-memory\n"


@pytest.mark.parametrize("change,why", [
    (dict(requested=[], observed=[]), "no rows"),
    (dict(requested=[("a", 2)] * 2), "duplicate row"),
    (dict(observed=[("a", 2)]), "missing row b"),
    (dict(observed=[("a", 2)] * 2), "duplicate row a"),
    (dict(observed=[("a", 2), ("x", 1)]), "unrequested row x"),
    (dict(observed=[("a", 1), ("b", 1)]), "got 1, expected 2"),
    (dict(observed=[("a", 3), ("b", 1)]), "got 3, expected 2"),
    (dict(observed=[("b", 1), ("a", 2)]), "rows out of order"),
    (dict(observed=[("", 1)]), "missing row name"),
    (dict(observed=[("a", 0)]), "invalid value"),
    (dict(observed=[("a", True)]), "invalid value"),
    (dict(exits=[]), "missing child"),
    (dict(exits=[("run", 0)] * 2), "duplicate child"),
    (dict(exits=[("other", 0)]), "unrequested child"),
    (dict(exits=[("control", 1), ("run", 0)]), "children out of order"),
    (dict(exits=[("run", 1), ("control", 1)]), "got 1, expected 0"),
    (dict(exits=[("run", 0), ("control", 0)]), "got 0, expected 1"),
    (dict(exits=[("run", None)]), "invalid value"),
    (dict(exits=[("run", False)]), "invalid value"),
    (dict(began=Started()), "no outputs named"),
])
def test_verdict_refuses(change, why, capsys):
    with pytest.raises(Refused, match=why) as error:
        finish(**change)
    assert not capsys.readouterr().out
    print(error.value)


def test_verdict_checks_every_file_before_printing(tmp_path, capsys):
    first, second = tmp_path / "a", tmp_path / "new/b"
    began = Started(first, second)
    first.write_text("new")
    second.parent.mkdir()
    for state in ("missing", "nonempty", "older"):
        if state == "nonempty":
            second.touch()
        if state == "older":
            second.write_text("old")
            os.utime(second, (1, 1))
        with pytest.raises(Refused, match=state):
            finish(began=began)
        assert not capsys.readouterr().out
    second.write_text("new")
    finish(began=began)
    assert capsys.readouterr().out == "tool: PASS complete\n"
