"""The judge of tools/pc/crosshair_join.py on logs made up here: what it must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path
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
        p = dict(n=n, ram=f"{n:x}", main=3, stage=0, scene=0, kind=1, act=0, anim=0, pad=1, mouse=1, fire=0, yaw=YAW[n], pitch=0, life=9, locked=0, x=0, z=0)
        x, y = spot(YAW[n - 1]) if n else (160, 120)
        v = dict(vblank=n, n=n, y=256 * ((n + 1) % 2), w=320, h=240, deep=0, black=0, bars=4 if n else 0, cx=round((x - 160) * 100), cy=round((y - 120) * 100),
                 spread=0, main=3, kind=1, act=0, anim=0, options=0, skip=0, owner=0, focus=1, scheme=1, window=0, scene=0, rgb=f"{n:x}")
        if change:
            change(n, p, v)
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


HIDERS = [dict(options=1), dict(skip=1), dict(focus=0), dict(scheme=0), dict(owner=2), dict(main=4), dict(main=9), dict(kind=2), dict(kind=3),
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


@pytest.mark.parametrize("line", ["V 1 2 3", "P 1 2", "D 4", "D 4 0 1", "X 1 2", "V " + "x " * 23])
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


def test_a_route_can_wait_before_its_last_presses():
    """By hand from the press file: the door's two presses of passes 3967 and 3973 come 24 later, those before stay, and the plain cut is another file."""
    late, plain = (Path(join.route("area2", 4000, *w)[1]) for w in (((3966, 24),), ()))
    assert late != plain and plain.read_text().endswith("pass:3961 L1,4\npass:3967 CIRCLE,4\npass:3973 CIRCLE,4\n")
    assert late.read_text() == plain.read_text().replace("pass:3967 ", "pass:3991 ").replace("pass:3973 ", "pass:3997 ")


@pytest.mark.parametrize("body, what", [("exit 7", "exit 7"), ("kill -9 $$", "exit -9"), ("exit 0", None)])
def test_a_game_that_failed_or_left_no_log_is_refused(tmp_path, monkeypatch, body, what):
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    game = tmp_path / "game"
    game.write_text(f"#!/bin/sh\n{body}\n")
    game.chmod(0o755)
    (tmp_path / "menus-on.log").write_text(log())      # an earlier run's log must not be read as this one's
    with pytest.raises(ValueError if what else FileNotFoundError, match=what):
        join.record(game, tmp_path, "menus")
