"""The macOS .app bundle (issue #14): tools/pc/macos_app.py, its icon helper tools/pc/macos/app_icon.c, Info.plist,
the project-drawn AppIcon.icns and ad-hoc codesigning. The test program is a tiny synthetic Mach-O built from a few
lines of C (never game data); bundle builds go to temporary directories only."""
import os
import plistlib
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
sys.path.insert(0, str(ROOT / "tests"))
import macos_app  # noqa: E402
import test_pc_app_icon as icon_tests  # noqa: E402

APP_NAME, APP_ID = macos_app.app_identity()
STUB_SOURCE = r"""
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    const char *path = getenv("MML_TEST_ARGS");
    FILE *f = path ? fopen(path, "w") : NULL;
    if (f) {
        fprintf(f, "%d", argc);
        for (int i = 0; i < argc; i++) fprintf(f, "\n%s", argv[i]);
        fclose(f);
    }
    return 0;
}
"""


@pytest.fixture(scope="module")
def macho_stub(tmp_path_factory):
    """A tiny synthetic program (Mach-O with clang on macOS), not game code or data."""
    cc = shutil.which("clang") or shutil.which("cc")
    if cc is None:
        pytest.skip("no host C compiler")
    folder = tmp_path_factory.mktemp("macho-stub")
    source = folder / "stub.c"
    source.write_text(STUB_SOURCE)
    program = folder / "pc_game"
    r = subprocess.run([cc, "-O2", str(source), "-o", str(program)], capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr
    if sys.platform == "darwin":
        assert program.read_bytes()[:4] in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe")
    return program


def files_under(directory):
    return sorted(p.relative_to(directory).as_posix() for p in directory.rglob("*") if not p.is_dir())


def test_identity_matches_the_project_header():
    assert APP_NAME == "Mega Man Legends"
    assert APP_ID == macos_app.app_id()
    assert APP_ID == "org.mml1.MegaManLegends"
    assert re.fullmatch(r"[a-z0-9]+(\.[A-Za-z0-9]+){2,}", APP_ID)
    assert macos_app.validate_version(macos_app.default_version()) == macos_app.default_version()


def test_bundle_layout_plist_and_project_icon(tmp_path, macho_stub, capsys):
    out = tmp_path / "out"
    rc = macos_app.main(["--program", str(macho_stub), "--out", str(out), "--version", "2.3.4",
                         "--min-system-version", "12.0", "--no-sign", "--icns-method", "python"])
    assert rc == 0, capsys.readouterr().err
    bundle = out / f"{APP_NAME}.app"
    assert bundle.is_dir()
    assert files_under(bundle) == [
        "Contents/Info.plist",
        "Contents/MacOS/pc_game",
        "Contents/PkgInfo",
        "Contents/Resources/AppIcon.icns",
    ]
    program = bundle / "Contents/MacOS/pc_game"
    assert program.read_bytes() == macho_stub.read_bytes()
    assert os.access(program, os.X_OK)
    assert (bundle / "Contents/PkgInfo").read_bytes() == b"APPL????"

    info = plistlib.loads((bundle / "Contents/Info.plist").read_bytes())
    assert info["CFBundleIdentifier"] == APP_ID
    assert info["CFBundleName"] == info["CFBundleDisplayName"] == APP_NAME
    assert info["CFBundleExecutable"] == "pc_game"
    assert info["CFBundlePackageType"] == "APPL"
    assert info["CFBundleShortVersionString"] == info["CFBundleVersion"] == "2.3.4"
    assert info["LSMinimumSystemVersion"] == "12.0"
    assert info["NSHighResolutionCapable"] is True
    assert info["LSApplicationCategoryType"] == "public.app-category.games"
    assert info["CFBundleIconFile"] == "AppIcon"
    if shutil.which("plutil"):
        r = subprocess.run(["plutil", "-lint", str(bundle / "Contents/Info.plist")], capture_output=True, text=True)
        assert r.returncode == 0, r.stderr + r.stdout

    icns = bundle / "Contents/Resources/AppIcon.icns"
    chunks = dict(macos_app.icns_chunks(icns.read_bytes()))
    for kind, size in macos_app.ICNS_TYPES:
        assert kind in chunks, kind
        png = chunks[kind]
        assert png[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack(">II", png[16:24]) == (size, size)
    # the PNGs hold the project's desktop icon (white MML1 on a cyan rounded square), not external art
    for kind, size in ((b"icp4", 16), (b"ic07", 128), (b"ic08", 256), (b"ic09", 512)):
        icon_tests.check_desktop_icon(icon_tests.png_rgba(chunks[kind]), size)
    assert macos_app.verify_bundle(bundle) == info


def test_iconutil_branch_when_available(tmp_path, macho_stub):
    out = tmp_path / "out"
    assert macos_app.main(["--program", str(macho_stub), "--out", str(out), "--no-sign"]) == 0
    icns = out / f"{APP_NAME}.app/Contents/Resources/AppIcon.icns"
    chunks = macos_app.icns_chunks(icns.read_bytes())
    assert chunks
    expected_sizes = {kind: size for kind, size in macos_app.ICNS_TYPES}
    for kind, payload in chunks:
        if kind in expected_sizes:
            assert payload[:8] == b"\x89PNG\r\n\x1a\n", kind
            assert struct.unpack(">II", payload[16:24]) == (expected_sizes[kind], expected_sizes[kind])
    tool = shutil.which("iconutil")
    if tool:
        decoded = tmp_path / "decoded.iconset"
        r = subprocess.run([tool, "-c", "iconset", str(icns), "-o", str(decoded)],
                           capture_output=True, text=True, timeout=60)
        assert r.returncode == 0, r.stderr
        names = sorted(p.name for p in decoded.glob("*.png"))
        assert set(name for _, name in macos_app.ICONSET_FILES) <= set(names)
        # the 256-pixel slot is the project's desktop icon at 256 pixels
        for candidate in ("icon_256x256.png",):
            icon_tests.check_desktop_icon(icon_tests.png_rgba((decoded / candidate).read_bytes()), 256)
    else:
        kinds = {kind for kind, _ in chunks}
        for kind, _ in macos_app.ICNS_TYPES:
            assert kind in kinds, kind


def test_bundle_executable_is_direct_and_receives_no_arguments(tmp_path, macho_stub):
    """Finder starts CFBundleExecutable with no arguments and outside any checkout cwd; the no-argument launch is
    pc_game's player mode (which opens the launcher by default), not a wrapper adding flags."""
    out = tmp_path / "out"
    assert macos_app.main(["--program", str(macho_stub), "--out", str(out), "--no-sign",
                           "--icns-method", "python"]) == 0
    bundle = out / f"{APP_NAME}.app"
    log = tmp_path / "args.txt"
    env = {**os.environ, "MML_TEST_ARGS": str(log)}
    r = subprocess.run([str(bundle / "Contents/MacOS/pc_game")], cwd=tmp_path, env=env,
                       capture_output=True, text=True, timeout=30)
    assert r.returncode == 0, r.stderr
    assert log.read_text().splitlines() == ["1", str(bundle / "Contents/MacOS/pc_game")]
    source = (ROOT / "src/pc/game/pc_main.c").read_text()
    assert "int player = argc == 1" in source
    assert "PcLauncherRequest launcher_request = PC_LAUNCHER_AUTO;" in source


def test_ad_hoc_codesign_when_available(tmp_path, macho_stub, capsys):
    if not shutil.which("codesign"):
        pytest.skip("codesign not installed")
    out = tmp_path / "out"
    assert macos_app.main(["--program", str(macho_stub), "--out", str(out), "--version", "1.0"]) == 0
    bundle = out / f"{APP_NAME}.app"
    assert "code signed (ad-hoc) and verified" in capsys.readouterr().out
    r = subprocess.run(["codesign", "--verify", "--deep", "--strict", "--verbose=2", str(bundle)],
                       capture_output=True, text=True, timeout=30)
    assert r.returncode == 0, r.stderr
    d = subprocess.run(["codesign", "-dv", "--verbose=2", str(bundle)], capture_output=True, text=True, timeout=30)
    assert d.returncode == 0 and "Signature=adhoc" in d.stderr
    assert (bundle / "Contents/_CodeSignature/CodeResources").is_file()


def test_program_selection_prefers_release_and_replaces_stale_bundle(tmp_path, macho_stub):
    build = tmp_path / "build"
    (build / "release").mkdir(parents=True)
    release = build / "release/pc_game"
    normal = build / "pc_game"
    shutil.copyfile(macho_stub, release)
    shutil.copyfile(macho_stub, normal)
    release_bytes = release.read_bytes()
    normal_bytes = normal.read_bytes() + b"\0"         # different copy, just to tell them apart
    normal.write_bytes(normal_bytes)
    out = tmp_path / "out"
    assert macos_app.main(["--build-dir", str(build), "--out", str(out), "--no-sign",
                           "--icns-method", "python"]) == 0
    bundle = out / f"{APP_NAME}.app"
    assert (bundle / "Contents/MacOS/pc_game").read_bytes() == release_bytes
    stale = bundle / "Contents/Resources/stale.txt"
    stale.write_text("old")
    release.unlink()
    assert macos_app.main(["--build-dir", str(build), "--out", str(out), "--no-sign",
                           "--icns-method", "python"]) == 0
    assert (bundle / "Contents/MacOS/pc_game").read_bytes() == normal_bytes
    assert not stale.exists()


def test_explicit_app_path_and_check(tmp_path, macho_stub, capsys):
    bundle = tmp_path / "My Game.app"
    assert macos_app.main(["--program", str(macho_stub), "--out", str(bundle), "--no-sign",
                           "--icns-method", "python"]) == 0
    assert bundle.is_dir() and (bundle / "Contents/Info.plist").is_file()
    assert macos_app.main(["--check", str(bundle)]) == 0
    assert "macos_app: OK" in capsys.readouterr().out
    (bundle / "Contents/Info.plist").write_text("not a plist")
    assert macos_app.main(["--check", str(bundle)]) == 1
    assert "cannot parse" in capsys.readouterr().err


def test_missing_program_is_a_clean_error(tmp_path, capsys):
    out = tmp_path / "out"
    assert macos_app.main(["--build-dir", str(tmp_path / "none"), "--out", str(out), "--no-sign"]) == 1
    err = capsys.readouterr().err
    assert "no built pc_game" in err and "make mac" in err
    assert not out.exists()
    assert macos_app.main(["--program", str(tmp_path / "missing"), "--out", str(out), "--no-sign"]) == 1
    assert "program not found" in capsys.readouterr().err


def test_makefile_has_mac_app_target_and_help():
    text = (ROOT / "Makefile").read_text()
    assert re.search(r"^mac-app: mac$", text, re.M)
    assert "tools/pc/macos_app.py" in text
    assert "mac-app: macOS-only" in text
    assert "make mac-app" in text
