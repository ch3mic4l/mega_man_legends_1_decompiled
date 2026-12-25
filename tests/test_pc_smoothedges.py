"""The option "Smooth edges" (docs/design-2.0/smooth-edges.md) on synthetic input: tests/pc_smoothedges.c through the sink switch,
the game's window code and the Vulkan presenter on SDL's offscreen video driver.

`make pc-vk-smoothedges-test` builds with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one);
it sets MML_VK_TEST=1. Without it everything here is skipped. In a card run (`tools/pc/gpu_run.py --window-manager`) the program's
window is on the hidden screen instead, and every Vulkan run (including planted faults) is judged by `gpu_run.check_program`. With MML_VK_VALIDATION=1 (the caller has set the loader's variables
for the Khronos layer) the `random` case also needs a clean layer: any message fails it, and a planted missing barrier must give
one, so a layer that is not there fails too. The game's own pictures: tools/pc/smooth_edges.py."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_pc_scaleplay as sp  # noqa: E402

ROOT = sp.ROOT
VALIDATION = os.environ.get("MML_VK_VALIDATION") == "1"
SHARDS, ORDERS = 4, 5       # 20 random orders in all
LAYER = re.compile(r"VUID-|SYNC-HAZARD|Validation (?:Error|Warning)")

pytestmark = pytest.mark.skipif(not sp.WITH_VULKAN, reason="run by make pc-vk-smoothedges-test")


def build(out, sources=(), include=None, program="tests/pc_smoothedges.c"):
    env = dict(os.environ, PKG_CONFIG_PATH=str(sp.SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    first = [f"-I{include}"] if include else []
    return subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                           "-isystem", str(sp.sdk_include()), *first, "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk",
                           "-Isrc/pc/game", "-Isrc/pc/features", "-Ibuild/pc/vk", "-Itests", str(program), *map(str, sources), "build/pc/libpcsdl.a",
                           "build/pc/libpcrt.a", *flags, "-lm", "-o", str(out)], cwd=ROOT, env=env, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("smoothedges") / "pc_smoothedges"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def run(program, *case, check=True, validation=False):
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE", "SDL_VULKAN_LIBRARY")}
    if not validation:
        env.pop("VK_INSTANCE_LAYERS", None)
    env.update(**sp.gpu_run.program_screen(), SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_FRAMEBUFFER_ACCELERATION="0")
    p = subprocess.run([str(program), *map(str, case)], env=env, capture_output=True, text=True, timeout=3000)
    if check:
        assert p.returncode == 0 and "smoothedges: PASS" in p.stdout, p.stdout[-3000:] + p.stderr[-3000:]
    if case[:1] != ("ties",) or "renderer=" in p.stderr:    # every case but pure-CPU `ties` opens Vulkan; planted faults too
        what = f"smoothedges {' '.join(map(str, case))}"
        if case[:1] != ("ties",) and sp.gpu_run.CARD in os.environ and "renderer=" in p.stderr and "renderer=vulkan (" not in p.stderr:
            sp.gpu_run.note(what, ["fell back to software/original without drawing on the card"], os.environ)
            raise sp.gpu_run.CardError(f"{what}: fell back to software/original without drawing on the card")
        sp.gpu_run.check_program(p.stderr, what)
    return p


@pytest.mark.parametrize("scale", [1, 2, 3, 4])
def test_flat_pictures_are_exact(program, scale):
    p = run(program, "flat", scale)
    assert f"flat: scale {scale}, 60 frames, {60 * 320 * 240 * scale ** 2} window pixels equal" in p.stdout, p.stdout
    assert sp.quiet(p), p.stderr


def test_the_marks_of_half_texel_ties(program, tmp_path, capsys):
    """tie_mask's rule (the one exception of `smooth_edges.py pictures`) against counts worked out by hand, and with two faults."""
    assert "ties: 8 quads as worked out" in run(program, "ties").stdout
    text = (ROOT / "tests/pc_smoothedges.c").read_text()
    for name, old, new in (("every-stretched-pixel", "2 * part % area == 0", "2 * part % area != 1"), ("second-half-as-the-first", "part = second ?", "part = second && !second ?")):
        assert text.count(old) == 1, name
        (tmp_path / f"{name}.c").write_text(text.replace(old, new).replace('"../src/', f'"{ROOT}/src/'))
        p = build(tmp_path / name, program=tmp_path / f"{name}.c")
        assert p.returncode == 0, p.stderr
        p = run(tmp_path / name, "ties", check=False)
        assert p.returncode != 0 and "FAIL" in p.stdout, name
        with capsys.disabled():
            print(f"\nplanted fault {name} (ties): {p.stdout.splitlines()[0][:300]}")


@pytest.mark.parametrize("scale", [1, 2, 3, 4])
def test_the_picture_is_the_mean_in_linear_light(program, scale):
    p = run(program, "shrink", scale)
    pixels = 6 * (320 * 240 * scale ** 2 + 641 * 481 + 1000 * 333 + 300 * 700)
    assert re.search(rf"shrink: scale {scale}, 6 pictures and 18 more windows, {pixels} pixels compared, \d+ of them a mix", p.stdout), p.stdout
    assert sp.quiet(p), p.stderr


def test_pictures_from_memory_do_not_change(program):
    p = run(program, "memory")
    assert f"memory: 8 pictures the same with the option on and off, {4 * 320 * 240 * (1 + 4 + 9 + 16)} window pixels" in p.stdout, p.stdout


def test_above_four_times(program, capsys):
    p = run(program, "limit")
    rows = re.findall(r"^limit: scale (\d) factor (\d): (.*)$", p.stdout, re.M)
    why = "Only up to 4 times the original resolution"
    assert rows == [(str(n), "2" if n <= 4 else "1", "-" if n <= 4 else why) for n in range(1, 9)], p.stdout
    held = re.findall(r"^memory: scale (\d) drawn (\d) times larger: the renderer holds (\d+) bytes$", p.stdout, re.M)
    assert held and all(int(b) > 0 for _, _, b in held), p.stdout
    with capsys.disabled():         # the design note's table
        print("\n" + "\n".join(f"memory: scale {n} drawn {k} times larger: {b} bytes" for n, k, b in held))
    lines = [ln for ln in p.stderr.splitlines() if "Smooth edges" in ln]
    assert lines == ["pc_game: Smooth edges on", f"pc_game: no Smooth edges at scale 5: {why}"], p.stderr


def test_no_room_for_the_larger_picture(program):
    p = run(program, "room")
    assert "room: 2 x 2 asked, scale 2 shown without the option" in p.stdout and "stopped" not in p.stderr, p.stdout + p.stderr


@pytest.mark.parametrize("mode", ["once", "from"])
def test_a_failed_allocation_at_each_allocation(program, mode):
    p = run(program, "alloc", mode)
    total = int(re.search(r"alloc: (\d+) allocations in the play without a failure", p.stdout).group(1))
    rows = re.findall(r"^alloc: allocation (\d+) (?:only|and all later) refused \((\d+) refusals\): (.*)$", p.stdout, re.M)
    assert [int(r[0]) for r in rows] == list(range(total)) and total >= 10, p.stdout
    fallbacks = sum(int(re.search(r"(\d+) fallback", r[2]).group(1)) for r in rows)
    assert p.stderr.count("; using the original renderer") == fallbacks, p.stderr[-3000:]


@pytest.mark.parametrize("shard", range(SHARDS))
def test_random_changes_in_play(program, shard):
    p = run(program, "random", shard * ORDERS, ORDERS, validation=VALIDATION)
    assert len(re.findall(r"^random: order \d+, 24 steps", p.stdout, re.M)) == ORDERS, p.stdout
    assert sp.quiet(p), p.stderr
    said = LAYER.findall(p.stdout + p.stderr)
    assert not said, (p.stdout + p.stderr)[-4000:]


@pytest.mark.parametrize("scale", [1, 2, 3, 4])
def test_fsr1_works_on_the_shrunk_picture(program, scale):
    p = run(program, "fsr", scale)
    assert f"fsr: scale {scale}, 6 windows of FSR 1 on the shrunk picture and 6 it leaves to the filter" in p.stdout, p.stdout
    assert sp.quiet(p) and "FSR 1 unavailable" not in p.stderr, p.stderr


@pytest.mark.parametrize("shard", range(SHARDS))
def test_random_changes_with_both_filters(program, shard):
    p = run(program, "both", shard * ORDERS, ORDERS, validation=VALIDATION)
    assert len(re.findall(r"^both: order \d+, 16 steps", p.stdout, re.M)) == ORDERS, p.stdout
    assert sp.quiet(p) and "FSR 1 unavailable" not in p.stderr, p.stderr
    assert not LAYER.findall(p.stdout + p.stderr), (p.stdout + p.stderr)[-4000:]


PRESENT = "src/pc/gpu/vk/present.c"
VK = "src/pc/gpu/vk/gpu_vk.c"
SHADER = "src/pc/gpu/vk/shaders/shrink.frag"
SMOOTH = "src/pc/features/smooth_edges.c"

# name: (file, the text, what replaces it, the case that must fail, a part of what it prints)
MUTANTS = {
    "flat-block-rounded": (SHADER, "same ? first :", "same ? first + 1.0 / 255.0 :", ("flat", 2), "the picture's sample"),
    "plain-mean": (SHADER, "sum += to_light(c);", "sum += c;", ("shrink", 2), "the mean is"),
    "one-sample": (SHADER, "for (int x = 0; x < pc.k; x++)", "for (int x = 0; x < 1; x++)", ("shrink", 2), "the mean is"),
    "shrunk-by-one-pixel-off": (SHADER, "ivec2(gl_FragCoord.xy) * pc.k;", "ivec2(gl_FragCoord.xy) * pc.k + 1;", ("shrink", 1), "the mean is"),
    "memory-picture-shrunk": (PRESENT, "    if (p->direct && p->shrink > 1) {", "    if (p->shrink > 1 && p->small_w) {", ("memory",), "24-bit"),
    "option-above-four": (SMOOTH, "scale * PC_SMOOTH_EDGES_K > PC_RENDER_SCALE_MAX", "scale * PC_SMOOTH_EDGES_K > 10", ("limit",), "factor 2 at scale 5"),
    "no-room-costs-the-scale": (VK, "n = n / shrink + 1;", "n = 2;", ("room",), "in force: scale 1"),
    "no-room-keeps-the-factor": (VK, "            shrink = 1;\n        }\n    }\n    g.stats", "        }\n    }\n    g.stats", ("room",), "in force: scale"),
    "presenter-goes-a-scale-down-first": (PRESENT, "shrink > 1 ? scale / shrink : scale - 1", "1", ("alloc", "once"), "one refusal took scale"),
    "stale-small-picture": (PRESENT, "    if (p->direct && p->shrink > 1) {", "    static u32 calls;\n    if (p->direct && p->shrink > 1 && ++calls % 5 == 0) {\n"
                            "        out.set = p->small_set;\n        out.w = p->small_w;\n        out.h = p->small_h;\n    } else if (p->direct && p->shrink > 1) {",
                            ("random", 0, 5), "order"),
    "small-image-leaks": (PRESENT, "    vkDestroyImage(d, p->small, NULL);\n    vkFreeMemory(d, p->small_mem, NULL);\n", "", ("random", 0, 3), "leaks"),
    "option-change-ignored": (VK, "        g.shrink = shrink;      /* the images have that size: only what the presenter makes of them changes */\n", "",
                              ("random", 0, 5), "in force"),
    "fsr1-enlarges-the-unshrunk-picture": (PRESENT, "    return enlarge(p, out, at);", "    return enlarge(p, at->w > (s32)out.w ? (Shown){p->dset, p->pic_w, p->pic_h} : out, at);",
                                           ("fsr", 2), "from memory shows"),
    "fsr1-left-out-with-the-option": (PRESENT, "    return enlarge(p, out, at);", "    return p->direct && p->shrink > 1 ? out : enlarge(p, out, at);",
                                      ("fsr", 1), "from memory shows"),
    "fsr1-on-the-shrunk-picture-before": (PRESENT, "    if (p->direct && p->shrink > 1) {", "    static u32 calls;\n    if (p->direct && p->shrink > 1 && ++calls % 5 == 0) {\n"
                                          "        out = (Shown){p->small_set, p->small_w, p->small_h};\n    } else if (p->direct && p->shrink > 1) {",
                                          ("both", 0, 5), "both"),
    "enlarged-image-leaks": (PRESENT, "    vkDestroyImage(d, f->image, NULL);\n    vkFreeMemory(d, f->mem, NULL);\n", "", ("both", 0, 1), "leaks"),
}
BARRIER = (PRESENT, "    ci.dependencyCount = 2;\n    ci.pDependencies = deps;\n    if (!ok(p, vkCreateRenderPass(p->dev.device, &ci, NULL, pass)",
           "    ci.dependencyCount = 0;\n    (void)deps;\n    if (!ok(p, vkCreateRenderPass(p->dev.device, &ci, NULL, pass)")


# name: (the barrier taken away, the random orders that need it)
BARRIERS = {
    "no-barrier": (BARRIER, (0, 1)),
    "picture-from-memory-does-not-wait": ((PRESENT, "        image_barrier(p, p->pic, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,\n"
                                           "                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,",
                                           "        image_barrier(p, p->pic, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,\n"
                                           "                      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,"), (5, 5)),
}


@pytest.fixture(scope="module")
def mutant(tmp_path_factory):
    def make(name, path, old, new):
        tmp = tmp_path_factory.mktemp("smoothedges-" + name)
        text = (ROOT / path).read_text()
        assert text.count(old) == 1, name
        changed = tmp / Path(path).name
        changed.write_text(text.replace(old, new))
        include = None
        if path == SHADER:      # the shader's header made again, and the presenter compiled with it
            glslang = sp.sdk_include().parent / "bin/glslang"
            subprocess.run([str(glslang), "-V", "--quiet", "--vn", "shrink_frag_spv", "-o", str(tmp / "shrink_frag.spv.h"), str(changed)], check=True)
            changed = tmp / "present.c"
            changed.write_text((ROOT / PRESENT).read_text())
            include = tmp
        p = build(tmp / "mutant", [changed], include)
        assert p.returncode == 0, p.stderr
        return tmp / "mutant"
    return make


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_planted_fault_fails(mutant, name, capsys):
    path, old, new, case, says = MUTANTS[name]
    p = run(mutant(name, path, old, new), *case, check=False)
    assert p.returncode != 0 and "smoothedges: PASS" not in p.stdout, p.stdout[-2000:]
    fail = [line for line in p.stdout.splitlines() if line.startswith("FAIL ")]
    assert fail and (says is None or says in fail[0]), p.stdout[-2000:] + p.stderr[-2000:]
    with capsys.disabled():
        print(f"\nplanted fault {name} ({' '.join(map(str, case))}): exit status {p.returncode}: {fail[0][:300]}")


@pytest.mark.skipif(not VALIDATION, reason="needs the validation layer (MML_VK_VALIDATION=1)")
@pytest.mark.parametrize("name", sorted(BARRIERS))
def test_the_validation_layer_sees_a_missing_barrier(mutant, name, capsys):
    change, orders = BARRIERS[name]
    p = run(mutant(name, *change), "random", *orders, check=False, validation=True)
    said = [ln for ln in (p.stdout + p.stderr).splitlines() if LAYER.search(ln)]
    assert said, (p.stdout + p.stderr)[-3000:]
    with capsys.disabled():
        print(f"\nplanted fault {name} (random {orders[0]} {orders[1]}): {said[0][:300]}")


def test_a_run_off_the_card_is_refused(tmp_path, monkeypatch):
    """In a card run, every Vulkan run (including planted faults) must name the card; only pure-CPU `ties` needs no device."""
    monkeypatch.setenv(sp.gpu_run.CARD, "Some Card")
    monkeypatch.setenv(sp.gpu_run.SCREEN, ":0")
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(sp.gpu_run.LEDGER, str(ledger))
    fake = tmp_path / "program"

    def write(stderr, stdout="smoothedges: PASS\n", code=0):
        fake.write_text(f"#!/bin/sh\nprintf %s {shlex.quote(stderr)} >&2\nprintf %s {shlex.quote(stdout)}\nexit {code}\n")
        fake.chmod(0o755)

    write("pc_game: video=x11 renderer=vulkan (Some Card)\n")
    assert run(fake, "flat", 1).returncode == 0
    write("pc_game: video=x11 renderer=vulkan (Some Card)\n", "FAIL planted\n", 1)
    assert run(fake, "flat", 1, check=False).returncode == 1
    write("", "ties: 8 quads as worked out\nsmoothedges: PASS\n", 0)
    assert run(fake, "ties").returncode == 0
    assert sp.gpu_run.verdict(ledger, 0)[0] == 0

    for case, check, stderr, stdout, code, match in [
        (("flat", 1), True, "pc_game: video=x11 renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n", "smoothedges: PASS\n", 0, "draws on llvmpipe"),
        (("flat", 1), True, "", "smoothedges: PASS\n", 0, "no device that can be read"),
        (("flat", 1), True, "pc_game: video=x11 renderer=software startup=1ms\n", "smoothedges: PASS\n", 0, "fell back to software/original"),
        (("flat", 1), False, "pc_game: video=x11 renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n", "FAIL planted\n", 1, "draws on llvmpipe"),
        (("flat", 1), False, "", "FAIL planted\n", 1, "no device that can be read"),
        (("flat", 1), False, "pc_game: video=x11 renderer=software startup=1ms\n", "FAIL planted\n", 1, "fell back to software/original"),
        (("flat", 1), True, "pc_game: video=x11 renderer=vulkan (Some Card)\npc_game: Vulkan: lost; started again on llvmpipe\n", "smoothedges: PASS\n", 0, "draws on llvmpipe"),
        (("ties",), True, "pc_game: video=x11 renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n", "smoothedges: PASS\n", 0, "draws on llvmpipe"),
    ]:
        write(stderr, stdout, code)
        with pytest.raises(sp.gpu_run.CardError, match=match):
            run(fake, *case, check=check)
    assert "8 not on the card" in sp.gpu_run.verdict(ledger, 0)[1]
