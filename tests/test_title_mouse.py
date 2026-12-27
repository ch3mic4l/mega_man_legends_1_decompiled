"""Who has the mouse in the running game (docs/design-2.0/controls.md, "The mouse is taken only in play").

The rule, once for every pass of every run (`broken`): the mouse is taken only with control scheme 2.0, with the focus, with no menu up, not on the
title, and after the player has had Mega Man in hand since the title; and in a pass in which he has him, after three such passes in a row, it is
taken (the opening's last three passes before the first room's load have him so, and the game does not read the pad for him there). The window's own
relative mode says the same as the input layer, and a free mouse has its pointer. The facts come from the player's `mouse` lines
(tests/pc_options_live.c), which reads the title and the hand from the game's memory, not from the program that is judged.

Two definitions are tried against twins, on every pass (`same`): what the mouse is moved while it is free changes nothing in the game's memory or
picture, so the camera cannot jump when it is taken; and the program before this rule (LIVE_STEER=always: the screen alone decides) computes the same
game from the same input, in both schemes, with a controller, with clicks and the wheel, by fixed scripts and by random ones.
The exceptions, named: that the mouse moved at all shows its button names, free or not, as before (src/pc/sdl/pad_sdl.c, the last device), so the
first twin moves it by one count where the other moves it far; and what the mouse is moved where the old program had it and this one has not (the
title's intro, and from the title menu's last passes to the first pass with Mega Man in hand) reaches nobody now, where the old program kept
"the look comes from the mouse" from it and so drew the aim mark in play before the mouse was moved there. The second twin's scripts move it
where both agree (`*same`).

Without the focus a player's game stands still (Pause in background). What the scripts prove of a game that RUNS without it (the mouse is free, and what it
did meanwhile turns nothing) they prove with that option off, by name (AWAKE). With it on, one more definition (`left`): the same input with the window
left and come back to by real time, wherever nothing is held down, is the same game on every pass as without leaving it.
Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
import random
import re

import pytest

from test_options_live import DUMMY, WORKERS, away, ok, play, pytestmark, went_on     # noqa: F401  (without the game it skips here too; it puts tools/pc on the path)
import gpu_run
import test_menu_keys_live as keys

FIELDS = ("pass", "captured", "rel", "cursor", "scheme", "focus", "owner", "title", "had", "run", "play", "main", "tstate", "tsub", "scene")
TRIANGLE = {"1.0": "S", "2.0": "E"}
# MML_MOUSE_MOVE and MML_MOUSE_SEED give a second job other directions, speeds and random orders than the gate's.
MOVE = "*free:" + os.environ.get("MML_MOUSE_MOVE", "400,-300")       # only while the window has the mouse free (the player's word)
SAME = MOVE.replace("free", "same")                                    # only where the program before the rule has it or has it not as this one
SEED = int(os.environ.get("MML_MOUSE_SEED", "0"))

AWAKE = ("--option", "game.pause_background=off")      # the game runs without the focus: these scripts count its passes there

# A new player's first minutes: nothing chosen but AWAKE, so scheme 2.0. A mark after each step, and what the mouse is there.
FIRST = ("?start .20 =press title~Return .30 =menu S S .10 Space ?options .30 =options 2 .20 =controls E ?title .30 =menu2 W W .10 "
         "Return ?game =load scene~Space .60 =scene Return .30 =prompt Space:120 .10 =after free~Space ?hand .4 =hand text~W @8~F:400 .30 D .10 Space "
         f"play~D,Space .20 =play *look:100,0 .3 =looked {SAME} .3 menu~Return .20 =start play~Return .30 =back *blur .5 =blur *focus .5 =focus "
         "*pad .20 =pad *stick:20000,0 .10 =stick *stick:0,0 .10 *unplug .20 =unplugged")
# The shortest path from the title through the opening to Mega Man in hand (for the `never` and `late` planted faults).
TO_HAND = "?start .20 title~Return .30 Return ?game scene~Space .60 Return .30 Space:120 .10 free~Space ?hand .10"
FIRST_TAKEN = {"hand", "play", "looked", "back", "focus", "pad", "stick", "unplugged"}
FIRST_FREE = {"press", "menu", "options", "controls", "menu2", "load", "scene", "prompt", "after", "start", "blur"}


# Under pytest-xdist each worker runs one pc_game at a time so N workers never oversubscribe the host; single-worker pytest uses WORKERS.
INNER_WORKERS = 1 if os.environ.get("PYTEST_XDIST_WORKER") else WORKERS


def _run_jobs(fn, items):
    items = list(items)
    if len(items) > 1 and INNER_WORKERS > 1:
        with ThreadPoolExecutor(min(INNER_WORKERS, len(items))) as pool:
            return list(pool.map(fn, items))
    return [fn(item) for item in items]


class _Cache(dict):
    """Module-scoped cache of real-game runs. Single-worker pytest prefetches every key the requested tests need in parallel;
    under pytest-xdist each worker runs only the keys its own tests ask for, never duplicating the whole module."""
    def __init__(self, loader):
        super().__init__()
        self._loader = loader

    def __missing__(self, key):
        self[key] = self._loader(key)
        return self[key]

    def prefetch(self, keys_wanted):
        todo = [k for k in dict.fromkeys(keys_wanted) if k not in self]
        if todo:
            self.update(zip(todo, _run_jobs(self._loader, todo)))
        return self


@pytest.fixture(scope="module")
def runs(tmp_path_factory):
    return keys.Runs(tmp_path_factory.mktemp("mouse"))


def mouse(run):
    """The `mouse` lines of a run that came to its end. One that has none, or a line this cannot read, is no clean run."""
    return traced(ok(run).text)


def traced(text):
    lines = [line for line in text.splitlines() if line.startswith("mouse ")]
    assert lines, "the run has no `mouse` line"
    got = [{k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", line)} for line in lines]
    for line, fields in zip(lines, got):
        assert tuple(fields) == FIELDS, f"unparsed: {line}"
    assert got[0]["pass"] == 1, f"the first pass is not there: {lines[0]}"
    assert [g["pass"] for g in got] == sorted({g["pass"] for g in got}), "passes out of order"
    return got


def broken(run):
    """(pass, what, the line) of the first pass that breaks the rule, or None."""
    for line in mouse(run):
        two, focus, menu, taken = line["scheme"] == 1, line["focus"] == 1, line["owner"] == 2, line["rel"] == 1
        if line["rel"] not in (0, 1):
            what = "no window to ask"
        elif line["captured"] != line["rel"]:
            what = "the input layer and the window disagree"
        elif not taken and line["cursor"] != 1:
            what = "free without a pointer"
        elif taken and not (two and focus and not menu and not line["title"] and line["had"]):
            what = "taken where it steers nothing"
        elif not taken and two and focus and not menu and line["run"] == 3 and line["play"]:
            what = "free in play"
        else:
            continue
        return line["pass"], what, line
    return None


def at(run, mark):
    """Who has the mouse at a mark: the window's relative mode on that pass."""
    there = int(run.marks[mark]["pass"])
    line = [m for m in mouse(run) if m["pass"] <= there][-1]
    assert str(line["captured"]) == run.marks[mark]["captured"], (mark, line, run.marks[mark]["captured"])
    return line["rel"]


def same(a, b):
    """The first pass on which two runs differ in the game's memory or its picture, or None. Both have every pass (keys.passes)."""
    a, b = keys.passes(a), keys.passes(b)
    if len(a) != len(b):
        return "passes", len(a), len(b)
    return next(((x, y) for x, y in zip(a, b) if x != y), None)


def first(game, home, script=FIRST, fault=None, twin=False, options=(), driver=DUMMY):
    more = {**({"LIVE_STEER": fault} if fault else {}), **({"LIVE_TWIN": "1"} if twin else {})}
    return play(game, home, script, *options, new=True, more=more, driver=driver)


VULKAN = ("--renderer", "vulkan", "--scale", "2")
WINDOWED = ("--window", *VULKAN)      # what gpu_run.py is told: the player's mode (--play) opens a window as --window does, and names its device


def vulkan():
    """The 2.0 renderer showing its own picture: without a card as tests/test_options_live.py test_title_picture opens it (SDL's offscreen driver);
    in a card run (tools/pc/gpu_run.py --window-manager) a real window on the hidden screen, whose mouse the window system itself takes and frees."""
    return gpu_run.child_env({**DUMMY, "SDL_VIDEO_DRIVER": "offscreen", "MML_VK_PRESENT": "1"}, WINDOWED), VULKAN


@pytest.mark.parametrize("renderer", ["original", "vulkan"] if os.environ.get("MML_VK_TEST") == "1" else ["original"])
def test_a_new_player_keeps_the_mouse_until_mega_man_is_in_hand(runs, twins, tmp_path, renderer):
    if renderer == "vulkan":
        driver, options = vulkan()
        run = first(runs.game, tmp_path, options=(*options, *AWAKE), driver=driver)
    else:
        run = twins["first-2.0", None]
    assert broken(run) is None, broken(run)
    got = {name: at(run, name) for name in FIRST_TAKEN | FIRST_FREE}
    assert {n for n, taken in got.items() if taken} == FIRST_TAKEN, got
    assert run.marks["press"]["options"][7] == "1" and run.marks["looked"]["yaw"] != run.marks["play"]["yaw"]
    lines = mouse(run)
    assert any(m["tstate"] == 0 and m["main"] == 3 for m in lines), "the title's intro was not seen"
    taken = next(m for m in lines if m["rel"])
    assert taken["run"] in (1, 2) and taken["play"], f"not taken at once: {taken}"       # the pass after the first that read the pad for him
    if renderer == "vulkan":
        assert "renderer=vulkan (" in run.errors and "falling back" not in run.errors and "using the" not in run.errors, run.errors[-600:]
        refused = gpu_run.check_run(run.text + "\n" + run.errors, WINDOWED, "title mouse: a new player's first minutes")
        assert refused is None, refused
        print("CARD", os.environ.get(gpu_run.CARD), [line for line in run.errors.splitlines() if "renderer=" in line])


@pytest.fixture(scope="module")
def hand_faults(runs, request):
    """Shortened `TO_HAND` runs for `never` and `late`, prefetched in parallel when single-worker."""
    cache = _Cache(lambda fault: first(runs.game, runs.folder / f"fault-{fault}", TO_HAND, fault=fault))
    if not hasattr(request.config, "workerinput"):
        wanted = [item.callspec.params["fault"] for item in request.session.items
                  if "hand_faults" in item.fixturenames and item.callspec.params.get("fault") in ("never", "late")]
        cache.prefetch(wanted)
    return cache


@pytest.mark.parametrize("fault,what", [("always", "taken where it steers nothing"), ("never", "free in play"), ("late", "free in play")])
def test_the_rule_tells_a_program_that_takes_it_too_early_late_or_never(twins, hand_faults, fault, what):
    """Planted: the program before this rule, which has the mouse from the title's intro on, one that never takes it, and one that takes it four
    passes late (the nearest the rule must still refuse: three passes in hand without it are the opening's own)."""
    run = twins["first-2.0", "always"] if fault == "always" else hand_faults[fault]
    found = broken(run)
    assert found is not None and found[1] == what, found
    if fault == "late":
        assert found[2]["run"] == 3 and found[2]["main"] == 3, found
    if fault == "always":
        assert found[2]["title"] == 1 and found[2]["tstate"] == 0, found       # in the intro, before PRESS START


def test_the_title_s_demo_plays_with_the_mouse_free(runs, tmp_path):
    """Nobody presses anything: PRESS START gives way to the title's other stage, its demo, and comes back, and the mouse stays the player's own.
    *hold:20 shortens only the two 900-frame idle PRESS START countdowns (Title_step_scene_hold sub 3); the fade, stage toggle, attract demo and return stay real."""
    run, old = _run_jobs(
        lambda job: first(runs.game, tmp_path / job[0], job[1], fault=job[2]),
        [("new", "?front ?hold =press *hold:20 ?demo ?hold .20 =demo *free:300,0 .10 =moved *hold:20 ?front .20 =again", None),
         ("old", "?front ?hold =press *hold:20 ?demo ?hold .20 =demo *hold:20 ?front .20 =again", "always")],
    )
    assert broken(run) is None, broken(run)
    assert [at(run, name) for name in ("press", "demo", "moved", "again")] == [0, 0, 0, 0]
    assert run.marks["demo"]["title"] == "2" and run.marks["demo"]["stage"] != run.marks["press"]["stage"] == run.marks["again"]["stage"]
    assert int(run.marks["press"]["pass"]) < int(run.marks["demo"]["pass"]) < int(run.marks["again"]["pass"])
    found = broken(old)
    assert found is not None and found[1] == "taken where it steers nothing", found
    assert any(m["rel"] == 1 and int(old.marks["press"]["pass"]) < m["pass"] < int(old.marks["again"]["pass"]) for m in mouse(old)), "the old program between the two stages"


HOLD_GUARD_CASES = {
    "bound": "?hold =at *hold:900 =high *hold:1 =low",
    "zero": "?hold =at *hold:0",
    "neg": "?hold =at *hold:-1",
    "above": "?hold =at *hold:901",
    "empty": "?hold =at *hold:",
    "malformed": "?hold =at *hold:20x",
    "bad_sub": "?start =at *hold:20",
    "bad_state": "?start .20 title~Return .30 =at *hold:20",
    "boot": "*hold:20",
}


@pytest.fixture(scope="module")
def hold_guards(runs, request):
    """Isolated *hold:N guard runs; prefetched in parallel when single-worker, lazy per worker under xdist."""
    cache = _Cache(lambda name: first(runs.game, runs.folder / f"hold-{name}", HOLD_GUARD_CASES[name]))
    if not hasattr(request.config, "workerinput"):
        wanted = [item.callspec.params["case"] for item in request.session.items
                  if "hold_guards" in item.fixturenames and "case" in getattr(item, "callspec", None).params]
        cache.prefetch(wanted)
    return cache


@pytest.mark.parametrize("case", list(HOLD_GUARD_CASES))
def test_hold_helper_guards(hold_guards, case):
    """Each guard of *hold:N in tests/pc_options_live.c isolated on its own:
    - upper and lower bounds (900, 1) accepted in ?hold (state 2, sub 3)
    - n < 1 (0, -1) and n > 900 (901) refused while really in ?hold
    - empty (*hold:) and malformed (*hold:20x, valid numeric prefix) refused while really in ?hold
    - sub != 3 refused with valid number while state == 2 (?start)
    - state != 2 refused with valid number while sub == 3 (?title) and at boot (pass 1)."""
    run = hold_guards[case]
    if case == "bound":
        ok(run)
        assert run.marks["at"]["title"] == "2" and run.marks["at"]["title_sub"] == "3"
        assert "high" in run.marks and "low" in run.marks
    elif case in ("zero", "neg", "above", "empty", "malformed"):
        assert run.code == 8, (case, run.code)
        assert run.marks["at"]["title"] == "2" and run.marks["at"]["title_sub"] == "3", (case, run.marks.get("at"))
    elif case == "bad_sub":
        assert run.code == 8
        assert run.marks["at"]["title"] == "2" and run.marks["at"]["title_sub"] != "3", run.marks.get("at")
    elif case == "bad_state":
        assert run.code == 8
        assert run.marks["at"]["title"] != "2" and run.marks["at"]["title_sub"] == "3", run.marks.get("at")
    elif case == "boot":
        assert run.code == 8
    else:
        raise AssertionError(f"unexpected case: {case}")


# Moved wherever it is free: PRESS START, the menu, Options, the load, the opening scene, its prompt, each pass around the first one with Mega Man
# in hand (ninety passes from the opening's end: its last three, the first room's load, his first there), START, and without the focus.
# The twin moves it by one count at the same passes (moved at all, it shows the mouse's button names: the named exception).
MOVED = (f"?start .20 {MOVE} .5 title~Return .30 {MOVE} .5 S S .10 Space ?options .30 {MOVE} .5 E ?title .30 W W .10 Return ?game {MOVE} .5 "
         f"scene~Space .60 {MOVE} .5 Return .30 {MOVE} .5 Space:120 .10 {MOVE} free~Space " + f"{MOVE} " * 90 +
         f"?hand .20 =turned menu~Return .20 {MOVE} .5 play~Return " + f"{MOVE} " * 6 + f".20 *blur .5 {MOVE} .5 *focus " + f"{MOVE} " * 6 +
         ".20 =still *look:100,0 .3 =looked")


def test_what_the_mouse_did_while_free_turns_nothing_when_it_is_taken(runs, tmp_path):
    """The definition: the same play with the mouse moved far while it is free, and moved by one count, is the same game on every pass."""
    moved, still, kept = _run_jobs(
        lambda job: first(runs.game, tmp_path / job[0], job[1], fault=job[2], twin=True, options=AWAKE),
        [("moved", MOVED, None), ("still", MOVED.replace(MOVE, "*free:1,0"), None), ("kept", MOVED, "keep")],
    )
    assert broken(moved) is None, broken(moved)
    assert same(moved, still) is None, same(moved, still)
    assert at(moved, "turned") == at(moved, "still") == 1 and moved.marks["looked"]["yaw"] != moved.marks["still"]["yaw"]
    # planted: a program that keeps what was moved for the moment it takes the mouse
    assert same(kept, still) is not None and kept.marks["turned"]["yaw"] != still.marks["turned"]["yaw"]


# The player's real default: the window is left in play, in START and in play again; the mouse is moved far meanwhile.
AWAY = "*away:1500:" + MOVE.removeprefix("*free:")
LEFT = (TO_HAND + f" .10 =before {AWAY} =back .20 =still *look:100,0 .3 =looked .20 menu~Return .20 =start {AWAY} =start2 .20 play~Return .30 =again "
        f"{AWAY} =back2 .20 *look:-60,0 .3 =looked2")


def left(script):
    """The same input without leaving the window: *away takes two passes, as .1 does."""
    return re.sub(r"\*away:\S+", ".1", script)


def test_the_window_left_and_come_back_to(runs, tmp_path):
    """Pause in background as a new player has it: each time the focus is lost no pass is computed until it is back, by real time; the mouse is free
    meanwhile, is taken again in play and not in START, and what it did turns nothing: every pass is that of a player who never left."""
    on, never, kept, awake = _run_jobs(
        lambda job: first(runs.game, tmp_path / job[0], job[1], fault=job[2], twin=job[0] != "awake", options=job[3]),
        [("on", LEFT, None, ()), ("never", left(LEFT), None, ()), ("kept", LEFT, "keep", ()), ("awake", LEFT, None, AWAKE)])
    assert ok(on).marks["before"]["options"][12] == "1" and broken(on) is None, broken(on)
    print("AWAY", away(on))
    assert [went_on(a) for a in away(on)] == [None] * 3, away(on)
    assert {n: at(on, n) for n in ("before", "back", "still", "start", "start2", "again", "back2")} == dict(
        before=1, back=1, still=1, start=0, start2=0, again=1, back2=1)
    assert same(on, never) is None, same(on, never)
    assert on.marks["still"]["yaw"] == on.marks["before"]["yaw"] != on.marks["looked"]["yaw"] and on.marks["looked2"]["yaw"] != on.marks["back2"]["yaw"]
    # planted: a program that keeps what the mouse did meanwhile; a game that goes on; a return that came too early; a mouse that stayed taken
    assert same(kept, never) is not None and kept.marks["still"]["yaw"] != never.marks["still"]["yaw"]
    assert [went_on(a) for a in away(ok(awake))] == ["the game went on without the focus"] * 3, away(awake)
    line = away(on)[0]
    assert went_on({**line, "took": line["ms"] - 1}) == "the game went on before the focus was back"
    assert went_on({**line, "rel": 1}) == went_on({**line, "cursor": 0}) == "the mouse was not free without the focus"


def test_a_random_player_who_leaves_the_window(runs, tmp_path):
    """The same definition with random play from the first room on, the window left six times at random places for random times."""
    rnd = random.Random(41 + SEED)
    own = keys.OWN["2.0"]
    pool = [f"+{own[k]} .{rnd.randrange(3, 40)} -" for k in "UDLRUU"] + [own["C"], own["K"], "Mouse", "F", SAME, "*same:-55,20", f"Return .25 {SAME} .5 Return .25", ".9"]
    words = [rnd.choice(pool) for _ in range(50)]
    for _ in range(6):
        words.insert(rnd.randrange(len(words)), f".9 *away:{rnd.randrange(100, 1200)}:{rnd.randrange(-600, 601)},{rnd.randrange(-300, 301)}")
    script = "*questions " + keys.GAME.format(**own) + "?hand .10 " + " ".join(words) + " - .30"
    gone, never = _run_jobs(lambda job: first(runs.game, tmp_path / job[0], job[1], twin=True), [("gone", script), ("never", left(script))])
    assert broken(gone) is None, broken(gone)
    print("AWAY", away(gone))
    assert [went_on(a) for a in away(gone)] == [None] * 6, away(gone)
    assert same(gone, never) is None, same(gone, never)


def scripted(scheme, seed):
    """A random player at the title and beyond: the scheme's keys, clicks, the wheel, the mouse where it is free, the focus."""
    rnd = random.Random(seed)
    own = keys.OWN[scheme]
    pool = ([own[k] for k in "UDLRCK"] * 3 + [own["C"]] * 6 + ["Return"] * 3 + [TRIANGLE[scheme], "Mouse", "*mb:3:1 .3 *mb:3:0", "*wheel:1", "*wheel:-1", SAME,
            "*same:-37,11", "*blur .3 *focus", ".7", ".30"])
    return "*questions *returns ?start .20 " + " ".join(rnd.choice(pool) for _ in range(90)) + " - .30"


def played_in(scheme, seed):
    """The same from the first room on: he walks, turns by the mouse and fires meanwhile; START is opened and closed by plain presses (a text box
    may be up)."""
    rnd = random.Random(seed)
    own = keys.OWN[scheme]
    pool = ([f"+{own[k]} .{rnd.randrange(3, 40)} -" for k in "UDLRUU"] + [own["C"], own["K"], "Mouse", "F", "*wheel:1", SAME, SAME, "*same:-55,20", "*blur .3 *focus",
            f"Return .25 {SAME} .5 Return .25", ".9"])
    return "*questions *returns " + keys.GAME.format(**own) + "?hand .10 " + " ".join(rnd.choice(pool) for _ in range(60)) + " - .30"


TWINS = {
    "first-2.0": ("2.0", FIRST, AWAKE),
    "first-1.0": ("1.0", "?start .20 *look:50,50 title~Return .30 *mb:1:1 .4 *mb:1:0 ?game scene~Z .60 *look:90,0 Return .30 Z:120 .10 free~Z "
                         "*look:300,0 .5 text~Up @8~Z:400 .30 Right .10 Z play~Right,Z .20 *look:100,0 +Up .30 - *wheel:1 .20 menu~Return .20 play~Return .30", ()),
    "pad-2.0": ("2.0", "*pad ?start .20 title~Return .30 Return ?game scene~Z .60 Return .30 Z:120 .10 free~Z .10 *stick:20000,-9000 .20 *stick:0,0 "
                       "text~Up @8~Z:400 .30 play~Right,Z +Up .30 - .20 menu~Return .20 play~Return .30", ()),
    **{f"title-{scheme}-{11 + SEED}": (scheme, scripted(scheme, 11 + SEED), AWAKE) for scheme in keys.SCHEMES},
    **{f"play-{scheme}-{21 + SEED}": (scheme, played_in(scheme, 21 + SEED), ("--option", "game.skip_cutscenes=on", *AWAKE)) for scheme in keys.SCHEMES},
}


@pytest.fixture(scope="module")
def twins(runs, request):
    """Each script by the program and by the program before the rule, side by side.
    A worker of `pytest -n` runs only the twins its own tests ask for, never every twin in the file."""
    def one(job):
        name, fault = job
        scheme, text, options = TWINS[name]
        if name == "first-2.0":
            return first(runs.game, runs.folder / f"{name}-{fault}", text, fault=fault, twin=True, options=options)
        return runs(f"{name}-{fault}", text, scheme, *options, card=False, more={"LIVE_STEER": fault} if fault else None)

    cache = _Cache(one)
    if not hasattr(request.config, "workerinput"):
        wanted = []
        for item in request.session.items:
            if "twins" not in item.fixturenames:
                continue
            params = getattr(item, "callspec", None)
            p = params.params if params else {}
            if "name" in p:
                wanted.extend([(p["name"], None), (p["name"], "always")])
            elif p.get("renderer") == "original":
                wanted.append(("first-2.0", None))
            elif p.get("fault") == "always":
                wanted.append(("first-2.0", "always"))
        cache.prefetch(wanted)
    return cache


@pytest.mark.parametrize("name", list(TWINS))
def test_the_game_computes_what_it_did_before(twins, name):
    """Nothing changes in what the game computes: the first differing pass of the two programs is printed. The rule holds in the new one's run."""
    twins.prefetch([(name, None), (name, "always")])
    new, old = twins[name, None], twins[name, "always"]
    assert broken(new) is None, broken(new)
    assert same(new, old) is None, same(new, old)
    if TWINS[name][0] == "1.0":
        assert all(m["rel"] == 0 for m in mouse(new)) and all(m["rel"] == 0 for m in mouse(old))        # 1.0 never took it, and does not now


def test_a_twin_that_computes_something_else_is_told(runs, menus):
    """Planted: one press more in one of two runs."""
    a = menus["title", "2.0", None]
    mutated = tour_script("title", "2.0").replace("?start .60 ", "?start .20 Up .20 ", 1)
    assert mutated != tour_script("title", "2.0")
    b = runs("told-b", mutated, "2.0", card=True)
    assert same(a, a) is None and same(a, b) is not None
    # planted, in this run's own output: no line of the trace, a line with a field it does not know, the first pass gone, a pass twice
    text = ok(a).text
    head = next(line for line in text.splitlines() if line.startswith("mouse "))
    assert len(traced(text)) >= 2
    for bad, said in [("\n".join(line for line in text.splitlines() if not line.startswith("mouse ")), "no `mouse` line"),
                      (text.replace(head, head.replace(" rel=", " rle="), 1), "unparsed"),
                      (text.replace(head + "\n", "", 1), "the first pass is not there"),
                      (text + "\n" + head + "\n", "passes out of order")]:
        with pytest.raises(AssertionError, match=said):
            traced(bad)


# What is left of item 2: the scheme chosen on the title and in START, a loaded game, back to the title, Quit game.
def test_the_scheme_chosen_in_options(runs):
    """On the title 2.0 is put to 1.0 and back, then in START the same: the mouse is free in every menu, free in play with 1.0 and taken with 2.0."""
    text = ("?start .20 title~Return .30 S S .10 Space ?options .30 2 .20 Left .20 =t10 E ?title .30 =title10 Down Down .10 Z ?options .30 2 .20 Right .20 S ?title .30 "
            "=title20 W W .10 Return ?game scene~Space .60 Return .30 Space:120 .10 free~Space ?hand .20 =play20 menu~Return .20 W W W W .10 Space ?options .30 2 .20 Left "
            ".20 E ?menu .20 =start10 play~Return .30 =play10 menu~Return .20 Up Up Up Up .10 Z ?options .30 2 .20 Right .20 S ?menu .20 =start20 play~Return .30 =back20")
    run = runs("scheme", text, "2.0", "--option", "game.skip_cutscenes=on", card=False)
    assert broken(run) is None, broken(run)
    assert [run.marks[n]["options"][7] for n in ("t10", "title10", "title20", "play20", "play10", "back20")] == list("101101"), run.marks["t10"]["options"]       # t10: the row shows 1.0, the scheme changes as the page is left
    assert {n: at(run, n) for n in ("t10", "title10", "title20", "play20", "start10", "play10", "start20", "back20")} == dict(
        t10=0, title10=0, title20=0, play20=1, start10=0, play10=0, start20=0, back20=1)


def card_taken(lines):
    """The first line of Continue's card screen and of the load after it with the mouse taken, or None. The title's record outlives its task
    (Continue leaves the card screen at step 4 and stays there through play), so the screen and its load are the lines in state 5 before he was
    in hand. A run without a line of the screen itself is no answer."""
    card = [m for m in lines if m["tstate"] == 5 and not m["had"]]
    if not any(m["tsub"] != 4 for m in card):
        return "no pass of Continue's card screen"
    return next((m for m in card if m["rel"] != 0), None)


def test_a_loaded_game_the_way_back_to_the_title_and_quit_game(runs):
    """Continue: free through the card screen and the load, taken in the city. Start and Select together lead back to the title: free from its first
    pass. The Quit question frees it, No gives it back."""
    own = keys.OWN["2.0"]
    text = ("*question " + keys.CITY.format(**own) + ".10 =city menu~Return .20 W W .10 Space .65 =asked play~Return .30 =again "
            "Return+Right_Shift:70 ?reset =reset ?start .20 =press title~Return .30 =menu")
    run = runs("loaded", text, "2.0")
    assert broken(run) is None, broken(run)
    assert "question" in run.marks and run.marks["question"]["captured"] == "0" and "Quit the game?" in run.marks["question"]["overlay"]
    assert {n: at(run, n) for n in ("city", "asked", "again", "reset", "press", "menu")} == dict(city=1, asked=0, again=1, reset=0, press=0, menu=0)
    lines = mouse(run)
    assert card_taken(lines) is None, card_taken(lines)
    # planted: one line of this run's own card screen with the mouse taken, and a run that never came to the card screen
    at_card = next(i for i, m in enumerate(lines) if m["tstate"] == 5 and m["tsub"] != 4)
    assert card_taken(lines[:at_card] + [{**lines[at_card], "rel": 1}] + lines[at_card + 1:])["pass"] == lines[at_card]["pass"]
    assert card_taken([m for m in lines if m["tstate"] != 5]) == "no pass of Continue's card screen"
    print("CARD SCREEN", [(m["pass"], m["tsub"], m["had"], m["rel"]) for m in lines if m["tstate"] == 5][:12])


def over_taken(lines):
    """The first line of GAME OVER (the game's main state 9) with the mouse taken, or None. A run without a line of it is no answer."""
    over = [m for m in lines if m["main"] == 9]
    if not over:
        return "no pass of GAME OVER"
    return next((m for m in over if m["rel"] != 0), None)


def test_game_over_and_the_title_after_it(runs):
    """GAME OVER in the city: free from its first pass (no play there, as before the rule), free on the title it leads to, where the mouse may be
    moved, and taken again in the next game. The program before the rule computes the same."""
    own = keys.OWN["2.0"]
    city = keys.CITY.format(**own)
    text = city + f".10 =city *look:60,0 .3 *gameover ?main9 .30 =over {MOVE} .5 reset~Return =reset ?start .20 =press {MOVE} .5 " + city + ".10 =again"
    same_text = text.replace(MOVE, SAME)
    run, old, twin = _run_jobs(
        lambda job: runs(job[0], job[1], "2.0", more={"LIVE_STEER": job[2]} if job[2] else None),
        [("over-None", text, None), ("over-always", same_text, "always"), ("over-twin", same_text, None)],
    )
    assert broken(run) is None, broken(run)
    assert {n: at(run, n) for n in ("city", "over", "reset", "press", "again")} == dict(city=1, over=0, reset=0, press=0, again=1)
    assert int(run.marks["city"]["pass"]) < int(run.marks["over"]["pass"]) < int(run.marks["press"]["pass"]) < int(run.marks["again"]["pass"])
    lines = mouse(run)
    assert over_taken(lines) is None, over_taken(lines)
    # planted: one line of this run's own GAME OVER with the mouse taken, and a run without GAME OVER
    at_over = next(i for i, m in enumerate(lines) if m["main"] == 9)
    doctored = lines[:at_over] + [{**lines[at_over], "rel": 1}] + lines[at_over + 1:]
    assert over_taken(doctored)["pass"] == lines[at_over]["pass"]
    assert over_taken([m for m in lines if m["main"] != 9]) == "no pass of GAME OVER"
    print("GAME OVER", [(m["pass"], m["main"], m["tstate"], m["owner"], m["rel"]) for m in lines if int(run.marks["city"]["pass"]) <= m["pass"] <= int(run.marks["press"]["pass"])][:16])
    # the twin: the same presses, the mouse moved where both programs agree
    assert same(twin, old) is None, same(twin, old)
    print("GAME OVER old program:", broken(old))


def test_full_screen(runs):
    """F11 on the title and in play: the window is another one, whoever had the mouse has it."""
    text = "?start .20 F11 .30 =title F11 .30 " + keys.GAME.format(**keys.OWN["2.0"]) + "?hand .20 =play F11 .30 =full F11 .30 =window"
    run = runs("full", text, "2.0", "--option", "game.skip_cutscenes=on", card=False)
    assert broken(run) is None, broken(run)
    assert [at(run, n) for n in ("title", "play", "full", "window")] == [0, 1, 1, 1]
    assert run.marks["title"]["window"] != run.marks["play"]["window"] or "fullscreen" in run.text + run.errors, (run.marks["title"]["window"], run.marks["play"]["window"])


BEFORE_PLAY = {"press-start", "title", "title-continue", "title-option", "load-card", "load-file", "load-ask", "options-general", "options-controls",
               "options-graphics", "options-game", "bindings"}       # the title's own

# Every menu and text box of tests/test_menu_keys_live.py, grouped into four tours that visit all 27 menus in order, in both schemes,
# with arrows, clicks and wheel in each. Each menu's expected (owner, main) is checked at its mark so a missed transition fails closed.
MENU_STATE = {
    **{m: ("2", "3") for m in BEFORE_PLAY},
    "talk": ("1", "3"), "choice": ("1", "3"),
    "map": ("2", "8"), "car": ("2", "5"),
    "start": ("2", "4"), "start-items": ("2", "4"), "start-special": ("2", "4"), "start-parts": ("2", "4"),
    "start-weapons": ("2", "4"), "start-options": ("2", "4"), "start-save": ("2", "4"),
    "save-card": ("2", "6"), "save-file": ("2", "6"),
    "shop": ("1", "3"), "shop-list": ("1", "3"),
}

TOUR_MENUS = {
    "title": ("press-start", "title-option", "options-general", "options-controls", "bindings",
              "options-graphics", "options-game", "title-continue", "load-card", "load-file", "load-ask", "title"),
    "talk": ("talk", "choice"),
    "city": ("map", "start", "start-items", "start-special", "start-parts", "start-weapons", "start-options",
             "start-save", "save-card", "save-file", "car"),
    "shop": ("shop", "shop-list"),
}
OPTIONS_PAGE = {
    "options-general": ("0", "0"),
    "options-controls": ("1", "0"),
    "bindings": ("1", "1"),
    "options-graphics": ("2", "0"),
    "options-game": ("3", "0"),
    "start-options": ("1", "0"),
}
WHEEL_INPUTS = ("*wheel:1", "*wheel:-1")


def tour_menus_complete(tours=TOUR_MENUS, expected=keys.MENUS, states=MENU_STATE):
    """Fail closed if any menu of tests/test_menu_keys_live.py is missing, duplicated, or unknown in TOUR_MENUS."""
    seen = [m for names in tours.values() for m in names]
    assert len(seen) == len(set(seen)), f"duplicate menus in TOUR_MENUS: {seen}"
    assert set(seen) == set(expected), f"TOUR_MENUS mismatch: missing={sorted(set(expected) - set(seen))} extra={sorted(set(seen) - set(expected))}"
    assert set(states) == set(expected), f"MENU_STATE mismatch: {sorted(set(states) ^ set(expected))}"


def tour_segment_inputs(script_text, tour, menus=None):
    """Parse each =m_<menu> ... =e_<menu> segment from the tour script that pc_game actually runs.
    Fails closed on unclosed, duplicate, mismatched, missing, or extra segments."""
    segments = {}
    current = None
    for tok in script_text.split():
        if tok.startswith("=m_"):
            name = tok[3:]
            assert current is None, f"unclosed segment {current!r} before {tok!r} in tour {tour!r}"
            assert name not in segments, f"duplicate segment {name!r} in tour {tour!r}"
            current = name
            segments[current] = set()
        elif tok.startswith("=e_"):
            name = tok[3:]
            assert current == name, f"mismatched end mark {tok!r} (open: {current!r}) in tour {tour!r}"
            current = None
        elif current is not None:
            segments[current].add(tok)
    assert current is None, f"unclosed segment {current!r} at end of tour {tour!r}"
    if menus is not None:
        assert set(segments) == set(menus), f"segment marks mismatch in tour {tour!r}: {sorted(set(segments) ^ set(menus))}"
    return segments


def tour_inputs_complete(script_fn=None, tours=TOUR_MENUS, expected=keys.MENUS, schemes=keys.SCHEMES):
    """Build the expected (menu, input, scheme) set directly from keys.MENUS (plus wheel) and compare it with
    every marked segment =m_<menu> ... =e_<menu> delivered by script_fn. Fails closed naming missing triples."""
    if script_fn is None:
        script_fn = tour_script
    tour_menus_complete(tours=tours, expected=expected)
    missing = []
    for scheme in schemes:
        for tour, menus in tours.items():
            segs = tour_segment_inputs(script_fn(tour, scheme), tour, menus)
            for menu in menus:
                want = [keys.JUDGED[k] for k in expected[menu][1]] + list(WHEEL_INPUTS)
                got = segs[menu]
                for inp in want:
                    if inp not in got:
                        missing.append((menu, inp, scheme))
    assert not missing, "missing tour inputs (menu, input, scheme): " + ", ".join(
        f"({m}, {i}, {s})" for m, i, s in missing
    )


def tour_script(tour, scheme):
    """One tour visiting every menu in TOUR_MENUS[tour] with every input of keys.MENUS[menu][1] plus wheel.
    Each menu's tested inputs are bracketed by =m_<menu> ... =e_<menu>; where an input changes a setting or
    leaves a menu, the tour restores it or returns before the next stop."""
    fmt = {**keys.OWN[scheme], "T": TRIANGLE[scheme], "scheme": keys.SWITCH[scheme]}
    if tour == "title":
        body = (
            # press-start (UDLRC + wheel): Mouse enters title menu
            "?start .60 =m_press-start Up .20 Down .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_press-start ?title .60 "
            # title-option (C + wheel): Mouse opens Options (page 0 General)
            "{D} .20 {D} .20 =m_title-option *wheel:1 .10 *wheel:-1 .10 Mouse =e_title-option ?options .60 "
            # options-general (DURLC + wheel): Right/Left and Mouse/Left restore row 0
            "=m_options-general Down .20 Up .20 Right .20 Left .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_options-general Left .20 "
            # options-controls (DULRC + wheel): Down to row 1 (sensitivity, not scheme), Left/Right restore, Up to row 0, {U} to Key bindings, Mouse opens bindings
            "2 .20 =m_options-controls Down .20 Left .20 Right .20 Up .20 *wheel:1 .10 *wheel:-1 .10 {U} .20 Mouse =e_options-controls .30 "
            # bindings (DURLC + wheel): Mouse starts binding capture, Escape cancels capture, {T} returns to Controls
            "=m_bindings Down .20 Up .20 Right .20 Left .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_bindings Escape .20 {T} .30 "
            # options-graphics (DURLC + wheel): Down to row 1 (Renderer, restart-only), Right/Left and Mouse/Left restore, Up to row 0
            "2 .20 =m_options-graphics Down .20 Right .20 Left .20 Mouse .20 Left .20 Up .20 *wheel:1 .10 *wheel:-1 .10 =e_options-graphics "
            # options-game (DURLC + wheel): Right/Left and Mouse/Left restore row 0, {T} returns to title
            "2 .20 =m_options-game Down .20 Up .20 Right .20 Left .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_options-game Left .20 {T} ?title .60 "
            # title-continue (C + wheel): cursor returns on Option (row 2), {U} to Continue (row 1), Mouse opens load-card
            "{U} .20 =m_title-continue *wheel:1 .10 *wheel:-1 .10 Mouse =e_title-continue .120 "
            # load-card (DULRC + wheel): Mouse opens load-file
            "=m_load-card Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_load-card .900 "
            # load-file (DULRC + wheel): Mouse opens load-ask
            "=m_load-file Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_load-file .120 "
            # load-ask (UDRLC + wheel): Right moves from Yes to No so Mouse returns to load-file; {T} twice returns to title
            "=m_load-ask Up .20 Down .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_load-ask .60 {T} .60 {T} ?title .60 "
            # title (DULRC + wheel): {U} twice ensures row 0 (New Game); Mouse leaves title into New Game at end of tour
            "{U} .20 {U} .20 =m_title Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_title .60"
        )
    elif tour == "talk":
        body = (
            # talk (UDLRC + wheel): MASH is on, Mouse advances a line before @8~{C}:800 reaches choice
            keys.TALK + "=m_talk Up .20 Down .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_talk "
            # choice (RLUDC + wheel): Mouse confirms choice at end of tour
            "@8~{C}:800 .60 =m_choice Right .20 Left .20 Up .20 Down .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_choice .60"
        )
    elif tour == "city":
        body = (
            keys.CITY +
            # map (UDLRC + wheel): play~{T} closes map back to play
            "Right_Shift .90 =m_map Up .20 Down .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_map play~{T} .20 "
            # start (DULRC + wheel): Mouse on row 0 opens start-items
            "menu~Return .60 =m_start Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_start .60 "
            # start-items (DULRC + wheel): {T} returns to start
            "=m_start-items Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_start-items {T} .40 "
            # start-special (DULRC + wheel): {T} returns to start
            "{D} .20 Mouse .60 =m_start-special Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_start-special {T} .40 "
            # start-parts (DULRC + wheel): Mouse may open a sub-selection; play~{T} + menu~Return resets cleanly to start row 0
            "{D} .20 {D} .20 Mouse .60 =m_start-parts Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_start-parts play~{T} .20 menu~Return .60 "
            # start-weapons (DULRC + wheel): play~{T} + menu~Return resets cleanly to start row 0
            "{D} .20 {D} .20 {D} .20 Mouse .60 =m_start-weapons Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .20 =e_start-weapons play~{T} .20 menu~Return .60 "
            # start-options (DULRC + wheel): Down to row 1 (sensitivity), Left/Right restore, Up, {U} to Key bindings, Mouse opens bindings, {T} twice returns to START
            "{D} .20 {D} .20 {D} .20 {D} .20 Mouse ?options .60 2 .20 =m_start-options Down .20 Left .20 Right .20 Up .20 *wheel:1 .10 *wheel:-1 .10 {U} .20 Mouse =e_start-options .30 {T} .30 {T} ?menu .30 "
            # start-save (C + wheel): close/reopen START to reset row 0, move to Save (row 5), Mouse opens save-card
            "play~Return .30 menu~Return .60 {D} .20 {D} .20 {D} .20 {D} .20 {D} .20 =m_start-save *wheel:1 .10 *wheel:-1 .10 Mouse =e_start-save .120 "
            # save-card (DULRC + wheel): Mouse opens save-file
            "=m_save-card Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_save-card .900 "
            # save-file (DULRC + wheel): Mouse opens overwrite prompt; play~{T} cancels prompt and exits to play
            "=m_save-file Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse .60 =e_save-file play~{T} .20 "
            # car (DULRC + wheel): end of tour
            "*support .400 =m_car Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_car .60"
        )
    elif tour == "shop":
        body = (
            # shop (DULRC + wheel): Mouse enters Buy sub-menu
            keys.SHOP + "=m_shop Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_shop .150 "
            # shop-list (DULRC + wheel): end of tour
            "{D} .60 Mouse .150 =m_shop-list Down .20 Up .20 Left .20 Right .20 *wheel:1 .10 *wheel:-1 .10 Mouse =e_shop-list .60"
        )
    else:
        raise ValueError(f"unknown tour: {tour}")
    return body.format(**fmt)


@pytest.fixture(scope="module")
def menus(runs, request):
    """The four menu tours in both schemes, with their `always` twins. Under `pytest -n`, each worker runs only the tours its own tests ask for."""
    def one(job):
        tour, scheme, fault = job
        more = keys.MASH if tour == "talk" else ()
        return runs(f"tour-{tour}-{scheme}-{fault}", tour_script(tour, scheme), scheme, *more,
                    card=True, route=tour == "shop", more={"LIVE_STEER": fault} if fault else None)

    cache = _Cache(one)
    if not hasattr(request.config, "workerinput"):
        wanted = []
        for item in request.session.items:
            if "menus" not in item.fixturenames:
                continue
            params = getattr(item, "callspec", None)
            p = params.params if params else {}
            if "tour" in p and "scheme" in p:
                wanted.extend([(p["tour"], p["scheme"], None), (p["tour"], p["scheme"], "always")])
            else:
                wanted.append(("title", "2.0", None))
        cache.prefetch(wanted)
    return cache


@pytest.mark.parametrize("scheme", keys.SCHEMES)
@pytest.mark.parametrize("tour", list(TOUR_MENUS))
def test_every_menu_keeps_the_rule_and_its_clicks(menus, tour, scheme):
    tour_inputs_complete()
    menus.prefetch([(tour, scheme, None), (tour, scheme, "always")])
    new, old = menus[tour, scheme, None], menus[tour, scheme, "always"]
    assert broken(new) is None, broken(new)
    assert same(new, old) is None, same(new, old)
    lines = mouse(new)
    if scheme == "1.0" and tour != "shop":          # the shop's route sets the scheme at the counter
        assert all(m["rel"] == 0 for m in lines)
    for menu in TOUR_MENUS[tour]:
        mark, end_mark = f"m_{menu}", f"e_{menu}"
        assert mark in new.marks and end_mark in new.marks, f"missing marks for {menu} in tour {tour}"
        assert int(new.marks[mark]["pass"]) < int(new.marks[end_mark]["pass"]), (menu, new.marks[mark]["pass"], new.marks[end_mark]["pass"])
        got_state = (new.marks[mark]["owner"], new.marks[mark]["main"])
        assert got_state == MENU_STATE[menu], (menu, got_state, MENU_STATE[menu])
        if menu in OPTIONS_PAGE:
            got_page = (new.marks[mark]["page"], new.marks[mark]["sub"])
            assert got_page == OPTIONS_PAGE[menu], (menu, got_page, OPTIONS_PAGE[menu])
        print(f"MENU {menu} {scheme}: at its mark rel={at(new, mark)} owner={got_state[0]} main={got_state[1]}")
        if scheme == "2.0":       # a menu has it free; a text box in play leaves it taken, as before the rule
            assert at(new, mark) == (got_state[0] != "2" and got_state[1] == "3" and menu not in BEFORE_PLAY), (menu, new.marks[mark])


def test_tour_helpers_fail_closed():
    """Unit checks for TOUR_MENUS / input completeness, tour_script, and _Cache key identity (no real-game runs)."""
    tour_inputs_complete()
    # Planted: missing menu, duplicate menu, extra unknown menu, unknown tour name
    missing = {**TOUR_MENUS, "shop": ("shop",)}
    with pytest.raises(AssertionError, match="missing=\\['shop-list'\\]"):
        tour_menus_complete(missing)
    dup = {**TOUR_MENUS, "shop": ("shop", "shop-list", "shop")}
    with pytest.raises(AssertionError, match="duplicate"):
        tour_menus_complete(dup)
    extra = {**TOUR_MENUS, "shop": ("shop", "shop-list", "bogus")}
    with pytest.raises(AssertionError, match="extra=\\['bogus'\\]"):
        tour_menus_complete(extra)
    with pytest.raises(AssertionError, match="MENU_STATE mismatch"):
        tour_menus_complete(states={k: v for k, v in MENU_STATE.items() if k != "shop"})
    with pytest.raises(ValueError, match="unknown tour"):
        tour_script("bogus", "2.0")
    # Planted: removing one input from a tour segment fails closed naming (menu, input, scheme)
    def drop_left_general(tour, scheme):
        s = tour_script(tour, scheme)
        if tour == "title":
            old = "=m_options-general Down .20 Up .20 Right .20 Left .20"
            assert old in s
            s = s.replace(old, "=m_options-general Down .20 Up .20 Right .20", 1)
        return s

    with pytest.raises(AssertionError, match=r"\(options-general, Left, 1\.0\).*\(options-general, Left, 2\.0\)"):
        tour_inputs_complete(script_fn=drop_left_general)
    # Planted: removing a wheel input or an end mark fails closed
    def drop_shop_wheel(tour, scheme):
        s = tour_script(tour, scheme)
        return s.replace("*wheel:-1 .10 ", "", 1) if tour == "shop" else s

    with pytest.raises(AssertionError, match=r"\(shop, \*wheel:-1, 1\.0\)"):
        tour_inputs_complete(script_fn=drop_shop_wheel)
    with pytest.raises(AssertionError, match="unclosed segment"):
        tour_segment_inputs("=m_shop Down .20", "shop", ("shop",))
    with pytest.raises(AssertionError, match="mismatched end mark"):
        tour_segment_inputs("=m_shop Down .20 =e_other", "shop", ("shop",))
    # Planted: expected set is read from keys.MENUS (adding an input there immediately fails)
    wider_menus = {**keys.MENUS, "title-option": (keys.MENUS["title-option"][0], "LC", "LC")}
    with pytest.raises(AssertionError, match=r"\(title-option, Left, 1\.0\).*\(title-option, Left, 2\.0\)"):
        tour_inputs_complete(expected=wider_menus)
    assert _run_jobs(lambda x: x * 2, [1, 2, 3]) == [2, 4, 6]
    # _Cache identity: distinct keys never collide; repeated lookup reuses the same object
    calls = []
    cache = _Cache(lambda k: (calls.append(k), f"val-{k}")[1])
    cache.prefetch([("title", "1.0", None), ("title", "2.0", None), ("title", "2.0", "always"), ("talk", "2.0", None)])
    assert len(calls) == 4
    assert cache["title", "1.0", None] != cache["title", "2.0", None] != cache["title", "2.0", "always"] != cache["talk", "2.0", None]
    _ = cache["title", "2.0", None]
    assert len(calls) == 4
