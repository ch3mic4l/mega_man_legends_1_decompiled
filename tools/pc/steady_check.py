#!/usr/bin/env python3
""""Steady models" in the game (src/pc/features/steady_models.h; docs/design-2.0/steady-models.md; renderer-plan.md, row P3;
task m7-steady20a). The synthetic half is tests/test_pc_steady.py.

    .venv/bin/python tools/pc/steady_check.py [--part path|twins|shown|flat ...] [--moments FILE [--press-file FILE]] [--only NAME ...] [--scale 4] [--turn 240]
                                              [--turn-button R1] [--flat NAME[@X,Y,W,H] ...]
                                              [--seeds 11 12] [--random-passes N] [--base-program FILE] [--pictures DIR]
                                              [--out build/pc/steady] [--program build/pc/pc_game]

Needs a pc_game built with the Vulkan renderer (`make pc-vk-game`), the disc image and a Vulkan driver (the pinned CPU one will
do). The scenes are the moments of config/pc_steady_moments.yaml (a boss room and the town after Continue from a card) and, with
`--moments config/pc_steady_ruin_moments.yaml --press-file config/pc_play_death.press`, the first ruin from power-on; the groups and the runs are tools/pc/scale_play.py's (every run has `--trace-passes`: a hash of the whole of
the game's RAM at the top of every pass). After a group's moment the input holds R1 (--turn-button: L1 turns the other way, UP
walks) for --turn passes: a slow turn of the camera.

THE DEFINITION this judges (the twin test): with the same input, a run on the Vulkan renderer at --scale with Steady models on
gives on every pass the same game RAM, the same words, data words, GP1 words and reads at the GPU's ports in the same pass
(`--precise-trace`), the same RAM hash chain at the CD checkpoints, the same sound sample for sample and the same picture at the
original size (the native picture textures and reads use) as the run with it off, and both the same RAM, chain and sound as the
original renderer. Only the picture at scale differs. No exception. Where two runs part, the first differing pass is printed.

  path     headless. Per scene: `off` (the original renderer), `plain` (Vulkan at --scale, the option off), `measure`
           (`--steady-measure --precise count`: the places are computed, whole pixels are drawn) and `on` (the option on), the
           last two with `--steady-trace` over the turn. Judged: the definition for plain, measure and on; the pictures at the
           original size of the moment and of three passes of the turn equal in plain, measure and on; `plain` printed no line
           of the feature; measure's and on's traces name the same polygons with the same places; every place the program gave
           is the one this file computes itself from the corner's record (its own GTE division, EXACT below); the program's
           counts per stage and GP0 code equal the lookup's own (`--precise count`: another counter in another file).
           Printed: per scene the distance of every traced corner's drawn place from its exact place in pixels at scale, off
           (the whole pixel) and on, largest and mean; the polygons drawn exactly per stage and what is not, by GP0 code and
           reason; CRACKS: the edges two polygons of one pass share (the same two position words), one drawn exactly and one at
           whole pixels, with the largest and mean distance the two copies of the edge are apart, how many of them reach the
           picture (320 x 240 and 8 pixels around it, by the packet's words; the rest lie beside the screen whole) with the
           same two distances, the widest of them with the shown part's arguments for its picture, and the edges two exact
           polygons share with different places; the seconds per pass of plain and on.
           With --base-program (a pc_game of the revision before the feature) also `base`: that program with plain's arguments;
           plain must equal it in every pass's RAM and GPU words, the chain, the sound and every picture.
  twins    headless. Per scene and seed of --seeds: after the moment --random-passes passes of random pad input (seeded), `off`,
           `plain` and `on`. Judged: the definition.
  shown    in a window on SDL's offscreen video driver, `--dump-shown`: per scene `plain` and `on` at --scale in a window of
           that many times the original size, the window's own pixels at --frames following passes of the turn. Judged: the
           definition (RAM, chain, sound). With --pictures DIR: per scene one sheet, the same crop of the frames side by side,
           plain above on, an animated PNG of the two crops side by side over the frames, and the count of the crop's pixels that
           differ per frame (outside the checkout; game output: never committed).
  flat     in the same window, no turn: per moment the window's own pixels at the moment, `plain` and `on`. Judged: the
           definition, and for every moment named by --flat that the window (or the named box of it, in pixels of the original
           size) is the same pixel for pixel with the option on: a menu, a text, a gauge, a full-screen picture does not move
           by any part of a pixel. Printed for every moment: the count of differing pixels and their box. A --flat name that
           is no moment of the run, and the part without any --flat, are setup errors: the part would judge nothing.

  played   headless, no turn: the situations of --moments (a file with a `situations:` section, config/pc_steady_situations.yaml:
           per moment `passes`, the window's length from the moment's pass, optional `press`, more input for the run, and
           `needs`, what the run must show there). Per card one replay holds all its situations: `off`, `plain`, `measure`
           and `on` as in the path part, each with the program's state line per pass (--jev-log, --jev-recs), the trace over
           the passes from the first situation to the last. Judged: the definition, the native pictures, the whole trace, the
           places, the state lines equal in all four runs, and every need by the state lines of `plain` (NEEDS below).
           Printed per situation: the passes that hold each need, the polygons asked about and drawn exactly, the distance
           drawn to exact off and on, the shared edges. --scheme V runs every run with `--option controls.scheme=V`.
           --scout: only `off`, the state lines summed up per situation, nothing judged (to pick the passes of a new file).

NEEDS (the played part; every count is read from the state lines the program wrote, the input from the run's own press list):
  KEY: V       a field of the state line (lock, fire, gmode, mode, wsel, stage, ...) is V in at least one pass of the window
  turn: N      the heading changes by N or more (of 4096 a full turn) within TURN_SPAN following passes
  lock_then_turn: N   the same, and the turn starts in or after a pass with lock=1 and ends with lock=0 or after it
  special_shot: true  a shot record is in use in a pass of the window, the run pressed TRIANGLE in or up to SHOT_LEAD passes before
               it and no SQUARE there (so the shot is the special weapon's)
  no_special: true    wsel and mode are 0 in every pass of the window (no special weapon chosen or armed) and fire=1 in one
  colours24: true     the native picture at the moment has a colour no 15-bit pixel has (a 24-bit display: a movie's frame)
  l1_turns: true      the run pressed L1 in the window and the heading at its end is not the heading at its start (the game's own
               turn button works: control scheme 1.0)
  l1_no_turn: true    the run pressed L1 in the window and the heading is the same in every pass of it (control scheme 2.0 takes
               the turn buttons from the player's input: src/pc/features/aim/aim.c, pc_aim_player_input)
  exact: some|none    polygons drawn exactly in the window with the option on: at least one, or none at all

EXACT: a corner's exact place as this file computes it, from the trace's copy of the record alone: the record's unrounded x plus
H * view x / view depth minus the GTE's own product (its division is written out here a second time, from the published
algorithm), half a pixel taken off; the record's own place less the half where the program must fall back (H unknown, depth
outside 1..65535, the division overflowed, a view coordinate beyond 16 bits).

A CHECK THAT CANNOT JUDGE FAILS: a run that does not end at its frame bound; a trace file that is missing, empty, has a line
that does not parse or no exact polygon; a traced polygon in a pass outside the turn; measure and on with different trace lines;
a run with the option on that drew no polygon exactly, or one with it off or measured that drew one; a scene whose corners do
not move during the turn or stand still for more than STILL following passes of it (the camera did not turn: the distances
would say nothing about a turn); no counts of the lookup to
compare with; a missing picture. Last line `steady-check: PASS|FAIL ...`. Exit status: 0 pass, 1 a check or a run failed, 2
setup error. tests/test_steady_check.py has a test per line of this paragraph that this file judges without the game."""
import argparse
import hashlib
import math
import os
import random
import re
import struct
import sys
import tempfile
import zlib
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = "build/pc/steady"
MOMENTS = "config/pc_steady_moments.yaml"
PARTS = ("path", "twins", "shown", "flat", "played")
TURN_SPAN = 12          # passes a quick turn may take (played part, need `turn`)
SHOT_LEAD = 60          # passes before a situation's window in which its TRIANGLE press may lie
STATE_RE = re.compile(r"^S pass=(\d+) cd=\d+ (.*)$", re.M)
FIVE_BIT = frozenset((c << 3) | (c >> 2) for c in range(32)) | frozenset(round(c * 255 / 31) for c in range(32))
PICTURE = (320, 240)    # the game's picture in original pixels (every scene of this game)
MARGIN = 8              # pixels around it in which an edge still counts as reaching it
RESULTS = ("exact", "no record", "some corners", "expired", "clipped")
STAGE_RE = re.compile(r"^steady: stage (\d+) code ([0-9A-F]{2})h: exact (\d+), no record (\d+), some corners (\d+), expired (\d+), clipped (\d+)$", re.M)
RENDERER_RE = re.compile(r"^steady: renderer: polygons drawn exactly (\d+), kept whole-pixel for a wrapped corner (\d+), places refused (\d+)$", re.M)
WINDOW_RE = re.compile(r"^steady: trace window (\d+)\.\.(\d+): closed; (\d+) passes \((\d+)\.\.(\d+)\), (\d+) polygons asked about, "
                       r"(\d+) by the lookup's own count$", re.M)
PRECISE_CODE_RE = re.compile(r"^precise: stage (\d+|other) code ([0-9A-F]{2})h: all=(\d+) some=(\d+) none=(\d+) no address=(\d+)$", re.M)
TRACE_EVERY = 10        # --precise-trace: every N-th pass with a hash of the whole RAM (every pass has the GPU words' hash)
SAME = 1.0 / 1024       # pixels: a place the program gave and the one this file computes are the same place (float32 at 1024)
MOVED = 0.25            # pixels: a corner that moved by less between two traced passes did not move
STILL = 12              # passes: a turn whose corners stand still for more following passes than this has stopped


class Problem(Exception):
    pass


# ---- the GTE's division, written out a second time (the published algorithm: the Newton-Raphson step on a table of 257 bytes) ----

UNR = [max(0, (0x40000 // (i + 0x100) + 1) // 2 - 0x101) for i in range(0x101)]


def gte_divide(h, sz):
    """(the 17-bit quotient H * 65536 / SZ as the GTE gives it, whether it overflowed)."""
    if h >= sz * 2:
        return 0x1FFFF, True
    shift = 16 - sz.bit_length()
    n, d = h << shift, sz << shift
    u = UNR[(d - 0x7FC0) >> 7] + 0x101
    d = (0x2000080 - d * u) >> 8
    d = (0x0000080 + d * u) >> 8
    return min(0x1FFFF, (n * d + 0x8000) >> 16), False


def exact_place(rec):
    """((x, y), how) of a corner's record (x, y, view x, view y, view depth, H): EXACT of the module text; how: 0 the ideal
    division, 1 the record's own place."""
    x, y, vx, vy, vz, h = rec
    if h != 0 and 1.0 <= vz < 65536.0:
        ir1, ir2 = math.floor(vx), math.floor(vy)
        n, overflow = gte_divide(h, int(math.floor(vz)))
        if not overflow and abs(ir1) <= 32767 and abs(ir2) <= 32767:
            return (x + h * vx / vz - n * ir1 / 65536.0 - 0.5, y + h * vy / vz - n * ir2 / 65536.0 - 0.5), 0
    return (x - 0.5, y - 0.5), 1


# ---- the trace ----------------------------------------------------------------------------------------------------------------

def word_xy(word):
    x, y = word & 0xFFFF, word >> 16
    return (x - 0x10000 if x & 0x8000 else x), (y - 0x10000 if y & 0x8000 else y)


def parse_trace(text):
    """The polygons of a --steady-trace file: [{pass, stage, code, result, drawn, corners: [(word, record or None, how, given)]}].
    A line that does not parse is a Problem: a check on half a trace judges nothing."""
    return parse_window(text)[0]


class Polys(list):
    """The polygons parse_window kept, with what it read of every polygon's line, kept or not: `total` lines, the `passes` they
    stand in, how many are `exact` and how many marked `drawn`, and `digest`: a hash over every polygon's line without its drawn
    mark, in the file's order (two traces with the same polygons have the same one)."""

    def __init__(self):
        super().__init__()
        self.total = self.exact = self.drawn = 0
        self.passes = set()
        self.sum = hashlib.sha256()

    @property
    def digest(self):
        return self.sum.hexdigest()


def parse_window(text, keep=None):
    """A --steady-trace file whole: (the polygons as parse_trace gives them, the passes begun [(pass, stage, active)] in the
    file's order, the closing line (passes, polygons) or None when the file has none). The file's own order is held here: a
    polygon's line stands under the line of its pass, and nothing stands behind the closing line.
    `keep` [(first, last)]: only the polygons of these passes are kept in the list (a replay of ten thousand passes does not fit
    in memory otherwise). Every other line is read, checked and counted just the same: see Polys. `text` may be the open file
    instead of its text, read line by line for the same reason."""
    out, begun, closing = Polys(), [], None
    for n, line in enumerate(text.splitlines() if isinstance(text, str) else (ln.rstrip("\n") for ln in text), 1):
        parts = line.split(" | ")
        head = parts[0].split()
        if closing is not None:
            raise Problem(f"trace line {n}: a line behind the closing line: {line[:100]!r}")
        if head[:1] in (["B"], ["E"]):
            try:
                if len(parts) != 1 or len(head) != (4 if head[0] == "B" else 3):
                    raise ValueError("fields")
                if head[0] == "B":
                    begun.append((int(head[1]), int(head[2]), int(head[3])))
                    if begun[-1][0] < 0 or begun[-1][2] not in (0, 1):
                        raise ValueError("fields")
                else:
                    closing = (int(head[1]), int(head[2]))
                    if min(closing) < 0:
                        raise ValueError("fields")
            except ValueError as e:
                raise Problem(f"trace line {n} does not parse ({e}): {line[:100]!r}") from None
            continue
        try:
            if len(head) != 6 or head[0] != "P":
                raise ValueError("head")
            poly = {"pass": int(head[1]), "stage": int(head[2]), "code": int(head[3], 16), "result": int(head[4]), "drawn": int(head[5]),
                    "corners": []}
            if not 0x20 <= poly["code"] <= 0x3F or not 0 <= poly["result"] < len(RESULTS) or poly["drawn"] not in (0, 1):
                raise ValueError("fields")
            if len(parts) - 1 != (4 if poly["code"] & 8 else 3):
                raise ValueError("corners")
            for part in parts[1:]:
                f = part.split()
                if len(f) == 1 and poly["result"] != 0:
                    poly["corners"].append((int(f[0], 16), None, None, None))
                elif len(f) == 11 and poly["result"] == 0:
                    v = [float(t) for t in f[1:6]]
                    if not all(math.isfinite(t) for t in v):
                        raise ValueError("record")
                    poly["corners"].append((int(f[0], 16), (*v, int(f[6])), int(f[7]), (float(f[8]), float(f[9]), float(f[10]))))
                else:
                    raise ValueError("corner")
        except (ValueError, IndexError) as e:
            raise Problem(f"trace line {n} does not parse ({e}): {line[:100]!r}") from None
        if poly["drawn"] and poly["result"] != 0:
            raise Problem(f"trace line {n}: a polygon that is not exact is marked drawn exactly")
        if begun and begun[-1][0] != poly["pass"]:
            raise Problem(f"trace line {n}: a polygon of pass {poly['pass']} under the line of pass {begun[-1][0]}")
        out.total += 1
        out.exact += poly["result"] == 0
        out.drawn += poly["drawn"]
        out.passes.add(poly["pass"])
        out.sum.update((" ".join(head[1:5]) + " | " + " | ".join(parts[1:]) + "\n").encode())
        if keep is None or any(a <= poly["pass"] <= b for a, b in keep):
            out.append(poly)
    return out, begun, closing


def judge_window(polys, begun, closing, first, last, log):
    """Whether a trace is the whole window first..last (the passes the tool itself asked for), and nothing less. Three things
    that do not come from one another: the passes the tool asked for, the file (its line per pass, its polygons' lines, its
    closing line), and the totals the program printed at its exit, outside the file (`log`: the run's own output; the program
    counts the passes and polygons as it meets them, and the lookup counts the polygons by itself). Returns the faults: a trace
    that lost its end, a pass or a polygon's line has one, also when another trace lost the same."""
    problems = []
    want = list(range(first, last + 1))
    passes = [b[0] for b in begun]
    total = polys.total if isinstance(polys, Polys) else len(polys)     # every polygon's line, also those parse_window did not keep
    seen = polys.passes if isinstance(polys, Polys) else {p["pass"] for p in polys}
    if "steady: the trace could not be written whole" in log:
        problems.append("the program says the trace could not be written whole")
    if closing is None:
        problems.append("the trace has no closing line: it was cut short, or the run ended inside the window")
    if passes != want:
        missing = sorted(set(want) - set(passes))
        if missing:
            problems.append(f"the trace has no line for {len(missing)} of the window's {len(want)} passes (the first: pass {missing[0]})")
        else:
            problems.append(f"the trace's passes are not the window's {first}..{last}, each once and in order")
    idle = [b[0] for b in begun if not b[2]]
    if idle:
        problems.append(f"the feature was not at work in {len(idle)} passes of the window (the first: pass {idle[0]})")
    if closing is not None and closing != (len(want), total):
        problems.append(f"the trace's closing line counts {closing[0]} passes and {closing[1]} polygons; the window has {len(want)} passes "
                        f"and the trace {total} polygons' lines")
    stray = sorted(seen - set(want))
    if stray:
        problems.append(f"a traced polygon in pass {stray[0]}, outside the window")
    m = WINDOW_RE.findall(log)
    if len(m) != 1:
        problems.append("the run printed no line `steady: trace window A..B: closed; ...` (or more than one): the window's totals are not known"
                        + (" (it says NOT CLOSED)" if "steady: trace window" in log and "NOT CLOSED" in log else ""))
        return problems
    asked = tuple(int(v) for v in m[0])
    if asked[:2] != (first, last) or asked[2:5] != (len(want), first, last):
        problems.append(f"the program's window is {asked[0]}..{asked[1]} with {asked[2]} passes ({asked[3]}..{asked[4]}), not the {len(want)} passes {first}..{last} asked for")
    if asked[5] != total:
        problems.append(f"the program asked about {asked[5]} polygons in the window and the trace has {total} polygons' lines")
    if asked[6] != total:
        problems.append(f"the lookup counted {asked[6]} polygons in the window and the trace has {total} polygons' lines")
    return problems


def judge_twin_traces(measure, on):
    """measure's and on's traces of one window hold the same polygons (every line of both, also the lines parse_window did not
    keep: Polys.digest), and the drawn marks are none in measure and every exact polygon in on (a polygon that is not exact
    never has one: parse_window)."""
    problems = []
    if measure.digest != on.digest or measure.total != on.total:
        problems.append(f"measure's and on's traces differ ({measure.total} and {on.total} polygons)")
    if measure.drawn or on.drawn != on.exact:
        problems.append("the traces' drawn marks are not none in measure and every exact polygon in on")
    return problems


def file_hash(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def base_is_tip(program, base):
    """The fault of a `base` run that would compare the tip with itself: the base program is the tip's program, as the same
    file or as a copy of it under any other name (the same bytes). None when the two differ."""
    program, base = Path(program), Path(base)
    if base.resolve() == program.resolve() or file_hash(base) == file_hash(program):
        return (f"--base-program {base} is the tip's program {program} byte for byte (sha256 {file_hash(program)[:16]}): "
                "no comparison with the revision before the feature can be made with it")
    return None


def judge_places(polys):
    """What is wrong with the places the program gave, against exact_place; and the rows [(pass, word, drawn place, exact place)]
    of every corner of an exact polygon (`drawn`: the given place when the polygon was drawn exactly, else the whole pixel)."""
    problems, rows = [], []
    for p in polys:
        if p["result"] != 0:
            continue
        for word, rec, how, given in p["corners"]:
            want, want_how = exact_place(rec)
            sx, sy = word_xy(word)
            if not (-1.0 <= rec[0] - sx <= 2.0 and -1.0 <= rec[1] - sy <= 2.0):
                problems.append(f"pass {p['pass']}: a corner at ({sx}, {sy}) whose record says ({rec[0]:.3f}, {rec[1]:.3f}) was given a place")
            if how != want_how:
                problems.append(f"pass {p['pass']}: the corner at ({sx}, {sy}) was placed by rule {how}, this file says rule {want_how}")
            if math.hypot(given[0] - want[0], given[1] - want[1]) > SAME:
                problems.append(f"pass {p['pass']}: the corner at ({sx}, {sy}) was given ({given[0]:.4f}, {given[1]:.4f}), this file computes "
                                f"({want[0]:.4f}, {want[1]:.4f})")
            rows.append((p["pass"], word, given[:2] if p["drawn"] else (float(sx), float(sy)), want))
    return problems[:8] + ([f"... and {len(problems) - 8} more places"] if len(problems) > 8 else []), rows


def distances(rows, scale):
    """(corners, largest, mean) of the distance drawn place to exact place, in pixels at `scale`."""
    d = [math.hypot(drawn[0] - want[0], drawn[1] - want[1]) * scale for _, _, drawn, want in rows]
    return (len(d), max(d), sum(d) / len(d)) if d else (0, 0.0, 0.0)


def turned(rows):
    """Whether the traced corners moved over the passes: (the passes whose mean exact place differs from the pass before by
    more than MOVED pixels, the pairs of following passes, the longest run of pairs without a move). A camera that turns moves
    every corner on the screen; the game draws a new picture every 2 to 4 passes (the town: every fourth), so the count of
    moving passes says little and the longest still run is what is judged (STILL)."""
    _, moves = pass_moves(rows)
    still = longest = 0
    for m in moves:
        still = 0 if m else still + 1
        longest = max(longest, still)
    return sum(moves), len(moves), longest


def pass_moves(rows):
    """(the traced passes in order, per pair of following ones whether the mean exact place moved by more than MOVED pixels)."""
    by_pass = defaultdict(list)
    for p, _, _, want in rows:
        by_pass[p].append(want)
    means = [(sum(x for x, _ in v) / len(v), sum(y for _, y in v) / len(v)) for _, v in sorted(by_pass.items())]
    return sorted(by_pass), [math.hypot(a[0] - b[0], a[1] - b[1]) > MOVED for a, b in zip(means, means[1:])]


def still_run(rows):
    """Where the longest still run of turned() lies, for the reader of a failed turn: (the pass it follows, the pass of the
    next move or None when the corners never moved again)."""
    passes, moves = pass_moves(rows)
    best, start = (0, 0), 0
    for i, m in enumerate(moves + [True]):
        if m:
            best = max(best, (i - start, -start))
            start = i + 1
    length, first = best[0], -best[1]
    return passes[first] if passes else None, passes[first + length + 1] if first + length < len(moves) else None


def edges_of(poly):
    """The outer edges of a polygon as pairs of corner indices (a quad is drawn as 0 1 2 and 1 2 3: its outline is 0 1 3 2)."""
    return ((0, 1), (1, 3), (3, 2), (2, 0)) if poly["code"] & 8 else ((0, 1), (1, 2), (2, 0))


def on_picture(one, two):
    """Whether the edge between two whole-pixel places has a point inside the picture, PICTURE with MARGIN pixels around it
    (an exact copy lies up to a few pixels beside its words). The game's packets count from the picture's corner: its
    drawing offset is x 0 and y 0 or 256, the corner of the buffer it draws (docs/design-2.0/flicker.md, "The game draws
    into two buffers in turn"), so a word is a place in the picture."""
    t0, t1 = 0.0, 1.0
    for at, step, low, high in ((one[0], two[0] - one[0], -MARGIN, PICTURE[0] - 1 + MARGIN), (one[1], two[1] - one[1], -MARGIN, PICTURE[1] - 1 + MARGIN)):
        if step == 0:
            if not low <= at <= high:
                return False
            continue
        a, b = (low - at) / step, (high - at) / step
        t0, t1 = max(t0, min(a, b)), min(t1, max(a, b))
    return t0 <= t1


def edge_crop(one, two, size=(80, 60)):
    """The shown part's --crop (x, y, w, h in original pixels, inside the picture) around the middle of the part of an edge
    that lies in the picture; None for an edge that has no point in the picture itself."""
    t0, t1 = 0.0, 1.0
    for at, step, high in ((one[0], two[0] - one[0], PICTURE[0] - 1), (one[1], two[1] - one[1], PICTURE[1] - 1)):
        if step == 0:
            if not 0 <= at <= high:
                return None
            continue
        a, b = (0 - at) / step, (high - at) / step
        t0, t1 = max(t0, min(a, b)), min(t1, max(a, b))
    if t0 > t1:
        return None
    t = (t0 + t1) / 2
    mid = (one[0] + t * (two[0] - one[0]), one[1] + t * (two[1] - one[1]))
    return tuple(min(max(0, round(m) - s // 2), full - s) for m, s, full in zip(mid, size, PICTURE)) + tuple(size)


def cracks(polys, scale):
    """The edges that two polygons of one pass share (the same two position words). Returns a dict:
    mixed: edges with an exactly drawn and a whole-pixel copy; mixed_max, mixed_mean: how far the copies' ends are apart at most,
    in pixels at `scale`; exact: edges whose copies are all drawn exactly; exact_differ: of them, with different places (more
    than SAME); exact_max: the largest such difference; whole: edges with whole-pixel copies only; worst: the mixed edge whose
    copies are farthest apart, as (pass, one end's whole-pixel place, the other's), or None without a mixed edge: where to look;
    seen, seen_max, seen_mean, seen_worst: the same of the mixed edges that reach the picture (on_picture)."""
    by_pass = defaultdict(list)
    for p in polys:
        by_pass[p["pass"]].append(p)
    out = {"mixed": 0, "mixed_max": 0.0, "mixed_sum": 0.0, "exact": 0, "exact_differ": 0, "exact_max": 0.0, "whole": 0, "passes": len(by_pass),
           "worst": None, "seen": 0, "seen_max": 0.0, "seen_sum": 0.0, "seen_worst": None}
    for at, ps in by_pass.items():
        shared = defaultdict(list)
        for p in ps:
            for i, j in edges_of(p):
                a, b = p["corners"][i], p["corners"][j]
                if a[0] == b[0]:
                    continue
                key = (min(a[0], b[0]), max(a[0], b[0]))
                ends = sorted((a, b), key=lambda c: c[0])
                shared[key].append([e[3][:2] if p["drawn"] else None for e in ends])
        for (wa, wb), copies in shared.items():
            if len(copies) < 2:
                continue
            drawn = [c for c in copies if c[0] is not None]
            if not drawn:
                out["whole"] += 1
            elif len(drawn) == len(copies):
                out["exact"] += 1
                gap = max(math.hypot(c[k][0] - drawn[0][k][0], c[k][1] - drawn[0][k][1]) for c in drawn for k in (0, 1))
                if gap > SAME:
                    out["exact_differ"] += 1
                    out["exact_max"] = max(out["exact_max"], gap * scale)
            else:
                gap = max(math.hypot(c[k][0] - word_xy(w)[0], c[k][1] - word_xy(w)[1]) for c in drawn for k, w in ((0, wa), (1, wb)))
                out["mixed"] += 1
                out["mixed_sum"] += gap * scale
                if out["worst"] is None or gap * scale > out["mixed_max"]:
                    out["worst"] = (at, word_xy(wa), word_xy(wb))
                out["mixed_max"] = max(out["mixed_max"], gap * scale)
                if on_picture(word_xy(wa), word_xy(wb)):
                    out["seen"] += 1
                    out["seen_sum"] += gap * scale
                    if out["seen_worst"] is None or gap * scale > out["seen_max"]:
                        out["seen_worst"] = (at, word_xy(wa), word_xy(wb))
                    out["seen_max"] = max(out["seen_max"], gap * scale)
    out["mixed_mean"] = out["mixed_sum"] / out["mixed"] if out["mixed"] else 0.0
    out["seen_mean"] = out["seen_sum"] / out["seen"] if out["seen"] else 0.0
    return out


def trace_counts(polys):
    """{(stage, code): [polygons per result]} of a trace."""
    out = defaultdict(lambda: [0] * len(RESULTS))
    for p in polys:
        out[(p["stage"], p["code"])][p["result"]] += 1
    return dict(out)


def program_counts(text):
    """{(stage, code): [polygons per result]} of a log's `steady:` lines (--steady-count); a Problem when there are none."""
    out = {(int(s), int(c, 16)): [int(v) for v in rest] for s, c, *rest in STAGE_RE.findall(text)}
    if not out:
        raise Problem("no line `steady: stage N code XXh: ...` (was the run started with --steady-count?)")
    return out


def lookup_counts(text):
    """{(stage, code): (all, some, none + no address)} of a log's `precise:` lines (--precise count); stage `other` is 64."""
    out = {(64 if s == "other" else int(s), int(c, 16)): (int(a), int(so), int(no) + int(na)) for s, c, a, so, no, na in PRECISE_CODE_RE.findall(text)}
    if not out:
        raise Problem("no line `precise: stage N code XXh: ...` (was the run started with --precise count?)")
    return out


def compare_counts(steady, lookup):
    """The (stage, code) rows where the feature's counts are not the lookup's: exact + expired + clipped = all, some = some,
    no record = none + no address."""
    bad = []
    for key in sorted(set(steady) | set(lookup)):
        s = steady.get(key, [0] * len(RESULTS))
        mine = (s[0] + s[3] + s[4], s[2], s[1])
        if mine != lookup.get(key, (0, 0, 0)):
            bad.append(f"stage {key[0]} code {key[1]:02X}h: the feature counted all/some/none {mine}, the lookup {lookup.get(key, (0, 0, 0))}")
    return bad


def stage_table(counts):
    """Report lines: per stage the polygons, the share drawn exactly, and what is not, by code and reason."""
    lines = []
    for stage in sorted({s for s, _ in counts}):
        rows = {c: v for (s, c), v in counts.items() if s == stage}
        total = sum(sum(v) for v in rows.values())
        exact = sum(v[0] for v in rows.values())
        rest = [f"{c:02X}h {RESULTS[r]} {v[r]}" for c, v in sorted(rows.items()) for r in range(1, len(RESULTS)) if v[r]]
        lines.append(f"stage   {stage}: {total} polygons, {exact} exact ({1000 * exact // max(1, total)} permille); not exact: " + ("; ".join(rest) or "none"))
    return lines


# ---- pictures -----------------------------------------------------------------------------------------------------------------

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png_rows(w, h, rgb):
    return zlib.compress(b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h)), 6)


def write_png(path, w, h, rgb):
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", png_rows(w, h, rgb))
                           + chunk(b"IEND", b""))


def write_apng(path, w, h, frames, ms):
    """An animated PNG of RGB frames of one size, `ms` milliseconds each, looping."""
    out = [b"\x89PNG\r\n\x1a\n", chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)), chunk(b"acTL", struct.pack(">II", len(frames), 0))]
    seq = 0
    for i, rgb in enumerate(frames):
        out.append(chunk(b"fcTL", struct.pack(">IIIIIHHBB", seq, w, h, 0, 0, ms, 1000, 0, 0)))
        seq += 1
        if i == 0:
            out.append(chunk(b"IDAT", png_rows(w, h, rgb)))
        else:
            out.append(chunk(b"fdAT", struct.pack(">I", seq) + png_rows(w, h, rgb)))
            seq += 1
    out.append(chunk(b"IEND", b""))
    Path(path).write_bytes(b"".join(out))


def crop(pic, box):
    """The (x, y, w, h) box of a (w, h, rgb) picture as rgb rows; a box that does not fit is a Problem."""
    w, h, rgb = pic
    x, y, cw, ch = box
    if x < 0 or y < 0 or x + cw > w or y + ch > h:
        raise Problem(f"the crop {box} does not fit the {w}x{h} window")
    return [rgb[((y + r) * w + x) * 3:((y + r) * w + x + cw) * 3] for r in range(ch)]


def differing(one, two):
    """(count, box) of the pixels two lists of rgb rows differ in; the box (x0, y0, x1, y1) of them, None without any. Rows of
    different sizes are a Problem: half a comparison says nothing."""
    if len(one) != len(two) or any(len(a) != len(b) or len(a) % 3 for a, b in zip(one, two)) or not one:
        raise Problem("two pictures of different sizes (or none) cannot be compared")
    n, box = 0, None
    for y, (a, b) in enumerate(zip(one, two)):
        if a == b:
            continue
        for i in range(0, len(a), 3):
            if a[i:i + 3] != b[i:i + 3]:
                x = i // 3
                n += 1
                box = (x, y, x, y) if box is None else (min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y))
    return n, box


def flat_boxes(specs):
    """--flat NAME[@X,Y,W,H] ... as {name: None (the whole window) or (x, y, w, h)}; a spec that does not read is a Problem."""
    out = {}
    for spec in specs:
        name, _, box = spec.partition("@")
        try:
            out[name] = tuple(int(v) for v in box.split(",")) if box else None
            if not name or (box and (len(out[name]) != 4 or min(out[name]) < 0 or out[name][2] == 0 or out[name][3] == 0)):
                raise ValueError
        except ValueError:
            raise Problem(f"--flat {spec}: NAME or NAME@X,Y,W,H") from None
    return out


def beside(blocks, gap=4):
    """Blocks of rows of one height side by side with a white gap; returns (w, h, rgb)."""
    h = len(blocks[0])
    rows = [(b"\xff" * (3 * gap)).join(b[r] for b in blocks) for r in range(h)]
    return len(rows[0]) // 3, h, b"".join(rows)


def above(pics, gap=4):
    w = pics[0][0]
    return w, sum(p[1] for p in pics) + gap * (len(pics) - 1), (b"\xff" * (3 * w * gap)).join(p[2] for p in pics)


# ---- the runs -----------------------------------------------------------------------------------------------------------------

def steady_args(a, mode, trace=None):
    """pc_game's arguments of one mode of this tool at a.scale; `trace`: (file, first pass, last pass)."""
    import scale_play as sp
    out = sp.scale_args(a.scale) + ["--precise-trace", str(TRACE_EVERY)]
    if mode == "measure":
        out += ["--steady-measure", "--steady-count", "--precise", "count"]
    elif mode == "on":
        out += ["--option", "graphics.steady_models=on", "--steady-count"]
    elif mode not in ("plain", "base"):
        raise Problem(f"no mode {mode}")
    if trace is not None and mode in ("measure", "on"):
        out += ["--steady-trace", f"{trace[0]}@{trace[1]}-{trace[2]}"]
    return out


def judge_gpu_words(ref, run):
    """The --precise-trace lines of two runs (the words at the GPU's ports per pass, every TRACE_EVERY-th with the RAM's hash)."""
    import precise_check as pck
    try:
        a, b = pck.trace(ref.text), pck.trace(run.text)
    except pck.Fail as e:
        return [f"{run.name} against {ref.name}: {e}"]
    why = pck.compare_traces(a, b)
    return [f"{run.name}: the words at the GPU's ports differ from {ref.name}'s: {why}"] if why else []


def judge_feature_lines(run, mode):
    """A run's own lines of the feature: drawn exactly only with the option on."""
    problems = []
    m = RENDERER_RE.findall(run.text)
    if mode in ("plain", "base", "off"):
        if "steady:" in run.text:
            problems.append(f"{run.name}: a run with the option off printed a line of the feature")
        return problems
    if "steady: the trace could not be written whole" in run.text:
        problems.append(f"{run.name}: the program says the trace could not be written whole")
    if len(m) != 1:
        return problems + [f"{run.name}: no line `steady: renderer: ...` (or more than one)"]
    drawn, wrapped, refused = (int(v) for v in m[0])
    if mode == "on" and drawn == 0:
        problems.append(f"{run.name}: the option was on and no polygon was drawn exactly")
    if mode == "measure" and (drawn or wrapped or refused):
        problems.append(f"{run.name}: a measured run drew {drawn} polygons exactly")
    if refused:
        problems.append(f"{run.name}: the renderer refused {refused} places")
    return problems


def turn_setup(a, sp, program, out, label, moments, presses, card_opts, extra_passes=()):
    """The probe of a group with the turn added: returns (moments with the turn's, presses with the turn, last moment's pass,
    {moment name: vblank})."""
    end, _, _ = sp.probe(a, program, out, label, moments, presses, card_opts)
    turn = [{"spec": f"pass:{end + 1}", "button": a.turn_button, "hold": a.turn}]
    more = [{"name": f"turn-{k}", "spec": f"pass:{end + k}", "what": "a pass of the turn"} for k in extra_passes]
    if more:
        _, at, _ = sp.probe(a, program, out, label + "-turn", moments + more, presses + turn, card_opts)
    else:
        at = {}
    return moments + more, presses + turn, end, at


def part_path(a, sp, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    if a.base_program:      # held here too, where the comparison is made: whoever calls this part cannot compare the tip with itself
        same = base_is_tip(program, ROOT / a.base_program)
        if same:
            raise Problem(same)
    ms, pr, end, _ = turn_setup(a, sp, program, out, label, moments, presses, card_opts, (a.turn // 4, a.turn // 2, a.turn - 5))
    frames = end + a.turn + 2
    common = (ms, pr, card_opts, frames)
    report.append(f"probe   {label}: the moment at pass {end}; {a.turn_button} held over the passes {end + 1}..{end + a.turn}; the runs end at pass {frames}")
    runs = {"off": sp.Run(a, program, out, label, "off", [], *common)}
    traces = {}
    modes = ["plain", "measure", "on"] + (["base"] if a.base_program else [])
    for mode in modes:
        trace = None
        if mode in ("measure", "on"):
            traces[mode] = out / label / mode / "steady.trace"
            traces[mode].parent.mkdir(parents=True, exist_ok=True)
            traces[mode].unlink(missing_ok=True)
            trace = (traces[mode], end + 1, end + a.turn)
        args = steady_args(a, mode, trace) + list(a.vulkan_arg)
        runs[mode] = sp.Run(a, ROOT / a.base_program if mode == "base" else program, out, label, mode, args, *common)
    for mode, run in runs.items():
        report.append(run.line())
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
    if problems:
        return problems, report
    for mode in modes:
        run = runs[mode]
        problems += [f"{run.name}: {p}" for p in sp.judge_vulkan(run, [a.scale])]
        got, lines = sp.judge_definition(runs["off"], run)
        problems += got
        report += lines
        problems += judge_feature_lines(run, mode)
        if mode != "plain":
            problems += judge_gpu_words(runs["plain"], run)
        for m in ms:    # the picture at the original size: the native picture
            ref, pic = runs["plain"].picture(m["name"]), run.picture(m["name"])
            if ref is None or pic is None:
                problems.append(f"{run.name}: no picture of {m['name']}")
            elif pic != ref:
                problems.append(f"{run.name}: the picture of {m['name']} at the original size is not plain's")
    report.append(f"native  {label}: {len(ms)} pictures at the original size, " + ("equal in " + ", ".join(modes) if not any("original size" in p for p in problems) else "DIFFERENT"))
    got, lines = judge_expected({mode: runs[mode].text for mode in modes}, a.expect_line)
    problems += got
    report += lines
    polys = {}
    for mode in ("measure", "on"):
        if not traces[mode].is_file() or traces[mode].stat().st_size == 0:
            problems.append(f"{label} {mode}: no trace")
            continue
        polys[mode], begun, closing = parse_window(traces[mode].read_text())
        got = judge_window(polys[mode], begun, closing, end + 1, end + a.turn, runs[mode].text)
        problems += [f"{label} {mode}: {p}" for p in got]
        report.append(f"whole   {label} {mode}: the trace holds " + (f"every pass {end + 1}..{end + a.turn} of the turn and {len(polys[mode])} polygons; "
                      "the program's count and the lookup's own count of the window are the same number" if not got else "NOT the whole turn"))
        if not any(p["result"] == 0 for p in polys[mode]):
            problems.append(f"{label} {mode}: the trace has no exact polygon")
    if len(polys) < 2 or problems:
        return problems, report
    problems += [f"{label}: {p}" for p in judge_twin_traces(polys["measure"], polys["on"])]
    for mode in ("measure", "on"):
        got, rows = judge_places(polys[mode])
        problems += [f"{label} {mode}: {p}" for p in got]
        n, largest, mean = distances(rows, a.scale)
        moved, of, still = turned(rows)
        if not moved or still > STILL:
            after, until = still_run(rows)
            problems.append(f"{label} {mode}: the corners moved in {moved} of {of} passes and stood still for {still} following passes "
                            f"(more than {STILL}; after pass {after}, {'to the end of the turn' if until is None else f'moving again at pass {until}'}): "
                            "the camera did not turn")
        ideal = sum(1 for p in polys[mode] if p["result"] == 0 for c in p["corners"] if c[2] == 0)
        report.append(f"path    {label} {'off (whole pixels drawn)' if mode == 'measure' else 'on'}: {n} corners of exact polygons over "
                      f"{of + 1} passes (moving in {moved}, the longest still run {still}), drawn place to exact place at {a.scale}x: largest {largest:.4f} px, mean {mean:.4f} px; "
                      f"{ideal} by the ideal division, {n - ideal} by the record's own place")
    c = cracks(polys["on"], a.scale)
    report.append(f"cracks  {label} on: {c['passes']} passes; shared edges: {c['mixed']} with an exact and a whole-pixel copy (the copies at most "
                  f"{c['mixed_max']:.3f} px apart at {a.scale}x, mean {c['mixed_mean']:.3f}), {c['exact']} between exact polygons, of them "
                  f"{c['exact_differ']} with different places (largest {c['exact_max']:.3f} px), {c['whole']} between whole-pixel polygons")
    report.append(f"cracks  {label} on: of the {c['mixed']} mixed edges {c['seen']} reach the picture ({PICTURE[0]} x {PICTURE[1]} and {MARGIN} pixels around it; "
                  f"their copies at most {c['seen_max']:.3f} px apart at {a.scale}x, mean {c['seen_mean']:.3f}), {c['mixed'] - c['seen']} lie outside it whole")
    for what, key in (("the mixed edge with the copies farthest apart", "worst"), ("the same of those that reach the picture", "seen_worst")):
        if c[key]:
            at, one, two = c[key]
            report.append(f"cracks  {label} on: {what}: pass {at} (pass {at - end} of the turn: the shown part's "
                          f"--first), its ends at ({one[0]}, {one[1]}) and ({two[0]}, {two[1]}) by the packet's words (pixels of the original size)")
            box = edge_crop(one, two)
            if key == "seen_worst" and box:
                report.append(f"cracks  {label} on: its picture: --first {max(1, min(at - end, a.turn - 5))} --frames 6 --crop {' '.join(str(v) for v in box)}")
    window = trace_counts(polys["on"])
    report.append(f"window  {label}: the turn's {sum(sum(v) for v in window.values())} polygons by this file's count of the trace:")
    report += ["        " + ln for ln in stage_table(window)]
    try:
        whole = {}
        for mode in ("measure", "on"):
            whole[mode] = program_counts(runs[mode].text)
        if whole["measure"] != whole["on"]:
            problems.append(f"{label}: measure's and on's counts per stage differ")
        bad = compare_counts(whole["measure"], lookup_counts(runs["measure"].text))
        problems += [f"{label} measure: {b}" for b in bad[:6]]
        report.append(f"stages  {label}: the whole run by the program's count, " + ("equal to the lookup's own count per stage and code" if not bad else "NOT the lookup's"))
        report += ["        " + ln for ln in stage_table(whole["on"])]
    except Problem as e:
        problems.append(f"{label}: {e}")
    n = max(1, len(runs["plain"].passes))
    report.append(f"cost    {label}: {1000 * runs['plain'].seconds / n:.2f} ms a pass plain, {1000 * runs['on'].seconds / n:.2f} ms on, "
                  f"{1000 * runs['measure'].seconds / n:.2f} ms measured (wall clock of the whole run over {n} passes; this driver draws on the CPU)")
    return problems, report


def state_rows(text):
    """{pass: {field: value}} of a --jev-log's state lines (numbers as int, `shots` and the other texts as they stand)."""
    rows = {}
    for m in STATE_RE.finditer(text):
        row = {}
        for k, v in re.findall(r"(\w+)=(\S+)", m.group(2)):
            row[k] = int(v) if re.fullmatch(r"-?\d+", v) else v
        rows[int(m.group(1))] = row
    return rows


def load_situations(path, moments):
    """{moment name: {first, last, press, needs}} of the file's `situations:` section; a SetupError (redux_frame's) otherwise."""
    import redux_frame as rf
    doc = rf._read_doc(path)
    raw = doc.get("situations") if isinstance(doc, dict) else None
    if not isinstance(raw, dict):
        raise rf.SetupError(f"{path}: no `situations:` section (the played part's windows and needs)")
    out = {}
    for m in moments:
        e, where = raw.get(m["name"]), f"{path}: situation {m['name']}"
        if not isinstance(e, dict) or set(e) - {"passes", "press", "needs"} or not isinstance(e.get("passes"), int) or not 1 <= e["passes"] <= 6000:
            raise rf.SetupError(f"{where} needs passes (1..6000) and optionally press and needs")
        if not m["spec"].startswith("pass:"):
            raise rf.SetupError(f"{where}: the moment is not pass:P")
        needs = e.get("needs") or {}
        if not isinstance(needs, dict) or not needs:
            raise rf.SetupError(f"{where}: no needs: a situation nothing proves was reached")
        first = int(m["spec"][5:])
        out[m["name"]] = {"first": first, "last": first + e["passes"] - 1, "press": rf.parse_presses(e.get("press"), path, f"situation {m['name']} press"),
                          "needs": needs}
    unknown = sorted(set(raw) - {m["name"] for m in rf.load_moments(path)})
    if unknown:
        raise rf.SetupError(f"{path}: situations without a moment: {', '.join(unknown)}")
    return out


def fast_turn(rows, first, last, need):
    """(pass the turn starts at, pass it ends at, its size) of the first change of heading by `need` or more within TURN_SPAN
    following passes of the window, or None."""
    for p in range(first, last + 1):
        for q in range(p + 1, min(p + TURN_SPAN, last) + 1):
            if p in rows and q in rows:
                d = abs(rows[q]["yaw"] - rows[p]["yaw"]) % 4096
                d = min(d, 4096 - d)
                if d >= need:
                    for later in range(q - 1, p, -1):      # the shortest span that ends there
                        e = abs(rows[q]["yaw"] - rows[later]["yaw"]) % 4096 if later in rows else 0
                        if min(e, 4096 - e) >= need:
                            return later, q, min(e, 4096 - e)
                    return p, q, d
    return None


def pressed(presses, button, first, last):
    """Whether a press of the list holds `button` in a pass first..last (pass: specs only; another spec counts as held: unknown)."""
    for e in presses:
        if button not in e["button"].split("+"):
            continue
        if not e["spec"].startswith("pass:"):
            return True
        at = int(e["spec"][5:])
        if at <= last and at + int(e.get("hold") or 6) - 1 >= first:
            return True
    return False


def judge_needs(name, sit, rows, presses, picture, exact):
    """(problems, lines) of one situation: each need held against the state lines `rows` of its window, the run's own press
    list, the native picture (w, h, rgb) at its moment and the count of polygons drawn exactly in it."""
    problems, lines = [], []
    first, last = sit["first"], sit["last"]
    window = [rows[p] for p in range(first, last + 1) if p in rows]
    if len(window) != last - first + 1:
        return [f"{name}: {len(window)} state lines for the {last - first + 1} passes {first}..{last}"], lines
    for key, want in sit["needs"].items():
        got = None
        if key in ("turn", "lock_then_turn"):
            hit = fast_turn(rows, first, last, want)
            if hit and key == "lock_then_turn":
                locked = [p for p in range(first, hit[0] + 1) if rows[p].get("lock") == 1]
                if not locked:
                    hit = None
            got = hit and f"the heading turns by {hit[2]} of 4096 over the passes {hit[0]}..{hit[1]}" + (
                f" (lock=1 from pass {locked[0]}, {len(locked)} passes before it)" if key == "lock_then_turn" else "")
        elif key == "special_shot":
            shots = [p for p in range(first, last + 1) if rows[p].get("shots", "-") != "-"]
            tri = pressed(presses, "TRIANGLE", first - SHOT_LEAD, last)
            square = pressed(presses, "SQUARE", first - SHOT_LEAD, last)
            got = shots and tri and not square and (f"a shot record in use in {len(shots)} passes (first {shots[0]}), TRIANGLE pressed, no SQUARE; "
                                                  f"armed weapon mode={rows[shots[0]].get('mode')} wsel={rows[shots[0]].get('wsel')}")
        elif key == "no_special":
            bare = all(r.get("wsel") == 0 and r.get("mode") == 0 for r in window)
            fired = [p for p in range(first, last + 1) if rows[p].get("fire") == 1]
            got = bare and fired and f"wsel=0 and mode=0 in all {len(window)} passes, fire=1 in {len(fired)} (first {fired[0]})"
        elif key in ("l1_turns", "l1_no_turn"):
            yaws = sorted({r["yaw"] for r in window})
            l1 = pressed(presses, "L1", first, last)
            if key == "l1_turns":
                got = l1 and window[0]["yaw"] != window[-1]["yaw"] and (
                    f"L1 pressed, the heading goes from {window[0]['yaw']} to {window[-1]['yaw']} ({len(yaws)} values)")
            else:
                got = l1 and len(yaws) == 1 and f"L1 pressed, the heading is {yaws[0]} in all {len(window)} passes"
        elif key == "colours24":
            odd = picture and sum(1 for v in picture[2] if v not in FIVE_BIT)
            got = odd and f"{odd} of the native picture's {len(picture[2])} colour values are none a 15-bit pixel has"
        elif key == "exact":
            if want not in ("some", "none"):
                problems.append(f"{name}: need exact: {want!r} is not some or none")
                continue
            got = (exact > 0) == (want == "some") and f"{exact} polygons drawn exactly"
            want = f"{want} (got {exact})"
        else:
            held = [p for p in range(first, last + 1) if rows[p].get(key) == want]
            got = held and f"{key}={want} in {len(held)} of {len(window)} passes (first {held[0]})"
        if got:
            lines.append(f"need    {name}: {key}: {got}")
        else:
            problems.append(f"{name}: the need {key}: {want} is not met in the passes {first}..{last}: the run did not reach the situation")
    return problems, lines


def judge_base(base, tip, off_chain):
    """The option off against the integration branch's program (the played part with --base-program): `base` and `tip` are the
    two programs' runs on the original renderer with the same arguments, each {ok, msg, chain, sound, states, pictures}.
    (problems, lines): every output must be there and be the same; `off_chain`, the chain of the tool's own `off` run, ties the
    pair to the runs the option is judged against. Nothing missing reads as equal."""
    problems, lines = [], []
    for name, r in (("base", base), ("tip", tip)):
        if not r["ok"]:
            problems.append(f"{name}: the run did not end at its frame bound ({r['msg']})")
    if problems:
        return problems, lines
    import vk_shadow as vs
    for what, key in (("the RAM hash chain", "chain"), ("the sound", "sound"), ("the state lines", "states"), ("the native pictures", "pictures")):
        b, t = base[key], tip[key]
        if not b or not t or (key == "pictures" and (None in b.values() or None in t.values())):
            problems.append(f"base: {what}: missing in the base's or the tip's run (nothing compared)")
        elif key == "chain":
            why = vs.compare_chains(b, t)
            if why is not None:
                problems.append(f"base: the tip's RAM hash chain with the option off is not the base program's: {why}")
            else:
                lines.append(f"{len(t)} checkpoints equal")
        elif b != t:
            problems.append(f"base: {what} of the tip with the option off are not the base program's")
        else:
            lines.append(f"{what[4:]} equal ({len(t) if key != 'sound' else str(t[0]) + ' bytes'})")
    if not problems and (off_chain is None or vs.compare_chains(off_chain, tip["chain"]) is not None):
        problems.append("base: the tip's run with the base's arguments does not have the chain of the tool's own `off` run")
    return problems, lines


def base_twin(a, sp, program, out, label, moments, presses, card_opts, frames, first, more):
    """The two runs judge_base compares: `program` and --base-program on the original renderer, with only arguments both take."""
    def one(mode, exe):
        folder = out / label / mode
        folder.mkdir(parents=True, exist_ok=True)
        log, ram, wav, jev = folder / "pc_game.log", folder / "ramhash.json", folder / "sound.wav", folder / "state.jev"
        files = {m["name"]: folder / f"{m['name']}.png" for m in moments}
        for f in (ram, wav, jev, *files.values()):
            f.unlink(missing_ok=True)
        extra = ["--frames", str(frames), "--ramhash", str(ram), "--checkpoints", str(sp.vs.MAX_CHECKPOINTS), "--audio-wav", str(wav),
                 *sp.game_run.disc_args(a.cue, []), *card_opts, *more,
                 "--jev-log", os.path.relpath(jev, ROOT), "--jev-from", str(first), "--jev-step", "1", "--jev-recs"]
        for m in moments:
            extra += ["--dump-at", m["spec"], str(files[m["name"]])]
        with tempfile.TemporaryDirectory(prefix="steady-base-", dir=out) as work:
            script = Path(work) / "run.press"
            script.write_text(sp.pressscript.format_script(presses, min_hold=1))
            ok, msg = sp.game_run.run(exe, a.timeout, log, extra + ["--press-file", str(script)])
        r = dict(ok=ok and f"frames {frames} reached" in msg, msg=msg, chain=None, sound=None, states={}, pictures={})
        if r["ok"]:
            try:
                r["chain"] = sp.vs.chain(ram)
            except (OSError, ValueError, KeyError):
                pass
            if wav.is_file():
                r["sound"] = (wav.stat().st_size, hashlib.sha256(wav.read_bytes()).hexdigest())
            r["states"] = state_rows(jev.read_text(errors="replace")) if jev.is_file() else {}
            r["pictures"] = {n: (sp.rf.read_png(f.read_bytes()) if f.is_file() else None) for n, f in files.items()}
        return r
    return one("base", ROOT / a.base_program), one("tip-as-base", program)


def judge_expected(texts, patterns):
    """(problems, lines): every pattern of --expect-line must fit a line of every run's output (`texts`: {mode: output}); the line
    of the last run is printed. With --game-arg / --vulkan-arg: the proof that the program did what the argument asks for."""
    problems, lines = [], []
    for pattern in patterns:
        found = {mode: re.search(pattern, text, re.M) for mode, text in texts.items()}
        missing = [mode for mode, m in found.items() if m is None]
        if missing or not found:
            problems.append(f"no line fits --expect-line {pattern!r} in the run(s) {', '.join(missing) or 'none given'}")
        else:
            m = list(found.values())[-1]
            line = m.string[m.string.rfind("\n", 0, m.start()) + 1:m.string.find("\n", m.end()) if "\n" in m.string[m.end():] else len(m.string)]
            lines.append(f"{pattern!r} in {', '.join(found)}: {line.strip()}")
    return problems, lines


def state_summary(name, sit, rows):
    """The scout's lines: what the state lines hold over a situation's window."""
    out, first, last = [], sit["first"], sit["last"]
    window = [(p, rows[p]) for p in range(first, last + 1) if p in rows]
    for key in ("stage", "gmode", "mode", "wsel", "lock", "fire", "hp", "msg", "title"):
        runs = []
        for p, r in window:
            if runs and runs[-1][0] == r.get(key):
                runs[-1][2] = p
            else:
                runs.append([r.get(key), p, p])
        out.append(f"scout   {name}: {key}: " + " ".join(f"{v}@{a}" + (f"-{b}" if b != a else "") for v, a, b in runs[:24])
                   + (f" ... ({len(runs)} runs)" if len(runs) > 24 else ""))
    shots = [p for p, r in window if r.get("shots", "-") != "-"]
    best = None
    for p, _ in window:
        for q in range(p + 1, min(p + TURN_SPAN, last) + 1):
            if q in rows:
                d = abs(rows[q]["yaw"] - rows[p]["yaw"]) % 4096
                d = min(d, 4096 - d)
                if best is None or d > best[2]:
                    best = (p, q, d)
    out.append(f"scout   {name}: shots in use in {len(shots)} passes" + (f" (first {shots[0]}, last {shots[-1]})" if shots else "")
               + (f"; the largest change of heading within {TURN_SPAN} passes: {best[2]} over {best[0]}..{best[1]}" if best else ""))
    return out


def part_played(a, sp, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    sits = {m["name"]: a.situations[m["name"]] for m in moments}
    first, last = min(s["first"] for s in sits.values()), max(s["last"] for s in sits.values())
    pr = presses + [e for s in sits.values() for e in s["press"]]
    frames = last + 2
    scheme = ["--option", f"controls.scheme={a.scheme}"] if a.scheme else []
    report.append(f"probe   {label}: {len(sits)} situations over the passes {first}..{last}; the runs end at pass {frames}"
                  + (f"; control scheme {a.scheme}" if a.scheme else ""))

    def run(mode, trace=None):
        log = out / label / mode / "state.jev"
        log.parent.mkdir(parents=True, exist_ok=True)
        log.unlink(missing_ok=True)
        args = ([] if mode == "off" else steady_args(a, mode, trace) + list(a.vulkan_arg)) + scheme + list(a.game_arg) + [
            "--jev-log", os.path.relpath(log, ROOT), "--jev-from", str(first), "--jev-step", "1", "--jev-recs"]
        r = sp.Run(a, program, out, label, mode, args, moments, pr, card_opts, frames)
        r.states = state_rows(log.read_text(errors="replace")) if log.is_file() else {}
        return r

    runs = {"off": run("off")}
    if a.scout:
        report.append(runs["off"].line())
        for name, sit in sits.items():
            report += state_summary(name, sit, runs["off"].states)
        for pattern in a.expect_line:       # what the judged run will be asked for, shown from the one run made here
            got = [ln for ln in runs["off"].text.splitlines() if re.search(pattern, ln)]
            report += [f"scout   {label}: --expect-line {pattern!r}: {ln}" for ln in got[:6]] or [f"scout   {label}: --expect-line {pattern!r}: NO LINE"]
        return ([] if runs["off"].ok else [f"{runs['off'].name}: the run did not end at its frame bound ({runs['off'].msg})"]), report
    traces = {}
    for mode in ("plain", "measure", "on"):
        trace = None
        if mode != "plain":
            traces[mode] = out / label / mode / "steady.trace"
            traces[mode].parent.mkdir(parents=True, exist_ok=True)
            traces[mode].unlink(missing_ok=True)
            trace = (traces[mode], first, last)
        runs[mode] = run(mode, trace)
    for r in runs.values():
        report.append(r.line())
        if not r.ok:
            problems.append(f"{r.name}: the run did not end at its frame bound ({r.msg}; log {r.log})")
    if problems:
        return problems, report
    for mode in ("plain", "measure", "on"):
        r = runs[mode]
        problems += [f"{r.name}: {p}" for p in sp.judge_vulkan(r, [a.scale])]
        got, lines = sp.judge_definition(runs["off"], r)
        problems += got
        report += lines
        problems += judge_feature_lines(r, mode)
        if mode != "plain":
            problems += judge_gpu_words(runs["plain"], r)
        for m in moments:
            ref, pic = runs["plain"].picture(m["name"]), r.picture(m["name"])
            if ref is None or pic is None:
                problems.append(f"{r.name}: no picture of {m['name']}")
            elif pic != ref:
                problems.append(f"{r.name}: the picture of {m['name']} at the original size is not plain's")
        if r.states != runs["off"].states or not r.states:
            problems.append(f"{r.name}: the state lines of the passes {first}..{frames} are not off's (or there are none)")
    if a.base_program:      # the option off = the integration branch: its program knows neither the lookup nor the scale, so the
        same = base_is_tip(program, ROOT / a.base_program)      # comparison is made on the original renderer
        if same:
            return problems + [same], report
        base, tip = base_twin(a, sp, program, out, label, moments, pr, card_opts, frames, first, scheme + list(a.game_arg))
        got, lines = judge_base(base, tip, runs["off"].chain)
        problems += [f"{label}: {p}" for p in got]
        report.append(f"base    {label}: the base program against the tip with the option off, the original renderer, {frames} passes: "
                      + ("; ".join(lines) if not got else "NOT EQUAL"))
    got, lines = judge_expected({mode: runs[mode].text for mode in ("plain", "measure", "on")}, a.expect_line)
    problems += [f"{label}: {p}" for p in got]
    report += [f"expect  {label}: {ln}" for ln in lines]
    report.append(f"states  {label}: {len(runs['off'].states)} state lines, " + ("equal in off, plain, measure, on"
                  if not any("state lines" in p for p in problems) else "DIFFERENT"))
    polys = {}
    for mode in ("measure", "on"):
        if not traces[mode].is_file() or traces[mode].stat().st_size == 0:
            problems.append(f"{label} {mode}: no trace")
            continue
        with open(traces[mode]) as f:
            polys[mode], begun, closing = parse_window(f, [(s["first"], s["last"]) for s in sits.values()])
        got = judge_window(polys[mode], begun, closing, first, last, runs[mode].text)
        problems += [f"{label} {mode}: {p}" for p in got]
        report.append(f"whole   {label} {mode}: the trace holds " + (f"every pass {first}..{last} and {polys[mode].total} polygons; "
                      "the program's count and the lookup's own count of the window are the same number" if not got else "NOT the whole window"))
    if len(polys) < 2:
        return problems, report
    problems += [f"{label}: {p}" for p in judge_twin_traces(polys["measure"], polys["on"])]
    for m in moments:
        name, sit = m["name"], sits[m["name"]]
        part = {mode: [p for p in polys[mode] if sit["first"] <= p["pass"] <= sit["last"]] for mode in polys}
        exact = sum(1 for p in part["on"] if p["drawn"])
        got, lines = judge_needs(name, sit, runs["plain"].states, pr, runs["plain"].picture(name), exact)
        problems += got
        report += lines
        dist = {}
        for mode in ("measure", "on"):
            got, rows = judge_places(part[mode])
            problems += [f"{label} {name} {mode}: {p}" for p in got]
            dist[mode] = distances(rows, a.scale)
        c = cracks(part["on"], a.scale)
        report.append(f"played  {name}: the passes {sit['first']}..{sit['last']}: {len(part['on'])} polygons asked about, {exact} drawn exactly; "
                      f"{dist['on'][0]} corners, drawn place to exact place at {a.scale}x: off largest {dist['measure'][1]:.4f} px, mean {dist['measure'][2]:.4f}; "
                      f"on largest {dist['on'][1]:.4f} px, mean {dist['on'][2]:.4f}; shared edges: {c['mixed']} mixed (at most {c['mixed_max']:.3f} px apart, "
                      f"{c['seen']} of them reach the picture, at most {c['seen_max']:.3f}), {c['exact']} between exact polygons, {c['exact_differ']} of them with different places")
    try:
        whole = {mode: program_counts(runs[mode].text) for mode in ("measure", "on")}
        if whole["measure"] != whole["on"]:
            problems.append(f"{label}: measure's and on's counts per stage differ")
        bad = compare_counts(whole["measure"], lookup_counts(runs["measure"].text))
        problems += [f"{label} measure: {b}" for b in bad[:6]]
        report.append(f"stages  {label}: the whole run by the program's count, " + ("equal to the lookup's own count per stage and code" if not bad else "NOT the lookup's"))
        report += ["        " + ln for ln in stage_table(whole["on"])]
    except Problem as e:
        problems.append(f"{label}: {e}")
    return problems, report


def part_twins(a, sp, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, _, _ = sp.probe(a, program, out, label, moments, presses, card_opts)
    frames = end + a.random_passes
    for seed in a.seeds:
        r = random.Random(f"steady-{label}-{seed}")
        extra = sp.random_presses(r, end + 1, a.random_passes)
        common = (moments, presses + extra, card_opts, frames)
        off = sp.Run(a, program, out, label, f"twin-{seed}-off", [], *common)
        plain = sp.Run(a, program, out, label, f"twin-{seed}-plain", steady_args(a, "plain"), *common)
        on = sp.Run(a, program, out, label, f"twin-{seed}-on", steady_args(a, "on"), *common)
        report.append(f"twin    {label} seed {seed}: {len(extra)} random presses over the passes {end + 1}..{frames}")
        report += [x.line() for x in (off, plain, on)]
        bad = [x for x in (off, plain, on) if not x.ok]
        problems += [f"{x.name}: the run did not end at its frame bound ({x.msg}; log {x.log})" for x in bad]
        if bad:
            continue
        for run, mode in ((plain, "plain"), (on, "on")):
            problems += [f"{run.name}: {p}" for p in sp.judge_vulkan(run, [a.scale])]
            got, lines = sp.judge_definition(off, run)
            problems += got
            report += lines
            problems += judge_feature_lines(run, mode)
        problems += judge_gpu_words(plain, on)
        for m in moments:
            if plain.picture(m["name"]) is None or plain.picture(m["name"]) != on.picture(m["name"]):
                problems.append(f"{on.name}: the picture of {m['name']} at the original size is not plain's (or is missing)")
        try:    # what the feature did in this run, per stage (the program's own count: --steady-count)
            report.append(f"stages  {label} twin-{seed}-on: the whole run by the program's count; pictures at the original size equal "
                          f"to plain's at {', '.join(m['name'] for m in moments)}")
            report += ["        " + ln for ln in stage_table(program_counts(on.text))]
        except Problem as e:
            problems.append(f"{on.name}: {e}")
    return problems, report


def part_shown(a, sp, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    first = a.turn // 3 if a.first is None else a.first
    ms, pr, end, at = turn_setup(a, sp, program, out, label, moments, presses, card_opts, range(first, first + a.frames))
    frames = end + a.turn + 2
    dumps = [at[f"turn-{k}"] for k in range(first, first + a.frames)]
    report.append(f"probe   {label}: the moment at pass {end}; the window is written at the vblanks {dumps[0]}..{dumps[-1]} "
                  f"(the passes {end + first}..{end + first + a.frames - 1} of the turn)")
    common = (ms, pr, card_opts, frames)
    off = sp.Run(a, program, out, label, "shown-off", [], *common)
    runs = {mode: sp.Run(a, program, out, label, f"shown-{mode}", steady_args(a, mode), *common, window=True, shown=dumps) for mode in ("plain", "on")}
    for run in (off, *runs.values()):
        report.append(run.line())
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
    if problems:
        return problems, report
    for mode, run in runs.items():
        if "Vulkan cannot start" in run.text or "Vulkan stopped" in run.text or "original size" in run.text or "does not fit" in run.text:
            problems.append(f"{run.name}: the renderer or the window's presenter did not hold")
        got, lines = sp.judge_definition(off, run)
        problems += got
        report += lines
        problems += judge_feature_lines(run, mode)
    pics = {mode: [run.window(v) for v in dumps] for mode, run in runs.items()}
    if any(p is None for ps in pics.values() for p in ps):
        return problems + [f"{label}: a picture of the window is missing"], report
    box = tuple(v * a.scale for v in a.crop)
    differ = []
    for p, o in zip(pics["plain"], pics["on"]):
        cp, co = crop(p, box), crop(o, box)
        differ.append(sum(1 for rp, ro in zip(cp, co) for i in range(0, len(rp), 3) if rp[i:i + 3] != ro[i:i + 3]))
    report.append(f"shown   {label}: {len(dumps)} frames of the {pics['on'][0][0]}x{pics['on'][0][1]} window; pixels of the crop "
                  f"{box[2]}x{box[3]} at ({box[0]}, {box[1]}) that differ between plain and on, per frame: " + " ".join(map(str, differ)))
    if not any(differ):
        problems.append(f"{label}: the window's crop is the same with the option on and off in every frame")
    if a.pictures:
        dest = Path(a.pictures).expanduser().resolve()
        dest.mkdir(parents=True, exist_ok=True)
        six = min(6, len(dumps))
        sheet = above([beside([crop(p, box) for p in pics[mode][:six]]) for mode in ("plain", "on")])
        write_png(dest / f"{label}-sheet-off-above-on.png", *sheet)
        both = [beside([crop(p, box), crop(o, box)]) for p, o in zip(pics["plain"], pics["on"])]
        write_apng(dest / f"{label}-turn-off-left-on-right.png", both[0][0], both[0][1], [b[2] for b in both], 133)
        w, h, rgb = pics["on"][0]
        write_png(dest / f"{label}-window-on.png", w, h, rgb)
        w, h, rgb = pics["plain"][0]
        write_png(dest / f"{label}-window-off.png", w, h, rgb)
        report.append(f"sheet   {label}: {dest / (label + '-sheet-off-above-on.png')} ({six} following passes, off above on), "
                      f"{dest / (label + '-turn-off-left-on-right.png')} (animated, {len(both)} passes), and the whole window of the first frame, off and on")
    return problems, report


def part_flat(a, sp, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, at, _ = sp.probe(a, program, out, label, moments, presses, card_opts)
    dumps = sorted(set(at.values()))
    common = (moments, presses, card_opts, end + 2)
    off = sp.Run(a, program, out, label, "flat-off", [], *common)
    runs = {mode: sp.Run(a, program, out, label, f"flat-{mode}", steady_args(a, mode), *common, window=True, shown=dumps) for mode in ("plain", "on")}
    for run in (off, *runs.values()):
        report.append(run.line())
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
    if problems:
        return problems, report
    for mode, run in runs.items():
        if "Vulkan cannot start" in run.text or "Vulkan stopped" in run.text or "original size" in run.text or "does not fit" in run.text:
            problems.append(f"{run.name}: the renderer or the window's presenter did not hold")
        got, lines = sp.judge_definition(off, run)
        problems += got
        report += lines
        problems += judge_feature_lines(run, mode)
    for m in moments:
        name = m["name"]
        plain, on = (runs[mode].window(at[name]) for mode in ("plain", "on"))
        if plain is None or on is None:
            problems.append(f"{label}: no picture of the window at {name}")
            continue
        judged = name in a.flat_boxes
        box = a.flat_boxes.get(name)
        box = (0, 0, plain[0], plain[1]) if box is None else tuple(v * a.scale for v in box)
        n, where = differing(crop(plain, box), crop(on, box))
        whole_n, whole = differing(crop(plain, (0, 0, plain[0], plain[1])), crop(on, (0, 0, on[0], on[1])))
        report.append(f"flat    {label} {name}: the {plain[0]}x{plain[1]} window, plain against on: {whole_n} pixels differ"
                      + (f" (within x {whole[0]}..{whole[2]}, y {whole[1]}..{whole[3]})" if whole else "") + "; "
                      + (f"judged: the box {box[2]}x{box[3]} at ({box[0]}, {box[1]}): {n} differ" if judged else "not judged (no --flat)"))
        if judged and n:
            problems.append(f"{label} {name}: {n} pixels of the box {box[2]}x{box[3]} at ({box[0]}, {box[1]}) differ with the option on "
                            f"(within x {where[0]}..{where[2]}, y {where[1]}..{where[3]} of the box): something flat moved")
        if a.pictures:
            dest = Path(a.pictures).expanduser().resolve()
            dest.mkdir(parents=True, exist_ok=True)
            for mode, pic in (("off", plain), ("on", on)):
                write_png(dest / f"flat-{name}-{mode}.png", *pic)
    return problems, report


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--part", action="append", choices=PARTS, help="default: path twins")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--base-program", metavar="FILE", help="a pc_game of the revision before the feature (the path part's `base` run); in the played part the integration branch's program: it and this program run once more on the original renderer with the arguments both take, and their RAM hash chain, sound, state lines and native pictures must be the same")
    ap.add_argument("--cue", default=None)
    ap.add_argument("--out", default=DEFAULT_OUT, help="logs, traces, RAM hash files, sound and pictures (under build/)")
    ap.add_argument("--moments", default=MOMENTS)
    ap.add_argument("--only", action="append", default=[], metavar="NAME", help="moments (default: all of the file)")
    ap.add_argument("--press-file", metavar="FILE", help="a committed press script: the input of the run from power-on (a moments "
                    "file without a `press:` list, as config/pc_scale_play_moments.yaml)")
    ap.add_argument("--scale", type=int, default=4, choices=range(2, 9), metavar="N")
    ap.add_argument("--turn", type=int, default=240, help="passes R1 is held after the moment")
    ap.add_argument("--turn-button", default="R1", choices=("R1", "L1", "UP", "DOWN", "LEFT", "RIGHT"), help="the button held over the turn")
    ap.add_argument("--flat", action="append", default=[], metavar="NAME[@X,Y,W,H]", help="the flat part: a moment whose window (or "
                    "that box of it, in pixels of the original size) must be the same with the option on")
    ap.add_argument("--frames", type=int, default=36, help="the shown part: following passes of the turn the window is written at")
    ap.add_argument("--first", type=int, metavar="K", help="the shown part: the pass of the turn of the first frame (default: a third "
                    "of the turn; the path part prints the pass of its widest mixed edge)")
    ap.add_argument("--crop", type=int, nargs=4, default=[96, 64, 128, 96], metavar=("X", "Y", "W", "H"),
                    help="the shown part's crop, in pixels of the original size")
    ap.add_argument("--seeds", type=int, nargs="+", default=[11, 12], help="the twins part's seeds")
    ap.add_argument("--random-passes", type=int, default=1200, help="the twins part: passes of random input after the moment")
    ap.add_argument("--scheme", choices=("1.0", "2.0"), help="the played part: every run with --option controls.scheme=V")
    ap.add_argument("--game-arg", action="append", default=[], metavar="ARG", help="the played part: one more argument of pc_game in "
                    "every run (give as --game-arg=--skip-cutscene)")
    ap.add_argument("--vulkan-arg", action="append", default=[], metavar="ARG", help="played and path: one more argument of the runs on "
                    "the Vulkan renderer (plain, measure, on), e.g. --vulkan-arg=--frame-list --vulkan-arg=check:1")
    ap.add_argument("--expect-line", action="append", default=[], metavar="REGEX", help="played and path: a line of plain's, measure's "
                    "and on's output must fit it, or the part fails (the proof that a --game-arg / --vulkan-arg did its work)")
    ap.add_argument("--scout", action="store_true", help="the played part: only the run of the original renderer, its state lines "
                    "summed up per situation, nothing judged")
    ap.add_argument("--timeout", type=float, default=7200.0, help="wall-clock seconds per run")
    ap.add_argument("--pictures", metavar="DIR", help="the shown part's sheets (outside the checkout; game output)")
    a = ap.parse_args(argv)
    import frame_card
    import game_run
    import redux_frame as rf
    import scale_play as sp
    parts = a.part or ["path", "twins"]
    a.cue = a.cue or game_run.DEFAULT_CUE
    program = ROOT / a.program
    if not program.is_file():
        print(f"steady-check: error: {a.program} not found: run `make pc-vk-game`", file=sys.stderr)
        return 2
    if a.turn < 40 or a.random_passes < 100 or not 2 <= a.frames <= a.turn // 2:
        print("steady-check: error: --turn takes 40 or more, --random-passes 100 or more, --frames 2 to half the turn", file=sys.stderr)
        return 2
    if a.first is not None and not 1 <= a.first <= a.turn - a.frames + 1:
        print("steady-check: error: --first and the --frames after it lie within the turn (1 to --turn)", file=sys.stderr)
        return 2
    try:
        if a.base_program and not (ROOT / a.base_program).is_file():
            raise rf.SetupError(f"--base-program {a.base_program} not found")
        if a.base_program and base_is_tip(program, ROOT / a.base_program):
            raise rf.SetupError(base_is_tip(program, ROOT / a.base_program))
        listed = rf.load_moments(ROOT / a.moments)
        moments = rf.select_moments(listed, a.only or [m["name"] for m in listed])
        try:
            a.flat_boxes = flat_boxes(a.flat)
        except Problem as e:
            raise rf.SetupError(str(e)) from None
        unknown = sorted(set(a.flat_boxes) - {m["name"] for m in moments})
        if unknown or ("flat" in parts) != bool(a.flat_boxes):
            raise rf.SetupError(f"--flat names no moment of this run: {', '.join(unknown)}" if unknown else
                                "the flat part and --flat go together: without a named moment the part judges nothing")
        a.situations = load_situations(ROOT / a.moments, moments) if "played" in parts else {}
        if (a.scout or a.scheme) and parts != ["played"]:
            raise rf.SetupError("--scout and --scheme go with --part played alone")
        cards = rf.load_cards(ROOT / a.moments, listed)
        presses = sp.power_on_presses(ROOT / a.moments, a.press_file)
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        if a.pictures:
            dest = Path(a.pictures).expanduser().resolve()
            if dest == ROOT or ROOT in dest.parents:
                raise rf.SetupError(f"--pictures {dest} is inside the checkout: game output never goes there")
        plan = []
        for card, ms in rf.card_groups(moments):
            if card is None:
                plan.append(("power-on", ms, presses, game_run.card_args([], "pc_steady")))
                continue
            path, sha, made = frame_card.ensure(card, cards[card], program, a.cue)
            print(f"card    {card}: {'made' if made else 'cached'} {sha[:16]}")
            plan.append((card, ms, cards[card]["press"], ["--card1", str(path), "--card1-scratch"]))
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError) as e:
        print(f"steady-check: error: {e}", file=sys.stderr)
        return 2
    except frame_card.CardError as e:
        print(f"steady-check: FAIL ({e})")
        return 1
    if "shown" in parts or "flat" in parts:    # the window on no display: SDL's offscreen video driver, no sound device
        os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
        for name in ("DISPLAY", "WAYLAND_DISPLAY"):
            os.environ.pop(name, None)
    problems = []
    for part in parts:
        for label, ms, pr, card_opts in plan:
            rng = random.Random(f"steady-{part}-{label}")
            try:
                got, report = {"path": part_path, "twins": part_twins, "shown": part_shown, "flat": part_flat, "played": part_played}[part](a, sp, program, out / part, label, ms, pr, card_opts, rng)
            except (Problem, sp.Problem) as e:
                got, report = [f"{label}: {e}"], []
            print("\n".join(report), flush=True)
            problems += got
    for p in problems:
        print(f"FAIL    {p}")
    summary = f"parts {' '.join(parts)}, {len(plan)} scenes ({', '.join(m['name'] for m in moments)}), scale {a.scale}, a turn of {a.turn} passes"
    if problems:
        print(f"steady-check: FAIL {summary}: {len(problems)} problems")
        return 1
    print(f"steady-check: PASS {summary}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
