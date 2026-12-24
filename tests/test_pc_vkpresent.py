"""The Vulkan presenter (src/pc/gpu/vk/present.c, src/pc/sdl/video_vk.c) through the game's window code on SDL's offscreen driver.

`make pc-vk-present-test` builds with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one); it sets
MML_VK_TEST=1, and then a presenter that does not start is a failure. In an ordinary build the Vulkan cases are skipped and the
two that need none run: the switch off, and the switch on in a build without Vulkan. No display, no game data.
In a card run (`tools/pc/card_run.py --window-manager`) the program runs on the hidden screen instead; the stand-in driver knows no real
screen, so its cases stay offscreen."""
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import card_run  # noqa: E402
SDL = ROOT / "build/pc/sdl3/install"
NEEDED = [SDL / "lib/libSDL3.a", ROOT / "build/pc/libpcsdl.a", ROOT / "build/pc/libpcrt.a"]
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not all(p.exists() for p in NEEDED) and not WITH_VULKAN, reason="built PC libraries required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-present-test")


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return build_program(tmp_path_factory.mktemp("vkpresent") / "vkpresent")


def build_program(out):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime",
                        *(["-DWITH_VULKAN", "-DTEST_FSR_SCALED"] if WITH_VULKAN else []), "tests/pc_vkpresent.c", "build/pc/libpcsdl.a", "build/pc/libpcrt.a", *flags, "-lm", "-o", str(out)],
                       cwd=ROOT, env=env, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return out


def run(program, case, **extra):
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE")}
    env.pop("SDL_VULKAN_LIBRARY", None)
    env.update({**card_run.program_screen(), "SDL_AUDIO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
                "SDL_FRAMEBUFFER_ACCELERATION": "0", **extra})     # no GPU renderer of SDL's own behind the software one: it would use the stand-in
    p = subprocess.run([str(program), case], env=env, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0 and "vkpresent: PASS" in p.stdout, p.stdout + p.stderr
    if "SDL_VIDEO_DRIVER" not in extra:
        card_run.check_program(p.stderr, f"vkpresent {case}")
    return p


@vulkan
@pytest.mark.parametrize("case", ["picture", "resize"])
def test_picture_and_window(program, case):
    p = run(program, case, MML_VK_PRESENT="1")
    assert "renderer=vulkan (" in p.stderr
    assert "cannot start" not in p.stderr and "stopped" not in p.stderr and "started again" not in p.stderr, p.stderr


@vulkan
def test_a_capture_waits_long_and_a_player_does_not(program):
    p = run(program, "waits", MML_VK_PRESENT="1")
    assert "cannot start" not in p.stderr and "stopped" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("case, reason", [("device-lost", "the device was lost"), ("surface-lost", "the window's surface was lost")])
def test_a_loss_is_opened_again(program, case, reason):
    p = run(program, case, MML_VK_PRESENT="1")
    assert p.stderr.count("started again on") == 2 and p.stderr.count(reason) == 2 and "stopped" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("case, restarts", [("lost-twice", 1), ("lost-for-good", 0)])
def test_a_lasting_loss_goes_on_with_sdl(program, case, restarts):
    p = run(program, case, MML_VK_PRESENT="1")
    assert p.stderr.count("started again on") == restarts, p.stderr
    assert p.stderr.count("pc_game: Vulkan stopped: ") == 1 and "using the standard renderer" in p.stderr, p.stderr


@vulkan
def test_no_driver_falls_back_with_one_line(program, tmp_path):
    none = str(tmp_path / "no-driver.json")
    p = run(program, "sdl", MML_VK_PRESENT="1", VK_ICD_FILENAMES=none, VK_DRIVER_FILES=none)
    lines = [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: ") and lines[0].endswith("; using the standard renderer")
    assert "renderer=software" in p.stderr


FAILURES = [tuple(part.strip() for part in line.split("|")) for line in (ROOT / "tests/vk_failures.txt").read_text().splitlines()
            if line and not line.startswith("#")]


@pytest.fixture(scope="module")
def loaders(tmp_path_factory):
    """A folder per kind of loader, for LD_LIBRARY_PATH: the stand-in (vk_fake_loader.c), one without its entry point, a broken file."""
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import vk_sdk
    out = tmp_path_factory.mktemp("loaders")
    include = vk_sdk.sdk_dir(vk_sdk.lock_entries()) / "include"
    for name, extra in (("ok", []), ("no-entry", ["-DNO_ENTRY"])):
        (out / name).mkdir()
        p = subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-fPIC", "-shared", "-fvisibility=hidden", *extra, "-isystem", str(include),
                            str(ROOT / "tests/vk_fake_loader.c"), "-o", str(out / name / "libvulkan.so.1")], capture_output=True, text=True)
        assert p.returncode == 0, p.stderr
    (out / "broken").mkdir()
    for name in ("libvulkan.so.1", "libvulkan.so"):
        (out / "broken" / name).write_text("no library")
    return out


def loader_env(loaders, loader):
    return {"SDL_VIDEO_DRIVER": "offscreen", **loader_folders(loaders, loader)}


def loader_folders(loaders, loader):
    if loader == "missing":
        return {"LD_LIBRARY_PATH": str(loaders / "ok"), "SDL_VULKAN_LIBRARY": str(loaders / "not-there/libvulkan.so.1")}
    if loader == "ours-broken":
        return {"LD_LIBRARY_PATH": str(loaders / "broken"), "SDL_VULKAN_LIBRARY": str(loaders / "ok/libvulkan.so.1")}
    return {"LD_LIBRARY_PATH": str(loaders / loader)}


def judge(stderr, outcome, reason):
    """What vk_failures.ps1 checks too: the lines about Vulkan, and which renderer drew."""
    lines = [ln for ln in stderr.splitlines() if ln.startswith("pc_game: Vulkan")]
    if outcome == "run":
        assert lines == [] and "renderer=vulkan (stand-in)" in stderr, stderr
        return
    verb = {"start": "cannot start", "stop": "stopped"}[outcome]
    assert re.fullmatch(rf"pc_game: Vulkan {verb}: .*{re.escape(reason)}.*; using the standard renderer", lines[-1]), stderr
    assert len(lines) == {"start": 1, "stop": 2}[outcome], stderr
    if outcome == "stop":
        assert lines[0].endswith("; started again on stand-in") and "renderer=vulkan (stand-in)" in stderr, stderr
    else:
        assert "renderer=software" in stderr and "renderer=vulkan" not in stderr, stderr


@vulkan
@pytest.mark.parametrize("folder", ["plain", "\u0141\u00f3d\u017a \u65e5\u672c"], ids=["plain", "letters"])
@pytest.mark.parametrize("loader, mode, case, outcome, reason", FAILURES, ids=[f"{row[0]}-{row[1]}" for row in FAILURES])
def test_a_failure_leaves_the_standard_renderer(program, loaders, tmp_path, folder, loader, mode, case, outcome, reason):
    there = tmp_path / folder
    shutil.copytree(loaders, there / "loaders")
    shutil.copy(program, there / "vkpresent")
    p = run(there / "vkpresent", case, MML_VK_PRESENT="1", MML_FAKE_VK=mode, **loader_env(there / "loaders", loader))
    judge(p.stderr, outcome, reason)


@vulkan
def test_a_wished_device_that_is_not_there(program, loaders):
    p = run(program, "sdl", MML_VK_PRESENT="1", MML_VK_DEVICE="another", **loader_env(loaders, "ok"))
    judge(p.stderr, "start", 'no Vulkan device matches "another" (the candidates: 0: stand-in)')


def test_the_stand_in_knows_every_failure_of_the_list():
    """Each row's failure is a mode of the stand-in and each mode has a row, so none is tested by a stand-in that ignores it."""
    modes = set(re.findall(r'mode\("([^"]+)"\)', (ROOT / "tests/vk_fake_loader.c").read_text()))
    assert modes == {row[1] for row in FAILURES if row[1] != "-"} and all(len(row) == 5 for row in FAILURES)


@pytest.mark.parametrize("switch", [{}, {"MML_VK_PRESENT": "0"}, {"MML_VK_PRESENT": ""}], ids=["unset", "0", "empty"])
def test_switch_off_is_the_sdl_renderer(program, switch):
    p = run(program, "sdl", **switch)
    assert "ulkan" not in p.stderr and "renderer=software" in p.stderr, p.stderr


@pytest.mark.skipif(WITH_VULKAN, reason="the ordinary build's answer")
def test_switch_on_in_a_build_without_vulkan(program):
    p = run(program, "sdl", MML_VK_PRESENT="1")
    lines = [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: "), p.stderr
    assert "renderer=software" in p.stderr


def fsr_frames(program, tmp_path, frames, warnings=0):
    with (tmp_path / "frames.in").open("wb") as stream:
        for w, h, ww, wh, on, fail, rgb in frames:
            assert len(rgb) == w*h*3
            stream.write(f"{w} {h} {ww} {wh} {on} {fail}\n".encode() + rgb)
    env = dict(os.environ, **card_run.program_screen(), SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software",
               SDL_FRAMEBUFFER_ACCELERATION="0", MML_VK_PRESENT="1")
    p = subprocess.run([program, "fsr"], cwd=tmp_path, env=env, capture_output=True, text=True, timeout=180)
    assert p.returncode == 0 and f"FSR frames {len(frames)}\n" in p.stdout, p.stdout + p.stderr
    card_run.check_program(p.stderr, "vkpresent fsr")
    assert p.stderr.count("FSR 1 unavailable") == warnings, p.stderr
    assert not re.search(r"Validation Error|VUID-|SYNC-HAZARD", p.stdout + p.stderr), p.stdout + p.stderr
    got = []
    with (tmp_path / "frames.out").open("rb") as stream:
        for i, (_, _, ww, wh, *_) in enumerate(frames):
            rgba = stream.read(ww*wh*4)
            assert len(rgba) == ww*wh*4 and rgba[3::4] == b"\xff"*(ww*wh), i
            rgb = bytearray(ww*wh*3)
            for c in range(3):
                rgb[c::3] = rgba[c::4]
            got.append(bytes(rgb))
        assert not stream.read(1)
    return got


def amd_pixels(got, want):
    assert len(got) == len(want) > 0
    delta = [abs(a-b) for a, b in zip(got, want)]
    assert max(delta) <= 1 and sum(delta) <= len(delta)//100, (max(delta), sum(delta))


@vulkan
def test_fsr_reference_and_bypass(program, tmp_path):
    from test_fsr1 import CASES, references, picture, nearest

    ref = references()
    assert set(ref) == set(CASES)
    frames = []
    for w, h, ww, wh in CASES:
        rgb = picture(w, h)
        for x, y, on in [(ww, wh, 1), (ww, wh, 0), (w, wh, 1), (ww, h, 1), (w-1, h-1, 1), (ww, wh, 1)]:
            frames.append((w, h, x, y, on, 0, rgb))
    for i, (frame, got) in enumerate(zip(frames, fsr_frames(program, tmp_path, frames), strict=True)):
        w, h, x, y, on, _, rgb = frame
        if on and x > w and y > h:
            amd_pixels(got, ref[w, h, x, y])
        else:
            assert got == nearest(w, h, rgb, x, y), i


@vulkan
@pytest.mark.parametrize("fault", range(1, 14))
def test_fsr_unavailable(program, tmp_path, fault):
    from test_fsr1 import picture, nearest, references

    rgb = picture(16, 12)
    frames = [(16, 12, 53, 41, 1, fault, rgb), (16, 12, 53, 41, 1, 0, rgb), (16, 12, 24, 47, 1, 0, rgb)]
    first, again, resized = fsr_frames(program, tmp_path, frames, warnings=1)
    assert first == again == nearest(16, 12, rgb, 53, 41)
    amd_pixels(resized, references()[16, 12, 24, 47])


def test_fsr_reference_guard():
    for bad in (b"", bytes(99), bytes(101), bytes([2])+bytes(99), bytes([1, 1])+bytes(98)):
        with pytest.raises(AssertionError):
            amd_pixels(bad, bytes(100))


def direct_pixels(raw, reference):
    from fsr1_scaled import picture, ref
    from test_fsr1 import nearest

    rows = reference.splitlines()
    assert ref.COMMIT in rows[0] and len(rows) == 91
    assert len(raw) == 16*37*29*4
    for n in range(1, 9):
        start = (n-1)*2*37*29*4
        frame = raw[start:start+2*37*29*4]
        assert frame[3::4] == b"\xff"*(2*37*29)
        rgb = bytes(v for j, v in enumerate(frame) if j % 4 != 3)
        off, on = rgb[:37*29*3], rgb[37*29*3:]
        w, h = 8*n, 6*n
        assert off == nearest(w, h, picture(w, h), 37, 29), n
        if n in (1, 2, 4):
            at = 1 + (1, 2, 4).index(n)*30
            assert rows[at] == f"{w} {h} 37 29"
            assert all(len(row) == 37*6 for row in rows[at+1:at+30])
            amd_pixels(on, bytes.fromhex("".join(rows[at+1:at+30])))
        elif n >= 5:
            assert off == on, n
        else:
            assert off != on, n


@vulkan
def test_fsr_direct(program, tmp_path):
    env = dict(os.environ, **card_run.program_screen(), SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software",
               SDL_FRAMEBUFFER_ACCELERATION="0", MML_VK_PRESENT="1")
    p = subprocess.run([program, "scaled"], cwd=tmp_path, env=env, capture_output=True, text=True, timeout=900)
    assert p.returncode == 0 and "direct scales 1..8, overlay, seeds 20701..20720 PASS" in p.stdout, p.stdout + p.stderr
    card_run.check_program(p.stderr, "vkpresent scaled")
    assert not re.search(r"FSR 1 unavailable|Validation Error|VUID-|SYNC-HAZARD", p.stdout + p.stderr), p.stdout + p.stderr
    data = (tmp_path / "direct.out").read_bytes()
    reference = (ROOT / "tests/fsr1_scaled.txt").read_text()
    direct_pixels(data, reference)
    for offset in (0, 37*29*4, 37*29*4*9, len(data)-1):
        bad = bytearray(data)
        bad[offset] ^= 128
        with pytest.raises(AssertionError):
            direct_pixels(bad, reference)
    for bad in (data[:-1], data+b"x"):
        with pytest.raises(AssertionError):
            direct_pixels(bad, reference)
    with pytest.raises(AssertionError):
        direct_pixels(data, reference.split("\n", 1)[1])


@vulkan
@pytest.mark.skipif(not os.environ.get("MML_FSR_COST"), reason="opt-in timing")
def test_fsr_cost(program):
    import statistics

    p = run(program, "cost", MML_VK_PRESENT="1")
    assert "FSR 1 unavailable" not in p.stderr and "Vulkan stopped" not in p.stderr, p.stderr
    rows = re.findall(r"^cost ([01]) ([0-9.]+) ms/frame$", p.stdout, re.M)
    assert [x for x, _ in rows] == list("01"*3) and all(float(t) > 0 for _, t in rows)
    off, on = [statistics.median(float(t) for x, t in rows if x == state) for state in "01"]
    print(f"4x to 1920x1440, off {off:.3f}, on {on:.3f} ms/frame, ratio {on/off:.3f}")
