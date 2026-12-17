"""macOS release packaging and notices (issue #15): tools/pc/dist.py --platform macos, its Mach-O archive validation and
reproducible zip, tools/pc/notices.py --platform macos with an Apple ld -map link map, and the Makefile target. Synthetic
fixtures only: a tiny clang-compiled Mach-O stub built into a throwaway .app bundle, no game data or real game build."""
import os
import re
import shutil
import stat
import struct
import subprocess
import sys
import time
import zipfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import dist  # noqa: E402
import macos_app  # noqa: E402
import notices  # noqa: E402

STUB = "int main(void) { return 0; }\n"
TOP = "mml-pc-1.0-macos-arm64"


@pytest.fixture(scope="module")
def macho_stub(tmp_path_factory):
    cc = shutil.which("clang") or shutil.which("cc")
    if cc is None:
        pytest.skip("no host C compiler")
    folder = tmp_path_factory.mktemp("macho-stub")
    source = folder / "stub.c"
    source.write_text(STUB)
    program = folder / "pc_game"
    r = subprocess.run([cc, "-O2", str(source), "-o", str(program)], capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr
    if not dist._macho_magic(program.read_bytes()):
        pytest.skip("host compiler does not produce Mach-O (not macOS)")
    return program


@pytest.fixture(scope="module")
def app_bundle(macho_stub, tmp_path_factory):
    out = tmp_path_factory.mktemp("out")
    assert macos_app.main(["--program", str(macho_stub), "--out", str(out), "--version", "1.0",
                           "--no-sign", "--icns-method", "python"]) == 0
    return out / f"{macos_app.app_identity()[0]}.app"


def mac_files(bundle):
    return {
        "THIRD_PARTY_NOTICES.txt": b"notices\n",
        "LICENSE": b"MIT\n",
        "README-FIRST.txt": b"hi\n",
        **dist.macos_bundle_files(bundle),
    }


def thin_macho(cpu=0x0100000C, filetype=2):
    """A minimal valid Mach-O 64-bit header (no load commands) for architecture refusal tests."""
    data = bytearray(32)
    data[:4] = dist.MH_MAGIC_64
    struct.pack_into("<IIIII", data, 4, cpu, 0, filetype, 0, 0)
    return bytes(data)


def mac_zip(tmp_path, files, top=TOP, name=None):
    path = tmp_path / (name or f"{top}.zip")
    dist.build_zip(path, top, files, 1764547200)
    return path


def app_member(name):
    return f"{dist.MAC_BUNDLE}/{name}"


# --- Mach-O validation -----------------------------------------------------------------------------------------------

def test_macho_arch_arm64_universal_foreign_and_non_macho(macho_stub, tmp_path):
    data = macho_stub.read_bytes()
    assert dist.macho_archs(data) == ["arm64"]
    assert dist.check_macho_arch(data, "pc_game", "arm64") == ["arm64"]
    assert dist.check_exe(macho_stub, forbidden=["/nowhere"])[0] == "Mach-O"
    assert dist.exe_kind(data) == "Mach-O"

    # a build path appended to a Mach-O executable is refused by --check-exe's path check
    bad = tmp_path / "bad_macho"
    bad.write_bytes(data + b"/home/builder/repo/disks/us")
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_exe(bad, forbidden=["/home/builder/repo"])

    # an x86-64-only Mach-O is foreign to the arm64 archive
    with pytest.raises(dist.Refusal, match="not an arm64 Mach-O executable"):
        dist.check_macho_arch(thin_macho(0x01000007), "x86", "arm64")
    with pytest.raises(dist.Refusal, match="foreign Mach-O architecture i386"):
        dist.check_macho_arch(thin_macho(0x00000007), "i386", "arm64")
    # not an executable Mach-O (dylib filetype), ELF or truncated data
    with pytest.raises(dist.Refusal, match="not an executable"):
        dist.check_macho_arch(thin_macho(filetype=6), "dylib", "arm64")
    with pytest.raises(dist.Refusal, match="not a Mach-O executable"):
        dist.check_macho_arch(b"\x7fELF\x02" + bytes(60), "elf", "arm64")
    with pytest.raises(dist.Refusal, match="truncated Mach-O header"):
        dist.check_macho_arch(data[:16], "short", "arm64")
    with pytest.raises(dist.Refusal, match="load commands extend past"):
        broken = bytearray(thin_macho())
        struct.pack_into("<I", broken, 20, 0x1000)       # sizeofcmds
        dist.check_macho_arch(bytes(broken), "broken", "arm64")

    cc = shutil.which("clang") or shutil.which("cc")
    source = tmp_path / "stub.c"
    source.write_text(STUB)
    x86 = tmp_path / "pc_game_x86"
    r = subprocess.run([cc, "-O2", "-arch", "x86_64", str(source), "-o", str(x86)], capture_output=True, text=True)
    if r.returncode == 0:
        with pytest.raises(dist.Refusal, match="not an arm64 Mach-O executable"):
            dist.check_macho_arch(x86.read_bytes(), "x86", "arm64")
    univ = tmp_path / "pc_game_univ"
    r = subprocess.run([cc, "-O2", "-arch", "arm64", "-arch", "x86_64", str(source), "-o", str(univ)],
                       capture_output=True, text=True)
    if r.returncode == 0:
        assert set(dist.check_macho_arch(univ.read_bytes(), "univ", "arm64")) == {"arm64", "x86_64"}
        assert set(dist.check_macho_arch(univ.read_bytes(), "univ", "universal")) == {"arm64", "x86_64"}
        with pytest.raises(dist.Refusal, match="not a universal"):
            dist.check_macho_arch(data, "thin", "universal")


# --- the macOS archive ----------------------------------------------------------------------------------------------

def test_macos_zip_accepts_deterministic_bundle(app_bundle, tmp_path, capsys):
    files = mac_files(app_bundle)
    a, b = tmp_path / "a", tmp_path / "b"
    a.mkdir(), b.mkdir()
    pa, pb = mac_zip(a, files), mac_zip(b, files)
    assert pa.read_bytes() == pb.read_bytes()
    rows = dist.check_archive(pa)
    assert len(rows) == 7
    assert {r[3].split("/", 1)[1] for r in rows} == set(files)
    with zipfile.ZipFile(pa) as z:
        infos = z.infolist()
        assert [i.filename for i in infos] == sorted(i.filename for i in infos)
        modes = {i.filename.split("/", 1)[1]: i.external_attr >> 16 & 0o777 for i in infos}
        assert modes[dist.MAC_ARCHIVE_EXECUTABLE] == 0o755
        assert all(mode == 0o644 for name, mode in modes.items() if name != dist.MAC_ARCHIVE_EXECUTABLE)
        assert all(i.date_time == tuple(time.gmtime(1764547200)[:6]) for i in infos)
    assert dist.main(["--check", str(pa)]) == 0
    out = capsys.readouterr().out
    assert "dist: OK mml-pc-1.0-macos-arm64.zip" in out
    assert "Mega Man Legends.app/Contents/Info.plist" in out


def test_macos_zip_accepts_bundle_directory_entries(app_bundle, tmp_path):
    files = mac_files(app_bundle)
    path = tmp_path / f"{TOP}.zip"
    date = time.gmtime(1764547200)[:6]
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as z:
        for directory in dist.MAC_APP_DIRS:
            info = zipfile.ZipInfo(f"{TOP}/{directory}/", date_time=date)
            info.create_system = 3
            info.external_attr = (stat.S_IFDIR | 0o755) << 16
            z.writestr(info, b"")
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(f"{TOP}/{name}", date_time=date)
            info.create_system = 3
            info.external_attr = (stat.S_IFREG | dist.member_mode(name)) << 16
            z.writestr(info, data)
    assert len(dist.check_archive(path)) == 7


def test_macos_zip_accepts_universal_executable(app_bundle, macho_stub, tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    source = tmp_path / "stub.c"
    source.write_text(STUB)
    univ = tmp_path / "pc_game_univ"
    r = subprocess.run([cc, "-O2", "-arch", "arm64", "-arch", "x86_64", str(source), "-o", str(univ)],
                       capture_output=True, text=True)
    if r.returncode != 0:
        pytest.skip("compiler cannot build a universal Mach-O stub")
    files = mac_files(app_bundle)
    files[dist.MAC_ARCHIVE_EXECUTABLE] = univ.read_bytes()
    dist.check_archive(mac_zip(tmp_path, files))                      # arm64 archive accepts universal
    top = "mml-pc-1.0-macos-universal"
    dist.check_archive(mac_zip(tmp_path, files, top=top))
    thin = mac_files(app_bundle)
    with pytest.raises(dist.Refusal, match="not a universal"):
        dist.check_archive(mac_zip(tmp_path, thin, top=top))


@pytest.mark.parametrize("change, message", [
    (lambda f: f.update({"extract/SLUS_006.03": b"x"}), "not on the allow-list"),
    (lambda f: f.update({app_member("Contents/Resources/stray.txt"): b"x"}), "not on the allow-list"),
    (lambda f: f.pop("THIRD_PARTY_NOTICES.txt"), "missing from the archive"),
    (lambda f: f.pop(app_member("Contents/Info.plist")), "missing from the archive"),
    (lambda f: f.update({dist.MAC_ARCHIVE_EXECUTABLE: b"\x7fELF\x02" + bytes(60)}), "not a Mach-O executable"),
    (lambda f: f.update({dist.MAC_ARCHIVE_EXECUTABLE: thin_macho(0x01000007)}), "not an arm64 Mach-O"),
    (lambda f: f.update({app_member("Contents/PkgInfo"): b"APPLxxxx"}), "PkgInfo is not APPL"),
    (lambda f: f.update({"README-FIRST.txt": b"PS-X EXE\n"}), "PlayStation executable"),
    (lambda f: f.update({"LICENSE": b"\xff\xfe"}), "not UTF-8"),
])
def test_macos_zip_refuses_bad_members(app_bundle, tmp_path, change, message):
    files = mac_files(app_bundle)
    change(files)
    path = mac_zip(tmp_path, files)
    with pytest.raises(dist.Refusal, match=message):
        dist.check_archive(path)
    assert dist.main(["--check", str(path)]) == 1


def test_macos_zip_refuses_build_paths_and_bad_names(app_bundle, tmp_path, monkeypatch):
    files = mac_files(app_bundle)
    path = mac_zip(tmp_path, files)
    monkeypatch.setenv("HOME", str(tmp_path / "builder-home"))
    home_path = str(tmp_path / "builder-home") + "/src/x"
    files[app_member("Contents/Info.plist")] = files[app_member("Contents/Info.plist")].replace(
        b"</dict>", f"<key>XPath</key><string>{home_path}</string></dict>".encode())
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_archive(mac_zip(tmp_path, files))
    with pytest.raises(dist.Refusal, match="not a mml-pc"):
        dist.check_archive(mac_zip(tmp_path, mac_files(app_bundle),
                                   top="mml-pc-1.0-macos-x86_64", name="mml-pc-1.0-macos-x86_64.zip"))
    with pytest.raises(dist.Refusal, match="not executable"):
        notexec = tmp_path / "notexec"
        notexec.mkdir()
        bad = notexec / f"{TOP}.zip"
        date = time.gmtime(1764547200)[:6]
        with zipfile.ZipFile(bad, "w") as z:
            for name, data in sorted(mac_files(app_bundle).items()):
                info = zipfile.ZipInfo(f"{TOP}/{name}", date_time=date)
                info.create_system = 3
                info.external_attr = (stat.S_IFREG | 0o644) << 16
                z.writestr(info, data)
        dist.check_archive(bad)


def test_macos_zip_refuses_links_duplicates_and_oversize(app_bundle, tmp_path, monkeypatch):
    path = mac_zip(tmp_path, mac_files(app_bundle))
    with zipfile.ZipFile(path, "a") as z:
        link = zipfile.ZipInfo(f"{TOP}/LICENSE")
        link.create_system = 3
        link.external_attr = (stat.S_IFLNK | 0o777) << 16
        with pytest.warns(UserWarning, match="Duplicate name"):
            z.writestr(link, b"elsewhere")
    with pytest.raises(dist.Refusal, match="not a regular file"):
        dist.check_archive(path)
    path = mac_zip(tmp_path, mac_files(app_bundle))
    with zipfile.ZipFile(path, "a") as z:
        with pytest.warns(UserWarning, match="Duplicate name"):
            z.writestr(f"{TOP}/LICENSE", b"MIT")
    with pytest.raises(dist.Refusal, match="twice"):
        dist.check_archive(path)
    monkeypatch.setattr(dist, "MAX_MEMBER", 100)
    with pytest.raises(dist.Refusal, match="member cap"):
        dist.check_archive(mac_zip(tmp_path, mac_files(app_bundle)))


def test_macos_signed_bundle_is_verified_when_codesign_available(macho_stub, tmp_path):
    if not shutil.which("codesign"):
        pytest.skip("codesign not installed")
    out = tmp_path / "signed"
    assert macos_app.main(["--program", str(macho_stub), "--out", str(out), "--version", "1.0",
                           "--icns-method", "python"]) == 0
    bundle = out / f"{macos_app.app_identity()[0]}.app"
    files = mac_files(bundle)
    assert app_member("Contents/_CodeSignature/CodeResources") in files
    archive = mac_zip(tmp_path, files)
    assert len(dist.check_archive(archive)) == 8
    # a modified executable no longer matches the embedded signature
    data = bytearray(files[dist.MAC_ARCHIVE_EXECUTABLE])
    data[len(data) // 2] ^= 0xFF
    files[dist.MAC_ARCHIVE_EXECUTABLE] = bytes(data)
    tampered = tmp_path / "tampered"
    tampered.mkdir()
    with pytest.raises(dist.Refusal, match="Mega Man Legends.app"):
        dist.check_archive(mac_zip(tampered, files))


def test_macos_version_tag_and_relink_map(macho_stub, tmp_path, monkeypatch):
    def fake_git(*args):
        if args[:2] == ("rev-parse", "HEAD"):
            return "0123456789abcdef"
        if args[0] == "describe":
            return "v1.2.3-macos"
        return ""
    monkeypatch.setattr(dist, "git", fake_git)
    version, revision, warnings = dist.version_info(None, "macos")
    assert (version, revision, warnings) == ("1.2.3", "0123456789abcdef", [])

    if not shutil.which("ninja"):
        pytest.skip("ninja not installed")
    repo = tmp_path / "repo"
    (repo / "build/pc/release").mkdir(parents=True)
    (repo / "stub.c").write_text(STUB)
    (repo / "build/pc/build.ninja").write_text(
        "rule link\n  command = clang -O2 -Wl,-dead_strip -Wl,-S -o $out stub.c\n"
        "build build/pc/release/pc_game: link stub.c\n")
    subprocess.run(["ninja", "-f", "build/pc/build.ninja", "build/pc/release/pc_game"],
                   cwd=repo, check=True, capture_output=True)
    monkeypatch.setattr(dist, "ROOT", repo)
    work = tmp_path / "work"
    work.mkdir()
    mapf = dist.relink_with_map(work, "macos")
    assert mapf.name == "pc_game.macho.map" and mapf.is_file()
    text = mapf.read_text()
    assert text.startswith("# Path:") and "# Arch: arm64" in text and "# Object files:" in text
    assert not (work / "relink").exists()


def test_macos_packaging_flow_with_synthetic_bundle(macho_stub, tmp_path, monkeypatch, capsys):
    repo = tmp_path / "repo"
    (repo / "build/pc/release").mkdir(parents=True)
    (repo / "LICENSE").write_text("MIT\n")
    game = repo / "build/pc/release/pc_game"
    shutil.copyfile(macho_stub, game)
    mapf = tmp_path / "pc_game.macho.map"
    mapf.write_text("# Path: pc_game\n# Arch: arm64\n# Object files:\n[  0] linker synthesized\n")
    monkeypatch.setattr(dist, "ROOT", repo)
    monkeypatch.setattr(dist, "game_paths", lambda platform: (game, repo / "build/pc/build.ninja"))
    monkeypatch.setattr(dist, "up_to_date", lambda platform: None)
    monkeypatch.setattr(dist, "relink_with_map", lambda work, platform: (work.mkdir(parents=True, exist_ok=True), mapf)[1])

    def fake_notices(argv):
        out = Path(argv[argv.index("--out") + 1])
        assert argv[argv.index("--platform") + 1] == "macos"
        out.write_text("THIRD-PARTY NOTICES\n")
        return 0
    monkeypatch.setattr(dist.notices, "main", fake_notices)
    monkeypatch.setenv("HOME", str(tmp_path / "builder-home"))
    out = tmp_path / "distout"
    assert dist.main(["--platform", "macos", "--version", "1.0", "--out", str(out), "--no-sign"]) == 0
    archive = out / "mml-pc-1.0-macos-arm64.zip"
    assert archive.is_file() and Path(f"{archive}.sha256").read_text().startswith(dist.sha256_file(archive))
    assert len(dist.check_archive(archive)) == 7
    printed = capsys.readouterr().out
    assert "dist: Mach-O check:" in printed
    assert "code sign check: skipped (--no-sign)" in printed
    assert "dist: OK mml-pc-1.0-macos-arm64.zip" in printed


# --- notices.py --platform macos -------------------------------------------------------------------------------------

MAC_MAP = """# Path: pc_game
# Arch: arm64
# Object files:
[  0] linker synthesized
[  1] build/pc/obj/src/pc/game/pc_main.o
[  2] build/pc/libgame.a(game.o)
[  3] build/pc/libimgui.a(imgui.o)
[  4] build/pc/sdl3/install/lib/libSDL3.a(SDL.c.o)
[  5] build/pc/chdr/libchdr-static.a(chd.o)
[  6] build/pc/chdr/deps/lzma-25.01/libchdr-lzma.a(lzma.o)
[  7] build/pc/chdr/deps/miniz-3.1.1/libminiz.a(miniz.o)
[  8] build/pc/chdr/deps/zstd-1.5.7/libzstd.a(zstd.o)
[  9] /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/usr/lib/libSystem.tbd
[ 10] /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/usr/lib/libc++.tbd
[ 11] /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/System/Library/Frameworks/Cocoa.framework/Cocoa.tbd
[ 12] /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/System/Library/Frameworks/CoreAudio.framework/CoreAudio.tbd
[ 13] /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/System/Library/Frameworks/Metal.framework/Metal.tbd
# Sections:
# Address\tSize    \tSegment\tSection
"""


def test_macho_link_map_parsing_and_classification():
    archives, system = notices.macho_link_entries(MAC_MAP)
    assert archives["build/pc/sdl3/install/lib/libSDL3.a"] == {"SDL.c.o"}
    assert archives["build/pc/chdr/libchdr-static.a"] == {"chd.o"}
    assert notices.macho_archive_members(MAC_MAP) == archives
    assert len(system) == 5 and all(p.startswith("/Applications/Xcode") for p in system)
    comps = notices.classify(archives, "macos", system)
    assert set(comps) == {"project", "imgui", "sdl3", "libchdr", "lzma", "miniz", "zstd", "apple_system"}
    # unknown archives and non-system dylibs still fail closed on macOS
    for extra in ({"/opt/homebrew/lib/libSDL3.dylib": set()},
                  {"/opt/homebrew/Frameworks/Cocoa.framework/Cocoa.tbd": set()},
                  {"build/pc/libfoo.a": {"f.o"}},
                  {"/usr/lib/gcc/x86_64-linux-gnu/libstdc++.a": {"x.o"}}):
        with pytest.raises(notices.Refusal):
            notices.classify({**archives, **extra}, "macos", system)
    # a combined {path: members} mapping including Apple stubs classifies them too
    combined = {**archives, **{p: set() for p in system}}
    assert "apple_system" in notices.classify(combined, "macos")
    with pytest.raises(notices.Refusal, match="libfoo.a"):
        notices.classify({"build/pc/libfoo.a": {"f.o"}}, "macos", ())
    with pytest.raises(notices.Refusal, match="no '# Object files:'"):
        notices.macho_link_entries("Archive member included to satisfy reference by file (symbol)\n")
    with pytest.raises(notices.Refusal, match="unrecognized entry"):
        notices.macho_link_entries(MAC_MAP.replace("[  9] ", "[  9] weird-library\n[ 14] "))
    # Apple's compiler-rt archive from the Xcode toolchain (os_version_check) is system/toolchain-provided, like *.tbd
    crt = MAC_MAP.replace("# Sections:", "[ 14] /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/lib/clang/21/lib/darwin/libclang_rt.osx.a(os_version_check.c.o)\n# Sections:")
    crt_archives, crt_system = notices.macho_link_entries(crt)
    crt_comps = notices.classify(crt_archives, "macos", crt_system)
    assert "apple_system" in crt_comps


def test_apple_system_notice_accounts_for_frameworks_without_host_paths():
    archives, system = notices.macho_link_entries(MAC_MAP)
    comps = notices.classify(archives, "macos", system)
    text = notices.apple_system_section(comps)
    assert "Cocoa" in text and "CoreAudio" in text and "Metal" in text
    assert "libSystem" in text and "libc++" in text
    assert "No glibc, GCC runtime or MinGW-w64 runtime" in text
    assert "Linked system libraries: Cocoa, CoreAudio, Metal, libSystem, libc++" in text
    assert "/Applications/Xcode" not in text and str(notices.ROOT) not in text
    assert notices.host_paths(text) == []
    assert notices.toolchain_sections(comps, "macos", None) == []


def test_generate_macos_uses_macho_map_and_system_section(tmp_path, monkeypatch):
    mapf = tmp_path / "pc_game.macho.map"
    mapf.write_text(MAC_MAP)
    seen = {}

    def fake_sdl(members, sdl_build):
        seen["members"] = set(members)
        return notices.section("SDL 3", "fixture source", "zlib notice"), 0

    monkeypatch.setattr(notices, "sdl_section", fake_sdl)
    monkeypatch.setattr(notices, "chdr_sections", lambda comps: [])
    monkeypatch.setattr(notices, "imgui_sections", lambda: [])
    text, comps, nsdl = notices.generate(mapf, "macos", tmp_path / "sdl", tmp_path / "mingw")
    assert seen["members"] == {"SDL.c.o"} and nsdl == 0
    assert "components linked: sdl3, libchdr, lzma, miniz, zstd, imgui, apple_system." in text
    assert "THIRD-PARTY NOTICES for Mega Man Legends PC (macOS arm64)" in text
    assert "Apple system libraries and frameworks" in text
    assert "GNU C Library start files" not in text
    assert "MinGW-w64 runtime (CRT" not in text
    assert "SDL 3" in text and notices.host_paths(text) == []
    # Issue #19: the own FSR 1 MSL port carries AMD's MIT notice in the macOS release notices; no vendor file exists.
    assert "AMD FidelityFX Super Resolution 1" in text
    assert "Copyright (c) 2021 Advanced Micro Devices, Inc." in text
    assert "Permission is hereby granted" in text
    assert not any((ROOT / "src/pc/gpu/metal").glob("ffx*"))


def test_generate_macos_refuses_unknown_archive(tmp_path):
    mapf = tmp_path / "bad.map"
    mapf.write_text(MAC_MAP.replace("# Sections:", "[ 14] build/pc/libfoo.a(foo.o)\n# Sections:"))
    with pytest.raises(notices.Refusal, match="libfoo.a"):
        notices.generate(mapf, "macos", tmp_path / "sdl", tmp_path / "mingw")


def test_makefile_and_docs_name_dist_macos():
    make = (ROOT / "Makefile").read_text()
    assert re.search(r"^dist-macos: mac$", make, re.M)
    assert "tools/pc/dist.py --platform macos" in make
    assert "dist-macos: macOS-only" in make
    assert "make dist-macos" in make
    commands = (ROOT / "docs/commands.md").read_text() + "\n" + "\n".join(p.read_text() for p in sorted((ROOT / "docs/commands").glob("*.md")))
    assert "make dist-macos" in commands
    assert "Mach-O" in commands and "notariz" in commands
    audit = (ROOT / "docs/release-audit-1.0.md").read_text()
    assert "dist-macos" in audit and "notariz" in audit


# --- universal macOS archive and validation (issue #24) ---------------------------------------------------------------

def _universal_macho(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if cc is None:
        pytest.skip("no host C compiler")
    source = tmp_path / "stub.c"
    source.write_text(STUB)
    univ = tmp_path / "pc_game_universal"
    r = subprocess.run([cc, "-O2", "-arch", "arm64", "-arch", "x86_64", str(source), "-o", str(univ)],
                       capture_output=True, text=True, timeout=60)
    if r.returncode != 0:
        pytest.skip("compiler cannot build a universal Mach-O stub")
    return univ


def test_check_exe_arch_requirement_for_universal_and_thin(tmp_path):
    univ = _universal_macho(tmp_path)
    data = univ.read_bytes()
    assert set(dist.check_macho_arch(data, "univ", "universal")) == {"arm64", "x86_64"}
    assert set(dist.check_macho_arch(data, "univ", "x86_64")) == {"arm64", "x86_64"}
    assert dist.check_exe(univ, forbidden=["/nowhere"], expected="universal")[0] == "Mach-O"
    thin = tmp_path / "thin"
    thin.write_bytes(thin_macho(0x0100000C))
    with pytest.raises(dist.Refusal, match="not a universal"):
        dist.check_exe(thin, forbidden=["/nowhere"], expected="universal")
    with pytest.raises(dist.Refusal, match="not an x86_64"):
        dist.check_exe(thin, forbidden=["/nowhere"], expected="x86_64")
    assert dist.main(["--check-exe", str(univ), "--arch", "universal"]) == 0
    assert dist.main(["--check-exe", str(thin), "--arch", "universal"]) == 1


def test_macos_universal_packaging_flow_and_naming(tmp_path, monkeypatch, capsys):
    univ = _universal_macho(tmp_path)
    repo = tmp_path / "repo"
    (repo / "build/pc-universal/release").mkdir(parents=True)
    (repo / "LICENSE").write_text("MIT\n")
    game = repo / "build/pc-universal/release/pc_game"
    shutil.copyfile(univ, game)
    mapf = tmp_path / "pc_game.macho.map"
    mapf.write_text("# Path: pc_game\n# Arch: arm64\n# Object files:\n[  0] linker synthesized\n")
    monkeypatch.setattr(dist, "ROOT", repo)
    monkeypatch.setattr(dist, "game_paths", lambda platform, arch=None: (game, repo / "build/pc-universal/build.ninja"))
    monkeypatch.setattr(dist, "up_to_date", lambda platform, arch=None: None)
    monkeypatch.setattr(dist, "relink_with_map", lambda work, platform, arch=None: (work.mkdir(parents=True, exist_ok=True), mapf)[1])

    def fake_notices(argv):
        out = Path(argv[argv.index("--out") + 1])
        assert argv[argv.index("--platform") + 1] == "macos"
        assert argv[argv.index("--arch") + 1] == "universal"
        assert "--sdl-build" in argv
        out.write_text("THIRD-PARTY NOTICES universal\n")
        return 0
    monkeypatch.setattr(dist.notices, "main", fake_notices)
    monkeypatch.setenv("HOME", str(tmp_path / "builder-home"))
    out = tmp_path / "distout"
    assert dist.main(["--platform", "macos", "--arch", "universal", "--version", "1.0", "--out", str(out), "--no-sign"]) == 0
    archive = out / "mml-pc-1.0-macos-universal.zip"
    assert archive.is_file() and Path(f"{archive}.sha256").read_text().startswith(dist.sha256_file(archive))
    assert len(dist.check_archive(archive)) == 7
    with zipfile.ZipFile(archive) as z:
        readme = z.read("mml-pc-1.0-macos-universal/README-FIRST.txt").decode()
        notices_txt = z.read("mml-pc-1.0-macos-universal/THIRD_PARTY_NOTICES.txt").decode()
    assert "Mega Man Legends PC 1.0 (macOS universal (arm64 + x86_64))" in readme
    assert "Apple silicon or Intel" in readme and "macOS 11.0" in readme
    assert "THIRD-PARTY NOTICES universal" in notices_txt
    printed = capsys.readouterr().out
    assert "Mach-O check:" in printed and "arm64/x86_64" in printed and "(universal)" in printed
    assert "dist: OK mml-pc-1.0-macos-universal.zip" in printed


def test_macos_universal_package_refuses_thin_executable(tmp_path, monkeypatch, capsys):
    if shutil.which("clang") is None and shutil.which("cc") is None:
        pytest.skip("no host C compiler")
    cc = shutil.which("clang") or shutil.which("cc")
    source = tmp_path / "stub.c"
    source.write_text(STUB)
    thin = tmp_path / "pc_game_thin"
    r = subprocess.run([cc, "-O2", "-arch", "arm64", str(source), "-o", str(thin)], capture_output=True, text=True)
    if r.returncode != 0:
        pytest.skip("compiler cannot build an arm64 Mach-O stub")
    repo = tmp_path / "repo"
    (repo / "build/pc-universal/release").mkdir(parents=True)
    (repo / "LICENSE").write_text("MIT\n")
    game = repo / "build/pc-universal/release/pc_game"
    shutil.copyfile(thin, game)
    mapf = tmp_path / "m.map"
    mapf.write_text("# Path: pc_game\n# Arch: arm64\n# Object files:\n")
    monkeypatch.setattr(dist, "ROOT", repo)
    monkeypatch.setattr(dist, "game_paths", lambda platform, arch=None: (game, repo / "build/pc-universal/build.ninja"))
    monkeypatch.setattr(dist, "up_to_date", lambda platform, arch=None: None)
    monkeypatch.setattr(dist, "relink_with_map", lambda work, platform, arch=None: (work.mkdir(parents=True, exist_ok=True), mapf)[1])
    monkeypatch.setattr(dist.notices, "main", lambda argv: (Path(argv[argv.index("--out") + 1]).write_text("n\n"), 0)[1])
    out = tmp_path / "distout"
    assert dist.main(["--platform", "macos", "--arch", "universal", "--version", "1.0",
                      "--out", str(out), "--no-sign"]) == 1
    assert "not a universal" in capsys.readouterr().err
    assert not (out / "mml-pc-1.0-macos-universal.zip").exists()


def test_notices_universal_header_and_nested_slice_map(tmp_path, monkeypatch):
    mapf = tmp_path / "pc_game.macho.map"
    nested = MAC_MAP.replace("build/pc/", "build/pc-universal/arm64/")
    mapf.write_text(nested)
    archives, system = notices.macho_link_entries(nested)
    comps = notices.classify(archives, "macos", system)
    assert "project" in comps and "sdl3" in comps and "libchdr" in comps
    seen = {}

    def fake_sdl(members, sdl_build):
        seen["members"] = set(members)
        return notices.section("SDL 3", "fixture source", "zlib notice"), 0

    monkeypatch.setattr(notices, "sdl_section", fake_sdl)
    monkeypatch.setattr(notices, "chdr_sections", lambda comps: [])
    monkeypatch.setattr(notices, "imgui_sections", lambda: [])
    text, _, _ = notices.generate(mapf, "macos", tmp_path / "sdl", tmp_path / "mingw", arch="universal")
    assert seen["members"] == {"SDL.c.o"}
    assert "THIRD-PARTY NOTICES for Mega Man Legends PC (macOS universal (arm64 + x86_64))" in text
    assert "components linked: sdl3, libchdr, lzma, miniz, zstd, imgui, apple_system." in text


def test_makefile_and_docs_name_universal_macos():
    make = (ROOT / "Makefile").read_text()
    assert "mac-universal:" in make and "dist-macos-universal:" in make
    assert "dist.py --platform macos --arch $(mac_arch)" in make
    assert "MAC_ARCH" in make and "MAC_ARCHS" in make
    assert "universal" in make
    commands = (ROOT / "docs/commands.md").read_text() + "\n" + "\n".join(p.read_text() for p in sorted((ROOT / "docs/commands").glob("*.md")))
    assert "mac-universal" in commands and "macos-universal" in commands
    building = (ROOT / "docs/building-macos.md").read_text()
    assert "make mac-universal" in building and "universal" in building.lower()
    playing = (ROOT / "docs/playing-macos.md").read_text()
    assert "make mac-universal" in playing or "universal" in playing.lower()
