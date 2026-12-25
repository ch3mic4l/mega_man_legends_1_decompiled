"""N4 through real OT recording, two bank changes and a private Vulkan target."""
import os
import subprocess

import pytest

from test_pc_steady import WITH_VULKAN, build

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-steady-test")


@pytest.fixture(scope="module")
def between(tmp_path_factory):
    out = tmp_path_factory.mktemp("between") / "between"
    p = build(out, fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    return out


@pytest.mark.parametrize("case", ["changes", "batch", "env", "start", "end", "half", "appear", "vanish", "model", "jump", "camera", "skip", "placed", "track", "follow", "overflow", "resume", "aim",
                                  "extra", "empty", "overflow-list", "scale", "loss", "missing", "reuse", "part", "reverse",
                                  "root-limit", "root-over", "offset-limit", "offset-over", "half-turn", "deep", "clipped", "check", "counted", "wrap"])
@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("depth", ["0", "1"])
def test_between(between, case, scale, depth):
    subprocess.run([between, case, str(scale)], check=True, env={**os.environ, "MML_VK_DEPTH": depth})


@pytest.mark.parametrize("scale", [1, 2])
@pytest.mark.parametrize("steady", [False, True])
def test_the_depth_picture_changes_no_picture(between, scale, steady):
    """The twin: the same random input with the depth picture off and on gives the same live and private colour on every pass, no
    exception. Inside each run the live depth is compared before and after every private draw."""
    env = {**os.environ, **({"N4_STEADY": "1"} if steady else {})}
    for seed in range(4):
        out = [subprocess.run([between, "random", str(scale), str(seed)], check=True, capture_output=True, text=True,
                              env={**env, "MML_VK_DEPTH": depth}).stdout.splitlines() for depth in ("0", "1")]
        assert len(out[0]) == 20 and len({line.split()[5] for line in out[0] if " ready 1 " in line}) > 5
        for off, on in zip(*out, strict=True):
            assert off == on, f"seed {seed}"


@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("depth", ["0", "1"])
def test_random_wrapped_polygons_are_the_same_in_the_private_picture(between, scale, depth):
    """At t = 1 the private picture is the live one, colour and depth, for 48 random polygons a list whose sums wrap; no exception."""
    lit = [int(subprocess.run([between, "wrap-random", str(scale), str(seed)], check=True, capture_output=True, text=True,
                              env={**os.environ, "MML_VK_DEPTH": depth}).stdout.split()[1]) for seed in range(8)]
    assert min(lit) > 5000, lit         # of 76800: the polygons reach the picture


@pytest.mark.parametrize("src,case,scale,old,new,diagnostic,depth", [
    ("gpu/vk/gpu_vk.c", "half", 1, "    if (g.depth.image) switch_depth();\n", "    if (0) switch_depth();\n", "!memcmp(depth, live_depth, bytes)", "1"),
    ("gpu/vk/gpu_vk.c", "start", 1, "    if (g.depth.image) depth_copy(&g.depth, g.cmd, between.depth.image, &between.depth.layout);\n", "",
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
    ("features/interp/between.c", "clipped", 4, "!exact[i].whole && ", "", "!result[", "1"),
    ("features/interp/between.c", "deep", 1, "(1-fraction)*m->previous[2]", "(1-fraction)*exact[i].depth", "1.f/384", "1"),
])
def test_depth_fault(tmp_path, src, case, scale, old, new, diagnostic, depth):
    from pathlib import Path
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
        p = subprocess.run([out, case, str(scale), str(seed)], capture_output=True, text=True, env={**os.environ, "MML_VK_DEPTH": depth})
        print(case, seed, p.returncode, p.stderr)
        red.append(p.returncode != 0 and diagnostic in p.stderr)
    assert any(red)

@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("half", "fraction = t;", "fraction = 1;", "!memcmp(result,"),
    ("start", "fraction = t;", "fraction = 0.5;", "!memcmp(result,"),
    ("end", "fraction = t;", "fraction = 0.5;", "!memcmp(result,"),
    ("jump", "!continuous(q, part)", "(!continuous(q, part) && 0)", "!memcmp(result,"),
    ("root-limit", "fabs((double)root) >", "fabs((double)root) >=", "!memcmp(result,"),
    ("offset-over", "fabs(step - root) >", "fabs(step - root) > 1 +", "!memcmp(result,"),
    ("placed", "pass.camera_reset |= shot.reset;", "pass.camera_reset |= 0;", "!gpu_select_between_ready()"),
    ("extra", "list->number == display->prior_list + 1", "true", "!gpu_select_between_ready()"),
])
def test_between_fault(tmp_path, case, old, new, diagnostic):
    from pathlib import Path
    src = Path("src/pc/features/interp/between.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = subprocess.run([out, case, "1"], capture_output=True, text=True)
    print(case, p.stderr)
    assert p.returncode != 0 and diagnostic in p.stderr


@pytest.mark.parametrize("scale", [1, 2, 4])
def test_between_time(between, scale):
    for mode in ("bench-off", "bench-on"):
        subprocess.run([between, mode, str(scale)], check=True)


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("changes", "sent[0] = mode_after(sent[0], e, words);", "(void)words;", "sent[0] =="),
    ("batch", "sent[j] != want", "1", "calls =="),
    ("env", "sent[j] != want", "sent[j] != want && (!sent[j] || j != 4)", "!memcmp(result,"),
])
def test_replay_fault(tmp_path, case, old, new, diagnostic):
    from pathlib import Path
    src = Path("src/pc/gpu/vk/framelist.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, [mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = subprocess.run([out, case, "4"], capture_output=True, text=True)
    print(case, p.stderr)
    assert p.returncode != 0 and diagnostic in p.stderr
