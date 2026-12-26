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


def test_a_pass_that_both_traces_lack_is_named():
    """The two lists are then equal: only the numbers themselves show it. In the middle, and at the start (the first pass is 1)."""
    for passes, said in (([p for p in range(1, 300) if p not in (150, 151)], "150 to 151"), (range(3, 300), "1 to 2")):
        rows, _, wrong = sp.pass_rows(trace(passes))
        assert sp.first_differing_pass(rows, list(rows)) is None and wrong == [f"the trace has no line for the passes {said}"]
    assert sp.pass_rows(trace(range(1, 300)))[2] == []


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


def test_the_screens_file_and_its_input():
    """config/pc_scale_play_screens.yaml: the map and the options page in the run from power-on, the save screen on the route of the
    release entry support-save2, each moment inside its route."""
    import yaml
    rf = sp.rf
    f = ROOT / "config/pc_scale_play_screens.yaml"
    listed = rf.load_moments(str(f))
    card = rf.load_cards(str(f), listed)["support-car"]
    groups = {c: [m["spec"] for m in ms] for c, ms in rf.card_groups(listed)}
    assert set(groups) == {None, "support-car"} and len(groups[None]) == 3 and len(groups["support-car"]) == 3
    entry, = [e for e in yaml.safe_load((ROOT / "config/release_milestones.yaml").read_text())["milestones"] if e["id"] == "support-save2"]
    lines = [ln for ln in (ROOT / entry["press_file"]).read_text().splitlines() if ln.strip() and not ln.startswith("#")]
    assert [p["spec"] for p in card["press"]] == [ln.split()[0] for ln in lines] and card["car"] == "3,1"
    last = {p["spec"].split("+")[0]: int(p["spec"].split("+")[1]) for p in card["press"]}      # the last press after each CD request
    at = [int(s.split("+")[1]) for s in groups["support-car"]]
    assert all(s.startswith("cd:13+") for s in groups["support-car"]) and at[0] < at[1] < last["cd:13"] < at[2]
    presses = sp.power_on_presses(str(f), "config/pc_scale_play_screens.press")
    when = {b: [int(p["spec"][5:]) for p in presses if b in str(p)] for b in ("SELECT", "START", "RIGHT")}
    map_at, options_at, changed_at = (int(s[5:]) for s in groups[None])
    assert when["SELECT"][-2] < map_at < when["SELECT"][-1] < when["START"][-1] < options_at < when["RIGHT"][-1] < changed_at


def test_the_shown_plan_fits_one_run():
    """The window's pictures of one run: the program's own bound (read from its header, not from the tool), the tool's copy of
    it, and the default plan of every committed group under it. Seven changes at ten offsets were 70 and every shown run was
    refused at its command line."""
    import re
    import pytest
    bound = int(re.search(r"#define PC_FRONTEND_MAX_DUMPS (\d+)", (ROOT / "src/pc/game/frontend.h").read_text()).group(1))
    assert sp.MAX_DUMPS == bound
    default = int(re.search(r'"--changes", type=int, default=(\d+)', (ROOT / "tools/pc/scale_play.py").read_text()).group(1))
    for file in (sp.rf.MOMENTS_FILE, ROOT / "config/pc_scale_play_moments.yaml", ROOT / "config/pc_scale_play_screens.yaml"):
        for card, ms in sp.rf.card_groups(sp.rf.load_moments(str(file))):
            assert default * len(sp.OFFSETS) + len(ms) <= bound, (file, card)
    sp.check_dumps("g", list(range(bound)))
    with pytest.raises(sp.Problem, match=f"{bound + 1} pictures of the window, pc_game writes at most {bound}"):
        sp.check_dumps("g", list(range(bound + 1)))
    assert default * 10 > bound      # the plan that failed: ten offsets a change


# ---- the judging of whole runs: a pair of runs that agree passes, and one planted fault in one of them fails ------------------

LOG = "gpu_select: renderer=vulkan (test device) fallbacks=0\n"


class Played:
    """What a run of pc_game leaves (scale_play.Run), without the game."""

    def __init__(self, name, scale=1, log=LOG):
        self.name, self.text = name, trace(range(300), scale) + log
        self.passes, self.scales, self.trace_wrong = sp.pass_rows(self.text)
        self.chain = [(n, "pass", 100 * n, 0x13, 0, (n * 7, n * 11, n * 13)) for n in range(1, 21)]
        self.sound = (176444, "5f" * 32)


def judged(off, run, scale):
    return sp.judge_definition(off, run)[0] + sp.judge_vulkan(run, [scale])


def test_two_equal_runs_have_no_problem():
    assert judged(Played("off"), Played("vulkan-4", 4), 4) == []


def test_a_planted_fault_in_each_thing_compared():
    """One fault each, in the run judged and not in the judge: one bit of the RAM hash of one pass, one page of one checkpoint,
    a sound file of the same length with another content."""
    off = Played("off")
    run = Played("vulkan-4", 4)
    line = next(ln for ln in run.text.splitlines() if ln.startswith("pc_game: pass 211 "))
    word = line.split("ram=")[1][:16]
    run.passes, run.scales, run.trace_wrong = sp.pass_rows(run.text.replace(word, f"{int(word, 16) ^ 1:016x}"))
    problems = judged(off, run, 4)
    assert len(problems) == 1 and "the game's RAM differs from off's: first differing pass 211 " in problems[0], problems

    run = Played("vulkan-4", 4)
    n, kind, frame, window, stage, pages = run.chain[12]
    run.chain[12] = (n, kind, frame, window, stage, (pages[0], pages[1] ^ 1, pages[2]))
    assert judged(off, run, 4) == ["vulkan-4: the RAM hash chain differs from off's: checkpoint 13 differs (1 pages; frame 1300 against 1300)"]

    run = Played("vulkan-4", 4)
    run.sound = (off.sound[0], "60" + off.sound[1][2:])
    assert judged(off, run, 4) == ["vulkan-4: the sound differs from off's"]


def test_what_is_missing_is_a_problem():
    """Each thing compared, absent on either side, and a sound or a trace too short to say anything."""
    for side in (0, 1):
        for field, says in (("chain", "no RAM hash chain"), ("sound", "no sound file to compare")):
            runs = [Played("off"), Played("vulkan-1")]
            setattr(runs[side], field, None)
            problems = judged(*runs, 1)
            assert len(problems) == 1 and says in problems[0], (side, field, problems)
        runs = [Played("off"), Played("vulkan-1")]
        runs[side].passes = runs[side].passes[:-1]
        assert any("299 passes against 300" in p or "300 passes against 299" in p for p in judged(*runs, 1))
    runs = [Played("off"), Played("vulkan-1")]
    for r in runs:
        r.sound = (44, "00" * 32)       # two empty sound files are equal, and say nothing
    assert any("no sound file to compare" in p for p in judged(*runs, 1))
    for r in runs:
        r.passes = []
    assert any("only 0 passes traced" in p for p in judged(*runs, 1))


def test_a_vulkan_run_that_was_none_or_had_another_scale():
    """judge_vulkan: a run that fell back passes every comparison with the original renderer (it IS that renderer from there on),
    so its own lines must refuse it; so must another scale than the one asked for."""
    assert sp.judge_vulkan(Played("v", 4), [4]) == []
    fell = Played("v", 4, "pc_game: Vulkan stopped: vkQueueSubmit; using the original renderer\ngpu_select: renderer=original fallbacks=1\n")
    assert sp.judge_vulkan(fell, [4]) == ["the Vulkan renderer did not start or fell back",
                                          "the run did not end on the Vulkan renderer without a fall back"]
    # the count alone, without the line of the fall back; ten is not nought
    for n in (1, 10):
        assert sp.judge_vulkan(Played("v", 4, LOG.replace("fallbacks=0", f"fallbacks={n}")), [4]) == \
            ["the run did not end on the Vulkan renderer without a fall back"]
    assert sp.judge_vulkan(Played("v", 4, ""), [4]) == ["the run did not end on the Vulkan renderer without a fall back"]
    assert sp.judge_vulkan(Played("v", 2), [4]) == ["the passes ran at the scales [2], not [4]"]
    small = Played("v", 3, LOG + "pc_game: scale 4 does not fit this graphics device; using scale 3\n")
    assert len(sp.judge_vulkan(small, [4])) == 2 and "a scale did not fit" in sp.judge_vulkan(small, [4])[0]


def test_the_lines_judge_vulkan_reads_are_the_programs():
    """The texts are the program's own, read from its sources: a reworded line would leave the judge looking for nothing."""
    select, scale = ((ROOT / f).read_text() for f in ("src/pc/gpu/gpu_select.c", "src/pc/features/render_scale.c"))
    assert "Vulkan stopped: " in select + (ROOT / "src/pc/sdl/video.c").read_text()
    assert "Vulkan cannot start" in select + (ROOT / "src/pc/features/renderer_opt.c").read_text()
    assert "gpu_select: renderer=" in select and "fallbacks=%" in select
    assert "does not fit" in scale and "original size" in scale


PICTURE = (2, 1, px(A, B))


def test_the_pictures_are_held_against_the_original_renderers():
    """A missing picture of the original renderer, or one of another size, was passed over in silence."""
    def judge(**over):
        pictures = {(mode, "m"): PICTURE for mode in ("off", "vulkan-1", "vulkan-4")}
        pictures.update({(mode.replace("_", "-"), "m"): pic for mode, pic in over.items()})
        return sp.judge_pictures("g", ["m"], ["vulkan-1", "vulkan-4"], pictures)

    problems, report = judge()
    assert problems == [] and report == ["picture m: 2x1, equal among the Vulkan runs checked above; they differ from off in 0 pixels"]
    assert judge(off=None) == (["g off: no picture of m: nothing to hold the others against"], [])
    problems, report = judge(off=(1, 2, px(A, B)))      # as many pixels, another shape
    assert problems == [f"g vulkan-{s}: the picture of m is 2x1, off's is 1x2" for s in (1, 4)] and report == []
    assert judge(vulkan_4=(3, 1, px(A, B, C)))[0] == ["g vulkan-4: the picture of m is 3x1, off's is 2x1",
                                                      "g vulkan-4: the picture of m at the original size differs from vulkan-1's in its size"]
    assert judge(vulkan_4=None)[0] == ["g vulkan-4: no picture of m"]
    assert judge(vulkan_1=None)[0] == ["g vulkan-1: no picture of m"]
    assert judge(vulkan_4=(2, 1, px(A, C)))[0] == ["g vulkan-4: the picture of m at the original size differs from vulkan-1's in 1 pixels"]
    # the original renderer's own pixels may differ (two renderers): said, not failed
    problems, report = judge(off=(2, 1, px(A, (40, 50, 68))))
    assert problems == [] and "differ from off in 1 pixels (largest channel difference 8 of 255)" in report[0]


ROWS_4 = ["--option", "graphics.renderer=high", "--option", "graphics.resolution=4x"]
SWITCH_4 = ["--renderer", "vulkan", "--scale", "4"]


def test_by_rows_chooses_with_the_options_and_with_nothing_else():
    assert sp.scale_args(4, by_rows=True) == ROWS_4 and sp.scale_args(4, [(60, 2)], True) == ROWS_4 + ["--scale-at", "60:2"]
    assert sp.scale_args(1, by_rows=True)[-1] == "graphics.resolution=original"
    assert sp.scale_args(4) == SWITCH_4


def plain_globals():
    """The names scale_play.py holds a plain value under, with the values: what a call of main() could leave changed."""
    return {k: repr(v) for k, v in vars(sp).items() if not k.startswith("__") and isinstance(v, (bool, int, str, tuple, list, dict, set, type(None)))}


def test_by_rows_refuses_what_the_rows_cannot_ask_for(capsys):
    for args in ([], ["--part", "shown"], ["--part", "pace"], ["--part", "chains", "--part", "pace"], ["--part", "chains", "--scales", "1", "5"]):
        before = plain_globals()
        assert sp.main(["--by-rows", *args]) == 2
        assert "--by-rows is for" in capsys.readouterr().err
        assert plain_globals() == before and sp.scale_args(4) == SWITCH_4       # the next caller of this process gets its own arguments


def test_a_call_that_is_refused_later_leaves_nothing_either(capsys):
    """The refusals behind --by-rows' own: a program that is not there, one scale, an unknown moment."""
    exe = "tools/pc/scale_play.py"      # any file stands in for the program: the refusal comes before anything is run
    for args, says in ((["--program", "build/pc/no_such_program"], "not found"), (["--program", exe, "--scales", "4"], "--scales takes two or more"),
                       (["--program", exe, "--only", "no-such-moment"], "no-such-moment")):
        before = plain_globals()
        assert sp.main(["--by-rows", "--part", "chains", *args]) == 2
        assert says in capsys.readouterr().err
        assert plain_globals() == before and sp.scale_args(4) == SWITCH_4


def test_by_rows_reaches_every_vulkan_run_of_chains_and_twins_and_ends_with_the_call(monkeypatch, capsys):
    """From main() to the arguments of each run, the game's runs left out: with --by-rows only the rows, without it (the call after) only
    the switches."""
    runs = []

    class NoRun:
        def __init__(self, a, program, out, label, mode, args, *rest, **more):
            runs.append((mode, args))
            self.name, self.ok, self.msg, self.log, self.text, self.scales = f"{label} {mode}", mode.endswith("off"), "not run", "none", "", [1]

        def line(self):
            return self.name

        def picture(self, name):
            return None

    monkeypatch.setattr(sp, "Run", NoRun)
    monkeypatch.setattr(sp, "probe", lambda *a: (3000, {}, 3000))
    before = plain_globals()
    for rows in (["--by-rows"], []):
        runs.clear()
        assert sp.main([*rows, "--part", "chains", "--part", "twins", "--program", "tools/pc/scale_play.py", "--only", "title-logo",
                        "--scales", "2", "4", "--seeds", "11", "12"]) == 1
        capsys.readouterr()
        assert [m for m, _ in runs] == ["off", "vulkan-2", "vulkan-4", "change", "twin-11-off", "twin-11-vulkan", "twin-12-off", "twin-12-vulkan"]
        for mode, args in runs:
            if mode.endswith("off"):
                assert args == []
            else:
                assert ("graphics.renderer=high" in args, "--renderer" in args, "--scale" in args) == ((True, False, False) if rows else (False, True, True)), (mode, args)
        assert plain_globals() == before


def test_an_unpaced_run_is_held_to_its_paced_twin():
    """judge_pace: a picture that differs, one that is missing, and a "paced" run that never waited (then nothing was compared)."""
    class Twin:
        def __init__(self, name, seconds, pictures):
            self.name, self.seconds, self.pictures = name, seconds, pictures

        def window(self, v):
            return self.pictures.get(v)

    one = {60: (1, 1, b"abc"), 90: (1, 1, b"abd")}
    paced = Twin("paced", 10.2, one)
    assert sp.judge_pace(paced, Twin("free", 2.0, dict(one)), 600, [60, 90]) == []
    assert "vblank 90 differs" in sp.judge_pace(paced, Twin("free", 2.0, {**one, 90: (1, 1, b"abe")}), 600, [60, 90])[0]
    assert "no picture" in sp.judge_pace(paced, Twin("free", 2.0, {60: one[60]}), 600, [60, 90])[0]
    assert "not paced" in sp.judge_pace(Twin("paced", 9.0, one), Twin("free", 2.0, dict(one)), 600, [60, 90])[0]


def test_the_tool_itself_reaches_the_probe_of_vk_shadow(monkeypatch, capsys):
    """From main() on, with the options it parses itself: vk_shadow's probe reads one that this tool has not (--game-arg)."""
    for name in ("SDL_VIDEO_DRIVER", "SDL_AUDIO_DRIVER", "DISPLAY", "WAYLAND_DISPLAY"):     # the shown part sets them: put back after the test
        monkeypatch.setenv(name, "")
    calls = []
    monkeypatch.setattr(sp.vs.game_run, "run", lambda program, timeout, log, args: calls.append(args) or (False, "pc-game: stopped by the test"))
    monkeypatch.setattr(sp.vs.game_run, "disc_args", lambda cue, rest: [])
    for part in ("chains", "twins", "shown", "pace"):
        assert sp.main(["--part", part, "--only", "intro-start", "--program", "Makefile", "--out", "build/pc/test-scale-play"]) == 1
        assert "did not reach its moments" in "".join(capsys.readouterr())
    assert len(calls) == 4 and all("--exit-after-dumps" in c for c in calls)
