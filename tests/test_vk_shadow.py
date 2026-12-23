"""tools/pc/vk_shadow.py (the game on the Vulkan renderer and in shadow mode): its judgements on made-up logs, chains and pictures.
The runs themselves need the game and a Vulkan driver (`make pc-vk-shadow`)."""
import json
import sys
from pathlib import Path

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
