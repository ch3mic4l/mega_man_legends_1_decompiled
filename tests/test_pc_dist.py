"""tools/pc/dist.py (the release archive's allow-list check, its determinism) and tools/pc/notices.py (the link-map
classification, the notice cutting) on synthetic inputs; no build, no downloads (m7-relpack1)."""
import hashlib
import io
import json
import re
import sys
import tarfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import dist  # noqa: E402
import notices  # noqa: E402

# an x86-64 ELF whose SDL3 dlopen notes list libdecor-0.so.0, as the Linux release program must (m7-reldecor1)
sys.path.insert(0, str(ROOT / "tests"))
from test_pc_libdecor import GOOD as ELF  # noqa: E402


@pytest.mark.parametrize("suffix", ["o", "obj"])
def test_sdl_notice_sources_for_native_object_suffixes(tmp_path, monkeypatch, suffix):
    source = tmp_path / "sdl" / "src"
    source.mkdir(parents=True)
    unit, header = source / "SDL.c", source / "local.h"
    unit.write_text('#include "local.h"\n')
    header.write_text('/* Copyright 2026 Synthetic Notice Author. Permission to test. */\n')
    build = tmp_path / "build"
    build.mkdir()
    member = f"SDL.c.{suffix}"
    (build / "build.ninja").write_text(
        f"build CMakeFiles/SDL3-static.dir/src/{member}: C_COMPILER {unit}\n")
    monkeypatch.setattr(notices, "ROOT", tmp_path)
    monkeypatch.setattr(notices, "SDL_SRC", source.parent)
    files = notices.sdl_sources({member}, build)
    assert files == sorted([unit, header])
    assert any("Synthetic Notice Author" in block for block in notices.foreign_notices(files))
    with pytest.raises(notices.Refusal, match="without a source"):
        notices.sdl_sources({f"missing.c.{suffix}"}, build)


# the programs' names in the archives (m7-rel10name1)
LIN, WIN = dist.RELEASE_EXE["linux"], dist.RELEASE_EXE["windows"]


def notice(platform="linux", more=(), without=()):
    """A notices file with the title and source line of every component a program always holds, and of `more`."""
    titles = [t for t in (*dist.NOTICES_ALWAYS, *dist.NOTICES_PLATFORM[platform], *more) if t not in without]
    return "".join(f"===\n{t}, a licence\nSource: somewhere\n===\n\ntext\n" for t in titles).encode()


def good_files():
    return {LIN: ELF, "THIRD_PARTY_NOTICES.txt": notice(), "LICENSE": b"MIT\n", "README-FIRST.txt": b"hi\n"}


def write(tmp_path, files, top="mml-pc-1.0-linux-x86_64", extra=None, mode=None):
    path = tmp_path / f"{top}.tar.gz"
    with tarfile.open(path, "w:gz") as tar:
        d = tarfile.TarInfo(top)
        d.type = tarfile.DIRTYPE
        tar.addfile(d)
        for name, data in files.items():
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mode = len(data), (mode or {}).get(name, 0o755 if name == LIN else 0o644)
            tar.addfile(ti, io.BytesIO(data))
        for ti in extra or []:
            tar.addfile(ti)
    return path


def test_check_accepts_the_four_files(tmp_path):
    rows = dist.check_archive(write(tmp_path, good_files()))
    assert sorted(r[3].split("/", 1)[1] for r in rows) == sorted(dist.ALLOWED)


@pytest.mark.parametrize("change, message", [
    (lambda f: f.update({"extract/SLUS_006.03": b"x"}), "not on the allow-list"),
    (lambda f: f.update({"asm/main.s": b"x"}), "not on the allow-list"),
    (lambda f: f.update({"pc_game.map": b"x"}), "not on the allow-list"),
    (lambda f: f.pop("THIRD_PARTY_NOTICES.txt"), "missing from the archive"),
    (lambda f: f.update({LIN: b"PS-X EXE" + b"\0" * 64}), "not an x86-64 ELF"),
    (lambda f: f.update({"README-FIRST.txt": b"PS-X EXE\n"}), "PlayStation executable"),
    (lambda f: f.update({"LICENSE": b"\xff\xfe"}), "not UTF-8"),
])
def test_check_refuses(tmp_path, change, message):
    files = good_files()
    change(files)
    with pytest.raises(dist.Refusal, match=message):
        dist.check_archive(write(tmp_path, files))


def test_check_refuses_links_and_bad_names(tmp_path):
    link = tarfile.TarInfo("mml-pc-1.0-linux-x86_64/LICENSE")
    link.type, link.linkname = tarfile.SYMTYPE, "/etc/passwd"
    files = good_files()
    files.pop("LICENSE")
    with pytest.raises(dist.Refusal, match="not a regular file"):
        dist.check_archive(write(tmp_path, files, extra=[link]))
    with pytest.raises(dist.Refusal, match="not a mml-pc"):
        dist.check_archive(write(tmp_path, good_files(), top="game"))
    with pytest.raises(dist.Refusal, match="not executable"):
        dist.check_archive(write(tmp_path, good_files(), mode={LIN: 0o644}))


def test_build_archive_is_deterministic_and_passes(tmp_path):
    a, b = tmp_path / "a", tmp_path / "b"
    a.mkdir(), b.mkdir()
    top = "mml-pc-1.0-linux-x86_64"
    for d in (a, b):
        dist.build_archive(d / f"{top}.tar.gz", top, good_files(), 1764547200)
    assert (a / f"{top}.tar.gz").read_bytes() == (b / f"{top}.tar.gz").read_bytes()
    assert len(dist.check_archive(a / f"{top}.tar.gz")) == 4


MAP = """Archive member included to satisfy reference by file (symbol)

build/pc/libgame.a(a.o)        build/pc/obj/x.o (f)
/x/build/pc/sdl3/install/lib/libSDL3.a(SDL.c.o)
                              build/pc/libpcsdl.a(s.o) (SDL_Init)
/usr/lib/gcc/x86_64-linux-gnu/15/libstdc++.a(new_op.o)
                              build/pc/libimgui.a(imgui.o) (operator new)
{extra}
Discarded input sections
"""


def test_classify_known_and_unknown():
    comps = notices.classify(notices.archive_members(MAP.format(extra="")), "linux")
    assert set(comps) == {"project", "sdl3", "gccrt"}
    with pytest.raises(notices.Refusal, match="libfoo.a"):
        notices.classify(notices.archive_members(MAP.format(extra="/usr/lib/libfoo.a(f.o)  x.o (g)")), "linux")
    mingw = "/m/usr/lib/gcc/x86_64-w64-mingw32/13-posix/../../../../x86_64-w64-mingw32/lib/libmingwex.a(a.o)  x.o (g)"
    assert "mingw" in notices.classify(notices.archive_members(MAP.format(extra=mingw)), "windows")
    with pytest.raises(notices.Refusal):
        notices.classify(notices.archive_members(MAP.format(extra=mingw)), "linux")


def test_the_fsr1_port_brings_amd_s_licence():
    comps = notices.classify(notices.archive_members(MAP.format(extra="build/pc/libpcrt.a(fsr1.o)  x.o (g)")), "linux")
    (text,) = notices.fsr1_sections(comps)
    assert "a21ffb8f6c13233ba336352bdff293894c706575" in text
    body = text[text.index("Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.\n\nPermission is hereby granted"):]
    assert body.rstrip().endswith("THE SOFTWARE.") and " * " not in body
    assert notices.fsr1_sections(notices.classify(notices.archive_members(MAP.format(extra="")), "linux")) == []


def test_cut_and_marker_refusal(tmp_path):
    f = tmp_path / "h.h"
    f.write_text("x\n----------------------------\nALTERNATIVE A - MIT License\nCopyright (c) 2017 Sean Barrett\n"
                 "Permission is hereby granted\n----------------------------\nALTERNATIVE B\n")
    notices_root = notices.ROOT
    notices.ROOT = tmp_path
    try:
        text = notices.cut(f, r"^ALTERNATIVE A - MIT License", r"^-{20,}|^ALTERNATIVE B")
        assert text.splitlines() == ["ALTERNATIVE A - MIT License", "Copyright (c) 2017 Sean Barrett",
                                     "Permission is hereby granted"]
        with pytest.raises(notices.Refusal, match="not found"):
            notices.cut(f, r"^ALTERNATIVE C", r"^-")
    finally:
        notices.ROOT = notices_root


def test_foreign_notices_skip_sdl_own_header(tmp_path):
    f = tmp_path / "s.c"
    f.write_text("/*\n  Simple DirectMedia Layer\n  Copyright (C) 1997-2026 Sam Lantinga\n*/\n"
                 "/* Copyright (c) 1998-2021 Gareth McCaughan\n * permission notice */\nint x; /* COPYRIGHT_STRING */\n"
                 "// Public domain murmur3 32-bit hash algorithm\n")
    found = notices.foreign_notices([f])
    assert sorted(found) == ["Copyright (c) 1998-2021 Gareth McCaughan\npermission notice",
                             "Public domain murmur3 32-bit hash algorithm"]


# Invented PE32+ header; no executable or game bytes.
PE = bytearray(128)
PE[:2] = b"MZ"
PE[0x3c:0x40] = (64).to_bytes(4, "little")
PE[64:70] = b"PE\0\0\x64\x86"
PE[88:90] = b"\x0b\x02"


def windows_files():
    files = good_files()
    del files[LIN]
    return dict(files, **{WIN: bytes(PE), "THIRD_PARTY_NOTICES.txt": notice("windows")})


def windows_zip(tmp_path, files):
    top = "mml-pc-1.0-windows-x86_64"
    path = tmp_path / (top + ".zip")
    dist.build_zip(path, top, files, 1764547200)
    return path


def test_windows_zip_deterministic_and_allowed(tmp_path):
    path = windows_zip(tmp_path, windows_files())
    before = path.read_bytes()
    rows = dist.check_archive(path)
    assert {r[3].split("/", 1)[1] for r in rows} == set(windows_files())
    assert windows_zip(tmp_path, windows_files()).read_bytes() == before


@pytest.mark.parametrize("change, message", [
    (lambda f: f.update({"stray.dll": b"stray"}), "not on the allow-list"),
    (lambda f: f.update({"../LICENSE": b"stray"}), "not on the allow-list"),
    (lambda f: f.update({WIN: ELF}), "not an x86-64 PE"),
    (lambda f: f.pop("LICENSE"), "missing from the archive"),
    (lambda f: f.update({"README-FIRST.txt": b"PS-X EXE"}), "PlayStation executable"),
    (lambda f: f.update({"LICENSE": b"\xff"}), "not UTF-8"),
])
def test_windows_zip_refuses(tmp_path, change, message):
    files = windows_files()
    change(files)
    with pytest.raises(dist.Refusal, match=message):
        dist.check_archive(windows_zip(tmp_path, files))


def test_windows_zip_refuses_links_duplicates_and_oversize(tmp_path, monkeypatch):
    import zipfile
    import stat
    path = windows_zip(tmp_path, windows_files())
    with zipfile.ZipFile(path, "a") as z:
        link = zipfile.ZipInfo("mml-pc-1.0-windows-x86_64/LICENSE")
        link.create_system = 3
        link.external_attr = (stat.S_IFLNK | 0o777) << 16
        with pytest.warns(UserWarning, match="Duplicate name"):
            z.writestr(link, b"elsewhere")
    with pytest.raises(dist.Refusal, match="not a regular file"):
        dist.check_archive(path)
    path = windows_zip(tmp_path, windows_files())
    with zipfile.ZipFile(path, "a") as z:
        with pytest.warns(UserWarning, match="Duplicate name"):
            z.writestr("mml-pc-1.0-windows-x86_64/LICENSE", b"MIT")
    with pytest.raises(dist.Refusal, match="twice"):
        dist.check_archive(path)
    path = windows_zip(tmp_path, windows_files())
    monkeypatch.setattr(dist, "MAX_MEMBER", 100)
    with pytest.raises(dist.Refusal, match="member cap"):
        dist.check_archive(path)


# --- no build-host path in either notice (m7-winnotice1) -----------------------------------------------------------

def test_shown_paths_are_relative_or_symbolic(tmp_path, monkeypatch):
    monkeypatch.setattr(notices, "ROOT", tmp_path / "repo")
    mingw = tmp_path / "repo/bin/mingw-w64"
    assert notices.shown(mingw / "usr/share/doc/mingw-w64-common/copyright", mingw) == \
        "<MinGW-w64 prefix>/usr/share/doc/mingw-w64-common/copyright"
    assert notices.shown(tmp_path / "repo/tools/imgui/LICENSE.txt") == "tools/imgui/LICENSE.txt"
    assert notices.shown(Path("/usr/share/doc/libc6/copyright")) == "<system>/usr/share/doc/libc6/copyright"


@pytest.fixture
def glibc_sources(tmp_path, monkeypatch):
    monkeypatch.setattr(notices, "ROOT", tmp_path)
    host = tmp_path / "libc6/copyright"
    monkeypatch.setattr(notices, "LIBC_COPYRIGHT", host)
    host.parent.mkdir()
    host.write_text("Files: start\nLicense: LGPL-2.1+-with-link-exception\n\nOlder layout.\n")
    pin = tmp_path / "bin/glibc-link-exception"
    pin.parent.mkdir()
    (tmp_path / "tools").mkdir()
    return host, pin


GLIBC_HEADER = ("/* Synthetic notice.\n"
                "   In addition to the permissions in the GNU Lesser General Public\n"
                "   License, unlimited fixture permission.\n\n"
                "   Second paragraph.  */\n")


GLIBC_PIN_COMMIT = "0123456789abcdef0123456789abcdef01234567"
GLIBC_PIN_URL = f"https://raw.githubusercontent.com/owner/glibc/{GLIBC_PIN_COMMIT}/stdlib/atexit.c"


def write_glibc_pin(pin, text, url=GLIBC_PIN_URL):
    data = text.encode()
    pin.write_bytes(data)
    entry = {"name": pin.name, "url": url, "sha256": hashlib.sha256(data).hexdigest()}
    (notices.ROOT / "tools/tools.lock").write_text(json.dumps({"tools": [entry]}))


def test_glibc_host_paragraph_keeps_its_text_and_source(glibc_sources):
    host, pin = glibc_sources
    pin.write_text("unusable pin")
    host.write_text(host.read_text() + "License: LGPL-2.1+-with-link-exception\n"
                    " Host unlimited permission.\n .\n  Indented second paragraph.\n\nLicense: other\n")
    text, = notices.toolchain_sections({}, "linux", None)
    assert text == notices.section(
        "GNU C Library start files and libc_nonshared.a, LGPL-2.1+ with the link exception",
        "libc6/copyright (the host glibc; the C library itself, libc.so.6 and libm.so.6, is the system's shared "
        "library and is not part of this download)",
        "LGPL-2.1+-with-link-exception (glibc)\n\nHost unlimited permission.\n\n Indented second paragraph.")


def test_glibc_old_layout_uses_only_the_pinned_header(glibc_sources):
    _, pin = glibc_sources
    write_glibc_pin(pin, GLIBC_HEADER + "int outside_the_notice;\n")
    text, = notices.toolchain_sections({}, "linux", None)
    assert "\nSource: bin/glibc-link-exception (pinned glibc stdlib/atexit.c at commit 0123456789ab;" in text
    assert text.endswith("LGPL-2.1+-with-link-exception (glibc)\n\nSynthetic notice.\n"
                         "In addition to the permissions in the GNU Lesser General Public\n"
                         "License, unlimited fixture permission.\n\nSecond paragraph.\n")
    assert str(notices.ROOT) not in text


@pytest.mark.parametrize(("replacement", "error"), [(None, "cannot load"), (GLIBC_HEADER + "\n", "sha256 mismatch")])
def test_glibc_old_layout_refuses_missing_or_changed_pin(glibc_sources, replacement, error):
    _, pin = glibc_sources
    write_glibc_pin(pin, GLIBC_HEADER)
    if replacement is None:
        pin.unlink()
    else:
        pin.write_text(replacement)
    with pytest.raises(notices.Refusal, match=error + r".*tools/fetch\.py"):
        notices.toolchain_sections({}, "linux", None)


@pytest.mark.parametrize("source", [
    "/* unlimited */\n", GLIBC_HEADER.replace("unlimited", "fixture") + "/* unlimited outside the header */\n",
    GLIBC_HEADER.replace("*/", ""),
])
def test_glibc_old_layout_requires_exception_in_complete_header(glibc_sources, source):
    _, pin = glibc_sources
    write_glibc_pin(pin, source)
    with pytest.raises(notices.Refusal, match=r"text was not found.*tools/fetch\.py"):
        notices.toolchain_sections({}, "linux", None)


def test_glibc_malformed_host_paragraph_still_refuses(glibc_sources):
    host, pin = glibc_sources
    host.write_text("License: LGPL-2.1+-with-link-exception\n Broken paragraph.\n")
    write_glibc_pin(pin, GLIBC_HEADER)
    with pytest.raises(notices.Refusal, match="link exception text was not found"):
        notices.toolchain_sections({}, "linux", None)


def _toolchain_tree(root):
    """A fake MinGW-w64 prefix and host doc tree with the markers the toolchain sections cut."""
    rle = "GCC RUNTIME LIBRARY EXCEPTION\n\n1. ...\n\n4. No Weakening of GCC Copyleft.\n\nThe clause.\n\nAfter.\n"
    for rel, text in (("usr/share/doc/gcc-mingw-w64-base/copyright", rle),
                      ("usr/share/doc/mingw-w64-common/copyright", "Copyright (c) MinGW-w64 contributors\n")):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text(text)
    (root / ".installed").write_text("mingw-w64 12.0.0\n")


@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_toolchain_sources_name_no_host_path(tmp_path, monkeypatch, platform):
    repo = tmp_path / "home/someone/MML1"
    mingw = repo / "bin/mingw-w64"
    _toolchain_tree(mingw)
    monkeypatch.setattr(notices, "ROOT", repo)
    if platform == "linux":
        host = Path("/usr/share/doc/libc6/copyright")
        if not host.is_file():
            pytest.skip("no host glibc copyright file")
    try:
        parts = notices.toolchain_sections({"gccrt": {}}, platform, mingw)
    except notices.Refusal as e:  # a host without the Debian gcc copyright file
        pytest.skip(str(e))
    text = notices.HEADER.format(platform=platform, comps="gccrt") + "\n" + "\n".join(parts)
    assert str(tmp_path) not in text and "/home/" not in text
    assert notices.host_paths(text, mingw) == []
    if platform == "windows":
        assert "Source: <MinGW-w64 prefix>/usr/share/doc/mingw-w64-common/copyright" in text


@pytest.mark.parametrize("line", [
    "Source: /home/someone/MML1/bin/mingw-w64/usr/share/doc/gcc-mingw-w64-base/copyright",
    "Source: MinGW-w64 GCC: /opt/mingw/usr/share/doc/x/copyright",
    "Source: C:\\Users\\someone\\MML1\\bin\\x",
    "-- quoted text naming /home/someone/build/file.c",
    "Source: ~/MML1/tools/x",
])
def test_host_paths_refuses_absolute_and_home(line):
    text = notices.HEADER.format(platform="Linux", comps="sdl3") + "\n" + line + "\n"
    assert notices.host_paths(text) != []


def test_host_paths_allows_urls_and_quoted_system_paths():
    text = (notices.HEADER.format(platform="Windows", comps="sdl3") + "\nSource: https://example.org/SDL3.tar.gz (sha256 0)\n"
            "On Debian systems the GPL is in /usr/share/common-licenses/GPL-3.\nGNU/Linux\n"
            "Source: <system>/usr/share/doc/libc6/copyright\n")
    assert notices.host_paths(text) == []
    assert notices.host_paths(text + "x " + str(notices.ROOT) + "/build\n")  # the repo path itself, anywhere


def test_generate_refuses_a_host_path(tmp_path, monkeypatch):
    monkeypatch.setattr(notices, "classify", lambda *_: {"gccrt": {}})
    monkeypatch.setattr(notices, "archive_members", lambda _: {})
    monkeypatch.setattr(notices, "read", lambda _: "map")
    monkeypatch.setattr(notices, "chdr_sections", lambda _: [])
    monkeypatch.setattr(notices, "toolchain_sections",
                        lambda *_: [notices.section("x", "/home/someone/MML1/bin/mingw-w64/copyright", "body")])
    with pytest.raises(notices.Refusal, match="build-host path"):
        notices.generate(tmp_path / "m.map", "windows", tmp_path / "sdl", tmp_path / "mingw")


def _sdl_tree(root, wayland):
    src, build = root / "sdl3-src", root / "sdl3-build"
    for rel in ("LICENSE.txt", "src/hidapi/LICENSE-bsd.txt", "src/video/yuv2rgb/LICENSE"):
        (src / rel).parent.mkdir(parents=True, exist_ok=True)
        (src / rel).write_text("licence\n")
    (src / "src/video/stb_image.h").write_text("ALTERNATIVE A - MIT License\nmit\n----------------------\n")
    (src / "src/a.c").write_text("/* Copyright (c) 2020 Other Author\n * notice */\n")
    gen = build / "wayland-generated-protocols/xdg-shell-protocol.c"
    gen.parent.mkdir(parents=True)
    gen.write_text("/* Copyright (c) 2013 Wayland Author */\n")
    lines = [f"build CMakeFiles/SDL3-static.dir/src/a.c.o: C_COMPILER {src / 'src/a.c'}"]
    if wayland:
        lines.append(f"build CMakeFiles/SDL3-static.dir/wayland-generated-protocols/x.c.o: C_COMPILER {gen}")
    (build / "build.ninja").write_text("\n".join(lines) + "\n")
    return src, build


@pytest.mark.parametrize("wayland", [True, False])
def test_sdl_section_names_wayland_only_when_linked(tmp_path, monkeypatch, wayland):
    src, build = _sdl_tree(tmp_path, wayland)
    monkeypatch.setattr(notices, "ROOT", tmp_path)
    monkeypatch.setattr(notices, "SDL_SRC", src)
    monkeypatch.setattr(notices, "lock_url", lambda _: ("https://example.org/sdl.tar.gz", "0"))
    members = {"a.c.o"} | ({"x.c.o"} if wayland else set())
    text, n = notices.sdl_section(members, build)
    assert ("Wayland protocol code" in text) == wayland
    assert ("<SDL build>/wayland-generated-protocols/xdg-shell-protocol.c" in text) == wayland
    assert str(tmp_path) not in text


# m7-relpath1 (user ruling RP-Q2 (b), 2026-12-01): no shipped file holds the checkout's root or the builder's home directory


def test_build_paths_read_at_run_time(monkeypatch, tmp_path):
    home = tmp_path / "someone"
    home.mkdir()
    monkeypatch.setenv("HOME", str(home) + "/")
    paths = dist.build_paths()
    assert str(dist.ROOT) in paths and str(home) in paths
    assert "" not in paths and "/" not in paths and all(not p.endswith("/") for p in paths)


@pytest.mark.parametrize("member, where", [(LIN, "root"), (LIN, "home"), ("README-FIRST.txt", "home"),
                                           ("THIRD_PARTY_NOTICES.txt", "root")])
def test_check_refuses_a_build_path(tmp_path, monkeypatch, member, where):
    home = tmp_path / "builder-home"
    monkeypatch.setenv("HOME", str(home))
    files = good_files()
    path = str(dist.ROOT) if where == "root" else str(home)
    files[member] += f"/* {path}/disks/us/MML.cue */".encode()
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_archive(write(tmp_path, files))
    # the same archive passes a check told about other paths only
    dist.check_archive(write(tmp_path, files), forbidden=["/nowhere/else"])


def test_embedded_paths():
    assert dist.embedded_paths(b"x/home/a/repo/y", ["/home/a/repo", "/home/b"]) == ["/home/a/repo"]
    assert dist.embedded_paths(b"nothing", ["/home/a"]) == []


def test_readme_names_the_glibc_minimum():
    assert dist.glibc_example("2.43") == ", e.g. Ubuntu 26.04 or newer"
    assert dist.glibc_example("2.99") == ""
    text = dist.README.format(version="1.0", revision="x", glibc="2.43", glibc_example=dist.glibc_example("2.43"), features="")
    assert "glibc 2.43 or newer, e.g. Ubuntu 26.04 or newer" in text


@pytest.mark.parametrize("member, where, wide", [(WIN, "root", False), (WIN, "home", True),
                                                 ("README-FIRST.txt", "home", False), ("THIRD_PARTY_NOTICES.txt", "root", False)])
def test_windows_zip_refuses_a_build_path(tmp_path, monkeypatch, member, where, wide):
    # m7-winproof1: the Windows zip ships the release exe build/win/release/pc_game.exe and gets dist-linux's build-path refusal
    # (relpath1); the exe is also searched for UTF-16LE wide strings
    home = tmp_path / "builder-home"
    monkeypatch.setenv("HOME", str(home))
    files = windows_files()
    path = (str(dist.ROOT) if where == "root" else str(home)) + "/disks/us"
    files[member] += path.encode("utf-16-le") if wide else path.encode()
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_archive(windows_zip(tmp_path, files))
    dist.check_archive(windows_zip(tmp_path, files), forbidden=["/nowhere/else"])


def test_windows_zip_ships_the_release_exe(tmp_path, monkeypatch):
    monkeypatch.setenv("HOME", str(tmp_path / "builder-home"))
    assert dist.game_paths("linux")[0] == dist.ROOT / "build/pc/release/pc_game"
    assert dist.game_paths("windows")[0] == dist.ROOT / "build/win/release/pc_game.exe"
    files = windows_files()
    files[WIN] += "C:\\MML1\\mml".encode("utf-16-le")     # a Windows-side path is no build path
    rows = dist.check_archive(windows_zip(tmp_path, files))
    assert {r[3].split("/", 1)[1] for r in rows} == set(files)


def pe_blob(body=b""):
    """A synthetic PE-like image: MZ, e_lfanew at 0x3C pointing at `PE\\0\\0` with machine 0x8664 (x86-64), then `body`."""
    head = bytearray(0x80)
    head[:2] = b"MZ"
    head[0x3C:0x40] = (0x40).to_bytes(4, "little")
    head[0x40:0x46] = b"PE\0\0\x64\x86"
    return bytes(head) + body


def test_check_exe_on_a_pe_like_blob(tmp_path):
    """m7-relpath1fix1: --check-exe takes the Windows release exe (PE) as well as an ELF; a build path as UTF-8 or as a UTF-16LE wide
    string is refused, the clean blob passes; not an executable is refused."""
    forbidden = ["/home/a/repo", "/home/a"]
    clean = tmp_path / "clean.exe"
    clean.write_bytes(pe_blob(b"pc_game: data root: %s\0"))
    assert dist.check_exe(clean, forbidden) == ("PE", forbidden)
    for i, body in enumerate((b"x/home/a/repo/src/pc/game/pc_main.c\0", "C:/x/home/a/y".encode("utf-16-le"))):
        bad = tmp_path / f"bad{i}.exe"
        bad.write_bytes(pe_blob(body))
        with pytest.raises(dist.Refusal, match="holds the build path /home/a"):
            dist.check_exe(bad, forbidden)
    other = tmp_path / "i386.exe"
    other.write_bytes(pe_blob()[:0x44] + b"\x4c\x01" + pe_blob()[0x46:])     # machine i386: refused
    for blob in (other, tmp_path / "text.txt"):
        if not blob.exists():
            blob.write_bytes(b"MZ not a PE")
        with pytest.raises(dist.Refusal, match="not an x86-64 ELF or PE"):
            dist.check_exe(blob, forbidden)
    elf = tmp_path / "elf"
    elf.write_bytes(b"\x7fELF\x02" + bytes(13) + b"\x3e\x00" + bytes(8))
    assert dist.check_exe(elf, forbidden)[0] == "ELF"


def test_check_exe_cli(tmp_path, capsys):
    exe = tmp_path / "pc_game.exe"
    exe.write_bytes(pe_blob())
    assert dist.main(["--check-exe", str(exe)]) == 0
    assert "(PE) holds none of" in capsys.readouterr().out
    exe.write_bytes(pe_blob(str(dist.ROOT).encode()))
    assert dist.main(["--check-exe", str(exe)]) == 1


def test_windows_dist_refuses_a_pe_link_time(tmp_path, monkeypatch, capsys):
    """m7-winrepro2: packaging refuses a Windows exe whose PE TimeDateStamp is not 0, before the relink; a zero one goes on."""
    exe = tmp_path / "pc_game.exe"
    monkeypatch.setattr(dist, "game_paths", lambda platform: (exe, tmp_path / "build.ninja"))
    monkeypatch.setattr(dist, "up_to_date", lambda platform: None)

    def relink(work, platform):
        raise dist.Refusal("relink reached")
    monkeypatch.setattr(dist, "relink_with_map", relink)
    package = ["--platform", "windows", "--version", dist.version20.load()[0], "--out", str(tmp_path / "out")]

    exe.write_bytes(pe_blob())
    assert dist.main(package) == 1
    assert "does not call itself 2." in capsys.readouterr().err
    exe.write_bytes(pe_blob(dist.version20.label().encode() + b"\0"))
    assert dist.main(package) == 1
    assert "relink reached" in capsys.readouterr().err
    for at in range(0x48, 0x4C):                    # each byte of the field: e_lfanew 0x40 + signature 4 + 4
        blob = bytearray(pe_blob())
        blob[at] = 1
        exe.write_bytes(blob)
        assert dist.main(package) == 1
        assert "holds the PE link time" in capsys.readouterr().err
    for at in (0x47, 0x4C):                         # its neighbours are not the link time
        blob = bytearray(pe_blob())
        blob[at] = 1
        exe.write_bytes(blob)
        dist.check_link_time(exe)
    exe.write_bytes(b"MZ not a PE")
    with pytest.raises(dist.Refusal, match="not an x86-64 PE"):
        dist.check_link_time(exe)


def test_the_version_is_the_list_s_and_the_program_s(monkeypatch):
    """m7-testbuild20a: the archive's version, config/pc_version.yaml and the label inside the program are the same, else no archive."""
    sha = "0123456789abcdef0123456789abcdef01234567"
    monkeypatch.setenv(dist.version20.build_rev.ENV, sha)
    monkeypatch.setattr(dist, "git", lambda *args: sha if args[0] == "rev-parse" else "")
    listed = dist.version20.load()[0]
    label = f"{listed} ({sha[:12]})"
    game = b"x\0" + label.encode() + b"\0y"
    default = dist.version_info(None)[0]
    assert default == f"{listed}-{sha[:12]}" and dist.version_info(listed)[0] == listed
    for version in (listed, default, listed + "-dirty"):
        assert dist.check_label(game, "pc_game", version) == label
    for version in ("1.0", "2.0", listed + "-ffffffffffff"):
        with pytest.raises(dist.Refusal, match="config/pc_version.yaml says"):
            dist.check_label(game, "pc_game", version)
    for other in (b"", label.encode(), game.replace(b"0123", b"1123"), game.replace(b")", b"+dirty)")):
        with pytest.raises(dist.Refusal, match="does not call itself"):
            dist.check_label(other, "pc_game", listed)


def test_readmes_say_what_the_build_is_and_holds():
    version, rows = dist.version20.load()
    features = dist.version20.feature_text(rows)
    linux = dist.README.format(version=version, revision="abc", glibc="2.43", glibc_example="", features=features)
    windows = dist.README_WINDOWS.format(version=version, revision="abc", features=features)
    for text in (linux, windows):
        assert text.startswith(f"Mega Man Legends PC {version} (") and "2.0 test build" in text and "Source revision: abc" in text
        assert features in text and "Beside an installed 1.0" in text and "--version" in text
        assert "config-2.0.ini" in text and "card1-2.0.mcd" in text
        assert max(map(len, text.split("Close 1.0 before")[0].splitlines())) <= 80


def test_link_time_refuses_a_truncated_pe_header(tmp_path):
    """m7-distpe1: a PE image cut short inside the TimeDateStamp (e_lfanew 0x40, field at 0x48-0x4B) is refused, not read as
    stamp 0; a full zero stamp still passes and a nonzero one is still refused."""
    exe = tmp_path / "pc_game.exe"
    for end in range(0x48, 0x4C):                   # cut inside the field (and right at its start)
        exe.write_bytes(pe_blob()[:end])
        with pytest.raises(dist.Refusal, match="PE header is truncated"):
            dist.check_link_time(exe)
    exe.write_bytes(pe_blob()[:0x4C])               # the field complete and 0: passes
    dist.check_link_time(exe)
    blob = bytearray(pe_blob()[:0x4C])
    blob[0x4B] = 1
    exe.write_bytes(blob)
    with pytest.raises(dist.Refusal, match="holds the PE link time"):
        dist.check_link_time(exe)


# --- the program's name in the archives (m7-rel10name1, user 2026-12-04) --------------------------------------------

def test_release_names_and_executable_bits(tmp_path):
    assert (LIN, WIN) == ("Mega Man Legends", "Mega Man Legends.exe")
    top = "mml-pc-1.0-linux-x86_64"
    dist.build_archive(tmp_path / f"{top}.tar.gz", top, good_files(), 1764547200)
    with tarfile.open(tmp_path / f"{top}.tar.gz") as tar:
        modes = {ti.name.split("/", 1)[1]: ti.mode for ti in tar if "/" in ti.name}
    assert modes == {LIN: 0o755, "THIRD_PARTY_NOTICES.txt": 0o644, "LICENSE": 0o644, "README-FIRST.txt": 0o644}
    import zipfile
    with zipfile.ZipFile(windows_zip(tmp_path, windows_files())) as z:
        modes = {i.filename.split("/", 1)[1]: i.external_attr >> 16 & 0o777 for i in z.infolist()}
    assert modes == {WIN: 0o755, "THIRD_PARTY_NOTICES.txt": 0o644, "LICENSE": 0o644, "README-FIRST.txt": 0o644}


def test_check_refuses_the_pre_rename_archives(tmp_path):
    """The tag candidates before the rename shipped pc_game / pc_game.exe: --check refuses them (not on the allow-list)."""
    files = good_files()
    files["pc_game"] = files.pop(LIN)
    with pytest.raises(dist.Refusal, match="pc_game: not on the allow-list"):
        dist.check_archive(write(tmp_path, files, mode={"pc_game": 0o755}))
    files = windows_files()
    files["pc_game.exe"] = files.pop(WIN)
    with pytest.raises(dist.Refusal, match="pc_game.exe: not on the allow-list"):
        dist.check_archive(windows_zip(tmp_path, files))


def test_readmes_quote_the_program_name():
    linux = dist.README.format(version="1.0", revision="x", glibc="2.43", glibc_example="", features="")
    windows = dist.README_WINDOWS.format(version="1.0", revision="x", features="")
    for text in (linux, windows):
        assert "pc_game" not in text
    assert 'run ./"Mega Man Legends" (no arguments)' in linux
    assert './"Mega Man Legends" --play --headless --frames 2 --card1-scratch --chd' in linux
    assert './"Mega Man Legends" --install-desktop once' in linux and "Allow Launching" in linux
    assert 'Double-click "Mega Man Legends.exe"' in windows
    assert '& ".\\Mega Man Legends.exe" --play --headless --frames 2 --card1-scratch' in windows


# m7-carrysweep4 (distglibc1 review #1): the glibc notice label comes from the tools.lock URL, never a hand-written version.
def test_glibc_label_follows_a_pin_bump(glibc_sources):
    _, pin = glibc_sources
    bumped = "fedcba9876543210fedcba9876543210fedcba98"
    write_glibc_pin(pin, GLIBC_HEADER, GLIBC_PIN_URL.replace(GLIBC_PIN_COMMIT, bumped).replace("stdlib/atexit.c", "csu/atexit.c"))
    text, = notices.toolchain_sections({}, "linux", None)
    assert "(pinned glibc csu/atexit.c at commit fedcba987654;" in text
    assert "0123456789ab" not in text and "2.39" not in text


@pytest.mark.parametrize("url", [
    GLIBC_PIN_URL,                                                                           # nested path, 40-hex commit
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/atexit.c",           # file at the repository root
    f"https://raw.githubusercontent.com/my-org.x/glibc/{GLIBC_PIN_COMMIT}/sysdeps/x86_64/start-1.c",
])
def test_glibc_pin_label_accepts_raw_commit_urls(url):
    path = url.split(GLIBC_PIN_COMMIT + "/", 1)[1]
    assert notices.glibc_pin_label(url) == f"pinned glibc {path} at commit 0123456789ab"


@pytest.mark.parametrize("url", [
    "https://example.org/atexit.c",                                                          # another host
    "https://raw.githubusercontent.com/bminor/glibc/release/2.39/master/stdlib/atexit.c",    # a branch, not a commit
    "https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/stdlib/atexit.c",             # a tag name
    "https://raw.githubusercontent.com/bminor/glibc/0123456789ab/stdlib/atexit.c",           # a short commit
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT.upper()}/stdlib/atexit.c",  # not lower-case hex
    f"https://raw.githubusercontent.com/bminor/musl/{GLIBC_PIN_COMMIT}/stdlib/atexit.c",     # another repository
    f"http://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/stdlib/atexit.c",     # not https
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/stdlib/atexit.c?x=1",  # a query
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/stdlib/atexit.c#L1",   # a fragment
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/../atexit.c",         # a dot segment
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/stdlib/atexit.h",     # not a C source
    f"https://raw.githubusercontent.com/bminor/glibc/{GLIBC_PIN_COMMIT}/stdlib//atexit.c",    # an empty segment
    "",
])
def test_glibc_pin_label_refuses_other_forms(url):
    with pytest.raises(notices.Refusal, match="not a pinned glibc source"):
        notices.glibc_pin_label(url)


def test_glibc_old_layout_refuses_an_unpinned_url(glibc_sources):
    _, pin = glibc_sources
    write_glibc_pin(pin, GLIBC_HEADER, "https://example.org/atexit.c")
    with pytest.raises(notices.Refusal, match="cannot load bin/glibc-link-exception: .*not a pinned glibc source"):
        notices.toolchain_sections({}, "linux", None)


# --- the notices an archive must hold (m7-winvk20a) -------------------------------------------------------------------

def archive_with(tmp_path, platform, marks, text):
    files = good_files() if platform == "linux" else windows_files()
    files[LIN if platform == "linux" else WIN] += b"\0".join(marks)
    files["THIRD_PARTY_NOTICES.txt"] = text
    return (write if platform == "linux" else windows_zip)(tmp_path, files)


BY_MARK = dict(dist.NOTICES_BY_MARK)


@pytest.mark.parametrize("platform", ["linux", "windows"])
@pytest.mark.parametrize("title", [*dist.NOTICES_ALWAYS, None])
def test_check_refuses_a_missing_notice(tmp_path, platform, title):
    title = title or dist.NOTICES_PLATFORM[platform][0]
    with pytest.raises(dist.Refusal, match=f"no notice for {re.escape(title)}, which"):
        dist.check_archive(archive_with(tmp_path, platform, [], notice(platform, without=[title])))


@pytest.mark.parametrize("platform", ["linux", "windows"])
@pytest.mark.parametrize("title", list(BY_MARK))
def test_check_wants_the_notice_of_what_the_program_holds(tmp_path, platform, title):
    """FSR 1 and the Vulkan headers: refused without their notice when the program holds them, not asked for when it does not."""
    with pytest.raises(dist.Refusal, match=f"no notice for {re.escape(title)}, which"):
        dist.check_archive(archive_with(tmp_path, platform, [BY_MARK[title]], notice(platform)))
    dist.check_archive(archive_with(tmp_path, platform, [BY_MARK[title]], notice(platform, [title])))
    dist.check_archive(archive_with(tmp_path, platform, [], notice(platform)))      # a 1.0 program


def test_a_name_in_the_text_is_no_notice(tmp_path):
    """Only a section's title line counts: not a mention, not a longer name."""
    for text in (b"components linked: Vulkan-Headers.\n", b"Vulkan-Headersish\nSource: x\n", b"Vulkan-Headers\n"):
        with pytest.raises(dist.Refusal, match="no notice for Vulkan-Headers"):
            dist.check_archive(archive_with(tmp_path, "windows", [BY_MARK["Vulkan-Headers"]], notice("windows") + text))


def test_the_check_exits_1_and_names_the_notice(tmp_path, capsys):
    path = archive_with(tmp_path, "windows", list(BY_MARK.values()), notice("windows"))
    assert dist.main(["--check", str(path)]) == 1
    assert "no notice for FidelityFX Super Resolution 1, Vulkan-Headers" in capsys.readouterr().err


def test_marks_and_titles_are_those_of_the_sources():
    source = (dist.ROOT / "tools/pc/notices.py").read_text()
    for title in (*dist.NOTICES_ALWAYS, *sum(dist.NOTICES_PLATFORM.values(), ()), *BY_MARK):
        assert re.search(r'section\(\s*f?"' + re.escape(title) + r"(?![A-Za-z0-9])", source), title
    for title, name in (("FidelityFX Super Resolution 1", "features/options/option_table.c"), ("Vulkan-Headers", "gpu/vk/vk_device.c")):
        assert BY_MARK[title].decode() in (dist.ROOT / "src/pc" / name).read_text()


def test_generated_notices_hold_the_vulkan_headers(tmp_path, monkeypatch):
    """A link with the Vulkan start-up in it gets the headers' section and their name in the list of components; without it neither."""
    import vk_sdk
    lic = tmp_path / "sdk/licenses/Vulkan-Headers"
    (lic / "LICENSES").mkdir(parents=True)
    (lic / "LICENSE.md").write_text("Apache-2.0 OR MIT\n")
    (lic / "LICENSES/MIT.txt").write_text("Permission is hereby granted\n")
    monkeypatch.setattr(vk_sdk, "sdk_dir", lambda _: tmp_path / "sdk")
    monkeypatch.setattr(notices, "sdl_section", lambda *_: ("", 0))
    for name in ("chdr_sections", "imgui_sections", "toolchain_sections"):
        monkeypatch.setattr(notices, name, lambda *_: [])
    link = tmp_path / "x.map"
    for member, there in (("vk_device.o", True), ("present.o", False)):
        link.write_text(MAP.format(extra=f"build/win/libpcrt.a({member})  x.o (g)"))
        text, _, _ = notices.generate(link, "windows", tmp_path / "sdl", tmp_path / "mingw")
        assert ("\nVulkan-Headers (Khronos Group), used under the MIT licence" in text) == there
        assert (", vulkan-headers." in text) == there and ("Permission is hereby granted" in text) == there
