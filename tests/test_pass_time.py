"""tools/pc/pass_time.py: what it calls too slow and which logs it refuses. The rows of tests/data/pass_time_4x.csv are cut from a real run's
log; the runs themselves need a card (`make pc-vk-passtime`, whose --selftest plants real slowdowns in the program)."""
import csv
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gpu_run  # noqa: E402
import pass_time as pt  # noqa: E402

REAL = ROOT / "tests/data/pass_time_4x.csv"
WINDOW = (1280, 960)


@pytest.fixture
def rows():
    return pt.read_rows(REAL)


def passes_of(rows):
    return rows[-1]["pass"]


def judge(rows, scale=4, window=WINDOW, passes=None):
    # the excerpt starts in the middle of its run: as many pictures as asked for are never there
    return [p for p in pt.judge(rows, scale, passes or passes_of(rows), window) if "pictures for" not in p]


def test_the_real_rows_pass(rows):
    assert len(rows) > 200 and judge(rows) == []


@pytest.mark.parametrize("column", ["thread_cpu_ns", "draw_card_ns", "show_card_ns"])
def test_more_work_in_each_part_is_found(rows, column):
    for r in rows:
        r[column] += 12_000_000
        r["interval_ns"] += 12_000_000
    assert any(p.startswith("work p95") for p in judge(rows))
    assert judge(rows, scale=8) == []       # above 4x the card's work is not judged


def test_only_the_copy_the_test_asks_for_is_left_out(rows):
    def more(*columns):
        changed = [dict(r) for r in rows]
        for r in changed:
            r.update({c: r[c] + 12_000_000 for c in (*columns, "interval_ns")})
        return [p.split(" is ")[0] for p in judge(changed)]
    assert "work p95" not in more("read_card_ns", "show_card_ns")           # the shown picture copied for --dump-shown
    assert "work p95" in more("read_card_ns", "draw_card_ns")               # the renderer's own copy back
    assert "work p95" in more("show_card_ns")                               # the presenter's own work
    assert any("do not add up" in p for p in more("read_card_ns"))          # a copy that is a part of nothing
    for r in rows:                      # 4x full screen on the RTX 2080 (MJS 261225-200150-922657): 4.3 ms for that copy, waited for
        r.update({c: r[c] + 4_300_000 for c in ("read_card_ns", "show_card_ns", "interval_ns")})
    assert judge(rows) == []
    for r in rows:
        r["interval_ns"] += 4_000_000   # as long a wait for something else
    assert [p.split(" is ")[0] for p in judge(rows)] == ["idle p50"]


def test_one_slow_picture_is_found_and_named_by_the_maximum(rows):
    rows[50]["draw_card_ns"] += 16_000_000
    assert [p.split(" is ")[0] for p in judge(rows)] == ["work max"]


@pytest.mark.parametrize("scale", [4, 8])
def test_sleep_is_found_at_every_scale(rows, scale):
    for r in rows:
        r["interval_ns"] += 8_000_000
    assert [p.split(" is ")[0] for p in judge(rows, scale)] == ["idle p50"]


def test_the_wait_for_the_next_picture_and_a_busy_machine_are_not_work(rows):
    for n, r in enumerate(rows):
        r["interval_ns"] += 5_000_000
        r["wait_ns"] += 5_000_000
        r["interval_ns"] += 30_000_000 * (n % 4 == 0)     # another program held the processor
    assert judge(rows) == []


@pytest.fixture
def desktop_rows(rows):
    for r in rows:      # what sway took on the RTX 2080 (MJS 261225-174721-e9cab3)
        r["handover_ns"] = 1_080_000
        r["wait_ns"] -= 1_080_000
    return rows


def on_desktop(rows, scale=4):
    return [p for p in pt.judge(rows, scale, passes_of(rows), WINDOW, desktop=True) if "pictures for" not in p]


def test_a_desktop_at_full_speed_passes_and_a_slow_one_does_not(desktop_rows):
    assert on_desktop(desktop_rows) == []
    for r in desktop_rows:                  # the hand-over of a slow window system: no work of ours, but no full speed
        r["handover_ns"] += 1_000_000
        r["interval_ns"] += 1_000_000
    assert [p.split(" is ")[0] for p in on_desktop(desktop_rows)] == [pt.PACE]
    assert on_desktop(desktop_rows, scale=8) == []


def test_a_desktop_may_make_the_window_full_screen_a_little_late_and_nothing_else(desktop_rows):
    full = (3840, 2160)

    def sizes(first, other=WINDOW, late=None, before=WINDOW):
        for n, r in enumerate(desktop_rows):
            r["window_w"], r["window_h"] = other if n < first or n == late else full
        return [p for p in pt.judge(desktop_rows, 4, passes_of(desktop_rows), full, True, before) if "not every picture" in p]
    assert sizes(0) == [] and sizes(1) == [] and sizes(pt.FULLSCREEN_WITHIN) == []
    assert sizes(pt.FULLSCREEN_WITHIN + 1) and sizes(len(desktop_rows))     # too late, or never
    assert sizes(3, other=(640, 480))                                       # not the size asked for
    assert sizes(3, late=80)                                                # out of full screen again
    assert sizes(3, before=None)                                            # a run that asked for no change of size


def test_a_desktop_run_without_the_hand_over_is_no_desktop_run(rows):
    assert any("not handed to the desktop" in p for p in on_desktop(rows))


def test_the_desktop_of_the_wrapper_and_of_the_tool_go_together(monkeypatch, capsys):
    monkeypatch.setenv(gpu_run.CARD, "card")
    monkeypatch.delenv(gpu_run.DESKTOP, raising=False)
    assert pt.main(["--desktop"]) == 2 and "goes with" in capsys.readouterr().err
    monkeypatch.setenv(gpu_run.DESKTOP, "wayland-1")
    assert pt.main([]) == 2


@pytest.mark.parametrize("change, said", [
    (lambda r: r.update(lost=1), "lost steps"),
    (lambda r: r.update(show_card_ns=0), "lost steps"),
    (lambda r: r.update(window_w=640), "not every picture")])
def test_one_row_that_cannot_be_judged_fails_the_run(rows, change, said):
    change(next(r for r in rows[20:] if r["submits"]))
    assert any(said in p for p in judge(rows))


def test_a_window_that_gets_the_pictures_is_found_and_a_stall_of_the_driver_is_none(rows):
    assert sum(r["handover_ns"] > 1_000_000 for r in rows) == 4      # the real log has them, and passes
    for r in rows:
        r["handover_ns"] = max(r["handover_ns"], 40_000)            # a processor that had slept
    assert judge(rows) == []
    for r in rows[::5]:             # one picture in five handed over, in the shortest time a window system took (sway, 1x)
        r["handover_ns"] = 900_000
    assert any("handed to a window" in p for p in judge(rows))


def test_a_log_without_the_renderer_or_cut_short_is_no_pass(rows):
    assert any("ends at pass" in p for p in judge(rows, passes=passes_of(rows) + 50))
    assert any("pictures for" in p for p in pt.judge(rows, 4, passes_of(rows), WINDOW))
    assert pt.judge([], 4, 600, WINDOW)
    for r in rows:
        r.update(draw_card_ns=0, copies=0)
    assert any("were drawn by" in p for p in judge(rows))


@pytest.mark.parametrize("damage, said", [
    (lambda t: t[:1], "no rows"), (lambda t: [t[0].replace(",handover_ns", ""), *t[1:]], "not the columns"),
    (lambda t: t[:40] + t[41:], "missing or out of order"), (lambda t: [*t[:40], t[41], t[40], *t[42:]], "missing or out of order"),
    (lambda t: [*t[:-1], t[-1][:len(t[-1]) // 2]], "line"), (lambda t: [*t[:-1], t[-1] + ",7"], "too many"), (lambda t: [], "not the columns")])
def test_a_damaged_log_is_refused(tmp_path, damage, said):
    path = tmp_path / "x.csv"
    path.write_text("".join(line + "\n" for line in damage(REAL.read_text().splitlines())))
    with pytest.raises(pt.Problem, match=said):
        pt.read_rows(path)


def test_quantiles_against_a_count():
    values = [float(v) for v in range(1, 101)]
    assert [pt.quantile(values, p) for p in (5, 50, 95, 100)] == [5, 50, 95, 100] and pt.quantile([3.0], 50) == 3


def test_no_run_outside_a_card_job(monkeypatch, capsys):
    monkeypatch.delenv(gpu_run.CARD, raising=False)
    assert pt.main([]) == 2 and "gpu_run.py" in capsys.readouterr().err


@pytest.mark.parametrize("result, said", [
    ((False, "pc-game: FAIL (no exit within 200 s: hang)"), "no whole run"), ((True, "pc-game: PASS frames 12 reached"), "no whole run")])
def test_a_run_that_did_not_end_as_asked_fails(monkeypatch, capsys, tmp_path, result, said):
    monkeypatch.setenv(gpu_run.CARD, "card")
    monkeypatch.delenv(gpu_run.DESKTOP, raising=False)
    monkeypatch.setenv("MML_VK_HANDOVER", "")
    monkeypatch.setattr(pt.game_run, "disc_args", lambda cue, extra: [])

    def run(program, timeout, log, args):
        Path(log).write_text("")
        return result
    monkeypatch.setattr(pt.game_run, "run", run)
    assert pt.main([]) == 1 and said in capsys.readouterr().out


@pytest.mark.parametrize("desktop, line, said", [
    (False, "", "did not leave the hand-over out"), (True, "pc_game: MML_VK_HANDOVER=0: no picture reaches the window (for measuring)\n", "left out on a desktop"),
    (False, "pc_game: MML_VK_HANDOVER=0: no picture reaches the window (for measuring)\n", None), (True, "", None)])
def test_the_program_says_whether_it_handed_its_pictures_over(monkeypatch, tmp_path, desktop, line, said):
    class A:
        fullscreen = fsr = False
        cue = "x"
        press_file = "config/pc_play_area2.press"
    A.desktop = desktop
    monkeypatch.setattr(pt, "ROOT", tmp_path)
    monkeypatch.setenv("MML_VK_HANDOVER", "")
    monkeypatch.setattr(pt.game_run, "disc_args", lambda cue, extra: [])

    def run(program, timeout, log, args):
        Path(log).write_text(line + "gpu_select: renderer=vulkan (card) frames=399 commands=154302 fallbacks=0\n")
        Path(args[args.index("--perf-log") + 1]).write_text(REAL.read_text())
        return True, "frames 600 reached"
    monkeypatch.setattr(pt.game_run, "run", run)
    problems, _ = pt.run(A, 4, 600)
    found = [p for p in problems if "hand-over" in p]
    assert (found == []) if said is None else (len(found) == 1 and said in found[0])


def test_the_selftest_needs_each_plant_to_be_caught_by_its_own_limit(monkeypatch):
    class A:
        plant_passes, desktop = 600, False
    monkeypatch.setattr(pt, "run", lambda a, scale, passes, plant: ([f"{pt.PLANTS[plant]} is 99.0 ms, more than 1.0"], []))
    assert pt.selftest(A) == []
    monkeypatch.setattr(pt, "run", lambda a, scale, passes, plant: ([], []))
    assert len(pt.selftest(A)) == len(pt.PLANTS)
    monkeypatch.setattr(pt, "run", lambda a, scale, passes, plant: (["no whole run: x"], []))
    assert len(pt.selftest(A)) == len(pt.PLANTS)


def test_the_excerpt_has_the_programs_columns():
    with REAL.open() as f:
        assert next(csv.reader(f)) == list(pt.COLUMNS)
