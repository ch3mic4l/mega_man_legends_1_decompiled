"""tools/pc/dist.py (the release archive's allow-list check, its determinism) and tools/pc/notices.py (the link-map
classification, the notice cutting) on synthetic inputs; no build, no downloads (m7-relpack1)."""
import hashlib
import io
import json
import re
import struct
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


REAL_TEXTS, REAL_PLATFORM_TEXTS = dist.NOTICE_TEXTS, dist.NOTICE_TEXTS_PLATFORM


def licence(title):
    """An invented licence text of three paragraphs, another one for every title."""
    return f"Copyright of {title}\n\nPermission is granted for {title}.\n\nNo warranty for {title}."


@pytest.fixture(autouse=True)
def invented_texts(monkeypatch):
    """dist.py's table with the invented texts' hashes; the real table is compared with the pinned sources further down."""
    monkeypatch.setattr(dist, "NOTICE_TEXTS", {title: (platforms, (hashlib.sha256(licence(title).encode()).hexdigest(),))
                                               for title, (platforms, _) in REAL_TEXTS.items()})
    monkeypatch.setattr(dist, "NOTICE_TEXTS_PLATFORM", {})


def always(platform):
    return [title for title, (platforms, _) in REAL_TEXTS.items() if platform in platforms and title not in dist.NOTICES_BY_MARK]


def notice(platform="linux", more=(), without=(), bodies=None):
    """A notices file, as tools/pc/notices.py writes it, of the components a program always holds and of `more`; `bodies` replaces texts."""
    text = notices.HEADER.format(platform=platform.capitalize(), comps="x") + "\n" + "\n".join(
        notices.section(t, "somewhere", (bodies or {}).get(t, licence(t))) for t in (*always(platform), *more) if t not in without)
    return (text.rstrip() + "\n").encode()


LICENSE = (ROOT / "LICENSE").read_bytes()


def readme(platform="linux", version="1.0"):
    return dist.readme_text(platform, version, "0123456789abcdef0123456789abcdef01234567", "2.43").encode()


def good_files():
    return {LIN: ELF, "THIRD_PARTY_NOTICES.txt": notice(), "LICENSE": LICENSE, "README-FIRST.txt": readme()}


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
PE = bytearray(160)
PE[:2] = b"MZ"
PE[0x3c:0x40] = (64).to_bytes(4, "little")
PE[64:70] = b"PE\0\0\x64\x86"
PE[70:72] = (1).to_bytes(2, "little")                  # one section
PE[84:86] = (8).to_bytes(2, "little")                  # its header follows 8 bytes of optional header
PE[88:90] = b"\x0b\x02"
PE[112:120] = (16).to_bytes(4, "little") + (144).to_bytes(4, "little")      # 16 bytes at 144


def windows_files():
    files = good_files()
    del files[LIN]
    return dict(files, **{WIN: bytes(PE), "THIRD_PARTY_NOTICES.txt": notice("windows"), "README-FIRST.txt": readme("windows")})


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
            z.writestr("mml-pc-1.0-windows-x86_64/LICENSE", LICENSE)
    with pytest.raises(dist.Refusal, match="twice"):
        dist.check_archive(path)
    path = windows_zip(tmp_path, windows_files())
    monkeypatch.setattr(dist, "MAX_MEMBER", 100)
    with pytest.raises(dist.Refusal, match="member cap"):
        dist.check_archive(path)


# --- the size of a member and what a program holds besides empty memory (m7-distcap20a) -------------------------------
# The figures are written down here, not taken from dist.py: a changed limit there turns these tests red.

MIB = 1 << 20
FILLED = 21 * MIB


def package(tmp_path, platform, program=None, **changed):
    files = good_files() if platform == "linux" else windows_files()
    if program is not None:
        files[LIN if platform == "linux" else WIN] = program
    return (write if platform == "linux" else windows_zip)(tmp_path, dict(files, **changed))


def refused(path, capsys):
    """What `dist.py --check`, the call of the packaging job, says when it refuses `path`."""
    assert dist.main(["--check", str(path)]) == 1
    return capsys.readouterr().err


@pytest.mark.parametrize("platform, head, cap", [("windows", bytes(PE), 128), ("linux", ELF, 64)])
def test_a_program_of_empty_memory_passes_up_to_its_cap(tmp_path, capsys, platform, head, cap):
    assert dist.main(["--check", str(package(tmp_path, platform, head.ljust(cap * MIB, b"\0")))]) == 0
    capsys.readouterr()
    path = package(tmp_path, platform, head.ljust(cap * MIB + 1, b"\0"))
    assert f"over the {cap} MiB member cap" in refused(path, capsys)


@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_another_member_keeps_the_64_mib_cap(tmp_path, capsys, platform):
    path = package(tmp_path, platform, LICENSE=LICENSE.ljust(64 * MIB + 1, b"\0"))
    assert "LICENSE: over the 64 MiB member cap" in refused(path, capsys)


@pytest.mark.parametrize("platform, head", [("windows", bytes(PE)), ("linux", ELF)])
def test_a_program_that_is_not_empty_memory_is_refused(tmp_path, capsys, platform, head):
    """Full blocks up to the limit pass, one more byte does not; so little as one byte in each 4096 counts as data."""
    full = head.ljust(4096, b"\0") + b"\1" * (FILLED - 4096)
    assert dist.main(["--check", str(package(tmp_path, platform, full))]) == 0
    capsys.readouterr()
    sparse = head.ljust(4096, b"\0") + (bytes(4095) + b"\1") * (FILLED // 4096)
    for program, held in ((full + b"\1", FILLED + 1), (sparse, FILLED + 4096)):
        assert f"{held} bytes in blocks that are not empty" in refused(package(tmp_path, platform, program), capsys)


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


def plant(files, member, data):
    """`data` in a member that is still whole: behind a program, in a readme's body, in a notice's Source line."""
    at = {"README-FIRST.txt": b"\n\n", "THIRD_PARTY_NOTICES.txt": b"\nSource: "}.get(member)
    files[member] = files[member].replace(at, at + data + (b"\n\n" if at == b"\n\n" else b" "), 1) if at else files[member] + data


@pytest.mark.parametrize("member, where", [(LIN, "root"), (LIN, "home"), ("README-FIRST.txt", "home"),
                                           ("THIRD_PARTY_NOTICES.txt", "root")])
def test_check_refuses_a_build_path(tmp_path, monkeypatch, member, where):
    home = tmp_path / "builder-home"
    monkeypatch.setenv("HOME", str(home))
    files = good_files()
    path = str(dist.ROOT) if where == "root" else str(home)
    plant(files, member, f"/* {path}/disks/us/MML.cue */".encode())
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_archive(write(tmp_path, files))
    # the same archive passes a check told about other paths only
    if member == "README-FIRST.txt":                 # still not our readme
        with pytest.raises(dist.Refusal, match="is not ours"):
            dist.check_archive(write(tmp_path, files), forbidden=["/nowhere/else"])
    else:
        dist.check_archive(write(tmp_path, files), forbidden=["/nowhere/else"])


def test_embedded_paths():
    assert dist.embedded_paths(b"x/home/a/repo/y", ["/home/a/repo", "/home/b"]) == ["/home/a/repo"]
    assert dist.embedded_paths(b"nothing", ["/home/a"]) == []


def test_readme_names_the_glibc_minimum():
    assert dist.glibc_example("2.43") == ", e.g. Ubuntu 26.04 or newer"
    assert dist.glibc_example("2.99") == ""
    text = dist.readme_text("linux", "1.0", "x", "2.43")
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
    plant(files, member, path.encode("utf-16-le") if wide else path.encode())
    with pytest.raises(dist.Refusal, match="holds the build path"):
        dist.check_archive(windows_zip(tmp_path, files))
    if member == "README-FIRST.txt":                 # still not our readme
        with pytest.raises(dist.Refusal, match="is not ours"):
            dist.check_archive(windows_zip(tmp_path, files), forbidden=["/nowhere/else"])
    else:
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
    """A synthetic PE-like image: MZ, e_lfanew at 0x3C pointing at `PE\\0\\0` with machine 0x8664 (x86-64) and one empty section, then
    `body`."""
    head = bytearray(0x80)
    head[0x46] = 1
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
    elf.write_bytes(ELF)
    assert dist.check_exe(elf, forbidden)[0] == "ELF"
    elf.write_bytes(ELF[:-1])                       # what is cut off cannot be searched (m7-winvk20afix1)
    with pytest.raises(dist.Refusal, match="cut short"):
        dist.check_exe(elf, forbidden)
    with pytest.raises(dist.Refusal, match="no build path to look for"):
        dist.check_exe(clean, [])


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
    assert "make dist-windows" in capsys.readouterr().err
    exe.write_bytes(pe_blob(dist.version20.label().encode() + b"\0no usable Vulkan device (%u found"))
    assert dist.main(package) == 1
    assert "lacks FSR 2.3 and 3.1" in capsys.readouterr().err
    exe.write_bytes(pe_blob(b"\0".join([dist.version20.label().encode(), dist.VULKAN_MARK, *dist.FSR_MARKS])))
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
    for version in ("1.0", "2.0" if listed != "2.0" else "2.0-test5.2", listed + "-ffffffffffff"):
        with pytest.raises(dist.Refusal, match="config/pc_version.yaml says"):
            dist.check_label(game, "pc_game", version)
    for other in (b"", label.encode(), game.replace(b"0123", b"1123"), game.replace(b")", b"+dirty)")):
        with pytest.raises(dist.Refusal, match="does not call itself"):
            dist.check_label(other, "pc_game", listed)


def test_a_git_that_fails_is_no_clean_tree(monkeypatch):
    """Each git call of version_info alone fails: refused, never read as "no changes" or "no tag"; two tags on HEAD are refused too."""
    from types import SimpleNamespace
    answers = {"rev-parse": "0123456789abcdef0123456789abcdef01234567", "status": "", "tag": "v9.8-linux"}

    def fake(cmd, broken=None):
        return SimpleNamespace(returncode=128 * (cmd[1] == broken), stdout="" if cmd[1] == broken else answers[cmd[1]] + "\n", stderr="fatal: no")
    monkeypatch.setattr(dist, "run", fake)
    assert dist.version_info(None)[0] == "9.8"
    for broken in answers:
        monkeypatch.setattr(dist, "run", lambda cmd, broken=broken: fake(cmd, broken))
        with pytest.raises(dist.Refusal, match=f"git {broken} failed: fatal: no"):
            dist.version_info(None)
    monkeypatch.setattr(dist, "run", fake)
    answers["tag"] = "v9.8-linux\nv9.9-linux"
    with pytest.raises(dist.Refusal, match="several v.*-linux tags"):
        dist.version_info(None)
    assert dist.version_info("9.9")[0] == "9.9"


def names_renderer(text):
    """The readme tells a player where the new renderer is switched on: by its name in the game, on the Graphics page
    of the Options screen, and by its key of the settings file (no start switch since the renderer is an option)."""
    flat = " ".join(text.split())
    return "called High resolution" in flat and "Graphics page of the Options screen" in flat and "(graphics.renderer)" in flat


def test_a_readme_without_the_renderer_is_refused(monkeypatch):
    """Planted: the feature list without the renderer's row, and the old start switch in its place. The readme is written by readme_text, as
    the packer and the archive's check write it (the template has more fields than this test knows since the packages of the merge round:
    m7-pairsjoin20a); the rows are the ones version20.load hands it. With the real rows the same way names the renderer: the control."""
    version, rows = dist.version20.load()
    assert any(row.get("option") == "graphics.renderer" for row in rows)
    less = [row for row in rows if row.get("option") != "graphics.renderer"]
    switch = less + [{"text": "A new renderer, off unless you start the game with --play --renderer vulkan."}]
    for planted, named in ((rows, True), (less, False), (switch, False)):
        monkeypatch.setattr(dist.version20, "load", lambda *a, planted=planted: (version, planted))
        for platform in ("linux", "windows"):
            text = dist.readme_text(platform, version, "abc", "2.43")
            assert dist.version20.feature_text(planted) in text and names_renderer(text) is named, (platform, len(planted))


def test_readmes_say_what_the_build_is_and_holds():
    version, rows = dist.version20.load()
    features = dist.version20.feature_text(rows)
    for platform in ("linux", "windows"):
        text = dist.readme_text(platform, version, "abc", "2.43")
        assert text.startswith(f"Mega Man Legends PC {version} (") and "Source revision: abc" in text
        assert features in text and "Beside an installed 1.0" in text and "--version" in text
        assert names_renderer(text)
        assert "config-2.0.ini" in text and "card1-2.0.mcd" in text
        assert max(map(len, text.split("This download contains")[0].split("This unofficial fan")[0].splitlines())) <= 80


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


def test_readmes_name_the_keys_of_a_players_start():
    """Control scheme 2.0's, which a new player has (tests/pc_bindings.c holds the defaults); the readmes named 1.0's arrow keys and Z."""
    for readme in dist.README, dist.README_WINDOWS:
        text = " ".join(readme.split())
        assert "W, A, S and D move, the mouse aims and fires, Space is Cross" in text
        assert not re.search(r"\barrows?\b|\bZ is\b", text)


def test_readmes_quote_the_program_name():
    linux = dist.readme_text("linux", "1.0", "x", "2.43")
    windows = dist.readme_text("windows", "1.0", "x")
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


# --- the notices an archive must hold (m7-winvk20a), each with its whole licence text (m7-winvk20afix1) ----------------

BY_MARK = dist.NOTICES_BY_MARK
FSR, VULKAN, SDK, SDK_MINIZ = BY_MARK
SECTIONS = [(platform, title) for title, (platforms, _) in REAL_TEXTS.items() for platform in platforms]


def archive_with(tmp_path, platform, marks, text):
    files = good_files() if platform == "linux" else windows_files()
    files[LIN if platform == "linux" else WIN] += b"\0".join(marks)
    files["THIRD_PARTY_NOTICES.txt"] = text
    return (write if platform == "linux" else windows_zip)(tmp_path, files)


def refuses(tmp_path, platform, marks, text, message):
    with pytest.raises(dist.Refusal, match=re.escape(message)):
        dist.check_archive(archive_with(tmp_path, platform, marks, text))


@pytest.mark.parametrize("platform, title", SECTIONS)
def test_check_refuses_a_missing_or_damaged_notice(tmp_path, platform, title):
    """Every section of the table, on every platform that has it: gone, twice, and with its text gone, cut, changed or another's."""
    marks, more = ([BY_MARK[title]], [title]) if title in BY_MARK else ([], [])
    dist.check_archive(archive_with(tmp_path, platform, marks, notice(platform, more)))
    refuses(tmp_path, platform, marks, notice(platform, more, without=[title]), f"no notice for {title}, which")
    refuses(tmp_path, platform, marks, notice(platform, [*more, title]), f"{title}: twice")
    text = licence(title)
    refuses(tmp_path, platform, marks, notice(platform, more, bodies={title: ""}), f"{title}: no licence text")
    for body in (text[:len(text) // 2], text.replace("No warranty", "A warranty"), text.replace("\n\n", "\n", 1), text + "\nand more"):
        refuses(tmp_path, platform, marks, notice(platform, more, bodies={title: body}), f"{title}: not the licence text")


@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_check_refuses_two_swapped_texts(tmp_path, platform):
    titles = always(platform)
    for one, other in zip(titles, titles[1:]):
        text = notice(platform, bodies={one: licence(other), other: licence(one)})
        refuses(tmp_path, platform, [], text, f"{one}: not the licence text")
        refuses(tmp_path, platform, [], text, f"{other}: not the licence text")


@pytest.mark.parametrize("platform", ["linux", "windows"])
@pytest.mark.parametrize("title", list(BY_MARK))
def test_the_notice_and_the_program_s_text_go_together(tmp_path, platform, title):
    """Optional components: each marker requires its notice and vice versa, so a text that changed in the source does not end the check."""
    refuses(tmp_path, platform, [BY_MARK[title]], notice(platform), f"no notice for {title}, which")
    refuses(tmp_path, platform, [], notice(platform, [title]), f"a notice for {title}, which the program does not seem to hold")
    dist.check_archive(archive_with(tmp_path, platform, [], notice(platform)))      # a 1.0 program


def test_a_name_in_the_text_is_no_notice(tmp_path):
    """Only a whole section counts: not a mention, a longer title, or a title without its rules or its Source line."""
    whole = notices.section(VULKAN, "x", licence(VULKAN))
    for text in ("components linked: Vulkan-Headers.\n", whole.replace(VULKAN, VULKAN + "ish", 1), f"{VULKAN}\nSource: x\n",
                 whole.replace("Source: x\n", ""), whole.replace("Source: x", "Source: ")):
        refuses(tmp_path, "windows", [BY_MARK[VULKAN]], notice("windows") + b"\n" + text.encode(), f"no notice for {VULKAN}")


def test_check_refuses_an_unknown_section_and_another_header(tmp_path):
    text = notice("windows")
    refuses(tmp_path, "windows", [], text + b"\n" + notices.section("New library", "x", "text").encode(), "New library: no text to compare it with")
    refuses(tmp_path, "windows", [], notice("windows", without=["libchdr, BSD-3-Clause"]) + b"\n" +
            notices.section("GNU C Library start files and libc_nonshared.a, LGPL-2.1+ with the link exception", "x", "text").encode(),
            "a notice for GNU C Library")
    for bad in (text[text.index(b"====="):], text.replace(b"(Windows", b"(Linux", 1), b"stray\n" + text, b""):
        refuses(tmp_path, "windows", [], bad, "the header is not that of")


def test_the_check_exits_1_and_names_the_notice(tmp_path, capsys):
    path = archive_with(tmp_path, "windows", list(BY_MARK.values()), notice("windows"))
    assert dist.main(["--check", str(path)]) == 1
    assert f"no notice for {FSR}, {VULKAN}" in capsys.readouterr().err


def pinned_texts(tmp_path, monkeypatch):
    """{title: [texts]} of every section whose pinned source is on this machine, cut by tools/pc/notices.py from the sources themselves."""
    import vk_sdk
    comps = {c: {} for c in ("libchdr", "lzma", "miniz", "zstd", "gccrt")} | {"project": {"libpcrt.a": {"fsr1.o", "vk_device.o"}}}
    monkeypatch.setattr(notices, "sdl_sources", lambda *_: [])          # "Other notices" needs SDL's build: only a package shows it
    mingw = ROOT / "bin/mingw-w64"
    makers = [lambda: [notices.sdl_section([], tmp_path)[0]], notices.imgui_sections, lambda: notices.fsr1_sections(comps),
              lambda: notices.vk_sections(comps), lambda: notices.toolchain_sections(comps, "windows", mingw)]
    makers += [lambda c=c: notices.chdr_sections({c: {}}) for c in ("libchdr", "lzma", "miniz", "zstd")]
    makers += [lambda: notices.toolchain_sections(comps, "linux", None)]
    found = {}
    for make in makers:
        try:
            text = "\n".join(make())
        except (notices.Refusal, vk_sdk.Problem) as e:
            print("not here:", e)
            continue
        _, *parts = dist.SECTION_RE.split(text)
        for title, body in zip(parts[::2], parts[1::2]):
            found.setdefault(title, []).append(body.rstrip("\n"))
    return found


def test_the_table_holds_the_pinned_sources_texts(tmp_path, monkeypatch):
    """The real table against the licence files themselves. The submodules and our own FSR 1 file are always there; a text whose source
    is not on this machine is named in the skip, with every hash that nothing here was compared with. The two hashes of "Other notices"
    always are: only a real package shows that text, so `make dist-linux` and `make dist-windows` compare it."""
    found = pinned_texts(tmp_path, monkeypatch)
    other = "Other notices in the SDL 3 sources linked into this binary"
    found.pop(other, None)
    seen = set()
    for title, texts in found.items():
        for text in texts:
            seen.add((title, hashlib.sha256(text.encode()).hexdigest()))
            assert hashlib.sha256(text.encode()).hexdigest() in REAL_TEXTS[title][1], title
    here = [t for t in REAL_TEXTS if t.startswith(("libchdr", "dr_flac", "LZMA", "miniz 3.1", "Dear", "imstb", "Proggy", "FidelityFX Super"))]
    assert len(here) == 10 and set(here) <= set(found)
    table = [(t, h) for t, (_, hashes) in REAL_TEXTS.items() for h in hashes] + [(t, h) for (_, t), hashes in REAL_PLATFORM_TEXTS.items() for h in hashes]
    missing = [f"{t} ({h[:12]})" for t, h in table if (t, h) not in seen]
    assert sum(t == other for t, _ in table) == 2 and len(missing) >= 2
    pytest.skip(f"compared {len(table) - len(missing)} of {len(table)} hashes; no source here for: {'; '.join(missing)}")


def test_the_table_is_complete():
    """Every section title of notices.py has a row with a hash for each platform, and each mark is in the source it stands for."""
    source = (ROOT / "tools/pc/notices.py").read_text()
    titles = [t.replace('\\"', '"') for t in re.findall(r'section\(\s*f?"((?:[^"\\]|\\.)+)"', source)]
    stb = [f"imstb_{x}.h" for x in ("rectpack", "textedit", "truetype")]
    titles = [t.replace("{h}", h) for t in titles for h in (stb if "{h}" in t else [""])]
    assert sorted(titles) == sorted(REAL_TEXTS) and len(titles) == 22
    for platform, title in SECTIONS:
        hashes = (*REAL_TEXTS[title][1], *REAL_PLATFORM_TEXTS.get((platform, title), ()))
        assert hashes and all(re.fullmatch("[0-9a-f]{64}", h) and h != hashlib.sha256(b"").hexdigest() for h in hashes), title
    assert set(BY_MARK) <= set(REAL_TEXTS)
    for title, name in ((FSR, "features/options/option_table.c"), (VULKAN, "gpu/vk/vk_device.c")):
        assert BY_MARK[title].decode() in (ROOT / "src/pc" / name).read_text()
    assert BY_MARK[SDK] == b"mml_ffx_vkGetDeviceProcAddr"
    assert BY_MARK[SDK_MINIZ] == b"mml_ffx_mz_uncompress"


# --- the other checks: what they cannot see is refused (m7-winvk20afix1) -----------------------------------------------

@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_check_reads_the_whole_archive(tmp_path, platform):
    path = archive_with(tmp_path, platform, [], notice(platform))
    raw = path.read_bytes()
    dist.check_archive(path)
    flipped = bytearray(raw)
    flipped[len(raw) // 2] ^= 0xFF
    for bad in (b"", raw[:10], raw[:len(raw) // 2], raw[:-1], raw[:-8], raw[:-22], raw + b"tail", b"head" + raw, bytes(flipped)):
        path.write_bytes(bad)
        with pytest.raises(dist.Refusal):
            dist.check_archive(path)
        assert dist.main(["--check", str(path)]) == 1
    path.unlink()
    assert dist.main(["--check", str(path)]) == 1


def test_a_tar_that_stops_early_or_hides_a_member_is_refused(tmp_path):
    import gzip
    path = write(tmp_path, good_files())
    tar = gzip.decompress(path.read_bytes())
    end = len(tar.rstrip(b"\0"))
    end += -end % 512
    with tarfile.open(path) as t:
        last = t.getmembers()[-1]
    broken = tar[:end] + b"x" * 512 + bytes(1024)                       # a header tarfile cannot read: it stops there without a word
    for bad in (tar[:end], tar[:end + 512], broken, tar[:end + 1024] + b"hidden".ljust(1024, b"\0"), tar[:last.offset_data + 100]):
        path.write_bytes(gzip.compress(bad))
        with pytest.raises(dist.Refusal, match="tar does not end|cannot be read to its end"):
            dist.check_archive(path)


def test_a_zip_with_bytes_of_no_member_is_refused(tmp_path):
    import zipfile
    path = windows_zip(tmp_path, windows_files())
    with zipfile.ZipFile(path, "a") as z:
        z.writestr("mml-pc-1.0-windows-x86_64/asm.s", b"hidden")
        del z.filelist[-1]                                              # its bytes stay, the directory does not list it
    with pytest.raises(dist.Refusal, match="bytes of no member"):
        dist.check_archive(path)
    path = windows_zip(tmp_path, windows_files())
    with zipfile.ZipFile(path, "a") as z:
        z.comment = b"note"
    with pytest.raises(dist.Refusal, match="bytes of no member"):
        dist.check_archive(path)


@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_a_program_cut_short_is_refused(tmp_path, platform):
    files = good_files() if platform == "linux" else windows_files()
    name, make = (LIN, write) if platform == "linux" else (WIN, windows_zip)
    whole = bytes(files[name])
    for size in range(0, len(whole), 7):
        files[name] = whole[:size]
        with pytest.raises(dist.Refusal, match="cut short|not an x86-64"):
            dist.check_archive(make(tmp_path, files))


def pe_without_payload():
    """PE's headers with a last section that has no bytes in the file (as .bss): the file ends with the section table, at 136."""
    return bytes(PE[:112]) + bytes(8) + bytes(PE[120:136])


def elf_of(segments, sections, tail=b"", segsize=56):
    """An x86-64 ELF: the header, `segments` program headers [(offset, size)] at 64, then `sections` empty section headers, `tail`."""
    table = 64 + segsize * len(segments)
    head = (b"\x7fELF\2\1\1" + bytes(9) + struct.pack("<HHIQQQIHHHHHH", 2, 0x3E, 1, 0, 64 if segments else 0, table, 0, 64,
                                                       segsize if segments else 0, len(segments), 64, sections, 0))
    loads = b"".join(struct.pack("<IIQQQQQQ", 1, 4, offset, 0, 0, size, size, 1).ljust(segsize, b"\0") for offset, size in segments)
    return head + loads + bytes(64 * sections) + tail


def elf_tables_first():
    """The section table before the program headers, which end the file: the reverse of `elf_of`."""
    head = bytearray(elf_of([(0, 64)], 1))
    head[0x20:0x30] = struct.pack("<QQ", 128, 64)
    return bytes(head[:64]) + bytes(64) + bytes(head[64:120])


@pytest.mark.parametrize("kind, image, size", [
    ("PE", pe_without_payload(), 136),                                  # the brief's case: the section table ends the file
    ("PE", bytes(PE), 160),                                             # a payload ends it
    ("ELF", elf_of([], 1), 128),                                        # the section table ends it, no program headers
    ("ELF", elf_of([(0, 64)], 1), 184),
    ("ELF", elf_tables_first(), 184),                                   # the program headers end it
    ("ELF", elf_of([(0, 64), (240, 9)], 1, bytes(9)), 249),             # a segment no section covers ends it
    ("ELF", ELF, len(ELF)),
], ids=["pe-table", "pe-payload", "elf-sections", "elf-both", "elf-segment-table", "elf-segment", "elf-notes"])
def test_a_program_cut_at_any_byte_is_refused(tmp_path, kind, image, size):
    """`size` is written down here, not taken from cut_short: each length below it is refused, that one passes."""
    assert len(image) == size and dist.exe_kind(image) == kind
    path = tmp_path / "program"
    for length in range(size):
        path.write_bytes(image[:length])
        assert dist.exe_kind(image[:length]) is None or dist.cut_short(image[:length], kind), length
        assert dist.main(["--check-whole", str(path)]) == 1, length
    path.write_bytes(image)
    assert dist.cut_short(image, kind) is None and dist.main(["--check-whole", str(path)]) == 0


def test_an_archive_with_a_program_cut_in_its_section_table_is_refused(tmp_path):
    files = windows_files()
    files[WIN] = pe_without_payload()
    dist.check_archive(windows_zip(tmp_path, files))
    for size in range(136):
        files[WIN] = pe_without_payload()[:size]
        with pytest.raises(dist.Refusal, match="cut short|not an x86-64"):
            dist.check_archive(windows_zip(tmp_path, files))


def test_program_headers_of_an_unknown_size_are_refused():
    image = bytearray(elf_of([(0, 64)], 1))
    image[0x36:0x38] = (55).to_bytes(2, "little")
    assert "program headers cannot be read" in dist.cut_short(bytes(image), "ELF")
    assert dist.cut_short(elf_of([(0, 64)], 1, segsize=64), "ELF") is None                       # larger ones are read by their size


def test_cut_short_reads_every_table():
    pe = bytes(PE)
    assert dist.cut_short(pe, "PE") is None and dist.cut_short(ELF, "ELF") is None
    assert "159 bytes long and needs 160" in dist.cut_short(pe[:-1], "PE")
    assert "no section table" in dist.cut_short(pe[:70] + b"\0\0" + pe[72:], "PE")
    assert "no section table" in dist.cut_short(ELF[:0x3C] + b"\0\0" + ELF[0x3E:], "ELF")
    symbols = pe[:76] + (160).to_bytes(4, "little") + (2).to_bytes(4, "little") + pe[84:] + bytes(36) + (10).to_bytes(4, "little") + bytes(6)
    assert dist.cut_short(symbols, "PE") is None                        # two symbols, then a string table of 10 bytes
    assert "205 bytes long and needs 206" in dist.cut_short(symbols[:-1], "PE")
    assert "outside the file" in dist.cut_short(symbols[:-8], "PE")


@pytest.mark.parametrize("platform", ["linux", "windows"])
@pytest.mark.parametrize("name, change, message", [
    ("LICENSE", lambda b: b"", "LICENSE: not the project's"),
    ("LICENSE", lambda b: b[:len(b) // 2], "LICENSE: not the project's"),
    ("LICENSE", lambda b: b.replace(b"WITHOUT", b"WITH"), "LICENSE: not the project's"),
    ("README-FIRST.txt", lambda b: b"", "README-FIRST.txt: line 1 is not ours"),
    ("README-FIRST.txt", lambda b: b[:len(b) // 2], "README-FIRST.txt: line "),
    ("README-FIRST.txt", lambda b: b[:-1], "README-FIRST.txt: line "),
    ("README-FIRST.txt", lambda b: b.replace(b"PC 1.0 (", b"PC 1.1 (", 1), "README-FIRST.txt: line 1 is not ours"),
    ("README-FIRST.txt", lambda b: b[:b.index(b"\n") + 1] + b[b.rindex(b"\n", 0, -1) + 1:], "README-FIRST.txt: line 2 is not ours"),
    ("README-FIRST.txt", lambda b: b + b"more\n", "README-FIRST.txt: line "),
    ("README-FIRST.txt", lambda b: b.replace(b"Back up your cards", b"").replace(b"read-only", b"", 1), "README-FIRST.txt: line "),
    ("README-FIRST.txt", lambda b: b.replace(b"0123456789abcdef", b"", 1), "README-FIRST.txt: line "),
    ("THIRD_PARTY_NOTICES.txt", lambda b: b"", "the header is not that of"),
])
def test_an_empty_cut_or_changed_text_is_refused(tmp_path, platform, name, change, message):
    files = good_files() if platform == "linux" else windows_files()
    assert change(files[name]) != files[name]
    files[name] = change(files[name])
    with pytest.raises(dist.Refusal, match=re.escape(message)):
        dist.check_archive((write if platform == "linux" else windows_zip)(tmp_path, files))


REVISION = "0123456789abcdef0123456789abcdef01234567"


@pytest.mark.parametrize("platform, old, new, message", [
    # the text that stands in for an unread value, word for word: the comparison alone finds no difference
    ("windows", REVISION, "<40 hex digits>", "its source revision cannot be read"),
    ("linux", REVISION, "<40 hex digits>", "its source revision cannot be read"),
    ("linux", "glibc 2.43 or newer, e.g. Ubuntu 26.04 or newer", "glibc <version> or newer", "its glibc version cannot be read"),
    # the nearest forms that are no revision and no version
    ("windows", REVISION, REVISION[:-1], "its source revision cannot be read"),
    ("windows", REVISION, REVISION.upper(), "its source revision cannot be read"),
    ("windows", REVISION, "", "its source revision cannot be read"),
    ("linux", "glibc 2.43 or", "glibc 2 or", "its glibc version cannot be read"),
    ("linux", "glibc 2.43 or", "glibc  or", "its glibc version cannot be read"),
])
def test_a_readme_whose_revision_or_glibc_cannot_be_read_is_refused(tmp_path, platform, old, new, message):
    files = good_files() if platform == "linux" else windows_files()
    text = files["README-FIRST.txt"].decode()
    assert text.count(old) == 1
    files["README-FIRST.txt"] = text.replace(old, new).encode()
    with pytest.raises(dist.Refusal, match=message):
        dist.check_archive((write if platform == "linux" else windows_zip)(tmp_path, files))


def test_a_readme_of_a_changed_tree_or_another_glibc_passes(tmp_path):
    files = good_files()
    for revision, glibc in ((REVISION + " (with uncommitted changes)", "2.43"), (REVISION, "2.39")):
        files["README-FIRST.txt"] = dist.readme_text("linux", "1.0", revision, glibc).encode()
        dist.check_archive(write(tmp_path, files))


@pytest.mark.parametrize("version", ["<version>", "1.0 x", "-1.0", ".."])
def test_a_name_whose_version_no_build_writes_is_refused(tmp_path, version):
    files = dict(good_files(), **{"README-FIRST.txt": readme(version=version)})
    with pytest.raises(dist.Refusal, match="not a mml-pc"):
        dist.check_archive(write(tmp_path, files, top=f"mml-pc-{version}-linux-x86_64"))


def test_no_build_path_to_look_for_is_refused(tmp_path):
    with pytest.raises(dist.Refusal, match="no build path to look for"):
        dist.check_archive(write(tmp_path, good_files()), forbidden=[])


def test_a_build_path_in_the_archive_s_own_headers_is_refused(tmp_path):
    """The file name a gzip header holds, a pax record and a zip member's extra field are in no member."""
    import gzip
    import zipfile
    path = write(tmp_path, good_files())
    tar = gzip.decompress(path.read_bytes())
    path.write_bytes(b"\x1f\x8b\x08\x08" + bytes(4) + b"\2\3/home/me/x.tar\0" + gzip.compress(tar)[10:])         # flag 8: a file name
    dist.check_archive(path, forbidden=["/home/you"])
    with pytest.raises(dist.Refusal, match="its own headers hold the build path /home/me"):
        dist.check_archive(path, forbidden=["/home/me"])
    with tarfile.open(path, "w:gz", format=tarfile.PAX_FORMAT, pax_headers={"comment": "/home/me/x"}) as t:
        with tarfile.open(fileobj=io.BytesIO(tar)) as old:
            for ti in old:
                t.addfile(ti, old.extractfile(ti) if ti.isreg() else None)
    with pytest.raises(dist.Refusal, match="its own headers hold the build path /home/me"):
        dist.check_archive(path, forbidden=["/home/me"])
    path = windows_zip(tmp_path, windows_files())
    with zipfile.ZipFile(path) as z:
        members = [(i, z.read(i)) for i in z.infolist()]
    members[0][0].extra = b"\xfe\xca\x08\x00/home/me"
    with zipfile.ZipFile(path, "w") as z:
        for info, data in members:
            z.writestr(info, data)
    with pytest.raises(dist.Refusal, match="its own headers hold the build path /home/me"):
        dist.check_archive(path, forbidden=["/home/me"])


def test_check_whole_names_the_program_that_is_cut(tmp_path, capsys):
    good, cut = tmp_path / "good.exe", tmp_path / "cut.exe"
    good.write_bytes(bytes(PE))
    cut.write_bytes(bytes(PE)[:-1])
    assert dist.main(["--check-whole", str(good)]) == 0 and "1 program(s)" in capsys.readouterr().out
    for bad, why in ((cut, "bytes long and needs"), (tmp_path / "none.exe", "No such file")):
        assert dist.main(["--check-whole", str(good), str(bad)]) == 1
        err = capsys.readouterr().err
        assert bad.name in err and why in err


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


@pytest.mark.parametrize("fault", ["ok", "ninja", "link", "different"])
def test_exporting_pe_relink(tmp_path, monkeypatch, fault):
    import shlex
    import subprocess

    monkeypatch.setattr(dist, "ROOT", tmp_path)
    game = tmp_path / "pc_game.exe"
    game.write_bytes(b"reference")
    monkeypatch.setattr(dist, "game_paths", lambda platform: (game, tmp_path / "build.ninja"))
    monkeypatch.setattr(dist, "run", lambda cmd: subprocess.CompletedProcess(
        cmd, int(fault == "ninja"), "g++ -o pc_game.exe input.o"))

    def replay(cmd, **kwargs):
        args = shlex.split(cmd[-1])
        out = Path(args[args.index("-o") + 1])
        assert out.name == game.name and out.resolve() != game
        out.write_bytes(b"changed" if fault == "different" else b"reference")
        return subprocess.CompletedProcess(cmd, int(fault == "link"), "", "error")

    monkeypatch.setattr(subprocess, "run", replay)
    if fault == "ok":
        assert dist.relink_with_map(tmp_path, "windows") == tmp_path / "pc_game.exe.map"
    else:
        reason = {"ninja": "cannot read", "link": "failed", "different": "differs"}
        with pytest.raises(dist.Refusal, match=reason[fault]):
            dist.relink_with_map(tmp_path, "windows")
    assert game.read_bytes() == b"reference"


@pytest.mark.parametrize("platform", ["linux", "windows"])
@pytest.mark.parametrize("version", ["2.0-test2", "2.1.0-0123456789ab-dirty", "1.0.1"])
def test_release_renderer(tmp_path, platform, version, monkeypatch, capsys):
    monkeypatch.setenv("MML_VK", "1")
    files = good_files() if platform == "linux" else windows_files()
    files["README-FIRST.txt"] = readme(platform, version)
    top = f"mml-pc-{version}-{platform}-x86_64"
    archive = tmp_path / (top + (".zip" if platform == "windows" else ".tar.gz"))
    pack = dist.build_zip if platform == "windows" else dist.build_archive
    pack(archive, top, files, 1764547200)
    if version == "1.0.1":
        assert dist.main(["--check", str(archive)]) == 0
        return
    mark = b"no usable Vulkan device (%u found"
    kit = b"mml_ffx_vkGetDeviceProcAddr\0mml_ffx_mz_uncompress"
    for extra in (b"", mark):
        files["README-FIRST.txt"] = readme(platform, version) + extra
        pack(archive, top, files, 1764547200)
        assert dist.main(["--check", str(archive)]) == 1
        assert f"make dist-{platform}" in capsys.readouterr().err
    files["README-FIRST.txt"] = readme(platform, version)
    program = LIN if platform == "linux" else WIN
    files[program] += mark + b"\0"
    files["THIRD_PARTY_NOTICES.txt"] = notice(platform, [VULKAN])
    without = files[program]
    for part, lacks in ((b"", "mml_ffx_vkGetDeviceProcAddr, mml_ffx_mz_uncompress"), (kit.split(b"\0")[0], "mml_ffx_mz_uncompress")):      # the renderer without the FSR kit
        files[program] = without + part
        pack(archive, top, files, 1764547200)
        assert dist.main(["--check", str(archive)]) == 1
        assert f"program lacks FSR 2.3 and 3.1 ({lacks}). Run make pc-fsr-sdk FSR_TARGET={platform} then make dist-{platform}" in capsys.readouterr().err
    files[program] = without + kit
    for left in ([VULKAN], [VULKAN, SDK], [VULKAN, SDK_MINIZ]):      # the kit without a licence text of its own
        files["THIRD_PARTY_NOTICES.txt"] = notice(platform, left)
        pack(archive, top, files, 1764547200)
        assert dist.main(["--check", str(archive)]) == 1
        assert "no notice for" in capsys.readouterr().err
    files["THIRD_PARTY_NOTICES.txt"] = notice(platform, [VULKAN, SDK, SDK_MINIZ])
    monkeypatch.setenv("MML_VK", "0")
    pack(archive, top, files, 1764547200)
    assert dist.main(["--check", str(archive)]) == 0


@pytest.mark.parametrize("platform", ["linux", "windows"])
def test_dist_no_renderer_before_write(tmp_path, platform, monkeypatch, capsys):
    exe = tmp_path / "game"
    label = dist.version20.label().encode() + b"\0"
    exe.write_bytes(pe_blob(label) if platform == "windows" else ELF + label)
    monkeypatch.setattr(dist, "game_paths", lambda platform: (exe, None))
    monkeypatch.setattr(dist, "up_to_date", lambda platform: None)
    out = tmp_path / "out"
    assert dist.main(["--platform", platform, "--out", str(out)]) == 1
    assert f"make dist-{platform}" in capsys.readouterr().err
    assert not out.exists()
