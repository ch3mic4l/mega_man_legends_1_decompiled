"""N10: the game's sky under a turning camera (tests/pc_backdrop.c); every picture in between against the game's own drawing there."""
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

from test_pc_steady import WITH_VULKAN, build

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import backdrop_check  # noqa: E402
import build_libchdr  # noqa: E402
import gpu_run  # noqa: E402

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-steady-test")
GAME = ["build/pc/libgame.a", "build/pc/libpcrt.a", *(f"build/pc/chdr/{a}" for a in build_libchdr.ARCHIVES), "build/pc/syms.ld", "-T", "src/pc/runtime/arena.ld", "-Wl,--gc-sections"]
PASSES = 24
CASES = ["slow-right", "slow-left", "fast-right", "fast-left", "look-up", "look-down", "fast-look", "cut", "hide", "tiles", "still", "slide", "jump"]


def program(folder, sources=()):
    out = Path(folder) / "backdrop"
    p = build(out, [*sources, *GAME], fixture="tests/pc_backdrop.c")
    assert p.returncode == 0, p.stdout + p.stderr
    return out


@pytest.fixture(scope="module")
def sky(tmp_path_factory):
    return program(tmp_path_factory.mktemp("sky"))


def play(exe, case, scale=1, t="0.5", seed=1, *path):
    p = subprocess.run([str(exe), case, str(scale), t, str(seed), *path], capture_output=True, text=True, env=os.environ)
    print(case, scale, t, seed, p.returncode, p.stdout[-600:], p.stderr[-600:])
    device = re.findall(r"^pc_backdrop: device (.+)$", p.stderr, re.M)
    assert len(device) == 1, p.stderr
    gpu_run.check_device(device[0], f"backdrop {case}")
    return p


def compared(p):
    m = re.search(r"^backdrop: PASS \S+ compared=(\d+) moved=(\d+)$", p.stdout, re.M)
    assert p.returncode == 0 and m, p.stdout + p.stderr
    return int(m[1]), int(m[2])


@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("case", CASES)
def test_sky(sky, case, scale):
    count, moved = compared(play(sky, case, scale))
    assert count == PASSES - 1 - (case == "cut")
    if case == "jump":              # the drifting layer is put elsewhere twice, and nothing else moves in those two passes
        assert moved == count - 2
    else:
        assert moved >= count - 1   # the drifting layer moves


@pytest.mark.parametrize("t", ["0", "0.333333", "0.666667", "0.75", "1"])
def test_sky_at_other_times(sky, t):
    for case in ("fast-left", "fast-look", "random"):
        count, moved = compared(play(sky, case, 1, t))
        assert count and (moved == 0 or t not in ("0", "1") or (t == "0" and case == "random"))     # a new layer has no earlier place


@pytest.mark.parametrize("first", range(1, 41, 10))
def test_random_skies(sky, first):
    for seed in range(first, first + 10):
        count, moved = compared(play(sky, "random", 1 if seed % 5 else 2, "0.5", seed))
        assert count >= 14 and moved >= 5


@pytest.mark.parametrize("t", ["0.25", "0.333333", "0.5", "0.666667", "0.75"])
def test_sky_of_the_window_at_60(sky, t):
    """The same comparison for the pictures drawn right behind the walk (60 FPS), each after one at another time of the same pass."""
    for case in CASES:
        count, moved = compared(play(sky, case, 1, t, 1, "ahead"))
        assert count == PASSES - 1 - (case == "cut")
        assert moved == count - 2 if case == "jump" else moved >= count - 1
    for seed in range(50, 56):
        count, moved = compared(play(sky, "random", 1 if seed % 3 else 2, t, seed, "ahead"))
        assert count >= 14 and moved >= 5


@pytest.mark.parametrize("path,old,new", [
    ("src/pc/features/interp/backdrop.c", "    back = 1;\n", ""),
    ("src/pc/features/interp/backdrop.c", "    fraction = t;\n    back = 1;", "    (void)t;\n    back = 1;"),
    ("src/pc/features/interp/between.c", "    pc_backdrop_replay(t);\n", ""),
], ids=["the sky of another pass", "the time of another picture", "the sky left out"])
def test_fault_at_60(tmp_path, path, old, new):
    text = Path(path).read_text()
    assert text.count(old) == 1
    mutant = tmp_path / Path(path).name
    mutant.write_text(text.replace(old, new))
    p = play(program(tmp_path, ["-I" + str(Path(path).parent), mutant]), "slow-right", 1, "0.25", 1, "ahead")
    assert p.returncode != 0 and "differs from the game at that place" in p.stderr


def test_the_log_is_what_the_check_reads(sky):
    """tools/pc/backdrop_check.py reads this log from the game: a layer left at its place, one that moved, tiles added."""
    p = play(sky, "hide")
    told = backdrop_check.judge(p.stdout + p.stderr)
    assert told["placed"] > 60 and told["left"] > 5 and told["added"] > 0


# Each fault: a file, the text once in it, what replaces it, and the case that must then differ from the game's own drawing.
FAULTS = {
    "the wrong way": ("src/pc/features/interp/backdrop.c", "fraction));", "(2 - fraction)));", "slow-right"),
    "half a step twice": ("src/pc/features/interp/backdrop.c", "(double)l->way[i] * fraction)", "(double)l->way[i] * (2 * fraction - 1))", "slow-left"),
    "a bare strip": ("src/pc/features/interp/backdrop.c", "    drawn[n].extra = count;\n", "    count = 0;\n", "fast-left"),
    "a bare strip at one side": ("src/pc/features/interp/backdrop.c", "int left = (int)floor(-(double)first[0] / TILE)", "int left = 0", "fast-left fast-right"),
    "a bare strip at the top": ("src/pc/features/interp/backdrop.c", "top = (int)floor(-(double)first[1] / TILE)", "top = 0", "look-down look-up"),
    "the long way round the wrap": ("src/pc/features/interp/backdrop.c", "if (way * 2 > size[i]) way -= size[i];", "", "slow-left slow-right"),
    "no wrap of the added columns": ("src/pc/features/interp/backdrop.c", "wrap(index[0] + col, l->cols)", "index[0]", "fast-right"),
    "no wrap of the added rows": ("src/pc/features/interp/backdrop.c", "wrap(index[1] + row, l->rows)", "index[1]", "look-up"),
    "up and down by the shorter way": ("src/pc/features/interp/backdrop.c", "moved && i == 1 && old->raw_pass == pass - 1", "0", "fast-look"),
    "a script's slide left out": ("src/pc/features/interp/backdrop.c", "l->way[i] = way + rest;", "l->way[i] = way;", "slide"),
    "a slide taken for a jump": ("src/pc/features/interp/backdrop.c", "#define SLIDE (2 * ONE)", "#define SLIDE ONE", "slide jump"),
    "a jump taken for a slide": ("src/pc/features/interp/backdrop.c", "#define SLIDE (2 * ONE)", "#define SLIDE (3 * ONE)", "jump"),
    "the title's bare strip filled": ("src/pc/features/interp/backdrop.c", "if (r->place[i] < 0 || ", "if (", "slide"),
    "a layer that was not there": ("src/pc/features/interp/backdrop.c", "old->pass != pass - 1 ||", "", "hide"),
    "a layer of the largest size left out": ("src/pc/features/interp/backdrop.c", "count > PC_BACKDROP_TILES", "count > 1024", "slow-right"),
    "other tiles": ("src/pc/features/interp/backdrop.c", "old->tiles != l->tiles ||", "", "tiles"),
    "added tiles counted as the list's": ("src/pc/gpu/vk/gpu_vk.c", "between.active && !between.extra", "between.active", "fast-left"),
}


@pytest.mark.parametrize("name", FAULTS)
def test_fault(tmp_path, name):
    path, old, new, cases = FAULTS[name]
    text = Path(path).read_text()
    assert text.count(old) == 1
    mutant = tmp_path / Path(path).name
    mutant.write_text(text.replace(old, new))
    exe = program(tmp_path, ["-I" + str(Path(path).parent), mutant])
    runs = [play(exe, case) for case in cases.split()]
    said = "(mid[i] == NULL) == pose[i].cut" if "counted" in name else "differs from the game at that place"
    assert any(p.returncode != 0 and said in p.stderr for p in runs)
