#!/usr/bin/env python3
"""The Windows build's ninja file: `build/win/build.ninja` (M11 D5 spike, docs/pc-windows.md).

    .venv/bin/python tools/pc/win/configure_win.py [--mingw PREFIX] [--build-dir build/win] [--elf build/us/main.elf] [--repo-root /MML1/mml]
    ninja -f build/win/build.ninja             # pc_selftest.exe, pc_threadtest.exe, pc_game.exe, ...

Cross-compiles the PC port for Windows x86-64 with MinGW-w64 (GCC 13, `x86_64-w64-mingw32-gcc`; tools/pc/win/mingw_install.sh installs it
without root into PREFIX, default `bin/mingw-w64`; the environment variable MML_MINGW overrides the default). The same sources and flags as
tools/pc/configure_pc.py's Linux build, with these differences:

  * the compiler and binutils are MinGW's; `-fno-pie` is dropped (PE images are relocatable; no fixed-address placement, docs/PLAN.md D5);
  * `-D__USE_MINGW_ANSI_STDIO=1` (C99 printf: %zu, %lld) and `-Wno-format` (gcc checks `format(printf)` against the MS printf on this
    target; the Linux build keeps the format checks);
  * the runtime, the tests and the game program get `-include src/pc/win/posix_compat.h -Isrc/pc/win/include` (the POSIX stand-ins), and
    src/pc/win/*.c joins the runtime archive in place of the sources WIN_REPLACED lists (the Windows card host (ported, m7-wincard1) and the Jev link (not ported yet));
  * every program links `-static` (no MinGW DLLs to ship), `binmode.o` (stdio streams in binary mode; open() is made binary by
    posix_compat.h's O_NOFOLLOW/O_CLOEXEC, which every runtime open names) and `-mconsole`;
  * the generators run on the Windows build's own COFF objects (standalone: no Linux PC build needed; m7-wincfg1): `syms.ld` by
    gen_syms.py `--nm` (MinGW's nm), the closure's C files by closure.py `--binutils` (MinGW's nm and objdump) `--libc mingw` and
    `--rename` for each Psy-Q rename below; their syms.ld, stubs.c, r4_main.c and r4_ovl.c are byte-identical to the Linux build's for the
    same sources (docs/pc-windows.md, dependency 21);
  * the overlays are linked by tools/pc/win/ovl_link_win.py (ovl_link.py's map, MinGW's ld/nm/objcopy);
  * libchdr and SDL3 are cross-built by tools/pc/win/build_deps_win.py into the build directory.

Programs: pc_game (with the ImGui launcher: `-DPC_GAME_LAUNCHER`, m7-winwindow1), the native test programs listed below, and the
CD/XA/data diagnostic tools. pc_game.exe carries the launcher as on Linux: Dear ImGui's core and SDL3 backends from the pinned
tools/imgui, compiled with MinGW's g++ in this ninja file (LAUNCHER_IMGUI), the banner embedded, and the program linked by g++
(`-static` takes libstdc++ and libgcc in; no extra DLLs). LICENSE.imgui.txt is copied beside the programs.
The release program build/win/release/pc_game.exe (m7-relpath1fix1, RP-Q2 (b)) is pc_game.exe without the build path: its own
objects (obj-release/) take -DPC_RELEASE and no PC_REPO_ROOT, its link --strip-debug; the developer pc_game.exe and the tests are unchanged.
Both pc_game programs carry an icon resource (m7-rel10name1): tools/pc/win/app_ico.c, built and run with the host gcc, writes
gen/pc_game.ico from the window icon's drawing (pc_app_icon_pixels: 16, 32, 48, 256 pixels), and MinGW's windres compiles
src/pc/win/pc_game.rc with it and utf8.manifest (the UTF-8 process code page) into obj/gen/pc_game_rc.o; nothing in it depends on the date or the build path.
pc_cardtest belongs to wincard1. pc_functest stays Linux-only (user ruling 2026-12-01); the deliberate sanitizer faults in pc_santest
belong to the Linux sanitizer build. Windows fatal/guard tests use child_test_win.c and CreateProcessW.
Exit 0; 2 for a setup error.
"""
import argparse
import io
import os
import shlex
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import configure_pc as cp  # noqa: E402
import ninja_syntax  # noqa: E402
import pc_check  # noqa: E402

TRIPLE = "x86_64-w64-mingw32"
DEFAULT_MINGW = "bin/mingw-w64"
# PC_REPO_ROOT of the Windows programs: the folder they run in on the Windows PC, as a drive-less path on the current drive (C:\\MML1\\mml; the
# runtime's output rules take '/'-rooted paths: src/pc/win/posix_compat.c, pc_win_realpath)
DEFAULT_REPO_ROOT = "/MML1/mml"
WIN_DIR = "src/pc/win/"
# runtime sources that have a Windows stand-in in src/pc/win/ (the Linux file is left out of the Windows archive)
WIN_REPLACED = {"src/pc/card/card_host.c": "src/pc/win/card_host_win.c", "src/pc/game/jev_link.c": "src/pc/win/jev_link_win.c"}
# programs of their own in src/pc/win/, each from its one source: never in the runtime archive (a second rule for the same object)
WIN_PROGRAMS = {"src/pc/win/screen_capture_win.c"}
# -mcmodel=small: MinGW's default (medium) reaches every extern through a `.refptr.NAME` COMDAT, which the overlay prefixing would split
# per overlay; the image is far below 2 GiB, so direct RIP-relative references reach everything
# The Psy-Q kernel call EnterCriticalSection (src/pc/psyq/libkernel.c) has a Win32 namesake that the static CRT and winpthreads call: the
# Psy-Q one is renamed in every object (ExitCriticalSection, which Win32 lacks, keeps its pair's name for symmetry)
# Keep the game hook separate from the MinGW CRT constructor dispatcher. GCC's implicit call bypasses the preprocessor.
PSYQ_RENAMES = ["-DEnterCriticalSection=PsyQ_EnterCriticalSection", "-DExitCriticalSection=PsyQ_ExitCriticalSection",
                "-D__main=PsyQ_main"]
WIN_FLAGS = ["-D__USE_MINGW_ANSI_STDIO=1", "-Wno-format", "-mcmodel=small", *PSYQ_RENAMES]
COMPAT = ["-include", "src/pc/win/posix_compat.h", "-Isrc/pc/win/include"]
LINK_FLAGS = ["-m64", "-static"]
# runtime test programs (configure_pc's directory and program names) that build on Windows as they are; linked with libpcrt.a and arena.ld
# the ImGui launcher in pc_game.exe (m7-winwindow1): configure_pc's upstream file list and C++ flags without -fno-pie
LAUNCHER_DIR = "src/pc/launcher"
LAUNCHER_IMGUI = ["imgui", "imgui_draw", "imgui_tables", "imgui_widgets", "backends/imgui_impl_sdl3", "backends/imgui_impl_sdlrenderer3"]
LAUNCHER_CXX = ["-m64", "-std=c++17", "-O2", "-g", "-fdata-sections", "-ffunction-sections"]
# the release program (m7-relpath1fix1): build/win/release/pc_game.exe, as build/pc/release/pc_game on Linux
PCGAME_RELEASE = "release/" + cp.PCGAME_NAME
# with MML_VK=1 (m7-winvk20a): the presenter's test program, and the stand-in Vulkan loaders by name with their compiler flags
VKTEST_NAME = "pc_vkpresenttest"
VK_FAKES = {"fakevk": "", "fakevk_noentry": "-DNO_ENTRY"}
WIN_RT_TESTS = [("gtetest", cp.GTETEST_NAME), ("datatest", cp.DATATEST_NAME), ("sputest", cp.SPUTEST_NAME)]


def win_sources(root):
    """configure_pc.pc_sources(root) by name, with the Windows replacements applied to the runtime and the game program."""
    names = ("game runtime sdl selftest gputest gpusoft gtetest cdtest cdcheck xatest xacheck xaplay padtest padinput datatest datacheck "
             "santest threadtest pcgame libgtetest sndtest sputest videotest functest cardtest").split()
    src = dict(zip(names, cp.pc_sources(root)))
    win = sorted(p.relative_to(root).as_posix() for p in (root / WIN_DIR).glob("*.c"))
    replacing = set(WIN_REPLACED.values())
    src["runtime"] = [r for r in src["runtime"] if r not in WIN_REPLACED] + [w for w in win if w not in replacing and w not in WIN_PROGRAMS and not w.endswith("_test_win.c")] + \
        [w for r, w in WIN_REPLACED.items() if r in src["runtime"]]
    src["pcgame"] = [r if r not in WIN_REPLACED else WIN_REPLACED[r] for r in src["pcgame"]]
    return src


def generate(root, b, mingw, flags_of, elf, out, repo_root=DEFAULT_REPO_ROOT):
    b = b.rstrip("/")
    usr = f"{mingw}/usr"
    tc = f"{usr}/bin/{TRIPLE}-"
    tools = f"{usr}/{TRIPLE}/bin"
    src = win_sources(root)
    pc_flags = [f for f in cp.PC_FLAGS if f != "-fno-pie"] + WIN_FLAGS
    sdl_install = f"{b}/sdl3/install"
    sdl_stamp = [f"{sdl_install}/lib/libSDL3.a", f"{sdl_install}/include/SDL3/SDL.h", f"{sdl_install}/lib/pkgconfig/sdl3.pc"]
    from build_libchdr import ARCHIVES
    chdr_libs = [f"{b}/chdr/{name}" for name in ARCHIVES]

    n = ninja_syntax.Writer(out, width=120)
    n.comment("generated by tools/pc/win/configure_win.py: do not edit")
    n.variable("ninja_required_version", "1.7")
    n.variable("chdr", " ".join(chdr_libs))
    n.rule("cc", command=f"{tc}gcc $cflags -MMD -MF $out.d -c $in -o $out", depfile="$out.d", deps="gcc", description="CC $in")
    n.rule("ar", command=f"rm -f $out && {tc}ar rcs $out $in", description="AR $out")
    n.rule("ovlink", command=f"{cp.PYTHON} tools/pc/win/ovl_link_win.py --tools {tools} --id $id --elf $elf --out $out $in",
           description="OVL $id")
    n.rule("chdr", command=f"{cp.PYTHON} tools/pc/win/build_deps_win.py chdr --mingw {usr} --build {b}/chdr", description="LIBCHDR (MinGW)",
           restat=True)
    n.rule("sdl3", command=f"{cp.PYTHON} tools/pc/win/build_deps_win.py sdl3 --mingw {usr} --build {b}/sdl3", description="SDL3 (MinGW)",
           pool="console")
    sdl_libs = f"PKG_CONFIG_PATH={sdl_install}/lib/pkgconfig PKG_CONFIG_SYSROOT_DIR= pkg-config --static --libs sdl3"
    binmode = f"$$({tc}gcc -print-file-name=binmode.o)"
    base = f"{tc}gcc {' '.join(LINK_FLAGS)} {binmode}"
    n.rule("link", command=f"{base} -Wl,--gc-sections -o $out $objs -Wl,--start-group $libs -Wl,--end-group $chdr $syms "
                           f"-T {cp.ARENA_LD} $sdl -lm -ldbghelp -mconsole -lshell32 -lole32 -luuid", description="LINK $out")
    # the generators on this build's COFF objects (m7-wincfg1): MinGW's nm/objdump, MinGW's C library, the Psy-Q renames undone
    ovl_dir = (Path(elf).parent / "ovl").as_posix()
    n.rule("gensyms", command=f"{cp.PYTHON} tools/pc/gen_syms.py --elf {elf} --aliases {cp.LINK_ALIASES} --nm {tc}nm --out $out "
                              f"$ovl_elfs $in", description="GEN $out")
    renames = " ".join(f"--rename {r[len('-D'):]}" for r in PSYQ_RENAMES)     # -DOLD=NEW -> --rename OLD=NEW
    n.rule("closure", command=f"{cp.PYTHON} tools/pc/closure.py --build-dir {b} --elf {elf} --ovl-elf-dir {ovl_dir} --out {b}/closure "
                              f"--binutils {tc} --libc mingw {renames}", description="CLOSURE", restat=True)
    # the launcher (m7-winwindow1): C++ objects, the banner embedded, the licence notice; pc_game.exe links with g++ (linkxx)
    n.rule("cxx", command=f"{tc}g++ $cxxflags -MMD -MF $out.d -c $in -o $out", depfile="$out.d", deps="gcc", description="CXX $in")
    n.rule("embed", command=f"{cp.PYTHON} tools/pc/embed_file.py $in $out $symbol", description="EMBED $out")
    n.rule("copy_notice", command="cp $in $out", description="NOTICE $out")
    # the exe's icon (m7-rel10name1): tools/pc/win/app_ico.c on the host draws pc_app_icon_pixels into a .ico, windres compiles
    # src/pc/win/pc_game.rc (the icon found on its include path) into a COFF object that both pc_game programs link; the
    # preprocessor's flags go one per --preprocessor-arg (windres runs --preprocessor as one program name, spaces included)
    n.rule("host_cc", command="gcc -std=gnu17 -O2 -Wall -Wextra -Werror -DPC_APP_ICON_PIXELS_ONLY -o $out $in", description="HOSTCC $out")
    n.rule("app_ico", command="$in $out", description="ICON $out")
    n.rule("windres", command=f"{tc}windres --preprocessor={tc}gcc --preprocessor-arg=-E --preprocessor-arg=-xc "
                              f"--preprocessor-arg=-DRC_INVOKED --include-dir {b}/gen --include-dir src/pc/win -O coff -i $in -o $out", description="WINDRES $out")
    n.rule("linkxx", command=f"{tc}g++ {' '.join(LINK_FLAGS)} {binmode} -Wl,--gc-sections -o $out $objs -Wl,--start-group $libs "
                             f"-Wl,--end-group $chdr $syms -T {cp.ARENA_LD} $sdl -lm -ldbghelp -mconsole -lshell32 -lole32 -luuid", description="LINK $out")
    n.newline()

    def edge(o, rule, inputs, **kw):
        n.build(o, rule, inputs, **kw)
        return o

    n.build(sdl_stamp, "sdl3", cp.SDL_MARKER, implicit=["tools/pc/win/build_deps_win.py"])
    n.build(chdr_libs, "chdr", ["tools/pc/win/build_deps_win.py"])

    def objects(sources, flags, order_only=None):
        return [edge(f"{b}/obj/{rel[:-2]}.o", "cc", rel, variables={"cflags": " ".join(cp.unique(flags(rel)))}, order_only=order_only)
                for rel in sources]

    main_game, overlay_game = cp.split_overlays(src["game"])
    # The pre-spike save-layout offset assertion casts a constant offset to long
    # (LLP64 Windows). Keep the assertion and its warning; only this file's
    # pointer-cast warning is nonfatal. The warning currently comes only from that offset assertion.
    win_card_assert = {"src/main/memcard_save.c": ["-Wno-error=pointer-to-int-cast"]}
    game_objs = objects(main_game, lambda rel: cp.game_cflags(flags_of(rel), pc_flags) + win_card_assert.get(rel, []))
    ovl_objs = []
    _, *ovl_elfs = cp.data_elfs(root, elf, src["game"])
    for oid, ovl_elf in zip(sorted(overlay_game), ovl_elfs):
        o = objects(overlay_game[oid], lambda rel: cp.game_cflags(flags_of(rel), pc_flags))
        ovl_objs.append(edge(f"{b}/ovl/{oid}.o", "ovlink", o, implicit=[ovl_elf, "tools/pc/ovl_link.py", "tools/pc/win/ovl_link_win.py"],
                             variables={"id": oid, "elf": ovl_elf}))
    rt_flags = pc_flags + cp.OWN_WARN + COMPAT + cp.RUNTIME_INCLUDES + ["-Itools/libchdr/include", "-Isrc/pc/game"]
    # wintests1: this is a target path; resolving C:/... on Linux prepends the checkout.
    target_root = str(repo_root).replace("\\", "\\\\").replace('"', '\\"')
    root_define = shlex.quote('-DPC_REPO_ROOT="%s"' % target_root).replace("$", "$$")
    sdl_inc = f"-I{sdl_install}/include"
    # m7-vkbase1 (shared M11 block): the 2.0 Vulkan renderer's sources, as tools/pc/configure_pc.py builds them. With MML_VK=1 they
    # compile against the pinned headers (the same plain C headers; `vulkan-1.dll` is opened at run time) and the SPIR-V headers the
    # host's pinned compiler makes; without it they are empty translation units. The comparison harness is not built for Windows yet.
    vk = cp.vk_build(root)
    fsr = cp.fsr_build(n, b, vk, "windows", tc)
    vk_flags, vk_headers = [], []
    if vk:
        vk_headers = cp.shader_headers(n, edge, b, vk)
        vk_flags = ["-DMML_VK", "-isystem", f"{vk['sdk']}/include", f"-I{b}/vk"]
    if fsr:
        vk_flags.append("-DMML_FSR")
        src["runtime"].append(cp.VK_SRC_DIR + "ffx_loader.c")
    rt_objs = objects([r for r in src["runtime"] if not cp.vk_source(r)], lambda rel: rt_flags)
    rt_objs += objects([r for r in src["runtime"] if cp.vk_source(r)], lambda rel: rt_flags + vk_flags,
                       order_only=vk_headers or None)
    rt_objs.append(cp.upscale_object(edge, b, vk, fsr, "windows"))
    sdl_objs = objects(src["sdl"], lambda rel: rt_flags + cp.title_flags(b, rel) + [sdl_inc], order_only=sdl_stamp[1])
    libgame = edge(f"{b}/libgame.a", "ar", game_objs)
    libpcovl = edge(f"{b}/libpcovl.a", "ar", ovl_objs)
    libpcrt = edge(f"{b}/libpcrt.a", "ar", rt_objs)
    libpcsdl = edge(f"{b}/libpcsdl.a", "ar", sdl_objs)
    syms = edge(f"{b}/syms.ld", "gensyms", game_objs + rt_objs,
                implicit=[elf, "tools/pc/gen_syms.py", "tools/ovl_symbols.py", cp.LINK_ALIASES, *ovl_elfs],
                variables={"ovl_elfs": " ".join(f"--overlay-elf {e}" for e in ovl_elfs)})
    closure_out = [f"{b}/closure/stubs.c", f"{b}/closure/r4_main.c", f"{b}/closure/r4_ovl.c", f"{b}/closure/closure.json"]
    n.build(closure_out, "closure", [libgame, *ovl_objs],
            implicit=[libpcrt, elf, *ovl_elfs, *[e[:-4] + ".bin" for e in ovl_elfs], "objdiff.json", "tools/pc/closure.py",
                      "tools/pc/gen_syms.py", "tools/ovl_symbols.py", cp.LINK_ALIASES, "tools/pc/redux_fncov.py", "tools/progress.py"])
    closure = closure_out[:3]
    stub_flags = cp.unique(rt_flags + ["-fno-builtin", "-foptimize-sibling-calls"])
    stub_objs = [edge(f"{b}/closure/{Path(c).stem}.o", "cc", c, variables={"cflags": " ".join(stub_flags)}) for c in closure]
    libpcstubs = edge(f"{b}/libpcstubs.a", "ar", stub_objs)
    n.build("libs", "phony", [libgame, libpcrt, libpcovl])

    progs = []

    def program(name, objs, libs, with_syms=True, with_sdl=False, rule="link", order_only=None):
        exe = f"{b}/{name}.exe"
        force = ""
        if fsr and libpcrt in libs:
            # m7-fsrlive20a: any program of libpcrt.a can take upscale.o in (pc_videotest does, through the SDL output): PE --gc-sections
            # drops a section only after its references are resolved, so each gets AMD's library and the C++ runtime (g++ links)
            libs = [*libs, *fsr]
            rule = "linkxx" if rule == "link" else rule
            if name in (cp.PCGAME_NAME, PCGAME_RELEASE):
                force = "-Wl,-u,ffxCreateContext "
        progs.append(edge(exe, rule, objs, order_only=order_only, implicit=[*libs, *chdr_libs, cp.ARENA_LD, *([syms] if with_syms else []),
                                                         *(sdl_stamp if with_sdl else [])],
                          variables={"objs": " ".join(objs), "libs": force + " ".join(libs), "syms": syms if with_syms else "",
                                     "sdl": f"$$({sdl_libs})" if with_sdl else ""}))

    child_objs = objects(["src/pc/win/child_test_win.c"], lambda rel: rt_flags)
    st_objs = child_objs + objects(src["selftest"], lambda rel: rt_flags + [root_define, sdl_inc], order_only=sdl_stamp[1])
    program(cp.SELFTEST_NAME, st_objs, [libpcsdl, libpcrt, libgame], with_sdl=True)
    tht_objs = child_objs + objects(src["threadtest"], lambda rel: rt_flags)
    # PE --gc-sections keeps more of game.o: its asm callees' stubs, and (m7-fsrlive20a) by way of render_scale.c and upscale/live.c the
    # Options screen, which needs the input layer (libpcsdl.a) and the settings file's objects
    config_objs = [f"{b}/obj/src/pc/game/{name}.o" for name in ("user_paths", "user_config")]     # cardtest --app-start: an app's settings and cards
    program(cp.THREADTEST_NAME, tht_objs + config_objs, [libpcsdl, libpcrt, libgame, libpcstubs], with_sdl=True)
    for key, name in WIN_RT_TESTS:
        program(name, objects(src[key], lambda rel: rt_flags), [libpcrt], with_syms=False)
    # Native card-host tests replace the POSIX fork/signal harness only. The
    # image, BIOS model and replay tests are exactly the Linux sources.
    card_sources = [r for r in src["cardtest"] if not r.endswith("/host_test.c")]
    card_sources.append("src/pc/win/card_host_test_win.c")
    card_objs = objects(card_sources, lambda rel: rt_flags + [root_define] +
                       (["-Dmain=pc_cardtest_main"] if rel.endswith("/cardtest.c") else []))
    program(cp.CARDTEST_NAME, card_objs + config_objs, [libpcrt], with_syms=False)
    # m7-xboxsave20a: starts a test program as a console starts an app (run_remote.py --app)
    n.rule("link_applaunch", command=f"{base} -municode -o $out $in -ladvapi32", description="LINK $out")
    progs.append(edge(f"{b}/pc_applaunch.exe", "link_applaunch", objects(["src/pc/win/app_launch_test_win.c"], lambda rel: rt_flags)))
    # m7-winfull20a: a part of the screen as the display gets it (vk_run.ps1 judges the window run's pictures from it)
    n.rule("link_screencap", command=f"{base} -municode -o $out $in -ldxguid -luuid", description="LINK $out")
    progs.append(edge(f"{b}/pc_screencap.exe", "link_screencap", objects(sorted(WIN_PROGRAMS), lambda rel: rt_flags)))
    pcg_objs = objects(src["pcgame"], lambda rel: rt_flags + [root_define, sdl_inc, "-DPC_GAME_LAUNCHER"] + cp.title_flags(b, rel) + cp.version_include(b, rel), order_only=sdl_stamp[1])
    # the ImGui launcher (m7-winwindow1), as configure_pc's with_launcher block
    imgui = "tools/imgui"
    cxx_flags = [*LAUNCHER_CXX, sdl_inc, f"-I{imgui}", f"-I{imgui}/backends"]

    def cxx_object(source, extra):
        return edge(f"{b}/obj/{source}.o", "cxx", f"{source}.cpp", order_only=sdl_stamp[1],
                    variables={"cxxflags": " ".join([*cxx_flags, *extra, *cp.title_flags(b, source + '.cpp')])})

    libimgui = edge(f"{b}/libimgui.a", "ar", [cxx_object(f"{imgui}/{name}", []) for name in LAUNCHER_IMGUI])
    banner_c = edge(f"{b}/gen/launcher_banner.c", "embed", "docs/images/banner.jpg", implicit=["tools/pc/embed_file.py"],
                    variables={"symbol": "pc_launcher_banner_jpg"})
    banner_o = edge(f"{b}/obj/gen/launcher_banner.o", "cc", banner_c,
                    variables={"cflags": " ".join(["-m64", "-std=gnu17", "-O2", "-fdata-sections", *cp.OWN_WARN])})
    notice = edge(f"{b}/LICENSE.imgui.txt", "copy_notice", f"{imgui}/LICENSE.txt")
    app_ico_tool = edge(f"{b}/host/app_ico", "host_cc", ["tools/pc/win/app_ico.c", "src/pc/sdl/app_identity.c"],
                        implicit=["src/pc/sdl/app_identity.h"])
    app_ico = edge(f"{b}/gen/pc_game.ico", "app_ico", app_ico_tool)
    icon_o = edge(f"{b}/obj/gen/pc_game_rc.o", "windres", "src/pc/win/pc_game.rc", implicit=[app_ico, "src/pc/win/utf8.manifest"])
    pcg_objs += [cxx_object(f"{LAUNCHER_DIR}/launcher", cp.OWN_WARN), banner_o, icon_o]
    program(cp.PCGAME_NAME, pcg_objs, [libpcsdl, libpcrt, libgame, libpcovl, libpcstubs, libimgui], with_sdl=True, rule="linkxx",
            order_only=[notice])
    # The release pc_game.exe (m7-relpath1fix1; user ruling RP-Q2 (b), 2026-12-01; configure_pc's PCGAME_RELEASE on Linux): pc_game's own
    # sources and the launcher compiled again into obj-release/ with -DPC_RELEASE and no root define (pc_main.c takes the executable's
    # folder, pc_win_data_root), linked with --strip-debug (the debug sections name the build checkout). The developer pc_game.exe and the
    # test programs keep the root define. tools/pc/dist.py (--check-exe) checks it holds neither the checkout path nor $HOME.
    # --no-insert-timestamp: no link time in the PE header, so a rebuild gives the same bytes (m7-winrepro1).
    n.rule("linkxx_release", command=f"{tc}g++ {' '.join(LINK_FLAGS)} {binmode} -Wl,--gc-sections -Wl,--strip-debug "
                                     f"-Wl,--no-insert-timestamp -o $out $objs "
                                     f"-Wl,--start-group $libs -Wl,--end-group $chdr $syms -T {cp.ARENA_LD} $sdl -lm -ldbghelp -mconsole "
                                     f"-lshell32 -lole32 -luuid", description="LINK $out")
    release_flags = rt_flags + [sdl_inc, "-DPC_GAME_LAUNCHER", "-DPC_RELEASE"]
    rel_objs = [edge(f"{b}/obj-release/{rel[:-2]}.o", "cc", rel, variables={"cflags": " ".join(cp.unique(release_flags + cp.title_flags(b, rel) + cp.version_include(b, rel)))},
                     order_only=sdl_stamp[1]) for rel in src["pcgame"]]
    rel_objs.append(edge(f"{b}/obj-release/{LAUNCHER_DIR}/launcher.o", "cxx", f"{LAUNCHER_DIR}/launcher.cpp", order_only=sdl_stamp[1],
                         variables={"cxxflags": " ".join([*cxx_flags, *cp.OWN_WARN, "-DPC_RELEASE", *cp.title_flags(b, f"{LAUNCHER_DIR}/launcher.cpp")])}))
    rel_objs += [banner_o, icon_o]
    program(PCGAME_RELEASE, rel_objs, [libpcsdl, libpcrt, libgame, libpcovl, libpcstubs, libimgui], with_sdl=True,
            rule="linkxx_release", order_only=[notice])
    # Synthetic backtrace probe has no game, SDL, arena or disc dependency.
    n.rule("link_backtrace", command=f"{base} -Wl,--gc-sections -o $out $in -ldbghelp -mconsole",
           description="LINK $out")
    bt_sources = ["src/pc/win/backtrace_test_win.c"]
    bt_objs = objects(bt_sources, lambda rel: rt_flags) + [f"{b}/obj/src/pc/win/backtrace_win.o"]
    progs.append(edge(f"{b}/pc_backtracetest.exe", "link_backtrace", bt_objs))
    # wintests1: remaining automated runtime tests (cardtest belongs to wincard1).
    for key, name in [("gputest", cp.GPUTEST_NAME), ("gpusoft", cp.GPUSOFT_NAME),
                      ("cdtest", cp.CDTEST_NAME), ("xatest", cp.XATEST_NAME),
                      ("padtest", cp.PADTEST_NAME), ("libgtetest", cp.LIBGTETEST_NAME),
                      ("sndtest", cp.SNDTEST_NAME), ("cdcheck", cp.CDCHECK_NAME),
                      ("xacheck", cp.XACHECK_NAME), ("datacheck", cp.DATACHECK_NAME)]:
        program(name, (child_objs if key in ("sndtest", "libgtetest", "padtest", "gpusoft") else []) + objects(src[key], lambda rel: rt_flags + [root_define]),
                [libpcrt], with_syms=key in ("libgtetest", "cdcheck"))
    for key, name in [("padinput", cp.PADINPUT_NAME), ("videotest", cp.VIDEOTEST_NAME), ("xaplay", cp.XAPLAY_NAME)]:
        program(name, objects(src[key], lambda rel: rt_flags + [root_define, sdl_inc], order_only=sdl_stamp[1]),
                [libpcsdl, libpcrt], with_syms=False, with_sdl=True)
    if vk:
        # m7-winvk20a: the presenter's test and the stand-in loaders for its failure paths (tools/pc/win/vk_run.py --failures). The DLLs are
        # inputs of that run only: they stay out of `all` and out of the programs' folders (win_check.sh refuses a DLL there).
        program(VKTEST_NAME, objects(["tests/pc_vkpresent.c"], lambda rel: rt_flags + [sdl_inc, "-DWITH_VULKAN"], order_only=sdl_stamp[1]),
                [libpcsdl, libpcrt], with_syms=False, with_sdl=True)
        n.rule("link_dll", command=f"{tc}gcc -m64 -std=gnu17 -O2 {' '.join(cp.OWN_WARN)} -isystem {vk['sdk']}/include $defs -shared "
                                   f"-static-libgcc -o $out $in", description="DLL $out")
        n.build("vktest", "phony", [edge(f"{b}/vktest/{name}.dll", "link_dll", "tests/vk_fake_loader.c", variables={"defs": defs})
                                    for name, defs in VK_FAKES.items()])
    # winpaths1: native filesystem controls (synthetic files only).
    # It links pc_game's resources too: the manifest's UTF-8 code page is part of what it tests (m7-win20a).
    path_objs = objects(["src/pc/win/paths_test_win.c"], lambda rel: rt_flags) + [f"{b}/obj/src/pc/game/user_paths.o", f"{b}/obj/src/pc/game/user_config.o", icon_o]
    path_objs.append(f"{b}/obj/src/pc/features/settings/settings_open.o")     # m7-inimsg20ajoin: the start's opener in an app's folder
    # --wrap: the test runs the real pc_old_page() and then leaves the errno of its choice (m7-inierr20a)
    # arena.ld: the card host it starts (m7-cardbrowse20a) brings the card model and with it the arena's two symbols
    n.rule("link_winpaths", command=f"{base} -Wl,--gc-sections -Wl,--wrap=pc_old_page -o $out $in -T {cp.ARENA_LD} -lshell32 -lole32 -luuid",
           description="LINK $out")
    progs.append(edge(f"{b}/pc_winpathstest.exe", "link_winpaths", [*path_objs, libpcrt], implicit=[cp.ARENA_LD]))
    n.build("all", "phony", progs)
    n.default("all")
    return progs


def main(argv=None):
    ap = argparse.ArgumentParser(description="Write the Windows (MinGW-w64) build's ninja file.")
    ap.add_argument("--mingw", default=os.environ.get("MML_MINGW", DEFAULT_MINGW),
                    help=f"the toolchain prefix (tools/pc/win/mingw_install.sh's PREFIX; default $MML_MINGW or {DEFAULT_MINGW})")
    ap.add_argument("--build-dir", default="build/win")
    ap.add_argument("--elf", default="build/us/main.elf")
    ap.add_argument("--repo-root", default=DEFAULT_REPO_ROOT, help=f"PC_REPO_ROOT on the Windows PC (default {DEFAULT_REPO_ROOT}: C:\\MML1\\mml)")
    args = ap.parse_args(argv)
    try:
        if not (ROOT / args.mingw / "usr/bin" / f"{TRIPLE}-gcc").exists():
            raise cp.SetupError(f"{args.mingw}/usr/bin/{TRIPLE}-gcc not found: run tools/pc/win/mingw_install.sh {args.mingw}")
        for need in (args.elf, "objdiff.json"):
            if not (ROOT / need).is_file():
                raise cp.SetupError(f"{need} not found: run `make` first")
        text = io.StringIO()
        generate(ROOT, args.build_dir, args.mingw, lambda rel: pc_check.gcc_flags(ROOT, rel), args.elf, text,
                 repo_root=args.repo_root)
    except (cp.SetupError, pc_check.SetupError) as e:
        print(f"configure_win: error: {e}", file=sys.stderr)
        return 2
    path = ROOT / args.build_dir / "build.ninja"
    path.parent.mkdir(parents=True, exist_ok=True)
    cp.version20.write_header(args.build_dir, ROOT)
    if path.is_file() and path.read_text() == text.getvalue():          # up to date: not rewritten (make win, m7-wincfg1)
        print(f"configure_win: {args.build_dir}/build.ninja is up to date")
        return 0
    path.write_text(text.getvalue())
    print(f"configure_win: wrote {args.build_dir}/build.ninja")
    return 0


if __name__ == "__main__":
    sys.exit(main())
