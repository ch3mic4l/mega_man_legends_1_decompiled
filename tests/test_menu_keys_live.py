"""A click and the four arrow keys in every menu and text box of the running game, in both control schemes (docs/playing.md).

What must hold, once for all of them: with the arrow keys instead of the scheme's own direction keys, and a left click instead of its Cross, the
same presses give the same game memory, picture and marks on every pass. The scheme's own keys are the witness, so nothing is expected from the code
that is judged. That a press does anything is shown by a run in which it comes too late: the picture before it then differs where the menu answers that
key, by the table below, and nowhere else. One run visits many menus (TOURS); every press of the table is in one, in both schemes. And in
play nothing is new: random play with arrow keys thrown in is the same play without them.
tests/pc_options_live.c is the player. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import copy
import fcntl
from functools import lru_cache
import os
from pathlib import Path
import random
import re
import sys
import time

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
    "press-start": ("?start .60 ", "UDLRC", "C"),                       # a key changes the names on the button pictures there, and nothing of the game's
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
LEAVES = {"title"}        # its click starts the game, and is let go there while it is still down: that it arrived is its answer
MASH = ("--option", "game.mash_text=on")
HOLD = 4                  # passes a press lasts
BUTTONS = dict(U="0010", R="0020", D="0040", L="0080", C="4000")      # in the pad's mask, whatever key or button it came from

# Runs that visit several menus: (menu, the way there from the one before, with the scheme's own keys; None: its way in MENUS). The presses are not
# written here: stop() takes them from MENUS. T: Triangle, which leaves; ROW: the row of the scheme back to the one the run began with.
AGAIN = "play~{T} .20 menu~Return .60 "                               # START from its first row
TOURS = {
    "press-start": (("press-start", None),),                            # by itself: its late click opens the title late, and all after it moves on with that
    "options": (("title-option", None), ("options-general", "?options .60 "),
                ("options-controls", "{L} .20 2 .20 "), ("bindings", "ROW .20 {U} .20 {C} .30 "), ("options-graphics", "Escape .20 {T} .30 2 .20 "),
                ("options-game", "{L} .20 2 .20 "), ("title-continue", "{L} .20 {T} ?title .60 {U} .20 "), ("load-card", ".120 "), ("load-file", ".900 "),
                ("load-ask", ".120 ")),
    "city": (("map", None), ("start", AGAIN), ("start-items", ".60 "), ("start-special", AGAIN + "{D} .20 {C} .60 "),
             ("start-parts", AGAIN + "{D} .20 {D} .20 {C} .60 "), ("start-weapons", AGAIN + "{D} .20 {D} .20 {D} .20 {C} .60 "),
             ("start-options", AGAIN + "{D} .20 {D} .20 {D} .20 {D} .20 {C} ?options .60 2 .20 "),
             ("start-save", "ROW .20 " + AGAIN + "{D} .20 {D} .20 {D} .20 {D} .20 {D} .20 "), ("save-card", ".120 "), ("save-file", ".900 "),
             ("car", "play~{T} .20 *support .400 ")),
    "title": (("title", None),), "talk": (("talk", None),), "choice": (("choice", None),),
    "shop": (("shop", None), ("shop-list", ".150 {D} .60 {C} .150 ")),
}
TRIANGLE = {"1.0": "S", "2.0": "E"}
SILENT = {("options-controls", "1.0"): "L", ("start-options", "1.0"): "L"}        # 1.0 is the first value of the row the page opens on
TAKEN = {"bindings": "C"}            # the page takes this press for itself, before the pad; that it arrived is its answer
# What the game itself says at the first mark of each menu, read in a run that went to that menu alone. `ops` are the texts on show. START and its Save
# row are the same but for the picture: the click on each opens what comes after it here, START's first row Items and Save the card screen.
TITLES, PAGE, LOADS, SAVES = "main=3 title=4 title_sub=3 cursor={}", "main={} page={} row={} sub={}", "main=3 title=5 card={}", "main=6 card={}"
PLACES = {
    "press-start": "main=3 title=2 title_sub=3", "title": TITLES.format(0), "title-continue": TITLES.format(1), "title-option": TITLES.format(2),
    "load-card": LOADS.format("00010002"), "load-file": LOADS.format("00010502"), "load-ask": LOADS.format("00020502"),
    "options-general": PAGE.format(3, 0, -1, 0), "options-controls": PAGE.format(3, 1, 0, 0), "options-graphics": PAGE.format(3, 2, 9, 0),
    "options-game": PAGE.format(3, 3, 20, 0), "bindings": PAGE.format(3, 1, 8, 1),
    "talk": "owner=1 main=3 title_sub=5 ops=9f00000000", "choice": "owner=1 main=3 title_sub=5 ops=9700000000",
    "start": "main=4 step=00000001", "start-items": "main=4 step=00000202", "start-special": "main=4 step=00000203", "start-parts": "main=4 step=00000204",
    "start-weapons": "main=4 step=00000205", "start-options": "main=4 step=00000206 page=1 row=0 sub=0", "start-save": "main=4 step=00000001",
    "save-card": SAVES.format("00010001"), "save-file": SAVES.format("00010501"), "map": "main=8", "car": "main=5 ops=9700000000",
    "shop": "owner=1 main=3 title_sub=4 ops=00978d8d00 leaves=02", "shop-list": "owner=1 main=3 title_sub=4 ops=00978d8d00 leaves=00",
}


def place(menu, mark):
    """The fields of PLACES as a mark has them."""
    return " ".join(f"{field}={mark[field]}" for field in re.findall(r"(\w+)=", PLACES[menu]))


def stop(menu, keys, late):
    """The presses of one menu. Before each a mark `s`, in its last pass `d`, 31 passes after it `k`. `late`: the same presses, each only after its `k`,
    so that `k` shows the menu without it and the next `s` the same menu again. Both take the same passes."""
    words = []
    for k in MENUS[menu][1]:
        press = "+{} .1 {}- .11"
        name = f"{menu}_{k}"
        if late:          # the names on the button pictures are no answer: they change at once, by a mouse that moves and by a key that does nothing
            words.append(f"=s_{name} {'*look:1,0' if keys[k] == 'Mouse' else '*key:F13:1'} .1 =d_{name} .12 .30 =k_{name} {press.format(keys[k], '.0 ')} .15")
        else:
            words.append(f"=s_{name} {press.format(keys[k], f'=d_{name} ')} .30 =k_{name} .32")
    return " ".join(words) + " "


def tour(stops, scheme, own=False, late=False):
    keys = OWN[scheme] if own else JUDGED
    text = "".join((MENUS[menu][0] if way is None else way) + stop(menu, keys, late) for menu, way in stops)
    return text.replace("ROW", "{L}" if scheme == "1.0" else "{R}").format(scheme=SWITCH[scheme], T=TRIANGLE[scheme], **OWN[scheme]) + ".60"


def made_once(lock, make):
    """What make() gives, one process at a time: the workers of `pytest -n` all start with the same card, whose chain of games takes minutes. The first
    makes it, the others wait and then find it in the cache. The lock ends with its process, so a worker that dies or fails leaves the work to the next."""
    lock.parent.mkdir(parents=True, exist_ok=True)
    with lock.open("w") as held:
        fcntl.flock(held, fcntl.LOCK_EX)
        return make()


class Runs:
    """The runs of the two programs' one player, each in a home of its own."""
    def __init__(self, folder, intro=True):
        import frame_card
        import redux_frame as rf

        moments = ROOT / "config/pc_scale_play_moments.yaml"
        spec = rf.load_cards(moments, None)["junk-shop"]
        self.folder, self.game, self.intro, self.kept = folder, build(folder), intro, {}
        self.card = made_once(ROOT / "build/pc/menu-keys-card.lock", lambda: frame_card.ensure("junk-shop", spec, ROOT / "build/pc/pc_game"))[0]
        self.route = folder / "shop.press"
        self.route.write_text("".join(line for line in ROUTE.read_text().splitlines(True) if not (m := re.match(r"pass:(\d+) ", line)) or int(m[1]) < COUNTER))

    def __call__(self, name, text, scheme, *options, lost=None, card=True, route=False, shots=None, defaults=False, confirm=False, intro=None, more=None):
        if not (self.intro if intro is None else intro) and not route:      # some 3,400 passes before the first menu
            text, n = re.subn(r"^(\*pad )?\?start ", r"\1start~Return ", text)
            assert n == 1, ("the intro is not at the script's start", text[:60])
        args = ["--option", f"controls.scheme={'1.0' if route else scheme}", "--option", "controls.button_pictures=shapes", "--option", "game.save_anywhere=on", *options]
        if card:
            args += ["--card1", str(self.card), "--card1-scratch"]
        if route:                                       # beside a window only the recorder takes a press file
            args += ["--press-file", str(self.route), "--jev-record", "--jev-log", f"build/{name}.log"]
        return play(self.game, self.folder / name, text, *args, shots=shots, new=defaults, more={"LIVE_TWIN": "1", **({"LIVE_CONFIRM": "1"} if confirm else {}), **({"LIVE_DROP": lost} if lost else {}), **(more or {})})

    def once(self, name, text, scheme, *options, **how):
        """The same run is played once, whatever it is called. The key is everything that is given to the game."""
        key = (text, scheme, options, repr(sorted(how.items())), self.intro, str(self.game))
        if key not in self.kept:
            self.kept[key] = self(name, text, scheme, *options, **how)
        return self.kept[key]


@lru_cache(maxsize=8)           # a tour's runs are judged many times over, a spoiled copy of one of them each time
def twins(text):
    return [tuple(line.split()[1:]) for line in text.splitlines() if line.startswith("twin ")]


@lru_cache(maxsize=8)
def pictures(text):
    return {row[0]: row[2] for row in twins(text)}


def passes(run):
    """(pass, checksum of the game's memory, of its picture, of the button pictures in it, of the memory without the pad's record and
    the names of keys in messages, of the memory without those names) of every pass."""
    got = twins(ok(run).text)
    assert got, "no pass was printed"
    assert [int(g[0]) for g in got] == list(range(1, int(run.marks["end"]["pass"]) + 1)), (got[0], len(got), run.marks["end"]["pass"])
    return got


INNER = 1 if os.environ.get("PYTEST_XDIST_WORKER") else WORKERS        # a worker of `pytest -n` plays one game at a time


def side_by_side(play, jobs):
    with ThreadPoolExecutor(INNER) as pool:
        return list(pool.map(play, jobs))


def seen(run, mark):
    """All that is on the screen at a mark: the game's picture and what this program draws over it."""
    m = run.marks[mark]
    return [pictures(run.text)[m["pass"]], *(m[k] for k in ("overlay", "drawn", "stored", "page", "row", "sub", "bind"))]    # `drawn` has no colours: Off and On are lit by them


def first_difference(a, b):
    return next(((n, x, y) for n, (x, y) in enumerate(zip(a, b)) if x != y), (min(len(a), len(b)), "end", "end") if len(a) != len(b) else None)


def tour_runs(play, name, stops, scheme):
    """The three runs of a tour: the judged presses, the scheme's own keys, and the judged ones each too late for its mark."""
    first = stops[0][0]
    how = dict(card=first != "press-start", route=first.startswith("shop"))
    more = MASH if first == "talk" else ()
    jobs = [(name + part, tour(stops, scheme, **kind)) for part, kind in (("", {}), ("-own", dict(own=True)), ("-late", dict(late=True)))]
    return side_by_side(lambda job: play(*job, scheme, *more, **how), jobs)


def arrival(menu, k):
    """What the pad has at the mark `d` of a press in the judged, the own and the late run."""
    if k in TAKEN.get(menu, ""):
        return ["0000"] * 3
    return ["0000" if menu in LEAVES and k == "C" else BUTTONS[k], BUTTONS[k], "0000"]


def judge(play, name, stops, scheme):
    """What is wrong at each menu of a tour, by its name; {} when nothing is. A menu's passes are those from its first mark to the next menu's.
    1. On every pass the arrow keys and the click give the memory and the picture of the scheme's own keys (random_difference).
    2. Every press of MENUS reached the game: its button is down in the pad at its mark `d`, and is not in the late run (arrival()).
    3. The menu is the one of that name (PLACES), in all three runs.
    4. The presses that change the picture are those of the table: at `k` the late run has not had this one yet, and at the mark `s` before it both
       show the same, so nothing of an earlier press or menu is taken for its answer."""
    whole, own, late = tour_runs(play, name, stops, scheme)
    a, b = passes(whole), passes(own)
    passes(late)
    first = {menu: int(whole.marks[f"s_{menu}_{MENUS[menu][1][0]}"]["pass"]) for menu, _ in stops}
    clicks = [int(whole.marks[f"s_{menu}_C"]["pass"]) for menu, _ in stops]
    left = [range(click + 1, click + HOLD + 3) for (menu, _), click in zip(stops, clicks) if menu in LEAVES]
    found, wrong = list(differences(a, b, whole.marks, own.marks, clicks[0], [n for r in left for n in r], names=clicks[-1], late=0)), {}
    ends = [*list(first.values())[1:], len(a) + 1]
    for (menu, start), end in zip(first.items(), ends):
        presses, bad = MENUS[menu][1], {}
        here = [f for f in found if (f[0] in ("memory", "picture") and start <= int(f[1][0]) < end) or f[0][2:-2] == menu]
        found = [f for f in found if f not in here]
        if here:
            bad["different"] = here[0]
        for k in presses:
            pads = [run.marks[f"d_{menu}_{k}"]["pad"] for run in (whole, own, late)]
            if pads != arrival(menu, k):
                bad[f"{k} did not arrive"] = pads
        places = {place(menu, run.marks[f"s_{menu}_{presses[0]}"]) for run in (whole, own, late)}
        if places != {PLACES[menu]}:
            bad["another menu"] = places
        unlike = "".join(k for k in presses if seen(whole, f"s_{menu}_{k}") != seen(late, f"s_{menu}_{k}"))
        if unlike:
            bad["not the same before"] = unlike
        answers = "".join(k for k in presses if seen(whole, f"k_{menu}_{k}") != seen(late, f"k_{menu}_{k}"))
        if set(answers) != set(MENUS[menu][2]) - set(SILENT.get((menu, scheme), "")):
            bad["answers"] = answers
        if bad:
            wrong[menu] = bad
    if found:                                           # on the way to the first menu, or a mark or a pass that only one of them has
        wrong["elsewhere"] = found[0]
    return wrong


def test_the_card_is_made_once_whoever_asks_first(tmp_path):
    """Four who ask at once, as four workers do: each has the card, one made it. One that fails leaves it to the next."""
    cache, made, inside = [], [], []

    def make():
        inside.append(1)
        assert len(inside) == 1, "two at a time"
        time.sleep(.1)
        if not cache:
            made.append(1)
            if len(made) == 1:
                inside.pop()
                raise OSError("the first maker dies")
            cache.append("card")
        inside.pop()
        return cache[0]

    with ThreadPoolExecutor(4) as pool:
        asked = [pool.submit(made_once, tmp_path / "build/lock", make) for _ in range(4)]
    failed = [a for a in asked if a.exception()]
    assert len(failed) == 1 and isinstance(failed[0].exception(), OSError), [a.exception() for a in asked]
    assert [a.result() for a in asked if a not in failed] == ["card"] * 3 and len(made) == 2


def test_a_run_is_shared_only_when_all_that_the_game_is_given_is_the_same():
    """Runs.once: each input by itself, everything else the same. Its name is no input."""
    class Counted(Runs):
        def __init__(self, intro=False, game="a"):
            self.intro, self.game, self.kept, self.played = intro, game, {}, 0

        def __call__(self, *args, **how):
            self.played += 1
            return self.played

    play = Counted()
    base = (("a", "text", "1.0", "--option", "x=on"), dict(card=True, route=False))
    assert play.once(*base[0], **base[1]) == play.once("b", *base[0][1:], **base[1]) == 1
    hows = [dict(base[1], **{k: v}) for k, v in dict(card=False, route=True, lost="2", shots="s", defaults=True, confirm=True, intro=True, more={"A": "1"}).items()]
    others = [(("a", "text ", "1.0", "--option", "x=on"), base[1]), (("a", "text", "2.0", "--option", "x=on"), base[1]), (("a", "text", "1.0", "--option", "x=off"), base[1]),
              (("a", "text", "1.0"), base[1]), *((base[0], how) for how in hows)]
    assert [play.once(*args, **how) for args, how in others] == list(range(2, len(others) + 2))
    for field, now in (("intro", True), ("game", "b")):
        setattr(play, field, now)
        assert play.once(*base[0], **base[1]) == play.played and play.played == len(others) + (2 if field == "intro" else 3), field


@pytest.fixture(scope="module")
def runs(tmp_path_factory):
    return Runs(tmp_path_factory.mktemp("menus"), intro=False)


def delivered(text):
    """(menu, input) of every press of a tour's script, read from the words the player gets. The marks around a press say whose it is."""
    got, here = [], None
    for word in text.split():
        if word.startswith("=s_"):
            assert here is None, ("a press without its end", here)
            here = [word[3:], []]
        elif word.startswith("=k_"):
            assert here and here[0] == word[3:] and len(here[1]) == 1, ("not one press before its mark", word, here)
            got.append((word[3:-2], here[1][0]))
            here = None
        elif here and (word[0] == "+" or word in JUDGED.values()):
            here[1].append(word.lstrip("+"))
    assert here is None, ("a press without its end", here)
    return got


def undelivered(script=tour, tours=TOURS, menus=MENUS):
    """What is not as MENUS has it: every (menu, input, scheme) once, in the table's order, in the script of the tours."""
    wrong = []
    for scheme in SCHEMES:
        got = [press for stops in tours.values() for press in delivered(script(stops, scheme))]
        want = [(menu, JUDGED[k]) for menu, row in menus.items() for k in row[1]]
        wrong += [("missing", *press, scheme) for press in want if press not in got] + [("too many", *press, scheme) for press in got if got.count(press) > want.count(press)]
        wrong += [("order", menu, scheme) for menu in menus if [p for p in got if p[0] == menu] != [p for p in want if p[0] == menu]]
    return wrong


def test_the_tours_have_every_press_of_every_menu():
    assert undelivered() == []


def test_a_press_a_menu_or_a_scheme_that_is_left_out_is_told():
    """Each press of each menu and scheme taken out of the script by itself; a menu that is in no tour; one that is there twice; a new input in MENUS."""
    n = 0
    for name, stops in TOURS.items():
        for menu, _ in stops:
            for k in MENUS[menu][1]:
                for scheme in SCHEMES:
                    def without(some, now):
                        text = tour(some, now)
                        if some is not stops or now != scheme:
                            return text
                        gone = re.sub(rf"=s_{menu}_{k} .*?=k_{menu}_{k} ", "", text)
                        assert gone != text
                        return gone

                    assert ("missing", menu, JUDGED[k], scheme) in undelivered(without), (menu, k, scheme)
                    n += 1
    assert n == 2 * sum(len(row[1]) for row in MENUS.values())
    assert {w[:2] for w in undelivered(tours={**TOURS, "shop": TOURS["shop"][:1]})} == {("missing", "shop-list"), ("order", "shop-list")}
    assert ("too many", "talk", "Mouse", "1.0") in undelivered(tours={**TOURS, "more": TOURS["talk"]})
    wider = {**MENUS, "title-option": (MENUS["title-option"][0], "LC", "LC")}
    assert ("missing", "title-option", "Left", "2.0") in undelivered(menus=wider)
    with pytest.raises(AssertionError, match="not one press"):
        delivered("=s_shop_D .0 .1 .30 =k_shop_D")
    with pytest.raises(AssertionError, match="not one press"):
        delivered("=s_shop_D +Down .1 - .30 =k_shop_U")
    for cut in ("=s_shop_D +Down .1 - .30", "=s_shop_D +Down =s_shop_U +Up =k_shop_U"):
        with pytest.raises(AssertionError, match="without its end"):
            delivered(cut)


def group(name):
    """Tests that share runs go to one worker (tools/orch/mergetests.py: --dist loadgroup)."""
    return pytest.mark.xdist_group(f"menus-{name}")


@pytest.mark.parametrize("name, scheme", [pytest.param(n, s, id=f"{n}-{s}", marks=group(f"{n}-{s}")) for n in TOURS for s in SCHEMES])
def test_a_click_and_the_arrow_keys_are_the_scheme_s_own_keys(runs, name, scheme):
    assert judge(runs.once, f"{name}-{scheme}", TOURS[name], scheme) == {}


def altered(run, row=None, column=None, value=None, marks=()):
    """A copy of a real run with one word of one pass changed, or fields of marks: (mark, field, value)."""
    other = copy.copy(run)
    other.marks = copy.deepcopy(run.marks)
    for mark, field, now in marks:
        assert other.marks[mark][field] != now
        other.marks[mark][field] = now
    if row is not None:
        line, = re.findall(rf"^twin {row} .*$", run.text, re.M)
        words = line.split()
        assert words[column + 1] != value
        words[column + 1] = value
        other.text = run.text.replace(line + "\n", " ".join(words) + "\n")
    return other


@pytest.mark.parametrize("name, scheme", [pytest.param(n, s, id=f"{n}-{s}", marks=group(f"{n}-{s}")) for n in TOURS for s in SCHEMES])
def test_a_fault_at_one_menu_is_told_there_and_hides_none(runs, name, scheme):
    """The real runs of each tour, one of them spoiled at one menu: the judgement names that menu, what is wrong there and no other menu; spoiled at
    all of them it names all."""
    real, stops = {}, TOURS[name]

    def keep(run, *args, **how):
        real[run] = runs.once(run, *args, **how)
        return real[run]

    assert judge(keep, f"{name}-{scheme}", stops, scheme) == {}
    whole, own, late = (f"{name}-{scheme}{part}" for part in ("", "-own", "-late"))
    told = lambda which, run: judge(lambda n, *a, **h: run if n == which else real[n], whole, stops, scheme)
    spoiled = real[whole]
    for menu, _ in stops:
        presses, answers = MENUS[menu][1], set(MENUS[menu][2]) - set(SILENT.get((menu, scheme), ""))
        first = int(real[whole].marks[f"s_{menu}_{presses[0]}"]["pass"])
        for which in (whole, own):
            assert {m: set(bad) for m, bad in told(which, altered(real[which], first + 1, 5, "wrong")).items()} == {menu: {"different"}}, which
        spoiled = altered(spoiled, first + 1, 5, "wrong")
        if presses != "C":                             # after a click the names are not the same before the next key
            assert set(told(whole, altered(real[whole], first + 20, 2, "wrong"))[menu]) == {"different"}
        for k in presses:
            for which in (whole, own, late):
                pad = "0800" if arrival(menu, k)[(whole, own, late).index(which)] == "0000" else "0000"
                assert told(which, altered(real[which], marks=[(f"d_{menu}_{k}", "pad", pad)])).keys() == {menu}, (which, k)
            mark = f"k_{menu}_{k}"
            at = int(real[late].marks[mark]["pass"])
            if k in answers:                           # the late run made to show there what the other one does
                picture, *rest = seen(real[whole], mark)
                same = [(mark, f, v) for f, v in zip(("overlay", "drawn", "stored", "page", "row", "sub", "bind"), rest) if real[late].marks[mark][f] != v]
                row = (at, 2, picture) if seen(real[late], mark)[0] != picture else ()
                found = told(late, altered(real[late], *row, marks=same))
                assert found.keys() == {menu} and set(found[menu]) == {"answers"} and set(found[menu]["answers"]) == answers - {k}, (k, found)
            else:
                found = told(late, altered(real[late], at, 2, "wrong"))
                assert found.keys() == {menu} and set(found[menu]["answers"]) == answers | {k}, (k, found)
            found = told(late, altered(real[late], int(real[late].marks[f"s_{menu}_{k}"]["pass"]), 2, "wrong"))
            assert found == {menu: {"not the same before": k}}, (k, found)
        for which in (whole, own, late):
            field = PLACES[menu].split("=")[0]
            assert set(told(which, altered(real[which], marks=[(f"s_{menu}_{presses[0]}", field, "99")]))[menu]) >= {"another menu"}, which
    assert told(whole, spoiled).keys() == {menu for menu, _ in stops}


@group("choice-2.0")
@pytest.mark.parametrize("wrong", ["later", "twice", "never", "answer"])
def test_a_choice_that_goes_another_way_is_refused(runs, wrong):
    """The nearest wrong clicks at the choice, whose answer has a key's name in it: one pass late, a second one, none at all, and one in the right pass on
    the other answer. All scripts last as long as the right one (.N is N + 1 passes, a key 17, KEY:N N + 3)."""
    good, own = tour(TOURS["choice"], "2.0"), runs.once("choice-2.0-own", tour(TOURS["choice"], "2.0", own=True), "2.0", card=True, route=False)
    click = "=s_choice_C +Mouse .1 =d_choice_C - .11 .30"
    old, new = {"later": (click, click.replace("+", ".0 +").replace(".30", ".29")), "twice": (click, click.replace(".30", "Mouse .13")),
                "never": (click, click.replace("+Mouse", ".0")), "answer": (".32 " + click, "Right:4 .25 " + click)}[wrong]
    assert good.count(old) == 1
    judged = runs(f"wrong-{wrong}", good.replace(old, new), "2.0")
    a, b, at = passes(judged), passes(own), int(ok(own).marks["s_choice_C"]["pass"])
    assert len(a) == len(b) and judged.marks["s_choice_C"]["pass"] == own.marks["s_choice_C"]["pass"]
    # from the click on, not only by the press before it, and by what the game computes, not by a mark's pass
    found = random_difference(a[at:], b[at:], own.marks, own.marks, at, (), late=0)
    assert found is not None and found[0] in ("memory", "picture"), found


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


def differences(a, b, judged, own, click, leaving, names=None, late=None):
    """The differences of two runs, one after the other. One definition: what every mark says is the same, and on every pass so are the game's memory and
    picture, but for the names of keys: a click shows the mouse's, a key the keyboard's. `leaving`: the passes in which the press that left the text is
    still held; there the pad's record differs too (the click is let go, the key is not), and nothing else.
    From the click on the memory is judged on every pass without those names: a message that is over leaves its sprites, names and all, in a buffer
    nobody reads, for as long as nothing is written over them. The names are judged by what is seen, the picture, which may show the other device's
    only so long: a pass is printed at the top of the game's loop (src/main/game.c), where the new names are there at once; a message is drawn one
    pass after it is written, so the two pictures there, drawn in passes n-1 and n-2, are of the messages of n-2 and n-3. With the same names on the
    button pictures since pass n-3 the picture must be the same. A tour is judged harder: `names`, the click up to which the memory is the same with
    its names too (a key after a click brings the keyboard's back), and `late`, 0: no menu of a tour has a message that is a pass behind."""
    names, late = click if names is None else names, NAMES_PICTURE if late is None else late
    if judged.keys() != own.keys():
        yield "marks", sorted(set(judged) ^ set(own)), None
        return
    for m in own:
        for k in PLACE:
            if judged[m][k] != own[m][k]:
                yield m, k, judged[m][k], own[m][k]
    if len(a) != len(b):
        yield "passes", len(a), len(b)
        return
    since = 0                   # the first pass from which on the button pictures are the same
    for n, (x, y) in enumerate(zip(a, b)):
        if x[3] != y[3]:
            since = n + 1
        if int(x[0]) in leaving:
            if x[4] != y[4]:
                yield "memory", x, y
        elif x[5] != y[5] or (x[1] != y[1] and int(x[0]) < names):
            yield "memory", x, y
        if x[2] != y[2] and (int(x[0]) < click or n - since >= late):
            yield "picture", x, y


def random_difference(*runs, **how):
    """The first of them, or None."""
    return next(differences(*runs, **how), None)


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


@pytest.mark.parametrize("seed", [pytest.param(seed, marks=group(f"random-{seed}")) for seed in (1, 2, 3)])
def test_random_presses_at_a_choice_are_the_scheme_s_own_keys(runs, seed):
    assert random_difference(*random_runs(lambda name, text: runs.once(name, text, "2.0"), seed)[0]) is None


@group("random-2")
def test_a_name_of_the_other_device_that_stands_too_long_is_refused(runs):
    """Real runs in which a message with a name is on the screen when a key follows the click. The picture is then made to differ in the last pass it
    may, and in the next one; and the memory without the names may not differ even in the first."""
    (a, b, *rest), _ = random_runs(lambda name, text: runs.once(name, text, "2.0"), 2)
    back = next(n for n in range(1, len(a)) if a[n - 1][3] != b[n - 1][3] and a[n][3] == b[n][3] and a[n][2] != b[n][2])
    assert all(a[n][3] == b[n][3] for n in range(back, back + NAMES_PICTURE + 1)), "another click too soon"
    for column, n, kind in ((2, back + 2, None), (2, back + 3, "picture"), (5, back, "memory")):
        wrong = [*a[:n], (*a[n][:column], "wrong", *a[n][column + 1:]), *a[n + 1:]]
        found = random_difference(wrong, b, *rest)
        assert (found and (found[0], found[1][0])) == (kind and (kind, a[n][0])), (column, n - back, found)


@group("random-1")
def test_a_random_click_too_late_is_refused(runs):
    """The first click of seed 1 comes one pass late; everything after it is in time again."""
    def late(text):
        head, tail = text.split("=click ")
        return head + "=click .0 " + re.sub(r" \.(\d+)", lambda m: f" .{int(m[1]) - 1}", tail, count=1)

    assert not re.match(r"\S+ \.0 ", random_words(1, False)[0].split("=click ")[1])
    assert random_difference(*random_runs(lambda name, text: runs.once(name, text, "2.0"), 1, late)[0]) is not None


def test_only_the_pads_record_may_differ_while_the_press_that_left_the_text_is_held(runs):
    """Seed 12: its second press, a Cross held for 6 passes, leaves the text while it is still down (seeds 1 to 3 never do). In play the click is let go
    and the key is not, so the pad's record differs in some of the 9 passes the press lasts, and nothing else does, nor anything after them."""
    (a, b, judged, own, *rest), left = random_runs(lambda name, text: runs.once(name, text, "2.0"), 12)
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


# What the comparison above must refuse. The base is one real judgement of the title's menu; then one of its runs is played again and goes wrong.
BASE_MENU, BASE_STOPS = "title-1.0", TOURS["title"]
PARTS = ("", "-own", "-late")              # the judged run, the scheme's own, the one whose presses come too late


@pytest.fixture(scope="module")
def base(runs):
    """The three real runs by name, which the comparison accepts."""
    kept = {}

    def keep(name, *args, **how):
        kept[name] = runs.once(name, *args, **how)
        return kept[name]

    assert judge(keep, BASE_MENU, BASE_STOPS, "1.0") == {} and set(kept) == {BASE_MENU + part for part in PARTS}
    return kept


def judge_with(base, wrong):
    """The same judgement; `wrong` has the runs that take the place of real ones: a Live, or what plays it."""
    def player(name, *args, **how):
        run = wrong.get(name, base[name])
        return run(name, *args, **how) if callable(run) else run
    return judge(player, BASE_MENU, BASE_STOPS, "1.0")


@group("title-1.0")
@pytest.mark.parametrize("part", PARTS)
@pytest.mark.parametrize("last, code", [(" ?menu", 7), (" *quit .60", 0)], ids=["state-never-comes", "window-closed"])
def test_a_run_that_ends_before_its_script_is_refused(runs, base, last, code, part):
    """The game's menu never opens at the title: the player gives up. A closed window ends the program with exit code 0. Every mark judged is there.
    One such run stands for each of the three: giving up takes 9,000 passes, and what is refused is the end that is missing, whatever keys came before."""
    seen_runs = []

    def early(name, text, *args, **how):
        seen_runs.append(runs.once(BASE_MENU + "-early" + last.strip(" ?*").replace(" ", ""), tour(BASE_STOPS, "1.0") + last, *args, **how))
        return seen_runs[-1]

    with pytest.raises(AssertionError):
        judge_with(base, {BASE_MENU + part: early})
    run, = seen_runs
    assert run.code == code and "end" not in run.marks and set(run.marks) == set(base[BASE_MENU].marks) - {"end"}, (run.code, set(run.marks), run.errors[-900:])


@group("title-1.0")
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


@group("title-1.0")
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
        words += ["-", f"=r{seed}_{n}"]
    return " ".join(words) + " "


def test_in_play_the_arrow_keys_do_nothing_in_scheme_2(runs):
    with_arrows, without = side_by_side(lambda a: runs(f"play-{a}", CITY.format(**OWN["2.0"]) + "".join(random_play(seed, "2.0", a) for seed in (1, 2, 3)), "2.0"), (True, False))
    a, b = passes(with_arrows), passes(without)
    for seed in (1, 2, 3):
        marks = [m for k, m in with_arrows.marks.items() if k.startswith(f"r{seed}_")]
        assert len(marks) == 60 and {m["owner"] for m in marks} == {"0"} and len({(m["x"], m["z"]) for m in marks}) > 20      # all of it was play
    assert first_difference([x[:2] for x in a], [x[:2] for x in b]) is None          # the game's memory: always
    assert next(((x, y) for x, y in zip(a, b) if x[3] == y[3] and x[2] != y[2]), None) is None    # an arrow is a key: the button pictures leave the mouse's names
    assert sum(x[3] == y[3] for x, y in zip(a, b)) > len(a) / 2


# the last press in a menu or text box, held on into what comes after it: how to get there, how long the way out takes at most
EXITS = {
    "new-game": (TITLE, 240),
    "answer": ("scene~{C} .60 Return .30 {C}:120 .10 ?free text~{U} .60 @8~{C}:800 .60 {R} .20 ", 120),      # on from "new-game"
    "continue": (LOAD + "{C} .900 {C} .120 ", 900),
    "close-start": (START + "{U} .20 ", 120),
}
RUN = {"new-game": ("new-game", "answer"), "answer": ("new-game", "answer"), "continue": ("continue",), "close-start": ("close-start",)}      # the exits of its run


def way_out(out, scheme, held):
    reach, wait = EXITS[out]
    now, then = (".0", "*up") if held else ("*up", ".0")
    return reach.format(**OWN[scheme]) + f"=in_{out} *down .4 {now} .{wait} =out_{out} {then} .20 *down .3 =again_{out} *up .30 =left_{out} "


def confirmation(run):
    rows = passes(run)
    fields = [line.split() for line in run.text.splitlines() if line.startswith("confirm ")]
    assert len(fields) == len(rows), ("confirm count", len(fields), len(rows))
    out = []
    for (tag, n, memory, bits), row in zip(fields, rows):
        assert n == row[0] and re.fullmatch("[0-9a-f]{16}", memory) and 0 <= int(bits) < 4096, ("confirm row", n, row[0])
        out.append((n, memory, row[2], int(bits)))
    return out


def compare_confirm(out, held, tap, start, *, key=False, defaults=False):
    """`start`: the pass of the mark before the press. The load's own passes are counted from there."""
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
        frame = int(n) - start
        if out == "continue" and frame >= 7:
            # Fixed Cross transitions from the load trace. Space remains down
            # in gameplay. A held menu click stops feeding Cross at handoff.
            handoff = 203 if defaults else 204
            release = 910 if key else handoff
            expected = 1011 if frame == 7 else 999 if frame < release else 2036 if frame == release else 992
            if key and handoff <= frame < release:
                expected |= 0x800
                if frame == release - 1:
                    expected &= ~1
            assert delta == expected, (out, n, delta, expected, changed)
        else:
            assert delta & ~31 == 0, (out, n, delta, changed)


def before(held, tap, mark):
    """The pass of a mark, the same one in both runs."""
    n, = {int(ok(run).marks[mark]["pass"]) for run in (held, tap)}
    return n


@pytest.mark.parametrize("out, scheme", [pytest.param(o, s, id=f"{o}-{s}", marks=group(f"exit-{RUN[o][0]}-{s}")) for o in EXITS for s in SCHEMES])
def test_a_click_held_out_of_a_menu_does_nothing_more(runs, out, scheme):
    """One definition: the click that leaves a menu, held on, gives the same game as the same click let go at once. The next one counts again.
    The card screen remembers Cross in its last copy after a load. With the intro: what it leaves in Mega Man's record decides when a load hands over."""
    held, tap = side_by_side(lambda now: runs.once(f"exit-{RUN[out][0]}-{scheme}-{now}", "".join(way_out(o, scheme, now) for o in RUN[out]), scheme, confirm=True,
                                                   intro=out != "close-start"), (True, False))
    for run in (held, tap):
        first, last, again = (ok(run).marks[f"{mark}_{out}"] for mark in ("in", "out", "again"))
        assert first["owner"] != "0" and last["owner"] == "0", (first, last)
        assert last["pad"] == "0000" and again["pad"] == ("8000" if scheme == "2.0" else "0000"), (last, again)
    if out == "continue":
        compare_confirm(out, held, tap, before(held, tap, "in_continue"))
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
    held, tap = (runs(f"exit-key-{out}-{scheme}-{defaults}-{pad}-{n}", text.format(*ups), scheme, defaults=defaults, confirm=True)
                 for n, ups in enumerate([(".0", f"{button}:0"), (f"{button}:0", ".0")]))
    for run, mask in ((held, "4000"), (tap, "0000")):
        entry_marks(run, scheme, defaults, mask)
        for mark in ("in", "out", "end"):
            state = run.marks[mark]
            opts = state["options"]
            print(out, scheme, button, mark, state["pass"], opts, state["pad"])
    start = before(held, tap, "in")
    compare_confirm(out, held, tap, start, key=True, defaults=defaults)
    if out == "continue" and scheme == "2.0":
        with pytest.raises(AssertionError) as failure:
            compare_confirm(out, held, tap, start, key=True, defaults=not defaults)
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
        for prefix, field, wrong in (("confirm", 1, str(start + 204)), ("confirm", 2, None),
                                     ("confirm", 3, "4096"), ("confirm", 3, None),
                                     ("twin", 3, None), ("confirm", 0, "missing")):
            row, = [s for s in held.text.splitlines() if s.startswith(f"{prefix} {start + 205} ")]
            parts = row.split()
            if wrong is None:
                if prefix == "confirm" and field == 3:
                    wrong = str(int(parts[field]) ^ 64)
                else:
                    wrong = f"{int(parts[field], 16) ^ 1:016x}"
            parts[field] = wrong
            damaged = Live(held.text.replace(row, " ".join(parts)), held.errors, held.code)
            with pytest.raises(AssertionError) as failure:
                compare_confirm(out, damaged, tap, start, key=True, defaults=defaults)
            print("refused", prefix, field, str(failure.value)[:140])


if __name__ == "__main__":      # FOLDER [TOUR...]: plays the tours and prints what is wrong at each menu; for a new row of the table
    here = Path(sys.argv[1]).resolve()
    here.mkdir(parents=True, exist_ok=True)
    player = Runs(here, intro=False)
    for name in sys.argv[2:] or TOURS:
        for scheme in SCHEMES:
            played = {}

            def keep(run, *args, **how):
                played[run] = player(run, *args, **how)
                return played[run]

            print(name, scheme, judge(keep, f"{name}-{scheme}", TOURS[name], scheme) or "as the table has it", flush=True)
            for menu, _ in TOURS[name]:
                at = played[f"{name}-{scheme}"].marks[f"s_{menu}_{MENUS[menu][1][0]}"]
                print("  ", menu, *(f"{f}={at[f]}" for f in "owner main title title_sub cursor step card page row sub ops leaves".split()), flush=True)
