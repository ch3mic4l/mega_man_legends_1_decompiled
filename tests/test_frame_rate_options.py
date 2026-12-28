"""tools/pc/frame_rate_options.py on made runs: equal ones are accepted, and each fault it exists for is named. The tool on the game is an MJS
job (docs/commands/pc.md)."""
from pathlib import Path
import random
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/pc")]
import configure_pc  # noqa: E402
import frame_rate_options as fro  # noqa: E402
import frame_rate_play as frp  # noqa: E402
from test_frame_rate_play import clock, window  # noqa: E402


def run(passes=300, sixty=True, corners=40):
    lines, v = [], 1
    for n in range(1, passes):
        first = clock(v, "blend", n - 1, n, 1, 2, 1000 + n) if sixty else clock(v, "display", n - 1, n - 1, 0, 1, n - 1, on=0)
        lines += [first, clock(v + 1, "full", n, n, 2, 2, n) if sixty else clock(v + 1, "display", n - 1, n - 1, 0, 1, n - 1, on=0)]
        v += 2
    return frp.read("\n".join([*lines, "end"]))[0], [(20, 5, 100), (280, 5 + 260 * sixty, 100 + 260 * corners * sixty)]


def judged(still, changed, since=20, sixty=True):
    return " | ".join(fro.judge("x", still, changed, since, sixty)[0])


def test_equal_runs_are_accepted_whatever_came_before():
    a, b = run(), run()
    for r in b[0][:30]:
        r.window = window(9)
    assert judged(a, b) == "" and "equal" in fro.judge("x", a, b, 20, True)[1]
    assert judged(run(sixty=False), run(sixty=False), sixty=False) == ""


def test_each_fault_is_named():
    still = lambda: run()      # noqa: E731
    wrong = run()
    wrong[0][200].window = window(9)
    assert "1 of " in judged(still(), wrong) and "the first at vblank 201: blend 100..101" in judged(still(), wrong)
    # what the corner lookup's loss looked like: the pictures in between are there, and no corner moves
    assert "260 pictures in between with 0 moved corners, with this choice from the start 260 with 10400" in judged(still(), run(corners=0))
    assert "moved corners at 60" in judged(run(corners=0), run(corners=0))
    assert "pictures differ" in judged(still(), run(sixty=False)) and "only 0 pictures in between" in judged(still(), run(sixty=False))
    assert "pictures in between at 30" in judged(still(), run(), sixty=False)
    assert "other vblanks" in judged(still(), run(passes=299))
    assert "1 reports of the counts" in judged(still(), (run()[0], run()[1][:1]))
    assert "no picture after pass 900" in judged(still(), run(), since=900)


def test_the_plans():
    for seed in range(60):
        rng = random.Random(seed)
        start, changes = fro.at_random(rng, 12)
        words, since = fro.plan(rng, changes)
        got = words.split()
        passes = list(map(int, got[::2]))
        assert passes == sorted(passes) and fro.FIRST <= passes[0] and since == passes[-1] + fro.SETTLE < fro.END - fro.LEAST and len(passes) in (12, 13)
        now = {**fro.START, **start}
        for word in got[1::2]:
            key, value = word.removeprefix("late:").removeprefix("graphics.").split("=")
            now[key] = value
        assert now == fro.ends_with(start, changes)
    assert fro.ends_with(*fro.CASES["rate-with-fsr1"])["frame_rate"] == "60" and fro.ends_with(*fro.CASES["fsr1-off-at-60"])["upscaler"] == "off"
    with pytest.raises(ValueError):
        fro.ends_with({}, ["frame_rate=61"])
    table = (ROOT / "src/pc/features/options/option_table.c").read_text()
    for key, values in fro.ROWS.items():
        assert f'"graphics.{key}"' in table and all(f'.name = "{v}"' in table for v in values), key


def test_the_counts_are_read_after_each_report():
    total = "between: completed={} moved-corners={}"
    text = "\n".join([total.format(1, 2), "option: pass=20 report", total.format(5, 100), "option: pass=280 report", "x", total.format(9, 200), total.format(10, 201)])
    assert fro.marks(text) == [(20, 5, 100), (280, 9, 200)]
    with pytest.raises(ValueError, match="after the report of pass 30"):
        fro.marks(text + "\noption: pass=30 report")


def test_the_program_part_compiles_from_another_folder(tmp_path):
    (tmp_path / "probe.c").write_text((ROOT / "tests/pc_option_changes.c").read_text())
    p = subprocess.run(["gcc", *configure_pc.PC_FLAGS, *configure_pc.OWN_WARN, *configure_pc.PC_SRC_INCLUDES, "-Isrc/pc/game", "-fsyntax-only",
                        str(tmp_path / "probe.c")], cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert p.returncode == 0, p.stderr
