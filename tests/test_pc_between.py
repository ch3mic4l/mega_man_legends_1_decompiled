"""N4 through real OT recording, two bank changes and a private Vulkan target."""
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


@pytest.fixture(scope="module")
def between(tmp_path_factory):
    out = tmp_path_factory.mktemp("between") / "between"
    p = build(out, fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    return out


def play(program, *case, good=True, **env):
    """One run of the program. It must name the one device it draws on; in a card run (tools/pc/gpu_run.py) that is the card."""
    p = subprocess.run([str(program), *map(str, case)], env={**os.environ, **env}, capture_output=True, text=True)
    print(*case, p.returncode, p.stdout, p.stderr)
    device = re.findall(r"^pc_between: device (.+)$", p.stderr, re.M)
    assert len(device) == 1, p.stderr
    gpu_run.check_device(device[0], "between " + " ".join(map(str, case)))
    assert p.returncode == 0 or not good, p.stderr
    return p


def test_a_run_on_another_device_is_refused(between, tmp_path, monkeypatch):
    """The planted fault of play(): the same good run, with another card asked for."""
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.CARD, "no such card")
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    with pytest.raises(gpu_run.CardError, match="not no such card"):
        play(between, "half", 1)
    code, line = gpu_run.verdict(ledger, 0)
    assert code == 1 and "1 runs judged, 1 not on the card" in line


@pytest.mark.parametrize("case", ["changes", "batch", "env", "start", "end", "half", "appear", "vanish", "model", "jump", "camera", "skip", "placed", "track", "follow", "overflow", "resume", "aim",
                                  "extra", "empty", "overflow-list", "scale", "loss", "missing", "reuse", "part", "reverse",
                                  "root-limit", "root-over", "steady-limit", "steady-over", "steady-like", "steady-unlike", "steady-back", "offset-limit", "offset-over", "turn-limit", "turn-over", "half-turn", "deep", "clipped", "check", "counted", "wrap", "ahead", "edge", "edge-inside",
                                  "stood-kind", "stood-jump", "stood-new", "stood-scale", "stood-carried", "own-way", "own-squash", "own-camera", "motion-first"])
@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("depth", ["0", "1"])
def test_between(between, case, scale, depth):
    play(between, case, scale, MML_VK_DEPTH=depth)


@pytest.mark.parametrize("scale", [1, 2])
@pytest.mark.parametrize("steady", [False, True])
def test_the_depth_picture_changes_no_picture(between, scale, steady):
    """The twin: the same random input with the depth picture off and on gives the same live and private colour on every pass, no
    exception. Inside each run the live depth is compared before and after every private draw."""
    env = {"N4_STEADY": "1"} if steady else {}
    for seed in range(4):
        out = [play(between, "random", scale, seed, MML_VK_DEPTH=depth, **env).stdout.splitlines() for depth in ("0", "1")]
        assert len(out[0]) == 20 and len({line.split()[5] for line in out[0] if " ready 1 " in line}) > 5
        for off, on in zip(*out, strict=True):
            assert off == on, f"seed {seed}"


@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("depth", ["0", "1"])
def test_random_wrapped_polygons_are_the_same_in_the_private_picture(between, scale, depth):
    """At t = 1 the private picture is the live one, colour and depth, for 48 random polygons a list whose sums wrap; no exception."""
    lit = [int(play(between, "wrap-random", scale, seed, MML_VK_DEPTH=depth).stdout.split()[1]) for seed in range(8)]
    assert min(lit) > 5000, lit         # of 76800: the polygons reach the picture


@pytest.mark.parametrize("src,case,scale,old,new,diagnostic,depth", [
    ("gpu/vk/gpu_vk.c", "half", 1, "    if (g.depth.image) switch_depth(&set->depth);\n", "    if (0) switch_depth(&set->depth);\n", "!memcmp(depth, live_depth, bytes)", "1"),
    ("gpu/vk/gpu_vk.c", "start", 1, "    if (g.depth.image) depth_copy(&g.depth, g.cmd, set->depth.image, &set->depth.layout);\n", "",
     "604, 324", "1"),
    ("gpu/gpu_select.c", "check", 1, "vkback_depth_aside(1) && ", "", "!memcmp(a, b, bytes)", "1"),
    ("gpu/vk/gpu_vk.c", "wrap", 1, "    vp.x = vp.y = (float)(g.view_lo * (s32)n);\n",
     "    vp.x = vp.y = between.active ? 0.0f : (float)(g.view_lo * (s32)n);\n", "!memcmp(depth, live_depth, bytes)", "1"),
    ("gpu/vk/gpu_vk.c", "wrap", 1, "    vp.x = vp.y = (float)(g.view_lo * (s32)n);\n",
     "    vp.x = vp.y = between.active ? 0.0f : (float)(g.view_lo * (s32)n);\n", "CASE(\"start\") ? prior : live", "0"),
    ("gpu/vk/gpu_vk.c", "wrap-random", 1, "    vp.x = vp.y = (float)(g.view_lo * (s32)n);\n",
     "    vp.x = vp.y = between.active ? 0.0f : (float)(g.view_lo * (s32)n);\n", "CASE(\"start\") ? prior : live", "0"),
    ("gpu/vk/gpu_vk.c", "wrap-random", 1, "    vp.x = vp.y = (float)(g.view_lo * (s32)n);\n",
     "    vp.x = vp.y = between.active ? 0.0f : (float)(g.view_lo * (s32)n);\n", "!memcmp(depth, live_depth, bytes)", "1"),
    ("gpu/gpu_select.c", "counted", 1, "memcpy(s.feat_seen, feats, sizeof(feats));", "", "found == 1", "1"),
    ("features/steady_models.c", "check", 4, "out[i].whole = 1;", "out[i].whole = !replay;", "!c.differing", "1"),
    ("features/interp/between.c", "clipped", 4, "    *word = pc_interp_blend(m, t).screen;", "    if (m->from.x < 1024) *word = pc_interp_blend(m, t).screen;", "!result[", "1"),
    ("features/interp/between.c", "deep", 1, "(1-t)*m->previous[2]", "(1-t)*exact->depth", "1.f/384", "1"),
])
def test_depth_fault(tmp_path, src, case, scale, old, new, diagnostic, depth):
    src = Path("src/pc") / src
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    red = []
    for seed in range(8) if case == "wrap-random" else [1]:     # the seeds of the test above: one of them must see it
        p = play(out, case, scale, seed, good=False, MML_VK_DEPTH=depth)
        red.append(p.returncode != 0 and diagnostic in p.stderr)
    assert any(red)

BETWEEN = Path("src/pc/features/interp/between.c")
# pc_between_play(true) while the motion data is on: refused because the kept lists are in use, and again in start()
MOTION_FIRST = [("        if (gpu_select_framelist_on() || !start(0, true)) return false;\n", "        if (!start(0, true)) return false;\n"),
                ("    if (frames) return false;\n", "    if (frames && !replay) return false;\n")]


def changed(tmp_path, old, new):
    """between.c with each `old` (found exactly once) replaced by its `new`: one pair, or several as two tuples."""
    text = BETWEEN.read_text()
    pairs = [(old, new)] if isinstance(old, str) else zip(old, new, strict=True)
    for a, b in pairs:
        assert text.count(a) == 1, a
        text = text.replace(a, b)
    mutant = tmp_path / BETWEEN.name
    mutant.write_text(text)
    return mutant


STARTS = "    fraction = t;\n    pc_between_recording = 1;"      # pc_between_enable's; pc_between_replay has a t of its own


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("half", STARTS, STARTS.replace("= t", "= t*0 + 1"), "!memcmp(result,"),
    ("start", STARTS, STARTS.replace("= t", "= t*0 + 0.5"), "!memcmp(result,"),
    ("end", STARTS, STARTS.replace("= t", "= t*0 + 0.5"), "!memcmp(result,"),
    ("jump", "if (!continuous(", "if (0 && !continuous(", "!memcmp(result,"),
    # the recorder of steps took any corner of the part for this one's place before: a standing door "moved" across its own width
    ("stood-kind", "        was = m.from;", "", "fabs(way[i] - want)"),
    ("own-squash", ".previous = pc_interp_key_previous(&part->key, NULL)};", ".previous = &p->rt};", "fabs(way[i] - want)"),
    # the step a limit is made from: a corner's turning left out, the object's step left in the part's, a part told once for each corner
    ("own-squash", "    in.previous = pc_interp_key_previous(&part->key, NULL);", "    in.previous = &p->rt;", "fabs(step.reach - reach)"),
    ("own-way", "taken->offset_way[j] = step - root;", "taken->offset_way[j] = step;", "step.root[0] == root"),
    ("own-camera", "!axes(to, &now->view, is)", "((void)now, !axes(to, &old->view, is))", "fabs(step.turn) < 1e-6"),
    ("own-squash", "way = fmax(way, sqrt(", "way = fmax(way, 0 * sqrt(", "fabs(step.turn - "),
    ("own-way", "        listener->step(&s);", "        for (unsigned k = first; k < i; ++k) listener->step(&s);", "steps == 1"),
    ("stood-kind", "why == PC_MOTION_NEW_OBJECT || why == PC_MOTION_OBJECT_JUMP", "why == PC_MOTION_NEW_OBJECT", "!memcmp(result,"),
    ("stood-jump", "why == PC_MOTION_NEW_OBJECT || why == PC_MOTION_OBJECT_JUMP", "why == PC_MOTION_NEW_OBJECT", "!memcmp(result,"),
    ("stood-new", "why == PC_MOTION_NEW_OBJECT || why == PC_MOTION_OBJECT_JUMP", "why == PC_MOTION_OBJECT_JUMP", "!memcmp(result,"),
    ("stood-scale", "part->scale != (now->camera.shift & 31u)", "0", "!memcmp(result,"),
    ("steady-limit", "taken->root <= limits[i][1]", "taken->root < limits[i][1]", "!memcmp(result,"),
    ("root-limit", "taken->root <= limits[i][4]", "taken->root < limits[i][4]", "!memcmp(result,"),
    # a step beyond the limit from rest that goes on from nothing, from a shorter one, or from one the other way
    ("root-over", " || goes_on(a->root_step, taken->root_way)", " || goes_on(a->root_step, taken->root_way) || true", "!memcmp(result,"),
    ("steady-unlike", "2*apart <= most", "2*apart <= most + 2", "!memcmp(result,"),
    ("steady-like", "2*apart <= most", "2*apart < most", "!memcmp(result,"),
    ("steady-back", "abs(b[j] - a[j]) > apart) apart = abs(b[j] - a[j])", "abs(abs(b[j]) - abs(a[j])) > apart) apart = abs(abs(b[j]) - abs(a[j]))", "!memcmp(result,"),
    ("steady-limit", "note_steps(now);", "(void)note_steps;", "!memcmp(result,"),
    ("offset-over", "taken->offset <=", "taken->offset <= 1 +", "!memcmp(result,"),
    ("turn-limit", "taken->turn * 100 <=", "taken->turn * 101 <=", "!memcmp(result,"),
    ("turn-over", "taken->turn * 100 <=", "taken->turn * 99 <=", "!memcmp(result,"),
    # a refused pose goes along with an object that did not jump, and with that only
    ("offset-over", "if (taken.carried) stand(now, old, index, taken.root_way);", "", "!memcmp(result,"),
    ("stood-carried", "stand(now, old, index, taken.root_way)", "stand(now, old, index, (int[3]){0})", "!memcmp(result,"),
    ("steady-over", "taken->carried = taken->root <= limits[i][1] &&", "taken->carried = taken->root <= 2*limits[i][1] &&", "!memcmp(result,"),
    ("placed", "pass.camera_reset |= shot.reset;", "pass.camera_reset |= 0;", "!gpu_select_between_ready()"),
    # the upscaler told of a placed camera a pass late, or not of a jump of the player it follows: the picture after the cut kept the old one's past
    ("placed", "return shot.reset || (", "return last_shot.reset || (", "pc_between_camera_reset() =="),
    ("follow", "(shot.sampled && follow_cut(&track))", "(shot.sampled && follow_cut(&track) && 0)", "pc_between_camera_reset() =="),
    ("extra", "list->number == display->prior_list + 1", "true", "!gpu_select_between_ready()"),
    # m7-fsrjoin20a: 60 FPS started beside the motion data, which the upscaler's shifted pictures need. Two lines keep it out
    # (MOTION_FIRST), so the fault is both gone; one of them gone changes nothing (the test below; the card run MJS
    # 261227-202701-b62333 at f7dbfdfd25, where this row held the first line alone and the fixture stayed green).
    ("motion-first", *zip(*MOTION_FIRST), "!pc_between_play(true)"),
])
def test_between_fault(tmp_path, case, old, new, diagnostic):
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(BETWEEN.parent), changed(tmp_path, old, new)], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = play(out, case, 1, good=False)
    assert p.returncode != 0 and diagnostic in p.stderr


@pytest.mark.parametrize("old,new", MOTION_FIRST, ids=["motion-first-list-in-use", "motion-first-started"])
def test_motion_first_is_kept_out_by_each_of_two_lines(tmp_path, old, new):
    """Either line of MOTION_FIRST alone still refuses "Frame rate" 60 beside the motion data: the fixture stays green."""
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(BETWEEN.parent), changed(tmp_path, old, new)], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    play(out, "motion-first", 1)


REPLAY = "    armed = display;\n    fraction = t;"


@pytest.mark.parametrize("src,old,new,diagnostic", [
    ("features/interp/between.c", REPLAY, REPLAY.replace("= t", "= t*0 + 0.5"), "!memcmp(result, want, bytes)"),
    ("features/interp/between.c", REPLAY, REPLAY.replace("= t", "= 1 - t"), "!memcmp(result, want, bytes)"),
    ("gpu/vk/gpu_vk.c", "    between.taken++;\n", "    between.taken += 2;\n", "gpu_select_between_step(k)"),
])
def test_ahead_fault(tmp_path, src, old, new, diagnostic):
    """The window's path with a wrong time, the time from the wrong end, and steps counted wrong. (Another step's picture: tests/test_pc_scaleplay.py.)"""
    src = Path("src/pc") / src
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = play(out, "ahead", 1, good=False)
    assert p.returncode != 0 and diagnostic in p.stderr


@pytest.mark.parametrize("old,new,case", [
    ("gpu_select_between_fill(beside_list);", "gpu_select_between_fill(fraction < 9 ? NULL : beside_list);", "edge"),                                                     # the bare strip
    ("fraction*e->depth[0] + (1 - fraction)*e->depth[1] < depth", "0", "edge"),                         # all of them under the far tile
    ("filling.last = i;", "filling.last = framelist_info(which)->entries - 1;", "edge"),                # over the gauge
    ("placed(e, 1 - fraction, p)", "placed(e, 1, p)", "edge"),                                          # where it was a pass before
    ("if (!beside(there, n, &s) || beside(here, n, &s)) return;", "if ((!beside(there, n, &s) || beside(here, n, &s)) && 0) return;", "edge-inside"),                    # a tile that went for another reason
])
@pytest.mark.parametrize("scale", [1, 4])
def test_edge_fault(tmp_path, old, new, case, scale):
    """The strip beside the picture that the newest list does not cover half way back."""
    src = Path("src/pc/features/interp/between.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = play(out, case, scale, good=False, N4_STEADY="1")
    assert p.returncode != 0 and "edges: Assertion" in p.stderr


@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("case", ["edge", "edge-inside"])
def test_edge_at_exact_corners(between, case, scale):
    play(between, case, scale, N4_STEADY="1")


@pytest.mark.parametrize("seed", range(4))
@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("steady", [False, True])
def test_a_cut_up_face_has_no_gap_half_way(between, scale, seed, steady):
    """The twin: 58 random camera steps; what the finished pictures never show, no picture in between shows."""
    out = play(between, "cut-up", scale, seed, **({"N4_STEADY": "1"} if steady else {})).stderr
    drawn = int(re.search(r"gap-triangles=(\d+)", out)[1])
    assert drawn or steady, out


@pytest.mark.parametrize("seed", range(4))
@pytest.mark.parametrize("scale", [1, 2, 4])
@pytest.mark.parametrize("steady", [False, True])
def test_the_maps_own_gap_triangles_are_drawn_half_way(between, scale, seed, steady):
    """The same twin for a face that is four tiles of the map: its gap triangles are the map's, culled where the finished picture has no gap."""
    out = play(between, "cut-map", scale, seed, **({"N4_STEADY": "1"} if steady else {})).stderr
    assert int(re.search(r"flat-triangles=(\d+)", out)[1]) or steady, out
    assert re.search(r"gap-triangles=0 .*flat-left-out=0", out), out


@pytest.mark.parametrize("old,new,diagnostic", [
    ("if (index == 0) flat_find(which);", "if (index > 99) flat_find(which);", "!holes"),                                                                       # none made
    ("if (!middle || !memcmp(at[0], at[1]", "if (middle || !memcmp(at[0], at[1]", "!holes"),                                 # not known as one
    ("off = 4;\n                if (done", "off = 4;\n                if (c || done", "!holes"),                              # only the first corner is looked at
    ("building->answers[k + i].flat = true;", "building->answers[k + i].flat = false;", "!strange"),                         # one the game sent, closed since
])
def test_cut_map_fault(tmp_path, old, new, diagnostic):
    cut_fault(tmp_path, "cut-map", old, new, diagnostic)


@pytest.mark.parametrize("old,new,diagnostic", [
    ("if (fraction != 1)\n        for (unsigned i = 0, found = gaps", "if (fraction > 1)\n        for (unsigned i = 0, found = gaps", "!holes"),     # none made
    ("area(at[0], at[2], at[1]) * area(at[0], at[2], at[3]) > 0", "area(at[0], at[2], at[1]) * area(at[0], at[2], at[3]) < 0", "!holes"),       # the sides without a gap
    ("n += !sent(which, index, words);", "n += !sent(which, index, words) || true;", "!strange"),                                           # drawn a second time over the game's own
    ("if (count == 3 && closed(a, words, exact))", "if (count == 3 && 0 && closed(a, words, exact))", "!strange"),      # one the game sent, closed since
])
def test_cut_up_fault(tmp_path, old, new, diagnostic):
    cut_fault(tmp_path, "cut-up", old, new, diagnostic)


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("cut-map", "if (index == 0) flat_find(which);", "if (index > 99) flat_find(which);", "4*cut_total[1].holes <= cut_total[0].holes"),
    ("cut-up", "if (fraction != 1)\n        for (unsigned i = 0, found = gaps", "if (fraction > 1)\n        for (unsigned i = 0, found = gaps",
     "4*cut_total[1].holes <= cut_total[0].holes"),
    ("cut-up", "{with[1], middle}, {with[1], outer", "{with[1], (middle + 2) % 4}, {with[1], outer", "cut_total[1].strange <= 12"),       # a wrong corner
])
def test_cut_fault_with_steady_corners(tmp_path, case, old, new, diagnostic):
    cut_fault(tmp_path, case, old, new, diagnostic, N4_STEADY="1")


@pytest.mark.parametrize("seed", range(4))
@pytest.mark.parametrize("scale", [1, 2])
@pytest.mark.parametrize("case", ["wall", "wall-cut"])
def test_a_wall_over_the_player_is_see_through_half_way_too(between, case, scale, seed):
    """The twin: 478 random camera steps; half way the wall is see-through exactly where the game's own rule makes it so."""
    play(between, case, scale, seed)


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("wall", "if (veiled(from)) words[0]", "if (0 && veiled(from)) words[0]", "!other"),                                # solid over the player
    ("wall", "pc_interp_blend(&c->motion, fraction).screen", "pc_interp_blend(&c->motion, 1).screen", "!other"),          # asked at the finished place
    ("wall", "if (!c->veil || c->motion", "if (c->motion", "!other"),                                                   # one the game never asks about too
    ("wall", "if (farthest >= (1 - fraction)*player[0] + fraction*player[1]) return false;", "(void)player;", "!other"),    # one behind the player too
    ("wall", "const double depth = depth_at(&c->motion, fraction);", "const double depth = depth_at(&c->motion, 1);", "!other"),  # its depth at the finished place
    ("wall", "(1 - fraction)*player[0] + fraction*player[1]", "player[1]", "!other"),                                    # the player's depth in the newest pass
    ("wall", "armed->answers[last-1].veil == PC_VEIL_NEAR", "false", "!other"),                                          # far ones of the near kind too
    ("wall", "high[1] >= 0x79", "high[1] >= 0", "!other"),                                                              # over his head
    ("wall-cut", "a->inner ? a->vertex.projection - a->inner :", "a->inner > 9 ? 0 :", "!other"),                    # an inner point is taken for the first corner
    ("wall-cut", "veil(filling.out[n++].words, middle, 1);", "n++; (void)middle;", "!other"),                           # its gap triangles stay solid
])
def test_wall_fault(tmp_path, case, old, new, diagnostic):
    cut_fault(tmp_path, case, old, new, diagnostic)


@pytest.mark.parametrize("seed", range(4))
@pytest.mark.parametrize("scale", [1, 2, 4])
def test_an_object_that_turns_solid_is_see_through_half_way(between, scale, seed):
    """398 random passes of an object with two faces: see-through half way exactly if the face is, or all of the object was a pass earlier."""
    play(between, "fade", scale, seed)


@pytest.mark.parametrize("old,new", [
    ("if (clear) words[0] |= 0x02000000u;", "(void)clear;"),                                # solid over the player
    (".drawn |= e->code & 2 ? 1 : 2;", ".drawn |= 1;"),                                     # one that was solid too
    ("a->clear = q->drawn == 1;", "a->clear = q->drawn & 1;"),                              # a solid body with a pane of glass
    ("display->parts[found - display->parts].drawn", "display->parts[v->projection - 1].drawn"),   # noted at a corner nobody asks
    ("part->drawn = 0;", "(void)0;"),                                                       # what an older pass had there
])
def test_fade_fault(tmp_path, old, new):
    cut_fault(tmp_path, "fade", old, new, "result[row + x] == (in ? colour[want] : ground)")


def cut_fault(tmp_path, case, old, new, diagnostic, **env):
    src = Path("src/pc/features/interp/between.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    runs = [play(out, case, 2, seed, good=False, **env) for seed in range(4)]
    assert any(p.returncode != 0 and f"Assertion `{diagnostic}'" in p.stderr for p in runs)


@pytest.mark.parametrize("load", [0, 1500])
@pytest.mark.parametrize("scale", [2, 4])
def test_what_a_picture_of_the_window_costs(between, scale, load):
    """Printed, not judged: only a run on the card (docs/mjs.md, "GPU jobs") is worth quoting."""
    out = play(between, "bench-pairs", scale, load).stdout
    assert re.search(rf"^in-between picture: scale={scale} quads={load} pairs=60 .* picture=-?[\d.]+", out, re.M), out


@pytest.mark.parametrize("scale", [1, 2, 4])
def test_between_time(between, scale):
    for mode in ("bench-off", "bench-on"):
        play(between, mode, scale)


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("changes", "sent[0] = mode_after(sent[0], e, words);", "(void)words;", "sent[0] =="),
    ("batch", "sent[j] != want", "1", "calls =="),
    ("env", "sent[j] != want", "sent[j] != want && (!sent[j] || j != 4)", "!memcmp(result,"),
])
def test_replay_fault(tmp_path, case, old, new, diagnostic):
    src = Path("src/pc/gpu/vk/framelist.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, [mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = play(out, case, 4, good=False)
    assert p.returncode != 0 and diagnostic in p.stderr
