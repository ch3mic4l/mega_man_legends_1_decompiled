"""tools/pc/win/configure_win.py, the Windows build's ninja file (m7-wincfg1): standalone (its own generator edges on its COFF objects, no
Linux PC build), and the setup errors. The ninja text only: nothing is compiled, no toolchain needed."""
import io
import os
import re
import subprocess
import sys
from pathlib import Path
from xml.etree import ElementTree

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
    closure = text.split("rule closure\n", 1)[1].splitlines()[0]
    assert (f"tools/pc/closure.py --build-dir build/win --elf build/us/main.elf --ovl-elf-dir build/us/ovl --out build/win/closure "
            f"--binutils {tc} --libc mingw --rename EnterCriticalSection=PsyQ_EnterCriticalSection "
            f"--rename ExitCriticalSection=PsyQ_ExitCriticalSection --rename __main=PsyQ_main") in closure
    # The game calls __main and closure supplies its stub. Both must leave MinGW's dispatcher alone.
    for source in ("src/main/game.c", "build/win/closure/stubs.c"):
        flags = text.split(f": cc {source}\n  cflags = ", 1)[1].splitlines()[0]
        assert "-D__main=PsyQ_main" in flags.split(), source
    assert "build build/win/syms.ld: gensyms " in text
    assert "build build/win/closure/stubs.c build/win/closure/r4_main.c build/win/closure/r4_ovl.c build/win/closure/closure.json: closure" in text
    assert "build build/win/closure/r4_main.o: cc build/win/closure/r4_main.c" in text


def test_every_program_links_the_build_s_own_syms():
    text = ninja_text()
    # pc_game links with g++ (linkxx: the ImGui launcher, m7-winwindow1); the others with gcc (link)
    for name, rule in (("pc_selftest", "link"), ("pc_threadtest", "link"), ("pc_game", "linkxx")):
        block = text.split(f"build build/win/{name}.exe: {rule} ", 1)[1].split("\nbuild ", 1)[0]
        assert "build/win/syms.ld" in block, name


def test_the_screen_capture_program_is_built():
    """m7-winfull20a: pc_screencap.exe (vk_run.ps1's pictures) from its one source and no game code. It imports neither d3d11.dll nor
    dxgi.dll (the tip gate's Windows build refused them: "imports non-system DLL(s): d3d11.dll, dxgi.dll"); it opens both at run time."""
    text = ninja_text()
    block = text.split("build build/win/pc_screencap.exe: link_screencap ", 1)[1].split("\nbuild ", 1)[0]
    assert block.split() == ["build/win/obj/src/pc/win/screen_capture_win.o"]
    rule = text.split("rule link_screencap\n", 1)[1].split("\nrule ", 1)[0]
    assert "-municode" in rule and "-ldxguid" in rule and "-ld3d11" not in rule and "-ldxgi " not in rule
    source = (ROOT / "src/pc/win/screen_capture_win.c").read_text()
    assert 'system_function(L"dxgi.dll", "CreateDXGIFactory1")' in source and 'system_function(L"d3d11.dll", "D3D11CreateDevice")' in source
    assert "LOAD_LIBRARY_SEARCH_SYSTEM32" in source
    # no direct call is left that the linker would turn into an import
    assert not re.search(r"(?<![\w\"])(CreateDXGIFactory1|D3D11CreateDevice)\(", source)


def test_no_file_is_built_by_two_rules():
    """m7-winfull20a: the first Windows build with pc_screencap stopped at "multiple rules generate ...screen_capture_win.o": every
    src/pc/win/*.c joins the runtime archive unless it is named as a program of its own. ninja refuses a second rule for one file."""
    outputs = []
    for line in ninja_text().splitlines():
        if line.startswith("build "):
            outputs += line[len("build "):].split(": ", 1)[0].replace(" | ", " ").split()
    twice = sorted({o for o in outputs if outputs.count(o) > 1})
    assert twice == [] and len(outputs) > 500
    assert "build/win/obj/src/pc/win/screen_capture_win.o" in outputs
    # and the program's source is in no archive
    for lib in ("libpcrt", "libpcsdl", "libgame"):
        block = ninja_text().split(f"build build/win/{lib}.a: ar ", 1)[1].split("\nbuild ", 1)[0]
        assert "screen_capture_win" not in block, lib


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


def test_both_pc_game_programs_link_the_icon_resource():
    """m7-rel10name1: the host tool tools/pc/win/app_ico.c (with the window icon's drawing, src/pc/sdl/app_identity.c) writes
    build/win/gen/pc_game.ico; windres compiles src/pc/win/pc_game.rc with it; pc_game.exe and the release pc_game.exe link the object."""
    text = ninja_text()
    assert "build build/win/host/app_ico: host_cc tools/pc/win/app_ico.c src/pc/sdl/app_identity.c | src/pc/sdl/app_identity.h" in text
    assert "build build/win/gen/pc_game.ico: app_ico build/win/host/app_ico" in text
    host_rule = text.split("rule host_cc\n", 1)[1].split("\n\n", 1)[0]
    assert "-DPC_APP_ICON_PIXELS_ONLY" in host_rule      # app_identity.c builds without SDL on the host
    assert "build build/win/obj/gen/pc_game_rc.o: windres src/pc/win/pc_game.rc | build/win/gen/pc_game.ico src/pc/win/utf8.manifest" in text
    rule = text.split("rule windres\n", 1)[1].split("\n\n", 1)[0]
    assert "x86_64-w64-mingw32-windres" in rule and "--include-dir build/win/gen" in rule
    for target in ("build/win/pc_game.exe: linkxx ", "build/win/release/pc_game.exe: linkxx_release "):
        link = text.split(f"build {target}", 1)[1].split("\nbuild ", 1)[0]
        assert "build/win/obj/gen/pc_game_rc.o" in link.split("|", 1)[0], target
    assert "pc_game.ico" not in text.split("build all: phony ", 1)[1].split("\n", 1)[0]     # win-check's PE list holds programs only


def test_the_windows_programs_take_utf8_paths():
    """m7-win20a: the manifest in pc_game.rc makes the process code page UTF-8; both pc_game programs and pc_winpathstest hold it."""
    space = "{http://schemas.microsoft.com/SMI/2019/WindowsSettings}"
    manifest = ElementTree.parse(ROOT / "src/pc/win/utf8.manifest")
    assert [e.text for e in manifest.iter(space + "activeCodePage")] == ["UTF-8"]
    assert '\n1 24 "utf8.manifest"\n' in (ROOT / "src/pc/win/pc_game.rc").read_text()
    text = ninja_text()
    assert "--include-dir src/pc/win" in text.split("rule windres\n", 1)[1].split("\n\n", 1)[0]
    for target in ("pc_game.exe: linkxx ", "release/pc_game.exe: linkxx_release ", "pc_winpathstest.exe: link_winpaths "):
        link = text.split(f"build build/win/{target}", 1)[1].split("\nbuild ", 1)[0]
        assert "build/win/obj/gen/pc_game_rc.o" in link.split("|", 1)[0], target


def test_vulkan_only_when_asked_for(monkeypatch):
    """m7-winvk20a: MML_VK=1 compiles the renderer in, adds the presenter's test program to `all` and the stand-in loaders to `vktest`
    only; no link names a Vulkan library, and without MML_VK nothing of it is in the build."""
    monkeypatch.setattr(configure_win.cp, "vk_build", lambda root: None)
    text = ninja_text()
    assert "MML_VK" not in text and "vktest" not in text and "pc_vkpresenttest" not in text
    monkeypatch.setattr(configure_win.cp, "vk_build", lambda root: {"sdk": "/sdk", "glslang": "/sdk/bin/glslang"})
    text = ninja_text()
    for name in ("vk_device", "present"):
        flags = text.split(f"build build/win/obj/src/pc/gpu/vk/{name}.o: cc ", 1)[1].split("\nbuild ", 1)[0]
        assert "-DMML_VK" in flags and "-isystem /sdk/include" in flags, name
    programs = text.split("build all: phony ", 1)[1].split("\n", 1)[0].split()
    assert "build/win/pc_vkpresenttest.exe" in programs and not [p for p in programs if p.endswith(".dll")]
    assert "build vktest: phony build/win/vktest/fakevk.dll build/win/vktest/fakevk_noentry.dll" in text
    assert "defs = -DNO_ENTRY" in text.split("build build/win/vktest/fakevk_noentry.dll: link_dll tests/vk_fake_loader.c", 1)[1].split("\nbuild ", 1)[0]
    assert "-lvulkan" not in text and "vulkan-1" not in text


def test_with_fsr_every_program_of_the_runtime_links_the_kit(monkeypatch):
    """m7-fsrlive20a: upscale.o in libpcrt.a needs AMD's library and the C++ runtime. pc_videotest.exe takes it in through the SDL
    output, so a build that gave them to the two pc_game programs alone stopped there."""
    kit = "build/win/fsr/libmml_ffx_fsr_vk.a"

    def links(fsr):
        monkeypatch.setattr(configure_win.cp, "fsr_build", lambda *a, **k: [kit] if fsr else [])
        monkeypatch.setattr(configure_win.cp, "upscale_object", lambda edge, b, vk, fsr, target: f"{b}/obj/upscale.o")
        found = {}
        for block in ninja_text().split("\nbuild ")[1:]:
            head, _, body = block.partition("\n")
            m = re.match(r"build/win/(\S+)\.exe: (link\w*) ", head)
            libs = re.search(r"^  libs = (.*)$", body, re.M)
            if m and libs and "build/win/libpcrt.a" in libs[1].split():
                found[m[1]] = (m[2], libs[1].split())
        return found

    without, with_kit = links(False), links(True)
    assert {"pc_videotest", "pc_xaplay", "pc_padinput", "pc_selftest", "pc_game", "release/pc_game"} <= set(with_kit) == set(without)
    for name, (rule, libs) in with_kit.items():
        game = name in ("pc_game", "release/pc_game")
        assert kit in libs, name
        assert rule in ("linkxx", "linkxx_release"), name            # g++: the C++ runtime
        assert ("-Wl,-u,ffxCreateContext" in libs) == game, name     # the games alone take it in unasked
        plain_rule, plain = without[name]
        assert kit not in plain and plain_rule == (rule if game else "link"), name


def test_the_thread_test_links_what_the_options_screen_needs():
    """m7-fsrlive20a: game.o brings the Options screen into pc_threadtest.exe (render_scale.c, upscale/live.c), with or without FSR."""
    block = ninja_text().split("build build/win/pc_threadtest.exe: link ", 1)[1].split("\nbuild ", 1)[0]
    objs = re.search(r"^  objs = (.*)$", block, re.M)[1].split()
    assert {"build/win/obj/src/pc/game/user_config.o", "build/win/obj/src/pc/game/user_paths.o"} <= set(objs)
    assert "build/win/libpcsdl.a" in re.search(r"^  libs = (.*)$", block, re.M)[1].split()
    assert "--libs sdl3" in re.search(r"^  sdl = (.*)$", block, re.M)[1]


def test_posix_compat_hides_mingw_deprecated_tell(tmp_path):
    """MinGW <io.h> (pulled in by <fcntl.h> in posix_compat.h) declares deprecated MSVC `long tell(int)`, colliding with
    static `tell(...)` helpers such as src/pc/features/interp/between.c. posix_compat.h must hide that declaration."""
    probe = tmp_path / "probe.c"
    probe.write_text("static void tell(int a, int b) { (void)a; (void)b; }\nvoid use_tell(void) { tell(1, 2); }\n")
    compat = str(ROOT / "src/pc/win/posix_compat.h")

    # Always-run synthetic check with host gcc + stub Windows headers declaring `long tell(int);` in <io.h>
    inc = tmp_path / "inc"
    (inc / "sys").mkdir(parents=True)
    (inc / "io.h").write_text("long tell(int _FileHandle);\n")
    (inc / "fcntl.h").write_text("#include <io.h>\n#define _O_BINARY 0\n")
    (inc / "direct.h").write_text("int _mkdir(const char *);\n")
    (inc / "sys/stat.h").write_text("struct stat { int st_mode; };\n")
    env = {**os.environ, "LC_ALL": "C"}
    r_ok = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-D_WIN32",
                           "-I", str(inc), "-include", compat, "-c", str(probe), "-o", str(tmp_path / "ok.o")],
                          capture_output=True, text=True, env=env)
    assert r_ok.returncode == 0, r_ok.stderr
    # Planted control: without posix_compat.h hiding `tell`, including <io.h> must fail with conflicting types.
    r_bad = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-D_WIN32",
                            "-I", str(inc), "-include", str(inc / "io.h"), "-c", str(probe), "-o", str(tmp_path / "bad.o")],
                           capture_output=True, text=True, env=env)
    assert r_bad.returncode != 0 and "conflicting types for 'tell'" in r_bad.stderr, r_bad.stderr

    # Real MinGW cross-compiler check when the pinned toolchain is installed (always in MJS).
    mingw_gcc = ROOT / "bin/mingw-w64/usr/bin/x86_64-w64-mingw32-gcc"
    if mingw_gcc.is_file():
        m_ok = subprocess.run([str(mingw_gcc), "-m64", "-std=gnu17", "-Wall", "-Wextra", "-Werror",
                               "-include", compat, "-c", str(probe), "-o", str(tmp_path / "mok.o")],
                              capture_output=True, text=True, env=env)
        assert m_ok.returncode == 0, m_ok.stderr
        m_bad = subprocess.run([str(mingw_gcc), "-m64", "-std=gnu17", "-Wall", "-Wextra", "-Werror",
                                "-include", "io.h", "-c", str(probe), "-o", str(tmp_path / "mbad.o")],
                               capture_output=True, text=True, env=env)
        assert m_bad.returncode != 0 and "conflicting types for 'tell'" in m_bad.stderr, m_bad.stderr
