"""Use tools/pc/gpu_run.py --window-manager for high resolution, SDL dummy for Original."""
import os
import random
import re
import pytest

from test_options_live import ROOT, WRAPS, DUMMY, build_game, ok, play
import gpu_run
from redux_frame import read_png


@pytest.fixture(scope="module")
def focus_game(tmp_path_factory):
    source = "#define LIVE_OWN_PRESENT 1\n#define LIVE_OWN_WAIT 1\n" + "\n".join(
        (ROOT / "tests" / name).read_text() for name in ("pc_options_live.c", "pc_focus_live.c"))
    return build_game(tmp_path_factory.mktemp("focus"), source, [*WRAPS, "pc_video_pump", "pc_video_wait_focus"])


@pytest.mark.xdist_group("focus_redraw")
@pytest.mark.parametrize("scale,moment", [
    pytest.param(scale, moment, id=f"{renderer}-{moment}")
    for scale, renderer in [(0, "original"), (2, "high2"), (4, "high4")]
    for moment in (["next", "later", "restart"] if scale else ["next", "later"])])
@pytest.mark.parametrize("filter_name", ["off", "fsr1"])
def test_pause_redraw(focus_game, tmp_path, scale, filter_name, moment):
    if not scale and "MML_CARD" not in os.environ and not os.environ.get("MML_FOCUS_ORIGINAL"):
        pytest.skip("set MML_FOCUS_ORIGINAL=1 for the SDL window run")
    if scale and "MML_CARD" not in os.environ:
        pytest.skip("private GPU screen required")
    if moment == "restart" and not scale:
        pytest.skip("Original has no Vulkan device to lose")
    options = ["--option", "game.pause_background=on", "--option", "graphics.upscaler=" + filter_name]
    if scale:
        options += ["--option", "graphics.renderer=high", "--option", f"graphics.resolution={scale}x"]
    driver = gpu_run.child_env(DUMMY, ["--window", *options])
    motion = "+Left .15"
    more = {"FOCUS_LATE": "1"} if moment == "later" else {}
    if moment == "restart":
        rng = random.Random(2037 + scale)
        motion = " ".join(f"+{rng.choice(['Right', 'Up', 'Down'])} .{rng.randint(5, 12)} -" for _ in range(3))
        more["FOCUS_LOSS"] = "1"
    script = ("title~Return .30 Return ?game scene~Z .60 Return .30 Z:120 .10 free~Z "
              f"play~Right,Z .180 *size:1440,1080 .20 {motion} !before .10")
    run = ok(play(focus_game, tmp_path, script, *options, driver=driver, shots=tmp_path, more=more))
    if scale:
        assert gpu_run.check_run(run.text + "\n" + run.errors, ["--window", *options], "focus redraw") is None
    direct = re.findall(r"^redrawn (\w+) (\d+)$", run.text, re.M)
    print("direct", direct)
    w, h, before = read_png((tmp_path / "before.png").read_bytes())
    assert (w, h) == (1440, 1080) and len(set(before)) > 16, direct
    if moment == "restart":
        assert "started again on" in run.errors
        # Same input without losing focus, presenting that frame's RGB directly.
        home = tmp_path / "host"
        twin = ok(play(focus_game, home, script, *options, driver=driver, shots=home, more={"FOCUS_HOST": "1"}))
        assert gpu_run.check_run(twin.text + "\n" + twin.errors, ["--window", *options], "host twin") is None
        assert "redrawn before 0" in twin.text
        tw, th, host = read_png((home / "before.png").read_bytes())
        assert (tw, th) == (w, h) and len(set(host)) > 16
    for name, margin in (("expose", 0), ("resize", 40), ("restore", 40)):
        if moment == "restart" and name == "restore":
            before = host
        width, height, after = read_png((tmp_path / f"{name}.png").read_bytes())
        assert (width, height) == (w + 2*margin, h)
        bar = bytes(margin*3)
        expected = b"".join(bar + before[i:i+3*w] + bar for i in range(0, len(before), 3*w))
        if after != expected:
            index = next(i for i, pair in enumerate(zip(expected, after)) if pair[0] != pair[1])
            pytest.fail(f"{name}: first different pixel {index//3%width},{index//3//width} at {scale}x {filter_name}")
    assert direct == [(name, "0" if moment == "restart" and name == "restore" else str(scale))
                      for name in ("before", "expose", "resize", "restore")]


@pytest.mark.parametrize("pause", ["off", "on"])
@pytest.mark.parametrize("axis,button,mask", [(-24000, 2, 0x8010), (31000, 1, 0x2040)])
def test_focus_held(focus_game, tmp_path, pause, axis, button, mask):
    script = (f"*focus *pad .20 *left:0,{axis} *pb:{button}:1 .5 =before *blur .5 =back "
              f"*left:0,0 *pb:{button}:0 .5 =up *pb:{button}:1 *left:0,{axis} .5 =again")
    run = ok(play(focus_game, tmp_path, script, "--option", f"game.pause_background={pause}", more={"FOCUS_PAD": "1"}))
    reads = re.findall(r"^held (\w+) (\w+)$", run.text, re.M)
    print(pause, reads)
    assert reads == ([("pump", f"{mask:04x}")] if pause == "off" else [("wait", "0000"), ("pump", "0000")])
    assert [int(run.marks[m]["pad"], 16) for m in ("before", "back", "up", "again")] == [mask, mask if pause == "off" else 0, 0, mask]
