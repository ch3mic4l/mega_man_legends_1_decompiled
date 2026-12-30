"""The velocity picture (src/pc/features/interp/motion.c, src/pc/gpu/vk/velocity.c; docs/design-2.0/motion-vectors.md; plan row
P6) through the game's own entries on synthetic scenes: tests/pc_motion.c, one case per run (no game data, no window). Each
expected vector is worked out in that program from the scene's numbers. `make pc-vk-steady-test` runs it (MML_VK_TEST=1)."""
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

from test_pc_steady import WITH_VULKAN, build

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import gpu_run  # noqa: E402

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-steady-test")

CASES = ["still", "object", "object-up", "pan", "pan-object", "turn", "two", "cut", "after-cut", "appear", "jump", "led", "from-rest", "wrap", "mixed",
         "strange-still", "strange-step", "strange-pan", "strange-turn"]
SEEDS = range(1, 9)


@pytest.fixture(scope="module")
def motion(tmp_path_factory):
    out = tmp_path_factory.mktemp("motion") / "motion"
    p = build(out, fixture="tests/pc_motion.c")
    assert p.returncode == 0, p.stdout + p.stderr
    return out


def play(program, *case, good=True, exact=False, on=True):
    """One run of the program. It must name the one device it draws on; in a card run (tools/pc/gpu_run.py) that is the card."""
    env = {k: v for k, v in os.environ.items() if k not in ("MML_VK_VELOCITY", "N4_STEADY", "MML_VK_DEPTH")}
    if on:
        env["MML_VK_VELOCITY"] = "1"
    if exact:
        env["N4_STEADY"] = "1"
    p = subprocess.run([str(program), *map(str, case)], env=env, capture_output=True, text=True, timeout=600)
    print(*case, p.returncode, p.stdout, p.stderr)
    device = re.findall(r"^pc_motion: device (.+)$", p.stderr, re.M)
    assert len(device) == 1, p.stderr
    gpu_run.check_device(device[0], "motion " + " ".join(map(str, case)))
    if good:
        assert p.returncode == 0 and f"pc_motion: PASS {case[0]}" in p.stdout, p.stderr
    return p


def test_a_run_on_another_device_is_refused(motion, tmp_path, monkeypatch):
    """The planted fault of play(): the same good run, with another card asked for."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.CARD, "no such card")
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    with pytest.raises(gpu_run.CardError, match="not no such card"):
        play(motion, "object", 1)
    code, line = gpu_run.verdict(ledger, 0)
    assert code == 1 and "1 runs judged, 1 not on the card" in line


def test_a_run_that_fails_is_not_taken_for_a_pass(motion):
    """The planted fault of play()'s own verdict: a case the program does not know ends without its PASS line."""
    with pytest.raises(AssertionError):
        play(motion, "no-such-case", 1)


@pytest.mark.parametrize("case", CASES)
@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("exact", [False, True])
def test_motion(motion, case, scale, exact):
    play(motion, case, scale, exact=exact)


@pytest.mark.parametrize("seed", SEEDS)
@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("exact", [False, True])
def test_any_direction_and_speed(motion, seed, scale, exact):
    """Random camera steps, object steps and drawing orders (fixed seeds): the reviewer's "other directions, speeds, orders"."""
    play(motion, "random", scale, seed, exact=exact)


def test_not_asked_for_nothing_exists(motion):
    """Without MML_VK_VELOCITY=1 the option function says no: no picture, no draw, no count (the between picture works as before)."""
    play(motion, "off", 2, on=False)


BETWEEN = Path("src/pc/features/interp/between.c")
KEYS = Path("src/pc/features/interp/keys.c")
MOTION = Path("src/pc/features/interp/motion.c")
# (name, source, old, new, case, exact corners, the line the program must print)
FAULTS = [
    ("the sign is wrong (whole corners)", BETWEEN, "(s16)(from & 0xffff) - (s16)(word & 0xffff)", "(s16)(word & 0xffff) - (s16)(from & 0xffff)",
     "object", False, "FAIL object object"),
    ("the sign is wrong (exact corners)", BETWEEN, "by[0] = a->previous.x - exact->x;", "by[0] = exact->x - a->previous.x;",
     "object", True, "FAIL object object"),
    ("the sign of y is wrong", BETWEEN, "(s16)(from >> 16) - (s16)(word >> 16)", "(s16)(word >> 16) - (s16)(from >> 16)",
     "pan", False, "FAIL pan wall"),
    ("the unit is wrong: the earlier place without the half pixel the exact corners carry", BETWEEN,
     "by[0] = a->previous.x - exact->x;", "by[0] = (float)a->motion.from.x - exact->x;", "object", True, "FAIL object wall"),
    ("the unit is wrong: whole pixels where the corners are exact", BETWEEN, "if (exact && !exact->whole) {", "if (0) {",
     "turn", True, "FAIL turn wall"),
    ("last frame's keys are this frame's", KEYS, "return find_key(&passes[now ^ 1], key, origin);", "return find_key(&passes[now], key, origin);",
     "object", False, "FAIL object object"),
    ("last frame's keys are mixed up: every part has the first part's key", KEYS,
     "PcInterpKey key = {slot->owner, slot->generation, site, slot->owner[2], part, 0, mesh, 0, 0};",
     "PcInterpKey key = {slot->owner, slot->generation, site, slot->owner[2], 0, 0, 0, 0, 0};", "two", False, "FAIL two "),
    ("a cut is not seen", BETWEEN, "if (!display->eligible) return PC_MOTION_CUT;", "", "cut", False, "FAIL cut "),
    ("a new object gets its present place as the earlier one", BETWEEN, "if (!q) return PC_MOTION_NEW_OBJECT;", "if (!q) return PC_MOTION_KNOWN;",
     "appear", False, "FAIL appear object"),
    ("an object that jumped is followed", BETWEEN, "if (!continuous(", "if (0 && !continuous(", "jump", False, "FAIL jump object"),
    ("a step beyond the limit from rest is followed", BETWEEN, " || goes_on(a->root_step, taken->root_way)",
     " || goes_on(a->root_step, taken->root_way) || true", "from-rest", False, "FAIL from-rest object"),
    ("a step that goes on from the one before is a jump", BETWEEN, "return 2*apart <= most;", "return 2*apart < 0*most;", "led", False, "FAIL led object"),
    ("a standing object of a kind nobody measured has no vector", BETWEEN, " && !stands_still(q, part, &taken, prior, &p->rt)", " && (stands_still(q, part, &taken, prior, &p->rt) || true)",
     "strange-still", False, "FAIL strange-still object"),
    ("such an object that took a step has one", BETWEEN, "taken->root == 0 && taken->offset == 0 &&\n           !memcmp(was->r, is->r, sizeof was->r) && !memcmp(was->tr, is->tr, sizeof was->tr)",
     "taken->root >= 0 && was != is", "strange-step", False, "FAIL strange-step object"),
    ("such an object has one while the camera moves", BETWEEN, " && !memcmp(was->tr, is->tr, sizeof was->tr)", "", "strange-pan", False, "FAIL strange-pan object"),
    ("such an object has one while it turns", BETWEEN, "!memcmp(was->r, is->r, sizeof was->r) && ", "", "strange-turn", False, "FAIL strange-turn object"),
    ("one known corner makes the polygon known", MOTION, "if (cls == PC_MOTION_KNOWN) cls = one;", "if (i == 0) cls = one;",
     "mixed", False, "FAIL mixed wall"),
    ("the polygons are not counted", MOTION, "g.st.polygons[stage][cls]++;", "(void)stage;", "still", False, "FAIL still count of"),
    ("the switch is not the option function's", MOTION, "    return vk_velocity_requested();", "    return true;", "off", False, "FAIL line"),
]


@pytest.mark.parametrize("name,src,old,new,case,exact,diagnostic", FAULTS, ids=[f[0] for f in FAULTS])
def test_motion_fault(tmp_path, name, src, old, new, case, exact, diagnostic):
    original = src.read_text()
    assert original.count(old) == 1, name
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_motion.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = play(out, case, 2, good=False, exact=exact, on=case != "off")
    assert p.returncode == 1 and diagnostic in p.stderr, name
