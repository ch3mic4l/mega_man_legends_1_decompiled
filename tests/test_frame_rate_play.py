"""tools/pc/frame_rate_play.py on made logs: a good pair of runs is accepted, and each fault it exists for is named. The program's own test
is the tool on the game (docs/commands/pc.md)."""
from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import frame_rate_play as frp  # noqa: E402


def window(n):
    return f"{n:040x}"


def clock(v, kind, a, b, k, p, pixels, took=None, on=1):
    step = k if kind == "blend" else 0
    return (f"clock={v} vblank={v} pass={b} shown={kind} t={k}/{p} reason=ok on={on} from={a} to={b} step={step} "
            f"took={step if took is None else took} instead=- window={window(pixels)}")


def walk(n, after, reason="ok", on=1):
    return f"walk={n} after={after} flipped=1 interval=2 reason={reason} copies={1 if reason == 'ok' else 0} on={on} ns=2000000"


def pair(passes=8):
    """Pass n is walked after vblank 2n; at 30 it is shown at 2n+3 and 2n+4, at 60 the way to it at 2n+1 and itself at 2n+2."""
    low, high = [], []
    for n in range(1, passes):
        low += [walk(n, 2 * n, "first", 0), clock(2 * n + 1, "display", n - 1, n - 1, 0, 1, n - 1, on=0), clock(2 * n + 2, "display", n - 1, n - 1, 0, 1, n - 1, on=0)]
        high += [walk(n, 2 * n), clock(2 * n + 1, "blend", n - 1, n, 1, 2, 1000 + n), clock(2 * n + 2, "full", n, n, 2, 2, n)]
    low += [clock(2 * passes + 1, "display", passes - 1, passes - 1, 0, 1, passes - 1, on=0)]
    high += [clock(2 * passes + 1, "display", passes - 1, passes - 1, 0, 1, passes - 1)]
    return low + ["end"], high + ["end"]


def problems(low, high):
    a, _, bad, _ = frp.read("\n".join(low), "30")
    b, _, worse, _ = frp.read("\n".join(high), "60")
    return bad + worse + frp.judge(a, b)


def test_a_good_pair_is_accepted_and_the_delay_is_counted():
    low, high = pair()
    assert problems(low, high) == []
    for log, want in ((low, {(5, 5)}), (high, {(3, 4)})):
        rows, walks, _, _ = frp.read("\n".join(log))
        assert set(frp.delays(rows, walks)) == want         # at 30: walk n-1 at 2n-2, n on the screen at 2n+3


def ending(last):
    """A run that ends at the vblank at which 60 shows the last pass finished: the 30 run never comes to show it."""
    low, high = pair()
    low, high = low[:-2] + ["end"], high[:-2] + ["end"]
    return low, [*high[:-2], last, "end"]


def test_the_last_picture_may_lie_past_the_30_runs_end_and_no_other():
    assert problems(*ending(clock(16, "full", 7, 7, 2, 2, 7))) == []
    assert any("was never shown by the 30 run" in p for p in problems(*ending(clock(16, "full", 8, 8, 2, 2, 8))))        # a pass further
    half = [*pair()[1][:-4], walk(7, 14), clock(15, "blend", 6, 7, 1, 2, 1007), "end"]
    assert problems([*pair()[0][:-3], "end"], half) == []                                                              # ends on the way to it
    low, high = ending(clock(16, "full", 7, 7, 2, 2, 7))
    high[-4] = clock(14, "full", 6, 6, 2, 2, 99)                                                                       # not the last vblank
    assert any("not what the 30 run shows" in p for p in problems(low, high))


def swap(lines, i, line):
    return [*lines[:i], line, *lines[i + 1:]]


@pytest.mark.parametrize("change,said", [
    (lambda lo, hi: (lo, hi[:-1]), "no end"),
    (lambda lo, hi: (lo, hi[:4] + hi[5:]), "follows"),
    (lambda lo, hi: (lo, swap(hi, 4, hi[4][:60])), "none of the log's"),
    (lambda lo, hi: (lo, ["end"]), "0 pictures"),
    (lambda lo, hi: (lo, swap(hi, 4, clock(5, "blend", 1, 2, 1, 2, 1002, took=0))), "the window took 0"),
    (lambda lo, hi: (lo, swap(hi, 5, clock(6, "full", 2, 2, 2, 2, 77))), "not what the 30 run shows"),
    (lambda lo, hi: (lo, swap(hi, 5, clock(6, "full", 1, 1, 2, 2, 1))), "back from 1.50 to 1.00"),
    (lambda lo, hi: (lo, swap(hi, 5, clock(6, "blend", 1, 2, 1, 2, 1002))), "at 1.50 twice"),
    (lambda lo, hi: (lo, swap(hi, 5, clock(6, "display", 1, 1, 0, 1, 1))), "back from 1.50 to 1.00"),
    (lambda lo, hi: (lo, swap(hi, 5, clock(6, "display", 2, 2, 0, 1, 2))), "the window differs from the 30 run's"),
    (lambda lo, hi: (lo, swap(hi, 4, clock(5, "blend", 0, 2, 1, 2, 1002))), "no picture in between"),
    (lambda lo, hi: (swap(lo, 4, clock(5, "full", 1, 1, 0, 1, 1, on=0)), hi), "not the game's own display"),
    (lambda lo, hi: (lo[:-2] + lo[-1:], hi), "other vblanks"),
])
def test_each_fault_is_named(change, said):
    found = problems(*change(*pair()))
    print(found[0] if found else "-")
    assert any(said in p for p in found), found


def test_the_way_to_a_pass_the_game_takes_back_is_refused():
    """The 30 run stays at pass 3 where pass 4 was due. Only the way to 4 is shown here, not 4 itself."""
    low, high = pair()
    stay = lambda v: clock(v, "display", 3, 3, 0, 1, 3)     # noqa: E731
    low = [stay(int(line.split()[0][6:])) if " to=4 " in line else line for line in low]
    taken = [stay(int(line.split()[0][6:])) if " to=4 " in line and "blend" not in line else line for line in high]
    found = problems(low, taken)
    assert any("on the way to pass 4, which was never shown" in p for p in found) and any("back from 3.50" in p for p in found), found
    kept = [stay(int(line.split()[0][6:])) if " to=4 " in line else line for line in high]
    assert problems(low, kept) == []
    rows = {name: frp.read("\n".join(log))[0] for name, log in (("30", low), ("60", taken))}
    near = frp.around(found, rows)
    assert any(line.startswith("near    9 60: vblank 9 blend 3..4 t=1/2") for line in near) and any(" 30: vblank 9 display 3..3" in line for line in near), near


def test_a_pass_a_loading_screen_keeps_has_no_number_and_is_judged_by_its_picture():
    """The shop's and the fight's loads: 30 shows pass 4 after pass 3, and its log says from=- to=-, as nothing was drawn after it."""
    bare = lambda line: line.replace("from=4 to=4", "from=- to=-")      # noqa: E731
    low, high = pair()
    low, high = [bare(line) if "display" in line else line for line in low], high
    a, run = (frp.read("\n".join(log))[0] for log in (low, high))
    assert frp.unnumbered(a) == {4: window(4)} and frp.never_shown(a, run) == [] and problems(low, high) == []
    # the game shows something else there: pass 3 again, or the loading screen's own picture
    for pixels in (3, 99):
        other = [line[:-40] + window(pixels) if "from=- to=-" in line else line for line in low]
        found = problems(other, high)
        assert any("the finished pass 4 is not what the 30 run shows" in p for p in found), found
    # only the way to 4 is shown, never 4: nothing says what the game's picture is
    way = [bare(line).replace("shown=full t=2/2", "shown=display t=0/1") if " to=4 " in line and "full" in line else line for line in high]
    assert any("on the way to pass 4, which was never shown" in p for p in problems(low, way))
    # a vblank is missing between the two: no neighbour, no name
    gone = [f"{line.split()[0]} nothing" if line.startswith("clock=11 ") else line for line in low]
    assert 4 in frp.never_shown(frp.read("\n".join(gone))[0], run)


@pytest.mark.parametrize("jobs", [1, 3])
def test_a_run_without_what_is_expected_is_refused(tmp_path, monkeypatch, jobs):
    """The whole of group() with made runs: --expect, a run missing, a run that never switched."""
    low, high = pair()
    logs = {"30": low, "60": high, "switched": low}

    class Run:
        def __init__(self, a, program, out, label, mode, args, *rest, **kw):
            kind = mode.split("-")[1]
            Path(args[args.index("--pace-log") + 1]).write_text("\n".join(logs[kind]))
            self.name, self.ok, self.text, self.msg, self.log = f"{label} {mode}", kind != a.dead, "", "", ""

        def line(self):
            return self.name

    monkeypatch.setattr(frp.sp, "Run", Run)
    monkeypatch.setattr(frp.sp, "probe", lambda *a: (100, {}, 200))
    monkeypatch.setattr(frp.sp, "judge_definition", lambda ref, run: ([], []))
    monkeypatch.setattr(frp.rf, "checked_destination", lambda p, what: p)

    class A:
        seeds, random_passes, switches, option, scale, dead, pixels, compared = [1], 0, 4, [], 2, None, None, 0
        expect = ["blend"]
    A.jobs = jobs
    assert frp.group(A, None, tmp_path, "g", [], [], [])[0] == ["g 1: the switched run never switched"]
    A.expect = ["no-menu"]
    assert "no picture of the kind no-menu" in " ".join(frp.group(A, None, tmp_path, "g", [], [], [])[0])
    A.expect, A.dead = [], "60"
    assert "g 1: not every run was judged" in frp.group(A, None, tmp_path, "g", [], [], [])[0]


def test_a_window_that_changes_its_size_is_judged_by_a_run_of_each_size():
    """tests/frame_rate_window_game.py: the pictures of the second size are 50 more. A picture of another vblank is still a fault."""
    low, high = pair()
    other = [line if not line.startswith("clock=") else line[:-40] + window(int(line[-40:], 16) + 50) for line in low]
    grown = [line if not line.startswith("clock=") or i < len(high) // 2 else line[:-40] + window(int(line[-40:], 16) + 50) for i, line in enumerate(high)]
    a, b, run = (frp.read("\n".join(log))[0] for log in (low, other, grown))
    assert frp.judge(a, run) and frp.judge(a, run, others=[b]) == []
    at = next(i for i, r in enumerate(run) if r.kind == "full" and i > len(run) // 2)
    run[at].window = window(int(run[at].window, 16) + 1)
    assert any("not what the 30 run shows" in p for p in frp.judge(a, run, others=[b]))
    run[at].window = window(int(run[at].window, 16) - 1)
    run[-1].window = window(int(run[-1].window, 16) + 1)
    assert any("own display chosen" in p for p in frp.judge(a, run, others=[b]))


def test_a_pass_fast_loading_left_out_is_judged_by_the_run_that_shows_it():
    """The 30 run shows nothing on the vblanks pass 4 was due on; the run with MML_SHOW_LOADING has all of them."""
    whole, high = pair()
    low, high = ([f"{line.split()[0]} nothing" if line.startswith(("clock=11 ", "clock=12 ")) else line for line in log] for log in (whole, high))
    a, seen, run = (frp.read("\n".join(log))[0] for log in (low, whole, high))
    assert frp.never_shown(a, run) == [4] and frp.never_shown(seen, run) == []
    said = lambda loading: " ".join(frp.judge(a, run, loading=loading))     # noqa: E731
    assert "pass 4 was never shown" in said(None) and said(seen) == ""
    full = next(r for r in run if r.kind == "full" and r.b == 4)
    full.window = window(77)
    assert "pass 4 is not what" in said(seen)
    full.window = window(4)
    other = next(r for r in run if r.kind == "full" and r.b == 6)       # a pass the 30 run did show is not asked of the other run
    next(r for r in seen if r.b == 6).window = other.window = window(78)
    assert "is not the 30 run's" in said(seen) and "pass 6 is not what" in said(seen)
    assert "are missing" in said(seen[:-1])


def skipped(at_30, at_60):
    """Passes 1 to 7, then 6 vblanks of a scene run fast: which picture the window has there, by run."""
    low, high = pair()
    bare = lambda v, pixels: clock(v, "display", 0, 0, 0, 1, pixels).replace("from=0 to=0", "from=- to=-")      # noqa: E731
    return [frp.read("\n".join([*log[:-1], *(bare(18 + i, p) for i, p in enumerate(dark)), "end"]))[0] for log, dark in ((low, at_30), (high, at_60))]


def test_the_black_window_of_a_scene_run_fast_is_drawn_by_the_wall_clock():
    """tests/frame_rate_window_game.py, part skip: 7 is the picture that stood, 500 and 501 the black window's own."""
    def said(at_30, at_60, **more):
        a, run = skipped(at_30, at_60)
        dark = frp.dark_run(a, 5)
        assert dark == (18, 23)
        return " ".join(frp.judge(a, run, dark=dark, **more))

    assert said([7, 7, 500, 500, 501, 501], [7, 500, 500, 500, 500, 501]) == ""
    a, run = skipped([7, 7, 500, 500, 501, 501], [7, 500, 500, 500, 500, 501])
    assert "own display chosen" in " ".join(frp.judge(a, run))                                      # without the rule
    for at_60, vblank in (([7, 500, 7, 500, 501, 501], 20), ([7, 500, 500, 99, 501, 501], 21), ([6, 500, 500, 500, 501, 501], 18)):
        assert f"vblank {vblank}: the window has a picture of its own" in said([7, 7, 500, 500, 501, 501], at_60)       # back to it; unknown; an older one
    a, seen = skipped([7, 7, 500, 500, 501, 501], [500, 500, 500, 7, 501, 501])
    low = skipped([7, 7, 500, 500, 501, 501], [7] * 6)[0]
    shown = low[:-6] + seen[-6:]
    assert "30 with its loading shown: vblank 21 is not" in " ".join(frp.judge(low, low, dark=(18, 23), loading=shown))
    with pytest.raises(ValueError, match="0 stretches"):
        frp.dark_run(a, 6)
    with pytest.raises(ValueError, match="2 stretches"):
        frp.dark_run(a + a[:-6] + a[-6:], 5)


def test_a_run_a_pass_later_is_asked_only_about_finished_passes():
    low, high = (frp.read("\n".join(log))[0] for log in pair())
    full = next(r for r in high if r.kind == "full" and r.b == 4)
    full.window = window(77)
    late = [r for r in frp.read("\n".join(pair()[0]))[0] if r.b == 4]
    for r in late:
        r.window = window(77)
    assert frp.judge(low, high) and frp.judge(low, high, early=late) == []
    own = next(r for r in high if r.kind == "display")
    own.window = window(77)         # the game's own display is held to the 30 run alone
    assert "own display chosen" in " ".join(frp.judge(low, high, early=late))
    late[0].kind = "full"
    assert "30, a pass later" in " ".join(frp.judge(low, high, early=late))


def second(passes=8):
    """pair()'s pictures as the second drawing has them: {pass: (the game's own, the one half way to it)}."""
    return {n: (window(n), window(1000 + n)) for n in range(1, passes)}


def high_rows():
    return frp.read("\n".join(pair()[1]))[0]


def test_the_pixels_in_between_are_compared():
    found, compared, line = frp.judge_pixels(high_rows(), second(), least=6)
    assert found == [] and compared == 7 and "7 pictures half way and 7 finished ones" in line and "6 of the half way ones unlike both" in line


@pytest.mark.parametrize("kind,n,pixels,said", [
    ("blend", 4, 3, "the way to pass 4 has the wrong pixels: pass 3 again"),       # the picture before, once more
    ("blend", 4, 4, "the way to pass 4 has the wrong pixels: pass 4 itself"),
    ("blend", 4, 1003, "the way to pass 4 has the wrong pixels: the way to pass 3"),
    ("blend", 4, 1005, "the way to pass 4 has the wrong pixels: the way to pass 5"),
    ("blend", 4, 7777, "the way to pass 4 has the wrong pixels"),
    ("full", 4, 3, "finished pass 4 is not the game's picture"),
])
def test_wrong_pixels_under_a_right_line_are_found(kind, n, pixels, said):
    """The log's words are all right: the judge of the order accepts a wrong blend, and only this one sees it."""
    low, _, _, _ = frp.read("\n".join(pair()[0]))
    rows = high_rows()
    next(r for r in rows if r.kind == kind and r.b == n).window = window(pixels)
    assert kind == "full" or frp.judge(low, rows) == []
    found = frp.judge_pixels(rows, second(), least=6)[0]
    assert any(said in p for p in found), found


def test_a_stretch_that_shows_nothing_of_it_is_refused():
    still = {n: (window(1), window(1)) for n in range(1, 8)}       # nobody moves
    rows = high_rows()
    for r in rows:
        r.window = window(1)
    found = frp.judge_pixels(rows, still, least=1)[0]
    assert found and all("only 0 pictures in between that differ" in p for p in found)
    assert "has none" in " ".join(frp.judge_pixels(high_rows(), {**second(), 4: (window(4), None)}, least=1)[0])
    assert "only 0 pictures" in " ".join(frp.judge_pixels(high_rows(), {}, least=1)[0])
    third = high_rows()
    for r in third:
        r.t = frp.Fraction(1, 3) if r.kind == "blend" else r.t
    found, compared, line = frp.judge_pixels(third, second(), least=1)
    assert compared == 0 and found and "7 at another time than 1/2 and 0 half way during an upload: only their order was checked" in line


def test_blends_during_an_upload_are_counted_up_to_a_limit(monkeypatch):
    """No second drawing for that reason is no pass: the line says so, one too many is red, and so is one missing for no reason."""
    drawn = {**second(), 4: (window(4), frp.SPLIT)}
    monkeypatch.setattr(frp, "MOST_SPLIT", 1 / 7)
    found, compared, line = frp.judge_pixels(high_rows(), drawn, least=1)
    assert found == [] and compared == 6 and "and 1 half way during an upload: only their order was checked" in line
    two = {**drawn, 5: (window(5), frp.SPLIT)}
    assert "2 of 7 pictures half way have no second drawing" in " ".join(frp.judge_pixels(high_rows(), two, least=1)[0])
    monkeypatch.undo()
    assert "1 of 7 pictures half way have no second drawing" in " ".join(frp.judge_pixels(high_rows(), drawn, least=1)[0])


def test_the_second_drawing_is_read_from_the_programs_capture(tmp_path):
    import hashlib
    import struct
    size, path, want = 320 * 240, tmp_path / "capture.bin", {}
    with open(path, "wb") as f:
        for n in (5, 6, 7, 8):
            f.write(struct.pack("<5I", n, 90 + n, 1, 5 << 24, {5: 0, 8: 2}.get(n, 1)))
            # the colour 3 of 31 is stored as 25 and shown as 24, 24 as 197 and 198; 5 to 7 as 41, 49, 58 and 41, 49, 57
            stored, seen = {5: (41, 41), 6: (49, 49), 7: (58, 57), 8: (41, 41)}[n]
            f.write(bytes([stored, 25, 197, 0]) * size + (bytes([stored, 197, 0, 128]) * size if n in (6, 7) else b""))
            seen = [hashlib.sha1(bytes([seen, *rest, 255]) * size).hexdigest() for rest in ((24, 198), (198, 0))]
            want[n - 2] = (seen[0], seen[1] if n in (6, 7) else {5: None, 8: frp.SPLIT}[n])       # captured two passes later
    assert frp.captured(None, path, 5, 8, 1) == want
    with pytest.raises(ValueError):
        frp.captured(None, path, 5, 9, 1)


def test_the_switched_run_has_60_in_the_stretch_of_the_pixels():
    """Twenty passes of 6,862 at random left the stretch 5500 to 6850 of a real run without one."""
    import random
    for seed in range(200):
        at = frp.switch_passes(random.Random(seed), 6862, 20, (5500, 6850))
        assert len(set(at)) == 20 and at == sorted(at) and at[0] >= 20 and at[-1] < 6862
        assert any(max(a, 5500) < min(b, 6850) for a, b in zip(at[::2], at[1::2]))      # on at the first, off at the second
        assert len(frp.switch_passes(random.Random(seed), 300, 4, None)) == 4


def test_pixels_are_asked_for_at_twice_the_size_only(monkeypatch, capsys):
    monkeypatch.setattr(frp, "ROOT", Path(__file__).resolve().parent)
    args = ["--program", Path(__file__).name, "--pixels", "5:9"]
    assert frp.main([*args, "--scale", "4"]) == 2 and "--pixels needs --scale 2" in capsys.readouterr().err
    for bad in ("9:5", "5", "1:4"):
        with pytest.raises(SystemExit):
            frp.main(["--pixels", bad])
