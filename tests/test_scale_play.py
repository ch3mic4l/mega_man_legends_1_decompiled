"""tools/pc/scale_play.py: the reading of a run's pass trace (no game, no Vulkan). A trace that is not whole must be named as
such: a trace line cut in two by another line of the log was once counted as a pass that differed."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import scale_play as sp  # noqa: E402


def trace(passes, scale=1):
    return "".join(f"pc_game: pass {p} ram={p * 0x9E3779B97F4A7C15 % 2 ** 64:016x} scale={scale}\n" for p in passes)


def test_a_whole_trace():
    rows, scales, wrong = sp.pass_rows("pc_game: video=offscreen\n" + trace(range(300)) + trace(range(300, 600), 4))
    assert [p for p, _ in rows] == list(range(600)) and scales == [1, 4] and wrong == []


def test_a_line_cut_in_two_is_named():
    whole = trace(range(300))
    at = whole.index("pc_game: pass 200 ") + 30       # inside the line of pass 200
    cut = whole[:at] + "pc_game: scale 2 from vblank 400\n" + whole[at:]
    rows, _, wrong = sp.pass_rows(cut)
    assert len(rows) == 299 and wrong == ["1 of 300 trace lines cannot be read"]
    # and what the comparison alone made of it: a pass that "differs", which is why the trace is judged first
    assert sp.first_differing_pass(sp.pass_rows(whole)[0], rows) is not None


def test_passes_out_of_order_are_named():
    _, _, wrong = sp.pass_rows(trace([0, 1, 2, 2, 3]))
    assert wrong == ["the trace's passes are out of order: pass 2 follows pass 2"]


def test_a_trace_problem_fails_the_definition():
    class Run:
        def __init__(self, name, text):
            self.name, self.chain, self.sound = name, None, None
            self.passes, self.scales, self.trace_wrong = sp.pass_rows(text)

    whole = trace(range(300))
    at = whole.index("pc_game: pass 299 ") + 30       # the last line: the lists are then equal as far as the shorter goes
    problems, _ = sp.judge_definition(Run("off", whole), Run("change", whole[:at] + "x\n" + whole[at:]))
    assert "change: 1 of 300 trace lines cannot be read" in problems


def test_random_presses_are_a_press_script():
    """The twins part's random input is written as a press file: every press must pass the script's own grammar and come back the
    same (the chord was once joined letter by letter, and the first twin run stopped at `not a pad button`)."""
    import random
    import pressscript
    presses = sp.random_presses(random.Random("town-11"), 6861, 1200)
    assert len(presses) > 20 and any("+" in p["button"] for p in presses)
    assert all(set(p["button"].split("+")) <= set(pressscript.BUTTONS) for p in presses)
    assert pressscript.parse_script(pressscript.format_script(presses, min_hold=1), min_hold=1) == presses
    assert presses[0]["spec"] == "pass:6861" and all(6861 <= int(p["spec"][5:]) < 6861 + 1200 for p in presses)
