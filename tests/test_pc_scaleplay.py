"""The Vulkan renderer's scale in play (docs/design-2.0/scale-play.md) on synthetic input: tests/pc_scaleplay.c through the sink
switch, the game's window code and the Vulkan presenter on SDL's offscreen video driver.

`make pc-vk-scaleplay-test` builds with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one); it
sets MML_VK_TEST=1. Without it everything here is skipped: there is no scale without Vulkan. No display, no game data. The
game's own replays at each scale: tools/pc/scale_play.py."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
SDL = ROOT / "build/pc/sdl3/install"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-scaleplay-test")

# the `change` case: SHARDS runs of SEEDS seeds each (20 random changes of scale in all)
SHARDS, SEEDS = 4, 5


def sdk_include():
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import vk_sdk
    return Path(vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)) / "include"


def build(out, sources=()):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                           "-isystem", str(sdk_include()), "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk",
                           "-Isrc/pc/game", "-Ibuild/pc/vk", "tests/pc_scaleplay.c", *map(str, sources), "build/pc/libpcsdl.a", "build/pc/libpcrt.a",
                           *flags, "-lm", "-o", str(out)], cwd=ROOT, env=env, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("scaleplay") / "pc_scaleplay"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def run(program, *case, check=True):
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE", "SDL_VULKAN_LIBRARY")}
    env.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_FRAMEBUFFER_ACCELERATION="0")
    p = subprocess.run([str(program), *map(str, case)], env=env, capture_output=True, text=True, timeout=3000)
    if check:
        assert p.returncode == 0 and "scaleplay: PASS" in p.stdout, p.stdout[-3000:] + p.stderr[-3000:]
    return p


def quiet(p):
    """No renderer and no presenter stopped, started again or could not start."""
    return not re.search(r"stopped|cannot start|started again|does not fit", p.stderr)


@pytest.mark.parametrize("scale", [1, 2, 3, 4, 8])
def test_the_window_shows_the_scaled_image(program, scale):
    p = run(program, "shown", scale)
    m = re.search(r"shown: scale (\d+), (\d+) pictures, (\d+) window pixels compared, (\d+) equal to the picture from memory", p.stdout)
    # 3 fits x 2 filters x 6 window sizes; the six sizes' pixels, counted here from the sizes themselves
    pixels = 6 * (320 * 240 + 640 * 480 + 641 * 481 + 1000 * 333 + 300 * 700 + 1280 * 960)
    assert m and [int(g) for g in m.groups()] == [scale, 36, pixels, 36 if scale == 1 else 0], p.stdout
    assert quiet(p), p.stderr


def test_the_overlay_is_the_same_at_every_scale(program):
    p = run(program, "overlay")
    m = re.search(r"overlay: (\d+) windows equal to the byte, the card changed \d+ bytes, largest difference from SDL's drawing (\d+) of 255, "
                  r"(\d+) inside a message window \((\d+) pixels compared, (\d+) of them inside a message window, (\d+) left out, "
                  r"(\d+) windows where SDL is a pixel further on\)", p.stdout)
    assert m, p.stdout
    windows, worst, worst_in, compared, loose, left_out, moved = map(int, m.groups())
    assert windows == 3 * 4 * 3 and worst <= 3 and worst_in <= 5, p.stdout      # 3 fits x 4 window sizes x 3 scales
    # The wider limit (5: a graphics device's blend against the game's 5-bit sum) is for the inside of the card's one message
    # window only. By the card's numbers and not by the program: the window is 0.55 x 0.2 of the picture's height, so its inside
    # is never more than that, in the twelve pictures' heights (4:3, whole multiples, stretched; four window sizes each), and
    # most of it is there.
    heights = [480, 960, 333, 225, 480, 960, 240, 240, 480, 960, 333, 700]
    most = sum((55 * h + 99) // 100 * ((20 * h + 99) // 100) for h in heights)
    assert most // 2 < loose <= most, (loose, most, p.stdout)
    # What may be left out of the comparison with SDL's drawing, by the sizes and not by the program: the picture is centred on
    # a half pixel in two of the twelve windows. 4:3 in 300 x 700: 300 x 225 from line 237.5; whole multiples in 1000 x 333:
    # 320 x 240 from line 46.5. There the ring around the picture (two pixels thick, inside the window) and the one window line
    # without a partner are not compared.
    total = 3 * (640 * 480 + 1280 * 960 + 1000 * 333 + 300 * 700)
    ring_a = 300 * 227 - 298 * 223      # the picture is as wide as the window: no ring pixel beside it
    ring_b = 322 * 242 - 318 * 238
    assert moved == 2 and left_out == ring_a + 300 + ring_b + 1000 and compared == total - left_out, p.stdout
    assert quiet(p), p.stderr


def test_a_change_shows_the_old_picture_enlarged(program):
    p = run(program, "edge")
    assert "edge: 5 changes" in p.stdout and quiet(p), p.stdout + p.stderr


@pytest.mark.parametrize("shard", range(SHARDS))
def test_a_change_against_the_scale_from_the_start(program, shard):
    p = run(program, "change", shard * SEEDS, SEEDS)
    assert len(re.findall(r"^change: seed \d+ scale \d to \d after frame \d: VRAM equal", p.stdout, re.M)) == SEEDS, p.stdout
    assert quiet(p), p.stderr


@pytest.mark.parametrize("mode", ["once", "from"])
def test_a_failed_allocation_at_each_allocation(program, mode):
    p = run(program, "alloc", mode)
    total = int(re.search(r"alloc: (\d+) allocations in the play without a failure", p.stdout).group(1))
    rows = re.findall(r"^alloc: allocation (\d+) (?:only|and all later) refused \((\d+) refusals\): (.*)$", p.stdout, re.M)
    assert [int(r[0]) for r in rows] == list(range(total)) and total >= 8, p.stdout
    assert all(int(r[1]) >= 1 for r in rows), p.stdout
    if mode == "once":      # one refusal can cost a scale or the presenter's picture, never more than one fall back
        assert all(int(re.search(r"(\d+) fallback", r[2]).group(1)) <= 1 for r in rows), p.stdout
    # what the player is told: every fall back to the original renderer has its line, and only those
    fallbacks = sum(int(re.search(r"(\d+) fallback", r[2]).group(1)) for r in rows)
    assert p.stderr.count("; using the original renderer") == fallbacks, p.stderr[-3000:]


def test_the_largest_scale_that_fits(program):
    p = run(program, "limit")
    m = re.search(r"limit: scale 8 asked, scale 3 in force; (\d+) allocations refused, the smallest of (\d+) bytes; the largest given (\d+) bytes "
                  r"\(limit (\d+)\)", p.stdout)
    assert m, p.stdout
    refused, smallest, largest, limit = map(int, m.groups())
    # by the sizes: an image of scale 4 (1024*4 x 512*4 x 4 bytes) is the smallest thing over the limit, one of scale 3 fits
    assert limit == 1024 * 3 * 512 * 3 * 4 + (1 << 20) and smallest >= 1024 * 4 * 512 * 4 * 4 and 1024 * 3 * 512 * 3 * 4 <= largest <= limit
    assert refused >= 5      # scales 8, 7, 6, 5 and 4 each met a refusal
    assert "stopped" not in p.stderr, p.stderr


def test_the_presenter_lost(program):
    p = run(program, "lost")
    assert p.stderr.count("started again on") == 1 and p.stderr.count("pc_game: Vulkan stopped: ") == 1, p.stderr
    assert "using the standard renderer" in p.stderr and "using the original renderer" not in p.stderr, p.stderr


def test_triangles_that_wait_are_in_the_picture(program):
    assert "waiting: the triangle is in the window" in run(program, "waiting").stdout


def test_the_switch_rules(program):
    run(program, "rules")


# ---- planted faults: each must make its case fail ---------------------------------------------------------------------------

# where a change of scale or of device writes VRAM back (gpu_vk.c, rebuild), and one line of it lost under a condition
REBUILD = "            write_region(0, 0, VRAM_W, VRAM_H, words, VRAM_W);\n            tex_sync();\n            submit_wait();\n            if (!g.failed) {"
LOSE = "            if (%s) {\n                memset(words + 50 * VRAM_W, 0, 320 * sizeof(words[0]));\n            }\n"

# name: (file, the text, what replaces it, the case that must fail, a part of what it prints: None for a crash)
MUTANTS = {
    # the display area's corner not scaled: the wrong part of the image is shown from the second picture on (page 1)
    "area-not-scaled": ("src/pc/gpu/vk/present.c", "    push.picture[1] = (s32)(y * scale);", "    push.picture[1] = (s32)y;", ("shown", 2), "the picture's sample"),
    # the picture placed by its size in samples instead of the original size: too large in every fit
    "placed-by-samples": ("src/pc/gpu/vk/present.c", "    p->direct = scale;\n    p->log_w = w;\n    p->log_h = h;",
                          "    p->direct = scale;\n    p->log_w = w * scale;\n    p->log_h = h * scale;", ("shown", 2), "scale 2 fit"),
    # the picture from memory a bit off: only the comparison at scale 1 with the direct picture sees it
    "memory-picture-off": ("src/pc/gpu/vk/present.c", "        p->map[i].b = in[i].b;", "        p->map[i].b = in[i].b ^ 1;", ("shown", 1),
                           "differs from the picture from memory"),
    # no overlay drawn by the presenter
    "no-overlay": ("src/pc/gpu/vk/present.c", "void vkpresent_overlay(VkPresent *p, const PcOverlay *overlay) {\n    p->overlay = overlay;",
                   "void vkpresent_overlay(VkPresent *p, const PcOverlay *overlay) {\n    p->overlay = NULL;\n    (void)overlay;", ("overlay",),
                   "the card changed"),
    # A change of scale that loses one line of what was drawn: line 50 of the first page goes back black. (A line of a page,
    # not a part of the image left unwritten: what an unwritten part holds is the driver's, and a run that starts with its
    # scale would then differ from the first frame on, before the change that is being judged.)
    "change-loses-vram": ("src/pc/gpu/vk/gpu_vk.c", REBUILD, LOSE % "!move" + REBUILD, ("edge",), "to 4: VRAM changed"),
    # the same fault against the run that had its scale from the start
    "change-loses-vram-seeded": ("src/pc/gpu/vk/gpu_vk.c", REBUILD, LOSE % "!move" + REBUILD, ("change", 0, 2), "the change lost VRAM"),
    # the same line lost when the renderer moves onto the window's device
    "move-loses-vram": ("src/pc/gpu/vk/gpu_vk.c", REBUILD, LOSE % "move" + REBUILD, ("edge",), "the picture's way to the window lost VRAM"),
    # and when it moves back to a device of its own (the presenter lost its device, or went)
    "move-back-loses-vram": ("src/pc/gpu/vk/gpu_vk.c", REBUILD, LOSE % "move && onto == NULL" + REBUILD, ("lost",), "VRAM changed"),
    # the inside of a message window mixed with a colour 12 of 255 off: 6 of 255 in the window, one more than a blend may differ
    "inside-off": ("src/pc/gpu/vk/present.c", "            overlay_quad(p, p->mix_pipeline, s->set, &to, &in.added, 128);",
                   "            in.added.g = (u8)(in.added.g + 12);\n            overlay_quad(p, p->mix_pipeline, s->set, &to, &in.added, 128);", ("overlay",),
                   "the card differs from SDL's drawing"),
    # no lower scale tried when the memory is refused: the first refusal ends the change
    "no-lower-scale": ("src/pc/gpu/vk/gpu_vk.c", "    for (n = scale; n >= 1; n--) {\n        g.failed = 0;", "    for (n = scale; n >= 1; n = 0) {\n        g.failed = 0;",
                       ("limit",), "scale 8 on a small device"),
    # the same fault under a single refusal: the renderer is given up where a lower scale would have done
    "no-lower-scale-alloc": ("src/pc/gpu/vk/gpu_vk.c", "    for (n = scale; n >= 1; n--) {\n        g.failed = 0;", "    for (n = scale; n >= 1; n = 0) {\n        g.failed = 0;",
                             ("alloc", "once"), "one refused allocation cost the renderer"),
    # the shadow mode takes a scale
    "shadow-takes-a-scale": ("src/pc/gpu/gpu_select.c", "    if (s.mode == GPU_SELECT_SHADOW && scale > 1) {", "    if (0 && s.mode == GPU_SELECT_SHADOW && scale > 1) {",
                             ("rules",), "shadow and scale 2"),
    # the presenter closes its device under the renderer
    "device-closed-under-the-renderer": ("src/pc/gpu/vk/present.c", "        (void)gpu_vk_move(NULL, why, sizeof(why));", "        (void)why;", ("lost",), None),
}


# Faults no pixel of a software driver shows: only the Khronos validation layer does (MML_VK_LAYER, below). Same form, but for
# the last entry: the case and the check the layer names in its message.
LAYER_MUTANTS = {
    # After a change of scale the new images are taken for ones already in the old images' layouts.
    "layouts-kept": ("src/pc/gpu/vk/gpu_vk.c", "    memset(g.layouts, 0, sizeof(g.layouts));\n", "", ("edge",)),
    # The presenter samples the image in whatever layout the last drawing left it.
    "picture-left-as-drawn": ("src/pc/gpu/vk/gpu_vk.c", "        prepare_images(SAMPLE, 0, 0, 0);\n", "", ("shown", 2)),
    # What waits is drawn after the layout was looked at.
    "layout-before-the-waiting": ("src/pc/gpu/vk/gpu_vk.c", "    batch_emit();       /* first:", "    /* first:", ("waiting",)),
    # The presenter's descriptor kept over a change: it names the view of an image that is gone.
    "old-view-kept": ("src/pc/gpu/vk/present.c", "    if (p->vram_made != made) {", "    if (p->vram_made == 0) {", ("edge",)),
}


@pytest.fixture(scope="module")
def mutant(tmp_path_factory):
    built = {}

    def make(name):
        if name not in built:
            path, old, new = {**MUTANTS, **LAYER_MUTANTS}[name][:3]
            tmp = tmp_path_factory.mktemp("scaleplay-" + name)
            text = (ROOT / path).read_text()
            assert text.count(old) == 1, name
            (tmp / Path(path).name).write_text(text.replace(old, new))
            p = build(tmp / "pc_scaleplay_mutant", [tmp / Path(path).name])      # its objects come before the library's
            assert p.returncode == 0, p.stderr
            built[name] = tmp / "pc_scaleplay_mutant"
        return built[name]
    return make


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_planted_fault_fails(mutant, name, capsys):
    case, says = MUTANTS[name][3:]
    p = run(mutant(name), *case, check=False)
    assert p.returncode != 0 and "scaleplay: PASS" not in p.stdout, p.stdout[-2000:]
    fail = [line for line in p.stdout.splitlines() if line.startswith("FAIL ")]
    if says is not None:
        assert fail and says in fail[0], p.stdout[-2000:] + p.stderr[-2000:]
    with capsys.disabled():
        print(f"\nplanted fault {name} ({' '.join(map(str, case))}): exit status {p.returncode}: {fail[0][:300] if fail else p.stderr.strip().splitlines()[-1:]}")


# ---- under the validation layer (make pc-vk-scaleplay-layer) ----------------------------------------------------------------

LAYER = os.environ.get("MML_VK_LAYER")      # the folder tools/pc/vk_layer.sh unpacked the layer into
needs_layer = pytest.mark.skipif(not LAYER, reason="run by make pc-vk-scaleplay-layer")
SAID = re.compile(r"Validation Error|VUID-|SYNC-HAZARD|UNASSIGNED-")


def layer_env(monkeypatch):
    monkeypatch.setenv("VK_LAYER_PATH", f"{LAYER}/usr/share/vulkan/explicit_layer.d")
    monkeypatch.setenv("LD_LIBRARY_PATH", f"{LAYER}/usr/lib/x86_64-linux-gnu:" + os.environ.get("LD_LIBRARY_PATH", ""))
    monkeypatch.setenv("VK_INSTANCE_LAYERS", "VK_LAYER_KHRONOS_validation")
    monkeypatch.setenv("VK_LAYER_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT")


def said(p):
    return [ln for ln in (p.stdout + p.stderr).splitlines() if SAID.search(ln)]


@needs_layer
@pytest.mark.parametrize("case", [("shown", 1), ("shown", 2), ("edge",), ("change", 0, 2), ("waiting",), ("lost",), ("overlay",)], ids=lambda c: "-".join(map(str, c)))
def test_the_layer_has_nothing_to_say(program, monkeypatch, case):
    layer_env(monkeypatch)
    assert said(run(program, *case)) == []


@needs_layer
@pytest.mark.parametrize("name", sorted(LAYER_MUTANTS))
def test_the_layer_names_a_planted_fault(mutant, monkeypatch, capsys, name):
    """It also shows that the layer was loaded at all in the runs above."""
    layer_env(monkeypatch)
    lines = said(run(mutant(name), *LAYER_MUTANTS[name][3], check=False))
    assert lines, name
    with capsys.disabled():
        print(f"\nplanted fault {name}: {len(lines)} lines, the first: {lines[0][:330]}")
