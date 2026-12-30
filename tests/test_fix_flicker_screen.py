"""Fix flicker switched in the game's own Options screen, and the two scenes the user named played after it: the door scene (from the title) and the
scene after the first boss (from START); and random play with it on and off. docs/pc-options-pages.md; the option itself: docs/design-2.0/flicker.md, F4.

The program runs as a player starts it, without a window, with tools/pc/wrap_probe.c in it: a second GPU that never tears draws the same picture,
so a pass "differs" exactly when the game's own picture is torn. Needs `make pc` and the disc.

A player has it on until they choose (m7-padcross20a): the runs with no word of it in the settings file start on. The last tests play the place a
first player met the flash at, the running jump in Cardon Forest (m7-firstplay20a, F11), from Continue, with no settings file at all and with Off saved."""
from concurrent.futures import ThreadPoolExecutor
import os
import shutil
from types import SimpleNamespace
from pathlib import Path
import re
import subprocess
import sys

import pytest

from shared_build import once
from test_option_table import ROWS
from test_options_menu import HIDDEN, NO_RENDERER
from test_pc_overlay import BUILD, DISC, ROOT, build_game

sys.path.insert(0, str(ROOT / "tools/pc"))
import original  # noqa: E402
import release_check  # noqa: E402
import walkgen  # noqa: E402
import wrap_compare  # noqa: E402

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")
KEY = "graphics.fix_flicker"
TABLE = ROOT / "src/pc/features/options"
MOST_ROWS = 12          # the presses below have room for a page of so many


def page_rows(folder, table=TABLE):
    """The keys of the page Fix flicker is on, in the order the screen shows them (options_menu.c, row_at): the option table itself says them."""
    source, program = folder / "rows.c", folder / "rows"
    source.write_text(f'''#include "{table}/option_table.c"
int main(void) {{
    int own = pc_option_find("{KEY}");
    if (own < 0) return 1;
    for (int i = 0; i < PC_OPT_COUNT; i++)
        if (rows[i].page == rows[own].page) puts(rows[i].key);
    return 0;
}}
''')
    # Quoted includes still find the mutated header first. Its sibling ../upscale lives beside TABLE.
    subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-iquote", TABLE, source, "-o", program], check=True, timeout=60)
    return subprocess.run([program], check=True, capture_output=True, text=True, timeout=30).stdout.split()


def shown(keys):
    """The rows a player of this program has on the page (first-fix; `make pc` builds without the High resolution renderer): every row is in some
    build since fsrlive20a, so only the renderer's five are left out. The lists are tests/test_options_menu.py's, written by hand; a wrong one sends Cross to another row and the tests
    of the saved file go red (seen in the whole set at 916f7ef4e8: graphics.upscaler=fsr1 saved in place of Fix flicker)."""
    assert KEY not in HIDDEN + NO_RENDERER
    return [key for key in keys if key not in HIDDEN + NO_RENDERER]


def steps_up(keys):
    """How often up from the page's first row, where the cursor starts, to Fix flicker: the rows go round."""
    assert len(keys) <= MOST_ROWS, f"{len(keys)} rows: the presses have room for {MOST_ROWS}"
    return -keys.index(KEY) % len(keys)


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
        config.write_text(original.CONFIG.replace(f"{KEY}=off\n", "") + (f"{KEY}={before}\n" if before else ""))
    script, report = folder / "presses", folder / f"report-{before}"
    script.write_text("\n".join(presses) + "\n")
    env = {**os.environ, "HOME": str(folder), "XDG_CONFIG_HOME": str(folder / "config"), "XDG_DATA_HOME": str(folder / "data"),
           "WRAP_OUT": str(report), "WRAP_HASH": "1", "WRAP_SHADOW": shadow, **more}
    p = subprocess.run([str(game), "--play", "--headless", "--no-launcher", "--chd", str(DISC), "--no-card1", "--no-audio", "--press-file",
                        str(script), "--frames", str(frames)], cwd=ROOT, env=env, capture_output=True, text=True, timeout=3000)
    assert p.returncode == 0, (p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return report


BOSS = [(int(m[1]), m[2]) for m in re.finditer(r"^pass:(\d+) (.*)$", (ROOT / wrap_compare.LONG["kattelox"][0]).read_text(), re.M)]
PRESS = 10      # passes from one press on the Options screen to the next


def on_the_row(first, steps, crosses, leave):
    """The Graphics page, the row, Cross on it (it turns a row on and off, right only on), and Triangle at pass `leave`, which does not move with `steps`."""
    presses = [(first + PRESS * i, f"{b},4") for i, b in enumerate([*["R2"] * 2, *["UP"] * steps, *["CROSS"] * crosses])]
    assert presses[-1][0] + PRESS <= leave, (presses[-1], leave)
    return [*presses, (leave, "TRIANGLE")]


def visit(steps, crosses=1):
    """START, its Options (three up: Quit game lies below it), the row, and out again: passes after the first press."""
    return [(0, "START"), (122, "UP,4"), (142, "UP,4"), (162, "UP,4"), (182, "CROSS"), *on_the_row(250, steps, crosses, 420), (580, "START")]


def title_presses(steps, crosses=1):
    """The title's Options screen, the same row, and New Game: passes after the title's load."""
    return [f"cd:9+{p} {b}" for p, b in [(400, "START"), (480, "DOWN,4"), (540, "DOWN,4"), (600, "CROSS"), *on_the_row(640, steps, crosses, 800),
                                         (860, "UP,4"), (900, "UP,4"), (1000, "START")]]


VISIT_AT, SHIFT = 13500, 583     # the visit, in the fight with the first boss, and the passes the game stands still for it (the survey below prints both)
FREE_AT = 1300      # START in the first room of a new game
BOSS_END, DOOR_END = 14760 + SHIFT, 6500
# load, first and last pass after it: docs/design-2.0/flicker.md, "The spots", found by the flicker capture. Its cd:56 is cd:60 here: the visit loads four times
SCENES = {"door": [(12, 952, 998), (12, 1452, 1538)], "boss": [(60, 35, 77), (60, 269, 491), (60, 541, 643), (60, 786, 958)]}
WORKERS = min(6, len(os.sched_getaffinity(0)))
# a module's runs are made again in each pytest worker that has a test of them: the tests of the same runs go to one worker, which plays them once
SCENE_RUNS, RANDOM_RUNS = (pytest.mark.xdist_group(f"fix_flicker_{runs}") for runs in ("scenes", "random"))


def boss_presses(at, shift, steps):
    """The replay to the scene after the first boss with the visit at pass `at`: its later presses come `shift` passes later."""
    return [f"pass:{p} {b}" for p, b in [*[x for x in BOSS if x[0] < at], *[(at + p, b) for p, b in visit(steps)], *[(p + shift, b) for p, b in BOSS if p >= at]]]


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


def compared(report):
    """The passes with a torn shape, or any other difference, against the GPU that never tears; the report says itself that it compared every pass."""
    done = [int(a["passes"]) for a in lines(report, "SUM")]
    assert done == [len(lines(report, "HASH"))], (done, "passes compared with the second GPU")
    return passes(report, "DIFF")


def switches(report, wall=True):
    """What the option was, and each change of it: (table, the GPU wraps, the wall below the screen was painted: "-" when it was not asked for)."""
    unknown = [f"pass {a['pass']}: wall={a['wall']}" for a in lines(report, "AT") if a["wall"] not in (("0", "1") if wall else ("-",))]
    assert not unknown, f"the wall was not measured: {unknown}"
    seen = [(a["option"], a["wrap"], a["wall"]) for a in lines(report, "AT")]
    return [x for i, x in enumerate(seen) if i == 0 or x != seen[i - 1]]


def switched(report):
    """The pass in which the row was switched."""
    rows = lines(report, "AT")
    found = [int(b["pass"]) for a, b in zip(rows, rows[1:]) if a["option"] != b["option"]]
    assert len(found) == 1, found
    return found[0]


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return once(tmp_path_factory, "fix-flicker-screen", build) / "probe"


@pytest.fixture(scope="module")
def steps(tmp_path_factory):
    return steps_up(shown(page_rows(tmp_path_factory.mktemp("rows"))))


def test_the_way_to_the_row_follows_the_table(steps, tmp_path):
    """The rows as test_option_table.py has them by hand; and a made-up row more: below Fix flicker one step more, above it none."""
    page = [key for key, row in ROWS.items() if row[3] == ROWS[KEY][3]]
    assert page_rows(tmp_path) == page and steps == len(shown(page)) - shown(page).index(KEY) and len(page) == 11 and len(shown(page)) == len(page) - 5 == 6      # the renderer's five; the quality row is in every build since fsrlive20a
    header, source = (TABLE / "option_table.h").read_text(), (TABLE / "option_table.c").read_text()
    for before, more in (("PC_OPT_SCALING", 1), ("PC_OPT_UPSCALER", 0)):
        assert header.count(f"    {before},\n") == source.count(f"    [{before}] = ") == 1
        (tmp_path / "option_table.h").write_text(header.replace(f"    {before},\n", f"    PC_OPT_MADE_UP,\n    {before},\n"))
        made_up = '[PC_OPT_MADE_UP] = {.key = "graphics.made_up", .page = PC_OPTION_GRAPHICS, .label = "Made up", .help = "", TOGGLE, .built = 1},'
        (tmp_path / "option_table.c").write_text(source.replace(f"    [{before}] = ", f"    {made_up}\n    [{before}] = "))
        longer = page_rows(tmp_path, tmp_path)
        assert len(longer) == len(page) + 1 and steps_up(shown(longer)) == steps + more


@pytest.mark.parametrize("old,new,command", [
    (f'"{KEY}"', '"graphics.renamed"', "rows"),      # no such row: the small program ends 1
    ("    [PC_OPT_FIX_FLICKER] = ", "    [PC_OPT_NOT_THERE] = ", "gcc"),     # a table that does not compile
])
def test_a_table_without_the_row_stops_the_test(tmp_path, old, new, command):
    (tmp_path / "option_table.h").write_text((TABLE / "option_table.h").read_text())
    source = (TABLE / "option_table.c").read_text()
    assert source.count(old) == 1
    (tmp_path / "option_table.c").write_text(source.replace(old, new))
    with pytest.raises(subprocess.CalledProcessError) as failed:
        page_rows(tmp_path, tmp_path)
    assert Path(failed.value.cmd[0]).name == command


def test_a_page_of_twelve_rows_has_room_and_a_longer_one_is_refused():
    others = [f"graphics.row{n}" for n in range(MOST_ROWS)]
    for at in range(MOST_ROWS):
        way = steps_up([*others[:at], KEY, *others[at:MOST_ROWS - 1]])
        for presses in (visit(way, 3), on_the_row(640, way, 3, 800)):
            assert [p for p, _ in presses] == sorted({p for p, _ in presses}) and [b for _, b in presses].count("CROSS,4") == 3
    with pytest.raises(AssertionError, match="13 rows"):
        steps_up([*others, KEY])
    with pytest.raises(AssertionError):
        visit(MOST_ROWS + 1, 3)


@pytest.fixture(scope="module")
def runs(program, steps, tmp_path_factory):
    """Every run, side by side. `on` and `off`: the same presses, and only the settings file differs, so the one press on the row switches it on or off."""
    folder = tmp_path_factory.mktemp("flicker")
    boss, title = boss_presses(VISIT_AT, SHIFT, steps), title_presses(steps)
    free = [f"pass:{p} {b}" for p, b in [*[x for x in BOSS if x[0] < 720], *[(FREE_AT + p, b) for p, b in visit(steps, 3)]]]
    wanted = {("boss", "on"): (boss, BOSS_END, "off"), ("boss", "off"): (boss, BOSS_END, "on"),
              ("door", "on"): (title, DOOR_END, "off"), ("door", "off"): (title, DOOR_END, "on"),
              ("title", "fresh"): (title_presses(steps, 3), 4300, None), ("start", "fresh"): (free, FREE_AT + 680, None)}

    def one(name):
        presses, frames, before = wanted[name]
        fresh = name[1] == "fresh"
        home = folder / "-".join(name)
        first = play(program, home, presses, frames, before, "none" if fresh else "on", **({"FLICK_WALL": "1"} if fresh else {}))
        saved = settings(home).read_text()
        return first, saved, play(program, home, [], 5, "kept", "none")

    with ThreadPoolExecutor(WORKERS) as pool:
        return dict(zip(wanted, pool.map(one, wanted)))


@SCENE_RUNS
@pytest.mark.parametrize("where", ["title", "start"])
def test_the_row_acts_in_the_pass_of_the_press(runs, where):
    """On until the first press, then off, on, off. Each change affects the next picture."""
    report, _, _ = runs[where, "fresh"]
    assert switches(report) == [("1", "0", "0"), ("0", "1", "1"), ("1", "0", "0"), ("0", "1", "1")]
    at = [a for a in lines(report, "AT") if a["option"] == "0"][0]
    assert at["options"] == "1" and at["page"] == "2" and at["main"] == ("3" if where == "title" else "4"), at


@SCENE_RUNS
@pytest.mark.parametrize("run,value", [(("title", "fresh"), "off"), (("start", "fresh"), "off"), (("door", "on"), "on"), (("door", "off"), "off"),
                                       (("boss", "on"), "on"), (("boss", "off"), "off")])
def test_the_choice_is_saved_and_read_back(runs, run, value):
    _, saved, again = runs[run]
    assert re.findall(rf"^{re.escape(KEY)}\s*=\s*(\S+)", saved, re.M) == [value], saved
    assert switches(again, wall=False) == [("1", "0", "-") if value == "on" else ("0", "1", "-")]


@SCENE_RUNS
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
    assert [p for p in compared(on) if p >= at] == []
    assert [p for p in compared(off) if p < at] == []
    named = moments(off)
    torn = {named[p] for p, a in compared(off).items() if int(a["torn"]) > 0}
    for cd, first, last in SCENES[where]:
        assert any(n == cd and first <= k <= last for n, k in torn), (cd, first, last, sorted(torn))
    assert all(a["other"] == "0" for a in compared(off).values())


def test_a_wall_that_was_not_measured_is_no_answer(program, tmp_path):
    """The planted fault: no measurement while the GPU wraps. The title's run is red for it, and names the pass."""
    blind = play(program, tmp_path, [], 5, shadow="none", FLICK_WALL="blind")
    with pytest.raises(AssertionError, match=r"the wall was not measured: \['pass 1: wall=-1'"):
        switches(blind)


# Random play: seed: the pass where the random presses (tools/pc/walkgen.py) take over from the replay to the first boss: the first room, two later fights.
# Chosen so that each run is IN_PLAY passes in play and has torn shapes with the option off; the test checks both
RANDOM = {3: 1300, 2: 3980, 1: 7600}
RANDOM_PASSES, IN_PLAY = 9000, 3000
POKE = 8000, 8500       # the planted differences: passes after the start


def differs(seed, on, off):
    """Where the memory of two runs differs: for the RAM and for the scratchpad, the first pass and how many; "" if on no pass. The RAM leaves out the
    fourth words (+0x1C, +0x34) of the two position vectors of the 32 Pool_class60_records: 64 words the game never sets (wrap_probe.c, PADS)."""
    said = []
    end = RANDOM[seed] + RANDOM_PASSES      # the program stops at the top of the pass after it: that one has a RAM hash and no pads read
    for name, kind, key, want in (("RAM", "HASH", "ram", end + 1), ("scratchpad", "SCRATCH", "sum", end)):
        a, b = ({p: x[key] for p, x in passes(report, kind).items()} for report in (on, off))
        assert a.keys() == b.keys() and len(a) == want, (seed, name, len(a), len(b), want)
        found = [p for p in a if a[p] != b[p]]
        if found:
            said.append(f"seed {seed}: {name}: first differing pass {found[0]} ({len(found)} of {len(a)} differ)")
    return "; ".join(said)


def in_play(report, start):
    """The passes from `start` on in which Mega Man answers the buttons."""
    changes = [(int(a["pass"]), a["free"]) for a in lines(report, "AT")] + [(max(passes(report, "HASH")) + 1, "0")]
    return sum(max(0, end - max(p, start)) for (p, free), (end, _) in zip(changes, changes[1:]) if free == "1")


@pytest.fixture(scope="module")
def random_runs(program, tmp_path_factory):
    folder = tmp_path_factory.mktemp("random")

    def one(job):
        seed, side = job
        start = RANDOM[seed]
        presses = [f"pass:{p} {b}" for p, b in BOSS if p < start] + [f"pass:{p} {b},{hold}" for p, b, hold in walkgen.walk(seed, start, start + RANDOM_PASSES)]
        poke = {"FLICK_POKE": ",".join(str(start + p) for p in POKE)} if side == "poked" else {}
        return play(program, folder / f"{seed}-{side}", presses, start + RANDOM_PASSES, "off" if side == "off" else "on", FLICK_SCRATCH="1", **poke)

    jobs = [*[(seed, side) for seed in RANDOM for side in ("on", "off")], (1, "poked")]
    with ThreadPoolExecutor(WORKERS) as pool:
        return dict(zip(jobs, pool.map(one, jobs)))


@RANDOM_RUNS
@pytest.mark.parametrize("seed", RANDOM)
def test_random_play_is_the_same_on_and_off(random_runs, seed):
    """The definition: the same presses with the option on and off give the same memory on every pass, and the same picture but for the torn shapes."""
    on, off = random_runs[seed, "on"], random_runs[seed, "off"]
    played, torn = in_play(off, RANDOM[seed]), [p for p in compared(off) if p >= RANDOM[seed]]
    pads = sum(a["pads"] != b["pads"] for a, b in zip(lines(on, "HASH"), lines(off, "HASH")))
    print(f"seed {seed}: from pass {RANDOM[seed]}: {played} passes in play, {len(torn)} torn with the option off, first {torn[:1]}; the 64 words left out "
          f"differ on {pads} passes; {differs(seed, on, off) or 'the memory is the same on all %d passes' % len(lines(on, 'HASH'))}")
    assert switches(on, wall=False) == [("1", "0", "-")] and switches(off, wall=False) == [("0", "1", "-")]     # the presses never reach the row
    assert differs(seed, on, off) == ""
    assert compared(on) == {} and all(a["other"] == "0" for a in compared(off).values())
    assert lines(on, "END")[0]["second"] == lines(off, "END")[0]["second"]
    assert played >= IN_PLAY and torn, (played, torn)


@RANDOM_RUNS
def test_one_changed_byte_is_seen_in_random_play(random_runs):
    """The planted differences: one byte of the RAM for one pass, one of the scratchpad for another."""
    ram, scratch = (RANDOM[1] + p for p in POKE)
    said = differs(1, random_runs[1, "poked"], random_runs[1, "off"])
    print(said)
    total = RANDOM[1] + RANDOM_PASSES
    assert said == (f"seed 1: RAM: first differing pass {ram} (1 of {total + 1} differ); "
                    f"seed 1: scratchpad: first differing pass {scratch} (1 of {total} differ)")


if __name__ == "__main__":      # FOLDER PASS...: does the replay still beat the first boss with the visit at this pass?
    folder = Path(sys.argv[1]).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    program, steps = build(folder), steps_up(shown(page_rows(folder)))

    def survey(at):
        alone = play(program, folder / f"visit{at}", boss_presses(at, 90000, steps), at + 700, shadow="none")
        states = [(int(a["pass"]), a["main"], a["free"]) for a in lines(alone, "AT") if int(a["pass"]) >= at]
        shut = next((p for p, main, _ in states if main == "4"), None)
        back = next((p for p, main, free in states if shut and p > shut and main == "3" and free == "1"), None)
        if back is None:
            return f"== {at}: the visit does not end: {states}"
        shift = back - shut
        report = play(program, folder / f"boss{at}", boss_presses(at, shift, steps), 14700 + shift, shadow="none")
        rest = [line for line in report.read_text().splitlines() if re.match("AT|LOAD|SUM|END", line) and int((re.search(r"pass=(\d+)", line) or [0, at])[1]) >= at]
        return "\n".join([f"== {at}: shut {shut}, back {back}", *rest])

    with ThreadPoolExecutor(8) as pool:
        print("\n".join(pool.map(survey, map(int, sys.argv[2:]))))


# --- The running jump in Cardon Forest (m7-firstplay20a, F11: "the whole picture strobes, about nine steps with every other picture only ground") ---
# Continue from the save at the support car (the release check's own card, made by the game), strafe right, run forward and jump while running.
JUMP_SPAM = 45, 3600         # Cross every so many passes after the title's Continue, for so long at most: the card screens and "Load?" take them
JUMP_WALK = [(60, "RIGHT,60"), (120, "UP,60"), (180, "UP+CROSS,10"), (190, "UP,25")]     # passes after he first answers the buttons
JUMP_FROM, JUMP_TO, JUMP_END = 180, 260, 300        # the jump: the passes the flash is looked for in, and the run's last
JUMP_FOREST = "3"            # the stage of the support car's save (config/release_milestones.yaml, support-card)


@pytest.fixture(scope="module")
def forest_card(tmp_path_factory):
    """The card a player has at the support car in Cardon Forest: the release check's entry `support-card`, replayed by the game itself."""
    doc, _ = release_check.load(charged=True)
    options = SimpleNamespace(program=BUILD / "pc_game", jobs=2, timeout=2400, cue=None, chd=None, cd_timing="cpu", stage_setup_charge=True,
                              exe=release_check.story_card.MAIN_EXE)
    made = []
    entry = next(e for e in doc["milestones"] if e["id"] == "support-card")
    assert entry.get("start", "new_game") == "new_game"
    assert release_check.run_local({**doc, "milestones": [entry]}, options, made) == 0
    card = release_check.left_card(entry, release_check.data_root(options.program) / f"build/pc/cards/release-{made[0].name}-support-card.mcd")
    kept = tmp_path_factory.mktemp("card") / "support.mcd"
    shutil.copy(card, kept)
    return kept


def player(game, folder, card, presses, frames, saved):
    """One run as a player starts the program: --play, their own card, and a settings file only if `saved` is not None (then its one line)."""
    config = settings(folder)
    if saved is not None:
        config.parent.mkdir(parents=True)
        config.write_text(f"[options]\n{KEY}={saved}\n")
    else:
        folder.mkdir(parents=True, exist_ok=True)
    shutil.copy(card, folder / "card.mcd")
    script, report = folder / "presses", folder / "report"
    script.write_text("\n".join(presses) + "\n")
    env = {**os.environ, "HOME": str(folder), "XDG_CONFIG_HOME": str(folder / "config"), "XDG_DATA_HOME": str(folder / "data"),
           "WRAP_OUT": str(report), "WRAP_HASH": "1", "WRAP_SHADOW": "on"}
    p = subprocess.run([str(game), "--play", "--headless", "--no-launcher", "--chd", str(DISC), "--card1", str(folder / "card.mcd"), "--no-audio",
                        "--press-file", str(script), "--frames", str(frames)], cwd=ROOT, env=env, capture_output=True, text=True, timeout=3000)
    assert p.returncode == 0, (p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return report


def way_in(report):
    """From a run that only pressed its way through Continue: (the pass he first answers the buttons in, in the forest; that run's states as text)."""
    rows = lines(report, "AT")
    told = "; ".join(f"{a['pass']}: main={a['main']} stage={a['stage']} area={a['area']} title={a['title']} free={a['free']}" for a in rows)
    free = [int(a["pass"]) for a in rows if a["free"] == "1"]
    assert free, f"Continue never reached play: {told}"
    first = next(a for a in rows if int(a["pass"]) == free[0])
    assert first["stage"] == JUMP_FOREST, f"not the forest: {told}"
    return free[0], told


@pytest.fixture(scope="module")
def jump(program, forest_card, tmp_path_factory):
    """The same presses three times: no settings file (a player's first start), Off saved, On saved. The way through the title and the card screens
    is found by a run that only presses: START, down to Continue, then Cross until he stands in the forest."""
    folder = tmp_path_factory.mktemp("jump")
    step, most = JUMP_SPAM
    title = ["cd:9+400 START", "cd:9+480 DOWN,4", "cd:9+560 CROSS"]
    found = player(program, folder / "way", forest_card, [*title, *[f"cd:9+{640 + step * i} CROSS" for i in range(most // step)]], 9000, None)
    free, told = way_in(found)
    loaded = {int(a["cd"]): int(a["pass"]) for a in lines(found, "LOAD")}
    assert 9 in loaded, loaded
    start = loaded[9] - 1        # cd:9+K is pass start + K
    crosses = [f"cd:9+{640 + step * i} CROSS" for i in range(most // step) if start + 640 + step * i + 8 < free]
    presses = [*title, *crosses, *[f"pass:{free + p} {b}" for p, b in JUMP_WALK]]

    def one(saved):
        home = folder / str(saved)
        report = player(program, home, forest_card, presses, free + JUMP_END, saved)
        config = settings(home)
        return report, config.read_text() if config.is_file() else None

    with ThreadPoolExecutor(WORKERS) as pool:
        return free, told, dict(zip((None, "off", "on"), pool.map(one, (None, "off", "on"))))


JUMP_RUNS = pytest.mark.xdist_group("fix_flicker_jump")


@JUMP_RUNS
def test_the_forest_jump_flashes_for_no_player_who_did_not_choose(jump):
    """No settings file, the original renderer, no option given: the table says on from the first pass to the last, the game's GPU never wraps, and no
    pass of the whole run is torn, the jump's least of all. The program wrote no word of the option."""
    free, told, runs = jump
    report, saved = runs[None]
    assert switches(report, wall=False) == [("1", "0", "-")]
    assert way_in(report)[0] == free, told
    assert compared(report) == {}
    assert len(passes(report, "HASH")) == free + JUMP_END + 1
    assert saved is None or KEY not in saved
    assert runs["on"][1].count(f"{KEY}=on\n") == 1 and switches(runs["on"][0], wall=False) == [("1", "0", "-")] and compared(runs["on"][0]) == {}


@JUMP_RUNS
def test_the_forest_jump_flashes_with_off_chosen_and_off_stays(jump):
    """Off saved: it is off in every pass and still in the file after the run; the flash is there, in the jump and nowhere before he moved, on passes
    that are torn all across; and nothing else differs from the player's run: the game's memory on every pass, and what the second GPU drew."""
    free, told, runs = jump
    (on, _), (off, saved) = runs[None], runs["off"]
    assert saved.count(f"{KEY}=off\n") == 1 and switches(off, wall=False) == [("0", "1", "-")]
    torn = {p - free: int(a["torn"]) for p, a in compared(off).items() if int(a["torn"]) > 0}
    print(f"the forest jump with Fix flicker off: free at pass {free}; torn pixels by pass after it: {torn}")
    in_jump = [p for p in torn if JUMP_FROM <= p <= JUMP_TO]
    assert len(in_jump) >= 4, (torn, told)
    assert not [p for p in torn if p < JUMP_WALK[0][0]], torn
    assert max(torn[p] for p in in_jump) >= 320 * 240 // 4, torn        # a flash, not a sliver: a quarter of the picture at least
    assert all(a["other"] == "0" for a in compared(off).values())
    ram = [[a["ram"] for _, a in sorted(passes(report, "HASH").items())] for report in (on, off)]
    assert len(ram[0]) == len(ram[1]) and next((i for i, (a, b) in enumerate(zip(*ram)) if a != b), None) is None
    assert lines(on, "END")[0]["second"] == lines(off, "END")[0]["second"]


def test_a_run_that_never_reached_the_forest_is_no_answer(tmp_path):
    """The planted faults of the way in: a run still at the title, and one that came to play in another stage."""
    for free, stage, what in (("0", "3", "Continue never reached play"), ("1", "0", "not the forest")):
        (tmp_path / "report").write_text(f"AT pass=7 main=1 stage={stage} area=0 title=2 free={free}\n")
        with pytest.raises(AssertionError, match=what):
            way_in(tmp_path / "report")
    (tmp_path / "report").write_text("AT pass=7 main=1 stage=0 area=0 title=2 free=0\nAT pass=90 main=3 stage=3 area=1 title=0 free=1\n")
    assert way_in(tmp_path / "report")[0] == 90
