"""macOS/Darwin Dear ImGui launcher (issue #9): launcher and ImGui C++ compile with Apple clang++/system libc++,
the Linux-only XDG desktop helpers are compiled out, and a built pc_launcher_demo passes its dummy-video smoke test
including the native SDL_ShowOpenFileDialog path, settings round-trip, keyboard/gamepad navigation and Quit."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
DEMO = ROOT / "build/pc/pc_launcher_demo"
CLANGXX = shutil.which("clang++")
IMGUI = ("tools/imgui/imgui.cpp", "tools/imgui/imgui_draw.cpp", "tools/imgui/imgui_tables.cpp",
         "tools/imgui/imgui_widgets.cpp", "tools/imgui/backends/imgui_impl_sdl3.cpp",
         "tools/imgui/backends/imgui_impl_sdlrenderer3.cpp")
LAUNCHER = ("src/pc/launcher/launcher.cpp", "src/pc/launcher/demo.cpp",
            "src/pc/launcher/desktop_install.cpp", "src/pc/launcher/desktop_entry.cpp")

pytestmark = pytest.mark.skipif(sys.platform != "darwin", reason="macOS launcher tests (Apple clang/libc++)")


def sdl3_include():
    for folder in (ROOT / "build/pc/sdl3/install/include", Path("/opt/homebrew/include")):
        if (folder / "SDL3/SDL.h").is_file():
            return folder
    pc = shutil.which("pkg-config")
    if pc:
        result = subprocess.run([pc, "--cflags", "sdl3"], capture_output=True, text=True)
        if result.returncode == 0:
            for word in result.stdout.split():
                if word.startswith("-I") and (Path(word[2:]) / "SDL3/SDL.h").is_file():
                    return Path(word[2:])
    return None


def test_launcher_and_imgui_compile_with_apple_clang(tmp_path):
    if CLANGXX is None:
        pytest.skip("no clang++")
    include = sdl3_include()
    if include is None:
        pytest.skip("SDL3 headers not available (build SDL3 or install Homebrew sdl3)")
    flags = ["-std=c++17", "-O2", "-g", "-fdata-sections", "-ffunction-sections", f"-I{include}",
             f"-I{ROOT / 'tools/imgui'}", f"-I{ROOT / 'tools/imgui/backends'}"]
    builds = [(rel, flags) for rel in IMGUI]
    builds += [(rel, [*flags, "-Wall", "-Wextra", "-Werror"]) for rel in LAUNCHER]
    builds += [("src/pc/launcher/launcher.cpp", [*flags, "-Wall", "-Wextra", "-Werror", "-DPC_LAUNCHER_TEST"])]
    for index, (rel, extra) in enumerate(builds):
        objective = tmp_path / f"{index}.o"
        result = subprocess.run([CLANGXX, *extra, "-c", str(ROOT / rel), "-o", str(objective)],
                                cwd=ROOT, capture_output=True, text=True, timeout=120)
        assert result.returncode == 0, f"{rel}:\n{result.stderr}"


def test_macos_desktop_install_is_disabled(tmp_path):
    """The Linux XDG desktop writer/installer/file-icon helpers are stubs on macOS: they fail cleanly and write no
    .desktop/icon files, and pc_desktop_file_icon is a no-op (never gio or /proc/self/exe)."""
    if CLANGXX is None:
        pytest.skip("no clang++")
    probe = tmp_path / "probe.cpp"
    probe.write_text(r'''
#include "desktop_install.h"
#include <filesystem>
#include <cstdio>

int main(int argc, char **argv) {
    char err[128] = {};
    if (argc != 2) return 10;
    if (pc_desktop_write(argv[1], "/tmp/pc_game", err, sizeof(err)) != -1 || !err[0]) return 1;
    err[0] = 0;
    if (pc_desktop_install(err, sizeof(err)) != -1 || !err[0]) return 2;
    err[0] = 0;
    if (pc_desktop_uninstall(err, sizeof(err)) != -1 || !err[0]) return 3;
    if (pc_desktop_file_icon_at(argv[1], "/tmp/pc_game") != 0) return 4;
    pc_desktop_file_icon();
    std::filesystem::path root(argv[1]);
    if (std::filesystem::exists(root / "applications")) return 5;
    if (std::filesystem::exists(root / "icons")) return 6;
    return 0;
}
''')
    binary = tmp_path / "probe"
    result = subprocess.run([CLANGXX, "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{ROOT / 'src/pc/launcher'}",
                             str(probe), str(ROOT / "src/pc/launcher/desktop_install.cpp"), "-o", str(binary)],
                            cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stderr
    data = tmp_path / "data"
    run = subprocess.run([str(binary), str(data)], capture_output=True, text=True, timeout=30)
    assert run.returncode == 0, (run.returncode, run.stdout, run.stderr)
    assert not data.exists()


def test_pc_main_guards_linux_desktop_calls_on_macos():
    source = (ROOT / "src/pc/game/pc_main.c").read_text()
    assert "#if !defined(_WIN32) && !defined(__APPLE__)\n            pc_desktop_file_icon();" in source
    assert "defined(__APPLE__)" in source and "macOS has no XDG desktop entry" in source


@pytest.mark.skipif(not DEMO.is_file(), reason="build pc_launcher_demo first (make mac / make pc-launcher-demo)")
def test_pc_launcher_demo_dummy_smoke(tmp_path):
    """The real built demo runs all launcher scripts on SDL's dummy/software drivers: native picker fallback,
    settings round-trip, keyboard and virtual-gamepad navigation, binding capture, Quit/Escape and the banner."""
    env = {k: v for k, v in os.environ.items()
           if k not in ("SDL_VIDEODRIVER", "SDL_RENDER_DRIVER", "SDL_FILE_DIALOG_DRIVER", "MML_LAUNCHER_TEST")}
    env.update(TMPDIR=str(tmp_path), XDG_DATA_HOME=str(tmp_path / "data"), PATH=str(tmp_path / "no-tools"))
    result = subprocess.run([str(DEMO), "--test"], env=env, capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stdout + result.stderr
    pass_line = [line for line in result.stdout.splitlines() if line.startswith("pc-launcher-demo: PASS")]
    assert pass_line, result.stdout
    for feature in ("picker", "keyboard", "gamepad", "Quit"):
        assert feature in pass_line[-1]
    assert "file icon" not in pass_line[-1]
    assert not list(tmp_path.rglob("*.desktop"))
