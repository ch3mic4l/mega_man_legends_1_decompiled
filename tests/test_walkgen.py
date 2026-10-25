"""The seeded random walk of tools/pc/walkgen.py (the press-script generator under tools/pc/swalk.sh): the same seed gives the same script, other seeds
other scripts, the script parses with the press-script parser, every press is a known chord inside the pass window, and the proportions are the
documented ones within sampling error."""
import collections
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import pressscript as ps  # noqa: E402
import walkgen  # noqa: E402


def test_same_seed_same_script():
    assert walkgen.script(7) == walkgen.script(7)


def test_other_seeds_other_scripts():
    assert len({walkgen.script(s) for s in range(1, 9)}) == 8


def test_script_parses_and_stays_in_window():
    presses = ps.parse_script(walkgen.script(3, 5600, 30000))
    assert len(presses) > 100
    passes = [int(p["spec"].split(":")[1]) for p in presses]
    assert passes == sorted(passes)
    assert 5600 <= passes[0] and passes[-1] < 30000
    for p in presses:
        assert p["spec"].startswith("pass:")
        assert ps.norm_buttons(p["button"].split("+")) == p["button"]


def test_every_button_class_is_pressed():
    seen = collections.Counter()
    for seed in range(1, 21):
        for _, chord, _ in walkgen.walk(seed):
            seen.update(chord.split("+"))
    for b in ("UP", "DOWN", "LEFT", "RIGHT", "CROSS", "SQUARE", "CIRCLE", "TRIANGLE", "R1", "L1", "R2", "L2", "START", "SELECT"):
        assert seen[b] > 0, b


def test_proportions():
    seen = collections.Counter()
    for seed in range(1, 101):
        seen.update(c for _, c, _ in walkgen.walk(seed) if c in walkgen.TAPS)
    total = sum(seen[b] for b in set(walkgen.TAPS))
    # SQUARE and CROSS are the most pressed (25 % of the taps each; the burst's CROSS adds a little), R2 and L2 the least among the combat taps
    assert 0.18 < seen["SQUARE"] / total < 0.30
    assert 0.18 < seen["CROSS"] / total < 0.34
    assert seen["R2"] < seen["R1"]


def test_cli_rejects_an_empty_window(capsys):
    assert walkgen.main(["1", "--start", "100", "--end", "100"]) == 2
