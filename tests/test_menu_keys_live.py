"""A click and the four arrow keys in every menu and text box of the running game, in both control schemes (docs/playing.md).

What must hold, once for all of them: with the arrow keys instead of the scheme's own direction keys, and a left click instead of its Cross, the
same presses give the same game memory, picture and marks on every pass. The scheme's own keys are the witness, so nothing is expected from the code
that is judged. That a press does anything is shown by losing it on its way (LIVE_DROP): the picture then differs where the menu answers that key, by
the table below, and nowhere else. And in play nothing is new: random play with arrow keys thrown in is the same play without them.
tests/pc_options_live.c is the player. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import re
import sys

import pytest

from test_options_live import WORKERS, build, ok, play, pytestmark     # noqa: F401  (without the game it skips here too)
from test_pc_overlay import ROOT

sys.path.insert(0, str(ROOT / "tools/pc"))

OWN = {"1.0": dict(U="Up", D="Down", L="Left", R="Right", C="Z", T="S"), "2.0": dict(U="W", D="S", L="A", R="D", C="Space", T="E")}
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
ROUTE, SHOP = ROOT / "config/pc_play_road_stage10_shop.press", 7574  # its presses up to here end inside the shop, at Buy / Sell / Cancel

# name: how to get there with the scheme's own keys; the presses; which of them the menu answers
MENUS = {
    "press-start": ("?start .60 ", "UDLRC", "C"),
    "title": (TITLE, "DULRC", "DUC"),
    "title-continue": (TITLE + "{D} .20 ", "C", "C"),
    "title-option": (TITLE + "{D} .20 {D} .20 ", "C", "C"),
    "load-card": (LOAD, "DULRC", "DUC"),
    "load-file": (LOAD + "{C} .900 ", "DULRC", "DUC"),
    "load-ask": (LOAD + "{C} .900 {C} .120 ", "UDRLC", "RLC"),
    "options-general": (PAGES, "DURLC", "DURL"),
    "options-controls": (PAGES + "2 .20 ", "DURLC", "DURLC"),
    "options-graphics": (PAGES + "2 .20 2 .20 ", "DURLC", "DURLC"),
    "options-game": (PAGES + "2 .20 2 .20 2 .20 ", "DURLC", "DURLC"),
    "bindings": (BINDINGS, "DURLC", "DURLC"),
    "talk": (TALK, "UDLRC", "C"),
    "choice": (TALK + "@8~{C}:800 .60 ", "RLUDC", "RLC"),
    "start": (START, "DULRC", "DUC"),
    "start-items": (START + "{C} .60 ", "DULRC", "DUC"),
    "start-special": (START + "{D} .20 {C} .60 ", "DULRC", "DUC"),
    "start-parts": (START + "{D} .20 {D} .20 {C} .60 ", "DULRC", "DUC"),
    "start-weapons": (START + "{D} .20 {D} .20 {D} .20 {C} .60 ", "DULRC", "DUC"),
    "start-options": (START + "{D} .20 {D} .20 {D} .20 {D} .20 {C} ?options .60 2 .20 ", "DURLC", "DURLC"),
    "start-save": (SAVE, "C", "C"),
    "save-card": (SAVE + "{C} .120 ", "DULRC", "DUC"),
    "save-file": (SAVE + "{C} .120 {C} .900 ", "DULRC", "DUC"),
    "map": (CITY + "Right_Shift .90 ", "UDLRC", ""),
    "car": (CITY + "*support .400 ", "DULRC", "DUC"),
    "shop": (f".{SHOP} ", "DULRC", "DUC"),
    "shop-list": (f".{SHOP} {{C}} .150 {{D}} .60 {{C}} .150 ", "DULRC", "DUC"),
}
SCHEMES = ("1.0", "2.0")


def script(menu, scheme, own, shots=False):
    """The menu's script: the scheme's own keys on the way there, then those or the judged ones, with a mark after each."""
    reach, presses, _ = MENUS[menu]
    keys = OWN[scheme] if own else JUDGED
    here = "=k !k " if shots else ""
    return reach.format(**OWN[scheme]) + here + " ".join(f"{keys[k]} .30 =k{k}{f' !k{k}' if shots else ''}" for k in presses) + " .60"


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
        self.route.write_text("".join(line for line in ROUTE.read_text().splitlines(True) if not (m := re.match(r"pass:(\d+) ", line)) or int(m[1]) < SHOP))

    def __call__(self, name, text, scheme, *options, lost=None, card=True, route=False, shots=None):
        args = ["--option", f"controls.scheme={scheme}", "--option", "controls.button_pictures=shapes", "--option", "game.save_anywhere=on", *options]
        if card:
            args += ["--card1", str(self.card), "--card1-scratch"]
        if route:                                       # beside a window only the recorder takes a press file
            args += ["--press-file", str(self.route), "--jev-record", "--jev-log", f"build/{name}.log"]
        return play(self.game, self.folder / name, text, *args, shots=shots, more={"LIVE_TWIN": "1", **({"LIVE_DROP": lost} if lost else {})})


def passes(run):
    """Every pass's checksums of the game's memory and picture, and the marks and states, in their order."""
    got = [line for line in ok(run).text.splitlines() if re.match(r"(twin|mark|state) ", line)]
    count = sum(line.startswith("twin ") for line in got)
    assert count == int(run.marks["end"]["pass"]), (count, run.marks["end"]["pass"])
    return got


def seen(run, mark):
    """All that is on the screen at a mark: the game's picture and what this program draws over it."""
    m = run.marks[mark]
    picture = re.search(rf"^twin {m['pass']} \w+ (\w+)$", run.text, re.M)[1]
    return [picture, *(m[k] for k in ("overlay", "drawn", "page", "row", "sub", "bind"))]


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
    whole = runs(name, text, scheme, **how)
    own = runs(name + "-own", script(menu, scheme, True), scheme, **how)
    if shots is not None:
        runs(name + "-shots", script(menu, scheme, False, True), scheme, shots=shots / name, **how)
    lost = {k: runs(f"{name}-{k}", text, scheme, lost=JUDGED[k], **how) for k in presses if scheme == "2.0" or k == "C"}
    return first_difference(passes(whole), passes(own)), answered(whole, lost)


@pytest.fixture(scope="module")
def runs(tmp_path_factory):
    return Runs(tmp_path_factory.mktemp("menus"))


@pytest.fixture(scope="module")
def verdicts(runs, request):
    """Of the menus this run of pytest was asked for, side by side."""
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
    assert first_difference(passes(with_arrows), passes(without)) is None


# the last press in a menu or text box, held on into what comes after it: how to get there, how long the way out takes at most
EXITS = {
    "new-game": (TITLE, 240),
    "continue": (LOAD + "{C} .900 {C} .120 ", 900),
    "close-start": (START + "{U} .20 ", 120),
    "answer": (TALK + "@8~{C}:800 .60 {R} .20 ", 120),
}


@pytest.mark.parametrize("scheme", SCHEMES)
@pytest.mark.parametrize("out", list(EXITS))
def test_a_click_held_out_of_a_menu_does_nothing_more(runs, out, scheme):
    """One definition: the click that leaves a menu, held on, gives the same game as the same click let go at once. The next one counts again."""
    reach, wait = EXITS[out]
    text = reach.format(**OWN[scheme]) + "=in *down .4 {} .%d =out {} .20 *down .3 =again *up .30" % wait
    held, tap = (runs(f"exit-{out}-{scheme}-{n}", text.format(*ups), scheme) for n, ups in enumerate([(".0", "*up"), ("*up", ".0")]))
    for run in (held, tap):
        assert ok(run).marks["in"]["owner"] != "0" and run.marks["out"]["owner"] == "0", (run.marks["in"], run.marks["out"])
        assert run.marks["out"]["pad"] == "0000" and run.marks["again"]["pad"] == ("8000" if scheme == "2.0" else "0000"), (run.marks["out"], run.marks["again"])
    assert first_difference(passes(held), passes(tap)) is None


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
