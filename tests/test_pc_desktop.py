"""The launcher's desktop entry (src/pc/launcher/desktop_entry.cpp) and its installer (tools/pc/install_desktop.py)."""
import re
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
