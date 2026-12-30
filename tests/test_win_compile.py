"""Unit, planted-fault and contract-matrix tests for tools/pc/win/win_compile.py (m7-wingate20a)."""
from pathlib import Path
import stat
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))

import vk_inputs  # noqa: E402
import win_compile  # noqa: E402


def git(cwd, *args):
    p = subprocess.run(
        ["git", "-C", str(cwd), "-c", "user.name=t", "-c", "user.email=t@t", *args],
        capture_output=True, text=True,
    )
    assert p.returncode == 0, f"git {args}: {p.stderr}"
    return p.stdout.strip()


def make_fake_mingw(prefix, *, missing_tool=None, broken_gcc=False, objdump_script=None):
    sysroot = prefix / "usr" / win_compile.TRIPLE
    bindir = prefix / "usr" / "bin"
    sysroot.mkdir(parents=True, exist_ok=True)
    bindir.mkdir(parents=True, exist_ok=True)
    for tool in win_compile.REQUIRED_MINGW_TOOLS:
        if tool == missing_tool:
            continue
        p = bindir / f"{win_compile.TRIPLE}-{tool}"
        if tool == "gcc" and broken_gcc:
            p.write_text("#!/bin/sh\necho 'broken gcc' >&2\nexit 1\n")
        elif tool == "objdump" and objdump_script is not None:
            p.write_text(objdump_script)
        else:
            p.write_text("#!/bin/sh\necho 'fake tool 13.2'\nexit 0\n")
        p.chmod(p.stat().st_mode | stat.S_IXUSR)
    return prefix


# ------------------------------------------------------------------------------------------------ (a) Identity & selection

@pytest.mark.parametrize("path", [
    "src/pc/features/interp/between.c",
    "src/pc/gpu/vk/shaders/easu.frag",
    "src/main/memcard_save.c",
    "include/pc_hooks.h",
    "Makefile",
    "configure.py",
    "tools/tools.lock",
    "tools/pc/win/configure_win.py",
    "tools/pc/win/win_compile.py",
    "tools/pc/configure_pc.py",
    "tools/pc/vk_sdk.py",
    "tools/ovl_symbols.py",
    "config/compilers.yaml",
    "config/link_aliases.us.txt",
    "config/symbols.us.main.txt",
    "tests/pc_vkpresent.c",
    "docs/images/banner.jpg",
    "tools/imgui",
    "tools/libchdr",
    ".gitmodules",
    "tools/mjs/game_pins.json",
])
def test_touched_static_inputs_trigger(path):
    assert win_compile.touched([path]) == [path]


@pytest.mark.parametrize("path", [
    "docs/commands.md",
    "docs/claims.md",
    "README.md",
    "src/logo/logo_main.c",
    "config/symbols.us.logo.txt",
    "tools/orch/mergetip.sh",
    "tests/test_win_compile.py",
])
def test_touched_unrelated_paths_do_not_trigger(path):
    assert win_compile.touched([path], revs=["HEAD"], at=lambda _r, _c: set()) == []


def test_touched_candidate_without_revs_fails_closed():
    with pytest.raises(win_compile.Unsure, match="no revision given"):
        win_compile.touched(["tools/custom_helper.py"])


def test_touched_candidate_uses_census_and_fails_closed_on_opaque():
    assert win_compile.touched(["tools/custom_helper.py"], revs=["a" * 40], at=lambda _r, _c: {"tools/custom_helper.py"}) == ["tools/custom_helper.py"]
    assert win_compile.touched(["tools/custom_helper.py"], revs=["a" * 40], at=lambda _r, _c: set()) == []

    def opaque(_r, _c):
        raise vk_inputs.Opaque("syntax error")

    assert win_compile.touched(["tools/custom_helper.py"], revs=["a" * 40], at=opaque) == ["tools/custom_helper.py"]


def test_needed_for_merge_docs_vs_pc_and_bad_rev(tmp_path):
    git(tmp_path, "init", "-q", "-b", "main")
    (tmp_path / "docs").mkdir()
    (tmp_path / "src/pc").mkdir(parents=True)
    (tmp_path / "tools/pc/win").mkdir(parents=True)
    (tmp_path / "docs/a.md").write_text("v1\n")
    (tmp_path / "src/pc/a.c").write_text("int a = 1;\n")
    (tmp_path / "tools/pc/win/configure_win.py").write_text("x = 1\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-q", "-m", "base")
    base = git(tmp_path, "rev-parse", "HEAD")

    # Docs-only branch: not needed
    git(tmp_path, "checkout", "-qb", "docs-only")
    (tmp_path / "docs/a.md").write_text("v2\n")
    git(tmp_path, "add", "docs/a.md")
    git(tmp_path, "commit", "-q", "-m", "docs")
    docs_tip = git(tmp_path, "rev-parse", "HEAD")
    assert win_compile.needed_for_merge(base, [docs_tip], cwd=tmp_path) == []

    # PC code branch: needed
    git(tmp_path, "checkout", "-q", "main")
    git(tmp_path, "checkout", "-qb", "pc-edit")
    (tmp_path / "src/pc/a.c").write_text("int a = 2;\n")
    git(tmp_path, "add", "src/pc/a.c")
    git(tmp_path, "commit", "-q", "-m", "pc")
    pc_tip = git(tmp_path, "rev-parse", "HEAD")
    assert win_compile.needed_for_merge(base, [pc_tip], cwd=tmp_path) == ["src/pc/a.c"]

    # Bad revision: fail closed (Unsure)
    with pytest.raises(win_compile.Unsure):
        win_compile.needed_for_merge(base, ["deadbeef" * 5], cwd=tmp_path)


# --------------------------------------------------------------------------------------------- (b)-(c) Kits & prereqs

def test_check_prereqs_refuses_each_missing_file(tmp_path):
    (tmp_path / "build/us").mkdir(parents=True)
    (tmp_path / "bin/sdl3-src").mkdir(parents=True)
    (tmp_path / "build/us/main.elf").write_bytes(b"ELF")
    (tmp_path / "objdiff.json").write_text("{}")
    (tmp_path / "bin/.sdl3-src.sha256").write_text("abc\n")

    f = win_compile.Findings()
    assert win_compile.check_prereqs(f, tmp_path) is True and not f.items

    # Planted fault: empty objdiff.json
    (tmp_path / "objdiff.json").write_text("")
    f2 = win_compile.Findings()
    assert win_compile.check_prereqs(f2, tmp_path) is False
    assert any("objdiff.json" in item for item in f2.items)


def test_mingw_kit_explicit_and_missing_fail_closed(tmp_path):
    # Valid explicit MML_MINGW
    good = make_fake_mingw(tmp_path / "good")
    f = win_compile.Findings()
    assert win_compile.mingw_kit(f, env={"MML_MINGW": str(good)}, root=tmp_path) == good
    assert not f.items

    # Planted fault 1: explicit MML_MINGW missing dir -> fails closed even if bin/mingw-w64 exists
    make_fake_mingw(tmp_path / "bin/mingw-w64")
    f1 = win_compile.Findings()
    assert win_compile.mingw_kit(f1, env={"MML_MINGW": str(tmp_path / "missing")}, root=tmp_path) is None
    assert any("MML_MINGW" in item for item in f1.items)

    # Planted fault 2: missing one required tool (windres)
    partial = make_fake_mingw(tmp_path / "partial", missing_tool="windres")
    f2 = win_compile.Findings()
    assert win_compile.mingw_kit(f2, env={"MML_MINGW": str(partial)}, root=tmp_path) is None
    assert any("windres" in item for item in f2.items)

    # Planted fault 3: gcc --version exits non-zero
    broken = make_fake_mingw(tmp_path / "broken", broken_gcc=True)
    f3 = win_compile.Findings()
    assert win_compile.mingw_kit(f3, env={"MML_MINGW": str(broken)}, root=tmp_path) is None
    assert any("--version exited 1" in item for item in f3.items)

    # Planted fault 4: no bin/mingw-w64, no cache, download disabled -> MJS GAP
    empty_root = tmp_path / "empty_root"
    empty_root.mkdir()
    f4 = win_compile.Findings()
    res = win_compile.mingw_kit(
        f4, env={"XDG_CACHE_HOME": str(tmp_path / "cache"), "MML_WIN_NO_DOWNLOAD": "1"}, root=empty_root
    )
    assert res is None and any("MJS GAP: no MinGW-w64 kit" in item for item in f4.items)

    # Planted fault 5: installer exits non-zero -> MJS GAP
    (empty_root / "tools/pc/win").mkdir(parents=True)
    inst = empty_root / "tools/pc/win/mingw_install.sh"
    inst.write_text("#!/bin/sh\necho 'network down' >&2\nexit 1\n")
    f5 = win_compile.Findings()
    res5 = win_compile.mingw_kit(f5, env={"XDG_CACHE_HOME": str(tmp_path / "cache2")}, root=empty_root)
    assert res5 is None and any("mingw_install.sh exited 1" in item for item in f5.items)


# -------------------------------------------------------------------------------------- (d)-(f) Verify & input oracle

def test_parse_query_all_accepts_whole_and_refuses_truncated_or_empty():
    valid = "all:\n  input: phony\n    build/win/pc_game.exe\n    build/win/release/pc_game.exe\n  outputs:\n"
    assert win_compile.parse_query_all(valid) == ["build/win/pc_game.exe", "build/win/release/pc_game.exe"]
    with pytest.raises(ValueError, match="truncated"):
        win_compile.parse_query_all("all:\n  input: phony\n    build/win/pc_game.exe\n")
    with pytest.raises(ValueError, match="no programs"):
        win_compile.parse_query_all("all:\n  input: phony\n  outputs:\n")


def test_verify_programs_planted_faults(tmp_path, monkeypatch):
    # Create fake programs + fake objdump + fake dist.py
    (tmp_path / "build/win/release").mkdir(parents=True)
    (tmp_path / "tools/pc").mkdir(parents=True)
    (tmp_path / "tools/pc/dist.py").write_text("import sys\nsys.exit(0)\n")
    progs = list(win_compile.REQUIRED_ALL_PROGRAMS)
    for rel in progs:
        (tmp_path / rel).write_bytes(b"MZ" + b"\x00" * 64)

    ok_objdump = (
        "#!/bin/sh\n"
        "if [ \"$1\" = '-f' ]; then echo 'file format pei-x86-64'; exit 0; fi\n"
        "echo '    DLL Name: KERNEL32.dll'\n"
        "echo '    DLL Name: msvcrt.dll'\n"
        "exit 0\n"
    )
    prefix = make_fake_mingw(tmp_path / "mingw", objdump_script=ok_objdump)
    tc = str(prefix / "usr/bin" / f"{win_compile.TRIPLE}-")
    monkeypatch.setattr(win_compile, "PY", sys.executable)

    # Clean baseline passes
    f = win_compile.Findings()
    win_compile.verify_programs(f, progs, tc, root=tmp_path)
    assert not f.items

    # Fault 1: release/pc_game.exe omitted from progs
    f1 = win_compile.Findings()
    win_compile.verify_programs(f1, progs[1:], tc, root=tmp_path)
    assert any("release/pc_game.exe" in x for x in f1.items)

    # Fault 2: non-system DLL imported (vulkan-1.dll)
    bad_dll = (
        "#!/bin/sh\n"
        "if [ \"$1\" = '-f' ]; then echo 'file format pei-x86-64'; exit 0; fi\n"
        "echo '    DLL Name: KERNEL32.dll'\n"
        "echo '    DLL Name: vulkan-1.dll'\n"
        "exit 0\n"
    )
    prefix2 = make_fake_mingw(tmp_path / "mingw2", objdump_script=bad_dll)
    f2 = win_compile.Findings()
    win_compile.verify_programs(f2, progs, str(prefix2 / "usr/bin" / f"{win_compile.TRIPLE}-"), root=tmp_path)
    assert any("vulkan-1.dll" in x for x in f2.items)

    # Fault 3: objdump -p omits kernel32.dll (unparsed/incomplete import table)
    no_k32 = (
        "#!/bin/sh\n"
        "if [ \"$1\" = '-f' ]; then echo 'file format pei-x86-64'; exit 0; fi\n"
        "echo 'nothing here'\n"
        "exit 0\n"
    )
    prefix3 = make_fake_mingw(tmp_path / "mingw3", objdump_script=no_k32)
    f3 = win_compile.Findings()
    win_compile.verify_programs(f3, progs, str(prefix3 / "usr/bin" / f"{win_compile.TRIPLE}-"), root=tmp_path)
    assert any("kernel32.dll" in x for x in f3.items)

    # Fault 4: stray DLL beside built programs
    (tmp_path / "build/win/libgcc_s_seh-1.dll").write_bytes(b"DLL")
    f4 = win_compile.Findings()
    win_compile.verify_programs(f4, progs, tc, root=tmp_path)
    assert any("unexpected DLL beside programs" in x for x in f4.items)
    (tmp_path / "build/win/libgcc_s_seh-1.dll").unlink()

    # Fault 5: dist.py --check-whole exits 1 (truncated PE)
    (tmp_path / "tools/pc/dist.py").write_text("import sys\nprint('truncated')\nsys.exit(1)\n")
    f5 = win_compile.Findings()
    win_compile.verify_programs(f5, progs, tc, root=tmp_path)
    assert any("dist.py --check-whole" in x for x in f5.items)


def test_judge_inputs_refuses_unguarded_file_and_accepts_covered(tmp_path):
    (tmp_path / "tools/pc/win").mkdir(parents=True)
    (tmp_path / "tools/pc/win/configure_win.py").write_text("x = 1\n")
    (tmp_path / "tools/pc/win/win_compile.py").write_text("x = 1\n")
    (tmp_path / "tools/pc/configure_pc.py").write_text("x = 1\n")
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/pc_vkpresent.c").write_text("int main(void){return 0;}\n")
    (tmp_path / "src/pc").mkdir(parents=True)
    (tmp_path / "include").mkdir()

    # Covered inputs pass
    f = win_compile.Findings()
    n = win_compile.judge_inputs(f, {
        "src/pc/game/pc_main.c": "ninja",
        "include/common.h": "ninja",
        "tools/imgui/imgui.cpp": "ninja",
    }, root=tmp_path)
    assert n == 3 and not f.items

    # Planted fault: unguarded file read by build -> FAIL
    f2 = win_compile.Findings()
    win_compile.judge_inputs(f2, {"tools/unguarded_secret.py": "configure_win.py"}, root=tmp_path)
    assert any("tools/unguarded_secret.py" in item for item in f2.items)

    # Planted fault: empty read dict -> FAIL
    f3 = win_compile.Findings()
    win_compile.judge_inputs(f3, {}, root=tmp_path)
    assert any("no input was recorded" in item for item in f3.items)
