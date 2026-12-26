"""The options pages in the running game (src/pc/features/options/options_screen.c; docs/pc-options-pages.md): the same presses with the
pages and with --no-options-pages must leave the game in the same state. Needs `make pc` and the disc. OPTIONS_SHOTS=DIR keeps pictures of the
pages, and of the game's own one, as the window shows them (game pictures: never commit them)."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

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


def build_probe(out):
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
    build([*link, "-Wl,--wrap=pc_hook_pads_update"])


class Run:
    def __init__(self, text):
        self.text = text
        self.screens, self.pictures, self.under, self.styles = ([dict(part.split("=") for part in line.split()[1:]) for line in text.splitlines()
                                        if line.startswith(kind)] for kind in ("screen ", "picture ", "under ", "style "))
        self.end = {line.split()[0]: line.split()[1] for line in text.splitlines() if line.split(" ")[0] in ("game", "player", "ram")}


def moment(press):
    kind, at = press.split()[0].split(":")
    return kind, [int(n) for n in at.split("+")]


def play(game, home, presses, *options, frames=4800, card="--no-card1", more={}, player=True):
    """One headless player run with a home folder of its own, whose settings are 1.0's, and `more` in its environment; returns what the probe printed.
    player=False: the same run without --play (a developer's start: every row of the table is on its page)."""
    settings = home / "config/mml-pc/config-2.0.ini"
    settings.parent.mkdir(parents=True)
    settings.write_text(original.CONFIG)
    script = home / "presses"
    script.write_text("\n".join(sorted(presses, key=moment)) + "\n")
    env = {**os.environ, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), **more}
    if "--no-options-pages" in options:
        env["OPTIONS_REFERENCE"] = "1"
    else:
        env.pop("OPTIONS_REFERENCE", None)
    if "OPTIONS_SHOTS" in env:
        env["OPTIONS_SHOTS"] = str(Path(env["OPTIONS_SHOTS"]) / f"{home.parent.name}-{home.name}")
        os.makedirs(env["OPTIONS_SHOTS"], exist_ok=True)
    p = subprocess.run([str(game), *(["--play", "--headless", "--no-launcher"] if player else []), "--chd", str(DISC), *card.split(), "--no-audio", "--press-file",
                        str(script), "--frames", str(frames), *options], cwd=ROOT, env=env, capture_output=True, text=True, timeout=600)
    assert p.returncode == 0, (p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return Run(p.stdout)


def options(home):
    """The [options] lines in the config file of a run's home that are not those it started with."""
    path = home / "config/mml-pc/config-2.0.ini"
    return [line for line in path.read_text().split("[options]")[1].splitlines() if line and not line.startswith("#") and line not in original.CONFIG.splitlines()]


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
    # Since first-fix a player has only the rows this program has a feature for (tests/test_options_menu.py: not the two no build has, and in a
    # program built without the High resolution renderer not its four): the cursor goes round them, and no other row comes.
    mine = [key for key in KEYS[2] if key not in HIDDEN + NO_RENDERER]
    theirs = [s["row"] for s in play(game, tmp_path / "player", [*TITLE, "cd:9+640 R2,4", "cd:9+660 R2,4", *downs]).screens if s["page"] == "2"]
    assert len(KEYS[2]) == 11 and len(mine) == 5 and len(theirs) == 11 and len(set(theirs)) == 5 and theirs == (theirs[:5] * 3)[:11], theirs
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


@pytest.mark.parametrize("renderer", ["original", "vulkan"] if os.environ.get("MML_VK_TEST") == "1" else ["original"])
@pytest.mark.parametrize("entry", ["title", "start"])
def test_options_windows_every_pass(tmp_path, renderer, entry):
    """Each visit starts on General. S and Return are Triangle and START on the original bindings."""
    from test_options_live import NEW_GAME, PROMPT, TEXT, build as live_game, ok, play as live_play
    from test_gfx_rows_live import on_vulkan, screen_env

    game = live_game(tmp_path)
    title = entry == "title"
    script = "title~Return .30 Down Down " if title else NEW_GAME + PROMPT + TEXT + "play~Right,Z .20 "
    exits = [(page, key) for key in ("S", "Return") for page in (1, 0, 2, 3)]
    for i, (page, key) in enumerate(exits):
        if not title:
            script += "menu~Return .30 Up Up Up Up .10 "
        script += f"Z ?options .30 =open{i} " + "2 .15 " * page
        script += f"=leave{i} {key} ?{'title' if title else 'menu'} .40 =back{i} "
        if not title:
            script += f"play~Return .30 =play{i} "
    run = ok(live_play(game, tmp_path / "home", script, "--renderer", renderer, "--scale", "1",
                       "--option", "game.save_anywhere=on", "--option", "game.skip_cutscenes=on",
                       driver=screen_env() if renderer == "vulkan" else DUMMY, more={"LIVE_WINDOWS": "1"}))
    assert on_vulkan(run) == (renderer == "vulkan"), run.errors[-800:]
    windows = [line.split() for line in run.text.splitlines() if line.startswith("window ")]
    outside = [line.split() for line in run.text.splitlines() if line.startswith("outside ")]
    # The title box isn't a message slot. Identify it and the START list by their top left corners.
    corner = ("96", "144") if title else ("84", "76")
    for i, (page, key) in enumerate(exits):
        opened, leave, back = (run.marks[f"{name}{i}"] for name in ("open", "leave", "back"))
        assert opened["page"] == "0" and leave["page"] == str(page), (i, key, leave)
        start = int(run.marks[f"back{i-1}"]["pass"]) if i else 0
        slots = {slot for _, at, slot, rgb in windows if start < int(at) <= int(opened["pass"])}
        assert len(slots) == 3, (i, slots)
        assert any(int(leave["pass"]) < int(at) <= int(back["pass"]) and (x, y) == corner and rgb == "000000"
                   for _, at, x, y, rgb in outside), (i, key, back)
