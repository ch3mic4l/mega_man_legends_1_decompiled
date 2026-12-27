"""The Vulkan renderer's scale in play (docs/design-2.0/scale-play.md) on synthetic input: tests/pc_scaleplay.c through the sink
switch, the game's window code and the Vulkan presenter on SDL's offscreen video driver.

`make pc-vk-scaleplay-test` builds with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one); it
sets MML_VK_TEST=1. Without it everything here is skipped: there is no scale without Vulkan. No display, no game data. In a
card run (`tools/pc/gpu_run.py --window-manager`) the program's window is on the hidden screen instead. The
game's own replays at each scale: tools/pc/scale_play.py."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import gpu_run  # noqa: E402
SDL = ROOT / "build/pc/sdl3/install"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-scaleplay-test")

# the `change` case: SHARDS runs of SEEDS seeds each (20 random changes of scale in all)
SHARDS, SEEDS = 4, 5


def sdk_include():
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import vk_sdk
    return Path(vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)) / "include"


def build(out, sources=(), extra=()):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                           "-isystem", str(sdk_include()), "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk",
                           "-Isrc/pc/game", "-Ibuild/pc/vk", "tests/pc_scaleplay.c", *extra, *map(str, sources), "build/pc/libpcsdl.a", "build/pc/libpcrt.a",
                           *flags, "-lm", "-o", str(out)], cwd=ROOT, env=env, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("scaleplay") / "pc_scaleplay"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


# under the address sanitizer: the test, the switch, the renderer, the presenter and its window code (SDL and the driver are not built
# so: freed memory is filled for them, so that neither can go on with a handle that is gone)
SANITIZED = [ROOT / p for p in ("src/pc/gpu/gpu_select.c", "src/pc/gpu/vk/gpu_vk.c", "src/pc/gpu/vk/present.c", "src/pc/gpu/vk/vk_device.c",
                                "src/pc/gpu/vk/vk_backend.c", "src/pc/sdl/video_vk.c")]
SAN = ("-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer", "-U_FORTIFY_SOURCE")
SAN_OPTIONS = "detect_leaks=0:max_free_fill_size=1048576:free_fill_byte=221"


@pytest.fixture(scope="module")
def sanitized(tmp_path_factory):
    out = tmp_path_factory.mktemp("scaleplay-san") / "pc_scaleplay_san"
    p = build(out, SANITIZED, SAN)
    assert p.returncode == 0, p.stderr
    return out


def run(program, *case, check=True, timeout=3000):
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE", "SDL_VULKAN_LIBRARY")}
    env.update(**gpu_run.program_screen(), SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_FRAMEBUFFER_ACCELERATION="0", ASAN_OPTIONS=SAN_OPTIONS)
    p = subprocess.run([str(program), *map(str, case)], env=env, capture_output=True, text=True, timeout=timeout)
    if check:
        assert p.returncode == 0 and "scaleplay: PASS" in p.stdout, p.stdout[-3000:] + p.stderr[-3000:]
    if check or "renderer=" in p.stderr:    # a planted fault may end the program before it names a device
        what = f"scaleplay {' '.join(map(str, case))}"
        if gpu_run.CARD in os.environ and "renderer=" in p.stderr and "renderer=vulkan (" not in p.stderr:
            gpu_run.note(what, ["fell back to software/original without drawing on the card"], os.environ)
            raise gpu_run.CardError(f"{what}: fell back to software/original without drawing on the card")
        gpu_run.check_program(p.stderr, what)
    return p


def test_letters(program):
    run(program, "letters")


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


OPENING_SEEDS = 6


@pytest.mark.parametrize("scale", [2, 4])
def test_the_first_pictures_after_the_film(program, scale):
    """The game's first own pictures do not depend on when the renderer came to the window's device, and are drawn at the scale."""
    p = run(program, "opening", scale, 0, OPENING_SEEDS)
    m = re.search(r"^opening: scale (\d+), (\d+) seeds, (\d+) pairs of pictures equal, at least (\d+) original pixels with finer detail in each$", p.stdout, re.M)
    # 5 pictures of the game a play, one play against three others
    assert m and [int(g) for g in m.groups()[:3]] == [scale, OPENING_SEEDS, OPENING_SEEDS * 5 * 3] and int(m.group(4)) > 0, p.stdout
    assert quiet(p), p.stderr


def test_the_first_pictures_need_finer_detail(program):
    """At the original size no picture can show a late move: the case refuses to compare there."""
    assert "nothing finer than an original pixel" in caught(program, ("opening", 1, 0, 1), "scale 1 seed 0 picture 0")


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


# Orders of failure, close, restart, resize and fall back (the letters: tests/pc_scaleplay.c, case_order). Each: the letters, the
# window devices that must have closed after the renderer failed on them, the fall backs. Both by the order itself, not by a run.
ORDERS = {
    # the device goes in the renderer's own submit for the picture; the presenter fails on it next, starts again, and only then
    # does the switch look at the renderer
    "restarted": ("fosfd0sfsfs", 1, 1),
    # the same, noticed at the wait for the submit
    "restarted-wait": ("fosft0sfsfs", 1, 1),
    # the presenter cannot start again: SDL's renderer goes on
    "given-up": ("fosfd0Osfsfs", 1, 1),
    # the renderer's submit alone fails: the presenter is well, and its window closes, or it starts anew with other settings
    "closed": ("fosfx0scfofs", 1, 1),
    "settings": ("fosfx0spfsfs", 1, 1),
    "resized-closed": ("fosfx0sr1cf", 1, 1),
    # the presenter's submit is the one that fails; the renderer finds the device gone on its way out
    "presenter-first": ("fosfd1sfsfs", 1, 1),
    # the switch falls back while the presenter lives, which is then resized, restarted and closed
    "fallback-first": ("fosfx0sfr1spsPsfsc", 0, 1),
    # the failure is met in the middle of the game's drawing
    "in-a-frame": ("fosx0fscfofs", 0, 1),
    # a change of scale is what meets the failure
    "scale-change": ("fosfx0z2sr2scf", 0, 1),
    # the renderer's way onto the window's device: its own device fails, the window's fails
    "on-the-way-out": ("fod0sfscf", 0, 1),
    "on-the-way-in": ("fod1sfsfs", 1, 1),
    # and the Vulkan renderer chosen again after it all, in a new window
    "chosen-again": ("fosfd0sfsvfsz4fscofs", 1, 1),
}
ORDER_LINE = re.compile(r"^order: (\S+) scale (\d): (\d+) frames as the original renderer's, (\d+) windows compared, (\d+) losses, (\d+) fallbacks, "
                        r"(\d+) window devices closed after the renderer failed there, (\d+) devices$", re.M)


def check_order(p, name, scale):
    ops, closed, fallbacks = ORDERS[name]
    m = ORDER_LINE.search(p.stdout)
    assert m and m.group(1) == ops and int(m.group(2)) == scale, p.stdout
    assert int(m.group(3)) == ops.count("f") and int(m.group(4)) >= 1, p.stdout
    assert [int(m.group(i)) for i in (5, 6, 7)] == [1, fallbacks, closed], p.stdout
    assert p.stderr.count("; using the original renderer") == fallbacks, p.stderr


def check_orders(p, count):
    rows = ORDER_LINE.findall(p.stdout)
    assert len(rows) == count and all(int(r[2]) == r[0].count("f") for r in rows), p.stdout
    # the random plays must have met what they are for
    assert sum(int(r[4]) for r in rows) >= count // 2 and sum(int(r[6]) for r in rows) >= 1, p.stdout


@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("name", sorted(ORDERS))
def test_a_failure_in_every_order(sanitized, name, scale):
    check_order(run(sanitized, "order", ORDERS[name][0], scale), name, scale)


ORDER_SHARDS, ORDER_SEEDS = 3, 20


@pytest.mark.parametrize("shard", range(ORDER_SHARDS))
def test_failures_in_random_orders(sanitized, shard):
    check_orders(run(sanitized, "orders", shard * ORDER_SEEDS, ORDER_SEEDS), ORDER_SEEDS)


def test_triangles_that_wait_are_in_the_picture(program):
    assert "waiting: the triangle is in the window" in run(program, "waiting").stdout


def test_no_text_layer_of_the_game_lies_over_a_picture_in_between(program):
    run(program, "between-text")


@pytest.mark.parametrize("scale", [1, 2, 4])
def test_the_window_shows_the_in_between_picture_asked_for(program, scale):
    p = run(program, "between", scale)
    m = re.search(r"between: scale \d, (\d+) pictures asked for, (\d+) of them in between, (\d) times full screen, (\d+) window pixels compared, (\d+) "
                  r"allocations refused", p.stdout)
    # 18 frames of 1 to 3 pictures: 6 x (3 + 6 + 9) asks, each compared over the whole window (320 x 240 the smallest)
    assert m and int(m[1]) == 6 * 18 and int(m[2]) > 40 and int(m[3]) == 3 and int(m[4]) > 6 * 18 * 320 * 240, p.stdout
    assert quiet(p), p.stderr


def test_the_switch_rules(program):
    p = run(program, "rules")
    assert quiet(p), p.stderr


def test_the_switch_rules_refuses_mid_frame_card_loss(tmp_path, monkeypatch):
    """A card lost during the rules case's one drawn frame still passes run(); quiet() must refuse it."""
    card = os.environ.get(gpu_run.CARD, "NVIDIA GeForce RTX 5080")
    monkeypatch.setenv(gpu_run.CARD, card)
    monkeypatch.setenv(gpu_run.SCREEN, ":0")
    monkeypatch.setenv(gpu_run.LEDGER, str(tmp_path / "ledger"))
    replay = tmp_path / "replay"

    def write(stderr):
        replay.write_text(f"#!/bin/sh\necho 'scaleplay: PASS'\nprintf %s {shlex.quote(stderr)} >&2\n")
        replay.chmod(0o755)
        return replay

    good = (
        f"scaleplay: renderer=vulkan ({card})\n"
        "gpu_select: renderer=original frames=1 commands=10 fallbacks=0\n"
    )
    test_the_switch_rules(write(good))

    lost = (
        f"scaleplay: renderer=vulkan ({card})\n"
        "pc_game: Vulkan stopped: device lost; using the original renderer\n"
        "gpu_select: renderer=original frames=1 commands=10 fallbacks=1\n"
    )
    with pytest.raises(AssertionError, match="Vulkan stopped"):
        test_the_switch_rules(write(lost))


def one_memory_type_only():
    """The `memory` case stands the lists of other devices on the CPU driver's one memory type; a card has its own list."""
    if gpu_run.CARD in os.environ:
        pytest.skip("the case needs the CPU driver's one memory type")


def test_what_is_read_back_lies_in_cached_memory(program):
    one_memory_type_only()
    p = run(program, "memory")
    seen = re.findall(r"memory: (with a cached type|without one): read back from uncached (\d+), cached (\d+);", p.stdout)
    assert [s[0] for s in seen] == ["with a cached type", "without one"], p.stdout
    assert int(seen[0][1]) == 0 < int(seen[0][2]) and int(seen[1][2]) == 0 < int(seen[1][1]), p.stdout
    assert quiet(p), p.stderr


# ---- planted faults: each must make its case fail ---------------------------------------------------------------------------

# where a change of scale or of device writes VRAM back (gpu_vk.c, rebuild), and one line of it lost under a condition
REBUILD = "            write_region(0, 0, VRAM_W, VRAM_H, words, VRAM_W);\n            tex_sync();\n            submit_wait();\n            if (!g.failed) {"
LOSE = "            if (%s) {\n                memset(words + 50 * VRAM_W, 0, 320 * sizeof(words[0]));\n            }\n"

LATE_MOVE = "    bring_renderer(p);\n"

# name: (file, the text, what replaces it, the case that must fail, a part of what it prints: None for a crash)
MUTANTS = {
    # 60 FPS: another step's picture, the live picture in place of the step, a set drawn into twice, a copy left out
    "another-step": ("src/pc/gpu/vk/gpu_vk.c", "    Set *set = &between.set[between.first + step - 1];", "    Set *set = &between.set[between.first];", ("between", 2), "the picture's sample"),
    "step-not-asked": ("src/pc/gpu/vk/present.c", "gpu_vk_between_picture(step, &view, &scale, &made) ? step : 0;", "0 ? step : 0;", ("between", 2), "asked, 0 shown"),
    "one-number-for-all": ("src/pc/gpu/vk/gpu_vk.c", "    a->made = 1u << 31 | ++alternates_made;", "    a->made = 1u << 31 | !!++alternates_made;", ("between", 2), "the picture's sample"),
    "no-room-is-a-failure": ("src/pc/gpu/vk/gpu_vk.c", "        g.failed = 0;\n        g.error[0] = '\\0';\n        submit_wait();", "        submit_wait();", ("between", 2), "the renderer is lost"),
    "layers-over-a-step": ("src/pc/gpu/vk/present.c", "p->split = p->between == 0 && ", "p->split = ", ("between-text",), "lie over the one in between"),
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
    # the move left to the game's first own picture, as before m7-speed4x20a: what was drawn before it is enlarged original pixels
    "late-move": ("src/pc/gpu/vk/present.c", LATE_MOVE + "    if (!make_picture(p, w, h)", "    if (!make_picture(p, w, h)", ("opening", 2, 0, 1),
                  "a move with the first film picture and with a game picture before the film"),
    "late-move-4": ("src/pc/gpu/vk/present.c", LATE_MOVE + "    if (!make_picture(p, w, h)", "    if (!make_picture(p, w, h)", ("opening", 4, 1, 1),
                    "a move with the first film picture and with a game picture before the film"),
    # the window shows the wrong part of the image, alike in every play that has one: only the renderer that never moved shows it
    "window-wrong-alike": ("src/pc/gpu/vk/present.c", "    push.picture[1] = (s32)(y * scale);", "    push.picture[1] = (s32)y;", ("opening", 2, 0, 1),
                           "and never (no window)"),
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
    # VRAM read back from uncached memory, as before m7-vkread20a: a tenth of the speed on NVIDIA's cards
    "vram-uncached": ("src/pc/gpu/vk/gpu_vk.c", "(usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0));", "0));", ("memory",), "in the wrong memory"),
    # the same for the window's picture
    "picture-uncached": ("src/pc/gpu/vk/present.c", "(usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0), mem)", "0), mem)", ("memory",), "in the wrong memory"),
    # no second choice on a device without cached memory
    "no-uncached-choice": ("src/pc/gpu/vk/vk_device.c", "    return read && vkdev_memory_type(dev, type_bits, cached) >= 0 ? cached : mapped;",
                           "    (void)dev; (void)type_bits;\n    return read ? cached : mapped;", ("memory",), "start refused"),
    # the presenter closes its device under the renderer
    "device-closed-under-the-renderer": ("src/pc/gpu/vk/present.c", "        (void)gpu_vk_move(NULL, why, sizeof(why));", "        (void)why;", ("lost",), None),
    # the presenter asks whether the renderer is well on its device, not whether it is there: a failed one stays on a closed device
    "failed-renderer-left-behind": ("src/pc/gpu/vk/present.c", "    if (gpu_vk_borrows(&p->dev)) {", "    if (gpu_vk_on(&p->dev)) {",
                                    ("order", "fosfd0sfsfs", 1), "a device is closed with"),
    # a failed renderer is asked to leave and does not
    "failed-renderer-stays": ("src/pc/gpu/vk/gpu_vk.c", "        if (move) {     /* the owner is about to close its device */\n            leave_borrowed();\n        }\n",
                              "", ("order", "fosfx0scf", 1), "a device is closed with"),
    # it leaves with its objects and keeps the device's handle: closed a second time by the fall back
    "device-kept-after-leaving": ("src/pc/gpu/vk/gpu_vk.c", "        objects_drop();\n        memset(&g.dev, 0, sizeof(g.dev));\n        g.borrowed = 0;\n    }\n}",
                                  "        objects_drop();\n        g.borrowed = 0;\n    }\n}", ("order", "fosfx0scf", 1), "on a device that is closed"),
    # the fall back without what was drawn since the last picture
    "fallback-loses-a-frame": ("src/pc/gpu/gpu_select.c", "    while (i < s.j_used) {\n        u32 head", "    while (0 && i < s.j_used) {\n        u32 head",
                               ("order", "fosx0fscf", 1), "VRAM is not the original renderer's"),
    # the window after the failure
    "window-after-a-failure": ("src/pc/gpu/vk/present.c", "        p->map[i].b = in[i].b;", "        p->map[i].b = in[i].b ^ 255;", ("order", "fosfx0scfofs", 1),
                               "the picture's sample"),
}


# Faults no pixel of a software driver shows: only the Khronos validation layer does (MML_VK_LAYER, below). Same form, but for
# the last entry: the case and the check the layer names in its message.
LAYER_MUTANTS = {
    # After a change of scale the new images are taken for ones already in the old images' layouts.
    "layouts-kept": ("src/pc/gpu/vk/gpu_vk.c", "    memset(g.layouts, 0, sizeof(g.layouts));\n", "", ("edge",)),
    # The presenter samples the image in whatever layout the last drawing left it.
    "step-left-as-drawn": ("src/pc/gpu/vk/gpu_vk.c", "    if (g.layouts[0] != SAMPLE) prepare_images(SAMPLE, 0, 0, 0);\n", "", ("between", 2)),
    # The presenter samples the image in whatever layout the last drawing left it. (The same call for the ink's image stands above it.)
    "picture-left-as-drawn": ("src/pc/gpu/vk/gpu_vk.c", "the next use here takes it back from there */\n        prepare_images(SAMPLE, 0, 0, 0);\n",
                              "the next use here takes it back from there */\n", ("shown", 2)),
    # What waits is drawn after the layout was looked at.
    "layout-before-the-waiting": ("src/pc/gpu/vk/gpu_vk.c", "    batch_emit();       /* first:", "    /* first:", ("waiting",)),
    # The presenter's descriptor kept over a change: it names the view of an image that is gone.
    "old-view-kept": ("src/pc/gpu/vk/present.c", "    if (p->vram_made != made) {", "    if (p->vram_made == 0) {", ("edge",)),
    # MUTANTS' failed-renderer-left-behind, as the layer sees it
    "failed-renderer-left-behind-layer": ("src/pc/gpu/vk/present.c", "    if (gpu_vk_borrows(&p->dev)) {", "    if (gpu_vk_on(&p->dev)) {",
                                          ("order", "fosfd0sfsfs", 1)),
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


def caught(program, case, says, timeout=600):
    """How the program with a planted fault failed, as one line. A fault with no message of its own (says None: it leaves the renderer
    on a closed device, and what the driver does then is not defined) may also never end; with a message a hang is an error."""
    try:
        p = run(program, *case, check=False, timeout=timeout if says is None else 3000)
    except subprocess.TimeoutExpired:
        if says is not None:
            raise
        return f"did not end in {timeout} s"
    assert p.returncode != 0 and "scaleplay: PASS" not in p.stdout, p.stdout[-2000:]
    fail = [line for line in p.stdout.splitlines() if line.startswith("FAIL ")]
    if says is not None:
        assert fail and says in fail[0], p.stdout[-2000:] + p.stderr[-2000:]
    return f"exit status {p.returncode}: {fail[0][:300] if fail else p.stderr.strip().splitlines()[-1:]}"


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_planted_fault_fails(mutant, name, capsys):
    case, says = MUTANTS[name][3:]
    if case == ("memory",):
        one_memory_type_only()
    how = caught(mutant(name), case, says)
    with capsys.disabled():
        print(f"\nplanted fault {name} ({' '.join(map(str, case))}): {how}")


def test_change_reports_the_device_before_returning_to_software(program, tmp_path, monkeypatch):
    case = ("change", 0, 2)
    p = run(program, *case)
    # Recorded on the card in 261225-184055-4432c8, both with and without the layer.
    closing = "gpu_select: renderer=original frames=8 commands=184 fallbacks=0"
    assert closing in p.stderr.splitlines(), p.stderr
    reports = [line for line in p.stderr.splitlines() if line.startswith("scaleplay: renderer=")]
    assert len(reports) == 1 and p.stderr.index(reports[0]) < p.stderr.index(closing), p.stderr
    assert quiet(p) and not said(p)
    card = os.environ.get(gpu_run.CARD, "NVIDIA GeForce RTX 5080")
    good = f"scaleplay: renderer=vulkan ({card})"
    if gpu_run.CARD in os.environ:
        assert reports == [good]

    # Replay the actual run through the same guard, changing only device evidence.
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    monkeypatch.setenv(gpu_run.CARD, card)
    monkeypatch.setenv(gpu_run.SCREEN, ":0")
    replay = tmp_path / "replay"

    def judge(stderr):
        replay.write_text(f"#!/bin/sh\nprintf %s {shlex.quote(p.stdout)}\nprintf %s {shlex.quote(stderr)} >&2\n")
        replay.chmod(0o755)
        run(replay, *case)

    old = p.stderr.replace(reports[0] + "\n", "")
    judge(good + "\n" + old)
    assert gpu_run.verdict(ledger, 0)[0] == 0
    for stderr, reason in (
        (old, "fell back to software/original"),
        ("scaleplay: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n" + old, "draws on llvmpipe"),
        ("scaleplay: renderer=vulkan (NVIDIA", "no device that can be read"),
        ("", "no device that can be read"),
        (good + "\nscaleplay: renderer=vulkan (llvmpipe)\n" + old, "draws on llvmpipe"),
    ):
        with pytest.raises(gpu_run.CardError, match=reason):
            judge(stderr)
    assert "5 not on the card" in gpu_run.verdict(ledger, 0)[1]


def test_a_planted_fault_that_ran_on_another_device_is_refused(tmp_path, monkeypatch):
    """In a card run also a program that is meant to fail must have run on the card."""
    monkeypatch.setenv(gpu_run.CARD, "Some Card")
    monkeypatch.setenv(gpu_run.SCREEN, ":0")
    monkeypatch.setenv(gpu_run.LEDGER, str(tmp_path / "ledger"))
    fake = tmp_path / "program"
    for device in ("Some Card", "llvmpipe (LLVM 20.1.2, 256 bits)"):
        fake.write_text(f"#!/bin/sh\necho 'pc_game: video=x11 renderer=vulkan ({device})' >&2\necho 'FAIL planted'\nexit 1\n")
        fake.chmod(0o755)
        if device == "Some Card":
            assert run(fake, "x", check=False).returncode == 1
        else:
            with pytest.raises(gpu_run.CardError, match="draws on llvmpipe"):
                run(fake, "x", check=False)
    fake.write_text("#!/bin/sh\necho 'pc_game: video=x11 renderer=software startup=1ms' >&2\necho 'FAIL planted'\nexit 1\n")
    fake.chmod(0o755)
    with pytest.raises(gpu_run.CardError, match="fell back to software/original"):
        run(fake, "x", check=False)
    assert "2 not on the card" in gpu_run.verdict(tmp_path / "ledger", 0)[1]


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
@pytest.mark.parametrize("case", [("shown", 1), ("shown", 2), ("between", 2), ("edge",), ("change", 0, 2), ("waiting",), ("lost",), ("overlay",)], ids=lambda c: "-".join(map(str, c)))
def test_the_layer_has_nothing_to_say(program, monkeypatch, case):
    layer_env(monkeypatch)
    assert said(run(program, *case)) == []


@needs_layer
@pytest.mark.parametrize("scale", [1, 4])
@pytest.mark.parametrize("name", sorted(ORDERS))
def test_the_layer_has_nothing_to_say_after_a_failure(sanitized, monkeypatch, name, scale):
    layer_env(monkeypatch)
    p = run(sanitized, "order", ORDERS[name][0], scale)
    check_order(p, name, scale)
    assert said(p) == []


@needs_layer
def test_the_layer_has_nothing_to_say_in_random_orders(sanitized, monkeypatch):
    layer_env(monkeypatch)
    p = run(sanitized, "orders", 1000, ORDER_SEEDS)
    check_orders(p, ORDER_SEEDS)
    assert said(p) == []


@needs_layer
@pytest.mark.parametrize("name", sorted(LAYER_MUTANTS))
def test_the_layer_names_a_planted_fault(mutant, monkeypatch, capsys, name):
    """It also shows that the layer was loaded at all in the runs above."""
    layer_env(monkeypatch)
    lines = said(run(mutant(name), *LAYER_MUTANTS[name][3], check=False))
    assert lines, name
    with capsys.disabled():
        print(f"\nplanted fault {name}: {len(lines)} lines, the first: {lines[0][:330]}")


def test_what_counts_as_a_caught_fault(tmp_path, monkeypatch):
    def program(body):
        path = tmp_path / "program"
        path.write_text("#!/bin/sh\n" + body)
        path.chmod(0o755)
        return path

    assert caught(program("exec sleep 60\n"), ("lost",), None, timeout=1) == "did not end in 1 s"
    with pytest.raises(AssertionError):     # a fault nobody noticed
        caught(program("echo scaleplay: PASS\n"), ("lost",), None)
    with pytest.raises(AssertionError):     # it failed for another reason
        caught(program("echo FAIL another; exit 1\n"), ("lost",), "VRAM changed")
    short = run
    monkeypatch.setitem(globals(), "run", lambda *a, timeout, **k: short(*a, timeout=1, **k))
    with pytest.raises(subprocess.TimeoutExpired):      # a fault with a message must say it
        caught(program("exec sleep 60\n"), ("lost",), "VRAM changed")
