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


def px(*values):
    return b"".join(bytes(v) for v in values)


A, B, C = (10, 20, 30), (40, 50, 60), (70, 80, 90)


def test_kept_or_wrong_names_each_differing_pixel():
    """After a change of scale a pixel may differ from the new scale's run only as what the game has not drawn again. One case
    per input the rule reads, each the nearest one that must be refused."""
    # equal windows: nothing to say
    assert sp.kept_or_wrong(px(A, B), px(A, B), px(C, C), px(A, B), px(C, C)) == (0, 0)
    # pixel 1 is the old scale's enlarged pixel, and neither run has drawn there since the change: kept
    assert sp.kept_or_wrong(px(A, C), px(A, B), px(A, C), px(A, B), px(A, C)) == (0 + 1, 0)
    # ... a third value (neither run's): wrong
    assert sp.kept_or_wrong(px(A, (70, 80, 91)), px(A, B), px(A, C), px(A, B), px(A, C)) == (0, 1)
    # ... the new scale's run has drawn there since the change: the game drew, and the change run did not follow
    assert sp.kept_or_wrong(px(A, C), px(A, B), px(A, C), px(A, (40, 50, 61)), px(A, C)) == (0, 1)
    # ... the old scale's run has drawn there since the change
    assert sp.kept_or_wrong(px(A, C), px(A, B), px(A, C), px(A, B), px(A, (70, 80, 91))) == (0, 1)
    # both kinds in one window are counted apart
    assert sp.kept_or_wrong(px(C, A, A), px(B, B, A), px(C, C, A), px(B, B, A), px(C, C, A)) == (1, 1)


def test_kept_or_wrong_refuses_windows_of_two_sizes():
    import pytest
    with pytest.raises(sp.Problem):
        sp.kept_or_wrong(px(A, B), px(A), px(A, B), px(A, B), px(A, B))


def test_the_second_moments_file_and_its_input():
    """config/pc_scale_play_moments.yaml: every moment has its card or the run from power-on, the card is a release card of the
    manifest with a press script, and --press-file is that run's input (and refused beside a `press:` list)."""
    import pytest
    import yaml
    rf = sp.rf
    f = ROOT / "config/pc_scale_play_moments.yaml"
    listed = rf.load_moments(str(f))
    cards = rf.load_cards(str(f), listed)
    groups = dict(rf.card_groups(listed))
    assert set(groups) == {None, "junk-shop"} and len(groups[None]) == 4 and len(groups["junk-shop"]) == 6
    manifest = yaml.safe_load((ROOT / "config/release_milestones.yaml").read_text())["milestones"]
    ids = {e["id"] for e in manifest}
    assert cards["junk-shop"]["release_card"] in ids
    script = (ROOT / cards["junk-shop"]["run_press_file"]).read_text()
    assert len(cards["junk-shop"]["press"]) == sum(1 for ln in script.splitlines() if ln.strip() and not ln.startswith("#"))
    # the moments lie inside the route: after its first press of the game proper, before its last
    passes = [int(p["spec"][5:]) for p in cards["junk-shop"]["press"] if p["spec"].startswith("pass:")]
    assert all(min(passes) < int(m["spec"][5:]) < max(passes) for m in groups["junk-shop"])
    death = "config/pc_play_death.press"
    presses = sp.power_on_presses(str(f), death)
    lines = [ln for ln in (ROOT / death).read_text().splitlines() if ln.strip() and not ln.startswith("#")]
    assert len(presses) == len(lines) and presses[0]["spec"] == lines[0].split()[0]
    route, = [e for e in manifest if e.get("press_file") == death]     # the release entry of that route: its frame bound
    assert all(int(m["spec"][5:]) < route["frames"] for m in groups[None])
    assert sp.power_on_presses(str(f), None) == []
    with pytest.raises(rf.SetupError, match="one input"):
        sp.power_on_presses(str(rf.MOMENTS_FILE), death)
    with pytest.raises(rf.SetupError):
        sp.power_on_presses(str(f), "config/no_such_file.press")


def test_the_shown_plan_fits_one_run():
    """The window's pictures of one run: the program's own bound (read from its header, not from the tool), the tool's copy of
    it, and the default plan of every committed group under it. Seven changes at ten offsets were 70 and every shown run was
    refused at its command line."""
    import re
    import pytest
    bound = int(re.search(r"#define PC_FRONTEND_MAX_DUMPS (\d+)", (ROOT / "src/pc/game/frontend.h").read_text()).group(1))
    assert sp.MAX_DUMPS == bound
    default = int(re.search(r'"--changes", type=int, default=(\d+)', (ROOT / "tools/pc/scale_play.py").read_text()).group(1))
    for file in (sp.rf.MOMENTS_FILE, ROOT / "config/pc_scale_play_moments.yaml"):
        for card, ms in sp.rf.card_groups(sp.rf.load_moments(str(file))):
            assert default * len(sp.OFFSETS) + len(ms) <= bound, (file, card)
    sp.check_dumps("g", list(range(bound)))
    with pytest.raises(sp.Problem, match=f"{bound + 1} pictures of the window, pc_game writes at most {bound}"):
        sp.check_dumps("g", list(range(bound + 1)))
    assert default * 10 > bound      # the plan that failed: ten offsets a change
