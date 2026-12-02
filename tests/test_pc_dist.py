"""tools/pc/dist.py (the release archive's allow-list check, its determinism) and tools/pc/notices.py (the link-map
classification, the notice cutting) on synthetic inputs; no build, no downloads (m7-relpack1)."""
import io
import sys
import tarfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import dist  # noqa: E402
import notices  # noqa: E402

ELF = b"\x7fELF\x02\x01\x01" + b"\0" * 11 + b"\x3e\x00" + b"\0" * 64


def good_files():
    return {"pc_game": ELF, "THIRD_PARTY_NOTICES.txt": b"notices\n", "LICENSE": b"MIT\n", "README-FIRST.txt": b"hi\n"}


def write(tmp_path, files, top="mml-pc-1.0-linux-x86_64", extra=None, mode=None):
    path = tmp_path / f"{top}.tar.gz"
    with tarfile.open(path, "w:gz") as tar:
        d = tarfile.TarInfo(top)
        d.type = tarfile.DIRTYPE
        tar.addfile(d)
        for name, data in files.items():
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mode = len(data), (mode or {}).get(name, 0o755 if name == "pc_game" else 0o644)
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
    (lambda f: f.update({"pc_game": b"PS-X EXE" + b"\0" * 64}), "not an x86-64 ELF"),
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
        dist.check_archive(write(tmp_path, good_files(), mode={"pc_game": 0o644}))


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


# m7-relpath1 (user ruling RP-Q2 (b), 2026-12-01): no shipped file holds the checkout's root or the builder's home directory


def test_build_paths_read_at_run_time(monkeypatch, tmp_path):
    home = tmp_path / "someone"
    home.mkdir()
    monkeypatch.setenv("HOME", str(home) + "/")
    paths = dist.build_paths()
    assert str(dist.ROOT) in paths and str(home) in paths
    assert "" not in paths and "/" not in paths and all(not p.endswith("/") for p in paths)


@pytest.mark.parametrize("member, where", [("pc_game", "root"), ("pc_game", "home"), ("README-FIRST.txt", "home"),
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
    text = dist.README.format(version="1.0", revision="x", glibc="2.43", glibc_example=dist.glibc_example("2.43"))
    assert "glibc 2.43 or newer, e.g. Ubuntu 26.04 or newer" in text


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
