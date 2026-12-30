"""The options pages in the running game (src/pc/features/options/options_screen.c; docs/pc-options-pages.md): the same presses with the
pages and with --no-options-pages must leave the game in the same state. Needs `make pc` and the disc. OPTIONS_SHOTS=DIR keeps pictures of the
pages, and of the game's own one, as the window shows them (game pictures: never commit them)."""
from concurrent.futures import ThreadPoolExecutor
import copy
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import sys
import threading

import pytest

from shared_build import once
from test_options_menu import HIDDEN, KEYS, NO_RENDERER
from test_pc_overlay import BUILD, DISC, DUMMY, ROOT, SDL, build, build_game, sdl_libs

sys.path.insert(0, str(ROOT / "tools/pc"))
import original  # noqa: E402

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")

# the title's menu, then its Options screen (config/pc_r5_bgm.press)
TITLE = ["cd:9+400 START", "cd:9+480 DOWN,4", "cd:9+540 DOWN,4", "cd:9+600 CROSS"]
# every one of the game's five settings to its other value; the last two passes leave the screen
FIVE = [f"cd:9+{700 + 40 * i} {button},4" for i, button in enumerate("RIGHT DOWN RIGHT DOWN RIGHT DOWN RIGHT DOWN RIGHT".split())]
LEAVE = ["cd:9+1100 START"]
WORKERS = min(8, len(os.sched_getaffinity(0)))
# a module's runs are made again in each pytest worker that has a test of them: the tests of the same runs go to one worker, which plays them once
TITLE_RUNS, START_RUNS, TWIN_RUNS = (pytest.mark.xdist_group(f"options_screen_{runs}") for runs in ("title", "start", "twin"))
GAME_PAGE = ["cd:9+640 L2,4"]
TO_FAST_LOADING = ["cd:9+660 DOWN,4", "cd:9+680 RIGHT,4"]


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return once(tmp_path_factory, "options-screen", build_probe) / "game"


# The repair of m7-optsave20a taken out again, one part at a time (PLANTED): a copy of options_screen.c with the line changed is linked in place
# of the real one, and the test of that part must fail by its own check.
SCREEN = "src/pc/features/options/options_screen.c"
FAULTS = {      # name: (the line as it is, the line with the fault)
    # the program before the repair: the rows are forgotten whatever the save said
    "a failed save forgets the rows": ("    if (s.dirty && s.save != NULL && s.save(s.changed) != 0) return;\n",
                                       "    if (s.dirty && s.save != NULL) (void)s.save(s.changed);\n"),
    # the rows wait, but nobody asks for them when the program ends with the screen shut
    "the program's end saves nothing": ("        keep_changes();\n    }\n}\n", "    }\n}\n"),
}


def build_probe(out, fault=None):
    """The game with the probe linked in. `fault`: a name of FAULTS; the changed copy of options_screen.c is an object of the link's own, named
    before the archives, so the archive's copy is never taken."""
    out.mkdir(parents=True, exist_ok=True)
    p = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], cwd=ROOT, capture_output=True,
                       text=True, timeout=60)
    assert p.returncode == 0, p.stderr
    lines = p.stdout.splitlines()
    front = "build/pc/obj/src/pc/game/frontend.o"
    cc = shlex.split(next(line for line in lines if f"-o {front}" in line))
    cc[cc.index("src/pc/game/frontend.c")] = "tests/pc_options_screen.c"
    cc[cc.index("-o") + 1] = str(out / "probe.o")
    cc[cc.index("-MF") + 1] = str(out / "probe.d")
    build(cc)
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    link = shlex.split(lines[-1].replace(pkg, sdl_libs()))
    link[link.index("-o") + 1] = str(out / "game")
    link.insert(link.index(front), str(out / "probe.o"))
    if fault is not None:
        old, new = FAULTS[fault]
        text = (ROOT / SCREEN).read_text()
        assert text.count(old) == 1, f"{SCREEN} has the line {old!r} {text.count(old)} times: the fault cannot be planted"
        (out / "options_screen.c").write_text(text.replace(old, new))
        cc = shlex.split(next(line for line in lines if SCREEN in shlex.split(line)))
        cc[cc.index(SCREEN)] = str(out / "options_screen.c")
        cc[cc.index("-o") + 1] = str(out / "fault.o")
        cc[cc.index("-MF") + 1] = str(out / "fault.d")
        build([*cc, f"-I{Path(SCREEN).parent}"])
        link.insert(link.index(front), str(out / "fault.o"))
    build([*link, "-Wl,--wrap=pc_hook_pads_update", "-Wl,--wrap=pc_hook_frame"])


class Run:
    def __init__(self, text):
        self.text = text
        self.screens, self.pictures, self.under, self.styles = ([dict(part.split("=") for part in line.split()[1:]) for line in text.splitlines()
                                        if line.startswith(kind)] for kind in ("screen ", "picture ", "under ", "style "))
        self.end = {line.split()[0]: line.split()[1] for line in text.splitlines() if line.split(" ")[0] in ("game", "player", "ram")}
        # the settings file in the pass of each close of the screen: (when it was last written, its changed [options] lines)
        said = [line for line in text.splitlines() if line.startswith("kept ")]
        closes = [re.fullmatch(r"kept pass=\d+ written=(\d+) file=(.*)", line) for line in said]
        assert all(closes), f"a close at which the settings file could not be read: {[line[:80] for line, m in zip(said, closes) if not m]}"
        self.kept = [(int(m[1]), changed_options(m[2].replace("|", "\n"))) for m in closes]
        self.kept_at = [int(line.split()[1].split("=")[1]) for line in said]     # the pass of each close


def moment(press):
    kind, at = press.split()[0].split(":")
    return kind, [int(n) for n in at.split("+")]


def changed_options(text):
    """The [options] lines of a settings file's text that are not those every run starts with."""
    assert "[options]" in text, f"a settings file without [options]: {text[:200]!r}"
    return [line for line in text.split("[options]")[1].splitlines() if line and not line.startswith("#") and line not in original.CONFIG.splitlines()]


def play(game, home, presses, *options, frames=4800, card="--no-card1", more={}, player=True, ready=None, heard=None, trace=False):
    """One headless player run with a home folder of its own, whose settings are 1.0's, and `more` in its environment; returns what the probe printed.
    player=False: the same run without --play (a developer's start: every row of the table is on its page).
    ready(settings): called when the settings file is there, before the program starts. The run's `err` is what the program wrote to stderr.
    heard(line, settings): called with each line of stderr at the moment the program writes it, the program still running.
    trace=True: the probe writes the game's memory on every pass to a file of this run's own (the run's `trace`; its `passes` is `frames`)."""
    settings = home / "config/mml-pc/config-2.0.ini"
    settings.parent.mkdir(parents=True)
    if trace:
        more = {**more, "OPTIONS_TRACE": str(home / "trace")}    # the home folder is new (mkdir above), so no trace of another run lies there
    settings.write_text(original.CONFIG)
    script = home / "presses"
    script.write_text("\n".join(sorted(presses, key=moment)) + "\n")
    if ready is not None:
        ready(settings)
    env = {**os.environ, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "OPTIONS_SETTINGS": str(settings),
           **more}
    if "--no-options-pages" in options:
        env["OPTIONS_REFERENCE"] = "1"
    else:
        env.pop("OPTIONS_REFERENCE", None)
    if "OPTIONS_SHOTS" in env:
        env["OPTIONS_SHOTS"] = str(Path(env["OPTIONS_SHOTS"]) / f"{home.parent.name}-{home.name}")
        os.makedirs(env["OPTIONS_SHOTS"], exist_ok=True)
    words = [str(game), *(["--play", "--headless", "--no-launcher"] if player else []), "--chd", str(DISC), *card.split(), "--no-audio", "--press-file",
             str(script), "--frames", str(frames), *options]
    if heard is None:
        p = subprocess.run(words, cwd=ROOT, env=env, capture_output=True, text=True, timeout=600)
        code, out, err = p.returncode, p.stdout, p.stderr
    else:
        with open(home / "stdout", "w+") as kept, subprocess.Popen(words, cwd=ROOT, env=env, stdout=kept, stderr=subprocess.PIPE, text=True) as p:
            late = threading.Timer(600, p.kill)     # a run that hangs ends as a failed one
            late.start()
            try:
                lines = []
                for line in p.stderr:
                    lines.append(line)
                    heard(line, settings)
                code, err = p.wait(), "".join(lines)
            finally:
                late.cancel()
            kept.seek(0)
            out = kept.read()
    assert code == 0, (code, out[-1500:], err[-1500:])
    run = Run(out)
    run.err = err
    run.trace, run.passes = (home / "trace" if trace else None), frames
    return run


def options(home):
    """The [options] lines in the config file of a run's home that are not those it started with."""
    return changed_options((home / "config/mml-pc/config-2.0.ini").read_text())


@pytest.fixture(scope="module")
def title(game, tmp_path_factory):
    """All the title's runs, side by side."""
    base = tmp_path_factory.mktemp("title")
    turns = [f"cd:9+{640 + 10 * i} {b},4" for i, b in enumerate(["R2", "R2", "L2", "R2", "R2", "R2"])]    # once round, back on General
    cases = {
        "five-off": ([*TITLE, *FIVE, *LEAVE], "--no-options-pages"),
        "five-on": ([*TITLE, *FIVE, *LEAVE],),
        "turned": ([*TITLE, *turns, *FIVE, *LEAVE],),
        "leave-off": ([*TITLE, *LEAVE], "--no-options-pages"),
        "fast": ([*TITLE, *GAME_PAGE, *TO_FAST_LOADING, *LEAVE],),
        "quit": ([*TITLE, *GAME_PAGE, *TO_FAST_LOADING],),      # the program ends while the page is up
        "triangle-off": ([*TITLE, "cd:9+1100 TRIANGLE"], "--no-options-pages"),
        "triangle-on": ([*TITLE, "cd:9+640 R2,4", *[f"cd:9+{700 + 20 * i} {b},4" for i, b in enumerate(
            ["SQUARE", "CIRCLE", "SELECT", "L1", "R1"])], "cd:9+1100 TRIANGLE"],),
    }
    with ThreadPoolExecutor(WORKERS) as pool:
        runs = {name: pool.submit(play, game, base / name, *case) for name, case in cases.items()}
        return {name: run.result() for name, run in runs.items()}, base


@TITLE_RUNS
def test_the_games_settings_work_as_ever(title):
    runs, _ = title
    assert runs["five-off"].end["game"] != runs["leave-off"].end["game"]        # the presses do change them
    assert runs["five-on"].end == runs["five-off"].end                          # the whole memory
    assert runs["five-on"].pictures == runs["five-off"].pictures != []          # and the game's own picture of its page


def under_general(run):
    return [(int(u["items"]), int(u["grey"])) for u in run.under if u["page"] == "0"]


@TITLE_RUNS
def test_the_pages_place_covers_no_letter_of_the_games_page(title):
    runs, _ = title
    seen = under_general(runs["five-on"])
    assert seen and all(items == 4 and grey < 100 for items, grey in seen), seen    # 33 beside the heading's word, 181 on it


def check_styles(*runs):
    """Keep the game's tint over a completely cleared background."""
    for run in runs:
        assert [s["page"] for s in run.styles] == [p["page"] for p in run.pictures] != []
    seen = [s for run in runs for s in run.styles if s["page"] != "0"]
    assert seen
    for s in seen:
        assert re.fullmatch(r"(?:[0-9a-f]{12},){3}", s["game"]), s
        assert s["ours"] == "".join(pair[:6] + "1f1f1f," for pair in s["game"].split(",")[:-1]), s


@TITLE_RUNS
def test_the_new_pages_windows_look_like_the_games(title):
    check_styles(title[0]["fast"], title[0]["triangle-on"])


@TITLE_RUNS
def test_turning_the_pages_leaves_them_alone(title):
    runs, _ = title
    assert {s["page"] for s in runs["turned"].screens} == {"0", "1", "2", "3"}
    for name, off in (("turned", "five-off"), ("triangle-on", "triangle-off"), ("fast", "leave-off")):
        assert runs[name].end["game"] == runs[off].end["game"], name
        assert runs[name].end["player"] == runs[off].end["player"], name        # it holds the button masks
    assert {s["page"] for s in runs["triangle-on"].screens} == {"0", "1"}       # L1 and R1 turn no page


def bar_fits(margin):
    """The centred one-pixel bar needs a pixel of clearance at each side."""
    return (margin - 1) / 2 >= 1


def test_the_eleventh_row_of_graphics_is_reached_in_the_game_and_its_bar_lies_in_the_window(game, tmp_path):
    downs = [f"cd:9+{700 + 40 * i} DOWN,4" for i in range(10)]
    # Since first-fix a player has only the rows this program has a feature for (tests/test_options_menu.py: every row is in some build since
    # fsrlive20a, Upscaler quality too; in a program built without the High resolution renderer not its five): the cursor goes round the six
    # that are left (Display, Upscaler, Upscaler quality, Fix flicker, Scaling, Filter), and no other row comes.
    assert HIDDEN == [] and len(NO_RENDERER) == 5 and set(NO_RENDERER) < set(KEYS[2])
    mine = [key for key in KEYS[2] if key not in HIDDEN + NO_RENDERER]
    theirs = [s["row"] for s in play(game, tmp_path / "player", [*TITLE, "cd:9+640 R2,4", "cd:9+660 R2,4", *downs]).screens if s["page"] == "2"]
    assert len(KEYS[2]) == 11 and len(mine) == 6 and len(theirs) == 11 and len(set(theirs)) == 6 and theirs == (theirs[:6] * 2)[:11], theirs
    # The whole table, the eleventh row and the list's bar: a start without --play.
    run = play(game, tmp_path / "eleven", [*TITLE, "cd:9+640 R2,4", "cd:9+660 R2,4", *downs], more={"OPTIONS_SHOTS": str(tmp_path / "shots")}, player=False)
    rows = [s["row"] for s in run.screens if s["page"] == "2"]
    assert len(rows) == len(set(rows)) == 11 and set(theirs) < set(rows), rows  # every row of the page, the eleventh too
    assert [s for s in run.screens if s["page"] == "2"][-1]["shown"] == "1"
    under = [int(u["items"]) for u in run.under if u["page"] == "2"]
    assert len(under) == 11 and all(0 < n < 64 for n in under), under            # drawn on each row; nothing left out of the list (64 items)
    slots = [dict(part.split("=") for part in line.split()[2:]) for line in run.text.splitlines() if line.startswith("slot ")]
    lists = {int(slot["margin"].split(",")[0]) + 1 for slot in slots if slot["cells"] == "22,9"}     # the list window: 22 x 9 cells
    assert len(lists) == 1 and bar_fits(*lists), slots
    assert not bar_fits(2)


@TITLE_RUNS
def test_a_changed_row_is_kept_in_the_config(title):
    runs, base = title
    assert options(base / "leave-off") == options(base / "five-on") == []
    assert any(s["page"] == "3" and s["row"] == "21" for s in runs["fast"].screens)
    assert options(base / "fast") == options(base / "quit") == ["game.fast_loading=on"]
    assert runs["quit"].screens[-1]["page"] == "3"
    assert runs["fast"].screens[-1]["shown"] == "0" and runs["fast"].screens[-1]["page"] == "0"


# --- a settings file that cannot be written (m7-optsave20a) ---
# The file is replaced by a new one of its folder, so a folder that takes no new file (mode 0555) refuses every save, and one that is
# given its mode back takes the next. The program says each refused save on stderr at once; the folder is opened at the line a test names.

REFUSED = "pc_game: the settings could not be saved: cannot save config "
FAST, ANYWHERE = "game.fast_loading=on", "game.save_anywhere=on"
ONCE = [*TITLE, *GAME_PAGE, *TO_FAST_LOADING, *LEAVE]                   # Fast loading on, the screen left
AGAIN = [*ONCE, "cd:9+1160 CROSS", "cd:9+1500 START"]                   # then opened and left again with nothing changed
# then opened again, Save anywhere (the Game page's third row) on, and left
TWO_ROWS = [*ONCE, "cd:9+1160 CROSS", "cd:9+1200 L2,4", "cd:9+1220 DOWN,4", "cd:9+1240 DOWN,4", "cd:9+1260 RIGHT,4", "cd:9+1500 START"]
# The title's file is read near pass 3417 when nothing skips the opening movie, so the second START (cd:9+1500) comes near pass 4917: play()'s
# 4800 passes would end the run with the screen still open, and the "second close" would be the program's end.
AGAIN_FRAMES = 5300


# The game's memory on EVERY pass of a twin (m7-optsave20afix1): the probe's OPTIONS_TRACE file, one line a pass, written at the top of the
# pass whatever the screen shows (tests/pc_options_screen.c). ram: the whole arena and the scratchpad at the top; pads: the same memory just
# after each run of the pads_update handlers of the pass before (the Options screen closes and saves in one of them), `calls` of them; game,
# player: Game_work and the player's work at the top. Every sum has its full width, so a line cut anywhere is not a line.
TRACE = ("ram", "pads", "calls", "game", "player")
TRACE_LINE = re.compile(r"(\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) (\d+) ([0-9a-f]{8}) ([0-9a-f]{8})")


def trace_rows(path, passes):
    """The rows of one twin's trace: one for each of its `passes` passes, in order, none left out, cut or added. `passes` is the number the
    run was started with (--frames), never one read from the trace."""
    assert path.is_file(), f"{path}: the run left no trace of its passes"
    text = path.read_text()
    assert text.endswith("\n") or not text, f"{path}: the trace is cut in its last line: {text[-60:]!r}"
    rows = []
    for line in text.splitlines():
        m = TRACE_LINE.fullmatch(line)
        assert m, f"{path}: line {len(rows) + 1} is not a row of the trace: {line[:100]!r}"
        assert int(m[1]) == len(rows) + 1, f"{path}: pass {m[1]} in line {len(rows) + 1}"
        rows.append(dict(zip(TRACE, m.groups()[1:], strict=True)))
    assert len(rows) == passes, f"{path}: a trace of {len(rows)} passes, the run had {passes}"
    return rows


def differing_passes(a, b):
    """Every pass on which two traces differ, with the sums that do. Traces of two lengths are not compared at all."""
    assert len(a) == len(b), f"traces of two lengths: {len(a)} / {len(b)} passes"
    found = [(n, [k for k in TRACE if x[k] != y[k]]) for n, (x, y) in enumerate(zip(a, b, strict=True), 1)]
    return [(n, what) for n, what in found if what]


def same_on_every_pass(name, run, free):
    """The comparison of two twins' memory pass by pass (`free`: the twin whose folder takes the file): fails with the first pass that
    differs and its sums. Returns (passes compared, passes with a sum after the pads_update handlers)."""
    assert run.trace is not None and free.trace is not None, f"{name}: a twin was played without its trace"
    assert run.passes == free.passes, f"{name}: twins of two lengths: {run.passes} / {free.passes} passes"
    rows, free_rows = trace_rows(run.trace, run.passes), trace_rows(free.trace, free.passes)
    for side in (rows, free_rows):
        memories = len({row["ram"] for row in side})
        assert memories > len(side) // 2, f"{name}: the trace is not of a running game: {memories} memories in {len(side)} passes"
    for twin, its_rows in ((run, rows), (free, free_rows)):
        # the handler that closes the screen (and saves) runs in pass P; the sum after it is in the row of the next top
        assert twin.kept_at and all(at == twin.passes or its_rows[at]["calls"] != "0" for at in twin.kept_at), (
            f"{name}: no sum of the memory after the handlers of a pass in which the screen closed: {twin.kept_at}")
    found = differing_passes(rows, free_rows)
    assert not found, (f"{name}: the game's memory differs, first on pass {found[0][0]}: {found[0][1]} ({len(found)} of {run.passes} passes differ: "
                       f"{found[:6]}); refused {rows[found[0][0] - 1]} / open {free_rows[found[0][0] - 1]}")
    return len(free_rows), sum(row["calls"] != "0" for row in free_rows)


def openings(run):
    """How often the Options screen came up in a run."""
    shown = [s["shown"] != "0" for s in run.screens]
    return sum(1 for before, now in zip([False, *shown], shown) if now and not before)


def shut(settings):
    settings.parent.chmod(0o555)


def unwritable(game, home, presses, opens_at, frames=4800, more={}, trace=True):
    """A run whose settings folder takes no new file until the program has said `opens_at` refused saves (0: never). Returns the run and the
    number of refusals it said; the folder has its mode back afterwards, whatever happened. `more`: as play's."""
    said = []

    def heard(line, settings):
        if line.startswith(REFUSED):
            said.append(line)
            if len(said) == opens_at:
                settings.parent.chmod(0o755)
    try:
        run = play(game, home, presses, ready=shut, heard=heard, frames=frames, more=more, trace=trace)
    finally:
        if (home / "config/mml-pc").is_dir():
            (home / "config/mml-pc").chmod(0o755)
    assert run.err.count(REFUSED) == len(said)
    return run, len(said)


def check_saved_at_the_next_close(game, folder):
    """Fast loading is switched on and the screen left: the save is refused, and the folder opened at that line. The screen is opened and
    left again with nothing changed on it: the row is in the file in the pass of that second close, and nobody is asked again."""
    run, refused = unwritable(game, folder / "opened", AGAIN, 1, AGAIN_FRAMES)
    assert openings(run) == 2 and len(run.kept) == 2 and run.screens[-1]["shown"] == "0", ([s["shown"] for s in run.screens], run.kept)
    assert run.kept[0][1] == [], f"the first save was not refused: {run.kept[0]}"
    assert run.kept[1][1] == [FAST], f"the row of the failed save is not in the file after the next close of the screen: {run.kept[1][1]}"
    assert refused == 1 and options(folder / "opened") == [FAST], (refused, options(folder / "opened"))
    return run


def check_asked_at_every_close_and_at_the_end(game, folder):
    """The folder stays shut: the save is tried at the first close, at the second and at the program's end, and the file stays as it was."""
    run, refused = unwritable(game, folder / "shut", AGAIN, 0, AGAIN_FRAMES)
    assert openings(run) == 2 and [k[1] for k in run.kept] == [[], []] and run.screens[-1]["shown"] == "0", run.kept
    assert refused == 3, f"a row whose save failed was handed over {refused} times, not at both closes and at the end:\n{run.err[-600:]}"
    assert options(folder / "shut") == []
    return run


def check_saved_at_the_end(game, folder):
    """The screen is left once and never opened again; the save of that close is refused, and the folder opened at that line. Nothing else is
    pressed: the program's end is the only save left, and it puts the row in the file."""
    run, refused = unwritable(game, folder / "freed", ONCE, 1)
    assert openings(run) == 1 and len(run.kept) == 1 and run.kept[0][1] == [], run.kept
    assert options(folder / "freed") == [FAST], f"the row of the failed save is not in the file after the program's end: {options(folder / 'freed')}"
    assert refused == 1
    return run


def check_two_rows(game, folder):
    """Fast loading on, the screen left: refused. Save anywhere on, the screen left: refused, and the folder opened at that second line. The
    program's end saves both rows."""
    run, refused = unwritable(game, folder / "two", TWO_ROWS, 2, AGAIN_FRAMES)
    assert openings(run) == 2 and [k[1] for k in run.kept] == [[], []] and run.screens[-1]["shown"] == "0", run.kept
    assert any(s["page"] == "3" and s["row"] == "22" for s in run.screens), "the second visit did not reach Save anywhere"
    assert refused == 2, f"{refused} refused saves, not one at each close:\n{run.err[-600:]}"
    assert options(folder / "two") == [FAST, ANYWHERE], f"the rows of two failed saves are not both in the file: {options(folder / 'two')}"
    return run


def check_from_the_start_menu(game, folder):
    """In play: START, Options, the Game page, Fast loading on, Triangle back to the menu and START back to play. The save of that close is
    refused, and the folder opened at that line: the program's end, in play, puts the row in the file. With the folder shut to the end the
    save is tried at the close and at the end, and the file stays as it was."""
    first = play(game, folder / "first", TO_START, frames=14000)
    opened = next(int(s["pass"]) for s in first.screens if s["game"] == "4" and s["shown"] == "1")
    presses = [*TO_START, *[f"pass:{opened + at} {b},4" for at, b in [(40, "L2"), (60, "DOWN"), (80, "RIGHT"), *CLOSE]]]
    run, refused = unwritable(game, folder / "start", presses, 1, opened + 900)
    assert any(s["game"] == "4" and s["page"] == "3" and s["row"] == "21" for s in run.screens), "the START menu's Game page did not reach Fast loading"
    assert openings(run) == 1 and run.screens[-1]["shown"] == "0" and len(run.kept) == 1 and run.kept[0][1] == [], (openings(run), run.kept)
    assert options(folder / "start") == [FAST], (f"the row of the failed save in the START menu is not in the file after the program's end: "
                                                 f"{options(folder / 'start')}")
    assert refused == 1
    shut_run, refused = unwritable(game, folder / "start-shut", presses, 0, opened + 900)
    assert refused == 2, f"a row whose save failed in the START menu was handed over {refused} times, not at the close and at the end"
    assert options(folder / "start-shut") == [] and shut_run.kept[0][1] == []
    free = play(game, folder / "start-free", presses, frames=opened + 900, trace=True)
    assert REFUSED not in free.err and [k[1] for k in free.kept] == [[FAST]] and options(folder / "start-free") == [FAST], free.kept
    assert run.end == shut_run.end == free.end and run.screens == shut_run.screens == free.screens
    for name, twin in (("the START menu, the folder opened at the refusal", run), ("the START menu, the folder shut", shut_run)):
        compared, with_pads = same_on_every_pass(name, twin, free)
        print(f"PASSES {name}: memory equal on each of {compared} passes ({with_pads} with a sum after the pads_update handlers)")
    return run


def test_a_row_whose_save_failed_in_the_start_menu_is_saved_when_the_program_ends(game, tmp_path):
    check_from_the_start_menu(game, tmp_path)


def test_a_row_whose_save_failed_is_saved_at_the_next_close(game, tmp_path):
    run = check_saved_at_the_next_close(game, tmp_path)
    shut_run = check_asked_at_every_close_and_at_the_end(game, tmp_path)
    free = play(game, tmp_path / "free", AGAIN, frames=AGAIN_FRAMES, trace=True)
    # the same presses, the same game: a save that failed changes nothing the game sees, on any pass
    assert run.end == shut_run.end == free.end and run.screens == shut_run.screens == free.screens
    for name, twin in (("the folder opened at the refusal", run), ("the folder shut", shut_run)):
        print(f"PASSES {name}: memory equal on each of {same_on_every_pass(name, twin, free)[0]} passes")


def test_a_row_whose_save_failed_at_the_close_is_saved_when_the_program_ends(game, tmp_path):
    run = check_saved_at_the_end(game, tmp_path)
    # with the folder shut to the end the same run tries twice, at the close and at its end, and the file stays as it was
    shut_run, refused = unwritable(game, tmp_path / "shut", ONCE, 0)
    assert refused == 2 and options(tmp_path / "shut") == [] and shut_run.kept[0][1] == [], shut_run.err[-600:]
    assert run.end == shut_run.end and run.screens == shut_run.screens
    free = play(game, tmp_path / "free", ONCE, trace=True)
    assert REFUSED not in free.err and options(tmp_path / "free") == [FAST]
    for name, twin in (("saved at the end", run), ("the folder shut", shut_run)):
        print(f"PASSES {name}: memory equal on each of {same_on_every_pass(name, twin, free)[0]} passes")


def test_two_rows_changed_over_two_failed_closes_are_both_saved(game, tmp_path):
    run = check_two_rows(game, tmp_path)
    free = play(game, tmp_path / "free", TWO_ROWS, frames=AGAIN_FRAMES, trace=True)
    assert REFUSED not in free.err and options(tmp_path / "free") == [FAST, ANYWHERE] and [k[1] for k in free.kept] == [[FAST], [FAST, ANYWHERE]]
    assert run.end == free.end and run.screens == free.screens
    print(f"PASSES two rows: memory equal on each of {same_on_every_pass('two rows', run, free)[0]} passes")


def test_a_save_that_works_is_made_once_at_the_close(game, tmp_path):
    """As before the repair: the row is in the file in the pass of the close, and the file is not written again, neither at a second close
    with nothing changed nor at the program's end."""
    home = tmp_path / "free"
    run = play(game, home, AGAIN, frames=AGAIN_FRAMES)
    assert openings(run) == 2 and REFUSED not in run.err and [k[1] for k in run.kept] == [[FAST], [FAST]], (run.kept, run.err[-300:])
    written = (home / "config/mml-pc/config-2.0.ini").stat().st_mtime_ns
    assert run.kept[0][0] == run.kept[1][0] == written, f"the settings file was written again after the save of the first close: {run.kept} {written}"
    once = play(game, tmp_path / "once", ONCE)
    assert [k[1] for k in once.kept] == [[FAST]] and once.kept[0][0] == (tmp_path / "once/config/mml-pc/config-2.0.ini").stat().st_mtime_ns


# PLANTED: (the fault, the check that must fail, the words it fails with)
PLANTED = [("a failed save forgets the rows", check_saved_at_the_next_close, "is not in the file after the next close of the screen"),
           ("a failed save forgets the rows", check_asked_at_every_close_and_at_the_end, "was handed over 1 times"),
           ("a failed save forgets the rows", check_saved_at_the_end, "is not in the file after the program's end"),
           ("a failed save forgets the rows", check_two_rows, "are not both in the file"),
           ("the program's end saves nothing", check_saved_at_the_end, "is not in the file after the program's end"),
           ("the program's end saves nothing", check_asked_at_every_close_and_at_the_end, "was handed over 2 times"),
           ("the program's end saves nothing", check_two_rows, "are not both in the file"),
           ("a failed save forgets the rows", check_from_the_start_menu, "in the START menu is not in the file after the program's end"),
           ("the program's end saves nothing", check_from_the_start_menu, "in the START menu is not in the file after the program's end")]


@pytest.fixture(scope="module")
def faulty(tmp_path_factory):
    return {fault: once(tmp_path_factory, f"options-screen-fault{n}", lambda out, fault=fault: build_probe(out, fault)) / "game"
            for n, fault in enumerate(FAULTS)}


@pytest.mark.parametrize("fault,check,words", PLANTED, ids=[f"{fault} / {check.__name__}" for fault, check, _ in PLANTED])
def test_the_repair_taken_out_is_found(faulty, tmp_path, fault, check, words):
    with pytest.raises(AssertionError) as found:
        check(faulty[fault], tmp_path)
    said = str(found.value).splitlines()[0]
    print(f"PLANTED {fault} / {check.__name__}: {said[:300]}")
    assert words in said, said


def test_every_part_of_the_repair_has_a_fault_and_every_fault_a_check():
    assert {fault for fault, _, _ in PLANTED} == set(FAULTS)
    assert {check for _, check, _ in PLANTED} == {check_saved_at_the_next_close, check_asked_at_every_close_and_at_the_end, check_saved_at_the_end, check_two_rows,
                                               check_from_the_start_menu}


def test_a_folder_that_takes_the_file_is_not_taken_for_a_shut_one(game, tmp_path):
    """The helper's own fault: the folder is never shut, so nothing is refused, and each check of a failed save must say so."""
    def never(settings):
        pass
    global shut
    real, shut = shut, never
    try:
        for check in (check_saved_at_the_next_close, check_asked_at_every_close_and_at_the_end, check_saved_at_the_end, check_two_rows,
                      check_from_the_start_menu):
            with pytest.raises(AssertionError):
                check(game, tmp_path / check.__name__)
    finally:
        shut = real


# --- the twin of a refused save, with random presses (m7-optsave20a) ---
# ONE definition: the same presses with a settings folder that refuses the save give the same screens and the same game memory as with one
# that takes it, and the same settings file at the end if a save was still to come when the folder opened; else the file the run began with.
# The presses: Fast loading on, then directions drawn from a seed on the Game page (other rows moved to, switched, switched back), the screen
# left, opened again, the Game page again, more drawn directions, and the screen left again or (the shorter runs) the program ending on it.
# What is expected comes from the twin with the open folder alone: a "moment" is a close of the screen or the program's end, and the open
# twin's file after each moment is what the shut twin would write there. The shut twin must be refused at every moment at which that is not
# what its own file holds, until the line of the refusal that opens the folder; from the next such moment on its file is the open twin's.
# A twin whose presses leave every row as it was, or as its file has it (changed back), is refused nothing there and keeps its file.
TWIN_SEEDS = range(8)       # seed: the folder opens at refusal seed % 4 (0: never); seeds 4 to 7 end on the open screen
DRAWN = ["DOWN", "UP", "LEFT", "RIGHT"]


def drawn_presses(seed):
    rng = random.Random(seed)
    first = [f"cd:9+{at} {rng.choice(DRAWN)},4" for at in range(700, 1100, 20) if rng.random() < 0.5]
    second = [f"cd:9+{at} {rng.choice(DRAWN)},4" for at in range(1220, 1480, 20) if rng.random() < 0.5]
    return [*TITLE, *GAME_PAGE, *TO_FAST_LOADING, *first, *LEAVE, "cd:9+1160 CROSS", "cd:9+1200 L2,4", *second, "cd:9+1500 START"]


def expected_of_the_open_twin(held, opens_at):
    """(refusals, [what the shut twin's file holds after each moment]) the shut twin must show. `held`: the changed [options] lines of the
    open twin's file after each moment (the closes, then the program's end). A save writes all that is changed, so the shut twin, with the
    same rows, would write what the open twin's file holds at that moment: nothing to do when its own file holds just that (a row changed
    back; the program then does not touch the folder), a refusal while the folder is shut, the open twin's file once it is open."""
    file, refusals, opened, files = [], 0, False, []
    for now in held:
        if now != file:
            if opened:
                file = now
            else:
                refusals += 1
                opened = refusals == opens_at
        files.append(file)
    return refusals, files


def first_difference(a, b):
    return next((f"entry {n}: {x} / {y}" for n, (x, y) in enumerate(zip(a, b)) if x != y), f"{len(a)} / {len(b)} entries")


def check_twin(game, folder, seed, presses=None, opens_at=None, frames=None, poke=None):
    """Plays the two twins of a seed (or of the presses given); returns (refusals, saved, closes, ends on the open screen, passes compared,
    passes with a run of the pads_update handlers), as expected and found. `poke`: OPTIONS_POKE for the shut twin (the comparison's control)."""
    if presses is None:
        presses, opens_at, frames = drawn_presses(seed), seed % 4, 4800 if seed >= 4 else AGAIN_FRAMES
    free = play(game, folder / "free", presses, frames=frames, trace=True)
    file = folder / "free/config/mml-pc/config-2.0.ini"
    assert REFUSED not in free.err and openings(free) == 2, (seed, openings(free), free.err[-300:])
    refusals, files = expected_of_the_open_twin([*[held for _, held in free.kept], options(folder / "free")], opens_at)
    run, refused = unwritable(game, folder / "shut", presses, opens_at, frames, {"OPTIONS_POKE": poke} if poke else {})
    assert run.screens == free.screens, f"seed {seed}: the screens differ, first at {first_difference(run.screens, free.screens)}"
    compared, with_pads = same_on_every_pass(f"seed {seed}", run, free)
    assert run.end == free.end, f"seed {seed}: the game's memory differs at the end: {[k for k in free.end if run.end.get(k) != free.end[k]]}"
    assert len(run.kept) == len(free.kept)
    assert refused == refusals, f"seed {seed}: {refused} refused saves, the open twin's moments give {refusals}:\n{run.err[-600:]}"
    text = (folder / "shut/config/mml-pc/config-2.0.ini").read_text()
    found = [*[held for _, held in run.kept], changed_options(text)]
    saved = files[-1] != []
    assert found == files, (f"seed {seed}: the settings file is not the open twin's after a save that was refused {refused} times "
                            f"(after each close and at the end): {found} / {files}")
    if files[-1] == options(folder / "free"):
        assert text == file.read_text(), f"seed {seed}: the settings file has the open twin's rows and is not its file"
    if not saved:
        assert text == original.CONFIG, f"seed {seed}: a folder shut to the last save has a new settings file: {changed_options(text)}"
    return refusals, saved, len(free.kept), free.screens[-1]["shown"] != "0", compared, with_pads


@pytest.fixture(scope="module")
def twins_of_a_refused_save(game, tmp_path_factory):
    base = tmp_path_factory.mktemp("refused-twins")
    with ThreadPoolExecutor(WORKERS) as pool:
        runs = {seed: pool.submit(check_twin, game, base / f"seed{seed}", seed) for seed in TWIN_SEEDS}
        return {seed: run.result() for seed, run in runs.items()}


FILE_IS = {True: "saved, the file is the open twin's", False: "the file as the run began"}
REFUSED_TWINS = pytest.mark.xdist_group("options_screen_refused_twins")


@REFUSED_TWINS
def test_a_refused_save_changes_nothing_the_game_sees_and_loses_nothing_with_random_presses(twins_of_a_refused_save):
    got = twins_of_a_refused_save
    for seed, (refusals, saved, closes, ends_open, compared, with_pads) in got.items():
        print(f"TWIN seed {seed}: opens at refusal {seed % 4}, {closes} closes, ends on the {'open' if ends_open else 'shut'} screen: "
              f"{refusals} refused, {FILE_IS[saved]}; screens equal, memory equal on each of {compared} passes ({with_pads} with a sum after the "
              f"pads_update handlers)")
        assert compared == (4800 if seed >= 4 else AGAIN_FRAMES)
    # each kind of outcome is among the seeds, or the test has not looked at it
    assert [s for s, g in got.items() if g[1] and g[2] == 2 and g[0] == 1], "no seed whose refused rows were saved at a later close"
    assert [s for s, g in got.items() if g[1] and g[2] == 2 and g[0] == 2], "no seed whose refused rows were saved only at the program's end"
    assert [s for s, g in got.items() if g[1] and g[3]], "no seed whose refused rows were saved by a program ending on the open screen"
    assert [s for s, g in got.items() if not g[1] and g[0] and s % 4 == 0], "no seed with the folder shut to the end and a save refused"
    assert [s for s, g in got.items() if not g[1] and g[0] and s % 4 != 0], "no seed whose folder opened at the last moment's refusal"
    # a seed whose presses leave every row as it was (seed 0: Fast loading on and off again) has nothing to save: no refusal, the file as it began
    assert sum(1 for g in got.values() if g[0]) >= 6, f"fewer than 6 of the {len(got)} seeds had a save to refuse: {got}"


# --- the comparison pass by pass: its controls (m7-optsave20afix1) ---
# The twins of seed 1 once more, played by the same helpers the tests above use; every control starts from these two real runs.
CONTROL_SEED = 1
# OPTIONS_POKE kind: the passes that must differ and their sums, the poke in pass `at`. `held` is a byte really changed in the game's memory
# for the whole pass and put back at the next top: the top's sum of that pass, and the sum after the handlers of that pass, which is in the
# next row if the handlers ran at all (`ran`: the open twin's count of them in that row, not a sum). The others change a byte only while
# one sum is made; the handlers' sum of pass at - 1 is in the row of pass at.
POKES = {"held": lambda at, ran: [(at, ["ram"]), *([(at + 1, ["pads"])] if ran else [])], "ram": lambda at, ran: [(at, ["ram"])],
         "pads": lambda at, ran: [(at, ["pads"])], "game": lambda at, ran: [(at, ["game"])], "player": lambda at, ran: [(at, ["player"])]}


@pytest.fixture(scope="module")
def control_twins(game, tmp_path_factory):
    base = tmp_path_factory.mktemp("refused-controls")
    presses = drawn_presses(CONTROL_SEED)
    with ThreadPoolExecutor(2) as pool:
        free = pool.submit(play, game, base / "free", presses, frames=AGAIN_FRAMES, trace=True)
        shut = pool.submit(unwritable, game, base / "shut", presses, CONTROL_SEED % 4, AGAIN_FRAMES)
        free, (shut, refused) = free.result(), shut.result()
    assert refused == 1 and len(free.kept_at) == 2 and free.kept_at == shut.kept_at, (refused, free.kept_at, shut.kept_at)
    return game, base, presses, free, shut


def poked_twin(control_twins, name, kind, at):
    game, base, presses, free, _ = control_twins
    return unwritable(game, base / name, presses, CONTROL_SEED % 4, AGAIN_FRAMES, {"OPTIONS_POKE": f"{kind}:{at}"})[0]


@REFUSED_TWINS
@pytest.mark.parametrize("kind", list(POKES))
@pytest.mark.parametrize("where", ["the pass of the refused save", "the first pass", "the last pass"])
def test_a_difference_in_one_pass_that_is_put_back_is_found_and_its_pass_named(control_twins, kind, where):
    """The control: the refused twin again, one byte another one for one pass (or one sum) and put back. The end of the run and its screens
    are the open twin's, so the comparison the twins had before sees nothing; the comparison pass by pass names the pass and the sum."""
    _, _, _, free, shut = control_twins
    at = {"the pass of the refused save": free.kept_at[0], "the first pass": 1, "the last pass": AGAIN_FRAMES}[where]
    calls = [row["calls"] != "0" for row in trace_rows(free.trace, AGAIN_FRAMES)]
    if kind == "pads":      # a sum after the handlers is only in the rows of passes whose handlers ran: the nearest such row
        at = max(n for n in range(1, at + 1) if calls[n - 1]) if where == "the last pass" else min(n for n in range(at, AGAIN_FRAMES + 1) if calls[n - 1])
    poked = poked_twin(control_twins, f"{kind}-{at}", kind, at)
    assert same_on_every_pass("unpoked", shut, free) == (AGAIN_FRAMES, sum(row["calls"] != "0" for row in trace_rows(free.trace, AGAIN_FRAMES)))
    assert poked.end == free.end and poked.screens == free.screens, "the difference was not put back: the control shows nothing about a pass"
    want = POKES[kind](at, at < AGAIN_FRAMES and calls[at])
    assert differing_passes(trace_rows(poked.trace, AGAIN_FRAMES), trace_rows(free.trace, AGAIN_FRAMES)) == want
    with pytest.raises(AssertionError) as found:
        same_on_every_pass("control", poked, free)
    said = str(found.value).splitlines()[0]
    print(f"CONTROL {kind} in pass {at} ({where}): end and screens equal; {said[:200]}")
    assert len(want) == 2 or kind != "held" or where != "the pass of the refused save", "the handlers of the pass of the refused save left no sum"
    assert said.startswith(f"control: the game's memory differs, first on pass {at}: {want[0][1]} ({len(want)} of {AGAIN_FRAMES} passes differ"), said


@REFUSED_TWINS
def test_the_twins_are_red_by_the_comparison_pass_by_pass_and_green_without_it(control_twins, tmp_path, monkeypatch):
    """check_twin itself, as the twin tests call it, with a byte of the refused twin's memory another one during the pass of the refused save:
    red, with the pass. The same call with the comparison taken out goes through: nothing else in check_twin sees that pass."""
    game, _, _, free, _ = control_twins
    at = free.kept_at[0]
    with pytest.raises(AssertionError) as found:
        check_twin(game, tmp_path / "with", CONTROL_SEED, poke=f"held:{at}")
    said = str(found.value).splitlines()[0]
    assert said.startswith(f"seed {CONTROL_SEED}: the game's memory differs, first on pass {at}: ['ram'] (2 of {AGAIN_FRAMES} passes differ"), said
    monkeypatch.setattr(sys.modules[__name__], "same_on_every_pass", lambda name, run, free: (0, 0))
    assert check_twin(game, tmp_path / "without", CONTROL_SEED, poke=f"held:{at}")[:4] == (1, True, 2, False)
    print(f"CONTROL check_twin, held in pass {at}: red with the comparison ({said[:120]}); green without it")


def spoiled(run, path, text):
    """`run` with another trace: `text` (None: no file at all)."""
    other = copy.copy(run)
    other.trace = path
    if text is not None:
        path.write_text(text)
    return other


@REFUSED_TWINS
def test_a_trace_that_is_missing_cut_short_or_of_another_length_is_refused(control_twins, tmp_path):
    """Each spoiled trace is the refused twin's real one with one thing done to it, handed to the twins' own comparison; the whole one passes."""
    game, base, presses, free, shut = control_twins
    text = shut.trace.read_text()
    lines = text.splitlines(keepends=True)
    n = len(lines)
    assert n == AGAIN_FRAMES and same_on_every_pass("whole", spoiled(shut, tmp_path / "whole", text), free)[0] == n
    cases = {
        "missing": (None, "the run left no trace of its passes"),
        "empty": ("", f"a trace of 0 passes, the run had {n}"),
        "cut in the last line": (text[:-5], "the trace is cut in its last line"),
        "cut in the last line, at a sum's end": (text[:-10], "the trace is cut in its last line"),
        "the last pass lost": ("".join(lines[:-1]), f"a trace of {n - 1} passes, the run had {n}"),
        "cut short by half": ("".join(lines[:n // 2]), f"a trace of {n // 2} passes, the run had {n}"),
        "the first pass lost": ("".join(lines[1:]), "pass 2 in line 1"),
        "a pass lost in the middle": ("".join(lines[:999] + lines[1000:]), "pass 1001 in line 1000"),
        "a pass twice": ("".join(lines[:1000] + lines[999:]), "pass 1000 in line 1001"),
        "a pass too many": (text + lines[-1].replace(f"{n} ", f"{n + 1} ", 1), f"a trace of {n + 1} passes, the run had {n}"),
        "a sum cut inside a line": ("".join(lines[:499] + [lines[499][:30] + "\n"] + lines[500:]), "line 500 is not a row of the trace"),
        "a sum left out of a line": ("".join(lines[:499] + [" ".join(lines[499].split()[:-1]) + "\n"] + lines[500:]), "line 500 is not a row of the trace"),
        "a line of something else": ("".join(lines[:499] + ["screen pass=500\n"] + lines[500:]), "line 500 is not a row of the trace"),
        "the same memory on every pass": ("".join(f"{i} " + lines[0].split(" ", 1)[1] for i in range(1, n + 1)), "the trace is not of a running game"),
    }
    for name, (spoil, words) in cases.items():
        for side in ("refused", "open"):
            broken = spoiled(shut if side == "refused" else free, tmp_path / f"{name}-{side}".replace(" ", "-").replace(",", "").replace("'", ""), spoil)
            with pytest.raises(AssertionError) as found:
                same_on_every_pass("spoiled", *((broken, free) if side == "refused" else (shut, broken)))
            said = str(found.value).splitlines()[0]
            assert words in said, (name, side, said)
        print(f"REFUSED {name} (either twin's): {said[-110:]}")
    # both twins cut at the same pass: equal rows, and still not the run's passes
    half = "".join(lines[:n // 2])
    with pytest.raises(AssertionError, match=f"a trace of {n // 2} passes, the run had {n}"):
        same_on_every_pass("both cut", spoiled(shut, tmp_path / "both-a", half), spoiled(free, tmp_path / "both-b", "".join(free.trace.read_text().splitlines(keepends=True)[:n // 2])))
    # a twin really played for fewer passes: its own trace is whole, and it is no twin of the other
    short = play(game, base / "short", presses, frames=AGAIN_FRAMES - 1, trace=True)
    assert len(trace_rows(short.trace, AGAIN_FRAMES - 1)) == AGAIN_FRAMES - 1
    with pytest.raises(AssertionError, match=f"twins of two lengths: {AGAIN_FRAMES - 1} / {AGAIN_FRAMES} passes"):
        same_on_every_pass("short", short, free)
    with pytest.raises(AssertionError, match="traces of two lengths"):
        differing_passes(trace_rows(short.trace, AGAIN_FRAMES - 1), trace_rows(free.trace, AGAIN_FRAMES))
    # a twin played without its trace
    with pytest.raises(AssertionError, match="a twin was played without its trace"):
        same_on_every_pass("untraced", spoiled(shut, None, None), free)


@REFUSED_TWINS
def test_a_close_whose_pass_left_no_sum_after_the_handlers_is_refused(control_twins, tmp_path):
    """The save is tried in the handler that closes the screen, so the row after each close must hold a sum made after the handlers. The
    refused twin's real trace with that one sum taken out (in either twin), a twin with no close at all, and the nearest case of the one
    exception (a close in the last pass has no next row; the end of the run, compared as before, is its sum): all refused but the exception."""
    _, _, _, free, shut = control_twins
    words = "no sum of the memory after the handlers of a pass in which the screen closed"
    lines = shut.trace.read_text().splitlines(keepends=True)
    n = len(lines)

    def without_the_sum(after):          # the row of the top after pass `after`: no run of the handlers, no sum
        row = lines[after].split()
        assert row[0] == str(after + 1) and row[3] != "0" and row[2] != "0" * 16, row
        row[2:4] = "0" * 16, "0"
        return "".join(lines[:after] + [" ".join(row) + "\n"] + lines[after + 1:])

    def refused(name, run, other):
        with pytest.raises(AssertionError) as found:
            same_on_every_pass("spoiled", run, other)
        said = str(found.value).splitlines()[0]
        assert words in said, (name, said)
        print(f"REFUSED {name}: {said[:150]}")

    assert len(shut.kept_at) == 2 and all(at < n for at in shut.kept_at)
    for which, at in enumerate(shut.kept_at):
        for side in ("refused", "open"):
            broken = spoiled(shut if side == "refused" else free, tmp_path / f"close-{which}-{side}", without_the_sum(at))
            refused(f"the sum after the handlers of the close in pass {at} taken out of the {side} twin's trace", *((broken, free) if side == "refused" else (shut, broken)))
    # the same done to a row that follows no close: found as a difference of that pass, not let through
    at = shut.kept_at[0] + 7
    assert at not in shut.kept_at and at < n
    with pytest.raises(AssertionError, match=rf"first on pass {at + 1}: \['pads', 'calls'\]"):
        same_on_every_pass("spoiled", spoiled(shut, tmp_path / "no-close", without_the_sum(at)), free)
    # a twin that never closed the screen tried no save
    never = copy.copy(shut)
    never.kept_at = []
    refused("a twin without a close", never, free)
    # the exception and its nearest case: a close in the last pass is taken (no row follows it), one in the pass before needs the last row's sum
    last, before = copy.copy(shut), spoiled(shut, tmp_path / "before-last", without_the_sum(n - 1))
    last.kept_at, before.kept_at = [n], [n - 1]
    assert same_on_every_pass("a close in the last pass", last, free)[0] == n
    refused(f"a close in pass {n - 1}, the last row without its sum", before, spoiled(free, tmp_path / "before-last-open", without_the_sum(n - 1)))


def test_a_control_asked_for_without_a_trace_or_of_an_unknown_kind_stops_the_program(game, tmp_path):
    for name, more in (("no-trace", {"OPTIONS_POKE": "ram:5"}), ("unknown", {"OPTIONS_POKE": "vram:5", "OPTIONS_TRACE": str(tmp_path / "t")}),
                       ("pass-0", {"OPTIONS_POKE": "ram:0", "OPTIONS_TRACE": str(tmp_path / "t0")})):
        with pytest.raises(AssertionError):
            play(game, tmp_path / name, [], frames=20, more=more)


def test_the_twins_expectation_is_not_made_from_the_shut_run():
    """The model alone, on files written by hand: (the open twin's file after each close and after the end, opens_at) -> what the shut twin shows."""
    a, b, none = [FAST], [FAST, ANYWHERE], []
    for held, opens_at, want in [
            ([a, a, a], 1, (1, [none, a, a])),          # saved at the first close; shut: refused there, taken at the second
            ([a, a, a], 2, (2, [none, none, a])),       # taken at the end
            ([a, a, a], 3, (3, [none, none, none])),    # the third refusal is the end's: too late
            ([a, a, a], 0, (3, [none, none, none])),
            ([a, b], 1, (1, [none, b])),                # ends on the open screen with more changed: taken at the end
            ([a, a], 2, (2, [none, none])),
            ([a, b, b], 1, (1, [none, b, b])),          # more changed on the second visit: both rows at its close
            ([a, b, b], 2, (2, [none, none, b])),
            ([none, a, a], 1, (1, [none, none, a])),    # nothing changed at the first close: the first refusal is the second close's
            ([none, a, a], 2, (2, [none, none, none])),
            ([none, none, none], 1, (0, [none, none, none])),   # nothing changed at all
            ([a, none, none], 0, (1, [none, none, none])),      # changed back on the second visit: the file holds that already, nothing is asked
            ([a, none, none], 1, (1, [none, none, none])),
            ([a, none], 0, (1, [none, none])),
            ([a, b, b], 0, (3, [none, none, none]))]:
        assert expected_of_the_open_twin(held, opens_at) == want, (held, opens_at)


# then opened again and Fast loading switched off again: the file holds that already
CHANGED_BACK = [*ONCE, "cd:9+1160 CROSS", "cd:9+1200 L2,4", "cd:9+1220 DOWN,4", "cd:9+1240 LEFT,4", "cd:9+1500 START"]


@pytest.mark.parametrize("opens_at", [0, 1], ids=["the folder shut to the end", "the folder opened at the refusal"])
def test_a_row_changed_back_after_a_failed_save_has_nothing_left_to_save(game, tmp_path, opens_at):
    """Fast loading on, the screen left: refused. Opened again, Fast loading off, left: the row is as the file has it, so nothing is asked
    for, at that close or at the program's end, and the file stays the one the run began with (the open twin writes it twice)."""
    free = play(game, tmp_path / "first", CHANGED_BACK, frames=AGAIN_FRAMES)       # check_twin plays its own two in free/ and shut/
    assert [held for _, held in free.kept] == [[FAST], []] and free.kept[0][0] != free.kept[1][0], f"the presses do not switch Fast loading on and off: {free.kept}"
    refusals, saved, closes, ends_open, compared, _ = check_twin(game, tmp_path, "changed back", CHANGED_BACK, opens_at, AGAIN_FRAMES)
    assert (refusals, saved, closes, ends_open, compared) == (1, False, 2, False, AGAIN_FRAMES)


@pytest.mark.parametrize("fault", list(FAULTS))
def test_the_repair_taken_out_is_found_by_the_twins(faulty, tmp_path, fault):
    """Seeds 1, 2 and 5 are those whose rows are saved after a refusal (at the next close, at the end, by the end on the open screen)."""
    found = {}
    for seed in (1, 2, 5):
        try:
            check_twin(faulty[fault], tmp_path / f"seed{seed}", seed)
        except AssertionError as e:
            found[seed] = str(e).splitlines()[0]
    print(f"PLANTED {fault} / twins: {found}")
    assert found and all("the settings file is not the open twin's" in said or "refused saves, the open twin's moments give" in said
                         for said in found.values()), found


def test_fast_loading_set_on_the_title_works_from_the_next_load(game, tmp_path):
    """From the menu to the game: Fast loading is switched on, then New Game. The loads up to play take the passes they take with --option.
    Counted from the load after the opening movie: the movie itself ends a pass apart in the two, whose loads before the title differed."""
    def loading(name, presses, *more):
        script = [*TITLE, *presses, "cd:9+700 TRIANGLE", "cd:9+760 UP,4", "cd:9+800 UP,4", "cd:9+900 START", "cd:12+140 START"]
        text = play(game, tmp_path / name, script, "--trace-state", *more, frames=9000).text
        steps = [tuple(map(int, m)) for m in re.findall(r"main state (\d+) step (\d+) at pass=(\d+)", text)]
        begin = [i for i, step in enumerate(steps) if step[0] == 1][1]
        return [(state, step, at - steps[begin][2]) for state, step, at in steps[begin:]], text.count("fast loading: on")

    cases = {"off": (GAME_PAGE,), "menu": ([*GAME_PAGE, *TO_FAST_LOADING],), "option": (GAME_PAGE, "--option", "game.fast_loading=on")}
    with ThreadPoolExecutor(3) as pool:
        got = {name: run.result() for name, run in {n: pool.submit(loading, n, *case) for n, case in cases.items()}.items()}
    print("\n".join(f"{name}: {steps}" for name, steps in got.items()))
    assert (got["off"][1], got["menu"][1], got["option"][1]) == (0, 1, 1)
    assert got["menu"][0] == got["option"][0] != got["off"][0]


def test_display_scaling_and_filter_act_on_the_window(tmp_path):
    build(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-no-pie", "-ffunction-sections",
           "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", f"-I{SDL}/include",
           "tests/pc_options_window.c", "build/pc/libpcsdl.a", "build/pc/obj/src/pc/game/user_config.o", "build/pc/obj/src/pc/game/user_paths.o",
           "build/pc/libpcrt.a", "-Wl,--wrap=SDL_RenderPresent", *shlex.split(sdl_libs()), "-lm", "-o", str(tmp_path / "window")])
    p = subprocess.run([tmp_path / "window"], env=DUMMY, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    got = {line.split()[0]: line.split()[1:] for line in p.stdout.splitlines()}
    assert got["fullscreen"] == ["0", "1", "0"]
    assert got["4:3"] == ["0,0", "200,0", "200,0", "0,200"] == got["back"]          # 800 x 600 in the middle
    assert got["integer"] == ["0,0", "0,0", "200,0", "0,200"]                       # 640 x 480
    assert got["stretch"] == ["200,0", "200,0", "200,0", "0,200"]
    red, blue = map(int, got["linear"][3].split(","))
    assert got["linear"][:3] == got["4:3"][:3] and 0 < red < 200 and 0 < blue < 200


# --- the START menu ---

# the title's New Game and the first stage (config/pc_r5_bgm.press), START in play, then up twice to Options
TO_START = ["cd:9+400 START", "cd:9+920 START", "cd:12+140 START", "cd:14+5700 START", "cd:15+120 UP,4", "cd:15+140 UP,4", "cd:15+160 UP,4", "cd:15+180 CROSS"]     # three up: Quit game lies below Options
BACK = "LEFT UP LEFT UP LEFT UP LEFT UP LEFT".split()
CLOSE = [(600, "TRIANGLE"), (760, "START")]     # to the menu's top level, then back to play
SAVED = 1100                                    # passes from the open screen to the save, in play again


@pytest.fixture(scope="module")
def start(game, tmp_path_factory):
    """All the START menu's runs, side by side. Their presses count from the pass in which the first run saw the screen open."""
    base = tmp_path_factory.mktemp("start")
    first = play(game, base / "first", TO_START, frames=14000)
    opened = next(int(s["pass"]) for s in first.screens if s["game"] == "4" and s["shown"] == "1")
    five = [(100 + 20 * i, b) for i, b in enumerate("RIGHT DOWN RIGHT DOWN RIGHT DOWN RIGHT DOWN RIGHT".split())]
    back = [(320 + 20 * i, b) for i, b in enumerate(BACK)]
    visit = [(40, "R2"), (60, "L2")]
    fast = [(40, "L2"), (60, "DOWN"), (80, "RIGHT")]
    off = "--no-options-pages"
    cases = {"wait-off": ([], off), "five-off": (five, off), "both-off": (five + back, off), "wait-on": ([],), "five-on": (five,),
             "both-on": (five + back,), "visit-before": (visit + five,), "visit-after": (five + [(300, "R2"), (320, "L2")],),
             "round": ([(40 + 20 * i, "R2") for i in range(4)] + [(140 + 20 * i, "L2") for i in range(4)],), "fast": (fast,)}
    runs, cards = {}, {}

    def one(name, presses, *options):
        card = f"optscreen-{os.getpid()}-{name}.mcd"
        try:
            run = play(game, base / name, [*TO_START, *[f"pass:{opened + at} {b},4" for at, b in presses + CLOSE]], *options,
                       "--save-at", f"pass:{opened + SAVED}", "0", "--save-card", card, frames=opened + SAVED + 100, card="")
            return run, (BUILD / "cards" / card).read_bytes()
        finally:
            (BUILD / "cards" / card).unlink(missing_ok=True)

    def turn(name, page, button, *options):
        presses = [(40 + 20 * i, "R2") for i in range(page)] + [(200, button)]
        return play(game, base / name, [*TO_START, *[f"pass:{opened + at} {b},4" for at, b in presses]], *options, frames=opened + 700)

    with ThreadPoolExecutor(WORKERS) as pool:
        saves = {name: pool.submit(one, name, *case) for name, case in cases.items()}
        turns = {(b, page): pool.submit(turn, f"turn-{b}-{page}", page, b) for b in ("L1", "R1") for page in range(4)}
        turns |= {(b, off): pool.submit(turn, f"turn-{b}-off", 0, b, off) for b in ("L1", "R1")}
        for name, run in saves.items():
            runs[name], cards[name] = run.result()
        return runs, cards, {name: run.result() for name, run in turns.items()}, base


@START_RUNS
def test_the_five_settings_from_start(start):
    runs, cards, _, _ = start
    assert len({cards[c] for c in ("wait-off", "five-off")}) == 2 and runs["five-off"].end["player"] != runs["wait-off"].end["player"]
    for case in ("wait", "five", "both"):
        assert runs[f"{case}-on"].end == runs[f"{case}-off"].end, case               # the whole memory
        assert cards[f"{case}-on"] == cards[f"{case}-off"], case
        assert runs[f"{case}-on"].pictures == runs[f"{case}-off"].pictures != [], case


@START_RUNS
def test_the_pages_place_covers_no_letter_in_the_start_menu(start):
    seen = under_general(start[0]["wait-on"])
    assert seen and all(items == 4 and grey < 100 for items, grey in seen), seen


@START_RUNS
def test_the_new_pages_windows_look_like_the_games_in_the_start_menu(start):
    check_styles(*(run for name, run in start[0].items() if name in ("fast", "round", "visit-before", "visit-after")))


@START_RUNS
def test_a_visit_to_the_new_pages_changes_no_setting_and_no_save(start):
    runs, cards, _, base = start
    for name, off in (("visit-before", "five-off"), ("visit-after", "five-off"), ("round", "wait-off"), ("fast", "wait-off")):
        assert runs[name].end["game"] == runs[off].end["game"] and runs[name].end["player"] == runs[off].end["player"], name
        assert cards[name] == cards[off], name
    assert {s["page"] for s in runs["round"].screens} == {"0", "1", "2", "3"}
    assert options(base / "fast") == ["game.fast_loading=on"] and options(base / "five-on") == []


# --- the twin test: the Options pages in the program, but never opened, change nothing ---
#
# The definition: with the same buttons, a run with the pages and one with --no-options-pages have, on every pass, the same memory at the top of
# the pass (the whole arena and the scratchpad), the same memory just after the pages' own handler ran (pads_update), the same picture on show and
# nothing laid over it. One exception since quit-menu: the title's line "Select   Quit game", which both runs show (counted apart, `title`). Not looked at: the picture memory that is not on show (the back buffer, textures and palettes), what the
# program keeps outside the game's memory (the disc drive, the sound chip and its clock, the pad), and the wall clock. A difference there is seen
# only once it reaches the memory or the picture.
#
# The buttons are random, from a seed; tests/pc_options_twin.c keeps back only those that would open the screen. A seed is worth something only when
# its run starts a game, opens the START menu and plays on: of the seeds 1 to 80, 60 open that menu within 3000 passes. These three do it early
# (passes 975, 1317 and 1260), turn to at least PAGES of its pages and play on for at least PLAY_AFTER passes. The test asserts those two, and
# GAME_PASSES passes after the title.
SEEDS = (20, 37, 60)
PAGES, PLAY_AFTER, GAME_PASSES = 5, 700, 3000
TWIN_PASSES = int(os.environ.get("MML_TWIN_PASSES", "3700"))
OPEN_PASSES = 3000
SUMS = ("ram", "pads", "calls", "picture")
SCENE = ("mask", "main", "title", "at_title", "step", "scene", "stage", "open")


@pytest.fixture(scope="module")
def twin(tmp_path_factory):
    out = tmp_path_factory.mktemp("twin")
    return build_game(out, (ROOT / "tests/pc_options_twin.c").read_text(), ["pc_hook_frame", "pc_hook_pads_update"]), out


def twin_rows(path, passes):
    """The rows of one run: one for each pass, none left out."""
    rows = []
    for line in path.read_text().splitlines():
        sums, scene = (part.split() for part in line.split("|"))
        rows.append((dict(zip(SUMS, sums[1:], strict=True)), dict(zip(SCENE, scene, strict=True))))
        assert int(sums[0]) == len(rows), f"{path}: pass {sums[0]} in line {len(rows)}"
    assert len(rows) == passes, f"{path}: {len(rows)} passes instead of {passes}"
    return rows


def differences(a, b):
    """Every pass on which two runs differ, with the sums that do, or the buttons."""
    assert len(a) == len(b)
    found = [(n, [k for k in SUMS if x[0][k] != y[0][k]] + ["mask"] * (x[1]["mask"] != y[1]["mask"])) for n, (x, y) in enumerate(zip(a, b), 1)]
    return [(n, what) for n, what in found if what]


def twin_run(twin, name, seed, passes, *options, **more):
    game, out = twin
    rows = out / f"{name}.rows"
    play(game, out / name, [], *options, frames=passes, more={"TWIN_SEED": str(seed), "TWIN_ROWS": str(rows), **more})
    return twin_rows(rows, passes)


def visited(rows):
    """How many passes a run spent in the title's menu, in the START menu and playing, and how many playing after its first START menu."""
    count = {"title menu": 0, "START menu": 0, "play": 0, "play after START": 0}
    for _, at in rows:
        if at["at_title"] == "1":
            count["title menu"] += at["title"] == "4"
        elif at["main"] == "4":
            count["START menu"] += 1
        elif at["main"] == "3" and at["scene"] == "0":
            count["play"] += 1
            count["play after START"] += count["START menu"] != 0
    return count


def too_little(rows):
    """What a run did not reach of the game, "" if nothing."""
    count = visited(rows)
    pages = {at["step"] for _, at in rows if at["at_title"] == "0" and at["main"] == "4"}
    game = sum(at["at_title"] == "0" for _, at in rows)
    enough = all(count.values()) and len(pages) >= PAGES and count["play after START"] >= PLAY_AFTER and game >= GAME_PASSES
    return "" if enough else f"{game} passes after the title, START pages {sorted(pages)}, {count}"


def verdict(seed, on, off):
    """The first pass on which the twins differ and what differs there, "" if they are equal on every pass."""
    found = differences(on, off)
    return f"seed {seed}: first differing pass {found[0][0]}: {found[0][1]} ({len(found)} of {len(on)} passes differ); {on[found[0][0] - 1]}" if found else ""


def made_up(path, n=6, **changed):
    """A file of n rows, all alike but for `changed`: {column: value} on row 4."""
    lines = []
    for i in range(1, n + 1):
        row = dict.fromkeys(SUMS + SCENE, "0") | (changed if i == 4 else {})
        lines.append(" ".join([str(i), *(row[k] for k in SUMS), "|", *(row[k] for k in SCENE)]))
    path.write_text("\n".join(lines) + "\n")
    return path


@pytest.mark.parametrize("column", [*SUMS, "mask"])
def test_a_difference_names_the_seed_the_first_pass_and_the_sum(tmp_path, column):
    plain, other = twin_rows(made_up(tmp_path / "a"), 6), twin_rows(made_up(tmp_path / "b", **{column: "1"}), 6)
    assert verdict(7, plain, plain) == ""
    assert verdict(7, plain, other).startswith(f"seed 7: first differing pass 4: ['{column}'] (1 of 6 passes differ)")


@pytest.mark.parametrize("lost", [0, 2, 5])
def test_a_lost_row_is_refused(tmp_path, lost):
    path = made_up(tmp_path / "a")
    lines = path.read_text().splitlines()
    path.write_text("\n".join(lines[:lost] + lines[lost + 1:]) + "\n")
    with pytest.raises(AssertionError, match="pass"):
        twin_rows(path, 6)


def test_a_cut_row_and_runs_of_two_lengths_are_refused(tmp_path):
    path = made_up(tmp_path / "a")
    rows = twin_rows(path, 6)
    path.write_text(path.read_text()[:-4])
    with pytest.raises(ValueError):
        twin_rows(path, 6)
    with pytest.raises(AssertionError):
        differences(rows, rows[:5])


@TWIN_RUNS
def test_random_buttons_with_the_screen_closed_change_nothing_on_any_pass(twin):
    with ThreadPoolExecutor(WORKERS) as pool:
        runs = {(seed, side): pool.submit(twin_run, twin, f"seed{seed}-{side}", seed, TWIN_PASSES, *([] if side == "on" else ["--no-options-pages"]))
                for seed in SEEDS for side in ("on", "off")}
        runs = {key: run.result() for key, run in runs.items()}
    for seed in SEEDS:
        on, off = runs[seed, "on"], runs[seed, "off"]
        assert not verdict(seed, on, off), verdict(seed, on, off)
        assert not [n for run in (on, off) for n, (_, at) in enumerate(run, 1) if at["open"] != "0"], f"seed {seed}: the screen was opened"
        assert not too_little(on), f"seed {seed}: the run misses a part of the game: {too_little(on)}"
        print(f"seed {seed}: {len(on)} passes equal, {len({x['ram'] for x, _ in on})} memories, {len({x['picture'] for x, _ in on})} pictures, "
              f"{len({at['mask'] for _, at in on})} masks, {visited(on)}")


@TWIN_RUNS
@pytest.mark.parametrize("sum_of", ["ram", "pads", "picture"])
def test_the_comparison_sees_one_byte_changed_for_one_pass(twin, sum_of):
    """The first control: a byte of the memory, or of the picture, is another one while that one sum is made."""
    passes, at = 300, 211
    with ThreadPoolExecutor(2) as pool:
        runs = [pool.submit(twin_run, twin, f"poke-{sum_of}-{side}", 1, passes, *more[0], **more[1])
                for side, more in (("on", ([], {"TWIN_POKE": f"{sum_of}:{at}"})), ("off", (["--no-options-pages"], {})))]
        assert differences(*[run.result() for run in runs]) == [(at, [sum_of])]


@TWIN_RUNS
def test_the_comparison_sees_the_screen_opened(twin):
    """The second control: the same random buttons, but the title's Options screen is opened first."""
    with ThreadPoolExecutor(2) as pool:
        on, off = [run.result() for run in [pool.submit(twin_run, twin, f"open-{side}", 1, OPEN_PASSES, *more, TWIN_OPEN="1")
                                            for side, more in (("on", []), ("off", ["--no-options-pages"]))]]
    opened = [next((n for n, (_, at) in enumerate(run, 1) if at["open"] == "1"), None) for run in (on, off)]
    found = differences(on, off)
    print(f"opened on pass {opened}, {len(found)} passes differ, first {found[:1]}")
    assert opened[0] == opened[1] is not None
    assert found and found[0][0] >= opened[0] and "picture" in {k for _, what in found for k in what}


TWIN = r'''
#include "gpu_soft.h"
#include "video.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A run with the window, unpaced: sums of every picture the game made, of every picture in the window and of the memory, until 300 pictures
 * after the START menu was closed. */
extern u8 ps1ram[], Game_work[];
static u32 count, menu, after, overlays, title_lines;
static uint64_t pictures, shown, ram;

/* Eight bytes at a time, for this goes over every picture. Each step can be undone, so two inputs that differ in one word never give one sum. */
static uint64_t sum(uint64_t h, const void *data, size_t n) {
    const u8 *p = data;
    uint64_t word;

    for (; n != 0; n -= SDL_min(n, 8), p += 8) {
        word = 0;
        memcpy(&word, p, SDL_min(n, 8));
        h = (h ^ word) * 0x9E3779B97F4A7C15u;
        h ^= h >> 29;
    }
    return h;
}

/* quit-menu's line under the title's menu: the one thing laid over the picture with the pages never opened, and without the pages too. */
static int quit_line(const PcOverlay *o) {
    int lines = 0;

    for (int i = 0; i < o->count; i++) {
        if (o->item[i].look.text[0] == 0) continue;
        if (strcmp(o->item[i].look.text, "Select   Quit game") != 0) return 0;
        lines++;
    }
    return lines == 1;
}

PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n) {
    (void)pace;
    return __real_pc_video_open_player(scale, 0, config, fullscreen, err, n);
}
void __real_pc_video_set_overlay(PcVideo *v, const PcOverlay *o);
void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    if (o != NULL && quit_line(o)) title_lines++;
    else overlays += o != NULL;
    __real_pc_video_set_overlay(v, o);
}
bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    SDL_RendererLogicalPresentation m;
    SDL_Surface *s;
    int w, h;

    SDL_GetRenderLogicalPresentation(r, &w, &h, &m);
    SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    if ((s = SDL_RenderReadPixels(r, NULL)) == NULL) exit(3);
    SDL_SetRenderLogicalPresentation(r, w, h, m);
    for (int y = 0; y < s->h; y++) shown = sum(shown, (const u8 *)s->pixels + y * s->pitch, (size_t)s->w * SDL_BYTESPERPIXEL(s->format));
    SDL_DestroySurface(s);
    return __real_SDL_RenderPresent(r);
}
int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    int r = __real_pc_video_present(v, rgb, w, h, err, n);

    pictures = sum(pictures, rgb, (size_t)w * h * 3);
    if (++count % 60 == 0) ram = sum(ram, ps1ram, 0x200000);
    if (Game_work[0] == 4) menu++;
    else if (menu != 0 && ++after == 300) {
        printf("twin count=%u menu=%u pictures=%016lx window=%016lx ram=%016lx overlays=%u title=%u\n", count, menu, pictures, shown,
               sum(ram, ps1ram, 0x200000), overlays, title_lines);
        fflush(stdout);
        _Exit(0);
    }
    return r;
}
'''


def test_pages_that_are_not_opened_change_nothing(tmp_path):
    """New Game to the START menu, its cursor on Options, and back to play. The same with the screen opened shows that the sums would tell."""
    game = build_game(tmp_path, TWIN, ["pc_video_open_player", "pc_video_set_overlay", "pc_video_present", "SDL_RenderPresent"])

    def run(name, presses, *more):
        script = tmp_path / f"{name}.press"
        script.write_text("\n".join([*TO_START[:-1], *presses]) + "\n")
        log = BUILD / f"twin-{os.getpid()}-{name}.log"      # the pad recorder: only with it does a run with the window take a press file
        try:
            p = subprocess.run([str(game), "--chd", str(DISC), "--window", "--no-card1", "--no-audio", "--jev-record", "--jev-log",
                                str(log.relative_to(ROOT)), "--press-file", str(script), "--frames", "16000", *more], cwd=ROOT, env=DUMMY,
                               capture_output=True, text=True, timeout=1500)
        finally:
            log.unlink(missing_ok=True)
        lines = [line for line in p.stdout.splitlines() if line.startswith("twin ")]
        assert p.returncode == 0 and lines, (name, p.returncode, p.stdout[-800:], p.stderr[-800:])
        pads = [line for line in p.stdout.splitlines() if "pad mask" in line and "(press)" in line]
        print(name, *pads[-6:], sep="\n")
        return dict(part.split("=") for part in lines[0].split()[1:]), pads

    closed = ["cd:15+300 START"]
    with ThreadPoolExecutor(2) as pool:
        on, off = [pool.submit(run, *case) for case in (("on", closed), ("off", closed, "--no-options-pages"))]
        (on, pads), (off, _) = on.result(), off.result()
    # the presses on the open screen count in passes, as in the runs above
    at = next(int(m[1]) for m in (re.search(r" at pass=(\d+) cd=15 since=160 ", line) for line in pads) if m) + 90
    seen, _ = run("opened", [TO_START[-1], *[f"pass:{at + after} {button},4" for after, button in CLOSE]])
    print(on, off, seen, sep="\n")
    # nothing is laid over the picture but the title's "Select   Quit game" (quit-menu), in both runs for the same passes
    assert on == off and on["overlays"] == "0" and int(on["title"]) > 1000 and int(on["menu"]) > 100
    assert int(seen["overlays"]) > 100 and seen["window"] != on["window"]


@START_RUNS
def test_l1_and_r1_go_to_the_next_start_page_from_every_page(start):
    def steps(run):
        seen = []
        for s in run.screens:
            if s["game"] == "4" and (not seen or seen[-1] != s["step"]):
                seen.append(s["step"])
        return seen

    turns = start[2]
    for b, screen in (("L1", "05"), ("R1", "02")):
        want = steps(turns[b, "--no-options-pages"])
        assert want[-1][-2:] == screen, want                                          # byte 0 of the step word is the screen
        for page in range(4):
            assert steps(turns[b, page]) == want, (b, page)
            assert str(page) in {s["page"] for s in turns[b, page].screens}
            assert turns[b, page].screens[-1]["page"] == "0"
