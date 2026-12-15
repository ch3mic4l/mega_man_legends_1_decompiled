"""The libusb requirement of the Linux release (m7-rellibusb1): tools/pc/dist.py refuses a program whose SDL3 dlopen notes
(`.note.dlopen`) lack libusb-1.0.so.0, and tools/pc/build_sdl3.py refuses a desktop SDL3 build whose configure summary does
not show SDL's HIDAPI libusb backend enabled and dlopen'ed. Synthetic inputs only (hand-built ELF images from
tests/test_pc_libdecor.py, made-up configure summaries); no build, no downloads. The 1.0 release (65e4041ccf) was built in an
MJS image without libusb-1.0-0-dev: its summary read `SDL_HIDAPI_LIBUSB (Wanted: ON): OFF`, its notes had no libusb."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
sys.path.insert(0, str(ROOT / "tests"))
import build_sdl3  # noqa: E402
import dist  # noqa: E402
from test_pc_libdecor import DEV_SUMMARY, GOOD, elf_image, note, tarball  # noqa: E402

# an image like the 1.0 release's: libdecor and the desktop libraries, no libusb
NO_USB = elf_image([note(["libwayland-client.so.0"]), note(["libdecor-0.so.0"]), note(["libX11.so.6"])])
# neither (the e0caf90bed candidate's notes)
NEITHER = elf_image([note(["libwayland-client.so.0"]), note(["libX11.so.6"])])


def test_libusb_is_required():
    assert "libusb-1.0.so.0" in dist.REQUIRED_DLOPEN
    assert dist.check_dlopen("p", GOOD) >= {"libdecor-0.so.0", "libusb-1.0.so.0"}


def test_missing_libusb_is_refused_with_its_package():
    with pytest.raises(dist.Refusal, match="lack libusb-1.0.so.0: without libusb-1.0.so.0 SDL's HIDAPI .* libusb-1.0-0-dev"):
        dist.check_dlopen("p", NO_USB)


def test_both_missing_are_named():
    with pytest.raises(dist.Refusal, match="lack libdecor-0.so.0, libusb-1.0.so.0: .*libdecor-0-dev.*libusb-1.0-0-dev"):
        dist.check_dlopen("p", NEITHER)


def test_libusb_in_another_owner_does_not_count():
    image = elf_image([note(["libdecor-0.so.0"]), note(["libusb-1.0.so.0"], owner=b"GNU")])
    with pytest.raises(dist.Refusal, match="lack libusb-1.0.so.0"):
        dist.check_dlopen("p", image)


def test_archive_check_positive_and_negative_control(tmp_path):
    (tmp_path / "a").mkdir(), (tmp_path / "b").mkdir()
    assert len(dist.check_archive(tarball(tmp_path / "a", GOOD))) == 4
    with pytest.raises(dist.Refusal, match="Mega Man Legends: its SDL3 dlopen notes .* lack libusb-1.0.so.0"):
        dist.check_archive(tarball(tmp_path / "b", NO_USB))


# --- tools/pc/build_sdl3.py --------------------------------------------------------------------------------------------

REL10_SUMMARY = DEV_SUMMARY.replace("LIBUSB           (Wanted: ON): ON", "LIBUSB           (Wanted: ON): OFF").replace(
    "LIBUSB_SHARED    (Wanted: ON): ON", "LIBUSB_SHARED    (Wanted: ON): OFF")


def test_summary_check():
    assert REL10_SUMMARY != DEV_SUMMARY
    assert build_sdl3.check_libusb(DEV_SUMMARY) == []
    assert build_sdl3.check_libusb(REL10_SUMMARY) == ["SDL_HIDAPI_LIBUSB", "SDL_HIDAPI_LIBUSB_SHARED"]
    assert build_sdl3.check_libusb("") == ["SDL_HIDAPI_LIBUSB", "SDL_HIDAPI_LIBUSB_SHARED"]  # unreadable: no pass
    linked = DEV_SUMMARY.replace("LIBUSB_SHARED    (Wanted: ON): ON", "LIBUSB_SHARED    (Wanted: ON): OFF")
    assert build_sdl3.check_libusb(linked) == ["SDL_HIDAPI_LIBUSB_SHARED"]  # linked, not dlopen'ed: refused too
    assert build_sdl3.check_libdecor(REL10_SUMMARY) == []                    # the two checks stay apart


def test_desktop_build_asks_for_libusb_and_windows_does_not():
    args = (Path("s"), Path("b"), Path("b/install"))
    desktop = build_sdl3.configure_command(*args, platform="linux")
    assert "-DSDL_HIDAPI_LIBUSB=ON" in desktop and "-DSDL_HIDAPI_LIBUSB_SHARED=ON" in desktop
    assert not any("LIBUSB" in o for o in build_sdl3.configure_command(*args, headless=True, platform="linux"))
    # tools/pc/win/build_deps_win.py reuses CMAKE_OPTIONS: the Windows command line stays as it was
    assert not any("LIBUSB" in k for k in build_sdl3.CMAKE_OPTIONS)


@pytest.mark.parametrize("summary, headless, want", [
    (REL10_SUMMARY, None, 3),    # desktop without libusb: refused before the build
    (DEV_SUMMARY, None, 1),      # desktop with libusb: goes on to the build (the fake build fails with 1)
    (REL10_SUMMARY, "1", 1),     # headless: no libusb check
])
def test_main_refuses_a_desktop_build_without_libusb(tmp_path, monkeypatch, capsys, summary, headless, want):
    (tmp_path / "src").mkdir()
    (tmp_path / "src" / "CMakeLists.txt").write_text("")
    monkeypatch.setattr(build_sdl3.shutil, "which", lambda name: f"/usr/bin/{name}")
    monkeypatch.setattr(build_sdl3, "host_platform", lambda: "linux")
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
        assert "libusb-1.0-0-dev" in capsys.readouterr().err
