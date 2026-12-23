"""tools/pc/smooth_edges.py's rules on pictures made here: each rule with the case it must refuse. No game data, no Vulkan."""
from pathlib import Path
import random
import sys

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import smooth_edges as se  # noqa: E402

CAPTURES = ("title", "items")


def grey(h, w, v):
    return np.full((h, w, 3), v, np.uint8)


@pytest.fixture
def world():
    """Two captures at every scale: a flat left part and a scene in the right part that the option changes."""
    pics = {}
    for name in CAPTURES:
        mask = np.zeros((24, 32), np.uint8)
        mask[:, 20:] = 255
        pics[f"{name}-mask.pgm"] = mask
        for n in se.ALL_SCALES:
            off = grey(24 * n, 32 * n, 120)
            off[:, 26 * n] = 40                         # a dark line
            pics[f"{name}-{n}-1.ppm"] = off
            pics[f"before/{name}-{n}-1.ppm"] = off.copy()
            if n in se.SCALES:
                on = off.copy()
                on[:, 26 * n] = 90                      # half of it left: still a dark line
                pics[f"{name}-{n}-2.ppm"] = on
    return pics


def judge(world):
    def read(name):
        if name not in world:
            raise se.Problem(f"{name}: no picture")
        return world[name]
    return se.judge_pictures(read, CAPTURES)


def test_the_good_world_passes(world):
    problems, report = judge(world)
    assert problems == []
    assert "flat    title scale 2: 1920 flat pixels, 0 of them differ; 1152 of the scene, 48 of them differ" in report
    assert sum(line.startswith("off ") for line in report) == 16 and sum(line.startswith("seams   title") for line in report) == 4


def test_a_flat_pixel_that_changed_is_a_failure(world):
    world["items-3-2.ppm"][5, 7, 1] ^= 1
    assert judge(world)[0] == ["items at scale 3: 1 flat pixels changed"]


def test_the_scene_pixel_beside_it_is_not(world):
    world["items-3-2.ppm"][5, 60, 1] ^= 1               # the first column of the scene at scale 3
    assert judge(world)[0] == []


def test_off_that_is_not_base_is_a_failure(world):
    world["before/title-8-1.ppm"][0, 0, 0] ^= 1
    assert judge(world)[0] == ["title at scale 8: the window with the option off is not BASE's"]


def test_an_option_that_does_nothing_is_a_failure(world):
    world["title-1-2.ppm"] = world["title-1-1.ppm"]
    assert judge(world)[0] == ["title at scale 1: the option changed nothing in a picture with a scene"]


def test_more_dark_lines_are_a_failure(world):
    world["title-2-2.ppm"][:, 48] = 40
    problems = judge(world)[0]
    assert problems == ["scale 2: more dark-line pixels with the option (144 and 48) than without (96 and 0)"]


def test_a_mask_that_leaves_nothing_flat_is_a_failure(world):
    world["items-mask.pgm"][:] = 255
    problems = judge(world)[0]
    assert len(problems) == 4 and all("nothing shown about flat pictures" in p for p in problems)


@pytest.mark.parametrize("name", ["title-mask.pgm", "title-2-1.ppm", "items-4-2.ppm", "before/items-7-1.ppm"])
def test_a_missing_picture_is_an_error(world, name):
    del world[name]
    with pytest.raises(se.Problem, match="no picture"):
        judge(world)


def test_pictures_of_other_sizes_are_an_error(world):
    world["title-2-2.ppm"] = world["title-1-2.ppm"]
    with pytest.raises(se.Problem, match="pictures of"):
        judge(world)


def test_dark_lines():
    pic = grey(20, 20, 100)
    assert se.dark_lines(pic) == 0
    pic[:, 10] = 77                     # 23 darker: not one
    assert se.dark_lines(pic) == 0
    pic[:, 10] = 76
    assert se.dark_lines(pic) == 20
    pic[:, 11] = 76                     # two pixels wide: an area's edge, not a thin line
    assert se.dark_lines(pic) == 0
    slope = grey(20, 20, 100)
    slope[np.arange(20), np.arange(20)] = 0
    assert se.dark_lines(slope) >= 18
    light = grey(20, 20, 100)
    light[:, 10] = 200
    assert se.dark_lines(light) == 0


def test_a_line_of_the_original_picture_is_no_crack():
    original = grey(10, 10, 100)
    original[:, 5] = 0
    big = se.enlarge(original, 2)
    big[:, 11] = 100                    # the texture's line, thinner at scale 2
    assert se.dark_lines(big) == 20 and se.dark_lines(big, original) == 0
    big[:, 4] = 0                       # and a crack two original pixels away
    assert se.dark_lines(big, original) == 20


def test_reading_pictures(tmp_path):
    p = tmp_path / "a.ppm"
    p.write_bytes(b"P6\n2 1\n255\n" + bytes(range(6)))
    assert se.read_pnm(p).tolist() == [[[0, 1, 2], [3, 4, 5]]]
    p.write_bytes(b"P6\n2 1\n255\n" + bytes(5))
    with pytest.raises(se.Problem, match="cut short"):
        se.read_pnm(p)
    with pytest.raises(se.Problem, match="no picture"):
        se.read_pnm(tmp_path / "none.ppm")


def test_missing_captures_are_named(tmp_path):
    for name in se.CAPTURES[:-1]:
        (tmp_path / f"{name}.scn").write_bytes(b"x")
    with pytest.raises(se.Problem, match=r"no capture \S*shop\.scn"):
        se.capture_files(tmp_path)


class Text:
    def __init__(self, text):
        self.text = text


def test_what_a_run_says_about_the_option():
    on = "pc_game: Smooth edges on"
    assert se.judge_smooth_lines(Text(f"a\n{on}\nb\n"), [on]) == []
    assert se.judge_smooth_lines(Text("a\n"), [on])
    assert se.judge_smooth_lines(Text(f"{on}\npc_game: no Smooth edges at scale 5: x\n"), [on])
    plan = se.switch_plan(random.Random(1), 7, 3000)
    assert [on for _, on in plan] == [1, 0, 1, 0, 1, 0, 1] and sorted(v for v, _ in plan) == [v for v, _ in plan]


def test_sheets(tmp_path):
    pics = {}
    for n, k, text in se.VIEWS:
        pics[f"s-{n}-{k}.ppm"] = grey(240 * n, 320 * n, 50)
        assert set(text) <= set(se.GLYPHS)
    pics["s-4-2.ppm"][4 * 100:4 * 120, 4 * 200:4 * 230] = 90
    x, y = se.busiest(pics["s-4-2.ppm"], pics["s-4-1.ppm"], 64, 48)
    assert x <= 200 and x + 64 >= 230 and y <= 100 and y + 48 >= 120
    assert se.sheets(pics.__getitem__, tmp_path, ["s"]) == ["s-whole.png", "s-closeup.png"]
    assert (tmp_path / "s-whole.png").read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
