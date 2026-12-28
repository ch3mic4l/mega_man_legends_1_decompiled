"""The merged Vulkan renderer. Run with make pc-vk-scaleplay-test."""
import os
import shlex
import subprocess

import pytest
import test_pc_scaleplay as scale
import test_pc_steady as steady

ROOT, SDL, sdk_include = scale.ROOT, scale.SDL, scale.sdk_include
pytestmark = pytest.mark.skipif(not scale.WITH_VULKAN, reason="requires the Vulkan build and driver")


def build(out, sources=(), extra=()):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                           "-isystem", str(sdk_include()), "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk",
                           "-Isrc/pc/game", "-Ibuild/pc/vk", "-Isrc/pc/features", "-Isrc/pc/features/precise", "-Isrc/pc/features/options", "-Isrc/pc/gte", "tests/pc_renderall.c", *extra, *map(str, sources), "build/pc/libpcsdl.a", "build/pc/libpcrt.a",
                           *flags, "-lm", "-o", str(out)], cwd=ROOT, env=env, capture_output=True, text=True)


def switch_run(exe, what):
    p = scale.run(exe, check=False)
    if "renderer=" not in p.stderr:
        scale.gpu_run.check_program(p.stderr, f"renderall {what}")
    return p


def test_a_switch_run_that_names_no_device_is_refused(tmp_path, monkeypatch):
    """The planted fault of switch_run(): the clean program with the renderer's line suppressed."""
    exe, ledger = tmp_path / "switch", tmp_path / "ledger"
    result = build(exe)
    assert result.returncode == 0, result.stderr
    quiet = steady.silenced(tmp_path / "quiet", exe)
    screen = scale.gpu_run.program_screen()             # in a card run its hidden screen, asked before CARD changes
    monkeypatch.setattr(scale.gpu_run, "program_screen", lambda: screen)
    monkeypatch.delenv(scale.gpu_run.CARD, raising=False)
    p = switch_run(quiet, "quiet")
    assert p.returncode == 0 and "renderall: PASS" in p.stdout and "renderer=" not in p.stderr     # the run itself is good
    monkeypatch.setenv(scale.gpu_run.CARD, "any card")
    monkeypatch.setenv(scale.gpu_run.LEDGER, str(ledger))
    with pytest.raises(scale.gpu_run.CardError, match="renderall quiet: no device that can be read"):
        switch_run(quiet, "quiet")
    assert "1 runs judged, 1 not on the card" in scale.gpu_run.verdict(ledger, 0)[1]


@pytest.mark.parametrize("source,old,new,message", [
    (None, "", "", "renderall: PASS"),
    ("gpu/vk/gpu_vk.c", "exec_polygon(words + i);\n            g.exact_n = 0;",
     "exec_polygon(words + i);\n            if (!gpu_soft_unseen_at(g.area_x2)) g.exact_n = 0;", "visible polygon inherited corners"),
    ("gpu/vk/framelist.c", "memcpy(pool[cur] + e->at, words, n * sizeof(u32));",
     "memcpy(pool[cur] + e->at, words, n * sizeof(u32)); if (n == 4) pool[cur][e->at+1] *= 4;", "scaled packet retained"),
    ("features/steady_models.c", "if (before != now) gpu_select_restart_lists();",
     "if (before != now && 0) gpu_select_restart_lists();", "FSR kept old list"),
    ("features/steady_models.c", "if (before != now) gpu_select_restart_lists();",
     "if (before != now) gpu_select_reset_history();", "FSR lost the corners of the picture in hand"),
    ("gpu/gpu_select.c", "if (gpu_select_scale() != before || gpu_select_shrink() != before_shrink) gpu_select_reset_history();",
     "if ((gpu_select_scale() != before || gpu_select_shrink() != before_shrink) && 0) gpu_select_reset_history();", "scale kept old list"),
    ("gpu/gpu_select.c", "if (forget_corners != NULL) forget_corners();\n    s.mode = mode;",
     "s.mode = mode;", "loss kept history"),
])
def test_switch(tmp_path, source, old, new, message):
    sources = []
    if source:
        src = ROOT / "src/pc" / source
        text = src.read_text()
        assert text.count(old) == 1
        sources.append(tmp_path / src.name)
        sources[0].write_text(text.replace(old, new))
    exe = tmp_path / "switch"
    result = build(exe, sources)
    assert result.returncode == 0, result.stderr
    p = switch_run(exe, source or "clean")
    print(p.stdout)
    assert p.returncode == int(bool(source)) and message in p.stdout, p.stdout + p.stderr


@pytest.mark.parametrize("rounded", [False, True])
def test_quarter_pixel(tmp_path, rounded):
    sources = []
    if rounded:
        text = steady.GPU.read_text()
        for i, axis in enumerate("xy"):
            old = f"o->exact[{i}] = e->{axis};"
            assert text.count(old) == 1
            text = text.replace(old, f"o->exact[{i}] = __builtin_roundf(e->{axis});")
        sources.append(tmp_path / "gpu_vk.c")
        sources[0].write_text(text)
    exe = tmp_path / "corner"
    result = steady.build(exe, sources)
    assert result.returncode == 0, result.stderr
    p = steady.run(exe, "draw", "on", 4, check=not rounded)
    print(p.stdout)
    if rounded:
        assert p.returncode == 1 and "steady: FAIL: shape in cell" in p.stdout, p.stdout + p.stderr
