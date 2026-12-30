"""The judge of tools/pc/upscale_play.py on made-up records (no card, no game): every rule accepts what it should and refuses the nearest thing
it should not, with its own reason."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import types
from pathlib import Path

import numpy as np
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))

import upscale_play as u  # noqa: E402


def records(n=200, start=60):
    """A picture every two vertical blanks that runs across the window; out of the library from `start` on, a little off."""
    off = np.zeros(n, u.ROW)
    off["vblank"], off["made"], off["w"], off["h"], off["at"] = np.arange(1, n + 1), np.arange(n) // 2 + 1, 640, 480, -1
    x = np.arange(32)[None, None, :, None]
    phase = (np.arange(n) // 2)[:, None, None, None]
    off["grid"] = ((x * 8 + phase * 12) % 256).astype(np.uint8)
    off["hash"] = 1000 + np.arange(n) // 2
    on = off.copy()
    off["wanted"], on["wanted"] = -1, 1
    ours = np.arange(n) >= start
    on["serial"][ours], on["begun"][ours] = on["made"][ours], on["made"][ours]
    on["grid"][ours] = np.clip(on["grid"][ours].astype(np.int16) + 1, 0, 255)
    on["hash"][ours] += 5000
    on["reset"][[start, start + 1, 100, 101]] = 1
    return off, on


def test_the_record_is_the_programs():
    source = (ROOT / "tests/pc_upscale_play.c").read_text()
    assert u.ROW.itemsize == 48 + 24 * 32 * 3 and "sizeof(Row) == 48 + LINES * COLUMNS * 3" in source
    fields = re.search(r"typedef struct \{\n(.*?)\} Row;", source, re.S)[1]
    names = [n for line in re.findall(r"^    (?:u32|s32|u64|s64|u8) ([^;]+);", fields, re.M) for n in re.findall(r"[a-z_]+", line)]
    assert names == ["vblank", "pass", "w", "h", "wanted", "serial", "made_in", "reset", "hash", "at", "grid"] and len(names) == len(u.ROW.names)


def test_the_drawn_scale_is_the_plans_table_and_the_games():
    text = (ROOT / "docs/design-2.0/upscalers-plan.md").read_text()
    rows = re.findall(r"^\| (Original|\dx) \(\d+x\d+\) \| (.+) \|$", text, re.M)
    assert [r[0] for r in rows] == ["Original", "2x", "3x", "4x", "6x", "8x"]
    for name, cells in rows:
        scale = 1 if name == "Original" else int(name[0])
        assert [c.strip() for c in cells.split("|")] == [f"{320 * u.drawn(q, scale)}x{240 * u.drawn(q, scale)}" for q in u.TENTHS]


def test_a_good_record_passes_every_rule():
    off, on = records()
    u.paired(off, on)
    assert u.plain(off, on) == (60, 0)
    ours, far, worst, part, asked = u.near(off, on)
    assert ours == 140 and far <= worst <= 1 and part <= 1 and asked > 100


@pytest.mark.parametrize("what,reason", [("missing", "other vertical blanks"), ("window", "windows are not of one size"), ("order", "out of order"), ("off", "out of the library"),
                                         ("empty", "no pictures")])
def test_records_that_do_not_belong_together(what, reason):
    off, on = records()
    if what == "missing":
        on = on[:-1]
    elif what == "window":
        on["w"][5] = 800
    elif what == "order":
        off["vblank"][5] = on["vblank"][5] = 1
    elif what == "off":
        off["serial"][5] = 1
    else:
        off, on = off[:0], on[:0]
    with pytest.raises(ValueError, match=reason):
        u.paired(off, on)


def test_a_picture_shown_as_drawn_is_offs_to_the_last_bit():
    off, on = records()
    on["hash"][30] ^= 1
    with pytest.raises(ValueError, match="plain: the picture of vblank 31"):
        u.plain(off, on)
    # the one exception: the last picture drawn shifted, right after the library's
    off, on = records()
    on["serial"][120:140], on["reset"][120:140] = 0, 0
    on["hash"][120:122], on["hash"][122:140] = 77, off["hash"][122:140]
    on["grid"][120:140] = off["grid"][120:140]
    assert u.plain(off, on) == (80, 2)
    on["hash"][122:124] = 78      # but not two of them
    with pytest.raises(ValueError, match="plain: the picture of vblank 123"):
        u.plain(off, on)
    on["hash"][122:124] = off["hash"][122:124]
    on["grid"][120:122] = 0       # and not another picture altogether
    with pytest.raises(ValueError, match="plain: the picture of vblank 121"):
        u.plain(off, on)


def test_near_blank_and_stale():
    off, on = records()
    on["grid"][150] = 90
    with pytest.raises(ValueError, match="blank at vblank 151"):
        u.near(off, on)
    off, on = records()
    on["grid"][150] = off["grid"][148]
    with pytest.raises(ValueError, match="stale at vblank 151"):
        u.near(off, on)
    off, on = records()
    on["grid"][150] = np.clip(off["grid"][150].astype(np.int16) + 5, 0, 255)
    with pytest.raises(ValueError, match="near: at vblank 151"):
        u.near(off, on)
    off, on = records()
    on["grid"][150, 3, 3] = np.where(off["grid"][150, 3, 3] > 128, 0, 255)
    with pytest.raises(ValueError, match="in one part"):
        u.near(off, on)
    off, on = records()
    on["serial"][:] = 0
    with pytest.raises(ValueError, match="only 0 pictures out of the library"):
        u.near(off, on)
    off, on = records()             # nothing moves: nobody can say whether a picture is old
    off["grid"], on["grid"] = off["grid"][0], off["grid"][0]
    with pytest.raises(ValueError, match="only 0 pictures with something moving"):
        u.near(off, on)


def test_what_stands_still_settles():
    off, on = records()
    assert u.still(off, on, 24) == (0, 0, 0)
    off["grid"][100:160, :6, :7] = 50                       # a corner stands, the rest runs on: 4 x 5 parts have only standing ones around them
    on["grid"][100:160, :6, :7] = 51
    on["grid"][100:125, 0, 0] = np.arange(27, 52)[:, None]  # it may drift a little,
    on["grid"][105, 0, 0] = 0                               # and jump while it settles
    on["grid"][100:160, 4, 5] = np.arange(60)[:, None]      # and at the edge, beside what moves
    on["grid"][130, 1, 1] = 53                              # by 2
    assert u.still(off, on, 24) == (20, 20 * 59, 2)
    with pytest.raises(ValueError, match="still: the part 0,0 of vblanks 102 to 160 moves by .* after 4 of them, at vblank 107"):
        u.still(off, on, 4)                                 # the same jump, asked about
    assert u.still(off, on, 48) == (0, 0, 0)                # too short to ask about after so long a round
    on["grid"][150, 0, 0] = 48
    with pytest.raises(ValueError, match="still: the part 0,0 of vblanks 102 to 160 moves by 3 after 24 of them, at vblank 151"):
        u.still(off, on, 24)
    on["grid"][150, 0, 0] = 51
    on["serial"][130:134] = 0                               # shown as drawn on the way: what comes after settles anew, and too short to ask about
    assert u.still(off, on, 13) == (20 * 2, 20 * (29 + 25), 1)


def test_a_standing_part_may_move_by_2_and_not_by_3():
    off, on = records()
    off["grid"][100:160, :6, :7], on["grid"][100:160, :6, :7] = 50, 51
    on["grid"][150, 0, 0] = 49
    assert u.still(off, on, 24) == (20, 20 * 59, 2)
    on["grid"][150, 0, 0] = 48                              # the nearest that is refused
    with pytest.raises(ValueError, match="moves by 3 after 24 of them, at vblank 151"):
        u.still(off, on, 24)
    on["grid"][140:154, 1, 1] = np.where(np.arange(14) % 2, 51, 48)[:, None]
    on["grid"][155, 2, 3] = 44                              # the last part asked is the worst: named first, however many others there are
    with pytest.raises(ValueError, match=r"the part 3,2 of .* moves by 7 after .* 3 such parts, .*: \[\(102, 156, 7\), "):
        u.still(off, on, 24)


def shaking(*parts):
    """A standing corner whose named parts (x, y, step) jump once, well after they settled."""
    off, on = records()
    off["grid"][100:160, :6, :7], on["grid"][100:160, :6, :7] = 50, 51
    for x, y, step in parts:
        on["grid"][150:, y, x] = 51 + step
    return off, on


def test_a_named_remainder_takes_what_was_measured_and_no_more():
    named = {(0, 0): (1, 3), (2, 1): (1, 5)}
    for parts in ([(0, 0, 3), (2, 1, 5)], [(0, 0, 3), (2, 1, 4)], [(2, 1, 5)], []):      # as measured, and better
        off, on = shaking(*parts)
        assert u.still(off, on, 24, named)[2] == max((p[2] for p in parts), default=0)
    for parts, says in (([(0, 0, 4), (2, 1, 5)], "the part 0,0 moves in 1 stretches by 4 at most, 1 by 3 are named"),       # a larger step, though not the largest of the run
                        ([(0, 0, 3), (3, 3, 3)], "the part 3,3 moves in 1 stretches by 3 at most, 0 by 2 are named")):      # as many parts as named, one elsewhere
        off, on = shaking(*parts)
        with pytest.raises(ValueError, match="still: more than the named remainder: 1 parts: " + says):
            u.still(off, on, 24, named)
        with pytest.raises(ValueError, match="still: the part .* moves by"):        # without a name: over 2 is red
            u.still(off, on, 24)


def test_one_more_stretch_at_a_named_place_is_refused():
    off, on = records(300)
    for a in (100, 200):
        off["grid"][a:a + 60, :6, :7], on["grid"][a:a + 60, :6, :7] = 50, 51
        on["grid"][a + 50, 0, 0] = 54
    assert u.moving(u.stretches(off, on, 24)) == {(0, 0): (2, 3)}
    assert u.still(off, on, 24, {(0, 0): (2, 3)})[2] == 3
    with pytest.raises(ValueError, match="the part 0,0 moves in 2 stretches by 3 at most, 1 by 3 are named"):
        u.still(off, on, 24, {(0, 0): (1, 3)})


def test_the_remainder_file_is_whole(tmp_path):
    held = u.remainders()
    assert all(route in u.v.GROUPS or route == "changes" for route, _, _ in held)
    assert max((most for places in held.values() for _, most in places.values()), default=3) <= 10       # the ruling: single parts, by 3 to 10
    good = "mines fsr2.3 2x: 3 parts by 5: 1,2:2:4 3,2:1:5"
    path = tmp_path / "r.txt"
    path.write_text(f"# why\n{good}\n")
    assert u.remainders(path) == {("mines", "fsr2.3", 2): {(1, 2): (2, 4), (3, 2): (1, 5)}} and u.remainder_line(("mines", "fsr2.3", 2), u.remainders(path)["mines", "fsr2.3", 2]) == good
    for bad in (good.replace("3 parts", "4 parts"), good.replace("by 5:", "by 6:"), good.replace("mines", "nowhere"), good.replace("2x", "2"), good.replace("fsr2.3", "fsr1"),
                good + "\n" + good, good + " x", good.replace("3,2:1:5", "33,2:1:5"), good.replace("1,2:2:4", "1,2:2:2"), good.replace("1,2:2:4 3,2:1:5", "3,2:1:5 1,2:2:4"), "* 2x: any"):
        path.write_text(bad + "\n")
        with pytest.raises(ValueError, match="r.txt:"):
            u.remainders(path)


def test_a_cut_begins_a_stretch_anew():
    off, on = records()
    off["grid"][100:180, :6, :7], on["grid"][100:180, :6, :7] = 50, 51
    on["grid"][141, 0, 0] = 9                               # a jump right after a cut elsewhere in the picture
    with pytest.raises(ValueError, match="moves by 42 after 24 of them, at vblank 142"):
        u.still(off, on, 24)
    on["reset"][[140, 141]] = 1                             # both vertical blanks of the picture say so
    assert u.still(off, on, 24) == (40, 20 * (39 + 39), 0)
    on["grid"][175, 0, 0] = 48                              # and after its own rounds it is asked again
    with pytest.raises(ValueError, match="of vblanks 142 to 180 moves by 3 after 24 of them, at vblank 176"):
        u.still(off, on, 24)


def test_a_cut_in_a_picture_that_stands_is_not_seen():
    off, on = records()
    assert u.unseen(off, on) == []                          # the cuts of the record come with new pictures
    for r in (off, on):
        r["hash"][130:150], r["grid"][130:150] = r["hash"][130], r["grid"][130]
    on["reset"][[140, 141]] = 1
    grey = round(float(off["grid"][140].mean()), 1)
    assert u.unseen(off, on) == [(141, 71, grey, 10, 10, 0)]
    on["grid"][149, 3, 4, 1] ^= 2                           # by 2: not seen
    assert u.unseen(off, on) == [(141, 71, grey, 10, 10, 2)]
    was = int(on["grid"][139, 3, 4, 1])
    on["grid"][149, 3, 4, 1] = was + 3 if was < 128 else was - 3        # the last vertical blank it stands, one part, by 3
    with pytest.raises(ValueError, match=r"unseen: 1 of 1 cuts in a picture that stands are seen.*\(141, 71, .*, 10, 10, 3\)"):
        u.unseen(off, on)
    off["hash"][149:] += 1                                  # the Off picture is another by then: it no longer stands
    assert u.unseen(off, on) == [(141, 71, grey, 10, 9, 0)]


def test_an_old_picture_is_called_old_though_an_earlier_one_is_too_far_off():
    off, on = records()
    on["grid"][80] = np.clip(on["grid"][80].astype(np.int16) + 5, 0, 255)
    on["grid"][150] = off["grid"][146]
    with pytest.raises(ValueError, match="stale at vblank 151"):
        u.near(off, on)


def typed_pictures():
    """A world that stands but for one corner, and a letter of 20 x 10 original pixels every 5 pictures."""
    rng = np.random.default_rng(2)
    world = rng.integers(0, 120, (480, 640, 3), dtype=np.uint8)
    out = []
    for k in range(60):
        p = world.copy()
        p[:60, :60] = rng.integers(0, 256, (60, 60, 3), dtype=np.uint8)
        for n in range(max(0, min(6, (k - 15) // 5 + 1))):
            p[200:220, 100 + 50 * n:140 + 50 * n] = 176
        out.append(p)
    return out


def test_letters_typed_over_a_world_that_stands():
    pictures = typed_pictures()
    assert u.typed(pictures, [np.clip(p.astype(np.int16) + 1, 0, 255).astype(np.uint8) for p in pictures]) == (6 * 20 * 40, 60, 1)
    soft = [p.copy() for p in pictures]                      # the world may be another: nobody asks about it
    for p in soft:
        p[300:, :] //= 2
    assert u.typed(pictures, soft)[2] == 0
    late = [pictures[0], *pictures[:-1]]                     # a letter one picture late
    with pytest.raises(ValueError, match="typed: letters of 800 pixels that come in picture 15 are off by up to"):
        u.typed(pictures, late)
    edge = [p.copy() for p in pictures]
    edge[31][210, 251, 1] -= 2                               # one pixel of one letter, one picture, by 2
    with pytest.raises(ValueError, match="come in picture 30 are off by up to 2"):
        u.typed(pictures, edge)
    sky = [p.copy() for p in pictures]                       # a bright sky that steps once is no letter, and hides none
    for p in sky[33:]:
        p[132:198, 100:480] = 200
    other = [p.copy() for p in sky]
    for p in other[33:]:
        p[132:198, 100:480] = 190
    assert u.typed(sky, other) == (6 * 20 * 40, 60, 0)
    other[31][210, 251, 1] -= 2
    with pytest.raises(ValueError, match="come in picture 30 are off by up to 2"):
        u.typed(sky, other)
    seam = [p.copy() for p in pictures]                      # one drawn pixel of an original one brightens to its three neighbours' colour: no letter
    for p in seam:
        p[180:182, 420:422] = 176
    for p in seam[:31]:
        p[180, 420] = 9
    other = [p.copy() for p in seam]
    for p in other[31:]:
        p[180, 420] = 150
    assert u.typed(seam, other) == (6 * 20 * 40, 60, 0)
    for p in seam[:31]:
        p[180:182, 420:422] = 9                             # all four: a letter's dot, asked for
    with pytest.raises(ValueError, match="letters of 4 pixels that come in picture 31 are off by up to 26"):
        u.typed(seam, other)
    x0, y0, x1, y1 = u.TYPED_BOX
    for x, y, letter in ((x0, y0, 1), (x1 - 1, y1 - 1, 1), (x0 - 1, y0, 0), (x0, y0 - 1, 0), (x1, y1 - 1, 0), (x1 - 1, y1, 0)):
        hand = [p.copy() for p in pictures]                 # one original pixel that brightens: a letter's in the box, a hand's beside it
        for k, p in enumerate(hand):
            p[2 * y:2 * y + 2, 2 * x:2 * x + 2] = 9 if k < 31 else 200
        other = [p.copy() for p in hand]
        for p in other[31:]:
            p[2 * y:2 * y + 2, 2 * x:2 * x + 2] = 140
        if letter:
            with pytest.raises(ValueError, match="letters of 4 pixels that come in picture 31 are off by up to 60"):
                u.typed(hand, other)
        else:
            assert u.typed(hand, other) == (6 * 20 * 40, 60, 0)
    with pytest.raises(ValueError, match="only 0 pixels of letters came, 1 pictures with more than letters left out"):
        u.typed([pictures[0]] * 33 + [sky[-1]] * 27, [pictures[0]] * 33 + [sky[-1]] * 27)
    with pytest.raises(ValueError, match="only 0 pixels of letters came"):
        u.typed([pictures[0]] * 60, [pictures[0]] * 60)
    with pytest.raises(ValueError, match="only 47 whole pictures"):
        u.typed(pictures[:47], pictures[:47])
    with pytest.raises(ValueError, match="no whole multiple"):
        u.typed([p[:470] for p in pictures], [p[:470] for p in pictures])


def test_every_group_is_asked_for_its_text_or_says_that_it_is_not():
    assert set(u.TEXT_RULE) < set(u.v.GROUPS) and set(u.v.GROUPS) - set(u.TEXT_RULE) == {"death", "flight", "machine", "save", "screens"}
    assert {g for g, rule in u.TEXT_RULE.items() if rule is u.typed} == {"scene"}


def test_a_run_that_kept_no_pictures_has_none_and_a_lost_file_is_an_error(tmp_path):
    run = object.__new__(u.Play)
    run.kept, run.pictures, run.rows = False, tmp_path / "none", records()[0]
    assert run.whole(1, 5) == []
    run.kept = True
    with pytest.raises(FileNotFoundError):
        run.whole(1, 5)


@pytest.mark.parametrize("w, h, scale, vblanks", [(640, 480, 2, 16), (960, 720, 2, 36), (1280, 960, 2, 64), (1280, 960, 3, 28), (1100, 480, 2, 16), (320, 240, 2, 16)])
def test_a_round_of_the_sample_point(w, h, scale, vblanks):
    rows = records()[1]
    rows["w"], rows["h"] = w, h
    assert u.cycle(rows, scale) == vblanks


def test_a_run_that_only_waited_is_the_other_run():
    _, ref = records()
    assert u.paired_same(ref, ref.copy()) == 200
    for field in ("hash", "serial"):
        run = ref.copy()
        run[field][150] += 1
        with pytest.raises(ValueError, match="paused: 1 of 200 pictures .* the first at vblank 151"):
            u.paired_same(ref, run)
    with pytest.raises(ValueError, match="paused: other vertical blanks"):
        u.paired_same(ref, ref[:-1])


def test_the_text_layer():
    rng = np.random.default_rng(1)
    pictures = [rng.integers(0, 256, (120, 160, 3), dtype=np.uint8) for _ in range(14)]
    layer = rng.integers(0, 2, (40, 60, 1), dtype=np.uint8) * 200
    for p in pictures:
        p[20:60, 20:80] = layer
    pixels, count, most = u.text(pictures, [np.clip(p.astype(np.int16) + 1, 0, 255).astype(np.uint8) for p in pictures])
    assert pixels > 1000 and count == 14 and most == 1
    with pytest.raises(ValueError, match="pixels of the layer are off in picture 0"):
        u.text(pictures, [np.roll(p, 1, axis=1) for p in pictures])
    with pytest.raises(ValueError, match="only 11 whole pictures"):
        u.text(pictures[:11], pictures[:11])
    with pytest.raises(ValueError, match="only 0% of the picture moves"):
        u.text([pictures[0]] * 14, [pictures[0]] * 14)
    blank = [p.copy() for p in pictures]
    for p in blank:
        p[20:60, 20:80] = 7                                  # stands still but is no text
    with pytest.raises(ValueError, match="only 0 pixels of the text layer"):
        u.text(blank, blank)


def test_after_a_change_nothing_of_the_old_is_left():
    _, ref = records(600)
    ref["reset"][[300, 301, 400, 401]] = 1
    run = ref.copy()
    run["hash"][:300] ^= 1
    assert u.changed(ref, run, 100) == (151, 300, 300)
    run["hash"][599] ^= 1
    with pytest.raises(ValueError, match="changed: 1 of 300 pictures"):
        u.changed(ref, run, 100)
    with pytest.raises(ValueError, match="no cut after pass"):
        u.changed(ref, run, 290)
    run["serial"][320:] = 0
    with pytest.raises(ValueError, match="only 20 pictures out of the library"):
        u.changed(ref, run, 100)


def test_every_plan_ends_with_the_choice_it_is_held_against():
    import random
    for seed in range(50):
        words = u.random_plan(random.Random(seed), "fsr3.1", "fsr2.3")
        assert [w for _, w in words[-4:]] == ["graphics.upscaler=fsr3.1", "graphics.upscaler_quality=quality", "graphics.resolution=2x", "size:640x480"]
        assert [p for p, _ in words] == sorted(p for p, _ in words)
    for name, (start, words) in u.CHANGES.items():
        now = {"graphics.upscaler": start["upscaler"], "graphics.upscaler_quality": start.get("quality", "quality"), "graphics.resolution": u.RESOLUTION[start.get("resolution", 2)],
               "size": "640x480"}
        for _, w in words:
            if w != "focus":
                key, value = re.fullmatch(r"(size|graphics\.\w+)[:=](.+)", w).groups()
                now[key] = value
        assert now == {"graphics.upscaler": "{v}", "graphics.upscaler_quality": "quality", "graphics.resolution": "2x", "size": "640x480"}, name


def test_the_sheet_labels_every_picture_and_leaves_nothing_out():
    assert all(len(rows) == 7 and all(int(r, 32) < 32 for r in rows) for rows in u.LETTERS.values())
    seven = u.label("7", 640, zoom=1)[7:14, 10:16, 0] // 255
    assert seven.tolist() == [[0, 1, 1, 1, 1, 1], [0, 0, 0, 0, 0, 1], [0, 0, 0, 0, 1, 0], [0, 0, 0, 1, 0, 0], [0, 0, 1, 0, 0, 0], [0, 0, 1, 0, 0, 0], [0, 0, 1, 0, 0, 0]]
    words = [f"{p} {f} {s}X  DRAWN 1280X960  SHOWN 1280X960".upper() for p in ("ruin", "town") for f in ("off", "fsr1", "fsr2.3", "fsr3.1") for s in (1, 2, 4)]
    strips = [u.label(w, 1280) for w in words]
    assert len({s.tobytes() for s in strips}) == len(words)
    picture = np.full((96, 1280, 3), 7, np.uint8)
    sheet = u.stitched([[(w, picture) for w in words[:3]], [(w, picture) for w in words[3:6]]])
    assert sheet.shape == (2 * (96 + 35 + 6), 3 * 1286, 3) and (sheet[35:131, :1280] == 7).all() and (sheet[:35, 1286:2566] == strips[1]).all()
    with pytest.raises(ValueError, match="does not fit"):
        u.label(words[0], 300)
    with pytest.raises(ValueError, match="no letters"):
        u.label("ZOO", 640)
    with pytest.raises(ValueError, match="not of one size"):
        u.stitched([[("1", picture), ("2", picture[:50])]])


# ---- the programs the check starts: one of them ends with another status, everything else is as in a good run

SCRIPT = "tools/pc/upscale_play.sh"
PREPARED = "261227-205519-a3438a"       # the finished `jitter_play.sh prepare` the card jobs of this check name
# Every program the script starts, as a part of its command line. A lane's lines are those of a good lane, whatever its status.
CHILDREN = ("vk_sdk.py kept-name", "fsr_kept.py kept-name", "make pc-vk-sdk", "fsr_kept.py restore", "make all", "make pc-vk-game",
            "--link build/pc/play_shifted", "git checkout", "--link build/pc/play_game", "--out play-1", "--out play-2")
STUB = """#!/bin/bash
line="${0##*/} $*"
echo "$line" >>"$STUB_LOG"
case "$line" in
    *kept-name*) echo stub-kit ;;
    *gpu_run.py*) printf '%s\\n' 'upscale-play: PASS stub' 'gpu-run: PASS 1 runs judged, 0 not on the card' | grep -v "${STUB_LEFT_OUT:-^$}" ;;
esac
[[ -z $STUB_BAD || $line != *"$STUB_BAD"* ]] || exit 3
"""


def script_run(tmp_path, bad="", left_out="", change=None):
    """The script as tools/mjs/run.py starts it in a card job, `bash tools/pc/upscale_play.sh PREPARED LANE ...`, with stubs for the programs
    it starts: (the finished run, the command lines of the stubs). `bad`: that one exits 3; `left_out`: a line no lane prints."""
    tree, jobs = tmp_path / "tree", tmp_path / "jobs"
    for name in (SCRIPT, "tools/pc/jitter_sdk.sh", "src/pc/game/pc_main.c", "src/pc/gpu/vk/shaders/prim.vert"):
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / name, tree / name)
    text = (tree / SCRIPT).read_text()
    assert text.count("src=/mjs/jobs/") == 1
    text = text.replace("src=/mjs/jobs/", f"src={jobs}/")
    if change:
        assert text.count(change[0]) == 1
        text = text.replace(*change)
    (tree / SCRIPT).write_text(text)
    cards = jobs / PREPARED / "work/jitter-cards"
    (cards / "cards").mkdir(parents=True)
    (cards / "kits/stub-kit").mkdir(parents=True)
    (cards / "generator").write_text("stub")
    (cards / "ready").write_text(f"ready {PREPARED}\n")
    for stub in (tree / ".venv/bin/python", tmp_path / "bin/make", tmp_path / "bin/git"):
        stub.parent.mkdir(parents=True, exist_ok=True)
        stub.write_text(STUB)
        stub.chmod(0o755)
    log = tmp_path / "children"
    log.touch()
    env = {**os.environ, "PATH": f"{tmp_path / 'bin'}:{os.environ['PATH']}", "MJS_JOB_ID": "stub", "MJS_GPU": "1", "GAME_WORK": str(tmp_path / "work"),
           "STUB_LOG": str(log), "STUB_BAD": bad, "STUB_LEFT_OUT": left_out}
    run = subprocess.run(["bash", SCRIPT, PREPARED, "scales --versions 23", "faults"], cwd=tree, env=env, capture_output=True, text=True, timeout=60)
    return run, log.read_text()


def test_the_script_passes_when_every_program_it_starts_does(tmp_path):
    run, started = script_run(tmp_path)
    assert run.returncode == 0, run.stdout + run.stderr
    assert "upscale-lanes: PASS 2 lanes, 0 failed" in run.stdout
    assert [c for c in CHILDREN if c not in started] == []


@pytest.mark.parametrize("child", CHILDREN)
def test_one_program_that_fails_makes_the_script_fail(tmp_path, child):
    run, started = script_run(tmp_path, bad=child)
    assert child in started
    assert run.returncode != 0 and "upscale-lanes: PASS" not in run.stdout, run.stdout + run.stderr
    if child.startswith("--out play-"):
        n = child[-1]
        assert f"==== lane {n}: exit 3" in run.stdout and "upscale-lanes: FAIL 2 lanes, 1 failed" in run.stdout


@pytest.mark.parametrize("line", ["upscale-play: PASS", "gpu-run: PASS"])
def test_a_lane_that_ends_with_status_0_without_its_line_fails(tmp_path, line):
    run, _ = script_run(tmp_path, left_out=line)
    assert run.returncode == 1 and "upscale-lanes: FAIL 2 lanes, 2 failed" in run.stdout


def test_a_script_that_loses_a_lanes_status_would_be_seen(tmp_path):
    run, _ = script_run(tmp_path, bad="--out play-2", change=('wait "${pids[k - 1]}" || status=$?', 'wait "${pids[k - 1]}" || true'))
    assert run.returncode == 0 and "upscale-lanes: PASS 2 lanes" in run.stdout      # the planted fault: what the test above refuses


@pytest.mark.parametrize("status", [0, 3])
def test_a_game_that_ends_with_another_status_is_refused_whatever_it_left(tmp_path, monkeypatch, status):
    """A real process in place of pc_game: its record, its lines and its last pass are a good run's; only the status differs."""
    row = tmp_path / "row"
    row.write_bytes(records()[1].tobytes())
    game = tmp_path / "game"
    game.write_text(f"""#!/bin/sh
cp "{row}" "$PLAY_LOG"
echo 'play: pass=1 size:640x480'
echo 'pc_game: frames 5 reached'
exit {status}
""")
    game.chmod(0o755)
    cue = tmp_path / "stub.cue"
    cue.touch()
    build = ROOT / "build/pc"           # the runner writes under build/ only
    build.mkdir(parents=True, exist_ok=True)
    for name in ("PLAY_PLAN", "PLAY_LOG", "PLAY_PICTURES", "PLAY_KEEP", "PLAY_FAULT", "P6_WEAPONS"):
        monkeypatch.setenv(name, "")    # Play sets them for its game: they are taken back after the test
    monkeypatch.setattr(u.v, "A", type(u.v.A)(**{**vars(u.v.A), "cue": str(cue), "timeout": 60}))
    with tempfile.TemporaryDirectory(prefix="upscale-play-test-", dir=build) as out:
        monkeypatch.setattr(u, "OUT", Path(out))

        def play():
            return u.Play("stub", "game", ([], [], [], 5, None), upscaler="off", resolution=1, program=game)
        if status == 0:
            assert len(play().rows) == len(records()[1])
        else:
            with pytest.raises(ValueError, match="did not end at its frame bound: FAIL .exit status 3."):
                play()


# ---- which run a named remainder is for: part_group, part_scales, part_changes and Play as they are; only the game is a stand-in

STANDS = (100, 340, 580)                # where the stand-in's picture begins to stand, for 200 vertical blanks each
MORE = "still: more than the named remainder: "


def game(monkeypatch, tmp_path, steps):
    """A stand-in for the game: whatever it is started with, a run with FSR 2.3 or 3.1 leaves the same record, in which the parts of
    `steps` {(x, y): (stretches, step)} jump by that much well after they settled. Returns the list that every Play is written to."""
    plays = []

    def run(_a, _program, _out, label, name, args, *_rest, **_window):
        chosen = dict(x.split("=", 1) for x in args if x.startswith("graphics."))
        words = os.environ["PLAY_PLAN"].split()
        off, on = records(860)
        for rows in (off, on):
            rows["w"], rows["h"] = map(int, words[1].removeprefix("size:").split("x"))
        for nth, a in enumerate(STANDS):
            off["grid"][a:a + 200] = off["grid"][a]
            on["grid"][a:a + 200] = off["grid"][a] + 1
            for (x, y), (n, step) in steps.items():
                if nth < n:
                    was = int(on["grid"][a, y, x, 0])
                    on["grid"][a + 180:a + 200, y, x] = was + step if was < 128 else was - step
        Path(os.environ["PLAY_LOG"]).write_bytes((on if chosen["graphics.upscaler"] in u.VERSIONS.values() else off).tobytes())
        text = "".join(f"play: pass={p} {w}\n" + "play: pass=9 the focus was gone and is back\n" * (w == "focus") for p, w in zip(words[::2], words[1::2]))
        return types.SimpleNamespace(ok=True, msg="", text=text, name=f"{label} {name}", passes=[(k, "ram") for k in range(200)], trace_wrong=[], chain=[], sound=(200000, "wav"),
                                    line=lambda: f"stand-in {label} {name}")

    class Seen(u.Play):
        def __init__(self, *args, **kwargs):
            super().__init__(*args, **kwargs)
            plays.append((self, kwargs))

    for name in ("PLAY_PLAN", "PLAY_LOG", "PLAY_PICTURES", "PLAY_KEEP", "PLAY_FAULT", "P6_WEAPONS"):
        monkeypatch.setenv(name, "")    # Play sets them for its game: they are taken back after the test
    monkeypatch.setattr(u.sp, "Run", run)
    monkeypatch.setattr(u, "Play", Seen)
    monkeypatch.setattr(u, "OUT", tmp_path)
    monkeypatch.setattr(u, "FAILURES", [])
    monkeypatch.setattr(u, "TEXT_RULE", {})         # no whole pictures: the text is not what is asked here
    monkeypatch.setattr(u, "route_of", lambda label, end=None: (([], [], [], 5, None), {}, 700))
    return plays


def group(route="save", version="23", **other):
    """The run of a group, judged by part_group: (its name for the remainder, what was refused)."""
    u.FAILURES.clear()
    _, got, _, _ = u.part_group(route, [version], **other)
    return got[version].place, list(u.FAILURES)


def direct(**other):
    """The same run with something part_group never gives it, started and judged as part_changes and part_faults do."""
    u.FAILURES.clear()
    way = u.route_of("save")[0]
    off = u.Play("save", "off-2", way, upscaler="off", resolution=2)
    on = u.Play("save", "23-2", way, upscaler="fsr2.3", resolution=2, **other)
    u.guard(on.name, lambda: u.judge(off, on))
    return on.place, list(u.FAILURES)


HELD = ("save", "fsr2.3", 2)
OTHERS = {      # one thing is another than in the run HELD: how it is run, and its own name for the remainder (None: it has none)
    "a route without a name": (lambda: group(route="played"), ("played", "fsr2.3", 2)),
    "a route with its own": (lambda: group(route="death"), ("death", "fsr2.3", 2)),
    "version": (lambda: group(version="31"), ("save", "fsr3.1", 2)),
    **{f"resolution {n}x": (lambda n=n: group(resolution=n), ("save", "fsr2.3", n)) for n in (1, 3, 4)},
    **{f"quality {q}": (lambda q=q: group(quality=q), None) for q in ("native", "balanced", "performance", "ultra")},
    "window 960x720": (lambda: group(size=(960, 720)), None),
    "window 1280x960": (lambda: group(size=(1280, 960)), None),
    "window one pixel wider": (lambda: group(size=(641, 480)), None),
    "a plan": (lambda: direct(plan=[(1500, "graphics.upscaler=fsr2.3")]), None),
    "a plan that only waits": (lambda: direct(plan=[(1470, "focus")]), None),
    "a fault": (lambda: direct(fault="stale"), None),
    "another program": (lambda: direct(program=u.SHIFTED), None),
}


def test_a_named_run_has_its_own_remainder(monkeypatch, tmp_path):
    named = u.remainders()[HELD]
    game(monkeypatch, tmp_path, named)
    assert group() == (HELD, []) and direct() == (HELD, [])
    game(monkeypatch, tmp_path, {**named, (12, 6): (1, 4)})         # 3 is named there
    for run in (group, direct):
        place, refused = run()
        assert place == HELD and len(refused) == 1 and MORE + "1 parts: the part 12,6 moves in 1 stretches by 4 at most, 1 by 3 are named" in refused[0]


@pytest.mark.parametrize("what", OTHERS)
def test_no_other_run_uses_a_named_remainder(monkeypatch, tmp_path, what):
    run, name = OTHERS[what]
    held = u.remainders()
    assert (name in held) == (what in ("a route with its own", "version"))      # the two others with a line of their own have that one only
    for steps in (held[HELD], {(12, 6): (1, 3)}):                   # all that HELD may do, and the least of it
        assert held[HELD][12, 6] == (1, 3) and (12, 6) not in held.get(name, {})
        game(monkeypatch, tmp_path, steps)
        place, refused = run()
        assert place == name and len(refused) == 1, refused
        assert "still: " in refused[0] and (MORE in refused[0]) == (name in held)
        if len(steps) == 1:
            assert " the part 12,6 of vblanks " in refused[0] and " moves by 3 after " in refused[0] and "; 1 such parts," in refused[0]
    game(monkeypatch, tmp_path, {part: (len(STANDS), 2) for part in held[HELD]})        # the ordinary limit is still theirs
    assert run() == (name, [])


def test_the_scales_have_their_remainder_only_in_the_small_window(monkeypatch, tmp_path):
    plays = game(monkeypatch, tmp_path, u.remainders()["played", "fsr2.3", 1])
    u.part_scales(["23"], (1, 3))
    assert [(on.name, on.place) for on, _ in plays if on.cycle] == [("played 23-1", ("played", "fsr2.3", 1)), ("played 23-3", None)]
    assert len(u.FAILURES) == 2 and all(re.match(r"(still )?played 23-3: still: the part ", f) for f in u.FAILURES)       # part_group's and its own question


def test_of_the_changes_only_the_run_without_one_has_a_remainder(monkeypatch, tmp_path):
    plays = game(monkeypatch, tmp_path, u.remainders()["changes", "fsr2.3", 2])
    u.part_changes(["23", "31"], randoms=1)
    named = {on.name: on.place for on, _ in plays if on.place}
    assert named == {"changes 23-ref": ("changes", "fsr2.3", 2), "changes 31-ref": ("changes", "fsr3.1", 2)}
    assert sum(bool(given.get("plan")) for _, given in plays) >= 2 * (len(u.CHANGES) + 1 + 3)       # each change, a random plan, three failures
    assert not [f for f in u.FAILURES if f.startswith("changes 23-ref: ")]
    assert len([f for f in u.FAILURES if f.startswith("changes 31-ref: still: the part ")]) == 1
