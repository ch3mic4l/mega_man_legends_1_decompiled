"""A click and the four arrow keys in every menu and text box of the running game, in both control schemes (docs/playing.md).

What must hold, once for all of them: with the arrow keys instead of the scheme's own direction keys, and a left click instead of its Cross, the
same presses give the same game memory, picture and marks on every pass. The scheme's own keys are the witness, so nothing is expected from the code
that is judged. That a press does anything is shown by losing it on its way (LIVE_DROP): the picture then differs where the menu answers that key, by
the table below, and nowhere else. And in play nothing is new: random play with arrow keys thrown in is the same play without them.
tests/pc_options_live.c is the player. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import copy
import os
from pathlib import Path
import random
import re
import sys

import pytest

from test_options_live import WORKERS, build, ok, play, pytestmark     # noqa: F401  (without the game it skips here too)
from test_pc_overlay import ROOT

sys.path.insert(0, str(ROOT / "tools/pc"))

OWN = {"1.0": dict(U="Up", D="Down", L="Left", R="Right", C="Z", K="X"), "2.0": dict(U="W", D="S", L="A", R="D", C="Space", K="Left_Shift")}      # K: Circle, which talks
JUDGED = dict(U="Up", D="Down", L="Left", R="Right", C="Mouse")      # what stands for the same letters

TITLE = "?start .60 Return ?title .60 "
LOAD = TITLE + "{D} .20 {C} .120 "                                   # Continue: "Load from which card?"
CITY = LOAD + "{C} .900 {C} .120 {C} ?play .90 "
START = CITY + "menu~Return .60 "
SAVE = START + "{D} .20 {D} .20 {D} .20 {D} .20 {D} .20 "
GAME = TITLE + "{C} scene~{C} .60 Return .30 {C}:120 .10 ?free "
TALK = GAME + "text~{U} .60 "
PAGES = TITLE + "{D} .20 {D} .20 {C} ?options .60 "
BINDINGS = PAGES + "2 .20 {U} .20 {C} .30 "
# The route to the shop was recorded with 1.0's controls: played with them up to the counter, where START > Options sets the scheme. The keys on the
# way are the device's own events, which LIVE_DROP lets through.
ROUTE, COUNTER = ROOT / "config/pc_play_road_stage10_shop.press", 7490
SHOP = ".7440 menu~Return .60 " + "*key:Down:1 .3 *key:Down:0 .16 " * 4 + "Z ?options .60 2 .20 {scheme}S ?menu .30 play~Return .60 {U}:4 .8 {K} .180 "

# name: how to get there with the scheme's own keys; the presses; which of them the menu answers
MENUS = {
    "press-start": ("?start .60 ", "UDLRC", "UC"),                      # Up: the little robot that walks there turns round
    "title": (TITLE, "DULRC", "DUC"),
    "title-continue": (TITLE + "{D} .20 ", "C", "C"),
    "title-option": (TITLE + "{D} .20 {D} .20 ", "C", "C"),
    "load-card": (LOAD, "DULRC", "DUC"),
    "load-file": (LOAD + "{C} .900 ", "DULRC", "DUC"),
    "load-ask": (LOAD + "{C} .900 {C} .120 ", "UDRLC", "RLC"),
    "options-general": (PAGES, "DURLC", "DURLC"),
    "options-controls": (PAGES + "2 .20 ", "DULRC", "DULRC"),            # its first row starts at its last value
    "options-graphics": (PAGES + "2 .20 2 .20 ", "DURLC", "DURLC"),
    "options-game": (PAGES + "2 .20 2 .20 2 .20 ", "DURLC", "DURLC"),
    "bindings": (BINDINGS, "DURLC", "DURLC"),
    "talk": (TALK, "UDLRC", "C"),                                        # with Mash through text: without it these lines take no button
    "choice": (TALK + "@8~{C}:800 .60 ", "RLUDC", "RLC"),
    "start": (START, "DULRC", "DUC"),
    "start-items": (START + "{C} .60 ", "DULRC", "DULR"),
    "start-special": (START + "{D} .20 {C} .60 ", "DULRC", "DULR"),
    "start-parts": (START + "{D} .20 {D} .20 {C} .60 ", "DULRC", "DUC"),
    "start-weapons": (START + "{D} .20 {D} .20 {D} .20 {C} .60 ", "DULRC", "DUC"),
    "start-options": (START + "{D} .20 {D} .20 {D} .20 {D} .20 {C} ?options .60 2 .20 ", "DULRC", "DULRC"),
    "start-save": (SAVE, "C", "C"),
    "save-card": (SAVE + "{C} .120 ", "DULRC", "DUC"),
    "save-file": (SAVE + "{C} .120 {C} .900 ", "DULRC", "DUC"),
    "map": (CITY + "Right_Shift .90 ", "UDLRC", "LRC"),
    "car": (CITY + "*support .400 ", "DULRC", "DUC"),
    "shop": (SHOP, "DULRC", "DUC"),
    "shop-list": (SHOP + "{C} .150 {D} .60 {C} .150 ", "DULRC", "DUC"),
}
SCHEMES = ("1.0", "2.0")
SWITCH = {"1.0": "", "2.0": "*key:Right:1 .3 *key:Right:0 .16 "}
LEAVES = {"title"}        # its click starts the game
MASH = ("--option", "game.mash_text=on")
HOLD = 4                  # passes a press lasts


def script(menu, scheme, own, shots=False):
    """The menu's script: the scheme's own keys on the way there, then those or the judged ones, with a mark after each."""
    reach, presses, _ = MENUS[menu]
    keys = OWN[scheme] if own else JUDGED
    here = "=k !k " if shots else "=k "
    return reach.format(scheme=SWITCH[scheme], **OWN[scheme]) + here + " ".join(f"{keys[k]} .30 =k{k}{f' !k{k}' if shots else ''}" for k in presses) + " .60"


class Runs:
    """The runs of the two programs' one player, each in a home of its own."""
    def __init__(self, folder):
        import frame_card
        import redux_frame as rf

        moments = ROOT / "config/pc_scale_play_moments.yaml"
        spec = rf.load_cards(moments, None)["junk-shop"]
        self.folder, self.game = folder, build(folder)
        self.card = frame_card.ensure("junk-shop", spec, ROOT / "build/pc/pc_game")[0]
        self.route = folder / "shop.press"
        self.route.write_text("".join(line for line in ROUTE.read_text().splitlines(True) if not (m := re.match(r"pass:(\d+) ", line)) or int(m[1]) < COUNTER))

    def __call__(self, name, text, scheme, *options, lost=None, card=True, route=False, shots=None, defaults=False, more=None):
        args = ["--option", f"controls.scheme={'1.0' if route else scheme}", "--option", "controls.button_pictures=shapes", "--option", "game.save_anywhere=on", *options]
        if card:
            args += ["--card1", str(self.card), "--card1-scratch"]
        if route:                                       # beside a window only the recorder takes a press file
            args += ["--press-file", str(self.route), "--jev-record", "--jev-log", f"build/{name}.log"]
        return play(self.game, self.folder / name, text, *args, shots=shots, new=defaults, more={"LIVE_TWIN": "1", **({"LIVE_CONFIRM": "1"} if name.startswith(("exit-key-", "exit-continue-")) else {}), **({"LIVE_DROP": lost} if lost else {}), **(more or {})})


def passes(run):
    """(pass, checksum of the game's memory, of its picture, of the button pictures in it, of the memory without the pad's record and
    the names of keys in messages, of the memory without those names) of every pass."""
    got = [tuple(line.split()[1:]) for line in ok(run).text.splitlines() if line.startswith("twin ")]
    assert got, "no pass was printed"
    assert [int(g[0]) for g in got] == list(range(1, int(run.marks["end"]["pass"]) + 1)), (got[0], len(got), run.marks["end"]["pass"])
    return got


def pressed_alike(a, b, click, leaves=False):
    """The first pass in which the memory or the picture differs, or None. A click shows the mouse's names on the button pictures, a key the keyboard's:
    after `click`, the pass of the first one, a picture with other button pictures in it is not judged, its memory is. A message has the name in the
    sprites the game draws it with, and those lie in its memory: from the click on they are judged as the game wrote them, before the name. A click
    that `leaves` for play is let go there, the scheme's own key is not (EXITS has the held click): while that one is down the memory has it, and
    never after."""
    if len(a) != len(b):
        return "passes", len(a), len(b)
    memory = lambda x: x[1 if int(x[0]) < click else 5]
    return next(((x, y) for x, y in zip(a, b) if x[0] != y[0] or (memory(x) != memory(y) and not (leaves and click < int(x[0]) <= click + HOLD + 2)) or (x[2] != y[2] and (x[3] == y[3] or int(x[0]) < click))), None)


def seen(run, mark):
    """All that is on the screen at a mark: the game's picture and what this program draws over it."""
    m = run.marks[mark]
    picture = re.search(rf"^twin {m['pass']} \w+ (\w+) ", run.text, re.M)[1]
    return [picture, *(m[k] for k in ("overlay", "drawn", "stored", "page", "row", "sub", "bind"))]    # `drawn` has no colours: Off and On are lit by them


def answered(whole, lost):
    """The presses whose loss changed the picture; `lost` has the run without each."""
    return "".join(k for k, run in lost.items() if seen(ok(whole), "k" + k) != seen(ok(run), "k" + k))


def first_difference(a, b):
    return next(((n, x, y) for n, (x, y) in enumerate(zip(a, b)) if x != y), (min(len(a), len(b)), "end", "end") if len(a) != len(b) else None)


def judge(runs, menu, scheme, shots=None):
    """(the first line in which the judged presses differ from the scheme's own, or None; the judged presses the menu answers)"""
    presses, how = MENUS[menu][1], dict(card=menu[:5] != "press", route=menu.startswith("shop"))
    name = f"{menu}-{scheme}"
    text = script(menu, scheme, False)
    more = MASH if menu == "talk" else ()
    whole = runs(name, text, scheme, *more, **how)
    own = runs(name + "-own", script(menu, scheme, True), scheme, *more, **how)
    if shots is not None:
        runs(name + "-shots", script(menu, scheme, False, True), scheme, *more, shots=shots / name, **how)
    lost = {k: runs(f"{name}-{k}", text, scheme, *more, lost=JUDGED[k], **how) for k in presses if scheme == "2.0" or k == "C"}
    assert presses.index("C") == len(presses) - 1
    click = int(ok(whole).marks["k" + presses[:-1][-1:]]["pass"])       # the mark before the click
    return pressed_alike(passes(whole), passes(own), click, menu in LEAVES), answered(whole, lost)


@pytest.fixture(scope="module")
def runs(tmp_path_factory):
    return Runs(tmp_path_factory.mktemp("menus"))


class Judged(dict):
    """Verdicts by (menu, scheme), each made when it is first asked for."""
    def __init__(self, runs):
        super().__init__()
        self.runs = runs

    def __missing__(self, job):
        self[job] = judge(self.runs, *job)
        return self[job]


@pytest.fixture(scope="module")
def verdicts(runs, request):
    """Of the menus this run of pytest was asked for, side by side. A worker of `pytest -n` sees the tests of all workers, not which are its own: there
    each test plays its own menu, or every worker would play them all."""
    if hasattr(request.config, "workerinput"):
        return Judged(runs)
    asked = [item.callspec.params for item in request.session.items if "verdicts" in item.fixturenames]
    jobs = [(p["menu"], p["scheme"]) for p in asked]
    with ThreadPoolExecutor(WORKERS) as pool:
        return dict(zip(jobs, pool.map(lambda job: judge(runs, *job), jobs)))


@pytest.mark.parametrize("scheme", SCHEMES)
@pytest.mark.parametrize("menu", list(MENUS))
def test_a_click_and_the_arrow_keys_are_the_scheme_s_own_keys(verdicts, menu, scheme):
    different, answers = verdicts[menu, scheme]
    assert different is None
    assert set(answers) == {k for k in MENUS[menu][2] if scheme == "2.0" or k == "C"}      # 1.0's own direction keys are the arrow keys


@pytest.mark.parametrize("wrong", ["later", "twice", "never", "answer"])
def test_a_choice_that_goes_another_way_is_refused(runs, wrong):
    """The nearest wrong clicks at the choice, whose answer has a key's name in it: one pass late, a second one, none at all, and one in the right pass on
    the other answer. All scripts last as long as the right one (.N is N + 1 passes, a key 17, KEY:N N + 3)."""
    good = script("choice", "2.0", False)
    old, new = {"later": ("Mouse .30", ".0 Mouse .29"), "twice": ("Mouse .30", "Mouse Mouse .13"), "never": ("Mouse .30", ".16 .30"),
                "answer": (".30 =kD", "Right:4 .23 =kD")}[wrong]
    assert good.count(old) == 1
    judged, own = runs(f"wrong-{wrong}", good.replace(old, new), "2.0"), runs(f"wrong-{wrong}-own", script("choice", "2.0", True), "2.0")
    a, b, click = passes(judged), passes(own), int(ok(own).marks["kD"]["pass"])
    assert len(a) == len(b) and judged.marks["kD"]["pass"] == own.marks["kD"]["pass"]
    assert pressed_alike(a[click:], b[click:], click) is not None                   # from the click on, not only by the press before it


PLACE = ("pass", "main", "stage", "scene", "step", "text", "moves", "x", "z", "owner")


def random_words(seed, own, until=None):
    """Sixteen random presses at the choice, each held 1 to 9 passes and with 0 to 40 after it, a mark after each and one before the first Cross.
    After press number `until`, the one that left the text, nothing is pressed: in play a click fires and Space jumps, which is no menu's business."""
    rng, keys, words, clicked = random.Random(seed), OWN["2.0"] if own else JUDGED, ["=k"], False
    for n in range(16):
        k, held, wait = rng.choice("UDLRCC"), rng.randint(1, 9), rng.randint(0, 40)
        if k == "C" and not clicked:
            words.append("=click")
            clicked = True
        words += [f"{keys[k]}:{held}", f".{wait}", f"=m{n}"]
        if n == until:
            break
    return (TALK + "@8~{C}:800 .60 ").format(**OWN["2.0"]) + " ".join(words + ([] if clicked else ["=click"])) + " .200", held


NAMES_PICTURE = 3       # for how many passes the picture may still show the other device's name, below


def random_difference(a, b, judged, own, click, leaving):
    """The first difference of two runs, or None. One definition: what every mark says is the same, and on every pass so are the game's memory and
    picture, but for the names of keys: a click shows the mouse's, a key the keyboard's. `leaving`: the passes in which the press that left the text is
    still held; there the pad's record differs too (the click is let go, the key is not), and nothing else.
    From the click on the memory is judged on every pass without those names: a message that is over leaves its sprites, names and all, in a buffer
    nobody reads, for as long as nothing is written over them. The names are judged by what is seen, the picture, which may show the other device's
    only so long: a pass is printed at the top of the game's loop (src/main/game.c), where the new names are there at once; a message is drawn one
    pass after it is written, so the two pictures there, drawn in passes n-1 and n-2, are of the messages of n-2 and n-3. With the same names on the
    button pictures since pass n-3 the picture must be the same."""
    if judged.keys() != own.keys():
        return "marks", sorted(judged), sorted(own)
    for m in own:
        for k in PLACE:
            if judged[m][k] != own[m][k]:
                return m, k, judged[m][k], own[m][k]
    if len(a) != len(b):
        return "passes", len(a), len(b)
    since = 0                   # the first pass from which on the button pictures are the same
    for n, (x, y) in enumerate(zip(a, b)):
        if x[3] != y[3]:
            since = n + 1
        if int(x[0]) in leaving:
            if x[4] != y[4]:
                return "memory", x, y
        elif x[5] != y[5] or (x[1] != y[1] and int(x[0]) < click):
            return "memory", x, y
        if x[2] != y[2] and (int(x[0]) < click or n - since >= NAMES_PICTURE):
            return "picture", x, y
    return None


def random_runs(run, seed, spoil=lambda text: text):
    """What random_difference() compares, of the same random presses at a choice, a click and the arrow keys against the scheme's own keys; and the
    press that left the text, or None."""
    first = run(f"r{seed}-first", random_words(seed, True)[0])
    left = next((n for n in range(16) if ok(first).marks[f"m{n}"]["owner"] == "0"), None)
    (text, held), (own_text, _) = random_words(seed, False, left), random_words(seed, True, left)
    judged, own = run(f"r{seed}", spoil(text)), run(f"r{seed}-own", own_text)
    a, b, leaving = passes(judged), passes(own), range(0)
    if left is not None:
        before = int(own.marks[f"m{left - 1}" if left else "k"]["pass"])
        leaving = range(before + 1, before + held + 4)
    return (a, b, judged.marks, own.marks, int(judged.marks["click"]["pass"]), leaving), left


@pytest.mark.parametrize("seed", [1, 2, 3])
def test_random_presses_at_a_choice_are_the_scheme_s_own_keys(runs, seed):
    assert random_difference(*random_runs(lambda name, text: runs(name, text, "2.0"), seed)[0]) is None


def test_a_name_of_the_other_device_that_stands_too_long_is_refused(runs):
    """Real runs in which a message with a name is on the screen when a key follows the click. The picture is then made to differ in the last pass it
    may, and in the next one; and the memory without the names may not differ even in the first."""
    (a, b, *rest), _ = random_runs(lambda name, text: runs("long-" + name, text, "2.0"), 2)
    back = next(n for n in range(1, len(a)) if a[n - 1][3] != b[n - 1][3] and a[n][3] == b[n][3] and a[n][2] != b[n][2])
    assert all(a[n][3] == b[n][3] for n in range(back, back + NAMES_PICTURE + 1)), "another click too soon"
    for column, n, kind in ((2, back + 2, None), (2, back + 3, "picture"), (5, back, "memory")):
        wrong = [*a[:n], (*a[n][:column], "wrong", *a[n][column + 1:]), *a[n + 1:]]
        found = random_difference(wrong, b, *rest)
        assert (found and (found[0], found[1][0])) == (kind and (kind, a[n][0])), (column, n - back, found)


def test_a_random_click_too_late_is_refused(runs):
    """The first click of seed 1 comes one pass late; everything after it is in time again."""
    def late(text):
        head, tail = text.split("=click ")
        return head + "=click .0 " + re.sub(r" \.(\d+)", lambda m: f" .{int(m[1]) - 1}", tail, count=1)

    assert not re.match(r"\S+ \.0 ", random_words(1, False)[0].split("=click ")[1])
    assert random_difference(*random_runs(lambda name, text: runs("late-" + name, text, "2.0"), 1, late)[0]) is not None


def test_only_the_pads_record_may_differ_while_the_press_that_left_the_text_is_held(runs):
    """Seed 12: its second press, a Cross held for 6 passes, leaves the text while it is still down (seeds 1 to 3 never do). In play the click is let go
    and the key is not, so the pad's record differs in some of the 9 passes the press lasts, and nothing else does, nor anything after them."""
    (a, b, judged, own, *rest), left = random_runs(lambda name, text: runs("held-" + name, text, "2.0"), 12)
    assert left == 1 and "Mouse:6 " in random_words(12, False, left)[0]
    down = int(own["m0"]["pass"])                       # the press starts in the next pass
    differs = [int(x[0]) for x, y in zip(a, b) if x[5] != y[5]]
    assert differs and down < differs[0] <= differs[-1] <= down + 9, (down, differs)
    assert random_difference(a, b, judged, own, *rest) is None
    for column, at, kind in ((4, differs[0], "memory"), (5, down + 9, None), (5, down + 10, "memory")):
        n = at - 1
        wrong = [*a[:n], (*a[n][:column], "wrong", *a[n][column + 1:]), *a[n + 1:]]
        found = random_difference(wrong, b, judged, own, *rest)
        assert (found and (found[0], found[1][0])) == (kind and (kind, str(at))), (column, at - down, found)


# What the comparison above must refuse. The base is one real judgement of PRESS START; then one of its runs is played again and goes wrong.
BASE_MENU = "press-start-1.0"
PARTS = ("", "-own", "-C")                 # the judged run, the scheme's own, the one that loses its click


@pytest.fixture(scope="module")
def base(runs):
    """The three real runs by name, which the comparison accepts."""
    kept = {}

    def keep(name, *args, **how):
        kept[name] = runs(name, *args, **how)
        return kept[name]

    assert judge(keep, "press-start", "1.0") == (None, "C") and set(kept) == {BASE_MENU + part for part in PARTS}
    return kept


def judge_with(base, wrong):
    """The same judgement; `wrong` has the runs that take the place of real ones: a Live, or what plays it."""
    def player(name, *args, **how):
        run = wrong.get(name, base[name])
        return run(name, *args, **how) if callable(run) else run
    return judge(player, "press-start", "1.0")


@pytest.mark.parametrize("part", PARTS)
@pytest.mark.parametrize("last, code", [(" ?menu", 7), (" *quit .60", 0)], ids=["state-never-comes", "window-closed"])
def test_a_run_that_ends_before_its_script_is_refused(runs, base, last, code, part):
    """The game's menu never opens at the title: the player gives up. A closed window ends the program with exit code 0. Every mark judged is there."""
    seen_runs = []

    def early(name, text, *args, **how):
        seen_runs.append(runs(name + "-early", text + last, *args, **how))
        return seen_runs[-1]

    with pytest.raises(AssertionError):
        judge_with(base, {BASE_MENU + part: early})
    run, = seen_runs
    assert run.code == code and "end" not in run.marks and set(run.marks) == set(base[BASE_MENU].marks) - {"end"}, (run.code, set(run.marks), run.errors[-900:])


@pytest.mark.parametrize("part", PARTS)
def test_a_game_that_ends_with_an_error_is_refused(runs, base, tmp_path, part):
    """The game plays its script to the end, every line is there, and only its exit code is wrong."""
    failing = copy.copy(runs)
    failing.game = tmp_path / "game"
    failing.game.write_text(f'#!/bin/sh\n"{runs.game}" "$@"\nexit 3\n')
    failing.game.chmod(0o755)
    seen_runs = []

    def fails(name, *args, **how):
        seen_runs.append(failing(name + "-fails", *args, **how))
        return seen_runs[-1]

    with pytest.raises(AssertionError):
        judge_with(base, {BASE_MENU + part: fails})
    run, = seen_runs
    assert run.code == 3 and "end" in run.marks and run.marks == base[BASE_MENU + part].marks, (run.code, run.errors[-900:])


@pytest.mark.parametrize("cut", ["first", "middle", "last", "all"])
def test_a_twin_trace_with_passes_missing_is_refused(base, cut):
    """The same passes are missing on both sides, so the two still agree with each other."""
    def without(run):
        lines = run.text.splitlines(True)
        twins = [n for n, line in enumerate(lines) if line.startswith("twin ")]
        gone = {"first": twins[:1], "middle": twins[len(twins) // 2:][:1], "last": twins[-1:], "all": twins}[cut]
        assert gone and len(twins) > 100
        return type(run)("".join(line for n, line in enumerate(lines) if n not in gone), run.errors, run.code)

    both = {BASE_MENU + part: without(base[BASE_MENU + part]) for part in ("", "-own")}
    with pytest.raises(AssertionError):
        judge_with(base, both)
    with pytest.raises(AssertionError):                     # and one side alone
        judge_with(base, {BASE_MENU: both[BASE_MENU]})


def random_play(seed, scheme, arrows):
    """Walking, turning, shooting and jumping at random. In 2.0 with arrow keys pressed meanwhile, or a pass of nothing in place of each."""
    rng, keys, words = random.Random(seed), OWN[scheme], []
    hands = [keys[k] for k in "UDLRC"] + (["F", "3", "4"] if scheme == "2.0" else ["A", "Q", "W"])
    for n in range(60):
        words.append("+" + "+".join(rng.sample(hands, rng.randint(1, 2))))
        for _ in range(rng.randint(1, 4)):
            what, arrow = rng.choice(["look", "down", "up", "arrow", "arrow"]), rng.choice(["Up", "Down", "Left", "Right"])
            if what == "look":
                words.append(f"*look:{rng.randint(-60, 60)},{rng.randint(-20, 20)}")
            elif what != "arrow":
                words.append("*" + what)
            elif scheme == "2.0":
                words.append(f"*key:{arrow}:{rng.randint(0, 1)}" if arrows else (rng.randint(0, 1), ".0")[1])
            words.append(f".{rng.randint(1, 12)}")
        words += ["-", f"=r{n}"]
    return CITY.format(**keys) + " ".join(words)


@pytest.mark.parametrize("seed", [1, 2, 3])
def test_in_play_the_arrow_keys_do_nothing_in_scheme_2(runs, seed):
    with_arrows, without = (runs(f"play{seed}-{a}", random_play(seed, "2.0", a), "2.0") for a in (True, False))
    marks = [m for k, m in with_arrows.marks.items() if k[0] == "r"]
    assert len(marks) == 60 and {m["owner"] for m in marks} == {"0"} and len({(m["x"], m["z"]) for m in marks}) > 20      # all of it was play
    a, b = passes(with_arrows), passes(without)
    assert first_difference([x[:2] for x in a], [x[:2] for x in b]) is None          # the game's memory: always
    assert next(((x, y) for x, y in zip(a, b) if x[3] == y[3] and x[2] != y[2]), None) is None    # an arrow is a key: the button pictures leave the mouse's names
    assert sum(x[3] == y[3] for x, y in zip(a, b)) > len(a) / 2


# the last press in a menu or text box, held on into what comes after it: how to get there, how long the way out takes at most
EXITS = {
    "new-game": (TITLE, 240),
    "continue": (LOAD + "{C} .900 {C} .120 ", 900),
    "close-start": (START + "{U} .20 ", 120),
    "answer": (TALK + "@8~{C}:800 .60 {R} .20 ", 120),
}


def confirmation(run):
    rows = passes(run)
    fields = [line.split() for line in run.text.splitlines() if line.startswith("confirm ")]
    assert len(fields) == len(rows), ("confirm count", len(fields), len(rows))
    out = []
    for (tag, n, memory, bits), row in zip(fields, rows):
        assert n == row[0] and re.fullmatch("[0-9a-f]{16}", memory) and 0 <= int(bits) < 4096, ("confirm row", n, row[0])
        out.append((n, memory, row[2], int(bits)))
    return out


def compare_confirm(out, held, tap, *, key=False, defaults=False):
    a, b = confirmation(held), confirmation(tap)
    assert len(a) == len(b)
    changed = {}
    for (n, x, picture, u), (_, y, other, v) in zip(a, b):
        if u != v:
            changed.setdefault(u ^ v, [n, n])[1] = n
        assert (x, picture) == (y, other), (out, n, x, y, picture, other, changed)
    print(out, "Cross differences (mask, first and last pass)", changed)
    for n, _, _, u in a:
        delta = u ^ b[int(n) - 1][3]
        expected = 0
        if out == "continue" and int(n) >= 4800:
            # Fixed Cross transitions from the load trace. Space remains down
            # in gameplay. A held menu click stops feeding Cross at handoff.
            frame = int(n)
            handoff = 4996 if defaults else 4997
            release = 5703 if key else handoff
            expected = 1011 if frame == 4800 else 999 if frame < release else 2036 if frame == release else 992
            if key and handoff <= frame < release:
                expected |= 0x800
                if frame == 5702:
                    expected &= ~1
            assert delta == expected, (out, n, delta, expected, changed)
        else:
            assert delta & ~31 == 0, (out, n, delta, changed)


@pytest.mark.parametrize("scheme", SCHEMES)
@pytest.mark.parametrize("out", list(EXITS))
def test_a_click_held_out_of_a_menu_does_nothing_more(runs, out, scheme):
    """One definition: the click that leaves a menu, held on, gives the same game as the same click let go at once. The next one counts again.
    The card screen remembers Cross in its last copy after a load."""
    reach, wait = EXITS[out]
    text = reach.format(**OWN[scheme]) + "=in *down .4 {} .%d =out {} .20 *down .3 =again *up .30" % wait
    held, tap = (runs(f"exit-{out}-{scheme}-{n}", text.format(*ups), scheme) for n, ups in enumerate([(".0", "*up"), ("*up", ".0")]))
    for run in (held, tap):
        assert ok(run).marks["in"]["owner"] != "0" and run.marks["out"]["owner"] == "0", (run.marks["in"], run.marks["out"])
        assert run.marks["out"]["pad"] == "0000" and run.marks["again"]["pad"] == ("8000" if scheme == "2.0" else "0000"), (run.marks["out"], run.marks["again"])
    if out == "continue":
        compare_confirm(out, held, tap)
    else:
        assert first_difference(passes(held), passes(tap)) is None


def entry_marks(run, scheme, defaults, mask):
    assert ok(run).marks["in"]["owner"] != "0" and run.marks["out"]["owner"] == "0"
    for mark in ("in", "out", "end"):
        opts = run.marks[mark]["options"]
        assert opts[1:7] + opts[11] == ("1111111" if defaults else "0010000"), (mark, opts)
        assert opts[7] == ("1" if scheme == "2.0" else "0"), (mark, opts)
    assert run.marks["out"]["pad"] == mask, run.marks["out"]["pad"]
    assert run.marks["end"]["pad"] == "0000", run.marks["end"]["pad"]


@pytest.mark.parametrize("scheme", SCHEMES)
@pytest.mark.parametrize("out", ["new-game", "continue"])
@pytest.mark.parametrize("defaults", [False, True])
@pytest.mark.parametrize("pad", [False, True])
def test_key_held_on_entry(runs, out, scheme, defaults, pad):
    reach, wait = EXITS[out]
    button = "*pb:0" if pad else f"*key:{OWN[scheme]['C']}"
    # The virtual pad takes Z and Down in both schemes (pad_key).
    text = ("*pad " if pad else "") + reach.format(**OWN["1.0" if pad else scheme])
    text += f"=in {button}:1 .4 {{}} .{wait} =out {{}} .30"
    held, tap = (runs(f"exit-key-{out}-{scheme}-{defaults}-{pad}-{n}", text.format(*ups), scheme, defaults=defaults)
                 for n, ups in enumerate([(".0", f"{button}:0"), (f"{button}:0", ".0")]))
    for run, mask in ((held, "4000"), (tap, "0000")):
        entry_marks(run, scheme, defaults, mask)
        for mark in ("in", "out", "end"):
            state = run.marks[mark]
            opts = state["options"]
            print(out, scheme, button, mark, state["pass"], opts, state["pad"])
    compare_confirm(out, held, tap, key=True, defaults=defaults)
    if out == "continue" and scheme == "2.0":
        with pytest.raises(AssertionError) as failure:
            compare_confirm(out, held, tap, key=True, defaults=not defaults)
        print("refused wrong handoff", str(failure.value)[:140])
        if defaults and pad:
            for mark, field, value in [("out", "pad", "0000"), ("end", "pad", "4000")] + [
                    ("in", "options", held.marks["in"]["options"][:i] + "0" + held.marks["in"]["options"][i+1:])
                    for i in (1, 2, 3, 4, 5, 6, 7, 11)]:
                broken = copy.deepcopy(held)
                broken.marks[mark][field] = value
                with pytest.raises(AssertionError) as failure:
                    entry_marks(broken, scheme, defaults, "4000")
                print("refused", mark, field, value, str(failure.value)[:80])
        # Damage one record of the actual load, keeping the independent tap.
        from test_options_live import Live
        for prefix, field, wrong in (("confirm", 1, "4997"), ("confirm", 2, None),
                                     ("confirm", 3, "4096"), ("confirm", 3, None),
                                     ("twin", 3, None), ("confirm", 0, "missing")):
            row, = [s for s in held.text.splitlines() if s.startswith(prefix + " 4998 ")]
            parts = row.split()
            if wrong is None:
                if prefix == "confirm" and field == 3:
                    wrong = str(int(parts[field]) ^ 64)
                else:
                    wrong = f"{int(parts[field], 16) ^ 1:016x}"
            parts[field] = wrong
            damaged = Live(held.text.replace(row, " ".join(parts)), held.errors, held.code)
            with pytest.raises(AssertionError) as failure:
                compare_confirm(out, damaged, tap, key=True, defaults=defaults)
            print("refused", prefix, field, str(failure.value)[:140])


if __name__ == "__main__":      # FOLDER [MENU...]: plays the menus and prints what each answers, with pictures; for a new row of the table
    here = Path(sys.argv[1]).resolve()
    here.mkdir(parents=True, exist_ok=True)
    player = Runs(here)
    todo = [(menu, scheme) for menu in sys.argv[2:] or MENUS for scheme in SCHEMES]

    def told(job):
        try:
            return judge(player, *job, shots=here / "shots" if job[1] == "2.0" else None)
        except (AssertionError, KeyError, TypeError) as e:
            return "FAILED", str(e)[-700:]

    with ThreadPoolExecutor(WORKERS) as pool:
        for (menu, scheme), (different, answers) in zip(todo, pool.map(told, todo)):
            print(menu, scheme, "answers", answers, "wanted", MENUS[menu][2], "first difference", different, flush=True)
