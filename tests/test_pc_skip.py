"""Skip cutscene (src/pc/features/skip/; docs/pc-port.md, "Skip cutscene").

The first test drives the state machine on a made-up game (tests/pc_skip.c) and needs only gcc. The second skips the opening scene of the real
game, headless and in a dummy window, and compares each with watching it (tools/pc/skip_compare.py); it needs `make pc` and the disc.
"""
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from pc import skip_compare  # noqa: E402

DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
EXPECTED = """\
prompt: shown 0.00 start=0 up=1 earlier=4
half: shown 0.50 cross=0
released: shown 0.00
idle: hidden 0.00 up=0
tapping: hidden 0.00
held before: shown 0.00
held again: skipping 1.00
short start: shown 0.00 start=0
no scene: hidden 0.00 start=1
title: hidden 0.00 start=1
demo: hidden 0.00 start=1
question: hidden 0.00
fast: skipping 1.00 unseen=1 buttons=5000
asked: hidden 0.00 unseen=0 buttons=0000 pressed=0000
answer: pressed=4000
resumed: skipping 1.00 unseen=1
last text: skipping 1.00
ended: hidden 0.00 unseen=0 buttons=0000 calls=4
stalling: skipping 1.00
stalled: hidden 0.00 unseen=0 buttons=0000
own: skipping 1.00 unseen=0 answers=3
taken: skipping 1.00 answers=0 allowed=0
own ended: hidden 0.00 unseen=0
own refused: skipping 1.00 unseen=1 allowed=0
seen: unseen=0 allowed=0
first viewing: unseen=1 allowed=1
own, byte set: unseen=0 allowed=1
never own: unseen=1
"""


def test_the_states(tmp_path):
    out = tmp_path / "skip"
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing", "-no-pie",
                        "-Iinclude", "-Isrc/pc/runtime", "tests/pc_skip.c", "src/pc/features/skip/skip.c", "-o", str(out)],
                       cwd=ROOT, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, p.stdout + p.stderr
    p = subprocess.run([str(out)], capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stderr
    assert p.stdout == EXPECTED
    assert "stage 01 scene 05 GAVE UP" in p.stderr and "stage 10 scene 22 skipped by its own skip" in p.stderr


def end(**changes):
    fields = dict({k: "1" for k in skip_compare.EQUAL}, flagbits="00" * 256, rand_calls="1")
    return {"END": {**fields, **changes}, "INFO": {"skipped": "9"}, "log": ["stage 00 scene 01 run fast"]}


def test_a_difference_is_a_finding():
    judge = skip_compare.judge
    assert judge(end(), end(rand_calls="2")) == ("PASS", "equal")
    assert judge(end(), end(zenny="2"))[0] == "FINDING"
    assert judge(end(), end(flagbits="00" * 2 + "40" + "00" * 253)) == ("FINDING", "flags 011")
    assert judge(end(), {**end(), "log": []})[0] == "UNKNOWN"
    assert judge(end(), "exit 5: ")[0] == "UNKNOWN"


def test_a_whole_route_may_differ_from_its_own_prompt_on():
    route = skip_compare.route_verdict
    assert route([b"a", b"b"], [b"a", b"b"], "prompts=0 first=0 states=3,")[0] == "PASS"
    assert route([b"a", b"b", b"c"], [b"a", b"b", b"x"], "prompts=1 first=3 states=3,")[0] == "PROMPT"
    assert route([b"a", b"b", b"c"], [b"a", b"x", b"x"], "prompts=1 first=3 states=3,")[0] == "FINDING"
    assert route([b"a", b"b"], [b"a", b"x"], "prompts=0 first=0 states=3,")[0] == "FINDING"


def test_the_opening_scene(capfd):
    if not (ROOT / "build/pc/pc_game").is_file() or not DISC.is_file():
        pytest.skip("make pc and the disc first")
    code = skip_compare.main(["--scene", "first-fights:00/01", "--windowed"])
    out = capfd.readouterr().out
    assert code == 0, out[-3000:]
    assert out.count("skip_compare: PASS 00/01") == 2
    windowed = out[out.index("windowed)"):]
    info = [dict(re.findall(r'"(\w+)": "([^"]*)"', line)) for line in windowed.splitlines() if "INFO" in line or '"began"' in line]
    watched, skipped = info[-2:]
    assert watched["picture"] == skipped["picture"]         # what was not drawn meanwhile does not show afterwards
    assert skipped["pictures"] == "0"                       # nothing of the game was shown meanwhile
    # afterwards the window paces the game again: 60 vertical blanks a second
    assert float(skipped["settle"]) > 0.9 * int(skipped["settlevblanks"]) / 60
