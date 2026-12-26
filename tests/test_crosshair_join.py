"""The judge of tools/pc/crosshair_join.py on logs made up here: what it must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import crosshair_join as join

YAW = [0, 20, 40, 60, 80, 100, 120, 140]     # he turns on every pass, so each page has a place of its own


def spot(yaw):
    """By hand: 1800 units ahead, the camera 3600 behind the muzzle's axis, screen distance 320."""
    a = yaw * math.tau / 4096
    return 160 + 320 * (-1800 * math.sin(a)) / (3600 - 1800 * math.cos(a)), 120.0


def log(change=None, passes=len(YAW)):
    """One picture a pass, of the page the pass before drew. change(n, p, v) may spoil pass n's row or its picture's."""
    lines = []
    for n in range(passes):
        p = dict(n=n, ram=f"{n:x}", main=3, stage=0, scene=0, kind=1, act=0, anim=0, pad=1, mouse=1, fire=0, yaw=YAW[n], pitch=0, life=9, locked=0, x=0, z=0, reach=1800, armed=1)
        x, y = spot(YAW[n - 1]) if n else (160, 120)
        v = dict(vblank=n, n=n, y=256 * ((n + 1) % 2), w=320, h=240, deep=0, black=0, bars=4 if n else 0, cx=round((x - 160) * 100), cy=round((y - 120) * 100),
                 spread=0, main=3, kind=1, act=0, anim=0, options=0, skip=0, owner=0, focus=1, scheme=1, window=0, scene=0, armed=1, rgb=f"{n:x}")
        if change:
            change(n, p, v)
        p.setdefault("graze", p["reach"])
        lines.append("P " + " ".join(str(p[k]) for k in join.P_FIELDS) + " 0 0 0 4096 0 0 0 4096 0 0 0 4096 0 0 3600 320 10485760 7864320 0")
        lines.append(f"D {n + 1} {256 * (n % 2)}")
        lines.append("V " + " ".join(str(v[k]) for k in join.V_FIELDS))
    return "\n".join(lines)


def judged(change=None):
    return join.judge(join.read(log(change)))


def test_a_right_run_is_accepted():
    pics = judged()
    assert [p["bars"] for p in pics] == [0] + [4] * 7 and max(p["off"] for p in pics) < 0.1
    assert len({round(p["at"][0]) for p in pics[1:]}) == 7      # the places differ, so a wrong page cannot pass


def test_a_place_of_another_pass_is_refused():
    def late(n, p, v):
        if n > 1:
            v["cx"] = round((spot(YAW[n - 2])[0] - 160) * 100)
    with pytest.raises(ValueError, match="6 of 8 pictures wrong"):
        judged(late)


@pytest.mark.parametrize("pitch", [40, -40])
def test_the_pitch_has_the_sign_of_the_games_launch(pitch):
    """By hand from Projectile_init_homing: the shot's y speed is the pitch's sine and y grows downwards. The other way up is refused."""
    a = abs(pitch) * math.tau / 4096
    down = 320 * 1800 * math.sin(a) / (3600 - 1800 * math.cos(a)) * (1 if pitch > 0 else -1)
    assert abs(down) > 19

    def tilt(way):
        def change(n, p, v):
            p.update(yaw=0, pitch=pitch)
            v.update(cx=0, cy=round(way * down * 100) if n else 0)
        return change
    assert max(p["off"] for p in judged(tilt(1))) < 0.1
    with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
        judged(tilt(-1))


@pytest.mark.parametrize("bars", [0, 1, 3, 5, 8])
def test_a_missing_or_extra_bar_is_refused(bars):
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(lambda n, p, v: n == 5 and v.update(bars=bars))


def test_bars_that_do_not_share_a_centre_are_refused():
    with pytest.raises(ValueError, match="1 of 8 pictures wrong"):
        judged(lambda n, p, v: n == 5 and v.update(spread=1))


HIDERS = [dict(armed=0), dict(options=1), dict(skip=1), dict(focus=0), dict(scheme=0), dict(owner=2), dict(main=4), dict(main=9), dict(kind=2), dict(kind=3),
          *(dict(act=a) for a in (3, 0xB, 0xC, 0xD, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14)), dict(act=8, anim=0x25), dict(act=8, anim=0x29)]


@pytest.mark.parametrize("why", HIDERS, ids=str)
def test_a_crosshair_kept_through_what_hides_it_is_refused(why):
    with pytest.raises(ValueError, match="pictures wrong, first at pass 4 .* 4 bars .* expected 0"):
        judged(lambda n, p, v: n == 4 and v.update(why))


@pytest.mark.parametrize("why", HIDERS, ids=str)
def test_the_old_place_after_what_hid_it_is_refused(why):
    """Hidden on picture 4; picture 5 shows the page drawn before that: it must stay empty until a pass drawn since is shown."""
    def hide(n, p, v):
        if n == 4:
            v.update(why, bars=0)
            p.update({k: x for k, x in why.items() if k in p})
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(hide)


@pytest.mark.parametrize("act", [0, 1, 2, 4, 5, 6, 7, 8, 9, 0xA, 0xE])
def test_no_crosshair_in_an_action_that_keeps_it_is_refused(act):
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(lambda n, p, v: (p.update(act=act), v.update(act=act), n == 5 and v.update(bars=0)))


def test_an_action_outside_the_table_is_refused():
    with pytest.raises(ValueError, match="no such action 0x15"):
        judged(lambda n, p, v: p.update(act=0x15))


def test_a_shot_in_an_action_without_one_is_refused():
    with pytest.raises(ValueError, match="a shot started in action 0xb"):
        judged(lambda n, p, v: (p.update(act=0xB, fire=0x40 * (n > 3)), v.update(act=0xB, bars=0)))


def test_a_mark_past_what_stops_the_shot_is_refused():
    """By hand: a wall 900 units ahead, the camera 3600 behind. The mark on the wall is right, the mark at the shot's full range is not."""
    def wall(at):
        def change(n, p, v):
            p.update(yaw=100, reach=900)
            a = 100 * math.tau / 4096
            v.update(cx=round(100 * 320 * (-at * math.sin(a)) / (3600 - at * math.cos(a))) if n else 0)
        return change
    assert max(p["off"] for p in judged(wall(900))) < 0.1
    with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
        judged(wall(1800))


def test_the_mark_may_stand_where_the_way_brushes_a_wall_and_nowhere_else():
    """By hand: the shot stops 987 units out, a point one unit beside its way at 912. Right from there to the stop; 10 units nearer or further are 3 pixels or more."""
    def seen(at, **row):
        def change(n, p, v):
            p.update(yaw=64, reach=987, **row)
            a = 64 * math.tau / 4096
            v.update(cx=round(100 * 320 * (-at * math.sin(a)) / (1200 - at * math.cos(a))) if n else 0)
        text = log(change).replace(" 0 0 3600 320 ", " 0 0 1200 320 ")
        return join.judge(join.read(text))
    for at in (912, 950, 987):
        assert max(p["off"] for p in seen(at, graze=912)) < 0.1
    assert sum(p["brushed"] for p in seen(912, graze=912)) == 7 and not any(p["brushed"] for p in seen(987, graze=912))
    for at, graze in ((902, 912), (997, 912), (912, 987), (950, 987)):
        with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
            seen(at, graze=graze)


@pytest.mark.parametrize("graze, reach", [(901, 900), (800, 900), (-1, 900), (0, -1)])
def test_a_graze_outside_the_stopped_step_is_refused(graze, reach):
    with pytest.raises(ValueError, match=f"no such graze {graze} at reach {reach}"):
        join.read(log(lambda n, p, v: n == 4 and p.update(graze=graze, reach=reach)))
    join.read(log(lambda n, p, v: n == 4 and p.update(graze=801, reach=900)))


def test_a_town_case_needs_a_picture_where_the_mark_was_due_but_for_the_weapon():
    town = join.TOWN["without a weapon: none"]
    assert not town(judged())
    gone = lambda n, p, v: n > 3 and (p.update(armed=0), v.update(armed=0, bars=0))      # noqa: E731
    assert town(judged(gone))
    assert not town(judged(lambda n, p, v: (gone(n, p, v), p.update(mouse=0), v.update(bars=0))))


def test_a_due_mark_without_a_reach_is_an_error():
    with pytest.raises(ValueError, match="pass 3: a crosshair is due and the log has no reach"):
        judged(lambda n, p, v: n == 3 and p.update(reach=-1))
    judged(lambda n, p, v: n == 3 and p.update(reach=-1, pad=0) or n in (3, 4) and v.update(bars=0))      # none is due


@pytest.mark.parametrize("kind", [0, 1, 2, 3])
def test_the_four_modes_are_known(kind):
    judged(lambda n, p, v: (p.update(kind=kind), v.update(kind=kind, bars=4 if n and kind == 1 else 0)))


@pytest.mark.parametrize("row", ["P", "V"])
@pytest.mark.parametrize("more", [{}, dict(options=1), dict(scheme=0)], ids=str)
@pytest.mark.parametrize("kind", [-1, 4, 255])
def test_an_unknown_mode_is_refused_also_with_no_bars(row, more, kind):
    """Pass 4 has no crosshair, so only the mode itself is wrong; whatever else hides it does not excuse the mode."""
    with pytest.raises(ValueError, match=f"no such mode {kind}"):
        judged(lambda n, p, v: n == 4 and (v.update(bars=0, **more), (p if row == "P" else v).update(kind=kind)))


@pytest.mark.parametrize("word", ["2", "-1", "00", "x"])
def test_a_last_word_other_than_0_or_1_does_not_excuse_a_missing_draw_page(word):
    lines = log().splitlines()
    lines[9] = lines[9][:-1] + word
    del lines[10]
    with pytest.raises(ValueError, match="the last word is neither 0 nor 1"):
        join.read("\n".join(lines))


@pytest.mark.parametrize("field", join.P_FLAGS + join.V_FLAGS)
@pytest.mark.parametrize("value", [-1, 2])
def test_a_flag_other_than_0_or_1_is_refused(field, value):
    for good in (0, 1):
        join.read(log(lambda n, p, v: n == 4 and (p if field in join.P_FLAGS else v).update({field: good})))
    with pytest.raises(ValueError, match=f"{field} is neither 0 nor 1"):
        join.read(log(lambda n, p, v: n == 4 and (p if field in join.P_FLAGS else v).update({field: value})))


@pytest.mark.parametrize("change, what", [(dict(owner=3), "no such owner 3"), (dict(owner=-1), "no such owner -1"), (dict(reach=1801), "no such reach 1801"),
                                          (dict(reach=-2), "no such reach -2")], ids=str)
def test_an_owner_or_a_reach_out_of_range_is_refused(change, what):
    with pytest.raises(ValueError, match=what):
        join.read(log(lambda n, p, v: n == 4 and (v if "owner" in change else p).update(change)))


@pytest.mark.parametrize("n, what", [(9, "a D of pass 4 too many"), (10, "missing D"), (11, "missing V")])
def test_a_missing_row_is_refused(n, what):
    lines = log().splitlines()
    del lines[n]
    with pytest.raises(ValueError, match=what):
        join.read("\n".join(lines))


def test_a_draw_page_set_twice_is_refused():
    lines = log().splitlines()
    with pytest.raises(ValueError, match="too many after pass 3"):
        join.read("\n".join(lines[:11] + [lines[10]] + lines[11:]))


def test_no_draw_page_is_needed_only_where_the_game_sets_none():
    lines = log().splitlines()
    lines[9] = lines[9][:-1] + "1"
    with pytest.raises(ValueError, match="too many after pass 3"):
        join.read("\n".join(lines))
    del lines[10]
    join.read("\n".join(["D 0 0", "D 0 256"] + lines))      # and what comes before the first pass is not the game's


@pytest.mark.parametrize("line", ["V 1 2 3", "P 1 2", "D 4", "D 4 0 1", "X 1 2", "V " + "x " * 24])
def test_a_line_it_cannot_parse_is_refused(line):
    with pytest.raises(ValueError):
        join.read(log() + "\n" + line)


@pytest.mark.parametrize("keep", ["", "P", "PD", "PV", "DV"])
def test_a_log_without_a_kind_of_row_is_refused(keep):
    with pytest.raises(ValueError, match="only|missing D"):
        join.read("\n".join(x for x in log().splitlines() if x[0] in keep))


def test_the_twin_finds_one_word_of_memory_one_picture_and_a_short_run():
    a = join.read(log())
    join.twin(a, join.read(log()))
    for change, what in ((lambda n, p, v: n == 6 and p.update(ram="ff"), "ram difference at pass 6"), (lambda n, p, v: n == 6 and v.update(rgb="ff"), "rgb difference at pass 6")):
        with pytest.raises(ValueError, match=what):
            join.twin(a, join.read(log(change)))
    with pytest.raises(ValueError, match="8 against 7"):
        join.twin(a, join.read(log(passes=7)))


def test_a_case_that_did_not_get_there_is_no_pass():
    pics = judged()
    assert not join.bare(join.acts(0xB))(pics) and not join.after(pics, join.acts(0xB)) and not join.shown(join.acts(0xE))(pics)
    assert not join.moved_places(pics)


def test_what_came_before_the_first_crosshair_is_not_gone_through():
    """The load at the start of every run is not the load the case is about; a later one with a crosshair on both sides is."""
    load = lambda p: p["main"] in (1, 2)                                                # noqa: E731
    rows = lambda *bars: [dict(bars=b, main=m) for b, m in bars]                        # noqa: E731
    assert not join.after(rows((0, 1), (4, 3), (4, 3)), load)
    assert not join.after(rows((0, 1), (4, 3), (0, 1), (0, 3)), load)
    assert join.after(rows((0, 1), (4, 3), (0, 1), (4, 3)), load)


def test_a_cut_route_is_never_seen_half_written():
    """The runs of a case start together and write the same file: a reader finds it whole every time."""
    args = join.route("death", 1395)
    whole = Path(args[1]).read_text()
    assert whole.startswith("pass:235 START,6\n") and max(int(x[5:].split()[0]) for x in whole.splitlines()) < 1395
    with ThreadPoolExecutor(5) as pool:
        writers = [pool.submit(lambda: [join.route("death", 1395) for _ in range(200)]) for _ in range(4)]
        reads = 0
        while not all(w.done() for w in writers) or reads < 200:
            assert Path(args[1]).read_text() == whole
            reads += 1
        for w in writers:
            w.result()


def test_a_fault_starts_from_the_sound_game_not_from_the_fault_before_it(monkeypatch, tmp_path):
    """The made-up game is what its source was when ninja last ran: without a build after the first fault is taken back, the second finds it broken."""
    source, game = tmp_path / "source.c", tmp_path / "game"
    source.write_text("sound")

    def ninja(cmd, **_):
        assert cmd[0] == "ninja"
        game.write_text(source.read_text())
        return subprocess.CompletedProcess(cmd, 0, "", "")

    def test(program, folder, case, twins):
        if game.read_text() != "sound":
            raise ValueError("1 of 8 pictures wrong")
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setattr(join.subprocess, "run", ninja)
    monkeypatch.setattr(join, "build", lambda folder: folder)
    monkeypatch.setattr(join, "test", test)
    monkeypatch.setattr(join, "FAULTS", {"one": ("case", [("source.c", "sound", "broken")]), "blind": ("case", [("source.c", "sound", "sound")])})
    join.fault("one")
    assert source.read_text() == "sound" and game.read_text() == "broken"
    join.fault("one")
    with pytest.raises(RuntimeError, match="the check stayed green"):
        join.fault("blind")
    monkeypatch.setattr(join.subprocess, "run", lambda cmd, **_: subprocess.CompletedProcess(cmd, 1, "no", ""))
    with pytest.raises(RuntimeError, match="does not build"):
        join.fault("one")


def test_a_route_can_wait_before_its_last_presses():
    """By hand from the press file: the door's two presses of passes 3967 and 3973 come 24 later, those before stay, and the plain cut is another file."""
    late, plain = (Path(join.route("area2", 4000, *w)[1]) for w in (((3966, 24),), ()))
    assert late != plain and plain.read_text().endswith("pass:3961 L1,4\npass:3967 CIRCLE,4\npass:3973 CIRCLE,4\n")
    assert late.read_text() == plain.read_text().replace("pass:3967 ", "pass:3991 ").replace("pass:3973 ", "pass:3997 ")


def at_yaw(yaw, n5):
    """He looks at `yaw` on every pass; picture 5 is spoiled with n5."""
    def change(n, p, v):
        p.update(yaw=yaw)
        v.update(cx=round((spot(yaw)[0] - 160) * 100) if n else 0)
        if n == 5:
            v.update({k: v[k] + x if k == "cx" else x for k, x in n5.items()})
    return change


def test_a_missing_crosshair_is_excused_only_at_the_very_border():
    """EDGE is 4 pixels: by hand, the last heading nearer than that to the left border is excused and counted, the one before it is not."""
    near = next(y for y in range(1, 700) if spot(y)[0] <= 4)
    assert spot(near - 1)[0] > 4 and spot(near)[0] > 3
    assert [p["unsure"] for p in judged(at_yaw(near, dict(bars=0)))].count(True) == 7
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(at_yaw(near - 1, dict(bars=0)))


def test_the_place_may_be_off_by_the_tolerance_and_no_more():
    """TOLERANCE is 2.5 pixels, also on a black picture and at the border, where only the count is excused."""
    near = next(y for y in range(1, 700) if spot(y)[0] <= 4)
    for yaw, more in ((60, {}), (60, dict(black=1)), (near, {})):
        judged(at_yaw(yaw, dict(cx=240, **more)))
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(at_yaw(yaw, dict(cx=260, **more)))


def test_a_black_picture_excuses_only_itself():
    assert [p["unsure"] for p in judged(lambda n, p, v: n == 5 and v.update(bars=0, black=1))] == [False] * 5 + [True] + [False] * 2
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 6"):
        judged(lambda n, p, v: (n == 5 and v.update(black=1), n == 6 and v.update(bars=0)))


WRONG = ValueError("3 of 9 pictures wrong, first at pass 4; all by mode/action: {'1/0xb': 3}")
FAULT_RUNS = [      # the source, which build fails (0: none; 1: the sound game's, 2: the broken one's), what the runs without and with the fault raise, the modes it must name, what comes of it
    ("old", 0, [None, WRONG], [], None), ("old", 0, [None, WRONG], ["'1/0xb'"], None), ("old", 0, [None, ValueError("menus-on: exit 10\n")], [], None),
    ("old", 0, [WRONG], [], "proves nothing"), ("new", 0, [None], [], "0 sites"), ("old old", 0, [None], [], "2 sites"), ("old", 1, [], [], "does not build"), ("old", 2, [None], [], "does not build"),
    ("old", 0, [None, None], [], "stayed green"), ("old", 0, [None, WRONG], ["'2/0x0'"], "red, but not at"),
    ("old", 0, [None, ValueError("menus: not gone through: ['x']")], [], "not gone through"), ("old", 0, [None, ValueError("menus-on: exit 7\n")], [], "exit 7")]


@pytest.mark.parametrize("source, code, runs, names, what", FAULT_RUNS)
def test_a_planted_fault_counts_only_when_the_check_goes_red_for_it(tmp_path, monkeypatch, capsys, source, code, runs, names, what):
    """Each way a fault can prove nothing ends in an error, and the source is put back every time."""
    (tmp_path / "a.c").write_text(source)
    seen = []

    def run(*_, **__):
        seen.append((tmp_path / "a.c").read_text())
        result = runs[len(seen) - 1]
        if result:
            raise result
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setitem(join.FAULTS, "x", ("menus", [("a.c", "old", "new")], *names))
    monkeypatch.setattr(join, "build", lambda folder: None)
    monkeypatch.setattr(join, "test", run)
    made = []
    monkeypatch.setattr(join.subprocess, "run", lambda *_, **__: made.append(1) or join.subprocess.CompletedProcess([], len(made) == code, "", ""))
    if what:
        with pytest.raises((RuntimeError, ValueError), match=what):
            join.fault("x")
    else:
        join.fault("x")
        assert "fault x: RED" in capsys.readouterr().out and seen == ["old", "new"]
    assert (tmp_path / "a.c").read_text() == source and len(seen) == len(runs)


@pytest.mark.parametrize("spoil", ["", "static char *words[8000]; static char *words[8000];"])
def test_a_probe_that_no_longer_fits_the_player_is_refused(tmp_path, monkeypatch, spoil):
    """A site of tests/pc_options_live.c that is gone, or there twice, is an error, not a probe with a part missing."""
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/pc_options_live.c").write_text((ROOT / "tests/pc_options_live.c").read_text().replace("static char *words[8000];", spoil))
    monkeypatch.setattr(join, "ROOT", tmp_path)
    with pytest.raises(ValueError, match="probe site 'static char"):
        join.build(tmp_path / "out")


@pytest.mark.parametrize("body, what", [("exit 7", "exit 7"), ("kill -9 $$", "exit -9"), ("exit 0", None)])
def test_a_game_that_failed_or_left_no_log_is_refused(tmp_path, monkeypatch, body, what):
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    game = tmp_path / "game"
    game.write_text(f"#!/bin/sh\n{body}\n")
    game.chmod(0o755)
    (tmp_path / "menus-on.log").write_text(log())      # an earlier run's log must not be read as this one's
    with pytest.raises(ValueError if what else FileNotFoundError, match=what):
        join.record(game, tmp_path, "menus")


VK_GOOD = (
    "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n"
    "pc_game: video=offscreen renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n"
    "gpu_select: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits)) frames=12 commands=180 fallbacks=0\n"
)


def test_judge_renderer_accepts_good_vulkan_log():
    problems, summary = join.judge_renderer(VK_GOOD)
    assert problems == [] and summary == "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))"


@pytest.mark.parametrize("text, want", [
    # Real fallback: Vulkan GPU cannot start -> original renderer (renderer_opt.c:117 + video.c:239 + gpu_select.c:2364)
    ("pc_game: Vulkan cannot start: no Vulkan driver; using the original renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=original frames=12 commands=180 fallbacks=0\n",
     "using the original renderer"),
    # Real fallback: crash-guard skipped Vulkan -> original renderer (renderer_opt.c:138)
    ("pc_game: the last start with the High resolution renderer did not finish; using the original renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=original frames=12 commands=180 fallbacks=0\n",
     "using the original renderer"),
    # Real fallback: window presenter cannot start on Vulkan -> standard SDL renderer (video.c:144 + video.c:239 + render_scale.c:257)
    ("pc_game: renderer=vulkan (llvmpipe)\n"
     "pc_game: Vulkan cannot start: the window has no Vulkan surface; using the standard renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "pc_game: the window shows the picture at the original size: it is not shown through Vulkan\n"
     "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n",
     "window fell back to non-Vulkan renderer"),
    # Window fell back to software without printing Vulkan cannot start (previously missed by vk_shadow.judge_switch)
    ("pc_game: renderer=vulkan (llvmpipe)\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n",
     "window fell back to non-Vulkan renderer"),
    # Real fallback: Vulkan presenter stopped mid-run (video.c:151)
    (VK_GOOD + "pc_game: Vulkan stopped: device lost; using the standard renderer\n", "Vulkan stopped"),
    # Real fallback: device lost and restarted (video_vk.c:99)
    (VK_GOOD + "pc_game: Vulkan: device lost; started again on llvmpipe\n", "started again on"),
    # Real fallback: non-zero gpu_select fallbacks
    (VK_GOOD.replace("fallbacks=0", "fallbacks=1"), "1 fallbacks"),
    # Zero frames drawn
    (VK_GOOD.replace("frames=12", "frames=0"), "no frame was drawn"),
    # Missing start line
    ("\n".join(VK_GOOD.splitlines()[1:]), "0 lines for start of drawing"),
    # Missing window line
    ("\n".join([VK_GOOD.splitlines()[0], VK_GOOD.splitlines()[2]]), "0 lines for window presenter"),
    # Out of order
    ("\n".join([VK_GOOD.splitlines()[1], VK_GOOD.splitlines()[0], VK_GOOD.splitlines()[2]]), "out of order"),
    # Unexpected renderer line
    (VK_GOOD + "pc_game: renderer=other\n", "unexpected renderer line"),
])
def test_judge_renderer_refuses_fallbacks_and_bad_logs(text, want):
    problems, _ = join.judge_renderer(text)
    assert problems and want in "; ".join(problems), problems


def test_record_with_vulkan_refuses_fallback_and_accepts_good_log(tmp_path, monkeypatch):
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    monkeypatch.setattr(join, "RENDERER", ["--renderer", "vulkan"])
    game = tmp_path / "game"
    err_file = tmp_path / "fake.err"
    good_log = log()
    game.write_text(
        "#!/bin/sh\n"
        "cat > \"$LIVE_LOG\" <<'EOF'\n" + good_log + "\nEOF\n"
        f"cat '{err_file}' >&2\n"
    )
    game.chmod(0o755)
    err_file.write_text(VK_GOOD)
    assert join.record(game, tmp_path, "menus")
    fallback_err = (
        "pc_game: renderer=vulkan (llvmpipe)\n"
        "pc_game: video=offscreen renderer=software startup=default\n"
        "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n"
    )
    err_file.write_text(fallback_err)
    with pytest.raises(ValueError, match="window fell back to non-Vulkan renderer"):
        join.record(game, tmp_path, "menus")
