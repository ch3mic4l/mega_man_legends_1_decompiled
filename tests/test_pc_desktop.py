"""The launcher's desktop entry (src/pc/launcher/desktop_install.cpp) and its installers: pc_game --install-desktop and
tools/pc/install_desktop.py. Every install goes into a temporary data directory, never the user's own."""
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import install_desktop  # noqa: E402

ENTRY_TOOL = ROOT / "build/pc/pc_desktop_entry"
APP_ID = re.search(r'#define PC_APP_ID "([^"]+)"', (ROOT / "src/pc/sdl/app_identity.h").read_text()).group(1)
SIZES = (48, 128, 256)
INSTALLED = [f"applications/{APP_ID}.desktop", *(f"icons/hicolor/{n}x{n}/apps/{APP_ID}.png" for n in SIZES)]
PROGRAMS = [ROOT / "build/pc/pc_game", ROOT / "build/pc/release/pc_game"]


def keys(path):
    lines = path.read_text().splitlines()
    assert lines[0] == "[Desktop Entry]"
    return dict(line.split("=", 1) for line in lines[1:] if line)


def png_size(path):
    data = path.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n" and data[12:16] == b"IHDR"
    return struct.unpack(">II", data[16:24])


def test_app_id_is_reverse_dns_without_spaces():
    assert APP_ID == install_desktop.app_id()
    assert re.fullmatch(r"[a-z0-9]+(\.[A-Za-z0-9]+){2,}", APP_ID)


@pytest.mark.skipif(not ENTRY_TOOL.is_file(), reason="build pc_desktop_entry first (make pc)")
@pytest.mark.parametrize("exe, exec_value", [
    ("/opt/mml/pc_game", "/opt/mml/pc_game --launcher"),
    ("/home/a b/50%/pc_game", '"/home/a b/50%%/pc_game" --launcher'),
    ('/x/$q"\\/pc_game', '"/x/\\\\$q\\\\"\\\\\\\\/pc_game" --launcher'),
])
def test_generated_entry(tmp_path, exe, exec_value):
    subprocess.run([str(ENTRY_TOOL), str(tmp_path), exe], check=True, timeout=30)
    entry = keys(tmp_path / f"applications/{APP_ID}.desktop")
    assert entry["Type"] == "Application" and entry["Name"] == "Mega Man Legends"
    assert entry["Icon"] == entry["StartupWMClass"] == APP_ID
    assert entry["Terminal"] == "false" and entry["Categories"] == "Game;"
    assert entry["Exec"] == exec_value
    for size in SIZES:
        assert png_size(tmp_path / f"icons/hicolor/{size}x{size}/apps/{APP_ID}.png") == (size, size)


@pytest.mark.skipif(not ENTRY_TOOL.is_file(), reason="build pc_desktop_entry first (make pc)")
def test_entry_tool_wants_an_absolute_exec(tmp_path):
    assert subprocess.run([str(ENTRY_TOOL), str(tmp_path), "build/pc/pc_game"], timeout=30,
                          stderr=subprocess.DEVNULL).returncode == 2
    assert not any(tmp_path.iterdir())


@pytest.fixture(params=PROGRAMS, ids=["checkout", "release"])
def game(request, tmp_path):
    """pc_game copied to a folder with a space, and the environment of a user with an empty home."""
    if not request.param.is_file():
        pytest.skip("build pc_game first (make pc)")
    program = tmp_path / "my games/pc_game"
    program.parent.mkdir()
    shutil.copy2(request.param, program)
    tools = tmp_path / "bin"     # stand-ins for the cache tools: they log their arguments
    tools.mkdir()
    for name in ("update-desktop-database", "gtk-update-icon-cache"):
        (tools / name).write_text(f'#!/bin/sh\necho "{name} $*" >> "{tmp_path}/caches"\n')
        (tools / name).chmod(0o755)
    env = {**os.environ, "HOME": str(tmp_path / "home"), "XDG_DATA_HOME": str(tmp_path / "data"), "PATH": str(tools)}
    return program, env


def run_game(game, *args):
    program, env = game
    return subprocess.run([str(program), *args], env=env, cwd=program.parent, capture_output=True, text=True, timeout=60)


def files_under(directory):
    return sorted(p.relative_to(directory).as_posix() for p in directory.rglob("*") if not p.is_dir())


def test_game_installs_and_removes_its_entry(game, tmp_path):
    data = tmp_path / "data"
    other = data / "applications/other.desktop"
    other.parent.mkdir(parents=True)
    other.write_text("keep")
    for _ in range(2):
        p = run_game(game, "--install-desktop")
        assert p.returncode == 0 and not p.stderr, p
        assert sorted(p.stdout.splitlines()) == sorted(f"wrote {data / rel}" for rel in INSTALLED)
    assert files_under(data) == sorted([*INSTALLED, "applications/other.desktop"])
    entry = keys(data / INSTALLED[0])
    assert entry["Name"] == "Mega Man Legends" and entry["Icon"] == entry["StartupWMClass"] == APP_ID
    assert entry["Exec"] == f'"{game[0]}" --launcher'
    for size, rel in zip(SIZES, INSTALLED[1:]):
        assert png_size(data / rel) == (size, size)
    assert set((tmp_path / "caches").read_text().splitlines()) == {
        f"update-desktop-database {data}/applications", f"gtk-update-icon-cache -f -t -q {data}/icons/hicolor"}
    p = run_game(game, "--uninstall-desktop")
    assert p.returncode == 0 and p.stdout.count("removed ") == len(INSTALLED)
    assert files_under(data) == ["applications/other.desktop"]
    assert run_game(game, "--uninstall-desktop").returncode == 0     # nothing left to remove
    assert not (tmp_path / "home").exists()


def test_game_install_without_cache_tools_or_xdg(game, tmp_path):
    program, env = game
    env = {k: v for k, v in env.items() if k != "XDG_DATA_HOME"} | {"PATH": str(tmp_path / "none")}
    assert run_game((program, env), "--install-desktop").returncode == 0
    assert files_under(tmp_path / "home/.local/share") == sorted(INSTALLED)


def test_game_install_failure_says_why(game, tmp_path):
    (tmp_path / "data").write_text("a file")
    p = run_game(game, "--install-desktop")
    assert p.returncode == 1 and str(tmp_path / "data") in p.stderr and not p.stdout
    assert run_game(game, "--install-desktop", "--headless").returncode == 2     # only alone


def test_game_writes_the_build_time_entry(game, tmp_path):
    """The installed entry equals the one `make install-desktop` copies, apart from Exec; the icons are the same bytes."""
    build = ROOT / "build/pc/desktop"
    assert run_game(game, "--install-desktop").returncode == 0
    built, installed = keys(build / INSTALLED[0]), keys(tmp_path / "data" / INSTALLED[0])
    assert built.pop("Exec").endswith("/build/pc/pc_game --launcher") and installed.pop("Exec")
    assert built == installed
    for rel in INSTALLED[1:]:
        assert (build / rel).read_bytes() == (tmp_path / "data" / rel).read_bytes()


def fake_build(tmp_path):
    build = tmp_path / "build"
    (build / "desktop/applications").mkdir(parents=True)
    (build / f"desktop/applications/{APP_ID}.desktop").write_text("[Desktop Entry]\nName=Mega Man Legends\n")
    for size in SIZES:
        icon = build / f"desktop/icons/hicolor/{size}x{size}/apps/{APP_ID}.png"
        icon.parent.mkdir(parents=True)
        icon.write_bytes(b"png%d" % size)
    return build


def test_install_is_idempotent_and_uninstall_removes_only_ours(tmp_path, capsys):
    build = fake_build(tmp_path)
    home = tmp_path / "home"
    other = home / ".local/share/applications/other.desktop"
    other.parent.mkdir(parents=True)
    other.write_text("keep")
    env = {"HOME": str(home)}
    for _ in range(2):
        assert install_desktop.main(["--build-dir", str(build)], env) == 0
        assert capsys.readouterr().out.count("wrote ") == 1 + len(SIZES)
    data = home / ".local/share"
    assert (data / f"applications/{APP_ID}.desktop").read_text().startswith("[Desktop Entry]")
    assert (data / f"icons/hicolor/256x256/apps/{APP_ID}.png").read_bytes() == b"png256"
    assert install_desktop.main(["--uninstall"], env) == 0
    assert capsys.readouterr().out.count("removed ") == 1 + len(SIZES)
    assert not list(data.rglob(f"{APP_ID}*")) and other.read_text() == "keep"


def test_xdg_data_home_wins_when_absolute(tmp_path):
    build = fake_build(tmp_path)
    env = {"HOME": str(tmp_path / "home"), "XDG_DATA_HOME": str(tmp_path / "xdg")}
    assert install_desktop.main(["--build-dir", str(build)], env) == 0
    assert (tmp_path / f"xdg/applications/{APP_ID}.desktop").is_file()
    assert not (tmp_path / "home").exists()
    env["XDG_DATA_HOME"] = "relative"
    assert install_desktop.data_home(env) == tmp_path / "home/.local/share"


def test_missing_build_or_home(tmp_path):
    assert install_desktop.main(["--build-dir", str(tmp_path / "none")], {"HOME": str(tmp_path)}) == 1
    assert install_desktop.main([], {"HOME": "relative"}) == 2
    assert not list(tmp_path.iterdir())
