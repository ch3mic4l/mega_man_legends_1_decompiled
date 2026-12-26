"""Run on a private GPU screen with tools/pc/gpu_run.py --window-manager."""
import os
import re
import pytest

from test_options_live import ROOT, WRAPS, DUMMY, build_game, ok, play
import gpu_run
from redux_frame import read_png


@pytest.fixture(scope="module")
def focus_game(tmp_path_factory):
    source = "#define LIVE_OWN_PRESENT 1\n" + "\n".join(
        (ROOT / "tests" / name).read_text() for name in ("pc_options_live.c", "pc_focus_live.c"))
    return build_game(tmp_path_factory.mktemp("focus"), source, [*WRAPS, "SDL_WaitEventTimeout", "pc_video_pump", "pc_video_wait_focus"])


@pytest.mark.xdist_group("focus_redraw")
@pytest.mark.skipif("MML_CARD" not in os.environ, reason="private GPU screen required")
@pytest.mark.parametrize("scale", [0, 2, 4])
@pytest.mark.parametrize("filter_name", ["off", "fsr1"])
def test_pause_redraw(focus_game, tmp_path, scale, filter_name):
    options = ["--option", "game.pause_background=on", "--option", "graphics.upscaler=" + filter_name]
    if scale:
        options += ["--option", "graphics.renderer=high", "--option", f"graphics.resolution={scale}x"]
    driver = gpu_run.child_env(DUMMY, ["--window", *options])
    script = ("title~Return .30 Return ?game scene~Z .60 Return .30 Z:120 .10 free~Z "
              "play~Right,Z .180 *size:1440,1080 .20 !before .10")
    run = ok(play(focus_game, tmp_path, script, *options, driver=driver, shots=tmp_path))
    if scale:
        assert gpu_run.check_run(run.text + "\n" + run.errors, ["--window", *options], "focus redraw") is None
    direct = re.findall(r"^redrawn (\w+) (\d+)$", run.text, re.M)
    print("direct", direct)
    w, h, before = read_png((tmp_path / "before.png").read_bytes())
    assert (w, h) == (1440, 1080) and len(set(before)) > 16, direct
    for name, margin in (("expose", 0), ("resize", 40), ("restore", 40)):
        width, height, after = read_png((tmp_path / f"{name}.png").read_bytes())
        assert (width, height) == (w + 2*margin, h)
        bar = bytes(margin*3)
        expected = b"".join(bar + before[i:i+3*w] + bar for i in range(0, len(before), 3*w))
        if after != expected:
            index = next(i for i, pair in enumerate(zip(expected, after)) if pair[0] != pair[1])
            pytest.fail(f"{name}: first different pixel {index//3%width},{index//3//width} at {scale}x {filter_name}")
    assert direct == [(name, str(scale)) for name in ("before", "expose", "resize", "restore")]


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
