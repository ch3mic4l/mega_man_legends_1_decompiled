"""tools/pc/win/configure_win.py, the Windows build's ninja file (m7-wincfg1): standalone (its own generator edges on its COFF objects, no
Linux PC build), and the setup errors. The ninja text only: nothing is compiled, no toolchain needed."""
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
import configure_win  # noqa: E402


def ninja_text(b="build/win"):
    out = io.StringIO()
    configure_win.generate(ROOT, b, "bin/mingw-w64", lambda rel: [], "build/us/main.elf", out)
    return re.sub(r" \$\n +", " ", out.getvalue())      # ninja_syntax wraps long lines with ` $`


def test_the_windows_build_is_standalone():
    text = ninja_text()
    assert "build/pc" not in text      # nothing of the Linux PC build
    tc = "bin/mingw-w64/usr/bin/x86_64-w64-mingw32-"
    assert f"tools/pc/gen_syms.py --elf build/us/main.elf --aliases config/link_aliases.us.txt --nm {tc}nm" in text
    assert (f"tools/pc/closure.py --build-dir build/win --elf build/us/main.elf --ovl-elf-dir build/us/ovl --out build/win/closure "
            f"--binutils {tc} --libc mingw --rename EnterCriticalSection=PsyQ_EnterCriticalSection "
            f"--rename ExitCriticalSection=PsyQ_ExitCriticalSection") in text
    assert "build build/win/syms.ld: gensyms " in text
    assert "build build/win/closure/stubs.c build/win/closure/r4_main.c build/win/closure/r4_ovl.c build/win/closure/closure.json: closure" in text
    assert "build build/win/closure/r4_main.o: cc build/win/closure/r4_main.c" in text


def test_every_program_links_the_build_s_own_syms():
    text = ninja_text()
    # pc_game links with g++ (linkxx: the ImGui launcher, m7-winwindow1); the others with gcc (link)
    for name, rule in (("pc_selftest", "link"), ("pc_threadtest", "link"), ("pc_game", "linkxx")):
        block = text.split(f"build build/win/{name}.exe: {rule} ", 1)[1].split("\nbuild ", 1)[0]
        assert "build/win/syms.ld" in block, name


def test_a_missing_toolchain_names_the_installer(tmp_path, capsys):
    assert configure_win.main(["--mingw", str(tmp_path / "none")]) == 2
    assert "tools/pc/win/mingw_install.sh" in capsys.readouterr().err


def test_the_release_pc_game_exe_has_no_root_and_no_debug_sections():
    """m7-relpath1fix1 (RP-Q2 (b)): build/win/release/pc_game.exe: pc_game's own sources and the launcher again with -DPC_RELEASE and no
    PC_REPO_ROOT, linked by linkxx_release (--strip-debug); the developer pc_game.exe and the test programs keep the root define."""
    text = ninja_text()
    rule = text.split("rule linkxx_release\n", 1)[1].split("\n\n", 1)[0]
    assert "-Wl,--strip-debug" in rule and "g++" in rule
    assert "-Wl,--no-insert-timestamp" in rule        # m7-winrepro1: no link time in the shipped exe
    assert "--strip-debug" not in text.split("rule linkxx\n", 1)[1].split("\n\n", 1)[0]
    link = text.split("build build/win/release/pc_game.exe: linkxx_release ", 1)[1].split("\nbuild ", 1)[0]
    assert "build/win/syms.ld" in link and "build/win/obj-release/src/pc/launcher/launcher.o" in link
    assert "build/win/obj/src/pc/game/" not in link.split("|", 1)[0]         # none of the developer objects of pc_game's own sources
    release = re.findall(r"build (build/win/obj-release/\S+): (cc|cxx) (\S+)[^\n]*\n((?:  .*\n)+)", text + "\n")
    assert len(release) == len(configure_win.win_sources(ROOT)["pcgame"]) + 1
    for _, _, _, body in release:
        assert "-DPC_RELEASE" in body and "PC_REPO_ROOT" not in body, body
    for name in ("pc_game", "pc_selftest"):        # developer programs: the root define, no PC_RELEASE
        objs = [o for o in re.findall(r"build (build/win/obj/src/pc/(?:game|selftest)/\S+\.o): cc \S+[^\n]*\n  cflags = (.*)", text)
                if f"/{'game' if name == 'pc_game' else 'selftest'}/" in o[0]]
        assert objs and all("PC_REPO_ROOT" in fl and "PC_RELEASE" not in fl for _, fl in objs), name
