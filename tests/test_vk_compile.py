"""The gate's step `vk compile` (m7-gatevk20a, m7-gatevk20afix1): tools/pc/vk_compile.py, its pytest plugin, the kept kit of tools/pc/vk_sdk.py and
the rule by which tools/mjs/gate.py and tools/orch/mjs_checks.sh add the step. Tmp folders, stand-in compilers and stand-in
kits only: no Vulkan, no download, no game data, no build of the game (the real step runs in the gate itself). The two marks
of a Vulkan test file are never written out here (W, T below): this file must not be one of the census."""
import hashlib
import io
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import textwrap

import pytest

ROOT = Path(__file__).resolve().parents[1]
# gate.py adds its own ROOT's folders; a test that points ROOT at a made-up repository needs the real ones here, whatever ran before it
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gate  # noqa: E402
import vk_compile as vc  # noqa: E402
import vk_compile_plugin as plugin  # noqa: E402
import vk_sdk  # noqa: E402

B, R = "b" * 40, "a" * 40
W, T = "WITH_" + "VULKAN", "MML_VK_" + "TEST"       # the marks of rule `named`


def findings():
    return vc.Findings()


def texts(f):
    return "\n".join(f.items)


# ------------------------------------------------------------------------------------------------------------ the census

def tree(tmp_path, files):
    for rel, text in files.items():
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    return tmp_path


TREE = {
    "Makefile": "x:\n\tcc tests/vk_made.c -o x\n",
    "tools/pc/vk_a.sh": "cc tests/vk_shell.c\n",
    "tools/pc/other.sh": "cc tests/pc_not_read.c\n",                                  # not a vk_*.sh: its text is not read
    "tests/test_a.py": f'{W} = 1\nSRC = "tests/pc_a.c"\n',
    "tests/test_plain.py": 'SRC = "tests/pc_plain.c"\n',                              # neither mark
    "tests/test_mark_only.py": f"import os\nos.environ.get('{T}')\n",          # the mark, no program
    "tests/pc_a.c": "int main(void) { return 0; }\n",
    "tests/pc_plain.c": "int main(void) { return 0; }\n",
    "tests/pc_uses.c": '#include "gpu_vk.h"\n',                                       # marked: nothing names it
    "tests/vk_made.c": "int x;\n", "tests/vk_shell.c": "int x;\n",
    "tests/vk_lonely.c": "int x;\n",                                                  # marked by its name
}


def test_the_census_by_both_rules(tmp_path):
    root = tree(tmp_path, TREE)
    named, marked, missing = vc.census(root)
    assert named == {"tests/pc_a.c": ["tests/test_a.py"], "tests/vk_shell.c": ["tools/pc/vk_a.sh"], "tests/vk_made.c": ["Makefile"]}
    assert marked == ["tests/pc_uses.c", "tests/vk_lonely.c", "tests/vk_made.c", "tests/vk_shell.c"]
    assert missing == []
    assert vc.test_files(root) == ["tests/test_a.py"]


def test_the_census_of_this_tree_is_the_counted_one():
    """The numbers the report gives (28 programs, 18 test files), taken here from the lists written out below, not from the tool."""
    named, marked, missing = vc.census(ROOT)
    want = {"pc_flickcap.c", "pc_gpuselect.c", "pc_overlay.c", "pc_overlay_layers.c", "pc_overlay_window.c", "pc_timer_display.c",
            "pc_glyph_draw.c", "pc_scaleplay.c", "pc_smoothedges.c", "pc_vkpresent.c", "vk_fake_loader.c", "vk_prim.c", "vk_scale.c", "vk_speed.c",
            "pc_backdrop.c", "pc_between.c", "pc_framelist.c", "pc_precise.c", "pc_renderall.c", "pc_steady.c", "vk_depth.c", "vk_velocity.c", "pc_motion.c",
            "pc_gfx_rows.c", "pc_options_live.c", "vk_reactive.c", "vk_jitter.c", "pc_upscale_play.c"}
    assert {Path(n).name for n in set(named) | set(marked)} == want
    assert not missing
    assert set(vc.test_files(ROOT)) == {"tests/test_pc_flickcap.py", "tests/test_pc_gpuselect.py", "tests/test_pc_overlay.py",
                                        "tests/test_pc_scaleplay.py", "tests/test_pc_smoothedges.py", "tests/test_pc_vkpresent.py",
                                        "tests/test_pc_backdrop.py", "tests/test_pc_between.py", "tests/test_pc_motion.py", "tests/test_pc_framelist.py", "tests/test_pc_precise.py",
                                        "tests/test_pc_steady.py", "tests/test_renderall.py", "tests/test_gfx_rows_live.py",
                                        "tests/test_options_live.py", "tests/test_title_mouse.py", "tests/test_vk_live_programs.py",
                                        "tests/test_pc_glyph_draw.py"}
    for name in marked:                                             # rule `marked` finds nothing rule `named` does not: no orphan today
        assert name in named, name
    assert len(set(named) | set(marked)) == 28 and len(vc.test_files(ROOT)) == 18
    assert "tests/test_vk_compile.py" not in vc.test_files(ROOT)
    paths = vc.census_paths(ROOT)
    assert {"config/pc_play_road_stage10_shop.press", "config/pc_scale_play_moments.yaml"} <= paths


def record(*sources, rc=0, cwd=None, kind="compile"):
    return {"kind": kind, "argv": ["gcc", "-O1", *sources, "-o", "out"], "cwd": str(cwd or ROOT), "test": "t", "rc": rc, "err": ""}


def test_every_program_of_either_rule_must_have_been_compiled(tmp_path):
    root = tree(tmp_path, TREE)
    named, marked, missing = vc.census(root)
    every = [record(n, cwd=root) for n in sorted(set(named) | set(marked))]
    f = findings()
    assert vc.judge(named, marked, missing, every, f, root) == 5 and not f.items
    for lost in sorted(set(named) | set(marked)):                    # the oracle is the tree, not the log: one record less is one finding
        f = findings()
        vc.judge(named, marked, missing, [r for r in every if lost not in r["argv"]], f, root)
        assert len(f.items) == 1 and f"{lost} was not compiled" in f.items[0]


@pytest.mark.parametrize("change", [{"rc": 1}, {"rc": None}, {"kind": "variant"}])
def test_a_failed_unfinished_or_unstarted_compile_does_not_count(tmp_path, change):
    root = tree(tmp_path, TREE)
    named, marked, missing = vc.census(root)
    records = [record(n, cwd=root) for n in sorted(set(named) | set(marked)) if n != "tests/pc_a.c"]
    records.append({**record("tests/pc_a.c", cwd=root), **change})
    f = findings()
    vc.judge(named, marked, missing, records, f, root)
    assert len(f.items) == 1 and "tests/pc_a.c was not compiled (named by tests/test_a.py)" in f.items[0]


def test_a_copy_of_a_program_elsewhere_does_not_count(tmp_path):
    root = tree(tmp_path / "root", TREE)
    named, marked, missing = vc.census(root)
    f = findings()
    vc.judge(named, marked, missing, [record("tests/pc_a.c", cwd=tmp_path / "elsewhere")], f, root)
    assert "tests/pc_a.c was not compiled" in texts(f)


def test_a_named_program_that_is_no_file_fails(tmp_path):
    root = tree(tmp_path, {**TREE, "tests/test_a.py": f'{T} = 1\nA = "tests/pc_a.c"\nB = "tests/pc_gone.c"\n'})
    named, marked, missing = vc.census(root)
    assert missing == ["tests/pc_gone.c"]
    f = findings()
    vc.judge(named, marked, missing, [record(n, cwd=root) for n in sorted(set(named) | set(marked))], f, root)
    assert f.items == ["census: tests/pc_gone.c is named by tests/test_a.py and is no file"]


def test_a_new_program_no_rule_of_names_covers_fails(tmp_path):
    """The brief's "a new program the rule does not cover fails": pc_uses.c uses the renderer and no test, script or Makefile line
    names it, so nothing compiles it."""
    root = tree(tmp_path, TREE)
    named, marked, missing = vc.census(root)
    f = findings()
    vc.judge(named, marked, missing, [record(n, cwd=root) for n in named], f, root)
    assert sorted(i.split()[1] for i in f.items) == ["tests/pc_uses.c", "tests/vk_lonely.c"]
    assert "it uses the renderer (rule `marked`) and nothing names it" in f.items[0]


def test_the_test_files_found_must_be_the_ones_written_out(tmp_path):
    """A test file that is gone would take its programs out of rule `named` with it: the list is written in the tool."""
    table = ("tests/test_a.py", "tests/test_b.py")
    root = tree(tmp_path, {"tests/test_a.py": "x\n", "tests/test_b.py": "x\n"})
    f = findings()
    vc.judge_test_files(list(table), f, table, root)
    assert f.items == []
    f = findings()
    vc.judge_test_files(["tests/test_a.py"], f, table, root)                              # found no longer: the mark or the name is gone
    assert len(f.items) == 1 and "tests/test_b.py no longer holds" in f.items[0]
    (root / "tests/test_b.py").unlink()
    f = findings()
    vc.judge_test_files(["tests/test_a.py"], f, table, root)                              # the file is gone
    assert len(f.items) == 1 and "tests/test_b.py is no file" in f.items[0]
    f = findings()
    vc.judge_test_files([*table, "tests/test_new.py"], f, table, root)                    # a new one the list does not hold
    assert len(f.items) == 1 and "tests/test_new.py is a new Vulkan test file" in f.items[0]
    f = findings()
    vc.judge_test_files(["tests/test_a.py"], f, ("tests/test_a.py", "tests/test_a.py"), root)
    assert "twice" in texts(f)


def test_the_written_out_test_files_are_this_trees(monkeypatch):
    f = findings()
    vc.judge_test_files(vc.test_files(ROOT), f)
    assert f.items == []
    assert len(vc.TEST_FILES) == 18
    # the step itself is red, before any kit or build, when one of them is not found
    monkeypatch.setattr(vc, "test_files", lambda root=ROOT: [t for t in vc.TEST_FILES if "flickcap" not in t])
    monkeypatch.setattr(vc, "kit", lambda *a, **k: pytest.fail("the kit is not asked for after a census finding"))
    assert vc.main([]) == 1


# ------------------------------------------------------------------------------------------------------------ the plugin

@pytest.mark.parametrize("argv, want", [
    (["pkg-config", "--libs", "sdl3"], "tool"),
    (["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], "tool"),
    (["ninja", "-f", "build/pc/build.ninja", "build/pc/pc_game"], "other"),               # a build is not a question
    (["gcc", "-O1", "tests/pc_scaleplay.c", "build/pc/libpcrt.a", "-lm", "-o", "/elsewhere/out"], "compile"),
    (["cc", "-c", "src/pc/gpu/vk/gpu_vk.c", "-o", "x.o", "-MF", "/elsewhere/x.d"], "compile"),
    (["/kit/bin/glslang", "-V", "--vn", "a_spv", "-o", "/elsewhere/a.h", "src/pc/gpu/vk/shaders/prim.frag"], "compile"),
    (["gcc", "tests/pc_scaleplay.c", "/elsewhere/gpu_vk.c", "-o", "out"], "variant"),     # a mutant's changed copy
    (["gcc", "/elsewhere/probe.o", "build/pc/libpcrt.a", "-o", "out"], "variant"),
    (["gcc", "-Wl,-T,/elsewhere/arena.ld", "tests/pc_flickcap.c", "-o", "out"], "variant"),
    (["gcc", "--version"], "other"),                                                      # no input: nothing to compile
    (["build/pc/pc_game", "--frames", "2"], "other"),
    (["git", "status"], "other"),
    ([sys.executable, "tools/pc/vk_sdk.py", "path"], "other"),
    ([], "other"),
])
def test_what_a_test_may_start_is_a_closed_list(argv, want):
    assert plugin.classify(argv, str(ROOT)) == want


def test_a_file_under_the_tests_temp_folder_is_a_changed_copy_even_inside_the_checkout():
    tmp = ROOT / "build/pc/vk-compile/tmp"
    argv = ["gcc", str(tmp / "m0/gpu_select.c"), "tests/pc_gpuselect.c", "-o", "out"]
    assert plugin.classify(argv, str(ROOT), tmp=tmp) == "variant"
    assert plugin.classify(["gcc", "tests/pc_gpuselect.c", "-o", str(tmp / "out")], str(ROOT), tmp=tmp) == "compile"


def test_inputs_of_a_compiler_line():
    got = plugin.inputs(["gcc", "-Iinclude", "-isystem", "/kit/include", "a.c", "-o", "b.o", "-MF", "b.d", "lib.a", "-T", "x.ld",
                         "-Wl,-T,y.ld", "-lm", "-DX=1.c"], "/w")
    assert got == [Path("/w/a.c"), Path("/w/lib.a"), Path("/w/x.ld"), Path("/w/y.ld")]


FAKE_GCC = """#!/bin/sh
# stand-in compiler: exit status from the file named by FAKE_GCC_RC (default 0)
echo "fake gcc: $*" >&2
exit "$(cat "$FAKE_GCC_RC" 2>/dev/null || echo 0)"
"""
SESSION = """
import subprocess, pytest
ROOT = {root!r}

def test_builds_and_runs(tmp_path):
    p = subprocess.run(["gcc", "-O1", "tests/vk_fake_loader.c", "-o", str(tmp_path / "out")], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    subprocess.run([str(tmp_path / "out"), "case"], check=True)          # never started
    raise AssertionError("ran past the program")

def test_a_mutant(tmp_path):
    (tmp_path / "gpu_vk.c").write_text("int x;")
    subprocess.check_output(["gcc", "tests/vk_fake_loader.c", str(tmp_path / "gpu_vk.c"), "-o", str(tmp_path / "out")], cwd=ROOT)
    raise AssertionError("built a changed copy")

def test_a_question():
    assert subprocess.run(["pkg-config", "--version"], capture_output=True).returncode in (0, 1)
{more}
"""


def session(tmp_path, monkeypatch, more="", rc="0"):
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir()
    for name in ("gcc", "pkg-config"):
        (bin_dir / name).write_text(FAKE_GCC)
        (bin_dir / name).chmod(0o755)
    (tmp_path / "rc").write_text(rc)
    monkeypatch.setenv("PATH", f"{bin_dir}{os.pathsep}{os.environ['PATH']}")
    monkeypatch.setenv("FAKE_GCC_RC", str(tmp_path / "rc"))
    test = tmp_path / "test_session.py"
    test.write_text(SESSION.format(root=str(ROOT), more=textwrap.dedent(more)))
    work = tmp_path / "work"
    work.mkdir()
    f = findings()
    read = {}
    records = vc.pytest_programs(f, work, [str(test)], read)
    session.read = read
    return records, f, work


def test_a_session_compiles_and_runs_nothing(tmp_path, monkeypatch):
    records, f, work = session(tmp_path, monkeypatch)
    assert not f.items, texts(f)
    assert [r["argv"][:3] for r in records] == [["gcc", "-O1", "tests/vk_fake_loader.c"]] and records[0]["rc"] == 0
    kinds = [json.loads(line)["kind"] for line in (work / "compile-log.jsonl").read_text().splitlines()]
    assert kinds == ["compile", "other", "variant", "modules", "opened", "end"]
    assert "tools/pc/vk_compile_plugin.py" in session.read        # what Python loaded from the checkout is an input
    assert vc.compiled_programs(records) == {"tests/vk_fake_loader.c"}


def test_a_compiler_that_fails_is_a_finding_with_its_output(tmp_path, monkeypatch):
    records, f, _work = session(tmp_path, monkeypatch, rc="1")
    assert any("gcc exit status 1: tests/vk_fake_loader.c" in i and "fake gcc: -O1 tests/vk_fake_loader.c" in i for i in f.items), texts(f)
    assert vc.compiled_programs(records) == set()


def test_a_test_that_fails_without_a_build_is_a_finding(tmp_path, monkeypatch):
    _records, f, _work = session(tmp_path, monkeypatch, more="""
        def test_broken_before_its_build():
            raise RuntimeError("fixture fell over")
    """)
    assert len(f.items) == 1 and "test_broken_before_its_build failed before or beside its build" in f.items[0]


def test_a_compiler_nobody_waited_for_is_a_finding(tmp_path, monkeypatch):
    _records, f, _work = session(tmp_path, monkeypatch, more="""
        def test_started_and_left():
            subprocess.Popen(["gcc", "tests/vk_prim.c", "-o", "/dev/null"], cwd=ROOT)
    """)
    assert any("was never waited for: tests/vk_prim.c" in i for i in f.items), texts(f)


def test_a_file_that_cannot_be_collected_is_a_finding(tmp_path, monkeypatch):
    bad = tmp_path / "test_bad.py"
    bad.write_text("import no_such_module_vk_compile\n")
    work = tmp_path / "work"
    work.mkdir()
    f = findings()
    assert vc.pytest_programs(f, work, [str(bad)], {}) == []
    assert "pytest ended with exit status 2" in texts(f)


@pytest.mark.parametrize("text, says", [
    (None, "cannot be read"),
    ("", "has no end record"),
    ('{"kind": "compile", "argv": [], "cwd": "", "test": "t", "rc": 0, "err": ""}\n', "has no end record"),     # cut: pytest died
    ('{"kind": "compile"\n', "cannot be read"),
    ('{"kind": "linked", "rc": 0}\n{"kind": "end", "rc": 0}\n', "is of no known kind"),
    ('[1]\n{"kind": "end", "rc": 0}\n', "is of no known kind"),
])
def test_a_log_that_is_missing_cut_or_strange_is_a_finding(tmp_path, text, says):
    log = tmp_path / "log"
    if text is not None:
        log.write_text(text)
    f = findings()
    assert vc.read_log(log, f) == [] and len(f.items) == 1 and says in f.items[0]


def test_the_plugin_refuses_a_session_without_its_log(tmp_path, monkeypatch):
    test = tmp_path / "test_x.py"
    test.write_text("def test_x():\n    pass\n")
    env = dict(os.environ, PYTHONPATH=str(ROOT / "tools/pc"))
    env.pop("MML_VK_COMPILE_LOG", None)
    p = subprocess.run([sys.executable, "-m", "pytest", "-q", "-p", "vk_compile_plugin", "-p", "no:cacheprovider", "-n0", str(test)],
                       cwd=tmp_path, env=env, capture_output=True, text=True)
    assert p.returncode not in (0, 1) and "MML_VK_COMPILE_LOG is not set" in p.stdout + p.stderr


# ------------------------------------------------------------------------------------- the scripts' and the Makefile's lines

SCRIPT = """#!/usr/bin/env bash
set -euo pipefail
make pc-vk-sdk
flags=(-O2 -DMML_VK
       -Iinclude -isystem "$sdk/include")
compile() {
    cc "${flags[@]}" -c "$1" -o build/cost.o
    cc "${flags[@]}" tests/vk_speed.c build/cost.o -o "build/$2"
}
compile build/base.c base
build_scale() {
    cc -O2 "${scale_source:-tests/vk_scale.c}" "$@" -isystem "$sdk/include" -o build/pc_vkscale
}
build_scale
"""


def fake_cc(tmp_path, monkeypatch, rc=0):
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir(exist_ok=True)
    (bin_dir / "cc").write_text(f"#!/bin/sh\necho \"$*\" >> '{tmp_path}/cc.log'\nexit {rc}\n")
    (bin_dir / "cc").chmod(0o755)
    monkeypatch.setenv("PATH", f"{bin_dir}{os.pathsep}{os.environ['PATH']}")


DEPTH = 'build_depth() {\n    cc tests/vk_depth.c "$@" -isystem "$sdk/include" -o build/pc/pc_vkdepth\n}\nbuild_depth\nbuild/pc/pc_vkdepth\n'


VELOCITY = DEPTH.replace("depth", "velocity")
REACTIVE = DEPTH.replace("depth", "reactive")


def script_tree(tmp_path, scale=SCRIPT, speed=SCRIPT, depth=DEPTH, velocity=VELOCITY, reactive=REACTIVE):
    return tree(tmp_path / "root", {"tools/pc/vk_scale.sh": scale, "tools/pc/vk_speed.sh": speed, "tools/pc/vk_depth.sh": depth, "tests/vk_depth.c": "",
                                    "tools/pc/vk_velocity.sh": velocity, "tests/vk_velocity.c": "",
                                    "tools/pc/vk_reactive.sh": reactive, "tests/vk_reactive.c": "",
                                    "tests/vk_scale.c": "", "tests/vk_speed.c": "", "src/pc/gpu/vk/gpu_vk.c": ""})


def test_the_scripts_own_functions_compile_their_programs(tmp_path, monkeypatch):
    fake_cc(tmp_path, monkeypatch)
    root = script_tree(tmp_path)
    f = findings()
    records = vc.script_programs(f, "/kit", root)
    assert not f.items, texts(f)
    assert (tmp_path / "cc.log").read_text().splitlines() == [                      # the script's flags, the kit's folder, nothing else run
        "-O2 tests/vk_scale.c -isystem /kit/include -o build/pc_vkscale",
        "-O2 -DMML_VK -Iinclude -isystem /kit/include -c src/pc/gpu/vk/gpu_vk.c -o build/cost.o",
        "-O2 -DMML_VK -Iinclude -isystem /kit/include tests/vk_speed.c build/cost.o -o build/vk-compile-speed",
        "tests/vk_depth.c -isystem /kit/include -o build/pc/pc_vkdepth",
        "tests/vk_velocity.c -isystem /kit/include -o build/pc/pc_vkvelocity",
        "tests/vk_reactive.c -isystem /kit/include -o build/pc/pc_vkreactive"]
    assert vc.compiled_programs(records, root) == {"tests/vk_scale.c", "tests/vk_speed.c", "tests/vk_depth.c", "tests/vk_velocity.c", "tests/vk_reactive.c",
                                                       "src/pc/gpu/vk/gpu_vk.c"}


def test_what_a_script_compiles_outside_build_pc_is_gone_afterwards(tmp_path, monkeypatch):
    """The merge check lists every file under build/ after this step and asks each pytest part, which has no such step, for all of them
    (tools/orch/merge_parts.py). A file that was there before stays; so does what lies in build/pc, which put_back() removes."""
    fake_cc(tmp_path, monkeypatch)
    cc = tmp_path / "bin/cc"
    cc.write_text(cc.read_text().replace("exit 0", 'while [ "$1" != -o ]; do shift; done; mkdir -p build/pc; echo made > "$2"'))
    root = script_tree(tmp_path)
    (root / "build").mkdir()
    (root / "build/cost.o").write_text("before")
    f = findings()
    vc.script_programs(f, "/kit", root)
    built = lambda: sorted(p.relative_to(root).as_posix() for p in (root / "build").rglob("*") if p.is_file())  # noqa: E731
    assert not f.items and built() == ["build/cost.o", "build/pc/pc_vkdepth", "build/pc/pc_vkreactive", "build/pc/pc_vkvelocity"], texts(f)
    (root / "build/cost.o").unlink()
    vc.script_programs(f, "/kit", root)
    assert not f.items and built() == ["build/pc/pc_vkdepth", "build/pc/pc_vkreactive", "build/pc/pc_vkvelocity"], texts(f)


def test_a_script_whose_compiler_fails_is_a_finding(tmp_path, monkeypatch):
    fake_cc(tmp_path, monkeypatch, rc=3)
    root = script_tree(tmp_path)
    f = findings()
    records = vc.script_programs(f, "/kit", root)
    assert len(f.items) == 5 and "`build_scale` ended with exit status 3" in f.items[0]      # one per script of SCRIPTS written out in script_tree
    assert "`build_velocity` ended with exit status 3" in f.items[3]
    assert "`build_reactive` ended with exit status 3" in f.items[4]
    assert vc.compiled_programs(records, root) == set()


@pytest.mark.parametrize("old, new", [
    ("build_scale() {", "function build_scale {"),                   # another spelling of a function: not taken, said
    ("build_scale() {\n", "build_scale() { cc x.c; }\nold() {\n"),   # on one line
    ("build_scale() {", "build_vkscale() {"),                        # renamed
])
def test_a_script_whose_function_is_not_found_is_a_finding(tmp_path, monkeypatch, old, new):
    fake_cc(tmp_path, monkeypatch)
    root = script_tree(tmp_path, scale=SCRIPT.replace(old, new))
    f = findings()
    vc.script_programs(f, "/kit", root)
    assert len(f.items) == 1 and "tools/pc/vk_scale.sh has no `build_scale() {` function" in f.items[0]


def test_a_script_without_its_flags_line_or_a_missing_script_is_a_finding(tmp_path, monkeypatch):
    fake_cc(tmp_path, monkeypatch)
    root = script_tree(tmp_path, speed=SCRIPT.replace("flags=(", "FLAGS=("))
    (root / "tools/pc/vk_scale.sh").unlink()
    f = findings()
    vc.script_programs(f, "/kit", root)
    assert len(f.items) == 2 and "tools/pc/vk_scale.sh cannot be read" in f.items[0] and "tools/pc/vk_speed.sh has no" in f.items[1]


def test_a_function_that_starts_no_compiler_is_a_finding(tmp_path, monkeypatch):
    fake_cc(tmp_path, monkeypatch)
    root = script_tree(tmp_path, scale=SCRIPT.replace('    cc -O2 "${scale_source', '    : "${scale_source'))
    f = findings()
    vc.script_programs(f, "/kit", root)
    assert f.items == ["programs: tools/pc/vk_scale.sh: `build_scale` started no compiler"]


MAKEFILE = """CC = cc
pc-vk-test:
\techo first
\t$(CC) -O2 -DMML_VK \\
\t\t-Iinclude tests/vk_prim.c lib.a \\
\t\t-lm -o build/pc/pc_vkprim
\tbuild/pc/pc_vkprim scenes.bin
"""


def test_the_makefiles_line_compiles_its_program(tmp_path, monkeypatch):
    fake_cc(tmp_path, monkeypatch)
    root = tree(tmp_path / "root", {"Makefile": MAKEFILE, "tests/vk_prim.c": ""})
    f = findings()
    records = vc.make_programs(f, root, programs=(("pc-vk-test", "tests/vk_prim.c"),))
    assert not f.items, texts(f)
    assert (tmp_path / "cc.log").read_text().split() == "-O2 -DMML_VK -Iinclude tests/vk_prim.c lib.a -lm -o build/pc/pc_vkprim".split()
    assert vc.compiled_programs(records, root) == {"tests/vk_prim.c"}


@pytest.mark.parametrize("makefile, rc, says", [
    (MAKEFILE.replace("tests/vk_prim.c", "tests/vk_other.c"), 0, "prints 0 lines that compile tests/vk_prim.c"),
    (MAKEFILE + "\t$(CC) tests/vk_prim.c -o twice\n", 0, "prints 2 lines that compile tests/vk_prim.c"),
    (MAKEFILE.replace("pc-vk-test:", "pc-vk-other:"), 0, "`make -n pc-vk-test` ended with exit status 2"),
    (MAKEFILE, 1, "tests/vk_prim.c exit status 1"),
])
def test_a_makefile_line_that_is_gone_double_or_failing_is_a_finding(tmp_path, monkeypatch, makefile, rc, says):
    fake_cc(tmp_path, monkeypatch, rc=rc)
    root = tree(tmp_path / "root", {"Makefile": makefile, "tests/vk_prim.c": ""})
    f = findings()
    records = vc.make_programs(f, root, programs=(("pc-vk-test", "tests/vk_prim.c"),))
    assert len(f.items) == 1 and says in f.items[0], texts(f)
    assert vc.compiled_programs(records, root) == set()


def test_the_real_scripts_and_makefile_still_have_what_the_step_takes():
    for script, variables, function, _call in vc.SCRIPTS:
        text = (ROOT / script).read_text()
        assert vc.shell_function(text, function), script
        for v in variables:
            assert vc.shell_assignment(text, v), script
    assert "tests/vk_prim.c" in (ROOT / "Makefile").read_text()


# ------------------------------------------------------------------------------------------------------------- the build

class Ninja:
    """Stand-in for vc.run: answers configure and the three ninja calls for a tmp tree."""
    def __init__(self, root, headers, inputs, fail=None, listed='["tools/pc/configure_pc.py", "config/a.yaml", "/usr/x.py", "build/pc/y"]'):
        self.listed = listed
        self.root, self.headers, self.inputs, self.fail, self.calls = root, headers, inputs, fail, []

    def __call__(self, argv, findings, what, env=None, cwd=None, quiet=True):
        self.calls.append((what, argv, env))
        out, rc = "", 1 if self.fail == what else 0
        if what == "ninja -t targets":
            out = "".join(f"{h}: glsl\n" for h in self.headers) + "build/pc/pc_game: link\n"
        elif what in ("ninja (the Vulkan build)", "ninja (the FSR build)") and rc == 0:
            for t in argv:
                if t.startswith("build/"):
                    (self.root / t).parent.mkdir(parents=True, exist_ok=True)
                    (self.root / t).write_text("")
        elif what.startswith("configure (") and rc == 0 and self.listed is not None:
            Path(argv[2]).write_text(self.listed)
        elif what == "ninja -t inputs":
            out = "\n".join(self.inputs) + "\n"
        if rc:
            findings.add(f"{what}: exit status {rc}")
        return subprocess.CompletedProcess(argv, rc, out, "")


def build_tree(tmp_path, monkeypatch, sources=("gpu_vk.c", "present.c", "ffx_loader.c"), shaders=("prim.frag", "prim.vert")):
    root = tree(tmp_path / "root", {**{f"src/pc/gpu/vk/{s}": "" for s in sources}, "src/pc/gpuvk/vkcmp.c": "",
                                    **{f"src/pc/gpu/vk/shaders/{s}": "" for s in shaders}})
    monkeypatch.setattr(vc, "ROOT", root)
    return root


HEADERS = ["build/pc/vk/prim_frag.spv.h", "build/pc/vk/prim_vert.spv.h"]
INPUTS = ["src/pc/gpu/vk/gpu_vk.c", "src/pc/gpu/vk/present.c", "src/pc/gpuvk/vkcmp.c", "src/main.c"]


def test_the_two_builds_and_the_switches_each_is_configured_with(tmp_path, monkeypatch):
    root = build_tree(tmp_path, monkeypatch)
    ninja = Ninja(root, HEADERS, INPUTS)
    monkeypatch.setattr(vc, "run", ninja)
    monkeypatch.setenv("MML_FSR", "1")                                       # the caller's own switch reaches neither build
    f = findings()
    read = {}
    assert vc.build(f, 4, read) == (set(INPUTS), 2) and not f.items, texts(f)
    assert read == {"tools/pc/configure_pc.py": "configure (MML_VK=1)", "config/a.yaml": "configure (MML_VK=1)",
                    **{s: "the Vulkan build" for s in INPUTS if s != "src/main.c"}}         # src/main.c is no file of this tree
    what, argv, env = ninja.calls[0]
    assert argv[:2] == [vc.PY, "tools/pc/vk_inputs.py"] and argv[3:] == ["tools/pc/configure_pc.py"] and env["MML_VK"] == "1" and "MML_FSR" not in env
    built = ninja.calls[2][1]
    assert set(vc.TARGETS) | set(HEADERS) <= set(built) and "-j4" in built and "-k" in built and vc.FSR_LIBRARY not in built
    ninja.calls.clear()
    assert vc.build_fsr(f, 4, {}) == (set(INPUTS), 2) and not f.items, texts(f)
    assert ninja.calls[0][2]["MML_VK"] == ninja.calls[0][2]["MML_FSR"] == "1" and vc.FSR_LIBRARY in ninja.calls[2][1]


@pytest.mark.parametrize("change, says", [
    (dict(headers=HEADERS[:1]), "shader src/pc/gpu/vk/shaders/prim.vert has no build edge"),
    (dict(fail="configure (MML_VK=1)"), "configure (MML_VK=1): exit status 1"),
    (dict(listed=None), "what the configure step read cannot be read"), (dict(listed="[cut"), "what the configure step read cannot be read"),
    (dict(listed='["tools/pc/other.py"]'), "does not name the script itself"),
    (dict(fail="ninja -t targets"), "ninja -t targets: exit status 1"),
    (dict(fail="ninja (the Vulkan build)"), "ninja (the Vulkan build): exit status 1"),
    (dict(fail="ninja -t inputs"), "ninja -t inputs: exit status 1"),
])
def test_a_shader_or_child_that_is_left_out_is_a_finding(tmp_path, monkeypatch, change, says):
    root = build_tree(tmp_path, monkeypatch)
    monkeypatch.setattr(vc, "run", Ninja(root, **{"headers": HEADERS, "inputs": INPUTS, **change}))
    f = findings()
    got = vc.build(f, 4, {})
    assert says in texts(f) and (got is None) == ("headers" not in change)


@pytest.mark.parametrize("fail", ["configure (MML_VK=1 MML_FSR=1)", "ninja (the FSR build)"])
def test_a_failed_fsr_build_is_a_finding(tmp_path, monkeypatch, fail):
    monkeypatch.setattr(vc, "run", Ninja(build_tree(tmp_path, monkeypatch), HEADERS, INPUTS, fail=fail))
    f = findings()
    assert vc.build_fsr(f, 4, {}) is None and f.items == [f"{fail}: exit status 1"]


LEFT = "src/pc/win/vk_loader_win.c"
SOURCES = {*INPUTS, "src/pc/gpu/vk/ffx_loader.c"}


def judged_sources(tmp_path, monkeypatch, built, more=(), without=()):
    root = build_tree(tmp_path, monkeypatch)
    tree(root, {LEFT: "/* vulkan */\n", "src/main/a.c": "int a;\n", **dict(more)})
    for rel in without:
        (root / rel).unlink()
    f = findings()
    return vc.judge_sources(f, set(built)), f


def test_each_source_of_the_renderer_is_compiled_or_named_as_left_out(tmp_path, monkeypatch, capsys):
    count, f = judged_sources(tmp_path, monkeypatch, SOURCES)
    assert count == 4 and not f.items, texts(f)
    assert f"NOT compiled: {LEFT}: " in capsys.readouterr().out


@pytest.mark.parametrize("lost", ["src/pc/gpu/vk/present.c", "src/pc/gpu/vk/ffx_loader.c", "src/pc/gpuvk/vkcmp.c"])
def test_a_source_neither_build_has_is_a_finding(tmp_path, monkeypatch, lost):
    """ffx_loader.c stands in the list like any other: the exemption it had is gone."""
    _n, f = judged_sources(tmp_path, monkeypatch, SOURCES - {lost})
    assert len(f.items) == 1 and f"source {lost} is no input of the Vulkan or the FSR build" in f.items[0]


@pytest.mark.parametrize("path, text", [("src/pc/gpu/vk/new_pass.c", ""), ("src/pc/gpuvk/deep/new.c", ""),
                                        ("src/pc/win/other_loader.c", "#include <vulkan/vulkan.h>\n"), ("src/pc/sdl/up.c", "#ifdef MML_FSR\n#endif\n"),
                                        ("src/pc/sdl/up2.c", "#if defined(MML_VK) /* Vulkan */\n#endif\n")])
def test_a_new_source_that_nothing_compiles_is_a_finding(tmp_path, monkeypatch, path, text):
    _n, f = judged_sources(tmp_path, monkeypatch, SOURCES, more={path: text})
    assert len(f.items) == 1 and f"source {path} is no input" in f.items[0]


def test_an_entry_of_the_left_out_list_that_is_gone_or_compiled_is_a_finding(tmp_path, monkeypatch):
    _n, f = judged_sources(tmp_path / "a", monkeypatch, SOURCES, without=[LEFT])
    assert f.items == [f"NOT_COMPILED names {LEFT}, which is gone: remove the entry"]
    _n, f = judged_sources(tmp_path / "b", monkeypatch, SOURCES | {LEFT})
    assert f.items == [f"NOT_COMPILED names {LEFT}, which is compiled: remove the entry"]
    assert set(vc.NOT_COMPILED) == {LEFT}


# ------------------------------------------------------------------------------- what the step read against what selects it

DEPS = """build/pc/obj/gpu_vk.o: #deps 3, deps mtime 17 (VALID)
    src/pc/gpu/vk/gpu_vk.c
    include/version.h
    /kit/include/vulkan/vulkan.h

build/pc/obj/present.o: #deps 1, deps mtime 17 (VALID)
    src/pc/gpu/vk/present.c

"""


def deps_run(monkeypatch, out, rc=0):
    def run(argv, f, what, **_k):
        if rc:
            f.add(f"{what}: exit status {rc}")
        return subprocess.CompletedProcess(argv, rc, out, "")
    monkeypatch.setattr(vc, "run", run)


def test_the_renderers_record_is_ninjas_and_a_source_without_one_is_a_finding(tmp_path, monkeypatch):
    build_tree(tmp_path, monkeypatch, sources=("gpu_vk.c", "present.c"))
    (vc.ROOT / "src/pc/gpuvk/vkcmp.c").unlink()
    deps_run(monkeypatch, DEPS)
    f, read = findings(), {}
    assert vc.renderer_deps(f, read) == ["build/pc/obj/gpu_vk.o", "build/pc/obj/present.o"]
    assert not f.items and set(read) == {"src/pc/gpu/vk/gpu_vk.c", "include/version.h", "src/pc/gpu/vk/present.c"}
    # --keep in a tree whose build/pc was removed by hand: the record of an object this step does not build is stale, and nobody's
    deps_run(monkeypatch, DEPS + "build/pc/obj/replay.o: #deps 1, deps mtime 3 (STALE)\n    src/pc/gtetest/replay.c\n\n")
    assert len(vc.renderer_deps(f, {})) == 2 and not f.items
    deps_run(monkeypatch, DEPS)
    tree(vc.ROOT, {"src/pc/gpu/vk/lines.c": ""})
    vc.renderer_deps(f, {}, whole=False)
    assert not f.items
    vc.renderer_deps(f, {})
    assert f.items == ["inputs: ninja has no record of what src/pc/gpu/vk/lines.c includes"]


@pytest.mark.parametrize("out, rc, says", [(DEPS.replace("VALID", "STALE"), 0, "gpu_vk.c) is stale"), (DEPS.replace("#deps 3", "#deps 9"), 0, "is cut"),
                                           ("something else\n", 0, "no head line"), ("", 1, "exit status 1"), ("", 0, "ninja has no record")])
def test_a_record_of_ninja_that_cannot_be_read_is_a_finding(tmp_path, monkeypatch, out, rc, says):
    build_tree(tmp_path, monkeypatch)
    deps_run(monkeypatch, out, rc)
    f = findings()
    vc.renderer_deps(f, {})
    assert says in texts(f)


def test_the_compilers_list_must_hold_each_program(tmp_path, monkeypatch):
    monkeypatch.setattr(vc, "ROOT", tmp_path)
    deps, f, read = tmp_path / "deps.txt", findings(), {}
    deps.write_text("a.o: tests/pc_a.c tests/a.h \\\n include/b.h\nb.o: tests/vk_b.c build/pc/gen.h /usr/x.h\n")
    vc.program_deps(f, deps, ["tests/pc_a.c", "tests/vk_b.c"], read)
    assert not f.items and set(read) == {"tests/pc_a.c", "tests/a.h", "include/b.h", "tests/vk_b.c"}
    vc.program_deps(f, deps, ["tests/pc_c.c"], read)
    assert f.items == ["inputs: the compilers' list has no entry of tests/pc_c.c, which was compiled"]
    for text in ("no rule here\n", None):
        g = findings()
        deps.write_text(text) if text else deps.unlink()
        vc.program_deps(g, deps, [], {})
        assert len(g.items) == 1 and "cannot be read" in g.items[0]


def test_a_file_the_step_read_that_no_rule_selects_is_a_finding(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(vc, "ROOT", tree(tmp_path, {**TREE, "tests/pc_a.c": '#include "a.h"\n', "tests/a.h": "", "tests/other.h": ""}))
    f = findings()
    assert vc.judge_inputs(f, {"tests/pc_a.c": "x", "tests/a.h": "tests/pc_a.c", "src/pc/a.c": "x"}) == 3 and not f.items
    vc.judge_inputs(f, {"tests/other.h": "tests/pc_a.c", "config/a.yaml": "the tests' Python"})
    assert len(f.items) == 2 and "config/a.yaml was read for the tests' Python, and a change of it would not bring" in f.items[0]
    f = findings()          # the game's own C is the ordinary build's; a submodule's file counts as its folder; a table by its name
    tree(tmp_path, {"src/main/v.c": "/* Vulkan */\n"})
    vc.judge_inputs(f, {"src/main/a.c": "x", "src/main/v.c": "x", "tools/imgui/imgui.cpp": "x", "tools/libchdr/src/a.c": "x", "config/units.us.yaml": "x"})
    assert not f.items, texts(f)
    vc.judge_inputs(f, {"tools/other/a.c": "x", "config/units.us.yaml.bak": "x"})
    assert len(f.items) == 2
    f = findings()
    assert vc.judge_inputs(f, {}) == 0 and f.items == ["inputs: no input was recorded"]
    (tmp_path / "tests/a.h").write_text("#include NAME\n")                       # then every source brings the step: nothing can be missed
    f = findings()
    assert vc.judge_inputs(f, {"tests/other.h": "x"}) == 1 and not f.items and "names no file" in capsys.readouterr().out


def test_run_collects_the_exit_status_of_a_child():
    f = findings()
    assert vc.run(["sh", "-c", "echo out; echo err >&2; exit 7"], f, "child").returncode == 7
    assert f.items == ["child: exit status 7\nout\nerr"]
    assert vc.run(["no-such-program-vk-compile"], f, "gone") is None and "could not be started" in f.items[1]
    assert vc.run(["true"], f, "fine").returncode == 0 and len(f.items) == 2


# ----------------------------------------------------------------------------------------------------------- the restore

def aside_tree(tmp_path, monkeypatch, files):
    monkeypatch.setattr(vc, "ROOT", tree(tmp_path, files))
    return tmp_path


def snapshot(root):
    return {q.relative_to(root).as_posix(): (q.read_text(), q.stat().st_mtime_ns) for q in sorted(root.rglob("*")) if q.is_file()}


ORDINARY = {"build/pc/pc_game": "ordinary game", "build/pc/obj/a.o": "ordinary object", "build/pc/build.ninja": "ordinary rules",
            ".ninja_log": "ordinary log", ".ninja_deps": "ordinary deps", "build/us/main.elf": "not the step's"}


def test_the_ordinary_build_is_back_file_for_file_and_the_steps_build_is_gone(tmp_path, monkeypatch):
    root = aside_tree(tmp_path, monkeypatch, ORDINARY)
    was = snapshot(root)
    f = findings()
    assert vc.set_aside(f) and not (root / "build/pc").exists() and (root / "build/us/main.elf").is_file()
    assert not (root / ".ninja_deps").exists() and not (root / ".ninja_log").exists()       # no record of an object that is not there
    tree(root, {"build/pc/pc_game": "vulkan game", "build/pc/vk/prim_frag.spv.h": "shader", ".ninja_log": "vulkan log",
                ".ninja_deps": "vulkan deps"})
    assert vc.put_back(f) and f.items == []
    assert snapshot(root) == was                # contents and times: ninja has nothing to build again


def test_a_tree_without_a_build_is_without_one_afterwards(tmp_path, monkeypatch):
    root = aside_tree(tmp_path, monkeypatch, {"build/us/main.elf": "x"})
    was = snapshot(root)
    f = findings()
    assert vc.set_aside(f)
    tree(root, {"build/pc/pc_game": "vulkan game", ".ninja_log": "vulkan log", ".ninja_deps": "vulkan deps"})
    assert vc.put_back(f) and f.items == [] and snapshot(root) == was


def test_a_run_that_was_cut_is_put_back_by_the_next_one(tmp_path, monkeypatch, capsys):
    root = aside_tree(tmp_path, monkeypatch, ORDINARY)
    was = snapshot(root)
    f = findings()
    assert vc.set_aside(f)
    tree(root, {"build/pc/pc_game": "vulkan game", ".ninja_log": "vulkan log"})         # cut here: no put_back
    assert vc.set_aside(f) and "an earlier run was cut" in capsys.readouterr().out
    assert not (root / "build/pc").exists()                                             # set aside again, the ordinary one
    assert (root / vc.ASIDE / "pc/pc_game").read_text() == "ordinary game"
    assert vc.put_back(f) and f.items == [] and snapshot(root) == was


def test_a_run_cut_while_setting_aside_loses_nothing(tmp_path, monkeypatch):
    root = aside_tree(tmp_path, monkeypatch, ORDINARY)
    was = snapshot(root)
    tree(root, {vc.ASIDE + "/.ninja_log": "ordinary log"})                              # the copy was made, build/pc not yet moved
    f = findings()
    assert vc.put_back(f) and f.items == [] and snapshot(root) == was
    real, gone = vc.Path.unlink, []
    monkeypatch.setattr(vc.Path, "unlink", lambda self, *a, **k: gone.append(self) or (_ for _ in ()).throw(OSError("cut")))
    assert not vc.set_aside(f) and len(gone) == 1                                       # moved and marked, the records still there
    monkeypatch.setattr(vc.Path, "unlink", real)
    assert vc.put_back(findings()) and snapshot(root) == was


def test_a_build_aside_without_its_mark_or_one_that_cannot_be_moved_is_a_finding(tmp_path, monkeypatch):
    root = aside_tree(tmp_path, monkeypatch, {**ORDINARY, vc.ASIDE + "/pc/pc_game": "whose?"})
    f = findings()
    assert not vc.set_aside(f) and "could not be put back" in texts(f) and "without the mark `moved`" in texts(f)
    assert (root / "build/pc/pc_game").read_text() == "ordinary game" and (root / vc.ASIDE / "pc/pc_game").is_file()
    root2 = tmp_path / "second"
    monkeypatch.setattr(vc, "ROOT", tree(root2, ORDINARY))
    monkeypatch.setattr(vc.os, "rename", lambda *_a: (_ for _ in ()).throw(OSError("no rename today")))
    g = findings()
    assert not vc.set_aside(g) and "could not be set aside" in texts(g) and "no rename today" in texts(g)
    assert (root2 / "build/pc/pc_game").read_text() == "ordinary game"


def test_the_step_with_a_failed_restore_is_red(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(vc, "kit", lambda *a, **k: tmp_path)
    monkeypatch.setattr(vc, "run", lambda *a, **k: None)
    monkeypatch.setattr(vc, "fsr_kit", lambda *a, **k: tmp_path)
    monkeypatch.setattr(vc, "build", lambda f, n, read: ({"a"}, 9))
    monkeypatch.setattr(vc, "build_fsr", lambda f, n, read: ({"b"}, 9))
    monkeypatch.setattr(vc, "judge_sources", lambda f, built: 7 if built == {"a", "b"} else 0)
    monkeypatch.setattr(vc, "renderer_deps", lambda *a, **k: None)
    monkeypatch.setattr(vc, "judge_names", lambda *a: 3)
    monkeypatch.setattr(vc, "program_deps", lambda *a: None)
    monkeypatch.setattr(vc, "judge_inputs", lambda *a: 5)
    monkeypatch.setattr(vc, "pytest_programs", lambda *a: [])
    monkeypatch.setattr(vc, "script_programs", lambda *a: [])
    monkeypatch.setattr(vc, "make_programs", lambda *a, **k: [])
    monkeypatch.setattr(vc, "judge", lambda *a: 13)
    monkeypatch.setattr(vc, "ROOT", tree(tmp_path / "root", ORDINARY))
    monkeypatch.setattr(vc, "census", lambda: ({"tests/pc_a.c": ["tests/test_a.py"]}, [], []))
    monkeypatch.setattr(vc, "test_files", lambda: list(vc.TEST_FILES))
    assert vc.main([]) == 0
    out = capsys.readouterr().out.splitlines()[-1]
    assert "PASS (13 programs, 7 sources, 9 shaders, 5 inputs" in out and "NOT compiled: src/pc/win/vk_loader_win.c" in out
    assert "DEPENDENCIES_OUTPUT" not in os.environ
    assert (tmp_path / "root/build/pc/pc_game").read_text() == "ordinary game" and not (tmp_path / "root" / vc.ASIDE).exists()
    monkeypatch.setattr(vc, "put_back", lambda f: f.add("restore: build/pc could not be put back") or False)
    assert vc.main([]) == 1
    out = capsys.readouterr().out.splitlines()[-1]
    assert "FAIL (1 findings" in out and "NOT compiled: src/pc/win/vk_loader_win.c" in out


# --------------------------------------------------------------------------------------------------------------- the kit

def tar_gz(path, top, files):
    with tarfile.open(path, "w:gz") as tar:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(f"{top}/{name}")
            info.size = len(data)
            info.mode = 0o644
            tar.addfile(info, io.BytesIO(data))
    return hashlib.sha256(path.read_bytes()).hexdigest()


HEADER_FILES = {"include/vulkan/vulkan.h": "/* h */\n", "include/vulkan/vulkan_core.h": "/* core */\n", "include/vk_video/v.h": "/* v */\n",
                "LICENSE.md": "Apache-2.0 OR MIT\n", "LICENSES/MIT.txt": "MIT\n"}


@pytest.fixture
def kit(tmp_path):
    """A complete folder made from a synthetic pinned archive, with a stand-in compiler; (entries, folder)."""
    arch = tmp_path / "src-archives"
    arch.mkdir()
    head = tar_gz(arch / "h.tar.gz", "Vulkan-Headers-x", HEADER_FILES)
    glsl = tar_gz(arch / "g.tar.gz", "glslang-x", {"CMakeLists.txt": "project(x)\n", "LICENSE.txt": "BSD\n"})
    entries = {vk_sdk.HEADERS: {"name": vk_sdk.HEADERS, "url": "https://example.invalid/h.tar.gz", "sha256": head},
               vk_sdk.GLSLANG: {"name": vk_sdk.GLSLANG, "url": "https://example.invalid/g.tar.gz", "sha256": glsl}}
    dest = tmp_path / "sdk"
    vk_sdk.fetch(dest, entries, arch)
    (dest / "bin").mkdir()
    vk_sdk.compiler(dest).write_text("#!/bin/sh\necho 'Glslang Version: stand-in'\n")
    vk_sdk.compiler(dest).chmod(0o755)
    (dest / "archives").mkdir(exist_ok=True)
    (dest / "archives" / vk_sdk.archive_name(entries[vk_sdk.HEADERS])).write_bytes((arch / "h.tar.gz").read_bytes())
    vk_sdk.stamp(dest, entries)
    assert vk_sdk.missing(dest, entries) == []
    return entries, dest


def test_a_kept_kit_restores_a_complete_folder(kit, tmp_path):
    entries, dest = kit
    kept = vk_sdk.keep(dest, entries, tmp_path / "store")
    assert kept.name == vk_sdk.kept_name(entries) == "tools-vkkit-" + vk_sdk.sdk_key(entries) and vk_sdk.KEPT_NAME.fullmatch(kept.name)
    assert vk_sdk.keep(dest, entries, tmp_path / "store") == kept                        # written once: the second call checks and leaves it
    fresh = tmp_path / "fresh"
    vk_sdk.restore(kept, fresh, entries)
    assert vk_sdk.missing(fresh, entries) == []
    assert (fresh / "include/vulkan/vulkan_core.h").read_text() == "/* core */\n" and os.access(vk_sdk.compiler(fresh), os.X_OK)
    assert not (fresh / "archives").exists() and not (fresh / "src").exists()


def other_pin(entries):
    return {**entries, vk_sdk.GLSLANG: {**entries[vk_sdk.GLSLANG], "sha256": "0" * 64}}


def break_kept(kept, how):
    if how == "changed header":
        (kept / "include/vulkan/vulkan.h").write_text("/* not the pinned one */\n")
    elif how == "changed header, sums rewritten":
        (kept / "include/vulkan/vulkan.h").write_text("/* not the pinned one */\n")
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "added header, sums rewritten":
        (kept / "include/vulkan/extra.h").write_text("/* planted */\n")
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "added file":
        (kept / "bin/extra").write_text("x")
    elif how == "missing file":
        (kept / "licenses/glslang/LICENSE.txt").unlink()
    elif how == "no sums":
        (kept / vk_sdk.KEPT_SUMS).unlink()
    elif how == "another archive, sums rewritten":
        archive = next((kept / "archives").iterdir())
        tar_gz(archive, "Vulkan-Headers-x", {**HEADER_FILES, "include/vulkan/vulkan.h": "/* other */\n"})
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "no archive, sums rewritten":
        next((kept / "archives").iterdir()).unlink()
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "compiler does not start, sums rewritten":
        (kept / "bin/glslang").write_text("#!/bin/sh\nexit 127\n")
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "compiler is no program, sums rewritten":
        (kept / "bin/glslang").write_bytes(b"\x7fELF-for-another-system")
        (kept / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(kept))
    elif how == "no sdk.json":
        (kept / "sdk.json").unlink()
    elif how == "a link":
        (kept / "include/vulkan/link.h").symlink_to(kept / "include/vulkan/vulkan.h")


@pytest.mark.parametrize("how, says", [
    ("changed header", "its files differ from its SHA256SUMS"),
    ("changed header, sums rewritten", "its include/vulkan/vulkan.h is not the pinned archive's"),
    ("added header, sums rewritten", "its include/vulkan/extra.h is not the pinned archive's"),
    ("added file", "its files differ from its SHA256SUMS"),
    ("missing file", "its files differ from its SHA256SUMS"),
    ("no sums", "its SHA256SUMS cannot be read"),
    ("another archive, sums rewritten", "with the sha256 tools/tools.lock pins"),
    ("no archive, sums rewritten", "with the sha256 tools/tools.lock pins"),
    ("compiler does not start, sums rewritten", "its compiler does not start here (exit status 127"),
    ("compiler is no program, sums rewritten", "its compiler does not start here"),
    ("no sdk.json", "its sdk.json cannot be read"),
    ("a link", "is no plain file or folder"),
])
def test_a_kept_kit_that_is_not_the_pinned_one_is_refused_and_changes_nothing(kit, tmp_path, how, says):
    entries, dest = kit
    kept = vk_sdk.keep(dest, entries, tmp_path / "store")
    break_kept(kept, how)
    fresh = tmp_path / "fresh"
    with pytest.raises(vk_sdk.Problem, match=re.escape(says)):
        vk_sdk.restore(kept, fresh, entries)
    assert not fresh.exists()


def test_a_kept_kit_of_another_pin_is_refused(kit, tmp_path):
    entries, dest = kit
    kept = vk_sdk.keep(dest, entries, tmp_path / "store")
    with pytest.raises(vk_sdk.Problem, match="it is of another pin"):
        vk_sdk.restore(kept, tmp_path / "fresh", other_pin(entries))
    assert vk_sdk.kept_name(other_pin(entries)) != kept.name
    with pytest.raises(vk_sdk.Problem, match="is no folder"):
        vk_sdk.restore(tmp_path / "store" / "tools-vkkit-none", tmp_path / "fresh", entries)


def test_keep_needs_a_complete_folder(kit, tmp_path):
    entries, dest = kit
    (dest / "sdk.json").unlink()
    with pytest.raises(vk_sdk.Problem, match="is incomplete"):
        vk_sdk.keep(dest, entries, tmp_path / "store")
    assert not (tmp_path / "store").exists() or not list((tmp_path / "store").iterdir())


def lock_text(entries):
    return json.dumps({"tools": [{**e, "optional": "vk"} for e in entries.values()]})


def test_the_store_is_asked_by_the_locks_own_name(kit, tmp_path):
    entries, dest = kit
    store = tmp_path / "store"
    store.mkdir()
    assert vk_sdk.kept_in_store(lock_text(entries), store) is None
    kept = vk_sdk.keep(dest, entries, store)
    assert vk_sdk.kept_in_store(lock_text(entries), store) == kept.name
    assert vk_sdk.kept_in_store(lock_text(other_pin(entries)), store) is None           # another pin: another name, not this kit
    for bad in ("", "{", "[]", '{"tools": 3}'):
        with pytest.raises(vk_sdk.Problem):
            vk_sdk.kept_in_store(bad, store)


def kit_env(monkeypatch, tmp_path, entries, **env):
    monkeypatch.setattr(vk_sdk, "lock_entries", lambda *_a, **_k: entries)
    return {"MML_VK_SDK": str(tmp_path / "job-sdk"), "HOME": str(tmp_path), **env}


def no_network(monkeypatch):
    def refuse(*_a, **_k):
        raise vk_sdk.Problem("vulkan-headers: download failed (no network)", 2)
    monkeypatch.setattr(vk_sdk, "fetch", refuse)


def test_the_step_takes_a_complete_folder_as_it_is(kit, tmp_path, monkeypatch):
    entries, dest = kit
    no_network(monkeypatch)
    f = findings()
    assert vc.kit(f, 4, kit_env(monkeypatch, tmp_path, entries, MML_VK_SDK=str(dest))) == dest and not f.items


def test_the_step_restores_the_kept_kit_without_a_network(kit, tmp_path, monkeypatch):
    entries, dest = kit
    kept = vk_sdk.keep(dest, entries, tmp_path / "store")
    no_network(monkeypatch)
    f = findings()
    got = vc.kit(f, 4, kit_env(monkeypatch, tmp_path, entries, MML_VK_KIT=str(kept)))
    assert not f.items and got == tmp_path / "job-sdk" and vk_sdk.missing(got, entries) == []
    f = findings()                                                                       # by name, staged into the job's folder
    env = kit_env(monkeypatch, tmp_path, entries, MML_VK_SDK=str(tmp_path / "job2"), MML_VK_KIT_NAME=kept.name, GAME_WORK=str(tmp_path / "store"))
    assert vc.kit(f, 4, env) == tmp_path / "job2" and not f.items


@pytest.mark.parametrize("env, says", [
    ({}, "kit: no Vulkan kit: no kept kit (MML_VK_KIT and MML_VK_KIT_NAME are not set); download and build failed (vulkan-headers: download failed (no network))"),
    ({"MML_VK_KIT": "/no/such/kit"}, "kit: no Vulkan kit: the kept kit /no/such/kit was refused (/no/such/kit is no folder); download and build failed"),
    ({"MML_VK_KIT_NAME": "tools-vkkit-0123456789abcdef"}, "names no kept kit of this job (GAME_WORK=)"),
    ({"MML_VK_KIT_NAME": "../elsewhere", "GAME_WORK": "/tmp"}, "names no kept kit of this job"),
    ({"MML_VK_KIT_NAME": "tools-vkkit-0123456789abcdef", "GAME_WORK": "/no/such"}, "was refused"),
])
def test_without_a_network_and_without_a_kept_kit_the_step_is_red_in_one_sentence(kit, tmp_path, monkeypatch, env, says):
    entries, _dest = kit
    no_network(monkeypatch)
    f = findings()
    assert vc.kit(f, 4, kit_env(monkeypatch, tmp_path, entries, **env)) is None
    assert len(f.items) == 1 and "\n" not in f.items[0] and says in f.items[0], texts(f)


def test_a_refused_kept_kit_is_said_and_the_kit_is_built(kit, tmp_path, monkeypatch, capsys):
    entries, dest = kit
    kept = vk_sdk.keep(dest, entries, tmp_path / "store")
    break_kept(kept, "added file")

    def fetch(to, _entries, _archives=None):
        for sub in ("include", "licenses"):
            vk_sdk.shutil.copytree(dest / sub, to / sub, dirs_exist_ok=True)

    def build(to, _n):
        (to / "bin").mkdir(exist_ok=True)
        vk_sdk.shutil.copy2(vk_sdk.compiler(dest), vk_sdk.compiler(to))
    monkeypatch.setattr(vk_sdk, "fetch", fetch)
    monkeypatch.setattr(vk_sdk, "build", build)
    f = findings()
    assert vc.kit(f, 4, kit_env(monkeypatch, tmp_path, entries, MML_VK_KIT=str(kept))) == tmp_path / "job-sdk" and not f.items
    assert "downloaded and built" in capsys.readouterr().out


def test_a_build_that_leaves_the_folder_incomplete_is_red(kit, tmp_path, monkeypatch):
    entries, _dest = kit
    monkeypatch.setattr(vk_sdk, "fetch", lambda to, *_a, **_k: to.mkdir(parents=True))
    monkeypatch.setattr(vk_sdk, "build", lambda *_a, **_k: None)
    f = findings()
    assert vc.kit(f, 4, kit_env(monkeypatch, tmp_path, entries)) is None and "is incomplete after its build" in texts(f)


# -------------------------------------------------------------------------------------------- when the step is needed

DOCS_AND_GAME_C = ["docs/pc-port.md", "HANDOFF.md", "src/main/game_80012345.c", "src/st05/boss.c", "include/pl_work.h",
                   "config/symbols.us.main.txt", "tools/next.py", "tests/test_absrefs.py", "tests/pc_cardtest.c",
                   "docs/naming/main.md", "src/pcx/a.c", "tools/pc/vk/a.py", "Makefile.inc", "tests/sub/vk_x.c"]


def no_census(_rev, _cwd):
    return set()


@pytest.fixture(params=["HEAD", "no-such-integration-branch"], ids=["ref-there", "ref-missing"])
def integration(request, monkeypatch):
    """Both states of the integration branch rangebase.comparison_base compares with, whatever this checkout holds: a lane has it, a
    job's clone does not. HEAD is a commit in every repository, those made here too."""
    monkeypatch.setenv("MML_RANGE_INTEGRATION", request.param)
    return request.param


def test_a_range_of_documents_and_game_c_has_no_such_step(repo, integration, monkeypatch, capsys):
    monkeypatch.setattr(gate, "ROOT", repo)
    base = git(repo, "rev-parse", "HEAD")
    tip = commit(repo, {"docs/a.md": "b\n"}, "tip")
    assert vc.touched(DOCS_AND_GAME_C, [B, R], at=no_census) == []
    assert not gate.vk_needed(DOCS_AND_GAME_C, base, tip, touched=lambda files, revs, cwd: vc.touched(files, revs, cwd, at=no_census))
    assert "cannot tell" not in capsys.readouterr().err
    for kind in ("tip", "final"):
        with pytest.MonkeyPatch.context() as mp:
            mp.setattr(gate, "vk_needed", lambda files, base, rev: bool(vc.touched(files, [base, rev], at=no_census)))
            names = [n for n, _c in gate.steps(kind, "t", B, R, DOCS_AND_GAME_C, [], [])]
            assert "vk compile" not in names


@pytest.mark.parametrize("path", ["src/pc/gpu/vk/present.c", "src/pc/gpu/vk/vk_device.h", "src/pc/gpu/vk/shaders/prim.frag",
                                  "src/pc/game/pc_main.c", "src/pc/sdl/video_vk.c", "src/pc/features/smooth_edges.c",
                                  "tools/pc/configure_pc.py", "tools/pc/fsr_sdk.py", "tools/pc/fsr/mml_ffx_provider_external.h", "pytest.ini", "tools/pc/vk_sdk.py", "tools/pc/vk_scale.sh", "tools/pc/vk_compile.py",
                                  "tests/vk_prim.c", "tests/vk_cost.h", "Makefile", "tools/tools.lock", "config/units.us.yaml", "config/compilers.yaml",
                                  "config/overlays.us.yaml", "config/splat.us.main.yaml", "config/pc_version.yaml", "config/link_aliases.us.txt",
                                  "docs/images/banner.jpg", "tools/imgui", "tools/libchdr", ".gitmodules",
                                  "tools/mjs/Containerfile", "tools/mjs/entry.sh", "requirements.txt"])
def test_each_path_the_step_compiles_brings_the_step(path, monkeypatch, integration):
    assert vc.touched(DOCS_AND_GAME_C + [path], [B, R], at=no_census) == [path]
    monkeypatch.setattr(gate, "vk_kit", lambda _rev: None)
    for kind, want in (("tip", 1), ("final", 1), ("commit", 0)):
        names = [n for n, _c in gate.steps(kind, "t", None if kind == "commit" else B, R, [path], [], [])]
        assert names.count("vk compile") == want, kind


def test_a_program_or_test_of_the_census_brings_the_step_at_either_end():
    at = {B: {"tests/pc_old.c", "tests/test_pc_old.py"}, R: {"tests/pc_new.c", "tests/test_pc_new.py"}}
    seen = []

    def census(rev, _cwd):
        seen.append(rev)
        return at[rev]
    files = ["tests/pc_old.c", "tests/test_pc_new.py", "tests/pc_cardtest.c", "tests/test_absrefs.py", "docs/a.md"]
    assert vc.touched(files, [B, R], at=census) == ["tests/pc_old.c", "tests/test_pc_new.py"] and seen == [B, R]
    assert vc.touched(["tests/pc_old.c"], [R], at=census) == []            # only the base's census names it: both ends are asked
    assert vc.touched(["tests/pc_new.c"], [B], at=census) == []
    seen.clear()
    assert vc.touched(["docs/a.md", "tools/a.md", "config/a.md"], [B, R], at=census) == [] and seen == []      # no candidate: no tree is read
    assert vc.touched(["config/a.yaml"], [B, R], at=census) == [] and seen == [B, R]      # candidate under config/ is checked against census


def test_a_range_that_cannot_be_compared_brings_the_step(repo, integration, monkeypatch, capsys):
    """rangebase.comparison_base's own failures, on a range that has no need of the step."""
    monkeypatch.setattr(gate, "ROOT", repo)
    base = git(repo, "rev-parse", "HEAD")
    tip = commit(repo, {"tests/pc_plain.c": "int main(void) { return 1; }\n"}, "tip")
    assert not gate.vk_needed(["tests/pc_plain.c"], base, tip)                  # the nearest range that can be: no step
    assert capsys.readouterr().err == ""
    for error in (subprocess.CalledProcessError(128, ["git", "log"]), RuntimeError("cannot merge integration")):
        def fail(*_args):
            raise error
        with monkeypatch.context() as mp:
            mp.setattr(gate.rangebase, "comparison_base", fail)
            assert gate.vk_needed(["tests/pc_plain.c"], base, tip)
        assert f"cannot tell whether the range needs it ({error}); the step runs" in capsys.readouterr().err


def test_a_revision_that_cannot_be_read_brings_the_step(capsys, integration):
    with pytest.raises(vc.Unsure):
        vc.census_at("f" * 40)
    with pytest.raises(vc.Unsure):
        vc.touched(["tests/pc_x.c"], ["f" * 40])
    assert gate.vk_needed(["tests/test_x.py"], B, R)                       # B and R name no commit here
    assert "cannot tell whether the range needs it" in capsys.readouterr().err
    assert not gate.vk_needed(["docs/a.md"], B, R)                         # nothing to ask a tree for


def git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True,
                          env={**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@localhost", "GIT_COMMITTER_NAME": "t",
                               "GIT_COMMITTER_EMAIL": "t@localhost"}).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    """base -> (lane: one commit) and (main: one commit): a merge's two sides."""
    root = tree(tmp_path / "repo", {**TREE, "Makefile": TREE["Makefile"] + "pc-vk-compile:\n\ttrue\n",
                                    "docs/a.md": "a\n", "src/main/a.c": "int a;\n"})
    git(root, "init", "-q", "-b", "main")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "base")
    return root


def commit(root, files, message, delete=()):
    tree(root, files)
    for rel in delete:
        (root / rel).unlink()
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", message)
    return git(root, "rev-parse", "HEAD")


def test_the_census_of_a_revision_is_read_from_git(repo):
    base = git(repo, "rev-parse", "HEAD")
    assert vc.census_at(base, repo) == {"tests/pc_a.c", "tests/vk_shell.c", "tests/vk_made.c", "tests/pc_uses.c", "tests/vk_lonely.c",
                                        "tests/test_a.py"}
    tip = commit(repo, {"tests/test_plain.py": f'import os\nos.environ.get("{T}")\nSRC = "tests/pc_plain.c"\n'}, "plain becomes Vulkan")
    assert vc.census_at(tip, repo) - vc.census_at(base, repo) == {"tests/pc_plain.c", "tests/test_plain.py"}
    (repo / "tests/pc_a.c").write_text("changed on disk, not committed\n")
    assert vc.touched(["tests/pc_plain.c"], [base], repo) == [] and vc.touched(["tests/pc_plain.c"], [base, tip], repo) == ["tests/pc_plain.c"]


@pytest.mark.parametrize("side", ["lane", "main"])
@pytest.mark.parametrize("files, delete, want", [
    ({"docs/a.md": "b\n", "src/main/a.c": "int b;\n"}, (), 10),
    ({"tests/pc_plain.c": "int main(void) { return 1; }\n"}, (), 10),              # a program no Vulkan test builds
    ({"src/pc/gpu/vk/x.c": "int x;\n"}, (), 0),
    ({"tests/pc_a.c": "int main(void) { return 1; }\n"}, (), 0),
    ({"tests/test_a.py": f'{W} = 2\nSRC = "tests/pc_a.c"\n'}, (), 0),
    ({}, ("tests/pc_uses.c",), 0),                                                 # deleted: the base's census names it
    ({}, ("tests/test_a.py",), 0),
])
def test_a_merge_is_asked_for_either_side_since_the_merge_base(repo, side, files, delete, want):
    base = git(repo, "rev-parse", "HEAD")
    git(repo, "checkout", "-q", "-b", "lane")
    lane = commit(repo, files if side == "lane" else {"docs/lane.md": "x\n"}, "lane", delete if side == "lane" else ())
    git(repo, "checkout", "-q", "main")
    main = commit(repo, files if side == "main" else {"docs/main.md": "x\n"}, "main", delete if side == "main" else ())
    assert base not in (lane, main)
    assert bool(vc.needed_for_merge(main, [lane], repo)) == (want == 0)
    assert bool(vc.needed_for_merge(main, [main, lane], repo)) == (want == 0)           # two tips: each is asked
    with pytest.raises(vc.Unsure):
        vc.needed_for_merge(main, [lane, "f" * 40], repo)


HEADER_TREE = {
    "tests/pc_a.c": '#include "direct.h"\nint main(void) { return 0; }\n', "tests/direct.h": '  #  include <sub/deep.h> // x\n',
    "include/sub/deep.h": "int deep;\n", "include/nobody.h": "int nobody;\n",
    "src/pc/gpu/vk/r.c": '#ifdef NEVER\n#include "render.h"\n#endif\n', "include/render.h": '#include "render2.h"\n', "include/render2.h": "",
    "tests/conftest.py": "from helper import x\n", "tests/helper.py": 'x = open("tests/data/table.txt")\n',
    "tools/pc/configure_pc.py": "import configure\n", "configure.py": "import deep_tool\n", "tools/deep_tool.py": "", "other.py": "",
    "tests/data/table.txt": "1\n", "tests/data/unread.txt": "1\n", "tests/unrelated.py": "x = 1\n",
}
BOTH = [("tests/direct.h", True), ("include/sub/deep.h", True), ("include/render.h", True), ("include/render2.h", True), ("tests/helper.py", True), ("tests/data/table.txt", True),
        ("configure.py", True), ("tools/deep_tool.py", True), ("other.py", False), ("tests/data/unread.txt", False),
        ("include/nobody.h", False), ("tests/unrelated.py", False), ("src/main/a.c", False)]


@pytest.mark.parametrize("how", ["changed", "deleted", "renamed"])
@pytest.mark.parametrize("path, want", BOTH)
def test_an_include_brings_the_step_in_the_gate_and_in_the_merge_check(repo, monkeypatch, path, want, how):
    """Finding 1: a header a program or a renderer source includes, itself or through another, changed, deleted or renamed; through the
    gate's own list of changed files (tip and final) and through `--needed`'s."""
    base = commit(repo, HEADER_TREE, "headers")
    text = (repo / path).read_text()
    git(repo, "checkout", "-q", "-b", "lane")
    new = str(Path(path).with_name("moved_" + Path(path).name))
    tip = commit(repo, {"docs/a.md": "c\n", **({path: text + "\n"} if how == "changed" else {new: text} if how == "renamed" else {})}, how,
                 () if how == "changed" else (path,))
    monkeypatch.setattr(gate, "ROOT", repo)
    files = gate.changed(base, tip)
    assert path in files and (path in gate.deleted(base, tip)) == (how != "changed")
    assert gate.vk_needed(files, base, tip) == want
    for kind in ("tip", "final"):
        monkeypatch.setattr(gate, "vk_step", lambda _rev: gate.VK_STEP)
        assert ("vk compile" in [n for n, _c in gate.steps(kind, "t", base, tip, files, [], [])]) == want
    git(repo, "checkout", "-q", "main")
    main = commit(repo, {"docs/main.md": "x\n"}, "main")
    assert bool(vc.needed_for_merge(main, [tip], repo)) == want


RENDERER = """static int hidden(void);
extern int elsewhere;
VkPresent *vkpresent_open(const char *x) {
    int local = 0;
}
u32 vk_shared, *vk_second;
VKDEV_FUNCS(VKDEV_DEFINE)
int main(void) { return 0; }
"""


@pytest.mark.parametrize("path", ["src/main/a.c", "src/ovl/st05/b.c", "include/g.h", "config/symbols.us.main.txt"])
@pytest.mark.parametrize("name, want", [("vkpresent_open", True), ("vk_shared", True), ("mml_ffx_vkCreateImage", True), ("ffxCreateContext", True), ("vkCreateImage", True),
                                        ("prim_frag_spv", True), ("hidden", False), ("elsewhere", False), ("local", False), ("main", False),
                                        ("vkpresent_open2", False), ("g_ffx_fsr2_lock_pass_blob_0", True), ("fsr3UpscalerIsWave64", True),
                                        ("g_ffw", False), ("fsr1_run", False)])
def test_game_c_that_takes_a_name_of_the_renderer_brings_the_step(repo, monkeypatch, path, name, want):
    """The ordinary build of such a file is green and the Vulkan link refuses it (`defined by both libgame.a and libpcrt.a`): found by
    building one tree both ways."""
    base = commit(repo, {**HEADER_TREE, "src/pc/gpu/vk/p.c": RENDERER}, "renderer")
    tip = commit(repo, {path: f"int {name}(void) {{ return 0; }}\n"}, "name")
    monkeypatch.setattr(gate, "ROOT", repo)
    files = gate.changed(base, tip)
    assert files == [path] and gate.vk_needed(files, base, tip) == want
    assert bool(vc.needed_for_merge(base, [tip], repo)) == want


def nm_run(monkeypatch, names, rc=0):
    monkeypatch.setattr(vc, "run", lambda argv, f, what, **_k: (rc and f.add(f"{what}: exit status {rc}")) or
                        subprocess.CompletedProcess(argv, rc, "\n".join(names) + "\n", ""))


def test_each_name_nm_finds_must_be_one_the_selection_looks_for(tmp_path, monkeypatch):
    monkeypatch.setattr(vc, "ROOT", tree(tmp_path, {"src/pc/gpu/vk/p.c": RENDERER}))
    nm_run(monkeypatch, ["vkpresent_open", "main", "vkCreateImage", "g_ffx_fsr2_lock_pass_blob_0", "fsr2IsWave64", "_ZN3ffx1aEv", "", "a.o:"])
    f = findings()
    assert vc.judge_names(f, ["p.o"]) == 5 and not f.items
    nm_run(monkeypatch, ["vkpresent_open", "made_by_a_macro"])
    vc.judge_names(f, ["p.o"])
    assert len(f.items) == 1 and "the renderer defines made_by_a_macro" in f.items[0]
    for names, rc, objects, says in (([], 0, ["p.o"], "no object or no external name"), (["main"], 0, [], "no object or"), (["main"], 1, ["p.o"], "nm p.o: exit status 1")):
        nm_run(monkeypatch, names, rc)
        g = findings()
        vc.judge_names(g, objects)
        assert len(g.items) == 1 and says in g.items[0]


def test_a_new_header_of_the_same_name_that_would_be_found_first_brings_the_step(repo):
    """Nothing in the range is included today: a new tests/sub/deep.h beside a program would be taken instead of include/sub/deep.h."""
    base = commit(repo, HEADER_TREE, "headers")
    tip = commit(repo, {"tests/sub/deep.h": "int other;\n"}, "shadow")
    assert vc.touched(["tests/sub/deep.h"], [base], repo) == [] and vc.touched(["tests/sub/deep.h"], [base, tip], repo) == ["tests/sub/deep.h"]


@pytest.mark.parametrize("path, text", [("tests/direct.h", "#include HEADER\n"), ("tests/conftest.py", "def broken(:\n")])
def test_inputs_that_cannot_be_listed_select_every_source_and_no_document(repo, capsys, path, text):
    base = commit(repo, HEADER_TREE, "headers")
    tip = commit(repo, {path: text}, "opaque")
    assert vc.touched(["include/nobody.h", "docs/a.md"], [base], repo) == []
    assert vc.touched(["include/nobody.h", "docs/a.md"], [base, tip], repo) == ["include/nobody.h"]
    assert "cannot be listed" in capsys.readouterr().err
    assert vc.touched(["docs/a.md", "config/a.md"], [base, tip], repo) == []
    assert vc.touched(["config/a.yaml"], [base, tip], repo) == ["config/a.yaml"]


def test_a_revision_without_a_makefile_is_read_and_an_unreadable_file_is_unsure(repo, monkeypatch):
    tip = commit(repo, {"docs/a.md": "c\n"}, "no makefile", ("Makefile",))
    assert "tests/pc_a.c" in vc.census_at(tip, repo) and vc.touched(["Makefile"], [tip], repo) == ["Makefile"]
    monkeypatch.setattr(vc, "census_paths", lambda _root: open("/no/such/file"))
    with pytest.raises(vc.Unsure, match="cannot be read"):
        vc.census_at(tip, repo)


def test_needed_answers_with_three_exit_statuses():
    head = git(ROOT, "rev-parse", "HEAD")
    run = lambda *revs: subprocess.run([sys.executable, str(ROOT / "tools/pc/vk_compile.py"), "--needed", *revs], cwd=ROOT,  # noqa: E731
                                       capture_output=True, text=True)
    p = run(head, head)
    assert p.returncode == 10 and "needed: no" in p.stdout
    p = run(head, "f" * 40)
    assert p.returncode == 2 and "needed: cannot tell" in p.stdout
    assert run(head).returncode == 2


def test_the_merge_check_runs_the_step_only_on_yes_and_fails_on_anything_else():
    text = (ROOT / "tools/orch/mjs_checks.sh").read_text()
    block = text[text.index("vk=0"):text.index("esac", text.index("vk=0")) + len("esac")]
    assert '.venv/bin/python tools/pc/vk_compile.py --needed "$base" "${tips[@]}" || vk=$?' in block
    assert re.search(r"0\) step 'make pc-vk-compile' make pc-vk-compile ;;\n\s+10\) ;;\n\s+\*\) fail ", block)
    assert "step 'make pc' make pc\n" in (ROOT / "tools/orch/merge_build.sh").read_text()
    assert text.index("\nsource tools/orch/merge_build.sh\n") < text.index("vk=0") < text.index("tools/orch/mergetests.py --base")
    script = "set -eu\nfail() { echo \"FAILED $*\"; exit 1; }\nstep() { shift; echo \"RUN $*\"; }\n" \
             "base=B; tips=(T1 T2)\n" + block.replace(".venv/bin/python tools/pc/vk_compile.py", "answer")
    for status, want, rc in ((0, "RUN make pc-vk-compile", 0), (10, "", 0), (2, "FAILED vk compile: cannot tell whether the merge needs it (exit 2)", 1),
                             (1, "FAILED vk compile: cannot tell whether the merge needs it (exit 1)", 1), (127, "FAILED", 1)):
        p = subprocess.run(["bash", "-c", f"answer() {{ echo \"ASKED $*\" >&2; return {status}; }}\n{script}"], capture_output=True, text=True)
        assert p.returncode == rc and p.stdout.strip().startswith(want) and (want or not p.stdout.strip()), (status, p.stdout)
        assert "ASKED --needed B T1 T2" in p.stderr


# ------------------------------------------------------------------------------------------------- the gate and the kit

def test_the_gates_step_names_the_kept_kit_and_stages_it(kit, tmp_path, monkeypatch):
    entries, dest = kit
    store = tmp_path / "store"
    store.mkdir()
    show = lambda _rev: lock_text(entries)  # noqa: E731
    assert gate.vk_kit(R, show, store) is None
    assert gate.vk_step(R, lambda _rev: None) == gate.VK_STEP == ("vk compile", "make pc-vk-compile 2>&1 | tail -n 60")
    name = vk_sdk.keep(dest, entries, store).name
    assert gate.vk_kit(R, show, store) == name
    step = gate.vk_step(R, lambda _rev: name)
    assert step == ("vk compile", f"MML_VK_KIT_NAME={name} make pc-vk-compile 2>&1 | tail -n 60")
    plain, kept = gate.script([gate.VK_STEP]), gate.script([step])
    argv = gate.run_argv("tip", "t", R, kept)
    assert argv[argv.index("--vk-kit") + 1] == name and "--game-data" in argv
    assert "--vk-kit" not in gate.run_argv("tip", "t", R, plain)
    assert gate.plan_digest(plain) != gate.plan_digest(kept)                # a kit published later is another job, never another command under one key
    assert argv[argv.index("--key") + 1] != gate.run_argv("tip", "t", R, plain)[gate.run_argv("tip", "t", R, plain).index("--key") + 1]
    for half in ("code", "suite"):                                         # those routes stage no kit
        assert "--vk-kit" not in gate.run_argv("final", "t", R, kept, half)


@pytest.mark.parametrize("lock", [None, "", "{", '{"tools": []}'])
def test_a_lock_that_cannot_be_read_means_no_kept_kit(tmp_path, lock, capsys):
    assert gate.vk_kit(R, lambda _rev: lock, tmp_path) is None


def test_another_pin_or_another_revisions_lock_names_another_kit(kit, tmp_path):
    entries, dest = kit
    store = tmp_path / "store"
    store.mkdir()
    name = vk_sdk.keep(dest, entries, store).name
    locks = {R: lock_text(entries), B: lock_text(other_pin(entries))}
    assert gate.vk_kit(R, locks.get, store) == name and gate.vk_kit(B, locks.get, store) is None


def run_py(*options):
    sys.path.insert(0, str(ROOT / "tools" / "mjs"))
    import run as run_tool
    return run_tool.main(["HEAD", *options, "--dry-run", "--", "true"])


@pytest.mark.parametrize("options, says", [
    (["--vk-kit"], "--vk-kit requires exactly one NAME"),
    (["--vk-kit", "tools-vkkit-0123456789abcdef", "--vk-kit", "tools-vkkit-0123456789abcdef"], "--vk-kit requires exactly one NAME"),
    (["--vk-kit", "tools-vkkit-zzzz"], "no kept Vulkan kit of that name"),
    (["--vk-kit", "../mml-gamedata"], "no kept Vulkan kit of that name"),
    (["--vk-kit", "disc-" + "0" * 64], "no kept Vulkan kit of that name"),
    (["--fsr-kit"], "--fsr-kit requires exactly one NAME"),
    (["--fsr-kit", "tools-vkkit-0123456789abcdef"], "no kept FSR kit of that name"),
    (["--fsr-kit", "tools-fsrkit-" + "0" * 16], "no kept FSR kit of that name"),
    (["--vk-kit", "tools-vkkit-" + "0" * 16], "no kept Vulkan kit of that name"),          # well formed, not in the store
])
def test_run_py_refuses_a_kit_it_cannot_stage(options, says):
    with pytest.raises(ValueError, match=re.escape(says)):
        run_py(*options)


@pytest.mark.parametrize("route", [["--code-portable"], ["--code-only"], ["--kind", "x"]])
def test_run_py_stages_the_kit_on_the_image_route_only(kit, tmp_path, monkeypatch, route):
    import run as run_tool
    entries, dest = kit
    store = tmp_path / "store"
    store.mkdir()
    name = vk_sdk.keep(dest, entries, store).name
    monkeypatch.setattr(run_tool.game_data, "STORE", store)
    with pytest.raises(ValueError, match="--vk-kit is for the image route only"):
        run_tool.main(["HEAD", *route, "--vk-kit", name, "--dry-run", "--", "true"])


def test_the_merge_job_names_the_kit_once_per_key(kit, tmp_path, monkeypatch):
    sys.path.insert(0, str(ROOT / "tools" / "orch"))
    import mjs_job
    entries, dest = kit
    store = tmp_path / "store"
    store.mkdir()
    monkeypatch.setattr(vk_sdk, "KEPT_STORE", store)
    root, publisher = tmp_path / "root", tree(tmp_path / "publisher", {"tools/tools.lock": lock_text(entries)})
    root.mkdir()
    assert mjs_job.submission_inputs(root, "key-before", "merge", ["a"], publisher) == ("", ["a"], "", "")
    name = vk_sdk.keep(dest, entries, store).name
    assert mjs_job.submission_inputs(root, "key-before", "merge", ["a"], publisher) == ("", ["a"], "", "")      # reattached: as first submitted
    assert mjs_job.submission_inputs(root, "key-after", "merge", ["a"], publisher) == ("", ["a"], name, "")
    assert mjs_job.submission_inputs(root, "key-gate", "gate", ["0"], publisher) == ("", ["0"], "", "")         # the full gate has no such step
    (publisher / "tools/tools.lock").write_text("{")
    assert mjs_job.submission_inputs(root, "key-broken", "merge", ["a"], publisher) == ("", ["a"], "", "")
    for key in ("key-before", "key-after", "key-gate", "key-broken"):
        snapshot = root / ".team/orch/mjs-inputs" / (hashlib.sha256(key.encode()).hexdigest() + ".json")
        data = json.loads(snapshot.read_text())
        assert data.keys() == {"times", "merge_args", "forced_gate", "vk_kit", "fsr_kit"}
        assert data["merge_args"] == (None if key == "key-gate" else ["a"])
    old = root / ".team/orch/mjs-inputs" / (hashlib.sha256(b"key-old").hexdigest() + ".json")
    old.write_text(json.dumps({"times": "", "forced_gate": False}))                                        # a snapshot written before this field
    assert mjs_job.submission_inputs(root, "key-old", "merge", ["a"], publisher) == ("", ["a"], "", "")


def test_jitter_programs_are_both_in_the_build():
    assert ("pc-vk-jitter", "tests/vk_jitter.c") in vc.MAKE_PROGRAMS
    assert ("pc-fsr-jitter-replay", "tools/pc/jitter_replay.cpp") in vc.FSR_PROGRAMS
