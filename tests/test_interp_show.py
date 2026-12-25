"""N5: the picture of every present (src/pc/features/interp/show.c). The oracle is a VRAM of two buffers kept here: it knows which pass each
buffer really holds and judges what was shown by it, not by what the module says."""
from fractions import Fraction
from pathlib import Path
import random
import subprocess

import pytest

SRC = Path("src/pc/features/interp")
DISPLAY, BLEND, FULL, HOLD = range(4)
NAMES = ("DISPLAY", "BLEND", "FULL", "HOLD")
OK, FIRST, OTAG, ENV, MENU, INTERVAL, RESET = 0, 1, 3, 4, 6, 12, 13


def build(tmp, source=None):
    path = tmp / "show.c"
    path.write_text(source or (SRC / "show.c").read_text())
    exe = tmp / "driver"
    subprocess.run(["cc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-I", str(SRC), "tests/interp_show.c", str(path), str(SRC / "pace.c"),
                    str(SRC / "eligible.c"), "-o", str(exe)], check=True, timeout=60)
    return exe


@pytest.fixture(scope="module")
def driver(tmp_path_factory):
    return build(tmp_path_factory.mktemp("show"))


class Game:
    """The frame loop as src/main/game.c has it: wait, flip to the pass before, draw this one, turn the buffers."""

    def __init__(self):
        self.events, self.truth, self.reasons = [], [], {}
        self.vram = {0: None, 256: None}
        self.display, self.number, self.draw = 0, 0, 256

    def add(self, op, *args, **truth):
        self.events.append(" ".join(map(str, [op, *args, *[0] * (5 - len(args))])))
        self.truth.append((op, truth))

    def present(self, turns, plain=True, missing=0):
        self.add("P", self.display, int(plain), missing, turns or 0, int(turns is not None), plain=plain, display=self.display, vram=dict(self.vram),
                 missing=missing, turns=turns)

    def step(self, waits, *, verdict=OK, on=True, plain=True, flip=True, walk=True, fails=0, late=0, missed=0, unready=(), away=False):
        self.number += 1
        self.add("T", self.number, self.draw, verdict, int(plain) | 2 * on, on=on)
        # what the frame loop will turn to at the end of this wait; a loading screen (`away`) has changed it already
        turns = (self.display if away else 256 - self.draw) if flip else None
        for k in range(waits):
            self.present(turns, plain, unready[k] if k < len(unready) else 0)
        for _ in range(missed):
            self.add("M")
        if flip:
            self.display = turns
            self.add("F", self.display)
        for _ in range(late):               # a vblank between the flip and the walk
            self.present(self.display, plain)
        self.vram[self.draw] = self.number if walk and plain else None
        self.add("W", int(walk), fails, walk=walk, fails=fails, number=self.number)
        self.draw = 256 - self.draw

    def run(self, exe):
        out = subprocess.run([exe], input="\n".join(self.events) + "\n", text=True, capture_output=True, check=True, timeout=60).stdout.splitlines()
        assert len(out) == len(self.events)
        return judge(self, out)


def judge(game, out):
    shown, position, on, walk, seeds, good = [], None, False, 0, 0, 0
    for n, (row, (op, t)) in enumerate(zip(out, game.truth, strict=True)):
        where = (n, game.events[max(0, n - 12):n + 1], row)
        if op == "T":
            on = t["on"]
        elif op == "F":
            seeds = int(row)
            assert seeds <= 3 and (on or not seeds), where
        elif op == "W":
            *times, reason = row.split()
            game.reasons[t["number"]] = int(reason)
            if t["walk"]:
                walk = t["number"]
            assert len(times) <= seeds, ("more drawn than asked for", where)
            good = len(times) - (t["fails"] == len(times) and t["fails"] > 0)
            assert times == [f"{float(Fraction(k, seeds + 1)):.4f}" for k in range(1, len(times) + 1)], where
            assert t["walk"] or not times, where
            seeds = 0
        elif op == "P":
            kind, step, y, known, a, b, refused = map(int, row.split())
            assert not refused, where
            truth = t["vram"][y]
            if kind == BLEND:
                assert t["plain"] and 1 <= step <= good and step != t["missing"], ("no such picture", where)
                assert (a, b) == (walk - 1, walk) and t["vram"][y] == walk, ("wrong pair", where)
                at = a + Fraction(step, good + 1)
                assert position is None or at > position, ("repeated or back", where)
            if kind in (BLEND, FULL):
                assert t["vram"][t["display"]] == walk or (t["turns"] is not None and t["vram"][t["turns"]] == walk), ("the game turns elsewhere", where)
            if kind != BLEND:
                assert not step and (kind != DISPLAY or y == t["display"]), where
                assert (known, a, b) == ((1, truth, truth) if truth is not None and t["plain"] else (0, 0, 0)), ("wrong pass", where)
                assert kind == DISPLAY or t["plain"], where
                at = truth if t["plain"] else None
            if at is not None and position is not None and at < position:
                newest = -(-position // 1)
                assert newest not in t["vram"].values(), ("step back", position, at, where)
            position = at
            shown.append((kind, step, a, b))
    return shown


@pytest.mark.parametrize("p", [2, 3, 4])
def test_even_play_shows_every_step_once(driver, p):
    g = Game()
    for _ in range(50):
        g.step(p)
    shown = g.run(driver)
    assert shown[2 * p:] == [row for n in range(2, 50) for row in [*((BLEND, k, n - 1, n) for k in range(1, p)), (FULL, 0, n, n)]]


@pytest.mark.parametrize("waits,kwargs,kinds", [
    (1, {}, {DISPLAY}), (5, {}, {DISPLAY}), (2, {"on": False}, {DISPLAY}), (2, {"verdict": MENU}, {DISPLAY}), (2, {"plain": False}, {DISPLAY}),
    (2, {"flip": False}, {DISPLAY}), (2, {"missed": 1}, {DISPLAY}), (2, {"fails": 1}, {DISPLAY}), (3, {"fails": 2}, {DISPLAY}),
    (2, {"walk": False}, {DISPLAY}), (1, {"late": 1}, {DISPLAY}), (2, {"unready": (1,)}, {FULL}),
    (2, {"away": True}, {DISPLAY}),
])
def test_what_is_not_even_play_shows_the_games_own_display(driver, waits, kwargs, kinds):
    g = Game()
    for _ in range(20):
        g.step(waits, **kwargs)
    shown = {row[0] for row in g.run(driver)[2 * waits + 2:]}
    assert shown == kinds, [NAMES[k] for k in shown]


REASONS = [({"on": False}, 2, FIRST), ({"verdict": MENU}, 2, MENU), ({"flip": False}, 2, ENV), ({"walk": False}, 2, OTAG), ({}, 1, INTERVAL),
           ({}, 5, INTERVAL), ({"missed": 1}, 2, RESET), ({"plain": False}, 2, RESET), ({"fails": 1}, 2, RESET), ({}, 3, OK)]


@pytest.mark.parametrize("fault,waits,reason", REASONS)
def test_the_reason_the_log_gives(driver, fault, waits, reason):
    """One odd pass in even play."""
    g = Game()
    for n in range(1, 21):
        g.step(waits if n == 10 else 2, **(fault if n == 10 else {}))
    g.run(driver)
    assert g.reasons[9] == OK and g.reasons[10] == reason, ("reason", fault, waits, g.reasons)


@pytest.mark.parametrize("p", [2, 3, 4])
@pytest.mark.parametrize("at", range(6))
def test_one_fault_costs_no_step_back(driver, p, at):
    """One uneven pass of each kind in even play: judge() looks for the step back, and the play is even again three passes later."""
    for fault in ({"on": False}, {"verdict": MENU}, {"flip": False}, {"walk": False}, {"fails": 1}, {"late": 1}, {"missed": 1}, {"plain": False},
                  {"unready": (1,)}, {"away": True}):
        for waits in range(0, 7):
            g = Game()
            for n in range(20):
                g.step(waits if n == at + 5 else p, **(fault if n == at + 5 else {}))
            assert {row[0] for row in g.run(driver)[-3 * p:]} == {BLEND, FULL}, (fault, waits)


@pytest.mark.parametrize("seed", range(12))
def test_random_orders(driver, seed):
    rng = random.Random(seed)
    g = Game()
    on = True
    for _ in range(6000):
        on = on != (rng.random() < .03)
        odd = rng.random() < .3
        g.step(rng.choice([2, 2, 2, 3, 4]) if not odd else rng.randrange(8), on=on, verdict=rng.choice([OK, OK, OK, MENU, FIRST]) if odd else OK,
               flip=not odd or rng.random() > .2, away=odd and rng.random() < .2, walk=not odd or rng.random() > .2, plain=not odd or rng.random() > .1,
               fails=rng.choice([0, 0, 1, 2]) if odd else 0, late=rng.choice([0, 0, 1]) if odd else 0, missed=rng.choice([0, 0, 1]) if odd else 0,
               unready=[rng.randrange(4) for _ in range(4)] if odd and rng.random() < .3 else ())
    shown = g.run(driver)
    counts = [sum(row[0] == kind for row in shown) for kind in range(4)]
    print(seed, counts)
    assert min(counts[:HOLD]) > 0 and counts[BLEND] > 2000 and not counts[HOLD]      # pace.c's HOLD is the game's own display here


@pytest.mark.parametrize("old,new,said", [
    ("(double)step / interval", "(double)step / (interval + 1)", ""),
    ("s->pace.elapsed > 4", "s->pace.elapsed > 40", ""),
    ("if (s->gap) return PC_INTERP_RESET;", "", ""),
    ("draw->ready(draw->user, out->frame.step)", "draw->ready != NULL", "no such picture"),
    ("s->whole != s->pace.pass && ", "", "repeated or back"),
    ("!(next.plain && next.x == walked->x && next.y == walked->y)", "!next.plain", "the game turns elsewhere"),
    ("!(next.plain && next.x == walked->x && next.y == walked->y)", "!(next.x == walked->x && next.y == walked->y)", "the game turns elsewhere"),
    ("walked && s->plain);", "true);", "wrong pass"),
    ("if (!s->on || !s->pace.anchored)", "if (!s->pace.anchored)", ""),
    ("if (step < interval) reason = PC_INTERP_RESET;", "", "FULL"),
    ("if (!s->flipped) reason = PC_INTERP_SKIP_ENV;", "if (0) ;", "reason"),
    ("s->pace.pass) walked", "s->pace.pass - 1) walked", ""),
])
def test_planted_faults(tmp_path, old, new, said):
    source = (SRC / "show.c").read_text()
    assert source.count(old) == 1, old
    exe = build(tmp_path, source.replace(old, new))
    red = []
    for check in (lambda: [test_even_play_shows_every_step_once(exe, p) for p in (2, 3, 4)],
                  lambda: [test_what_is_not_even_play_shows_the_games_own_display(exe, *case) for case in
                           ((5, {}, {DISPLAY}), (2, {"on": False}, {DISPLAY}), (2, {"missed": 1}, {DISPLAY}), (2, {"flip": False}, {DISPLAY}),
                            (2, {"fails": 1}, {DISPLAY}), (3, {"fails": 2}, {DISPLAY}))],
                  lambda: [test_the_reason_the_log_gives(exe, *case) for case in REASONS],
                  lambda: [test_random_orders(exe, seed) for seed in range(3)]):
        try:
            check()
        except (AssertionError, subprocess.CalledProcessError) as e:
            red.append(str(e))
    assert red and any(said in r for r in red), (old, red)
    print("PLANTED", old, "->", red[0].splitlines()[0][:200])


@pytest.mark.parametrize("hertz", [50, 60, 75, 100, 120, 144, 165, 240])
def test_display_rates(driver, hertz):
    """The window is given one picture every 1/60 s. A display of another rate shows, at each refresh of its own, the newest one it was given
    (mailbox). Said of each rate: how many of the 60 pictures a second are seen, how often one stays, and never one out of order."""
    g = Game()
    for _ in range(302):
        g.step(2)
    given = [a + Fraction(step, 2) if kind == BLEND else Fraction(b) for kind, step, a, b in g.run(driver)[4:604]]
    assert len(given) == 600
    seen = [int(Fraction(n * 60, hertz)) for n in range(hertz * 10)]
    stays = [seen.count(n) for n in range(600)]
    assert all(given[a] <= given[b] for a, b in zip(seen, seen[1:]))
    assert len({given[n] for n in seen}) == min(600, 10 * hertz)
    least, most = hertz // 60, -(-hertz // 60)
    assert set(stays) <= {least, most}
    print(f"{hertz} Hz: {len(set(seen)) / 10:g} of 60 pictures a second seen, each for {min(s for s in stays if s)} to {max(stays)} refreshes")
