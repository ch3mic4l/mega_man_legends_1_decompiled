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
    assert judge(world)[0] == ["items at scale 3: 1 flat pixels changed, at x,y 7,5"]


@pytest.fixture
def tie(world):
    """The pixel 7,5 of `items` on a half-texel tie: the driver took one texel at the original size, every larger drawing the other."""
    ties = np.zeros((24, 32), np.uint8)
    ties[5, 7] = 255
    world["items-ties.pgm"] = ties
    world["items-soft.ppm"] = world["items-1-1.ppm"].copy()
    world["items-1-2.ppm"][5, 7] = 180
    for k in ("items-2-1.ppm", "before/items-2-1.ppm", "items-2-2.ppm"):
        world[k][10:12, 14:16] = 180
    return world


def test_a_half_texel_tie_may_show_the_other_texel(tie):
    problems, report = judge(tie)
    assert problems == []
    assert "flat    items scale 1: 480 flat pixels, 1 of them differ; 288 of the scene, 24 of them differ" in report
    assert "ties    items scale 1: 1 of them on a half-texel tie, the texel every larger scale shows; 0 as the original renderer has it" in report


@pytest.mark.parametrize("what", ["beside the tie", "another colour", "a mixed block", "a larger scale", "no ties"])
def test_what_is_no_tie_is_still_refused(tie, what):
    want = "items at scale 1: 1 flat pixels changed, at x,y 7,5"
    if what == "beside the tie":
        tie["items-1-2.ppm"][5, 8] = 180
        for k in ("items-2-1.ppm", "before/items-2-1.ppm", "items-2-2.ppm"):
            tie[k][10:12, 16:18] = 180
        want = "items at scale 1: 1 flat pixels changed, at x,y 8,5"
    elif what == "another colour":
        tie["items-1-2.ppm"][5, 7, 0] = 181
    elif what == "a mixed block":
        for k in ("items-2-1.ppm", "before/items-2-1.ppm", "items-2-2.ppm"):
            tie[k][11, 15] = 182
    elif what == "a larger scale":
        tie["items-2-2.ppm"][10, 14] = 181
        want = "items at scale 2: 1 flat pixels changed, at x,y 14,10"
    else:
        tie["items-ties.pgm"][:] = 0
    assert judge(tie)[0] == [want]


@pytest.mark.parametrize("name", ["items-ties.pgm", "items-soft.ppm"])
def test_a_tie_without_its_pictures_is_an_error(tie, name):
    del tie[name]
    with pytest.raises(se.Problem, match="no picture"):
        judge(tie)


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


def test_a_picture_that_is_all_scene_must_be_named(world, monkeypatch):
    monkeypatch.setattr(se, "WHOLE_SCENE", ("title",))
    world["title-mask.pgm"][:] = 255
    problems, report = judge(world)
    assert problems == [] and "flat    title scale 2: a polygon under every pixel: says nothing about flat pictures" in report
    world["title-mask.pgm"][5, 7] = 0                   # one flat pixel and the usual rule holds
    world["title-3-2.ppm"][16, 22, 1] ^= 1
    assert judge(world)[0] == ["title at scale 3: 1 flat pixels changed, at x,y 22,16"]
    world["items-mask.pgm"][:] = 255                    # another picture without a flat pixel
    assert sum("items" in p and "nothing shown about flat pictures" in p for p in judge(world)[0]) == 4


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


# ---- play ---------------------------------------------------------------------------------------------------------------------------

@pytest.fixture
def windows():
    """Three vblanks of a run: the larger picture, its mean, the picture without the option, and a run switched on after the first."""
    rng = np.random.default_rng(5)
    two, on, off = {}, {}, {}
    for v in (100, 200, 300):
        two[v] = rng.integers(0, 256, (12, 16, 3), dtype=np.uint8)
        two[v][:, :8] = np.repeat(np.repeat(two[v][0:12:2, 0:8:2], 2, 0), 2, 1)     # the left half is flat
        on[v] = np.floor(se.block_mean(two[v])[0] + 0.5).astype(np.uint8)
        off[v] = two[v][::2, ::2].copy()
    switched = {100: off[100].copy(), 200: on[200].copy(), 300: off[300].copy()}
    return {"on": on, "two": two, "off": off, "switched": switched}


def judge_windows(w, dumps=(100, 200, 300)):
    return se.judge_play("t", list(dumps), [(101, 1), (201, 0)], *(w[k].__getitem__ for k in ("on", "two", "off", "switched")))


@pytest.fixture
def replays(world, monkeypatch, tmp_path):
    """`pictures` with every replay replaced by the good world's pictures: only what the command itself decides is left."""
    monkeypatch.setattr(se, "CAPTURES", CAPTURES)
    monkeypatch.setattr(se.judge_pictures, "__defaults__", (CAPTURES, True))
    monkeypatch.setattr(se, "OUT", tmp_path)
    monkeypatch.setattr(se, "WHOLE_SCENE", ())
    monkeypatch.setattr(se, "compile_harness", lambda dest, base=None: Path(dest))
    monkeypatch.setattr(se, "harness", lambda program, dest, n, k, files: "")
    monkeypatch.setattr(se, "read_pnm", lambda path: world[str(Path(path).relative_to(tmp_path / "pictures"))])
    for name in CAPTURES:
        (tmp_path / f"{name}.scn").write_bytes(b"")
    return ["pictures", "--captures", str(tmp_path)]


def test_the_sheet_of_the_two_filters(tmp_path):
    rng = np.random.default_rng(3)
    small = rng.integers(0, 256, (240, 320, 3), np.uint8)
    pics = {"talk-4-1.ppm": se.enlarge(small, 4), "talk-4-2.ppm": se.enlarge(small // 2, 4)}
    pics |= {f"talk-filters-{i}.ppm": se.enlarge(small // (i + 1), 6) for i in range(4)}
    assert all(set(text) <= set(se.GLYPHS) for text in se.FILTERED)
    assert se.filter_sheet(pics.__getitem__, tmp_path, "talk") == ([], "talk-filters.png")
    assert (tmp_path / "talk-filters.png").read_bytes()[16:24] == (2 * 64 * 18).to_bytes(4, "big") + (2 * (48 * 18 + 36)).to_bytes(4, "big")
    pics["talk-filters-3.ppm"] = pics["talk-filters-1.ppm"]     # FSR 1 left out where the option is on
    assert se.filter_sheet(pics.__getitem__, tmp_path, "talk")[0] == ["talk: the same window with SCALE 4 + BOTH and SCALE 4 + SMOOTH EDGES"]
    pics["talk-filters-3.ppm"] = se.enlarge(small, 4)
    with pytest.raises(se.Problem, match="a filtered window of"):
        se.filter_sheet(pics.__getitem__, tmp_path, "talk")


def test_pictures_without_a_base_is_refused(replays, capsys):
    """The comparison with BASE cannot be left out by leaving out the option: exit 1 and the reason."""
    assert se.main(replays) == 1
    out = capsys.readouterr().out
    assert "no --base: that off is BASE's picture was not checked" in out and "smooth-edges: FAIL" in out
    assert se.main([*replays, "--base", "HEAD"]) == 0           # nothing else was wrong
    assert "smooth-edges: PASS" in capsys.readouterr().out


def test_play_passes(windows):
    problems, report = judge_windows(windows)
    assert problems == [] and len(report) == 4 and "24 of 48 pixels from equal samples, 0 wrong" in report[0]


def test_the_mean_is_in_linear_light():
    big = np.zeros((2, 2, 3), np.uint8)
    big[0] = 255
    mean, same = se.block_mean(big)
    assert abs(mean[0, 0, 0] - 187.516) < 0.01 and not same[0, 0]       # half the light: 188 on screen, not 128


def test_play_refuses_a_flat_pixel_one_off(windows):
    windows["on"][200][2, 1, 0] ^= 1
    windows["switched"][200] = windows["on"][200].copy()
    assert judge_windows(windows)[0] == ["t vblank 200: 1 pixels are not the mean of the larger picture's samples"]


def test_play_refuses_a_plain_mean(windows):
    big = windows["two"][300].astype(float)
    windows["on"][300] = ((big[::2, ::2] + big[1::2, ::2] + big[::2, 1::2] + big[1::2, 1::2]) / 4).astype(np.uint8)
    assert "are not the mean" in judge_windows(windows)[0][0]


def test_play_refuses_a_stale_picture(windows):
    windows["switched"][300] = windows["on"][300].copy()
    problems, _ = judge_windows(windows)
    assert len(problems) == 1 and problems[0].startswith("t vblank 300: ") and problems[0].endswith("the run with the option off")


def test_play_refuses_an_option_that_does_nothing(windows):
    for v in (100, 200, 300):
        windows["two"][v] = np.repeat(np.repeat(windows["off"][v], 2, 0), 2, 1)
        windows["on"][v] = windows["switched"][v] = windows["off"][v]
    assert judge_windows(windows)[0] == ["t: the option changed no pixel of 3 windows"]
    assert judge_windows(windows, ())[0] == ["t: the option changed no pixel of 0 windows"]


def test_play_refuses_windows_of_other_sizes(windows):
    windows["two"][100] = windows["two"][100][:10]
    with pytest.raises(se.Problem, match="windows of"):
        judge_windows(windows)


def test_a_missing_window_is_an_error(tmp_path):
    with pytest.raises(se.Problem, match="no picture"):
        se.read_pnm(tmp_path / "window-100.ppm")


def test_no_sheets_in_the_checkout():
    class A:
        sheets = str(se.ROOT / "build/sheets")
    with pytest.raises(se.Problem, match="inside the checkout"):
        se.sheets_dir(A)


def test_the_moments_name_play_groups_once():
    names = [n for rows in se.MOMENTS.values() for n, _ in rows]
    assert set(se.MOMENTS) <= set(se.PLAY) and len(names) == len(set(names)) and not set(names) & set(se.CAPTURES)


def test_a_moment_that_is_not_captured_fails(monkeypatch, tmp_path):
    """One run that ends well without its file, one that fails: both named, and no picture is judged."""
    class A:
        group, cue, timeout, jobs, sheets = ["death"], "x", 1, 1, ""
    monkeypatch.setattr(se, "OUT", tmp_path)
    monkeypatch.setattr(se, "game_program", lambda a: "pc_game")
    monkeypatch.setattr(se, "compile_harness", lambda *a: pytest.fail("judged"))
    monkeypatch.setattr(se.sp.game_run, "disc_args", lambda *a: [])

    def run(program, timeout, log, args):
        scn = Path(args[args.index("--dump-gpu-at") + 2])
        assert "--exit-after-dumps" in args     # game_run.run gives no bound of its own: without one the game plays on until the timeout
        assert args[args.index("--audio-wav") + 1] == str(scn.with_suffix(".wav"))      # GAME OVER does not end without a sound sink
        if "fight" in scn.name:
            scn.write_bytes(b"x")
        return "game-over" not in scn.name, "said"
    monkeypatch.setattr(se.sp.game_run, "run", run)
    assert se.moments(A)[0] == ["death-game-over: no capture at pass:2900 (said)", "death-story: no capture at pass:6900 (said)"]


def test_two_moments_with_one_picture_fail():
    a, b = np.zeros((2, 2, 3), np.uint8), np.zeros((2, 2, 3), np.uint8)
    b[1, 1, 2] = 1      # the nearest other picture: one channel of one pixel, one off
    show = {"over": a, "title": a.copy(), "fight": b}
    assert se.same_pictures(["fight", "over"], show.get) == []
    assert se.same_pictures(["fight", "over", "title"], show.get) == ["title: the same picture as over: the game never got to this moment"]


def test_play_scripts_exist():
    for name, g in se.PLAY.items():
        for f in [g.get("script"), g["save"][0] if "save" in g else None]:
            assert f is None or (se.ROOT / f).is_file(), name


def test_a_group_that_never_left_the_menus_fails():
    line = "pc_game: dumped moment pass:5490 (320x240) to x.png: pass=5490 cd={} since=3 vblank=7000 stage=5\n"      # frontend.c's line
    source = (Path(se.ROOT) / "src/pc/game/frontend.c").read_text()
    assert 'printf("pc_game: dumped moment %s (%ux%u%s) to %s: pass=%u cd=%u since=%u vblank=%u stage=%d' in source and "f->o.dump_moment_text[i], area.w" in source
    boss = se.PLAY["boss"]
    assert se.judge_arrival("boss", boss, line.format(11)) == []
    assert "never got to its stage" in se.judge_arrival("boss", boss, line.format(10))[0]
    assert "does not say where" in se.judge_arrival("boss", boss, "")[0]
    assert "does not say where" in se.judge_arrival("boss", boss, line.format(11).replace("5490 (", "6995 ("))[0]
    assert [n for n, g in se.PLAY.items() if "cd" not in g] == ["intro"]


def test_cost_env_keeps_display_driver_and_uses_gpu_run():
    card_env = se.cost_env({"MML_CARD": "RTX 5080", "MML_CARD_SCREEN": ":77", "MML_VK_PRESENT": "1",
                            "WAYLAND_DISPLAY": "w0", "SDL_VIDEODRIVER": "dummy", "SDL_VIDEO_DRIVER": "offscreen"})
    assert card_env["SDL_VIDEO_DRIVER"] == "x11" and card_env["DISPLAY"] == ":77" and card_env["SDL_AUDIO_DRIVER"] == "dummy"
    assert not ({"MML_VK_PRESENT", "WAYLAND_DISPLAY", "SDL_VIDEODRIVER"} & set(card_env))
    with pytest.raises(se.Problem, match="gpu_run.py"):
        se.cost_env({"MJS_GPU": "1"})
    kept = se.cost_env({"DISPLAY": ":0"})
    assert kept == {"DISPLAY": ":0", "SDL_AUDIO_DRIVER": "dummy"}
    kept_drv = se.cost_env({"SDL_VIDEO_DRIVER": "wayland"})
    assert kept_drv == {"SDL_VIDEO_DRIVER": "wayland", "SDL_AUDIO_DRIVER": "dummy"}
    headless = se.cost_env({})
    assert headless == {"SDL_VIDEO_DRIVER": "offscreen", "SDL_AUDIO_DRIVER": "dummy"}


def test_cost_timeout_exit_and_card_checks(monkeypatch, tmp_path):
    for name in se.CAPTURES:
        (tmp_path / f"{name}.scn").write_bytes(b"x")
    ledger = tmp_path / "ledger"
    card = "NVIDIA GeForce RTX 5080"
    monkeypatch.setenv("MML_CARD", card)
    monkeypatch.setenv("MML_CARD_SCREEN", ":9")
    monkeypatch.setenv("MML_CARD_LEDGER", str(ledger))
    monkeypatch.setattr(se, "compile_harness", lambda dest: tmp_path / "tip")
    monkeypatch.setattr(se, "SCALES", (1,))

    class A:
        captures = str(tmp_path)
        passes = 5

    good_out = "".join(f"cost: scale 1 smooth edges on {tmp_path / (n + '.scn')}: 1.000 ms a frame\n" for n in se.CAPTURES)
    good_out += f"cost: scale 1 smooth edges on on {card}: 1.000 ms a frame over all captures\n"
    good_err = f"pc_game: video=x11 renderer=vulkan ({card})\n"
    seen = []

    def fake_run(cmd, env, capture_output, text, timeout):
        seen.append((cmd, env["SDL_VIDEO_DRIVER"], env["DISPLAY"], timeout))
        return se.subprocess.CompletedProcess(cmd, 0, good_out, good_err)
    monkeypatch.setattr(se.subprocess, "run", fake_run)
    problems, _ = se.cost(A)
    assert problems == [] and len(seen) == 2 and all(t == 150 and drv == "x11" and dsp == ":9" for _, drv, dsp, t in seen)

    # timeout fails closed
    def fake_timeout(cmd, **_):
        raise se.subprocess.TimeoutExpired(cmd, 150)
    monkeypatch.setattr(se.subprocess, "run", fake_timeout)
    problems, _ = se.cost(A)
    assert len(problems) == 2 and all("timed out after 150 s" in p for p in problems)

    # CPU presenter on stderr fails closed
    bad_err = "pc_game: video=x11 renderer=vulkan (llvmpipe)\n"
    monkeypatch.setattr(se.subprocess, "run", lambda cmd, **_: se.subprocess.CompletedProcess(cmd, 0, good_out, bad_err))
    problems, _ = se.cost(A)
    assert len(problems) == 2 and all("llvmpipe" in p for p in problems)

    # CPU drawer on stdout fails closed
    bad_out = good_out.replace(card, "llvmpipe")
    monkeypatch.setattr(se.subprocess, "run", lambda cmd, **_: se.subprocess.CompletedProcess(cmd, 0, bad_out, good_err))
    problems, _ = se.cost(A)
    assert len(problems) == 2 and all("llvmpipe" in p for p in problems)

    # non-zero exit fails closed
    monkeypatch.setattr(se.subprocess, "run", lambda cmd, **_: se.subprocess.CompletedProcess(cmd, 1, good_out, good_err))
    problems, _ = se.cost(A)
    assert len(problems) == 2 and all("exit status 1" in p for p in problems)
