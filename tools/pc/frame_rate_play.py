#!/usr/bin/env python3
"""The game's replays at 30 and at 60 FPS (docs/design-2.0/interpolation.md, "N5 and N6 as built"; task m7-pace60x20a).

    .venv/bin/python tools/pc/frame_rate_play.py [--moments FILE [--press-file FILE]] [--only NAME ...] [--scale 2] [--seeds 11]
                                                 [--random-passes N] [--switches N] [--option KEY=VALUE ...] [--expect KIND ...]
                                                 [--pixels FIRST:LAST] [--out build/pc/framerate] [--program build/pc/pc_game]
                                                 [--timeout SECONDS] [--jobs 3]

Needs `make pc-vk-game`, the disc image and a Vulkan driver (the CPU one will do). The window is on SDL's offscreen driver; every vblank's
window pixels go to the --pace-log as a hash. Per group of moments and seed three runs with one input (the moments' script, then random
presses): the row at 30, at 60, and switched --switches times at random passes.

THE DEFINITION (the twin test): the same input at 30, at 60 and switched gives the same game RAM on every pass, the same RAM hash chain and
the same sound, sample for sample. No exception.

THE PICTURES, judged against the 30 run's window and not against what the program says of itself:
  - `display`: the window equals the 30 run's at the same vblank;
  - `full` of pass N: it equals what the 30 run's window shows while N is on its display. That is one vblank later, so the run's very last
    picture can have no partner: that one, and only when it is the pass after the 30 run's last, is counted as `past the end`.
    With fast loading the 30 run may leave out the very vblanks on which pass N was due. Then a fourth run at 30 is played with
    MML_SHOW_LOADING=1, which leaves none out; it must equal the 30 run in RAM, sound and every picture both have, and it is asked
    only about passes the 30 run never showed;
  - `blend`: the window took the step that was chosen; it lies between the passes N-1 and N, at growing times, each once, and the 30 run
    comes to show N too (the same exception at the end, and the same fourth run): else it would be a way to a picture the game takes back;
  - a loading screen keeps the last pass N on the display and draws nothing into its buffer, so the log has no number for it. The first
    picture without a number, one vblank after N-1, is then what 30 shows for N: `full` N must equal it, and the way to N counts only
    in a run that shows N finished too;
  - while a skipped scene runs fast the window is black with a prompt, and it is drawn 30 times a second by the wall clock, not by the
    vblank (src/pc/sdl/video.c, UNPACED_NS): there a window must be one the 30 run has in that stretch, or, before the first of them, the one
    that stood when the stretch began. Which vblanks those are is read from the 30 run (dark_run), and it must have exactly one stretch;
  - no picture is older than the one before it, but where the game itself shows an older one (the 30 run's display at that vblank);
  - in the 30 run every picture is `display`.
THE PIXELS IN BETWEEN. The rules above say of a blend only when it is shown. --pixels FIRST:LAST (passes; the player should move there) looks at
the picture itself: a run at 30, without a window, draws the picture half way between two passes a second way (--between-draw: at the next flip,
when both passes are over, on a picture of its own; judge_pixels). Where the window showed another time of the way (a pass of three or four
vblanks has thirds or quarters), one more such run draws the pictures at that time (--between-at). Every blend on the way to a pass of FIRST to
LAST, both included, must be that picture to the last bit, every finished pass the game's own, and enough of them must differ from both their
neighbours. Where a pass ends or begins in the middle of an upload to the VRAM the second drawing cannot be made (SPLIT): no run of the game
has met that, and a blend without its second drawing is a failure whatever the reason. Without --pixels, and outside its passes, only the order
of the pictures in between is checked, and the `window` line says so.

Anything the log lacks (a vblank, a hash, a pass the 30 run never showed, the last line) is a failure, not a skip.

Printed: the kinds and reasons counted, the input delay (vblanks from the pads' reading, right after the walk of pass N-1, to the first
picture with N in it and to N itself), and the time an in-between picture took. --expect KIND: a run at 60 without one is a failure.

Last line `pc-frame-rate: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed, 2 setup error."""
import argparse
import hashlib
import os
import random
import re
import statistics
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import between_check  # noqa: E402
import frame_card  # noqa: E402
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import scale_play as sp  # noqa: E402
import vk_shadow as vs  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
CLOCK = re.compile(r"clock=(\d+) vblank=\d+ pass=(\d+) shown=(\w+) t=(\d+)/(\d+) reason=(\S+) on=([01]) from=(-|\d+) to=(-|\d+) step=(\d+) "
                   r"took=(\d+) instead=(\S+) window=([0-9a-f]{40})")
WALK = re.compile(r"walk=(\d+) after=(\d+) flipped=([01]) interval=(\d+) reason=(\S+) copies=(\d) on=([01]) ns=(\d+)")
SHOW_LOADING = "MML_SHOW_LOADING"       # src/pc/game/frontend.c
NOTHING = re.compile(r"clock=(\d+) nothing")


class Row:
    def __init__(self, m):
        self.clock, self.kind, self.reason, self.on = int(m[1]), m[3], m[6], m[7] == "1"
        self.t = Fraction(int(m[4]), int(m[5]))
        self.known = m[9] != "-"
        self.a, self.b = (int(m[8]), int(m[9])) if self.known else (None, None)
        self.step, self.took, self.instead, self.window = int(m[10]), int(m[11]), m[12], m[13]

    @property
    def place(self):
        if not self.known:
            return None
        return self.a + self.t if self.kind == "blend" else Fraction(self.b)


def read(text, name="log"):
    """(rows, walks, problems) of a pace log. A line nobody can read, a vblank left out or a missing end is a problem."""
    rows, walks, problems, nothing, last = [], [], [], 0, None
    lines = text.splitlines()
    if not lines or lines[-1] != "end":
        problems.append(f"{name}: the log has no end")
    for line in lines[:-1] if lines and lines[-1] == "end" else lines:
        if m := CLOCK.fullmatch(line):
            rows.append(Row(m))
            clock = rows[-1].clock
        elif m := NOTHING.fullmatch(line):
            nothing += 1
            clock = int(m[1])
        elif m := WALK.fullmatch(line):
            if walks and int(m[1]) <= walks[-1][0]:
                problems.append(f"{name}: the walk of pass {m[1]} follows that of {walks[-1][0]}")
            walks.append((int(m[1]), int(m[2]), m[5], int(m[6]), int(m[8]), m[7] == "1"))
            continue
        else:
            problems.append(f"{name}: a line that is none of the log's: {line[:120]!r}")
            continue
        if last is not None and clock != last + 1:
            problems.append(f"{name}: vblank {clock} follows {last}")
        last = clock
    if not rows or not walks:
        problems.append(f"{name}: {len(rows)} pictures and {len(walks)} passes")
    return rows, walks, problems, nothing


def past_the_end(ref, r):
    """The run's last vblank shows the pass after the last one the 30 run came to show, or the last vblanks the way to it."""
    left = ref[-1].clock - r.clock
    return r.kind in ("full", "blend") and r.known and (left == 0 or r.kind == "blend" and 0 < left < 4) and ref[-1].known and r.b == ref[-1].b + 1


def unnumbered(rows):
    """{pass N: window} of the pictures right after N-1's that have no number (a loading screen begins): what the game shows for N."""
    return {p.b + 1: r.window for p, r in zip(rows, rows[1:]) if p.kind == r.kind == "display" and p.known and not r.known and r.clock == p.clock + 1}


def never_shown(ref, run):
    """The passes `run` showed finished, or the way to, and the 30 run `ref` never came to show."""
    seen = {r.b for r in ref if r.known} | set(unnumbered(ref))
    return sorted({r.b for r in run if r.kind in ("full", "blend") and r.known and r.b not in seen and not past_the_end(ref, r)})


def dark_run(rows, most=1000):
    """(first, last) vblank of the one stretch of more than `most` pictures without a number: a scene run fast behind a black window."""
    found, start = [], None
    for i, r in enumerate([*rows, None]):
        if r is not None and r.kind == "display" and not r.known:
            start = i if start is None else start
        elif start is not None:
            if i - start > most:
                found.append((rows[start].clock, rows[i - 1].clock))
            start = None
    if len(found) != 1:
        raise ValueError(f"{len(found)} stretches of more than {most} pictures without a number, not one")
    return found[0]


def held(ref, run, dark):
    """{vblank: is the window right} of `run` in the stretch `dark` of the 30 run `ref` (the docstring's rule)."""
    def stood(rows):
        return next((r.window for r in reversed(rows) if r.clock < dark[0]), None)

    black = {r.window for r in ref if dark[0] <= r.clock <= dark[1]} - {stood(ref)}
    right, old = {}, stood(run)
    for r in run:
        if dark[0] <= r.clock <= dark[1]:
            if r.window in black:
                old = None
            right[r.clock] = r.kind == "display" and not r.known and (r.window in black or r.window == old)
    return right


def judge(ref, run, name="60", others=(), loading=None, early=(), dark=None):
    """The problems of the pictures `run` against those of the 30 run `ref`, both lists of Row. `others`: the same run at 30 in windows of
    other sizes, for a run whose window changes (tests/frame_rate_window_game.py). `loading`: the 30 run with its loading pictures shown.
    `early`: rows of a run at 30 whose own overlay (a prompt that moves by the time) is one pass behind; asked only about finished passes.
    `dark`: the vblanks of dark_run, for a run that skips a scene."""
    problems = []
    at = {r.clock: r for r in ref}
    of_pass, own_windows = {}, {}
    for r in [r for one in (ref, *others) for r in one]:
        if r.kind != "display" or r.step or r.took:
            problems.append(f"30: vblank {r.clock} shows {r.kind}, not the game's own display")
        if r.known:
            of_pass.setdefault(r.b, set()).add(r.window)
        own_windows.setdefault(r.clock, set()).add(r.window)
    for r in early:
        if r.kind != "display" or r.step or r.took:
            problems.append(f"30, a pass later: vblank {r.clock} shows {r.kind}, not the game's own display")
        if r.known:
            of_pass.setdefault(r.b, set()).add(r.window)
    in_dark = held(ref, run, dark) if dark else {}
    seen_dark = held(ref, loading, dark) if dark and loading else {}
    left_out, no_number = {}, {}
    for one in (ref, *others, loading or ()):
        for n, window in unnumbered(one).items():
            if n not in of_pass:
                no_number.setdefault(n, set()).add(window)
    for r in loading or ():
        if r.kind != "display" or r.step or r.took or (not seen_dark[r.clock] if r.clock in seen_dark else r.clock in at and at[r.clock].window != r.window):
            problems.append(f"30 with its loading shown: vblank {r.clock} is not the 30 run's")
        if r.known and r.b not in of_pass:
            left_out.setdefault(r.b, set()).add(r.window)
    if loading is not None and not set(at) <= {r.clock for r in loading}:
        problems.append("30 with its loading shown: vblanks of the 30 run are missing")
    if [r.clock for r in ref] != [r.clock for r in run]:
        problems.append(f"{name}: other vblanks than the 30 run's have a picture ({len(run)} against {len(ref)})")
    shows = {**no_number, **left_out, **of_pass}
    whole = {r.b for r in run if r.kind == "full"}
    before = None
    for r in run:
        own = at.get(r.clock)
        if own is None:
            continue
        if r.clock in in_dark:
            if not in_dark[r.clock]:
                problems.append(f"{name}: vblank {r.clock}: the window has a picture of its own while the scene runs fast")
            before = r
            continue
        if r.took != r.step:
            problems.append(f"{name}: vblank {r.clock}: step {r.step} was chosen, the window took {r.took}")
        if r.kind == "display":
            if r.window not in own_windows[r.clock]:
                problems.append(f"{name}: vblank {r.clock}: the window differs from the 30 run's, with the game's own display chosen")
        elif r.kind == "full":
            if past_the_end(ref, r):
                pass
            elif not r.known or r.b not in shows:
                problems.append(f"{name}: vblank {r.clock}: the finished pass {r.b} was never shown by the 30 run")
            elif r.window not in shows[r.b]:
                problems.append(f"{name}: vblank {r.clock}: the finished pass {r.b} is not what the 30 run shows of it")
        elif not (r.kind == "blend" and r.known and r.b == r.a + 1 and r.step and 0 < r.t < 1):
            problems.append(f"{name}: vblank {r.clock}: no picture in between: {r.kind} {r.a} {r.b} {r.t}")
        elif (r.b not in shows or (shows[r.b] is no_number.get(r.b) and r.b not in whole)) and not past_the_end(ref, r):
            problems.append(f"{name}: vblank {r.clock}: on the way to pass {r.b}, which was never shown by the 30 run")
        place = r.place
        if before is not None and place is not None and before.place is not None:
            if place < before.place and not (r.kind == "display" and own.known and before.kind == "display"):
                problems.append(f"{name}: vblank {r.clock}: back from {float(before.place):.2f} to {float(place):.2f}")
            if r.kind == "blend" and place == before.place:
                problems.append(f"{name}: vblank {r.clock}: the picture at {float(place):.2f} twice")
        before = r
    return problems


HALF = Fraction(1, 2)
READ_LATER = 2          # the pass at whose top a second drawing is read, after the pass drawn (captured())
SPLIT = ""              # in place of the second drawing's hash: between_check.SPLIT
LEAST_MOVED = 50        # so many pictures in between must differ from the pass before and the pass after


# A colour channel of the picture is c / 31 in eight bits (rounded); the window shows it by the display's rule (shaders/present_vram.frag).
WINDOW_CHANNEL = bytes((c << 3 | c >> 2) for c in (int(v * 31 / 255 + 0.5) for v in range(256)))


def shown_as(pixels):
    """The hash the pace log would give these RGBA pixels of the renderer: the window's colours, and a window has no transparency."""
    pixels = bytearray(bytes(pixels).translate(WINDOW_CHANNEL))
    pixels[3::4] = b"\xff" * (len(pixels) // 4)
    return hashlib.sha1(pixels).hexdigest()


def captured(run, path, first, last, scale):
    """{pass drawn: (hash of the game's own picture, hash of the one on the way to it, SPLIT or None)} for the passes `first` to `last` of a
    --between-capture file. The file has them under the pass at whose top they were read, two after the pass drawn: N is walked in the loop of N,
    the flip in the loop of N + 1 ends its list and turns the display to it, and the top of N + 2 comes next."""
    with open(path, "rb") as stream:
        return {n - READ_LATER: (shown_as(live), shown_as(mid) if mid else None if mid is None else SPLIT)
                for n, live, mid in between_check.pictures(stream, first + READ_LATER, last + READ_LATER, scale)}


def times(count):
    return ", ".join(f"{n} at {t}" for t, n in sorted(count.items()))


def judge_pixels(rows, drawn, stretch, name="60", least=LEAST_MOVED):
    """(problems, blends compared, the report's line) of what the window showed in `rows` of the passes `stretch` (first, last) and of the way
    to them. `drawn`: {pass: (the game's own picture, {time of the way: the picture drawn a second time, SPLIT or None})}."""
    problems, moved, whole, compared = [], 0, 0, Counter()
    first, last = stretch
    if lacking := [n for n in range(first, last + 1) if n not in drawn]:
        problems.append(f"{name}: no second drawing of {len(lacking)} passes of {first} to {last}, the first {lacking[0]}")
    for r in rows:
        if not r.known or r.b not in drawn or not first <= r.b <= last or r.kind == "display":
            continue
        live, mids = drawn[r.b]
        if r.kind == "full":
            whole += 1
            if r.window != live:
                problems.append(f"{name}: vblank {r.clock}: the window's finished pass {r.b} is not the game's picture")
            continue
        on_the_way = f"{name}: vblank {r.clock}: a picture on the way to pass {r.b}"
        if r.t not in mids:
            problems.append(f"{on_the_way}, and none was drawn a second time at {r.t} of it")
            continue
        mid = mids[r.t]
        if mid is None:
            problems.append(f"{on_the_way}, and the other way of drawing has none")
        elif mid == SPLIT:
            problems.append(f"{on_the_way}, and an upload was under way when it had to be drawn the other way")
        else:
            compared[r.t] += 1
            before = drawn.get(r.b - 1, (None,))[0]
            moved += before is not None and mid not in (before, live)
            if r.window != mid:
                same = [what for what, x in ((f"pass {r.b - 1} again", before), (f"pass {r.b} itself", live)) if x == r.window]
                same += [f"the way to pass {n}" + ("" if n != r.b else f" at {t}") for n, (_, ways) in drawn.items() for t, x in ways.items() if x == r.window]
                problems.append(f"{name}: vblank {r.clock}: the picture on the way to pass {r.b} has the wrong pixels" + (f": {same[0]}" if same else ""))
    if moved < least:
        problems.append(f"{name}: only {moved} pictures in between that differ from both passes in the stretch of --pixels, {least} are asked for")
    line = (f"pixels  {name}: passes {first} to {last}: every picture in between and finished one compared with a second drawing, {sum(compared.values())} in between "
            f"({times(compared) or '-'}) and {whole} finished ones; {moved} of those in between unlike both passes; {len(problems)} wrong")
    if problems:
        line = line.replace("every picture in between and finished one compared", "compared")
    return problems, sum(compared.values()), line


def delays(rows, walks):
    """[(vblanks from the reading of the pads for pass N to the first picture with N in it, ... to N itself)] over play at one pace."""
    walked = {n: after for n, after, *_ in walks}
    first, whole = {}, {}
    for r in rows:
        if r.known and r.b is not None:
            first.setdefault(r.b, r.clock)
            if r.place == r.b:
                whole.setdefault(r.b, r.clock)
    return [(first[n] - walked[n - 1], whole[n] - walked[n - 1]) for n in whole
            if n - 1 in walked and n in walked and walked[n] - walked[n - 1] == 2]


def around(problems, logs, most=3):
    """The rows of each run near the first wrong vblanks, for the reader: the logs stay in the job."""
    out = []
    for v in sorted({int(m[1]) for p in problems if (m := re.search(r": vblank (\d+):", p))})[:most]:
        for mode, rows in logs.items():
            out += [f"near    {v} {mode}: vblank {r.clock} {r.kind} {r.a}..{r.b} t={r.t} {r.reason} instead={r.instead} window={r.window[:8]}"
                    for r in rows if abs(r.clock - v) <= 4]
    return out


def told(name, rows, walks, nothing):
    out = [f"shown   {name}: " + ", ".join(f"{k} {n}" for k, n in sorted(Counter(r.kind for r in rows).items())) +
           f", nothing {nothing}; why not in between: " +
           (", ".join(f"{k} {n}" for k, n in Counter(w[2] for w in walks if w[5] and w[2] != "ok").most_common()) or "-") +
           "; instead: " + (", ".join(f"{k} {n}" for k, n in Counter(r.instead for r in rows if r.instead != "-").most_common()) or "-")]
    d = delays(rows, walks)
    if d:
        out.append(f"delay   {name}: input to the first picture with it {statistics.median(x[0] for x in d):g} vblanks, to the finished "
                   f"picture {statistics.median(x[1] for x in d):g} (median of {len(d)} passes; most {max(x[0] for x in d)} and {max(x[1] for x in d)})")
    ns = sorted(w[4] / w[3] for w in walks if w[3])
    if ns:
        out.append(f"time    {name}: an in-between picture is recorded in {statistics.median(ns) / 1e6:.3f} ms (median of {len(ns)}, "
                   f"99% {ns[len(ns) * 99 // 100] / 1e6:.3f}, most {ns[-1] / 1e6:.3f})")
    return out


def switch_passes(rng, frames, count, pixels):
    """`count` passes to switch at. With --pixels a quarter of them, 3 at least, lie in its stretch: 60 FPS is on in some of it."""
    inside = range(max(20, pixels[0]), min(frames, pixels[1])) if pixels else ()
    some = min(count, max(3, count // 4), len(inside))
    chosen = rng.sample(inside, some) if some else []
    return sorted(chosen + rng.sample([p for p in range(20, frames) if p not in chosen], count - some))


def group(a, program, out, label, moments, presses, card_opts, reader=captured, keep=None, schedule=None):
    """(problems, report lines) of one group. `reader`: how the second drawing's pictures are read (frame_rate_weapons.py has another).
    `keep`: a dictionary that gets {seed: {mode: (run, rows, walks)}}. `schedule`: the passes to switch at, from the text of the run that finds
    the last moment; else switch_passes. a.compared counts the blends whose pixels were compared."""
    problems, report = [], []
    end, _, _ = sp.probe(a, program, out, label, moments, presses, card_opts)
    for seed in a.seeds:
        rng = random.Random(f"{label}-{seed}")
        extra = sp.random_presses(rng, end + 1, a.random_passes) if a.random_passes else []
        frames = end + max(a.random_passes, vs.FRAME_MARGIN)
        if a.pixels:
            frames = max(frames, a.pixels[1] + READ_LATER + 1)
        if schedule:
            at = schedule((out / label / f"pc_game-{label}-probe.log").read_text(errors="replace"))
        else:
            at = switch_passes(rng, frames, a.switches, a.pixels)
        runs = {}
        options = [x for o in a.option for x in ("--option", o)]

        def play(mode, start, plan):
            """One run in a folder of its own; its card is in memory only, so the three can run at the same time."""
            folder = out / label / f"{seed}-{mode}"
            folder.mkdir(parents=True, exist_ok=True)
            log = rf.checked_destination(folder / "pace.log", "the pace log")
            log.unlink(missing_ok=True)
            args = ["--option", "graphics.renderer=high", "--option", f"graphics.resolution={'original' if a.scale == 1 else f'{a.scale}x'}",
                    "--option", f"graphics.frame_rate={start}", *options, "--pace-log", str(log)]
            for n, p in enumerate(plan):
                args += ["--frame-rate-at", f"{p}:{30 if n % 2 else 60}"]
            return mode, log, sp.Run(a, program, out, label, f"{seed}-{mode}", args, moments, presses + extra, card_opts, frames, window=True)

        def again(t, first, last):
            """({pass: (its picture, the one at `t` of the way to it)}, problems, report lines): the passes drawn a second time, in a run at 30."""
            mode = f"{seed}-drawn" + ("" if t == HALF else f"-{t.numerator}of{t.denominator}")
            folder = out / label / mode
            folder.mkdir(parents=True, exist_ok=True)
            path = rf.checked_destination(folder / "capture.bin", "the pictures drawn a second time")
            path.unlink(missing_ok=True)
            run = sp.Run(a, program, out, label, mode, [*sp.scale_args(a.scale, by_rows=True), "--option", "graphics.frame_rate=30", *options,
                         "--between-draw", "--between-backdrop", *([] if t == HALF else ["--between-at", f"{t.numerator}/{t.denominator}"]),
                         "--between-capture", f"{first + READ_LATER}:{last + READ_LATER}", str(path)], moments, presses + extra, card_opts, frames)
            if not run.ok:
                path.unlink(missing_ok=True)
                return {}, [f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})"], [run.line()]
            if not played[0][2].ok:
                path.unlink(missing_ok=True)
                return {}, [f"{run.name}: no run at 30 to hold it against"], [run.line()]
            wrong, lines = sp.judge_definition(played[0][2], run)
            try:
                got = reader(run, path, first, last, a.scale)
                if list(got) != list(range(first, last + 1)):
                    raise ValueError(f"{len(got)} passes, not {first} to {last}")
            except ValueError as e:
                got, wrong = {}, [*wrong, f"{run.name}: the second drawing cannot be read: {e}"]
            path.unlink(missing_ok=True)
            return got, wrong, [run.line(), *lines]

        with ThreadPoolExecutor(a.jobs) as pool:
            played = list(pool.map(play, ("30", "60", "switched"), (30, 60, 30), ([], [], at)))      # a run that raises, raises here
        logs = {mode: read(log.read_text())[0] if run.ok else [] for mode, log, run in played}
        drawn = None
        if a.pixels:
            first, last = a.pixels
            asked = {HALF: (first - 1, last)}       # the pass before, to know whether the first way moves
            for r in (r for mode in ("60", "switched") for r in logs[mode] if r.kind == "blend" and r.known and first <= r.b <= last and r.t != HALF):
                low, high = asked.get(r.t, (r.b, r.b))
                asked[r.t] = (min(low, r.b), max(high, r.b))
            with ThreadPoolExecutor(a.jobs) as pool:
                pictures = list(pool.map(lambda t: again(t, *asked[t]), asked))
            drawn = {n: (live, {HALF: mid}) for n, (live, mid) in pictures[0][0].items()}
            for t, (got, wrong, lines) in zip(asked, pictures):
                problems += wrong
                report += lines
                for n, (live, mid) in got.items():
                    if n not in drawn:
                        continue
                    if live != drawn[n][0]:
                        problems.append(f"{label} {seed}: the second drawings at 1/2 and {t} have another picture of pass {n}")
                    drawn[n][1][t] = mid
        missing = sorted({n for mode in ("60", "switched") for n in never_shown(logs["30"], logs[mode])}) if all(logs.values()) else []
        loading = None
        if missing:
            os.environ[SHOW_LOADING] = "1"
            try:
                _, log, shown = play("loading", 30, [])
            finally:
                del os.environ[SHOW_LOADING]
            report.append(shown.line())
            if shown.ok:
                loading, _, bad, _ = read(log.read_text(), shown.name)
                got, lines = sp.judge_definition(played[0][2], shown)
                problems += bad + got
                report += lines
            else:
                problems.append(f"{shown.name}: the run did not end at its frame bound ({shown.msg}; log {shown.log})")
            report.append(f"loading {label} {seed}: finished passes the 30 run never came to show: {' '.join(map(str, missing))}")
        for mode, log, run in played:       # the 30 run first: the others are judged against it
            report.append(run.line())
            if not run.ok:
                problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
                continue
            if "Vulkan cannot start" in run.text or "Vulkan stopped" in run.text or "cannot start; the game goes on" in run.text:
                problems.append(f"{run.name}: the renderer or 60 FPS did not hold")
            rows, walks, bad, nothing = read(log.read_text(), run.name)
            problems += bad
            runs[mode] = (run, rows, walks)
            report += told(run.name, rows, walks, nothing)
            if mode != "30" and "30" in runs:
                got, lines = sp.judge_definition(runs["30"][0], run)
                problems += got
                report += lines
                wrong = judge(runs["30"][1], rows, run.name, loading=loading)
                report.append(f"window  {run.name}: {len(rows)} vblanks, {sum(past_the_end(runs['30'][1], r) for r in rows)} past the end, " + ("their order and every finished picture as it must be" if not wrong else f"{len(wrong)} WRONG") +
                              "; of the pictures in between only the order was checked" + (f" outside passes {a.pixels[0]} to {a.pixels[1]}" if a.pixels else ""))
                problems += wrong[:12]
                report += around(wrong, {**{m: r[1] for m, r in runs.items()}, **({"loading": loading} if loading else {})})
            if mode != "30" and drawn is not None:
                wrong, compared, line = judge_pixels(rows, drawn, a.pixels, run.name, LEAST_MOVED if mode == "60" else 1)
                a.compared += compared
                problems += wrong[:12]
                report.append(line)
            if mode == "60":
                kinds = {r.kind for r in rows} | {f"no-{w[2]}" for w in walks}
                problems += [f"{run.name}: no picture of the kind {k}" for k in a.expect if k not in kinds]
        if keep is not None:
            keep[seed] = {**runs, "drawn": drawn}
        if set(runs) != {"30", "60", "switched"}:
            problems.append(f"{label} {seed}: not every run was judged")
        elif a.switches > 1 and len({r.on for r in runs["switched"][1]}) != 2:
            problems.append(f"{label} {seed}: the switched run never switched")
    return problems, report


def stretch(text):
    m = re.fullmatch(r"(\d+):(\d+)", text)
    if not m or not 1 < int(m[1]) < int(m[2]):
        raise argparse.ArgumentTypeError("FIRST:LAST, two passes")
    return int(m[1]), int(m[2])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--out", default="build/pc/framerate")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE))
    ap.add_argument("--only", action="append", default=[], metavar="NAME")
    ap.add_argument("--press-file")
    ap.add_argument("--scale", type=int, default=2, choices=(1, 2, 3, 4))
    ap.add_argument("--seeds", type=int, nargs="+", default=[11])
    ap.add_argument("--random-passes", type=int, default=0)
    ap.add_argument("--switches", type=int, default=20)
    ap.add_argument("--option", action="append", default=[], metavar="KEY=VALUE")
    ap.add_argument("--expect", action="append", default=[], metavar="KIND")
    ap.add_argument("--pixels", type=stretch, metavar="FIRST:LAST")
    ap.add_argument("--timeout", type=float, default=7200.0)
    ap.add_argument("--jobs", type=int, default=3, choices=(1, 2, 3), help="the runs of a group at the same time; 1 for a time worth quoting")
    ap.set_defaults(game_arg=[], compared=0)    # vk_shadow.probe reads the first
    a = ap.parse_args(argv)
    program = ROOT / a.program
    if not program.is_file() or not 0 < a.switches <= 64:
        print(f"pc-frame-rate: error: no {a.program}, or --switches outside 1 to 64", file=sys.stderr)
        return 2
    if a.pixels and a.scale != 2:
        print("pc-frame-rate: error: --pixels needs --scale 2: the window of a test has 640x480 pixels, and each must be one of the picture's", file=sys.stderr)
        return 2
    try:
        listed = rf.load_moments(a.moments)
        moments = rf.select_moments(listed, a.only or [m["name"] for m in listed])
        cards = rf.load_cards(a.moments, listed)
        presses = sp.power_on_presses(a.moments, a.press_file)
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        plan = []
        for card, ms in rf.card_groups(moments):
            if card is None:
                plan.append(("power-on", ms, presses, game_run.card_args([], "pc_framerate")))
            else:
                path, _, _ = frame_card.ensure(card, cards[card], program, a.cue)
                plan.append((card, ms, cards[card]["press"], ["--card1", str(path), "--card1-scratch"]))
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError) as e:
        print(f"pc-frame-rate: error: {e}", file=sys.stderr)
        return 2
    except frame_card.CardError as e:
        print(f"pc-frame-rate: FAIL ({e})")
        return 1
    os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
    for name in ("DISPLAY", "WAYLAND_DISPLAY"):
        os.environ.pop(name, None)
    problems = []
    for label, ms, pr, card_opts in plan:
        try:
            got, report = group(a, program, out, label, ms, pr, card_opts)
        except sp.Problem as e:
            got, report = [str(e)], []
        print("\n".join(report), flush=True)
        problems += got
    for p in problems:
        print(f"FAIL    {p}")
    print(f"pc-frame-rate: {'FAIL' if problems else 'PASS'} {len(plan)} groups at {a.scale}x, seeds {' '.join(map(str, a.seeds))}, "
          f"{a.random_passes} random passes, {a.switches} switches: {len(problems)} problems; " +
          (f"the pixels of {a.compared} pictures in between compared, those shown in passes {a.pixels[0]} to {a.pixels[1]}" if a.pixels
           else "of the pictures in between only the order was checked"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
