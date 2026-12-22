"""The libdecor requirement of the Linux release (m7-reldecor1): tools/pc/dist.py refuses a program whose SDL3 dlopen notes
(`.note.dlopen`) lack libdecor-0.so.0, and tools/pc/build_sdl3.py refuses a desktop SDL3 build whose configure summary does
not show libdecor enabled. Synthetic inputs only (a hand-built ELF image, made-up configure summaries); no build, no downloads.
The 1.0 candidate e0caf90bed shipped without libdecor (no title bar on GNOME/Wayland): its summary read `(Wanted: ON): OFF`."""
import io
import json
import struct
import sys
import tarfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import build_sdl3  # noqa: E402
import dist  # noqa: E402

FDO = 0x407C0C0A


def pad(b, n=4):
    return b + b"\0" * (-len(b) % n)


def note(sonames, owner=b"FDO", ntype=FDO, feature="f"):
    """One ELF note as SDL3 writes it: owner "FDO", a NUL-terminated JSON array with one entry."""
    desc = json.dumps([{"feature": feature, "priority": "suggested", "soname": list(sonames)}]).encode() + b"\0"
    o = owner + b"\0"
    return struct.pack("<III", len(o), len(desc), ntype) + pad(o) + pad(desc)


def elf_image(notes=(), section=".note.dlopen", cut=0):
    """A minimal x86-64 ELF executable: the ELF header, one SHT_NOTE section `section` holding `notes`, the section name
    table and the section header table. `cut` bytes are dropped from the note section's end (a truncated note)."""
    body = b"".join(notes)
    shstr = b"\0" + section.encode() + b"\0.shstrtab\0"
    note_off = 64
    str_off = note_off + len(body)
    sh_off = str_off + len(shstr) + (-(str_off + len(shstr)) % 8)
    header = (b"\x7fELF\x02\x01\x01" + b"\0" * 9 +
              struct.pack("<HHIQQQIHHHHHH", 2, 0x3E, 1, 0, 0, sh_off, 0, 64, 0, 0, 64, 3, 2))
    shdr = struct.pack("<IIQQQQIIQQ", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    shdr += struct.pack("<IIQQQQIIQQ", 1, 7, 2, 0, note_off, len(body) - cut, 0, 0, 4, 0)
    shdr += struct.pack("<IIQQQQIIQQ", 2 + len(section), 3, 0, 0, str_off, len(shstr), 0, 0, 1, 0)
    image = header + body + shstr
    return image + b"\0" * (sh_off - len(image)) + shdr


# an image like the dev build's: libdecor, libusb (m7-rellibusb1) and the other desktop libraries (several notes, one with two
# sonames)
GOOD = elf_image([note(["libwayland-client.so.0"]), note(["libdecor-0.so.0"]), note(["libGL.so.1", "libOpenGL.so.0"]),
                  note(["libusb-1.0.so.0"], feature="libusb")])
# an image like the e0caf90bed release's: Wayland and X11 but no libdecor (libusb present, so only libdecor is missing)
NO_DECOR = elf_image([note(["libwayland-client.so.0"]), note(["libX11.so.6"]), note(["libusb-1.0.so.0"])])


def test_sonames_are_read_from_every_fdo_note():
    assert dist.dlopen_sonames(GOOD) == {"libwayland-client.so.0", "libdecor-0.so.0", "libGL.so.1", "libOpenGL.so.0",
                                         "libusb-1.0.so.0"}
    assert dist.check_dlopen("p", GOOD) >= {"libdecor-0.so.0"}


def test_missing_libdecor_is_refused():
    with pytest.raises(dist.Refusal, match="lack libdecor-0.so.0: without libdecor-0.so.0 GNOME/Wayland shows no title bar"):
        dist.check_dlopen("p", NO_DECOR)


def test_other_owners_and_types_do_not_count():
    """A libdecor soname in a note of another owner or type is not SDL's dlopen metadata."""
    for n in (note(["libdecor-0.so.0"], owner=b"GNU"), note(["libdecor-0.so.0"], ntype=3)):
        image = elf_image([note(["libX11.so.6"]), n])
        assert dist.dlopen_sonames(image) == {"libX11.so.6"}
        with pytest.raises(dist.Refusal, match="lack libdecor"):
            dist.check_dlopen("p", image)


def test_no_section_and_a_plain_string_are_refused():
    """The soname as a plain string (SDL also keeps it as its dlopen argument) proves nothing without the note section."""
    image = elf_image([note(["libdecor-0.so.0"])], section=".note.other")
    assert dist.dlopen_sonames(image) is None
    with pytest.raises(dist.Refusal, match="no .note.dlopen section"):
        dist.check_dlopen("p", image + b"libdecor-0.so.0\0")


def test_malformed_notes_are_refused():
    with pytest.raises(dist.Refusal, match="runs past"):
        dist.dlopen_sonames(elf_image([note(["libdecor-0.so.0"])], cut=8))
    bad_json = struct.pack("<III", 4, 4, FDO) + b"FDO\0" + b"[{x\0"
    with pytest.raises(dist.Refusal, match="JSON"):
        dist.dlopen_sonames(elf_image([bad_json]))
    with pytest.raises(dist.Refusal, match="64-bit little-endian ELF"):
        dist.dlopen_sonames(b"MZ" + b"\0" * 100)
    with pytest.raises(dist.Refusal, match="outside the file"):
        dist.dlopen_sonames(GOOD[:-10])


def tarball(tmp_path, program):
    top = "mml-pc-1.0-linux-x86_64"
    path = tmp_path / f"{top}.tar.gz"
    notices = "".join(f"{title}, a licence\nSource: x\n" for title in (*dist.NOTICES_ALWAYS, *dist.NOTICES_PLATFORM["linux"]))
    files = {dist.RELEASE_NAME: program, "THIRD_PARTY_NOTICES.txt": notices.encode(), "LICENSE": b"MIT\n", "README-FIRST.txt": b"hi\n"}
    with tarfile.open(path, "w:gz") as tar:
        d = tarfile.TarInfo(top)
        d.type = tarfile.DIRTYPE
        tar.addfile(d)
        for name, data in files.items():
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mode = len(data), 0o755 if name == dist.RELEASE_NAME else 0o644
            tar.addfile(ti, io.BytesIO(data))
    return path


def test_archive_check_positive_and_negative_control(tmp_path):
    """The archive gate (`--check`, and the last step of `make dist-linux`) runs the dlopen check on the Linux program."""
    (tmp_path / "a").mkdir(), (tmp_path / "b").mkdir()
    assert len(dist.check_archive(tarball(tmp_path / "a", GOOD))) == 4
    with pytest.raises(dist.Refusal, match="Mega Man Legends: its SDL3 dlopen notes .* lack libdecor-0.so.0"):
        dist.check_archive(tarball(tmp_path / "b", NO_DECOR))


# --- tools/pc/build_sdl3.py --------------------------------------------------------------------------------------------

DEV_SUMMARY = """--   SDL_HIDAPI_LIBUSB           (Wanted: ON): ON
--   SDL_HIDAPI_LIBUSB_SHARED    (Wanted: ON): ON
--   SDL_WAYLAND                 (Wanted: ON): ON
--   SDL_WAYLAND_LIBDECOR        (Wanted: ON): ON
--   SDL_WAYLAND_LIBDECOR_SHARED (Wanted: ON): ON
"""
E0CA_SUMMARY = DEV_SUMMARY.replace("LIBDECOR        (Wanted: ON): ON", "LIBDECOR        (Wanted: ON): OFF").replace(
    "LIBDECOR_SHARED (Wanted: ON): ON", "LIBDECOR_SHARED (Wanted: ON): OFF")


def test_summary_check():
    assert build_sdl3.check_libdecor(DEV_SUMMARY) == []
    assert build_sdl3.check_libdecor(E0CA_SUMMARY) == ["SDL_WAYLAND_LIBDECOR", "SDL_WAYLAND_LIBDECOR_SHARED"]
    assert build_sdl3.check_libdecor("") == ["SDL_WAYLAND_LIBDECOR", "SDL_WAYLAND_LIBDECOR_SHARED"]  # unreadable: no pass
    linked = DEV_SUMMARY.replace("LIBDECOR_SHARED (Wanted: ON): ON", "LIBDECOR_SHARED (Wanted: ON): OFF")
    assert build_sdl3.check_libdecor(linked) == ["SDL_WAYLAND_LIBDECOR_SHARED"]  # linked, not dlopen'ed: refused too


def test_desktop_build_asks_for_libdecor_and_windows_does_not():
    args = (Path("s"), Path("b"), Path("b/install"))
    desktop = build_sdl3.configure_command(*args)
    assert "-DSDL_WAYLAND_LIBDECOR=ON" in desktop and "-DSDL_WAYLAND_LIBDECOR_SHARED=ON" in desktop
    assert not any("LIBDECOR" in o for o in build_sdl3.configure_command(*args, headless=True))
    # tools/pc/win/build_deps_win.py reuses CMAKE_OPTIONS: the Windows command line stays as it was
    assert not any("LIBDECOR" in k for k in build_sdl3.CMAKE_OPTIONS)


@pytest.mark.parametrize("summary, headless, want", [
    (E0CA_SUMMARY, None, 3),     # desktop without libdecor: refused before the build
    (DEV_SUMMARY, None, 1),      # desktop with libdecor: goes on to the build (the fake build fails with 1)
    (E0CA_SUMMARY, "1", 1),      # headless: no libdecor check
])
def test_main_refuses_a_desktop_build_without_libdecor(tmp_path, monkeypatch, capsys, summary, headless, want):
    (tmp_path / "src").mkdir()
    (tmp_path / "src" / "CMakeLists.txt").write_text("")
    monkeypatch.setattr(build_sdl3.shutil, "which", lambda name: f"/usr/bin/{name}")
    if headless is None:
        monkeypatch.delenv(build_sdl3.HEADLESS_ENV, raising=False)
    else:
        monkeypatch.setenv(build_sdl3.HEADLESS_ENV, headless)

    def fake_run(cmd, log=None):
        if log is not None:                      # the configure step writes the summary into configure.log
            log.write(summary)
            return 0
        return 1                                 # the build step
    monkeypatch.setattr(build_sdl3, "run", fake_run)
    assert build_sdl3.main(["--src", str(tmp_path / "src"), "--build", str(tmp_path / "b")]) == want
    if want == 3:
        assert "libdecor-0-dev" in capsys.readouterr().err
