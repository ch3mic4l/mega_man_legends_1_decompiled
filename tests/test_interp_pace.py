"""N5. The oracle schedules deadlines on an absolute timeline."""
from collections import Counter
from fractions import Fraction
from itertools import product
from pathlib import Path
import random
import subprocess

import pytest

SRC = Path("src/pc/features/interp")
REASONS = ("ok first skip-scene skip-otag skip-env bank menu movie no-clear no-camera "
           "stage area interval reset eye yaw pitch new-object reused-slot teleport").split()
TABLE = [
    "N NN NNN NNNN NNNNN",
    "1 1N 1NN 1NNN 1NNNN",
    "1 12 12N 12NN 12NNN",
    "1 12 123 123N 123NN",
    "1 12 123 1234 1234N",
]


def build(tmp, source):
    path = tmp / "pace.c"
    path.write_text(source)
    exe = tmp / "driver"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(SRC),
                    "tests/interp_pace.c", str(path), str(SRC / "eligible.c"), "-o", str(exe)],
                   check=True, timeout=30)
    return exe


@pytest.fixture(scope="module")
def driver(tmp_path_factory):
    return build(tmp_path_factory.mktemp("pace"), (SRC / "pace.c").read_text())


def model(events):
    clock = 0
    last = -1
    start = None
    buffers = [-1, -1]
    draw = 0
    waiting = False
    screen = None
    why = 1
    for event in events:
        if event in ("R", "L"):
            start = None
            why = 1
            if event == "L":
                screen = None
            yield "reset"
        elif event == "V":
            clock += 1
            if why == 0:
                step = length - max(0, deadline - clock)
                screen = last - 1 + Fraction(step, length)
                picture = (2 if clock >= deadline else 1, step, length)
            elif screen is not None and start is None:
                picture = (3, 0, 1)
            else:
                screen = buffers[1 - draw]
                picture = (0, 0, 1)
            yield clock, max(last, 0), *picture, why, buffers[1 - draw], screen
            if waiting:
                # Displaying the buffer during loss creates no target to hold.
                screen = None
        else:
            number, span, reason, flipped = event
            if number <= last:
                yield "2"
            elif start is not None and number != last + 1:
                yield "7"
            elif not span:
                yield "3"
            elif start is not None and start + span != clock:
                yield "4"
            elif reason not in range(20):
                yield "5"
            elif flipped and start is None and reason == 0:
                yield "1"
            else:
                # Gaps after reset represent unreported flips (as in the probe).
                for missed in range(max(last + 1, number - 2), number):
                    draw = missed % 2
                    buffers[draw] = missed
                last = number
                waiting = not flipped
                if flipped:
                    draw = number % 2
                    start, deadline, length, why = clock, clock + span, span, reason
                else:
                    start = screen = None
                    why = 1
                buffers[draw] = number
                yield "0"


def ordered(previous, pos, label, i):
    # A renderer switch or a pass without a flip starts the order again.
    assert previous is None or pos >= previous, (label, i, "step back", previous, pos)


def compare(exe, events, label="", *, actual=None):
    # The timing tables exercise flipped walks unless explicitly marked.
    events = [(*e, True) if isinstance(e, tuple) and len(e) == 3 else e for e in events]
    commands = [e if isinstance(e, str) else "W %d %d %d %d" % e
                for e in (events if actual is None else actual)]
    rows = subprocess.run([exe], input="\n".join(commands) + "\n", text=True,
                          capture_output=True, timeout=30, check=True).stdout.splitlines()
    assert len(rows) == len(events), (label, len(rows), len(events))
    previous = None
    for i, (row, expected) in enumerate(zip(rows, model(events), strict=True)):
        if isinstance(expected, str):
            want = expected
            if events[i] == "L" or (row == "0" and not events[i][3]):
                previous = None
        else:
            v, n, kind, step, count, why, area, screen = expected
            shown = ("display", "blend", "full", "hold")[kind]
            want = (f"{v} {n} {kind} {step} {count} {why} vblank={v} pass={n} "
                    f"shown={shown} t={step}/{count} reason={REASONS[why]}")
        if row != want:
            raise AssertionError(f"{label} event {i} {events[i]} expected {want} got {row}")
        if isinstance(expected, tuple):
            fields = list(map(int, row.split()[:6]))
            _, walk, decision, num, den, _ = fields
            if decision == 3:
                assert previous is not None
                pos = previous
            elif decision == 0:
                pos = area
            else:
                pos = walk - 1 + Fraction(num, den)
            ordered(previous, pos, label, i)
            assert pos == screen
            previous = pos
    return rows


def test_table(driver):
    for p, q, why in product(range(1, 6), range(1, 6), range(20)):
        events = [(7, 99, 1)] + ["V"] * p + [(8, p, why)] + ["V"] * q + [(9, q, 0), "V"]
        rows = compare(driver, events, (p, q, why))[p+1:]
        got = "".join(("D", r.split()[3], "N", "H")[int(r.split()[2])] for r in rows[1:q+1])
        assert got == ("D" * q if why else TABLE[p-1].split()[q-1])
        assert rows[q].split()[1] == "8" and rows[-1].split()[1] == "9"


def test_steady(driver):
    for p in (2, 3, 4):
        events = [(0, 1, 1)] + ["V"] * p + [e for n in range(1, 101) for e in [(n, p, 0)] + ["V"] * p]
        rows = compare(driver, events)[p+1:]
        positions = [(int(n)-1)*p + int(step) for r in rows if r != "0"
                     for _, n, _, step, *_ in [r.split()]]
        assert positions == list(range(1, 100*p + 1))


def test_refusals(driver):
    events = ["V", (0, 2, 0), (0, 0, 1), (0, 2, 1), (1, 1, 0), "V", (1, 2, 0), (1, 0, 0),
              (1, 1, -1), (1, 1, 20), "V", (1, 1, 0), (1, 2, 0), "V",
              (3, 1, 7), "R", "R", "V", (1, 2, 0), (0, 2, 0), (1000, 2**32-1, 0), "V"]
    got = compare(driver, events)
    assert [s for s in got if " " not in s] == [
        "1", "3", "0", "4", "4", "3", "5", "5", "4", "0", "7", "reset", "reset", "2", "2", "1"]


@pytest.mark.parametrize("seed", [427, 61223])
def test_random(driver, seed):
    rng = random.Random(seed)
    events = []
    for n in range(16000):
        if rng.random() < .2:
            events.append(rng.choice("RL"))
        if rng.random() < .3:
            events.append((n + 2, 1, rng.choice([0, 7])))
        events.append((n, rng.randint(1, 6), rng.choice([0, 0, 4, 1, rng.randrange(20)]), rng.random() > .2))
        for _ in range(rng.randrange(8)):
            if rng.random() < .15:
                events.append(rng.choice("RL"))
            events.append("V")
        # Exercise valid chains too, including OK immediately followed by skip-env.
        if n % 16 == 0:
            events.extend(["R", (n+3, 1, 1), "V", "V", (n+4, 2, 0),
                           "V", (n+5, 1, 4, False), "V"])
    assert len(events) > 50000
    compare(driver, events, seed)
    print(seed, len(events))


def test_switches(driver):
    for p, q, a, b in product(range(1, 6), range(1, 6), [0, 7], [0, 6]):
        compare(driver, [(2, 1, 1)] + ["V"] * p + [(3, p, a)] + ["V"] * q + [(4, q, b)] + ["V"] * 6, (p, q, a, b))


def test_review_words(driver):
    rows = subprocess.run([driver], input="X\n", text=True, capture_output=True,
                          check=True, timeout=30).stdout
    assert rows == "896796\n"


def test_order_between_losses(driver):
    compare(driver, [(0, 1, 4, False), "V", (1, 1, 1), "R", "V"])
    for prefix in ([], ["V"], ["R"], ["V", "L", "R"]):
        compare(driver, prefix + [(0, 1, 4, False), "V", "V"])
    for wait in range(5):
        for reset in ("L", "R", "LR", "RL", "LL"):
            compare(driver, [(8, 99, 1), "V", "V", (9, 2, 0)] + ["V"] * wait +
                    list(reset) + ["V", "V", (10, 1, 0), (10, 1, 4), "V", "R", "V"])
    for reason in range(20):
        compare(driver, [(0, 1, 1), "V", (1, 1, 0), "V", (2, 1, reason, False),
                         "V", "V", (3, 2, 0), "V", (3, 1, 4), "V", (4, 1, 0), "V"])
    with pytest.raises(AssertionError, match="step back") as bad:
        ordered(9, 8, "between losses", 2)
    print(bad.value)


def test_planted(tmp_path, driver):
    events = [(9, 1, 1), "V", "V", "V", (10, 3, 0), "V", "V", (11, 2, 7), "V", "V", (12, 2, 0), "V", "V",
              (14, 2, 7), (13, 2, 2, False), "V", "V", (14, 2, 0), (14, 2, 4), "V", "R", "V",
              (15, 1, 0), "L", "V", "V"]
    events = [(*e, True) if isinstance(e, tuple) and len(e) == 3 else e for e in events]
    source = (SRC / "pace.c").read_text()
    for label, old, new in [
        ("next interval", "pace->interval = pace->anchored ? interval : 0;", "pace->interval = 2;"),
        ("movie blended", "if (reason == PC_INTERP_OK)", "if (reason == PC_INTERP_OK || reason == PC_INTERP_MOVIE)"),
        ("no pair", "return PC_PACE_NO_PAIR;", "return PC_PACE_OK;"),
        ("jump", "return PC_PACE_PASS_GAP;", "return PC_PACE_OK;"),
        ("reset display", "frame->picture = PC_PACE_HOLD;",
         "frame->picture = pace->anchored ? PC_PACE_HOLD : PC_PACE_DISPLAY;"),
        ("OK after no flip", "!pace->anchored && reason", "!pace->anchored && !pace->unflipped && reason"),
        ("flipped ignored", "pace->unflipped = !flipped;", "flipped = true; pace->unflipped = false;"),
        ("second step back", "frame->picture = PC_PACE_HOLD;",
         "frame->picture = PC_PACE_FULL; frame->pass = 1; frame->step = 1;"),
        ("older after switch", "pace->pass, 0, 1", "pace->pass - (pace->reason != 0), 0, 1"),
    ]:
        assert source.count(old) == 1
        mutant = build(tmp_path, source.replace(old, new))
        with pytest.raises(AssertionError, match="expected") as bad:
            compare(mutant, events, label)
        print(bad.value.args[0])
    stale = build(tmp_path, source.replace("pace->available = !pace->unflipped;", "pace->available = true;"))
    with pytest.raises(AssertionError, match="expected") as bad:
        compare(stale, [(0, 1, 4, False), "V", (1, 1, 1), "R", "V"], "stale target")
    print(bad.value.args[0])
    backward = build(tmp_path, source.replace("frame->step = frame->count;",
                                              "frame->step = frame->count; frame->pass = 0;"))
    with pytest.raises(subprocess.CalledProcessError) as bad_probe:
        test_review_words(backward)
    assert "pos >= s.position" in bad_probe.value.stderr
    print(bad_probe.value.stderr)
    swapped = events.copy()
    swapped[6:8] = reversed(swapped[6:8])
    with pytest.raises(AssertionError, match="expected") as bad:
        compare(driver, events, "walk first", actual=swapped)
    print(bad.value.args[0])


def totals(driver, ticks, enabled):
    """Complete intervals only. Each missed scheduled sample counts once."""
    spans = [b-a for a, b in zip(ticks, ticks[1:])]
    events = [(0, 1, 1)] + ["V"] * spans[0]
    drops = 0
    for n, (p, q) in enumerate(zip(spans, spans[1:]), 1):
        ok = enabled and 2 <= p <= 4
        events.append((n, p, 0 if ok else 12))
        events.extend(["V"] * q)
        if ok:
            drops += max(0, p-q)
    positions = []
    for answer in compare(driver, events)[1+spans[0]:]:
        if answer != "0":
            _, n, _, step, count, *_ = map(int, answer.split()[:6])
            positions.append(n - 1 + Fraction(step, count))
    assert len(positions) == ticks[-1] - ticks[1]
    return len(positions), sum(a == b for a, b in zip(positions, positions[1:])), drops


def play(driver, rows, first, last):
    if last - first < 2 or [r["pass"] for r in rows] != list(range(first, last+1)):
        raise ValueError("missing, extra or unordered pass")
    ticks = []
    for r in rows:
        if (r["built"] != r["pass"]-1 or r["timing"] != "-" or r["disp_sets"] != 1
                or r["packets"] <= 0 or r["prims"] <= 0 or not int(r["table"], 16)
                or r["disp_vblank"] <= (ticks[-1] if ticks else 0)):
            raise ValueError(f"unconfirmed walk at {r['pass']}")
        ticks.append(r["disp_vblank"])
    print("walks", len(rows), "vblank endpoints", ticks[0], ticks[-1],
          "intervals", Counter(b-a for a, b in zip(ticks, ticks[1:])))
    return totals(driver, ticks, True), totals(driver, ticks, False)


def test_child_errors(driver, tmp_path):
    with pytest.raises(subprocess.CalledProcessError):
        build(tmp_path, "#error forced compiler failure")
    with pytest.raises(subprocess.CalledProcessError):
        compare(driver, ["?"])
    for invalid in ("W 0 1 1", "W 0 1 1 2", "W 0 1 1 -1"):
        with pytest.raises(subprocess.CalledProcessError):
            compare(driver, [invalid])
    with pytest.raises(AssertionError):
        compare(driver, ["V"], actual=[])


def test_play(driver):
    rows = [dict(pass_id=i, built=i-1, timing="-", disp_sets=1, packets=3,
                 prims=2, table="af", disp_vblank=t) for i, t in enumerate([1, 4, 6, 9], 1)]
    for row in rows:
        row["pass"] = row.pop("pass_id")
    assert play(driver, rows, 1, 4) == ((5, 1, 1), (5, 3, 0))
    with pytest.raises(ValueError):
        play(driver, rows[:2], 1, 2)
    for bad in ([], rows[:-1], rows[::-1], rows + rows):
        with pytest.raises(ValueError):
            play(driver, bad, 1, 4)
    for key, value in {"built": 9, "timing": "T", "disp_sets": 0, "packets": 0,
                       "prims": 0, "table": "0", "disp_vblank": 1}.items():
        with pytest.raises(ValueError, match="unconfirmed"):
            play(driver, [rows[0], {**rows[1], key: value}, *rows[2:]], 1, 4)


if __name__ == "__main__":
    import sys
    sys.path.insert(0, "tools/pc")
    from flicker_report import read_log

    from tempfile import TemporaryDirectory
    with TemporaryDirectory() as tmp:
        driver = build(Path(tmp), (SRC / "pace.c").read_text())
        print("on/off (vblanks, repeats, missed samples)",
              play(driver, read_log(sys.argv[1]).passes, int(sys.argv[2]), int(sys.argv[3])))
