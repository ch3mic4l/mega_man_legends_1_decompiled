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
    for event in events:
        if event == "R":
            start = None
            yield "reset"
        elif event == "V":
            if start is None:
                yield "1"
                continue
            clock += 1
            if why:
                yield clock, last, 0, 0, 1, why
            elif clock >= deadline:
                yield clock, last, 2, length, length, why
            else:
                yield clock, last, 1, length - (deadline - clock), length, why
        else:
            number, span, reason = event
            if number <= last:
                yield "2"
            elif not span:
                yield "3"
            elif start is not None and start + span != clock:
                yield "4"
            elif reason not in range(20):
                yield "5"
            else:
                last, start, deadline, length, why = number, clock, clock + span, span, reason
                yield "0"


def compare(exe, events, label="", *, actual=None):
    commands = [e if isinstance(e, str) else "W %d %d %d" % e
                for e in (events if actual is None else actual)]
    rows = subprocess.run([exe], input="\n".join(commands) + "\n", text=True,
                          capture_output=True, timeout=30, check=True).stdout.splitlines()
    assert len(rows) == len(events), (label, len(rows), len(events))
    previous = None
    for i, (row, expected) in enumerate(zip(rows, model(events), strict=True)):
        if isinstance(expected, str):
            want = expected
        else:
            v, n, kind, step, count, why = expected
            shown = ("display", "blend", "full")[kind]
            want = (f"{v} {n} {kind} {step} {count} {why} vblank={v} pass={n} "
                    f"shown={shown} t={step}/{count} reason={REASONS[why]}")
        if row != want:
            raise AssertionError(f"{label} event {i} {events[i]} expected {want} got {row}")
        if isinstance(expected, tuple):
            pos = n - 1 + Fraction(step, count)
            assert previous is None or pos >= previous, (label, i, previous, pos)
            previous = pos
    return rows


def test_table(driver):
    for p, q, why in product(range(1, 6), range(1, 6), range(20)):
        events = [(8, p, why)] + ["V"] * q + [(9, q, 0), "V"]
        rows = compare(driver, events, (p, q, why))
        got = "".join(("D", r.split()[3], "N")[int(r.split()[2])] for r in rows[1:q+1])
        assert got == ("D" * q if why else TABLE[p-1].split()[q-1])
        assert rows[q].split()[1] == "8" and rows[-1].split()[1] == "9"


def test_steady(driver):
    for p in (2, 3, 4):
        events = [e for n in range(100) for e in [(n, p, 0)] + ["V"] * p]
        rows = compare(driver, events)
        positions = [int(n)*p + int(step) for r in rows if r != "0"
                     for _, n, _, step, *_ in [r.split()]]
        assert positions == list(range(1, 100*p + 1))


def test_refusals(driver):
    events = ["V", (0, 0, 1), (0, 2, 1), (1, 1, 0), "V", (1, 2, 0), (1, 0, 0),
              (1, 1, -1), (1, 1, 20), "V", (1, 1, 0), (1, 2, 0), "V",
              "R", "R", "V", (1, 2, 0), (0, 2, 0), (1000, 2**32-1, 0), "V"]
    got = compare(driver, events)
    assert [s for s in got if " " not in s] == [
        "1", "3", "0", "4", "4", "3", "5", "5", "4", "0", "reset", "reset", "1", "2", "2", "0"]


@pytest.mark.parametrize("seed", [427, 61223])
def test_random(driver, seed):
    rng = random.Random(seed)
    events = []
    for n in range(16000):
        p = rng.randint(1, 7)
        if rng.random() < .08:
            events.extend(["R", "V"])
        if rng.random() < .2:
            events.append((n, 0, 0))
        events.append((n, p, rng.choice([0, 0, rng.randrange(1, 20)])))
        if rng.random() < .25:
            events.append((n, p, 0))
        events.extend(["V"] * rng.randint(1, 7))
    assert len(events) > 50000
    compare(driver, events, seed)
    print(seed, len(events))


def test_switches(driver):
    for p, q, a, b in product(range(1, 6), range(1, 6), [0, 7], [0, 6]):
        compare(driver, [(3, p, a)] + ["V"] * q + [(4, q, b)] + ["V"] * 6, (p, q, a, b))


def test_planted(tmp_path, driver):
    events = [(10, 3, 0), "V", "V", (11, 2, 7), "V", "V", (12, 2, 0), "V"]
    source = (SRC / "pace.c").read_text()
    for label, old, new in [
        ("next interval", "pace->interval = interval;", "pace->interval = 2;"),
        ("movie blended", "pace->reason == PC_INTERP_OK", "true"),
        ("older after switch", "pace->pass, 0, 1", "pace->pass - (pace->reason != 0), 0, 1"),
    ]:
        assert source.count(old) == 1
        mutant = build(tmp_path, source.replace(old, new))
        with pytest.raises(AssertionError, match="expected") as bad:
            compare(mutant, events, label)
        print(bad.value.args[0])
    swapped = events.copy()
    swapped[2:4] = reversed(swapped[2:4])
    with pytest.raises(AssertionError, match="expected") as bad:
        compare(driver, events, "walk first", actual=swapped)
    print(bad.value.args[0])


def totals(ticks, enabled):
    """Complete intervals only. Each missed scheduled sample counts once."""
    spans = [b-a for a, b in zip(ticks, ticks[1:])]
    events = []
    drops = 0
    for n, (p, q) in enumerate(zip(spans, spans[1:]), 1):
        ok = enabled and 2 <= p <= 4
        events.append((n, p, 0 if ok else 12))
        events.extend(["V"] * q)
        if ok:
            drops += max(0, p-q)
    positions = []
    for answer in model(events):
        if answer != "0":
            _, n, _, step, count, _ = answer
            positions.append(n - 1 + Fraction(step, count))
    assert len(positions) == ticks[-1] - ticks[1]
    return len(positions), sum(a == b for a, b in zip(positions, positions[1:])), drops


def play(rows, first, last):
    if [r["pass"] for r in rows] != list(range(first, last+1)):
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
    return totals(ticks, True), totals(ticks, False)


def test_play():
    rows = [dict(pass_id=i, built=i-1, timing="-", disp_sets=1, packets=3,
                 prims=2, table="af", disp_vblank=t) for i, t in enumerate([1, 4, 6, 9], 1)]
    for row in rows:
        row["pass"] = row.pop("pass_id")
    assert play(rows, 1, 4) == ((5, 1, 1), (5, 3, 0))
    for bad in ([], rows[:-1], rows[::-1], rows + rows):
        with pytest.raises(ValueError):
            play(bad, 1, 4)
    for key, value in {"built": 9, "timing": "T", "disp_sets": 0, "packets": 0,
                       "prims": 0, "table": "0", "disp_vblank": 1}.items():
        with pytest.raises(ValueError, match="unconfirmed"):
            play([rows[0], {**rows[1], key: value}, *rows[2:]], 1, 4)


if __name__ == "__main__":
    import sys
    sys.path.insert(0, "tools/pc")
    from flicker_report import read_log

    print("on/off (vblanks, repeats, missed samples)",
          play(read_log(sys.argv[1]).passes, 1369, 1569))
