"""tools/pc/steady_check.py without the game: what it computes itself (the GTE's division a second time, a corner's exact place,
the distances, the shared edges, the counts) and every way it can be handed something it cannot judge. The game's runs are a job
with the disc image (docs/commands/pc.md)."""
import math
import random
import struct
import subprocess
import sys
import types
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))

import steady_check as sc  # noqa: E402

LIB = ROOT / "build/pc/libpcrt.a"


def corner(word, rec=None, how=0, given=None):
    """One corner's text as src/pc/features/steady_models.c writes it."""
    if rec is None:
        return f"{word:08X}"
    x, y, vx, vy, vz, h = rec
    return f"{word:08X} {x!r} {y!r} {vx!r} {vy!r} {vz!r} {h} {how} {given[0]!r} {given[1]!r} {vz!r}"


def line(p, stage, code, result, drawn, corners):
    return f"P {p} {stage} {code:02X} {result} {drawn} | " + " | ".join(corners)


def xy(x, y):
    return ((y & 0xFFFF) << 16) | (x & 0xFFFF)


def rec_at(sx, sy, fx=0.3, fy=0.6):
    """A record whose GTE place is (sx + fx, sy + fy): H 200, depth 400 (the quotient is exactly 1/2), no offset."""
    n, overflow = sc.gte_divide(200, 400)
    assert not overflow
    ir1, ir2 = math.floor((sx + fx) * 65536 / n), math.floor((sy + fy) * 65536 / n)
    return (n * ir1 / 65536.0, n * ir2 / 65536.0, ir1 + 0.25, ir2 + 0.75, 400.0, 200)


def exact_corner(sx, sy, **kw):
    rec = rec_at(sx, sy, **kw)
    place, how = sc.exact_place(rec)
    return corner(xy(math.floor(rec[0]), math.floor(rec[1])), rec, how, place), xy(math.floor(rec[0]), math.floor(rec[1])), place


@pytest.mark.skipif(not LIB.exists(), reason="the built PC runtime library is required")
def test_the_division_written_out_here_is_the_games_own(tmp_path):
    """4000 pairs through src/pc/gte's pc_gte_divide and through this file's: the same quotient and the same overflow."""
    rng = random.Random(7)
    pairs = [(rng.randrange(0, 65536), rng.randrange(0, 65536)) for _ in range(3000)]
    pairs += [(h, sz) for h in (0, 1, 2, 199, 200, 511, 65535) for sz in (0, 1, 2, 99, 100, 101, 255, 256, 4096, 32767, 32768, 65535)]
    pairs += [(rng.randrange(100, 400), rng.randrange(60, 4000)) for _ in range(900)]
    src = tmp_path / "divide.c"
    src.write_text('#include <stdio.h>\n#include <stdint.h>\nuint32_t pc_gte_divide(uint32_t h, uint32_t sz3, int *overflow);\n'
                   'int main(void) { unsigned h, sz; while (scanf("%u %u", &h, &sz) == 2) { int o = 0; unsigned q = pc_gte_divide(h, sz, &o);'
                   ' printf("%u %d\\n", q, o != 0); } return 0; }\n')
    exe = tmp_path / "divide"
    p = subprocess.run(["gcc", "-O1", "-no-pie", str(src), str(LIB), "-lm", "-Wl,--gc-sections", "-o", str(exe)], capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    got = subprocess.run([str(exe)], input="".join(f"{h} {sz}\n" for h, sz in pairs), capture_output=True, text=True, check=True).stdout.split("\n")
    for (h, sz), text in zip(pairs, got):
        q, o = text.split()
        assert sc.gte_divide(h, sz) == (int(q), o == "1"), (h, sz, text)
    assert len(got) >= len(pairs)


def test_the_division_is_the_published_one_at_known_points():
    assert sc.gte_divide(200, 400) == (0x8000, False) and sc.gte_divide(256, 512) == (0x8000, False)
    assert sc.gte_divide(200, 100) == (0x1FFFF, True) and sc.gte_divide(0, 0) == (0x1FFFF, True) and sc.gte_divide(5, 0) == (0x1FFFF, True)
    for h, sz in ((200, 300), (511, 4000), (1, 65535), (333, 167)):
        q, overflow = sc.gte_divide(h, sz)
        assert not overflow and abs(q - h * 65536 / sz) <= 1 + h * 65536 / sz / 16384, (h, sz, q)


def test_a_corners_exact_place_and_every_fallback():
    # the ideal division: 256 * 64.5 / 512 = 32.25, the GTE's own 0x8000 * 64 / 65536 = 32, the half pixel off
    assert sc.exact_place((160 + 32.0, 120 + 16.0, 64.5, 32.25, 512.0, 256)) == ((160 + 32.25 - 0.5, 120 + 16.125 - 0.5), 0)
    assert sc.exact_place((160 - 32.5, 120.0, -64.5, 0.0, 512.0, 256)) == ((160 - 32.25 - 0.5, 119.5), 0)       # -64.5 is cut down to -65
    own = ((191.5, 135.5), 1)
    assert sc.exact_place((192.0, 136.0, 64.5, 32.25, 512.0, 0)) == own             # H unknown
    assert sc.exact_place((192.0, 136.0, 0.5, 0.25, 100.0, 256)) == own             # the division overflows
    assert sc.exact_place((192.0, 136.0, 64.5, 32.25, 0.5, 256)) == own             # depth below 1
    assert sc.exact_place((192.0, 136.0, 64.5, 32.25, 65536.0, 256)) == own         # depth beyond 16 bits
    assert sc.exact_place((192.0, 136.0, 40000.5, 32.25, 512.0, 256)) == own        # view x beyond 16 bits
    assert sc.exact_place((192.0, 136.0, 64.5, -40000.5, 512.0, 256)) == own        # view y beyond 16 bits


def test_a_trace_is_read_whole_or_not_at_all():
    a, wa, pa = exact_corner(10, 10)
    b, _, _ = exact_corner(40, 12)
    c, _, _ = exact_corner(14, 44)
    good = line(7, 3, 0x20, 0, 1, [a, b, c]) + "\n" + line(7, 3, 0x2C, 1, 0, [corner(xy(1, 2)), corner(xy(3, 4)), corner(xy(5, 6)), corner(xy(7, 8))]) + "\n"
    polys = sc.parse_trace(good)
    assert [(p["pass"], p["stage"], p["code"], p["result"], p["drawn"], len(p["corners"])) for p in polys] == [(7, 3, 0x20, 0, 1, 3), (7, 3, 0x2C, 1, 0, 4)]
    assert polys[0]["corners"][0][0] == wa and polys[0]["corners"][0][3][:2] == pa and polys[1]["corners"][0] == (xy(1, 2), None, None, None)
    for bad in ("X 7 3 20 0 1 | " + " | ".join([a, b, c]),                                      # not a polygon line
                line(7, 3, 0x20, 0, 1, [a, b]),                                                 # a corner short
                line(7, 3, 0x28, 0, 1, [a, b, c]),                                              # a quad with three corners
                line(7, 3, 0x60, 0, 1, [a, b, c]),                                              # no polygon code
                line(7, 3, 0x20, 5, 0, [a, b, c]),                                              # no such result
                line(7, 3, 0x20, 0, 2, [a, b, c]),                                              # drawn is 0 or 1
                line(7, 3, 0x20, 0, 1, [a, b, corner(xy(1, 2))]),                               # an exact polygon without a record
                line(7, 3, 0x20, 1, 0, [a, corner(xy(1, 2)), corner(xy(3, 4))]),                # a record where none belongs
                line(7, 3, 0x20, 0, 1, [a, b, c.replace(" 200 ", " x ")]),                      # a field that is no number
                line(7, 3, 0x20, 0, 1, [a, b, c])[:-9],                                         # a line cut short
                line(7, 3, 0x20, 0, 1, [a, b, corner(1, (math.nan, 1.0, 1.0, 1.0, 1.0, 1), 0, (1.0, 1.0))]),
                line(7, 3, 0x20, 2, 1, [corner(xy(1, 2)), corner(xy(3, 4)), corner(xy(5, 6))])):  # drawn exactly without being exact
        with pytest.raises(sc.Problem):
            sc.parse_trace(good + bad + "\n")


def window_text(first, last, per_pass, stage=3):
    """A trace of the window first..last as the program writes it (a line per pass, `per_pass[i]` polygons under it, the
    closing line) and the line of totals it prints at its exit."""
    a, _, _ = exact_corner(10, 10)
    b, _, _ = exact_corner(40, 12)
    c, _, _ = exact_corner(14, 44)
    lines, n = [], 0
    for i, p in enumerate(range(first, last + 1)):
        lines.append(f"B {p} {stage} 1")
        lines += [line(p, stage, 0x20, 0, 1, [a, b, c])] * per_pass[i]
        n += per_pass[i]
    lines.append(f"E {last - first + 1} {n}")
    log = (f"steady: trace window {first}..{last}: closed; {last - first + 1} passes ({first}..{last}), {n} polygons asked about, "
           f"{n} by the lookup's own count\n")
    return lines, log


def judged(lines, first, last, log):
    try:
        return sc.judge_window(*sc.parse_window("\n".join(lines) + "\n"), first, last, log)
    except sc.Problem as e:
        return [str(e)]


def test_a_trace_that_lost_its_end_a_pass_or_a_polygon_is_not_the_whole_window():
    """The review's fault (m7-steady20a r1, finding 1): the same whole lines gone from both traces. Each cut leaves a file whose
    every line parses and which is equal to its twin cut the same way; each must be refused all the same."""
    lines, log = window_text(100, 105, [3, 0, 2, 4, 0, 1])
    assert len(lines) == 6 + 10 + 1 and judged(lines, 100, 105, log) == []
    polys = lambda ls: [(p["pass"], p["corners"]) for p in sc.parse_trace("\n".join(ls) + "\n")]      # noqa: E731

    # 1. a valid suffix cut from both: the last two passes and the closing line (and one line more, and only the closing line)
    for keep in (len(lines) - 4, len(lines) - 5, len(lines) - 1):
        cut = lines[:keep]
        assert polys(cut) == polys(list(cut))                   # the twin cut the same way agrees with it
        got = judged(cut, 100, 105, log)
        assert any("no closing line" in g for g in got), got
    got = judged(lines[:-4], 100, 105, log)
    assert any("no line for 2 of the window's 6 passes (the first: pass 104)" in g for g in got), got
    assert any("the program asked about 10 polygons in the window and the trace has 9" in g for g in got), got

    # 2. whole passes cut from the middle of both: pass 102 with its two polygons, then 102 and 103
    at = lines.index("B 102 3 1")
    for cut, gone, first_gone, left in ((lines[:at] + lines[at + 3:], 1, 102, 8), (lines[:at] + lines[at + 8:], 2, 102, 4)):
        got = judged(cut, 100, 105, log)
        assert any(f"no line for {gone} of the window's 6 passes (the first: pass {first_gone})" in g for g in got), got
        assert any(f"the lookup counted 10 polygons in the window and the trace has {left}" in g for g in got), got
    # ... and a pass without a polygon (101): only its one line is gone, no polygon's
    got = judged([ln for ln in lines if ln != "B 101 3 1"], 100, 105, log)
    assert got == ["the trace has no line for 1 of the window's 6 passes (the first: pass 101)"], got

    # 3. whole polygon records cut: one, and all of a pass
    one = lines[:at + 1] + lines[at + 2:]
    got = judged(one, 100, 105, log)
    assert any("closing line counts 6 passes and 10 polygons; the window has 6 passes and the trace 9 polygons' lines" in g for g in got), got
    assert any("the program asked about 10 polygons in the window and the trace has 9" in g for g in got), got
    assert any("the lookup counted 10 polygons in the window and the trace has 9" in g for g in got), got
    # the closing line rewritten to fit the cut: the counts that are not in the file still do not fit
    fitted = one[:-1] + ["E 6 9"]
    got = judged(fitted, 100, 105, log)
    assert got and all("closing line" not in g for g in got) and any("the lookup counted 10" in g for g in got), got
    # and the nearest whole one: the program's line with the same 9 makes that file the whole window
    assert judged(fitted, 100, 105, log.replace("10 polygons asked about, 10 by", "9 polygons asked about, 9 by")) == []

    # the totals themselves: one count off by one, no line, two lines, a window that was not closed, a write that failed
    assert any("the lookup counted 11" in g for g in judged(lines, 100, 105, log.replace("10 by the", "11 by the")))
    assert any("the program asked about 9" in g for g in judged(lines, 100, 105, log.replace("10 polygons asked", "9 polygons asked")))
    assert any("no line `steady: trace window" in g for g in judged(lines, 100, 105, ""))
    assert any("no line `steady: trace window" in g for g in judged(lines, 100, 105, log + log))
    open_log = "steady: trace window 100..105: NOT CLOSED (the run ended before a pass behind it); 6 passes, 10 polygons asked about\n"
    assert any("NOT CLOSED" in g for g in judged(lines[:-1], 100, 105, open_log))
    assert any("could not be written whole" in g for g in judged(lines, 100, 105, log + "steady: the trace could not be written whole\n"))
    # another window than the one asked for, a pass twice, a pass in which the feature did not work
    assert judged(lines, 100, 106, log) and judged(lines, 101, 105, log) and judged(lines, 100, 104, log)
    assert any("not the window's" in g for g in judged(lines[:1] + lines, 100, 105, log))
    assert any("was not at work in 1 passes" in g for g in judged(["B 101 3 0" if ln == "B 101 3 1" else ln for ln in lines], 100, 105, log))
    # the file's own order: a polygon under another pass's line, a line behind the closing line, a line of the account that does not parse
    assert "a polygon of pass 102 under the line of pass 101" in judged([ln for ln in lines if ln != "B 102 3 1"], 100, 105, log)[0]
    assert "behind the closing line" in judged(lines + ["B 106 3 1"], 100, 105, log)[0]
    for bad in ("B 100 3", "B 100 3 2", "B x 3 1", "E 6", "E 6 x", "B 100 3 1 | 0"):
        assert "does not parse" in judged([bad] + lines, 100, 105, log)[0], bad


def test_the_lines_that_are_not_kept_are_read_counted_and_compared_all_the_same(tmp_path):
    """A long replay keeps only the polygons of its situations (parse_window's `keep`). What is not kept is not out of the
    check: a cut, a bad line, a stray pass, a difference between the twins and a wrong drawn mark there are found as before."""
    lines, log = window_text(100, 105, [3, 0, 2, 4, 0, 1])
    text = "\n".join(lines) + "\n"
    whole, begun, closing = sc.parse_window(text)
    kept, begun2, closing2 = sc.parse_window(text, [(102, 102), (103, 103)])
    assert len(whole) == 10 and [p["pass"] for p in kept] == [102, 102, 103, 103, 103, 103] and kept == whole[3:9]
    assert (kept.total, kept.exact, kept.drawn, kept.passes) == (10, 10, 10, {100, 102, 103, 105})
    assert (whole.total, whole.exact, whole.drawn, whole.passes, whole.digest) == (10, 10, 10, kept.passes, kept.digest)
    assert (begun2, closing2) == (begun, closing) and sc.judge_window(kept, begun, closing, 100, 105, log) == []
    (tmp_path / "t").write_text(text)           # the open file is read as its text is
    with open(tmp_path / "t") as f:
        filed = sc.parse_window(f, [(102, 103)])
    assert filed == (kept, begun, closing) and (filed[0].total, filed[0].digest) == (10, kept.digest)
    keep = [(102, 103)]
    judged_kept = lambda ls, lg=log: sc.judge_window(*sc.parse_window("\n".join(ls) + "\n", keep), 100, 105, lg)     # noqa: E731

    # planted, each in a pass that is NOT kept (100, 105). A polygon's line cut:
    got = judged_kept(lines[:1] + lines[2:])
    assert any("the lookup counted 10 polygons in the window and the trace has 9" in g for g in got), got
    assert any("closing line counts 6 passes and 10 polygons; the window has 6 passes and the trace 9 polygons' lines" in g for g in got), got
    # a line that does not parse:
    with pytest.raises(sc.Problem, match="trace line 2 does not parse"):
        sc.parse_window("\n".join(lines[:1] + [lines[1] + " 7"] + lines[2:]) + "\n", keep)
    # a polygon marked drawn that is not exact:
    with pytest.raises(sc.Problem, match="not exact is marked drawn"):
        sc.parse_window("\n".join(lines[:1] + [line(100, 3, 0x20, 1, 1, [corner(1), corner(2), corner(3)])] + lines[2:]) + "\n", keep)
    # a pass outside the window, with its polygon:
    got = judged_kept(["B 99 3 1", lines[1].replace("P 100 ", "P 99 ")] + lines)
    assert "a traced polygon in pass 99, outside the window" in got, got

    # the twins: measure (no drawn mark) and on (every exact polygon drawn)
    undrawn = lambda ln: ln.replace(" 20 0 1 | ", " 20 0 0 | ") if ln.startswith("P ") else ln       # noqa: E731
    on = sc.parse_window(text, keep)[0]
    measure = sc.parse_window("\n".join(undrawn(ln) for ln in lines) + "\n", keep)[0]
    assert (measure.drawn, measure.digest) == (0, on.digest) and sc.judge_twin_traces(measure, on) == []
    last = len(lines) - 2                       # the one polygon of pass 105
    assert lines[last].startswith("P 105 ")
    a, _, _ = exact_corner(10, 10)
    other, _, _ = exact_corner(11, 10)
    moved = lines[:last] + [lines[last].replace(a, other)] + lines[last + 1:]
    assert moved != lines
    got = sc.judge_twin_traces(measure, sc.parse_window("\n".join(moved) + "\n", keep)[0])
    assert got == ["measure's and on's traces differ (10 and 10 polygons)"], got
    # ... also when only its stage, its code or its result differs, and when one twin has a polygon more in a pass that is not kept
    for change in ((" 3 20 0 1 | ", " 4 20 0 1 | "), (" 3 20 0 1 | ", " 3 30 0 1 | ")):
        other_on = sc.parse_window("\n".join(lines[:last] + [lines[last].replace(*change)] + lines[last + 1:]) + "\n", keep)[0]
        assert sc.judge_twin_traces(measure, other_on)[:1] == ["measure's and on's traces differ (10 and 10 polygons)"], change
    more = sc.parse_window("\n".join(lines[:last] + [lines[last]] + lines[last:]) + "\n", keep)[0]
    assert sc.judge_twin_traces(measure, more) == ["measure's and on's traces differ (10 and 11 polygons)"]
    # the drawn marks outside the kept passes: one in measure; one exact polygon of on without its mark
    marked = sc.parse_window("\n".join(ln if i != 1 else lines[1] for i, ln in enumerate(undrawn(ln) for ln in lines)) + "\n", keep)[0]
    assert sc.judge_twin_traces(marked, on) == ["the traces' drawn marks are not none in measure and every exact polygon in on"]
    unmarked = sc.parse_window("\n".join(lines[:last] + [undrawn(lines[last])] + lines[last + 1:]) + "\n", keep)[0]
    assert sc.judge_twin_traces(measure, unmarked) == ["the traces' drawn marks are not none in measure and every exact polygon in on"]


def test_a_base_program_that_is_the_tip_program_is_refused(tmp_path, capsys):
    """The review's finding 2: `--program X --base-program X` compared the tip with itself and called it the base."""
    exe = "tools/pc/steady_check.py"        # any file stands in for the program: the refusal comes before anything is run
    assert sc.main(["--program", exe, "--base-program", exe]) == 2
    assert "is the tip's program" in capsys.readouterr().err and "byte for byte" in sc.base_is_tip(ROOT / exe, ROOT / exe)
    # through a link too: another name of the same file
    (tmp_path / "linked").symlink_to(ROOT / exe)
    assert sc.main(["--program", exe, "--base-program", str(tmp_path / "linked")]) == 2
    assert "is the tip's program" in capsys.readouterr().err
    # and where the comparison is made, for a caller that does not come through main
    a = types.SimpleNamespace(base_program=exe)
    with pytest.raises(sc.Problem, match="is the tip's program"):
        sc.part_path(a, None, ROOT / exe, tmp_path, "scene", [], [], [], None)


def test_a_copy_of_the_tip_program_under_another_name_is_refused(tmp_path, capsys):
    exe = ROOT / "tools/pc/steady_check.py"
    copy = tmp_path / "base" / "pc_game"
    copy.parent.mkdir()
    copy.write_bytes(exe.read_bytes())
    assert sc.main(["--program", str(exe.relative_to(ROOT)), "--base-program", str(copy)]) == 2
    assert f"--base-program {copy} is the tip's program" in capsys.readouterr().err
    a = types.SimpleNamespace(base_program=str(copy))
    with pytest.raises(sc.Problem, match="byte for byte"):
        sc.part_path(a, None, exe, tmp_path, "scene", [], [], [], None)
    # the nearest program that is a base: one byte of it is another
    data = bytearray(exe.read_bytes())
    data[-1] ^= 1
    copy.write_bytes(bytes(data))
    assert sc.base_is_tip(exe, copy) is None
    # a base program that is not there is still its own error
    assert sc.main(["--program", str(exe.relative_to(ROOT)), "--base-program", str(tmp_path / "none")]) == 2
    assert "not found" in capsys.readouterr().err


def test_the_places_the_program_gave_are_judged_against_this_files_own():
    a, wa, pa = exact_corner(10, 10)
    b, _, _ = exact_corner(40, 12)
    c, _, _ = exact_corner(14, 44)
    problems, rows = sc.judge_places(sc.parse_trace(line(7, 3, 0x20, 0, 1, [a, b, c])))
    assert problems == [] and len(rows) == 3 and rows[0] == (7, wa, pa, pa)
    # measured (not drawn): the drawn place is the whole pixel
    _, rows = sc.judge_places(sc.parse_trace(line(7, 3, 0x20, 0, 0, [a, b, c])))
    assert rows[0][2] == (10.0, 10.0) and rows[0][3] == pa
    rec = rec_at(10, 10)
    place, how = sc.exact_place(rec)
    word = xy(10, 10)
    for wrong, text in ((corner(word, rec, how, (place[0] + 0.01, place[1])), "this file computes"),
                        (corner(word, rec, how, (place[0], place[1] - 0.01)), "this file computes"),
                        (corner(word, rec, 1, place), "placed by rule 1"),
                        (corner(xy(13, 10), rec, how, place), "was given a place"),            # the word 3 pixels above its record
                        (corner(xy(7, 10), rec, how, place), "was given a place"),             # 3 below (2 is still the range)
                        (corner(xy(10, 12), rec, how, place), "was given a place")):
        problems, _ = sc.judge_places(sc.parse_trace(line(7, 3, 0x20, 0, 1, [wrong, b, c])))
        assert len(problems) == 1 and text in problems[0], (problems, text)
    # the ends of the range are still places: the word 2 below and 1 above its record
    for word_ok in (xy(8, 10), xy(11, 10)):
        problems, _ = sc.judge_places(sc.parse_trace(line(7, 3, 0x20, 0, 1, [corner(word_ok, rec, how, place), b, c])))
        assert problems == [], problems
    # many wrong places: the first eight and a count
    problems, _ = sc.judge_places(sc.parse_trace("\n".join(line(7, 3, 0x20, 0, 1, [corner(word, rec, 1, place), b, c]) for _ in range(20))))
    assert len(problems) == 9 and problems[-1] == "... and 12 more places"


def test_distances_are_in_pixels_at_scale_and_a_still_camera_is_seen():
    rows = [(1, 0, (10.0, 10.0), (10.0, 10.0)), (1, 0, (10.0, 10.0), (10.3, 10.4)), (2, 0, (13.0, 10.0), (13.0, 10.0))]
    n, largest, mean = sc.distances(rows, 4)
    assert n == 3 and largest == pytest.approx(2.0) and mean == pytest.approx(2.0 / 3)
    assert sc.distances([], 4) == (0, 0.0, 0.0)
    still = [(p, 0, (0.0, 0.0), (50.0 + 0.01 * p, 60.0)) for p in range(10)]
    moving = [(p, 0, (0.0, 0.0), (50.0 + 1.5 * p, 60.0)) for p in range(10)]
    assert sc.turned(still) == (0, 9, 9) and sc.turned(moving) == (9, 9, 0) and sc.turned(moving[:1]) == (0, 0, 0)
    # the town draws a new picture every fourth pass: a turn all the same; a turn that stops for STILL + 1 passes is not one
    fourth = [(p, 0, (0.0, 0.0), (50.0 + 1.5 * (p // 4), 60.0)) for p in range(40)]
    assert sc.turned(fourth) == (9, 39, 3)
    stop = sc.STILL + 1
    stopped = moving + [(10 + p, 0, (0.0, 0.0), (50.0 + 1.5 * 9, 60.0)) for p in range(stop)] + [(10 + stop, 0, (0.0, 0.0), (90.0, 60.0))]
    assert sc.turned(stopped) == (10, 10 + stop, stop) and sc.turned(stopped[:-2])[2] == sc.STILL
    # where the run lies, for the failure's line: after pass 9, to the move at the last pass; with no later move, to the end
    assert sc.still_run(stopped) == (9, 10 + stop) and sc.still_run(stopped[:-1]) == (9, None) and sc.still_run(still) == (0, None)
    assert sc.still_run(fourth)[0] == 0 and sc.still_run(moving[:1]) == (0, None) and sc.still_run([]) == (None, None)


def test_the_shared_edges_of_a_pass_are_found_and_measured():
    a, wa, pa = exact_corner(10, 10)
    b, wb, pb = exact_corner(40, 12)
    c, wc, _ = exact_corner(14, 44)
    d, wd, _ = exact_corner(44, 46)
    plain = lambda w: corner(w)     # noqa: E731
    text = "\n".join([
        line(1, 0, 0x20, 0, 1, [a, b, c]),                                      # exact
        line(1, 0, 0x20, 0, 1, [b, c, d]),                                      # exact, shares b-c with the same places
        line(1, 0, 0x20, 1, 0, [plain(wa), plain(wb), plain(xy(20, 0))]),       # whole-pixel, shares a-b with the first
        line(1, 0, 0x20, 1, 0, [plain(wa), plain(xy(20, 0)), plain(xy(0, 0))]),  # whole-pixel, shares an edge with the third
        line(2, 0, 0x20, 0, 1, [a, b, c]),                                      # the next pass: nothing shared with pass 1
    ])
    got = sc.cracks(sc.parse_trace(text), 4)
    want_gap = 4 * max(math.hypot(pa[0] - 10, pa[1] - 10), math.hypot(pb[0] - 40, pb[1] - 12))
    assert (got["passes"], got["mixed"], got["exact"], got["exact_differ"], got["whole"]) == (2, 1, 1, 0, 1)
    assert got["mixed_max"] == pytest.approx(want_gap) and got["mixed_mean"] == pytest.approx(want_gap)
    # where to look: the widest mixed edge's pass and ends; a wider one in a later pass takes its place, a narrower one does not
    assert got["worst"] == (1, (10, 10), (40, 12))
    far = corner(wd, rec_at(44, 46, fx=0.9), 0, (sc.exact_place(rec_at(44, 46, fx=0.9))[0][0] + 7.0, 46.0))
    wide = "\n".join([line(3, 0, 0x20, 0, 1, [c, far, a]), line(3, 0, 0x20, 1, 0, [plain(wc), plain(wd), plain(xy(0, 0))])])
    got = sc.cracks(sc.parse_trace(text + "\n" + wide), 4)
    assert got["mixed"] == 2 and got["worst"] == (3, (14, 44), (44, 46)) and got["mixed_max"] > want_gap + 20
    got = sc.cracks(sc.parse_trace(wide + "\n" + text), 4)
    assert got["worst"] == (3, (14, 44), (44, 46))
    assert sc.cracks(sc.parse_trace(line(2, 0, 0x20, 0, 1, [a, b, c])), 4)["worst"] is None
    # which of the mixed edges reach the picture: both of the above do; the same pair of polygons moved off its left side does not,
    # and one whose one end is inside does
    assert (got["seen"], got["seen_worst"], got["seen_max"]) == (2, got["worst"], got["mixed_max"])

    def pair(x0, y0, x1, y1, at):
        e, we, _ = exact_corner(x0, y0)
        f, wf, _ = exact_corner(x1, y1)
        g, _, _ = exact_corner(x0, y0 + 30)
        return "\n".join([line(at, 0, 0x20, 0, 1, [e, f, g]), line(at, 0, 0x20, 1, 0, [plain(we), plain(wf), plain(xy(x0, y0 - 30))])])
    outside = sc.cracks(sc.parse_trace(pair(-388, 248, -876, 424, 5)), 4)
    assert (outside["mixed"], outside["seen"], outside["seen_worst"], outside["seen_max"]) == (1, 0, None, 0.0) and outside["worst"][0] == 5
    half = sc.cracks(sc.parse_trace(pair(-388, 100, 30, 110, 6) + "\n" + pair(-388, 248, -876, 424, 6)), 4)
    assert (half["mixed"], half["seen"]) == (2, 1) and half["seen_worst"] == (6, (-388, 100), (30, 110))
    # the picture's sides: a point MARGIN outside still counts, one pixel farther does not; an edge that only crosses a corner's
    # outside does not; one that passes through the picture with both ends outside does
    m, (w, h) = sc.MARGIN, sc.PICTURE
    assert sc.on_picture((-m, 10), (-m - 50, 10)) and not sc.on_picture((-m - 1, 10), (-m - 50, 10))
    assert sc.on_picture((w - 1 + m, 10), (w + 99, 10)) and not sc.on_picture((w + m, 10), (w + 99, 10))
    assert sc.on_picture((10, h - 1 + m), (10, h + 99)) and not sc.on_picture((10, h + m), (10, h + 99))
    assert sc.on_picture((10, -m), (10, -99)) and not sc.on_picture((10, -m - 1), (10, -99))
    assert sc.on_picture((-100, 120), (500, 120)) and sc.on_picture((160, -300), (160, 900)) and sc.on_picture((5, 5), (5, 5))
    assert not sc.on_picture((-60, 20), (20, -60)) and sc.on_picture((-20, 20), (20, -20))
    # the crop for an edge's picture: around the middle of its part in the picture, kept inside the picture; none without such a part
    assert sc.edge_crop((100, 100), (140, 120)) == (80, 80, 80, 60)
    assert sc.edge_crop((-388, 100), (30, 110)) == (0, 80, 80, 60) and sc.edge_crop((300, 230), (900, 500)) == (240, 180, 80, 60)
    assert sc.edge_crop((-388, 248), (-876, 424)) is None and sc.edge_crop((-4, 10), (-4, 90)) is None
    box = sc.edge_crop((-100, 120), (500, 120))
    assert box == (120, 90, 80, 60) and all(0 <= box[k] and box[k] + box[k + 2] <= sc.PICTURE[k] for k in (0, 1))
    # two exact polygons that place a shared corner differently (two records for one word)
    b2 = corner(wb, rec_at(40, 12, fx=0.9), 0, sc.exact_place(rec_at(40, 12, fx=0.9))[0])
    assert math.floor(rec_at(40, 12, fx=0.9)[0]) == 40
    got = sc.cracks(sc.parse_trace(line(1, 0, 0x20, 0, 1, [a, b, c]) + "\n" + line(1, 0, 0x20, 0, 1, [b2, c, d])), 4)
    assert (got["exact"], got["exact_differ"], got["mixed"]) == (1, 1, 0) and got["exact_max"] > 1.0
    # a quad's outline is 0 1 3 2: its diagonal is no edge
    q = line(1, 0, 0x28, 0, 1, [a, b, c, d])
    got = sc.cracks(sc.parse_trace(q + "\n" + line(1, 0, 0x20, 1, 0, [plain(wb), plain(wc), plain(xy(0, 0))])), 4)
    assert got["mixed"] == 0
    got = sc.cracks(sc.parse_trace(q + "\n" + line(1, 0, 0x20, 1, 0, [plain(wb), plain(wd), plain(xy(0, 0))])), 4)
    assert got["mixed"] == 1
    # a measured run draws nothing exactly: no mixed edge
    got = sc.cracks(sc.parse_trace(line(1, 0, 0x20, 0, 0, [a, b, c]) + "\n" + line(1, 0, 0x20, 1, 0, [plain(wa), plain(wb), plain(xy(0, 0))])), 4)
    assert (got["mixed"], got["whole"]) == (0, 1)


def test_the_counts_of_the_feature_are_held_against_the_lookups_own():
    steady = ("steady: stage 3: polygons 10, exact 6, no record 2, some corners 1, expired 0, clipped 1; exact 600 permille\n"
              "steady: stage 3 code 2Ch: exact 6, no record 2, some corners 1, expired 0, clipped 1\n")
    lookup = "precise: stage 3 code 2Ch: all=7 some=1 none=1 no address=1\n"
    s, lk = sc.program_counts(steady), sc.lookup_counts(lookup)
    assert s == {(3, 0x2C): [6, 2, 1, 0, 1]} and lk == {(3, 0x2C): (7, 1, 2)} and sc.compare_counts(s, lk) == []
    assert len(sc.compare_counts(s, sc.lookup_counts(lookup.replace("all=7", "all=6")))) == 1
    assert len(sc.compare_counts(s, sc.lookup_counts(lookup.replace("stage 3", "stage 4")))) == 2      # a row only one side has
    assert sc.lookup_counts(lookup.replace("stage 3", "stage other")) == {(64, 0x2C): (7, 1, 2)}
    for f in (sc.program_counts, sc.lookup_counts):
        with pytest.raises(sc.Problem):
            f("pc_game: nothing of the kind\n")
    table = sc.stage_table(s)
    assert table == ["stage   3: 10 polygons, 6 exact (600 permille); not exact: 2Ch no record 2; 2Ch some corners 1; 2Ch clipped 1"]
    polys = sc.parse_trace(line(1, 3, 0x2C, 1, 0, [corner(1), corner(2), corner(3), corner(4)]))
    assert sc.trace_counts(polys) == {(3, 0x2C): [0, 1, 0, 0, 0]}


def test_a_runs_own_lines_say_whether_it_drew_exactly():
    run = lambda text: types.SimpleNamespace(name="scene mode", text=text)      # noqa: E731
    drew = "steady: renderer: polygons drawn exactly 500, kept whole-pixel for a wrapped corner 2, places refused 0\n"
    none = drew.replace("exactly 500", "exactly 0").replace("corner 2", "corner 0")
    assert sc.judge_feature_lines(run(drew), "on") == []
    assert sc.judge_feature_lines(run(none), "measure") == []
    assert sc.judge_feature_lines(run("gpu_select: renderer=vulkan\n"), "plain") == []
    assert "no polygon was drawn exactly" in sc.judge_feature_lines(run(none), "on")[0]
    assert "drew 500 polygons exactly" in sc.judge_feature_lines(run(drew), "measure")[0]
    assert "refused 3 places" in sc.judge_feature_lines(run(drew.replace("refused 0", "refused 3")), "on")[0]
    assert "no line" in sc.judge_feature_lines(run(""), "on")[0] and "no line" in sc.judge_feature_lines(run(drew + drew), "on")[0]
    for mode in ("plain", "base", "off"):
        assert "printed a line of the feature" in sc.judge_feature_lines(run(drew), mode)[0]


def test_the_modes_arguments():
    a = types.SimpleNamespace(scale=4)
    plain = sc.steady_args(a, "plain")
    assert plain == ["--renderer", "vulkan", "--scale", "4", "--precise-trace", "10"] and sc.steady_args(a, "base") == plain
    on = sc.steady_args(a, "on", ("t.trace", 100, 340))
    assert on == plain + ["--option", "graphics.steady_models=on", "--steady-count", "--steady-trace", "t.trace@100-340"]
    measure = sc.steady_args(a, "measure", ("t.trace", 100, 340))
    assert measure == plain + ["--steady-measure", "--steady-count", "--precise", "count", "--steady-trace", "t.trace@100-340"]
    assert "--steady-trace" not in sc.steady_args(a, "plain", ("t.trace", 1, 2)) and "--option" not in measure
    with pytest.raises(sc.Problem):
        sc.steady_args(a, "other")


def chunks(data):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    at, out = 8, []
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        assert struct.unpack(">I", data[at + 8 + n:at + 12 + n])[0] == zlib.crc32(kind + body)
        out.append((kind, body))
        at += 12 + n
    return out


def test_the_sheet_and_the_animated_picture(tmp_path):
    pic = (4, 3, bytes(range(36)))
    rows = sc.crop(pic, (1, 1, 2, 2))
    assert rows == [bytes(range(15, 21)), bytes(range(27, 33))]
    for box in ((3, 0, 2, 1), (0, 2, 1, 2), (-1, 0, 1, 1)):
        with pytest.raises(sc.Problem):
            sc.crop(pic, box)
    w, h, rgb = sc.beside([rows, rows], gap=1)
    assert (w, h) == (5, 2) and rgb[:15] == rows[0] + b"\xff\xff\xff" + rows[0]
    w2, h2, rgb2 = sc.above([(w, h, rgb), (w, h, rgb)], gap=1)
    assert (w2, h2) == (5, 5) and len(rgb2) == 5 * 5 * 3 and rgb2[30:45] == b"\xff" * 15
    sc.write_png(tmp_path / "a.png", w2, h2, rgb2)
    got = chunks((tmp_path / "a.png").read_bytes())
    assert [k for k, _ in got] == [b"IHDR", b"IDAT", b"IEND"] and struct.unpack(">II", got[0][1][:8]) == (5, 5)
    raw = zlib.decompress(got[1][1])
    assert b"".join(raw[i * 16 + 1:(i + 1) * 16] for i in range(5)) == rgb2
    sc.write_apng(tmp_path / "b.png", w, h, [rgb, rgb2[:30], rgb], 133)
    got = chunks((tmp_path / "b.png").read_bytes())
    assert [k for k, _ in got] == [b"IHDR", b"acTL", b"fcTL", b"IDAT", b"fcTL", b"fdAT", b"fcTL", b"fdAT", b"IEND"]
    assert struct.unpack(">II", got[1][1]) == (3, 0)
    seq = [struct.unpack(">I", body[:4])[0] for kind, body in got if kind in (b"fcTL", b"fdAT")]
    assert seq == [0, 1, 2, 3, 4]       # one running number over the frame headers and the later frames' data
    assert struct.unpack(">IIIIIHH", got[2][1][:24])[1:] == (5, 2, 0, 0, 133, 1000)
    assert zlib.decompress(got[5][1][4:]) == b"".join(b"\0" + rgb2[y * 15:(y + 1) * 15] for y in range(2))


def test_setup_errors_end_with_status_2(tmp_path, capsys):
    assert sc.main(["--program", "build/pc/no_such_program"]) == 2
    assert "not found: run `make pc-vk-game`" in capsys.readouterr().err
    exe = ROOT / "tools/pc/steady_check.py"         # any file that exists stands in for the program: the arguments are refused first
    for bad in (["--turn", "10"], ["--random-passes", "5"], ["--frames", "1"], ["--frames", "200"]):
        assert sc.main(["--program", str(exe.relative_to(ROOT)), *bad]) == 2
        assert "--turn takes 40 or more" in capsys.readouterr().err
    for bad in (["--first", "0"], ["--first", "206"], ["--turn", "100", "--first", "66"]):      # 36 frames from 206 end at pass 241
        assert sc.main(["--program", str(exe.relative_to(ROOT)), *bad]) == 2
        assert "--first and the --frames after it lie within the turn" in capsys.readouterr().err
    # the run from power-on has one input: the moments file's own `press:` list or --press-file, never both
    # (the steady moments have no list of their own since the ruin's scene left them: the frame moments' file has one)
    assert sc.main(["--program", str(exe.relative_to(ROOT)), "--moments", "config/pc_frame_moments.yaml",
                    "--press-file", "config/pc_play_death.press"]) == 2
    assert "one input for the run from power-on, not two" in capsys.readouterr().err
    for bad in (["--scale", "1"], ["--scale", "9"], ["--part", "other"]):
        with pytest.raises(SystemExit) as e:
            sc.main(["--program", str(exe.relative_to(ROOT)), *bad])
        assert e.value.code == 2


def test_two_pictures_are_compared_pixel_for_pixel_or_not_at_all():
    one = [bytes(12), bytes(12)]
    assert sc.differing(one, [bytes(12), bytes(12)]) == (0, None)
    two = [bytes(12), bytes(9) + b"\0\0\1"]                  # the planted fault: one channel of one pixel, the last of the picture
    assert sc.differing(one, two) == (1, (3, 1, 3, 1))
    three = [b"\1" + bytes(11), bytes(9) + b"\0\0\1"]
    assert sc.differing(one, three) == (2, (0, 0, 3, 1))
    for bad in ([bytes(12)], [bytes(12), bytes(9)], [bytes(12), bytes(15)]):
        with pytest.raises(sc.Problem):
            sc.differing(one, bad)
    with pytest.raises(sc.Problem):
        sc.differing([], [])
    assert sc.flat_boxes(["title", "street@8,16,24,100"]) == {"title": None, "street": (8, 16, 24, 100)}
    for bad in ("@1,2,3,4", "a@1,2,3", "a@1,2,0,4", "a@1,2,3,x", "a@-1,2,3,4"):
        with pytest.raises(sc.Problem):
            sc.flat_boxes([bad])


class FlatRun:
    """A run of the flat part without the game: `windows` {vblank: (w, h, rgb) or None}."""

    def __init__(self, name, text, windows):
        self.name, self.text, self.windows, self.ok, self.msg, self.log = name, text, windows, True, "", "log"

    def window(self, vblank):
        return self.windows[vblank]

    def line(self):
        return f"run     {self.name}"


def flat_part(tmp_path, on_pixels, flat, lost=False, drawn=7):
    """part_flat on a 16x8 window at scale 4 (4x2 at the original size), two moments at the vblanks 30 and 40; `on_pixels`:
    {vblank: [(x, y)]} the pixels the run with the option on draws differently."""
    made = {}

    def run(a, program, out, label, mode, args, moments, presses, card_opts, frames, window=False, shown=()):
        text = "" if mode != "flat-on" else f"steady: renderer: polygons drawn exactly {drawn}, kept whole-pixel for a wrapped corner 0, places refused 0\n"
        windows = {}
        for v in shown:
            rgb = bytearray(16 * 8 * 3)
            for x, y in (on_pixels.get(v, ()) if mode == "flat-on" else ()):
                rgb[(y * 16 + x) * 3] = 9
            windows[v] = None if lost and mode == "flat-on" and v == 40 else (16, 8, bytes(rgb))
        made[mode] = (frames, tuple(shown), window)
        return FlatRun(f"{label} {mode}", text, windows)

    sp = types.SimpleNamespace(probe=lambda *x: (500, {"menu": 30, "street": 40}, 40), Run=run,
                               judge_definition=lambda ref, r: ([], [f"passes  {r.name}: equal"]))
    a = types.SimpleNamespace(scale=4, flat_boxes=sc.flat_boxes(flat), pictures=None)
    problems, report = sc.part_flat(a, sp, None, tmp_path, "g", [{"name": "menu"}, {"name": "street"}], [], [], None)
    assert made["flat-on"] == (502, (30, 40), True) and made["flat-off"] == (502, (), False)
    return problems, "\n".join(report)


def test_a_flat_moment_is_the_same_window_with_the_option_on(tmp_path):
    problems, report = flat_part(tmp_path, {}, ["menu", "street"])
    assert not problems and report.count(": 0 pixels differ; judged: the box 16x8 at (0, 0): 0 differ") == 2
    # the planted fault: one pixel of the menu's window is another with the option on
    problems, report = flat_part(tmp_path, {30: [(15, 7)]}, ["menu"])
    assert problems == ["g menu: 1 pixels of the box 16x8 at (0, 0) differ with the option on (within x 15..15, y 7..7 of the box): "
                        "something flat moved"]
    assert "g street: the 16x8 window, plain against on: 0 pixels differ; not judged (no --flat)" in report
    # a named box, in pixels of the original size: the nearest pixel outside it passes and is printed, the first inside fails
    problems, report = flat_part(tmp_path, {40: [(8, 3)]}, ["street@0,0,2,2"])
    assert not problems and "g street: the 16x8 window, plain against on: 1 pixels differ (within x 8..8, y 3..3); judged: the box 8x8 at (0, 0): 0 differ" in report
    problems, _ = flat_part(tmp_path, {40: [(7, 3)]}, ["street@0,0,2,2"])
    assert len(problems) == 1 and "g street: 1 pixels of the box 8x8 at (0, 0)" in problems[0]
    problems, _ = flat_part(tmp_path, {40: [(7, 3)]}, ["street@1,0,2,2"])
    assert len(problems) == 1 and "(within x 3..3, y 3..3 of the box)" in problems[0]
    # what cannot be judged fails: a window that was not written, a box outside the window, a run with the option on that drew nothing exactly
    problems, _ = flat_part(tmp_path, {}, ["menu", "street"], lost=True)
    assert problems == ["g: no picture of the window at street"]
    with pytest.raises(sc.Problem, match="does not fit"):
        flat_part(tmp_path, {}, ["street@3,0,2,2"])
    problems, _ = flat_part(tmp_path, {}, ["menu"], drawn=0)
    assert problems == ["g flat-on: the option was on and no polygon was drawn exactly"]


def test_the_flat_part_and_its_named_moments_go_together(capsys):
    exe = ROOT / "tools/pc/steady_check.py"
    for bad, says in ((["--part", "flat"], "the flat part and --flat go together"), (["--flat", "boss-room"], "the flat part and --flat go together"),
                      (["--part", "flat", "--flat", "no-such-moment"], "--flat names no moment of this run: no-such-moment"),
                      (["--part", "flat", "--flat", "town-tree", "--only", "boss-room"], "--flat names no moment of this run: town-tree"),
                      (["--part", "flat", "--flat", "boss-room@1,2"], "NAME or NAME@X,Y,W,H")):
        assert sc.main(["--program", str(exe.relative_to(ROOT)), *bad]) == 2
        assert says in capsys.readouterr().err
    with pytest.raises(SystemExit):
        sc.main(["--program", str(exe.relative_to(ROOT)), "--turn-button", "CIRCLE"])


def test_the_moments_files_name_three_scenes_and_cards_the_frame_list_has_too():
    """config/pc_steady_moments.yaml: a boss room and the town from cards whose entries are the ones of
    config/pc_frame_moments.yaml (frame_card.py caches a card by name and arguments: two definitions of one name would make two
    cards). config/pc_steady_ruin_moments.yaml: the first ruin, one moment of a run from power-on that takes a committed route
    (--press-file), inside that route's wait: the turn's passes lie between two of the route's presses, so the turn is the
    only input (the press passes and holds are read from the route itself)."""
    import redux_frame as rf
    mine, theirs = ROOT / sc.MOMENTS, rf.MOMENTS_FILE
    listed = rf.load_moments(mine)
    assert [(m["name"], m.get("card")) for m in listed] == [("boss-room", "ruin-boss"), ("town-tree", "town")]
    cards, ref = rf.load_cards(mine, listed), rf.load_cards(theirs, rf.load_moments(theirs))
    assert set(cards) == {"ruin-boss", "town"} and all(cards[c] == ref[c] for c in cards)
    assert rf.load_presses(mine) == []
    ruin = rf.load_moments(ROOT / "config/pc_steady_ruin_moments.yaml")
    assert [(m["name"], m.get("card")) for m in ruin] == [("ruin-fight", None)]
    at = int(ruin[0]["spec"].removeprefix("pass:"))
    route = rf.load_run_presses(ROOT / "config/pc_play_death.press", "route")
    passes = sorted(int(p["spec"].removeprefix("pass:")) for p in route if p["spec"].startswith("pass:"))
    assert len(passes) == len(route) and passes
    held = max(int(p["spec"].removeprefix("pass:")) + p["hold"] for p in route if int(p["spec"].removeprefix("pass:")) <= at)
    after = [v for v in passes if v > at]
    assert held < at and after and after[0] > at + 240 + 2, (held, at, after[:1])
    by_name = {m["name"]: m["spec"] for m in rf.load_moments(theirs)}
    assert {m["name"]: m["spec"] for m in listed if m.get("card")} == {"boss-room": by_name["boss-dark-left"], "town-tree": by_name["tree-green"]}


def state_log(rows):
    """A --jev-log's text as src/pc/game/jev_link.c writes its state lines: {pass: {field: value}}."""
    return "jev 1 mode=replay backend=pc\n" + "".join(
        f"S pass={p} cd=3 " + " ".join(f"{k}={v}" for k, v in r.items()) + "\n" for p, r in sorted(rows.items()))


def played_rows(first=100, last=160, **changes):
    """The state lines of a window in which every situation of the tests below is reached: locked from 110 to 130, the buster
    fired at 115, half a turn over the passes 131..137, a shot record in use from 140, the game paused (gmode 4) at 150..155."""
    rows = {}
    for p in range(first, last + 1):
        yaw = 1000 if p <= 131 else min(1000 + 2048, 1000 + 350 * (p - 131))
        rows[p] = dict(stage=0, gmode=4 if 150 <= p <= 155 else 3, mode=0, wsel=0, lock=int(110 <= p <= 130), fire=int(p == 115), yaw=yaw,
                       shots="s0:139" if p >= 140 else "-")
    for p, r in changes.items():
        rows[int(p[1:])].update(r)
    return sc.state_rows(state_log(rows))


def needs_of(needs, rows, presses=(), picture=None, exact=5, first=100, last=160):
    sit = dict(first=first, last=last, press=[], needs=needs)
    return sc.judge_needs("here", sit, rows, list(presses), picture, exact)


TRIANGLE = [dict(spec="pass:138", button="R2+TRIANGLE", hold=6)]
SQUARE = [dict(spec="pass:90", button="SQUARE", hold=4)]


def test_the_state_lines_are_read_as_the_program_writes_them():
    rows = played_rows()
    assert sorted(rows) == list(range(100, 161)) and rows[115]["fire"] == 1 and rows[140]["shots"] == "s0:139" and rows[139]["shots"] == "-"
    assert rows[137]["yaw"] == 3048 and rows[150]["gmode"] == 4


def test_each_need_is_met_by_the_run_that_reaches_it():
    """The same window meets every need; the line says where, counted from the state lines."""
    rows = played_rows()
    movie = (2, 1, bytes([8, 16, 24, 9, 16, 24]))           # one value (9) no 15-bit pixel has
    needs = dict(lock=1, gmode=4, turn=1024, lock_then_turn=1024, special_shot=True, no_special=True, colours24=True, exact="some")
    problems, lines = needs_of(needs, rows, TRIANGLE, movie)
    assert problems == [] and len(lines) == len(needs)
    text = "\n".join(lines)
    assert "lock=1 in 21 of 61 passes (first 110)" in text and "gmode=4 in 6 of 61 passes (first 150)" in text
    assert "turns by 1050 of 4096 over the passes 131..134" in text and "(lock=1 from pass 110, 21 passes before it)" in text
    assert "a shot record in use in 21 passes (first 140), TRIANGLE pressed, no SQUARE" in text
    assert "wsel=0 and mode=0 in all 61 passes, fire=1 in 1 (first 115)" in text
    assert "1 of the native picture's 6 colour values" in text and "5 polygons drawn exactly" in text


@pytest.mark.parametrize("need,want,kwargs,planted", [
    ("lock", 1, dict(rows=("lock", 0)), "the player never locks on"),
    ("gmode", 4, dict(rows=("gmode", 3)), "the game is never paused"),
    ("turn", 1024, dict(slow=True), "the heading turns at the ordinary rate only"),
    ("lock_then_turn", 1024, dict(rows=("lock", 0)), "a quick turn with no lock-on before it"),
    ("special_shot", True, dict(presses=[]), "a shot but no TRIANGLE press"),
    ("special_shot", True, dict(presses=TRIANGLE + [dict(spec="pass:120", button="SQUARE", hold=4)]), "a buster shot in the same window"),
    ("special_shot", True, dict(rows=("shots", "-")), "TRIANGLE pressed but no shot record"),
    ("no_special", True, dict(rows=("wsel", 11)), "a special weapon is chosen"),
    ("no_special", True, dict(rows=("fire", 0)), "the buster is never fired"),
    ("colours24", True, dict(picture=(2, 1, bytes([8, 16, 24, 255, 0, 33]))), "a 15-bit picture"),
    ("colours24", True, dict(picture=None), "no picture"),
    ("exact", "some", dict(exact=0), "nothing drawn exactly"),
    ("exact", "none", dict(exact=1), "one polygon drawn exactly on a flat screen"),
], ids=lambda v: v if isinstance(v, str) and " " in v else None)
def test_a_run_that_does_not_reach_its_situation_fails(need, want, kwargs, planted):
    """The planted fault of each need: the nearest run that must be refused."""
    rows = played_rows()
    if "rows" in kwargs:
        key, value = kwargs["rows"]
        for r in rows.values():
            r[key] = value
    if kwargs.get("slow"):
        for p, r in rows.items():
            r["yaw"] = 1000 + 80 * (p - 100)                # 960 over 12 passes: under the need
    movie = (2, 1, bytes([8, 16, 24, 9, 16, 24]))
    problems, lines = needs_of({need: want}, rows, kwargs.get("presses", TRIANGLE), kwargs.get("picture", movie), kwargs.get("exact", 5))
    assert lines == [] and len(problems) == 1 and "did not reach the situation" in problems[0] and f"the need {need}:" in problems[0], planted


L1 = [dict(spec="pass:105", button="L1", hold=20)]


def test_the_turn_button_needs_tell_the_two_control_schemes_apart():
    """l1_turns (scheme 1.0) and l1_no_turn (scheme 2.0): the same press, opposite needs. Planted per need: the other scheme's run,
    and the run that never pressed L1 (a heading that stands, or moves, for another reason proves nothing about the button)."""
    turning, standing = played_rows(), played_rows()
    for p, r in standing.items():
        r["yaw"] = 1000
    for p, r in turning.items():
        r["yaw"] = 1000 + 16 * max(0, min(p, 125) - 105)
    ok = lambda got: got[0] == [] and len(got[1]) == 1                                    # noqa: E731
    refused = lambda got, need: got[1] == [] and len(got[0]) == 1 and f"the need {need}:" in got[0][0]    # noqa: E731
    got = needs_of(dict(l1_turns=True), turning, L1)
    assert ok(got) and "L1 pressed, the heading goes from 1000 to 1320 (21 values)" in got[1][0]
    got = needs_of(dict(l1_no_turn=True), standing, L1)
    assert ok(got) and "L1 pressed, the heading is 1000 in all 61 passes" in got[1][0]
    assert refused(needs_of(dict(l1_turns=True), standing, L1), "l1_turns")               # scheme 2.0's run
    assert refused(needs_of(dict(l1_no_turn=True), turning, L1), "l1_no_turn")            # scheme 1.0's run
    assert refused(needs_of(dict(l1_turns=True), turning, []), "l1_turns")                # no L1 press at all
    assert refused(needs_of(dict(l1_no_turn=True), standing, []), "l1_no_turn")
    assert refused(needs_of(dict(l1_no_turn=True), standing, [dict(spec="pass:161", button="L1", hold=6)]), "l1_no_turn")   # a press after the window
    one = dict(standing)
    one[130] = dict(one[130], yaw=1001)                                                     # one pass, one unit
    assert refused(needs_of(dict(l1_no_turn=True), one, L1), "l1_no_turn")


def test_a_card_may_park_the_support_car(tmp_path, monkeypatch):
    """A card's `car` (the save screen's replay needs the support car beside the player) reaches pc_game as --save-car; a value
    that is no "STAGE,AREA" (a stage of 0..30, an area of 0..99: the rule of the integration branch, which added the same field) is refused, and so is a release card with it (no state overrides there)."""
    import frame_card
    import redux_frame as rf
    monkeypatch.setattr(rf, "ROOT", tmp_path)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/a.press").write_text("pass:10 CROSS\n")

    def cards(extra):
        (tmp_path / "m.yaml").write_text('moments:\n  - {name: here, spec: "pass:5", card: c, what: x}\ncards:\n'
                                         f'  c: {{what: x, press: [], {extra}}}\n')
        return rf.load_cards(tmp_path / "m.yaml", rf.load_moments(tmp_path / "m.yaml"))

    own = 'press_file: config/a.press, save_at: "pass:8", entry: 1, pos: "-3306,-1,1664,1024"'
    spec = cards(own + ', car: "3,1"')["c"]
    args = frame_card.generator_args(spec)
    assert spec["car"] == "3,1" and args[args.index("--save-car") + 1] == "3,1"
    plain = cards(own)["c"]
    assert plain["car"] is None and "--save-car" not in frame_card.generator_args(plain)
    for bad in ('"3"', '"3,128"', '"31,1"', '"3,1,0"', '"-3,1"', "3", '"a,b"'):
        with pytest.raises(rf.SetupError, match="car .* is not"):
            cards(own + f", car: {bad}")
    with pytest.raises(rf.SetupError, match="release_card must name one milestone with no state overrides"):
        cards('release_card: some-card, car: "3,1"')


def test_an_expected_line_missing_in_one_run_fails():
    """--expect-line: the planted fault is the run in which the scene was not skipped (or the list never drawn again)."""
    skipped = "pc_game: frame 1\npc_game: skip: stage 00 scene 01 run fast: 400 passes, 13.3 s of the game in 0.40 s\nsteady: x\n"
    pattern = r"^pc_game: skip: stage [0-9A-F]{2} scene [0-9A-F]{2} (run fast|skipped by its own skip): [1-9]"
    problems, lines = sc.judge_expected(dict(plain=skipped, measure=skipped, on=skipped), [pattern])
    assert problems == [] and len(lines) == 1 and lines[0].endswith("pc_game: skip: stage 00 scene 01 run fast: 400 passes, 13.3 s of the game in 0.40 s")
    problems, lines = sc.judge_expected(dict(plain=skipped, measure="pc_game: frame 1\n", on=skipped), [pattern])
    assert lines == [] and len(problems) == 1 and "in the run(s) measure" in problems[0]
    watched = skipped.replace("run fast: 400", "run fast: 0")
    assert sc.judge_expected(dict(plain=skipped, measure=skipped, on=watched), [pattern])[0]      # a skip of no pass
    check = r"^gpu_select: frame list: drawn again every 1: checked=[1-9]\d* differing=0 "
    line = "gpu_select: frame list: drawn again every 1: checked=40 differing=%d not replayable=0 unsure=0\n"
    assert sc.judge_expected(dict(on=line % 0), [check]) == ([], [repr(check) + " in on: " + (line % 0).strip()])
    assert sc.judge_expected(dict(on=line % 1), [check])[0] and sc.judge_expected(dict(on=line.replace("=40", "=0") % 0), [check])[0]
    assert sc.judge_expected({}, [check])[0]                                                        # no run: nothing was looked at


def base_run(**changes):
    r = dict(ok=True, msg="pc_game: frames 60 reached", chain=[(n, "frame", n * 10, 0, 0, (n, n + 1)) for n in range(6)],
             sound=(400000, "aa"), states={p: dict(stage=0, gmode=3, yaw=p) for p in range(10, 60)},
             pictures={"here": (2, 1, bytes(6)), "there": (2, 1, bytes(range(6)))})
    r.update(changes)
    return r


def test_the_option_off_is_the_base_program_only_when_every_output_is_there_and_equal():
    """judge_base (the played part with --base-program). Planted, one at a time, in the tip's run and in the base's: a checkpoint,
    the sound, one state line, one pixel; each output missing; a run that did not end; and a pair that is equal but is not the
    `off` run the option is judged against."""
    off_chain = base_run()["chain"]
    problems, lines = sc.judge_base(base_run(), base_run(), off_chain)
    assert problems == [] and lines == ["6 checkpoints equal", "sound equal (400000 bytes)", "state lines equal (50)", "native pictures equal (2)"]
    other_chain = [c if c[0] != 4 else c[:5] + ((9, 9),) for c in off_chain]
    one_state = {**base_run()["states"], 33: dict(stage=0, gmode=3, yaw=34)}
    one_pixel = {"here": (2, 1, bytes(6)), "there": (2, 1, bytes([0, 1, 2, 3, 4, 6]))}
    for key, changed, says in (("chain", other_chain, "checkpoint 4 differs"), ("sound", (400000, "ab"), "the sound of the tip"),
                               ("states", one_state, "the state lines of the tip"), ("pictures", one_pixel, "the native pictures of the tip")):
        for side in (0, 1):
            pair = [base_run(), base_run()]
            pair[side][key] = changed
            problems, _ = sc.judge_base(*pair, off_chain)
            assert len(problems) == 1 and says in problems[0], (key, side, problems)
    for key, gone in (("chain", None), ("chain", []), ("sound", None), ("states", {}), ("pictures", {}), ("pictures", {"here": None, "there": (2, 1, bytes(6))})):
        for side in (0, 1):
            pair = [base_run(), base_run()]
            pair[side][key] = gone
            if key == "pictures" and gone:
                pair[1 - side][key] = dict(gone)           # the same picture missing on both sides is not "equal"
            problems, _ = sc.judge_base(*pair, off_chain)
            assert any("missing in the base's or the tip's run (nothing compared)" in p for p in problems), (key, side, problems)
    problems, lines = sc.judge_base(base_run(ok=False, msg="pc_game: exited with status 2"), base_run(), off_chain)
    assert lines == [] and problems == ["base: the run did not end at its frame bound (pc_game: exited with status 2)"]
    assert sc.judge_base(base_run(), base_run(ok=False), off_chain)[0]
    both = dict(chain=other_chain)                             # base and tip agree with each other, not with the tool's off run
    assert sc.judge_base(base_run(**both), base_run(**both), off_chain)[0] == [
        "base: the tip's run with the base's arguments does not have the chain of the tool's own `off` run"]
    assert sc.judge_base(base_run(), base_run(), None)[0]


def test_a_window_without_all_its_state_lines_judges_nothing():
    rows = played_rows()
    del rows[120]
    problems, lines = needs_of(dict(lock=1), rows)
    assert lines == [] and problems == ["here: 60 state lines for the 61 passes 100..160"]


def test_a_press_outside_the_window_is_not_the_windows():
    assert sc.pressed(TRIANGLE, "TRIANGLE", 100, 160) and not sc.pressed(TRIANGLE, "TRIANGLE", 144, 160) and sc.pressed(TRIANGLE, "TRIANGLE", 143, 160)
    assert not sc.pressed(SQUARE, "SQUARE", 94, 160) and sc.pressed(SQUARE, "SQUARE", 93, 160) and not sc.pressed(TRIANGLE, "SQUARE", 0, 999)
    assert sc.pressed([dict(spec="cd:9+400", button="SQUARE", hold=6)], "SQUARE", 100, 160)     # a moment with no pass: counted as held


def test_the_situations_file_gives_every_moment_a_window_and_a_need(tmp_path):
    import redux_frame as rf
    path = ROOT / "config/pc_steady_situations.yaml"
    moments = rf.load_moments(path)
    sits = sc.load_situations(path, moments)
    assert set(sits) == {m["name"] for m in moments} and all(s["needs"] and s["last"] >= s["first"] for s in sits.values())
    rf.load_cards(path, moments)
    text = path.read_text()
    for bad, why in ((text.replace("needs:", "wants:", 1), "passes (1..6000)"), (text.replace("\ncards:\n", "\n  nobody: {passes: 3, needs: {lock: 1}}\ncards:\n"), "without a moment")):
        other = tmp_path / "s.yaml"
        other.write_text(bad)
        with pytest.raises(rf.SetupError, match=why.replace("(", r"\(").replace(")", r"\)")):
            sc.load_situations(other, rf.load_moments(other))
