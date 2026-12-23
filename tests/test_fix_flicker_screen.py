"""Fix flicker switched in the game's own Options screen, and the two scenes the user named played after it: the door scene (from the title) and the
scene after the first boss (from START). docs/pc-options-pages.md; the option itself: docs/design-2.0/flicker.md, F4.

The program runs as a player starts it, without a window, with tools/pc/wrap_probe.c in it: a second GPU that never tears draws the same picture,
so a pass "differs" exactly when the game's own picture is torn. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

from test_pc_overlay import BUILD, DISC, ROOT, build_game

sys.path.insert(0, str(ROOT / "tools/pc"))
import wrap_compare  # noqa: E402

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")
KEY = "graphics.fix_flicker"
ROW = ["UP"] * 3        # from the first row of the Graphics page: its rows go round


def build(folder):
    return build_game(folder, f'#include "{ROOT}/tools/pc/wrap_probe.c"\n#include "{ROOT}/tests/pc_fix_flicker_screen.c"\n',
                      ["pc_hook_frame", "pc_hook_pads_update"])


def settings(folder):
    return folder / "config/mml-pc/config-2.0.ini"


def play(game, folder, presses, frames, before="off", shadow="on", **more):
    """One run of a player whose settings file says `before` (None: no word of the option; "kept": the file the last run here left): the report's file."""
    config = settings(folder)
    config.parent.mkdir(parents=True, exist_ok=True)
    if before != "kept":
        config.write_text(f"[options]\n{KEY}={before}\n" if before else "[options]\n")
    script, report = folder / "presses", folder / f"report-{before}"
    script.write_text("\n".join(presses) + "\n")
    env = {**os.environ, "HOME": str(folder), "XDG_CONFIG_HOME": str(folder / "config"), "XDG_DATA_HOME": str(folder / "data"),
           "WRAP_OUT": str(report), "WRAP_HASH": "1", "WRAP_SHADOW": shadow, **more}
    p = subprocess.run([str(game), "--play", "--headless", "--no-launcher", "--chd", str(DISC), "--no-card1", "--no-audio", "--press-file",
                        str(script), "--frames", str(frames)], cwd=ROOT, env=env, capture_output=True, text=True, timeout=3000)
    assert p.returncode == 0, (p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return report


BOSS = [(int(m[1]), m[2]) for m in re.finditer(r"^pass:(\d+) (.*)$", (ROOT / wrap_compare.LONG["kattelox"][0]).read_text(), re.M)]
# START, its Options (twice up), the Graphics page, the row, and out again: passes after the first press. Cross turns a row on and off, right only on
VISIT = [(0, "START"), (122, "UP,4"), (152, "UP,4"), (182, "CROSS"), (250, "R2,4"), (270, "R2,4"),
         *[(290 + 20 * i, f"{b},4") for i, b in enumerate([*ROW, "CROSS"])], (420, "TRIANGLE"), (580, "START")]


# The title's Options screen, the same row, and New Game: passes after the title's load
TITLE = [(400, "START"), (480, "DOWN,4"), (540, "DOWN,4"), (600, "CROSS"), (640, "R2,4"), (660, "R2,4"),
         *[(680 + 20 * i, f"{b},4") for i, b in enumerate([*ROW, "CROSS"])], (800, "TRIANGLE"), (860, "UP,4"), (900, "UP,4"), (1000, "START")]
VISIT_AT, SHIFT = 13500, 403     # the visit, in the fight with the first boss, and the passes the game stands still for it (the survey below prints both)
FREE_AT = 1300      # START in the first room of a new game
BOSS_END, DOOR_END = 14760 + SHIFT, 6500
# load, first and last pass after it: docs/design-2.0/flicker.md, "The spots", found by the flicker capture. Its cd:56 is cd:60 here: the visit loads four times
SCENES = {"door": [(12, 952, 998), (12, 1452, 1538)], "boss": [(60, 35, 77), (60, 269, 491), (60, 541, 643), (60, 786, 958)]}
WORKERS = min(6, len(os.sched_getaffinity(0)))


def title_presses(*more):
    return [f"cd:9+{p} {b}" for p, b in sorted([*TITLE, *more])]


def boss_presses(at, shift):
    """The replay to the scene after the first boss with the visit at pass `at`: its later presses come `shift` passes later."""
    return [f"pass:{p} {b}" for p, b in [*[x for x in BOSS if x[0] < at], *[(at + p, b) for p, b in VISIT], *[(p + shift, b) for p, b in BOSS if p >= at]]]


def lines(report, kind):
    return [{k: v for k, v in re.findall(r"(\w+)=(\S+)", line)} for line in report.read_text().splitlines() if line.startswith(kind + " ")]


def passes(report, kind):
    return {int(a["pass"]): a for a in lines(report, kind)}


def moments(report):
    """The name of each pass since the first load: `N+K`, as in docs/design-2.0/flicker.md."""
    loads = {int(a["pass"]): int(a["cd"]) for a in lines(report, "LOAD")}
    names, cd, start = {}, None, 0
    for p in sorted(passes(report, "HASH")):
        if p in loads:
            cd, start = loads[p], p
        if cd is not None:
            names[p] = cd, p - start + 1
    return names


def switches(report):
    """What the option was, and each change of it: (table, the GPU wraps, the wall below the screen was painted)."""
    seen = [(a["option"], a["wrap"], a["wall"]) for a in lines(report, "AT")]
    return [x for i, x in enumerate(seen) if i == 0 or x != seen[i - 1]]


def switched(report):
    """The pass in which the row was switched."""
    rows = lines(report, "AT")
    found = [int(b["pass"]) for a, b in zip(rows, rows[1:]) if a["option"] != b["option"]]
    assert len(found) == 1, found
    return found[0]


@pytest.fixture(scope="module")
def runs(tmp_path_factory):
    """Every run, side by side. `on` and `off`: the same presses, and only the settings file differs, so the one press on the row switches it on or off."""
    folder = tmp_path_factory.mktemp("flicker")
    program = build(folder)
    boss, title = boss_presses(VISIT_AT, SHIFT), title_presses()
    free = [f"pass:{p} {b}" for p, b in [*[x for x in BOSS if x[0] < 720], *[(FREE_AT + p, b) for p, b in sorted([*VISIT, (370, "CROSS,4"), (390, "CROSS,4")])]]]
    wanted = {("boss", "on"): (boss, BOSS_END, "off"), ("boss", "off"): (boss, BOSS_END, "on"),
              ("door", "on"): (title, DOOR_END, "off"), ("door", "off"): (title, DOOR_END, "on"),
              ("title", "fresh"): (title_presses((760, "CROSS,4"), (780, "CROSS,4")), 4300, None), ("start", "fresh"): (free, FREE_AT + 680, None)}

    def one(name):
        presses, frames, before = wanted[name]
        fresh = name[1] == "fresh"
        home = folder / "-".join(name)
        first = play(program, home, presses, frames, before, "none" if fresh else "on", **({"FLICK_WALL": "1"} if fresh else {}))
        saved = settings(home).read_text()
        return first, saved, play(program, home, [], 5, "kept", "none")

    with ThreadPoolExecutor(WORKERS) as pool:
        return dict(zip(wanted, pool.map(one, wanted)))


@pytest.mark.parametrize("where", ["title", "start"])
def test_the_row_acts_in_the_pass_of_the_press(runs, where):
    """Off until the player chooses, with the original renderer; then on, off, on: each time the next picture's shapes are drawn the new way."""
    report, _, _ = runs[where, "fresh"]
    assert switches(report) == [("0", "1", "1"), ("1", "0", "0"), ("0", "1", "1"), ("1", "0", "0")]
    at = [a for a in lines(report, "AT") if a["option"] == "1"][0]
    assert at["options"] == "1" and at["page"] == "2" and at["main"] == ("3" if where == "title" else "4"), at


@pytest.mark.parametrize("run,value", [(("title", "fresh"), "on"), (("start", "fresh"), "on"), (("door", "on"), "on"), (("door", "off"), "off"),
                                       (("boss", "on"), "on"), (("boss", "off"), "off")])
def test_the_choice_is_saved_and_read_back(runs, run, value):
    _, saved, again = runs[run]
    assert re.findall(rf"^{re.escape(KEY)}\s*=\s*(\S+)", saved, re.M) == [value], saved
    assert switches(again) == [("1", "0", "0") if value == "on" else ("0", "1", "0")]


@pytest.mark.parametrize("where", ["door", "boss"])
def test_the_named_scenes_after_the_switch(runs, where):
    """Switched on, no pass of the scene is torn; switched off, the passes the document names are. Everything else is the same on every pass: the game's
    memory, and the picture but for the torn shapes (the second GPU of both runs drew the same)."""
    on, off = runs[where, "on"][0], runs[where, "off"][0]
    at = switched(on)
    assert at == switched(off)
    ram = [[a["ram"] for a in lines(report, "HASH")] for report in (on, off)]
    assert len(ram[0]) == len(ram[1]) == (DOOR_END if where == "door" else BOSS_END) + 1
    assert next((i + 1 for i, (a, b) in enumerate(zip(*ram)) if a != b), None) is None
    assert lines(on, "END")[0]["second"] == lines(off, "END")[0]["second"]
    assert [p for p in passes(on, "DIFF") if p >= at] == []
    assert [p for p in passes(off, "DIFF") if p < at] == []
    named = moments(off)
    torn = {named[p] for p, a in passes(off, "DIFF").items() if int(a["torn"]) > 0}
    for cd, first, last in SCENES[where]:
        assert any(n == cd and first <= k <= last for n, k in torn), (cd, first, last, sorted(torn))
    assert all(a["other"] == "0" for a in passes(off, "DIFF").values())


if __name__ == "__main__":      # FOLDER PASS...: does the replay still beat the first boss with the visit at this pass?
    folder = Path(sys.argv[1]).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    program = build(folder)

    def survey(at):
        alone = play(program, folder / f"visit{at}", boss_presses(at, 90000), at + 700, shadow="none")
        states = [(int(a["pass"]), a["main"], a["free"]) for a in lines(alone, "AT") if int(a["pass"]) >= at]
        shut = next((p for p, main, _ in states if main == "4"), None)
        back = next((p for p, main, free in states if shut and p > shut and main == "3" and free == "1"), None)
        if back is None:
            return f"== {at}: the visit does not end: {states}"
        shift = back - shut
        report = play(program, folder / f"boss{at}", boss_presses(at, shift), 14700 + shift, shadow="none")
        rest = [line for line in report.read_text().splitlines() if re.match("AT|LOAD|SUM|END", line) and int((re.search(r"pass=(\d+)", line) or [0, at])[1]) >= at]
        return "\n".join([f"== {at}: shut {shut}, back {back}", *rest])

    with ThreadPoolExecutor(8) as pool:
        print("\n".join(pool.map(survey, map(int, sys.argv[2:]))))
