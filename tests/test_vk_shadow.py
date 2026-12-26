"""tools/pc/vk_shadow.py (the game on the Vulkan renderer and in shadow mode): its judgements on made-up logs, chains and pictures.
The runs themselves need the game and a Vulkan driver (`make pc-vk-shadow`)."""
import json
import sys
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import vk_shadow as vs  # noqa: E402

VULKAN_END = ["pc_game: renderer=vulkan (llvmpipe)", "gpu_select: renderer=vulkan (llvmpipe) frames=10 commands=99 fallbacks=0"]
SHADOW_END = ["pc_game: renderer=original, shadowed by vulkan (llvmpipe)", "gpu_select: renderer=shadow (llvmpipe) frames=10 commands=99 fallbacks=0",
              "gpu_select: shadow: frames compared=2 (every 5), calls compared=40; charged to a class: 40 calls, 0 pixels differing; "
              "carried in from frames not compared: 0 pixels", "gpu_select: shadow: dithered polygons: not seen (no verdict)",
              "gpu_select: shadow: textured under a texture window: not seen (no verdict)",
              "gpu_select: shadow: lines: not seen (no verdict)", "gpu_select: shadow: inside the tolerance"]


def test_mode_arguments():
    assert vs.mode_args("off", 15) == []
    assert vs.mode_args("vulkan", 15) == ["--renderer", "vulkan"]
    assert vs.mode_args("shadow", 7) == ["--renderer", "shadow:7"]


def test_frame_list_modes_and_their_judgement():
    assert vs.mode_args("vulkan-list", 15, 4) == ["--renderer", "vulkan", "--frame-list", "check:4"]
    assert vs.mode_args("shadow-list", 7, 1) == ["--renderer", "shadow:7", "--frame-list", "check:1"]
    assert vs.mode_args("vulkan", 15, 4) == ["--renderer", "vulkan"]
    line = "gpu_select: frame list: drawn again every 4: checked=120 differing=0 not replayable=2 unsure=0"
    assert vs.judge_list(VULKAN_END + [line], 4, 2) == []
    assert vs.judge_list(VULKAN_END + [line], 4, 0) == ["2 frame lists due for a check were over the ceiling (allowed: 0)"]
    assert vs.judge_list(VULKAN_END, 4, 0) == ["the frame-list check printed 0 result lines, not one"]     # no line: not clean
    assert vs.judge_list(VULKAN_END + [line, line], 4, 2) == ["the frame-list check printed 2 result lines, not one"]
    assert vs.judge_list([line], 1, 2) == ["the frame-list check ran every 4, not every 1"]
    assert vs.judge_list([line.replace("checked=120", "checked=0")], 4, 2) == ["the frame-list check drew no list again"]
    assert vs.judge_list([line.replace("differing=0", "differing=3")], 4, 2) == ["3 of 120 frame lists drawn again differ from the direct run"]
    assert vs.judge_list([line.replace("unsure=0", "unsure=1")], 4, 2) == ["1 frame-list checks ended without a verdict"]


def test_switch_lines_are_picked_out_of_a_log():
    text = "pc_game: state 1\n" + "\n".join(VULKAN_END) + "\npc_game: dumped moment x\npc_game: Vulkan stopped: lost; using the original renderer\n"
    assert vs.switch_lines(text) == VULKAN_END + ["pc_game: Vulkan stopped: lost; using the original renderer"]


def test_judge_switch():
    assert vs.judge_switch("off", []) == []
    assert vs.judge_switch("off", VULKAN_END) != []
    assert vs.judge_switch("vulkan", VULKAN_END) == []
    assert vs.judge_switch("shadow", SHADOW_END) == []
    # no report at all, a start that failed, a failure in the run, a verdict outside, no compared frame
    assert vs.judge_switch("vulkan", []) != []
    assert "Vulkan did not start" in vs.judge_switch("vulkan", ["pc_game: Vulkan cannot start: no driver; using the original renderer"])
    stopped = ["pc_game: Vulkan stopped: lost; using the original renderer", "gpu_select: renderer=original frames=10 commands=99 fallbacks=1"]
    assert len(vs.judge_switch("vulkan", stopped)) == 2
    outside = SHADOW_END[:3] + ["gpu_select: shadow: outside the tolerance: 20h, 2Ch"]
    assert vs.judge_switch("shadow", outside) == ["shadow: outside the tolerance: 20h, 2Ch"]
    assert vs.judge_switch("shadow", SHADOW_END[:2]) == ["shadow mode printed no verdict", "shadow mode compared no frame"]
    none = [SHADOW_END[0], SHADOW_END[1], SHADOW_END[2].replace("compared=2 ", "compared=0 "), SHADOW_END[-1]]
    assert vs.judge_switch("shadow", none) == ["shadow mode compared no frame"]


def checkpoint(n, pages, frame=5):
    return {"n": n, "kind": "cd", "frame": frame, "state": "PC", "window": "0x00000000", "stage": 0, "masked": 0, "pages": pages}


def test_chains(tmp_path):
    a = tmp_path / "a.json"
    a.write_text(json.dumps({"schema": 1, "checkpoints": [checkpoint(0, ["00000001", "00000002"]), checkpoint(1, ["00000003", "00000004"])]}))
    ref = vs.chain(a)
    assert len(ref) == 2 and ref[1][0] == 1 and ref[1][5] == ("00000003", "00000004")
    assert vs.compare_chains(ref, list(ref)) is None
    assert vs.compare_chains(ref, ref[:1]) == "2 checkpoints against 1"
    other = [ref[0], ref[1][:5] + (("00000003", "00000009"),)]
    assert vs.compare_chains(ref, other) == "checkpoint 1 differs (1 pages; frame 5 against 5)"


def test_differing_pixels():
    a = bytes([1, 2, 3, 10, 20, 30, 7, 7, 7])
    assert vs.differing_pixels(a, a) == (0, 0)
    assert vs.differing_pixels(a, bytes([1, 2, 3, 10, 28, 30, 7, 7, 0])) == (2, 8)


def test_last_pass_of_a_log():
    text = ("pc_game: dumped moment cd:3+5 (320x240) to a.png: pass=412 cd=3 since=5 vblank=830 stage=0 window=0x00000000\n"
            "pc_game: press 1 pass:9 START down at pass=9 cd=1 since=2\n"
            "pc_game: dumped moment pass:90 (320x240, 24-bit) to b.png: pass=90 cd=1 since=40 vblank=181 stage=0 window=0x00000000\n")
    assert vs.last_pass(text) == 412
    assert vs.last_pass("pc_game: dumps done\n") is None


def test_a_missing_base_program_is_a_setup_error(tmp_path, capsys):
    # the name is checked before anything runs; an existing pc_game is not needed for this answer when the program is absent too
    program = ROOT / "build/pc/pc_game"
    code = vs.main(["--base-program", str(tmp_path / "no-such-pc_game")])
    err = capsys.readouterr().err
    assert code == 2 and ("--base-program" in err if program.is_file() else "not found" in err), err


# ---- m7-shadowscope20a: the kinds a scene is listed for ---------------------------------------------------------------------------

def row(code, name, commands, compared, held=None, no_pixels=0):
    return (f"gpu_select: class {code}h {name}: commands={commands} compared={compared} with_difference=0 touched=9 differing=0 "
            f"permille=0.00 step=0 far=0 not_judged=0 held={compared if held is None else held} no_pixels={no_pixels}")


# a shadow report written by hand: what each line makes judged is in JUDGED below
KIND_LINES = [
    row("02", "fill", 3, 3), row("20", "triangle, flat", 5, 0), row("30", "triangle, Gouraud under dithering", 2, 2),
    row("2C", "quad, flat, texture under a texture window", 4, 0), row("64", "rectangle, texture under a texture window", 1, 1),
    row("48", "polyline, flat", 1, 1), row("80", "VRAM-to-VRAM copy", 2, 2), row("A0", "upload", 2, 0),
    "gpu_select: shadow: semi-transparency mode 0: not seen (no verdict)",
    "gpu_select: shadow: semi-transparency mode 1: seen in 4 commands, judged in 3 compared calls",
    "gpu_select: shadow: semi-transparency mode 2: seen in 4 commands, none in a compared call (no verdict)",
    "gpu_select: shadow: semi-transparency mode 3: seen in 1 commands, judged in 1 compared calls",
    "gpu_select: shadow: mask bit set while drawing: seen in 2 commands, judged in 2 compared calls",
    "gpu_select: shadow: mask bit checked while drawing: not seen (no verdict)",
    "gpu_select: shadow: dithered lines: seen in 0 commands, judged in 1 compared calls",
    "gpu_select: shadow: reads: seen in 2 commands, answered by the original renderer, not compared (no verdict)",
]
JUDGED = {"fill", "dither-polygon", "window-rectangle", "polyline", "copy", "semi-1", "semi-3", "mask-set", "read",
          "polygon",        # the dithered triangle's row is a polygon's
          "rectangle"}
NOT_JUDGED = {"upload": "seen in 2 commands, none in a compared call", "window-polygon": "seen in 4 commands, none in a compared call",
              "line": "not seen", "semi-0": "semi-transparency mode 0: not seen (no verdict)",
              "semi-2": "semi-transparency mode 2: seen in 4 commands, none in a compared call (no verdict)",
              "mask-check": "mask bit checked while drawing: not seen (no verdict)",
              "dither-line": "dithered lines: seen in 0 commands, judged in 1 compared calls",
              "button-cell": "the switch's report does not name this kind",
              "line-inside": "the switch's report does not name this kind"}


def test_a_kind_is_judged_only_by_a_compared_row_or_its_own_judged_line():
    assert JUDGED | set(NOT_JUDGED) == set(vs.vk_classcensus.KINDS)
    for kind in vs.vk_classcensus.KINDS:
        assert vs.kind_judged(kind, KIND_LINES) == NOT_JUDGED.get(kind), kind
    # nothing printed at all: nothing is judged
    assert all(vs.kind_judged(kind, []) is not None for kind in vs.vk_classcensus.KINDS)
    assert vs.kind_judged("read", ["gpu_select: shadow: reads: not seen (no verdict)"]) == "no read was seen"
    # a line printed twice is not a judgement
    twice = [KIND_LINES[9], KIND_LINES[9]]
    assert vs.kind_judged("semi-1", twice) == "2 lines for `semi-transparency mode 1`"
    # a row of another group with the same words does not count: a rectangle under a texture window is no polygon under one
    assert vs.kind_judged("window-polygon", [row("64", "rectangle, texture under a texture window", 1, 1)]) == "not seen"
    assert vs.kind_judged("line", [row("48", "polyline, flat", 1, 1)]) == "not seen"
    assert vs.kind_judged("dither-polygon", [row("30", "triangle, Gouraud", 1, 1)]) == "not seen"


def test_a_row_kind_is_judged_by_its_commands_in_compared_calls_not_by_the_calls_charged_to_it():
    # the Cardon scene: every line behind another command of its call: no call charged to the row, every command held
    assert vs.kind_judged("line", [row("52", "line, Gouraud, semi-transparent", 1040, 0, held=1040)]) is None
    # the planted fault's side: calls charged to the row and none of its commands held does not judge it
    assert vs.kind_judged("line", [row("52", "line, Gouraud, semi-transparent", 7, 5, held=0)]) == "seen in 7 commands, none in a compared call"
    # commands that draw nothing are said
    assert (vs.kind_judged("line", [row("40", "line, flat", 3, 0, held=0, no_pixels=3)])
            == "seen in 3 commands (3 with no pixel in the drawing area), none in a compared call")
    # a row without the figure (a report of the form before it), or with it twice: refused, never read as judged
    old = row("40", "line, flat", 3, 3).split(" held=")[0]
    assert vs.kind_judged("line", [old]).startswith("the row of 40h has no `held=` figure")
    assert vs.kind_judged("line", [row("40", "line, flat", 3, 3) + " held=3 no_pixels=0"]).startswith("the row of 40h has no `held=`")
    # the verdict's suffix behind the figure does not hide it
    assert vs.kind_judged("line", [row("40", "line, flat", 3, 3) + " OUTSIDE"]) is None


def scenes(tmp_path, section):
    path = tmp_path / "scenes.yaml"
    path.write_text("moments:\n  - {name: a, spec: 'pass:5', what: x}\n" + section)
    return path


def test_the_press_script_of_the_moments_file(tmp_path, monkeypatch):
    import pytest

    assert vs.load_script(scenes(tmp_path, "")) == []
    monkeypatch.setattr(vs.rf, "ROOT", tmp_path)
    (tmp_path / "walk.press").write_text("# a comment\npass:7 CROSS,4\npass:19 UP+RIGHT,6\n")
    (tmp_path / "empty.press").write_text("# nothing\n")
    (tmp_path / "bad.press").write_text("pass:7 CROSS\npass:x UP,4\n")
    got = vs.load_script(scenes(tmp_path, "run_press_file: walk.press\n"))
    assert [(p["spec"], p["hold"]) for p in got] == [("pass:7", 4), ("pass:19", 6)] and set(got[1]["button"].split("+")) == {"UP", "RIGHT"}
    # every other value is refused before a run starts: never read as `no presses`
    for value in ("missing.press", "/etc/hostname", "../walk.press", "[walk.press]", "7", "''", "empty.press", "bad.press"):
        with pytest.raises(vs.rf.SetupError):
            vs.load_script(scenes(tmp_path, f"run_press_file: {value}\n"))
    broken = tmp_path / "broken.yaml"
    broken.write_text("moments: [\n")
    with pytest.raises(vs.rf.SetupError):
        vs.load_script(broken)
    with pytest.raises(vs.rf.SetupError):
        vs.load_script(tmp_path / "no-such.yaml")


def test_the_scenes_file_of_the_repository_loads_with_its_script():
    path = vs.ROOT / "config/pc_shadow_scenes.yaml"
    presses = vs.rf.load_presses(path) + vs.load_script(path)
    # config/pc_shadow_talk.press: the 45 presses of the tutorial route up to pass 1195, the last one before the text with a button picture
    assert len(presses) == 45 and presses[-1]["spec"] == "pass:1195" and presses[0]["spec"] == "pass:235"
    moment = [m for m in vs.rf.load_moments(path) if m["name"] == "button-text"]
    assert len(moment) == 1 and moment[0]["spec"] == "pass:1300" and not moment[0].get("card")


def test_the_kinds_section_of_the_moments_file(tmp_path):
    import pytest

    assert vs.load_kinds(scenes(tmp_path, ""), {"power-on"}) == {}
    good = scenes(tmp_path, "shadow_kinds:\n  power-on: [line, semi-2]\n  town: [read]\n")
    assert vs.load_kinds(good, {"power-on", "town"}) == {"power-on": ["line", "semi-2"], "town": ["read"]}
    for section, why in (("shadow_kinds: [line]\n", "not a mapping"), ("shadow_kinds: {}\n", "not a mapping"),
                         ("shadow_kinds:\n  ruin: [line]\n", "'ruin' is not a group of the file's moments"),
                         ("shadow_kinds:\n  power-on: [line]\n  ruin: [line]\n", "'ruin' is not a group of the file's moments"),
                         ("shadow_kinds:\n  power-on: []\n", "not a list of kinds"),
                         ("shadow_kinds:\n  power-on: line\n", "not a list of kinds"),
                         ("shadow_kinds:\n  power-on: [line, line]\n", "each named once"),
                         ("shadow_kinds:\n  power-on: [lines]\n", "'lines' is not a kind of the class census"),
                         ("shadow_kinds:\n  power-on: [line, button-cell]\n", "'button-cell' is a kind the switch's report does not name")):
        with pytest.raises(vs.rf.SetupError, match=why):
            vs.load_kinds(scenes(tmp_path, section), {"power-on"})
    # a group --only left out keeps its row (and the row is still checked); a selected group without a row is refused
    both = "shadow_kinds:\n  power-on: [line]\n  town: [read]\n"
    assert vs.load_kinds(scenes(tmp_path, both), {"power-on"}, {"power-on", "town"}) == {"power-on": ["line"], "town": ["read"]}
    assert set(vs.load_kinds(scenes(tmp_path, both), {"town"}, {"power-on", "town"})) == {"power-on", "town"}
    with pytest.raises(vs.rf.SetupError, match="'lines' is not a kind"):
        vs.load_kinds(scenes(tmp_path, "shadow_kinds:\n  power-on: [line]\n  town: [lines]\n"), {"power-on"}, {"power-on", "town"})
    with pytest.raises(vs.rf.SetupError, match="the selected group 'town' has no row"):
        vs.load_kinds(scenes(tmp_path, "shadow_kinds:\n  power-on: [line]\n"), {"town"}, {"power-on", "town"})
    with pytest.raises(vs.rf.SetupError, match="the selected group 'town' has no row"):
        vs.load_kinds(scenes(tmp_path, "shadow_kinds:\n  power-on: [line]\n"), {"power-on", "town"})


def test_each_scene_of_the_committed_file_can_be_run_alone():
    # the first runs of the four scenes ended as setup errors: with --only one scene, the rows of the three other groups were
    # refused as "not a group of the selected moments". The groups here come from the file's moments, not from the section.
    path = vs.ROOT / "config/pc_shadow_scenes.yaml"
    listed = vs.rf.load_moments(path)
    groups = {card or "power-on" for card, _ in vs.rf.card_groups(listed)}
    assert len(listed) == 6 and groups == {"power-on", "cardon-arrival", "cardon-ground", "lake-shore", "lake-gate", "forest-entrance"}
    for m in listed:
        own = m.get("card") or "power-on"
        kinds = vs.load_kinds(path, {own}, groups)
        assert set(kinds) == groups and kinds[own], m["name"]
    assert vs.load_kinds(path, groups, groups)["power-on"] == ["polygon", "rectangle", "fill", "upload", "semi-0", "semi-1", "semi-2"]


def test_a_game_argument_reaches_the_probe_and_every_run(tmp_path, monkeypatch):
    # --game-arg (m7-shadowscope20a): the same extra pc_game arguments in the probe and in the three runs, after the tool's own
    calls = []

    def fake_run(program, timeout, log, extra):
        calls.append(list(extra))
        if "--exit-after-dumps" in extra:
            Path(log).write_text("pc_game: dumped moment pass:7 (320x240) to a.png: pass=7 cd=1 since=2 vblank=9 stage=0 window=0x00000000\n")
            return True, "pc-game: dumps done"
        Path(log).write_text("")
        return False, "pc-game: stopped by the test"

    monkeypatch.setattr(vs.game_run, "run", fake_run)
    monkeypatch.setattr(vs.game_run, "disc_args", lambda cue, rest: [])
    monkeypatch.setattr(vs.rf, "checked_destination", lambda path, what: Path(path))
    a = SimpleNamespace(cue="x.cue", timeout=5.0, base_program=None, every=1, frame_list=0, game_arg=["--glyphs", "YBAX"])
    moments = [{"name": "m", "spec": "pass:7"}]
    problems, report = vs.run_group(a, tmp_path / "pc_game", tmp_path, None, moments, [], ["--card-opt"])
    assert len(calls) == 4 and all(c[-4:-2] == ["--glyphs", "YBAX"] and c[-2] == "--press-file" for c in calls), calls
    assert [("--renderer" in c, "--exit-after-dumps" in c) for c in calls] == [(False, True), (False, False), (True, False), (True, False)]
    assert len(problems) == 3 and all("did not end at its frame bound" in p for p in problems)
    # without the option nothing is added
    calls.clear()
    a.game_arg = []
    vs.run_group(a, tmp_path / "pc_game", tmp_path, None, moments, [], ["--card-opt"])
    assert len(calls) == 4 and not any("--glyphs" in c for c in calls)
