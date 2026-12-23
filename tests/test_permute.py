"""tools/permute.py: the permuter's arguments and refusals, the compile command it hands to import.py (from the unit's
compiler settings, the same source as ninja's rule), the target `.s` (a function's own `.s`, an overlay's jump tables
copied in), the check of target.o against the expected object and the directory layout, all on synthetic inputs.
The game integration tests skip when their build inputs are absent."""
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest
import toml
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import configure  # noqa: E402
import permute  # noqa: E402
import ready_clock  # noqa: E402

AS = "mipsel-linux-gnu-as"
needs_as = pytest.mark.skipif(shutil.which(AS) is None, reason="needs the mipsel binutils")
COMPILERS = yaml.safe_load((ROOT / "config" / "compilers.yaml").read_text())


def comp(name):
    c = configure.unit_compiler(COMPILERS, name)
    return c, configure.cc_stages(c, c["g"])


# --- arguments and refusals -----------------------------------------------------------------------------

def test_default_jobs_is_low_and_an_explicit_j_wins():
    strict = ["--stack-diffs", "--no-ignore-branch-targets"]
    assert permute.permuter_args([]) == ["-j", "16", *strict]
    assert permute.permuter_args(["--stop-on-zero"]) == ["-j", "16", "--stop-on-zero", *strict]
    assert permute.permuter_args(["-j", "6"]) == ["-j", "6", *strict]
    assert permute.permuter_args(["--stop-on-zero", "-j12"]) == ["--stop-on-zero", "-j12", *strict]
    assert permute.DEFAULT_JOBS == 16


NETWORK_FORMS = [["-J"], ["-JJ"], ["-Jj3"], ["-j2", "-J"], ["--pah-debug"], ["--pah"], ["--pah-d"], ["--prio=2"],
                 ["--prior", "2"], ["--priority=2"], ["--priority", "1.0"], ["--stop-on-zero", "-Jj", "3"]]


@pytest.mark.parametrize("extra", NETWORK_FORMS)
def test_network_mode_is_refused_in_every_spelling(extra):
    """The permuter's argparse takes clusters (-Jj3) and abbreviations (--pah): they are read by the permuter's own
    parser here, so each of them, and the exact options, are refused."""
    with pytest.raises(permute.PermuteError, match="third party"):
        permute.permuter_args(extra)


@pytest.mark.parametrize("extra", [["-jJ"], ["-J3"], ["--pri"], ["--p"]])
def test_options_the_permuter_would_not_take_as_given_are_refused_too(extra):
    with pytest.raises(permute.PermuteError):
        permute.permuter_args(extra)


def test_options_are_read_by_the_permuters_own_parser():
    assert permute.parse_permuter_options(["-j2"]) == {"network": False, "jobs": True}
    assert permute.parse_permuter_options(["--stop-on-zero", "--stop"]) == {"network": False, "jobs": False}
    assert permute.parse_permuter_options(["-j", "0"]) == {"network": False, "jobs": True}
    # an option the permuter does not know (or an ambiguous abbreviation) is an error, not passed on
    for bad in (["--nonsense"], ["--p"], ["-j", "x"]):
        with pytest.raises(permute.PermuteError, match="does not accept"):
            permute.parse_permuter_options(bad)


def test_parse_time():
    assert [permute.parse_time(t) for t in ("90", "90s", "30m", "2h")] == [90, 90, 1800, 7200]
    for bad in ("", "m", "1.5h", "-3", "1d"):
        with pytest.raises(permute.PermuteError, match="--time"):
            permute.parse_time(bad)


def test_main_usage_errors(capsys):
    assert permute.main([]) == 2
    assert permute.main(["-j", "3", "func_X"]) == 2
    assert "function name comes first" in capsys.readouterr().err
    assert permute.main(["--help"]) == 0
    assert "permuter@home" in capsys.readouterr().out


@pytest.mark.parametrize("opt", ["-J", "-Jj3", "--pah"])
def test_main_refuses_network_before_looking_for_anything(tmp_path, capsys, opt):
    assert permute.main(["func_X", opt], root=tmp_path) == 2
    assert "refused" in capsys.readouterr().err
    assert not (tmp_path / "build").exists()


def test_main_unknown_function_and_missing_objdiff_json(tmp_path, capsys):
    assert permute.main(["func_X"], root=tmp_path) == 2
    assert "objdiff.json" in capsys.readouterr().err


# --- building a missing linked comparison (m7-mjsgap2: an MJS job's fresh clone has no build) -------------------

BUILD_UNIT = {"name": "logo/main_1", "base": "build/us/logo/src/logo/main_1.c.o",
              "target": "expected/us/logo/src/logo/main_1.c.o", "source": "src/logo/main_1.c"}


def build_project(root, monkeypatch, ninja=True, objdiff=True, expected=True, elf=True):
    """A made-up checkout for build_missing(): which of its build outputs exist is chosen per test."""
    for name, there in (("build.ninja", ninja), ("objdiff.json", objdiff), (BUILD_UNIT["target"], expected),
                        ("build/us/logo.elf", elf)):
        if there:
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_text("")
    monkeypatch.setattr(permute.diff, "load_units", lambda r: [BUILD_UNIT])
    def resolve(r, f, u=None):
        if not (Path(r) / BUILD_UNIT["target"]).is_file():          # as diff.resolve: needs the expected object
            raise permute.diff.DiffError("expected object is missing: run `make expected`")
        return BUILD_UNIT

    monkeypatch.setattr(permute.diff, "resolve", resolve)
    monkeypatch.delenv("MJS_CPUS", raising=False)
    calls = []

    def run(cmd, cwd):
        calls.append(cmd)
        if cmd[0] == "ninja":                       # "builds" its targets (`expected`: the unit's expected object)
            for target in cmd[2:]:
                out = Path(cwd) / (BUILD_UNIT["target"] if target == "expected" else target)
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_text("")
        return subprocess.CompletedProcess(cmd, 0)

    return calls, run


def test_build_missing_runs_nothing_when_the_build_is_there(tmp_path, monkeypatch, capsys):
    """The local path: a tree with build.ninja, objdiff.json, the expected object and the linked ELF builds nothing."""
    calls, run = build_project(tmp_path, monkeypatch)
    permute.build_missing(tmp_path, "func_1", run=run)
    assert calls == [] and "building" not in capsys.readouterr().out


def test_build_missing_links_the_elf_and_the_expected_object_with_a_log_line(tmp_path, monkeypatch, capsys):
    calls, run = build_project(tmp_path, monkeypatch, expected=False, elf=False)
    monkeypatch.setenv("MJS_CPUS", "1")
    permute.build_missing(tmp_path, "func_1", "logo/main_1", run=run)
    assert calls == [["ninja", "-j1", BUILD_UNIT["target"], "build/us/logo.elf"]]
    out = capsys.readouterr().out
    assert "permute: building (linked comparison missing: " in out and "build/us/logo.elf" in out


def test_build_missing_configures_a_fresh_checkout_first(tmp_path, monkeypatch):
    calls, run = build_project(tmp_path, monkeypatch, ninja=False, objdiff=False, expected=False, elf=False)
    permute.build_missing(tmp_path, "func_1", run=run)
    assert calls[0] == [sys.executable, str(tmp_path / "configure.py"), "--version", "us"]
    assert calls[1] == ["ninja", f"-j{permute.DEFAULT_JOBS}", "expected"]      # no --unit and no expected object
    assert calls[2][-1] == "build/us/logo.elf"


def test_build_missing_with_an_unknown_unit_builds_nothing(tmp_path, monkeypatch):
    calls, run = build_project(tmp_path, monkeypatch, expected=False, elf=False)
    permute.build_missing(tmp_path, "func_1", "logo/nope", run=run)
    assert calls == []


def test_build_missing_names_the_failed_build(tmp_path, monkeypatch):
    build_project(tmp_path, monkeypatch, elf=False)
    failed = lambda cmd, cwd: subprocess.CompletedProcess(cmd, 1)
    with pytest.raises(permute.PermuteError, match=r"ninja -j\d+ build/us/logo.elf` failed; the linked comparison"):
        permute.build_missing(tmp_path, "func_1", "logo/main_1", run=failed)


@pytest.mark.parametrize("value, jobs", [("1", 1), ("4", 4), ("64", permute.DEFAULT_JOBS), ("", permute.DEFAULT_JOBS),
                                         ("x", permute.DEFAULT_JOBS), ("0", permute.DEFAULT_JOBS)])
def test_build_jobs_follow_the_mjs_job_cpus_under_the_cap(monkeypatch, value, jobs):
    monkeypatch.setenv("MJS_CPUS", value)
    assert permute.build_jobs() == jobs


def test_main_builds_the_missing_linked_comparison_before_preparing(tmp_path, monkeypatch, capsys):
    """The failure of MJS job 261202-035910-32d3e4: no linked ELF in the job's clone. main() now builds it first."""
    calls, run = build_project(tmp_path, monkeypatch, elf=False)
    monkeypatch.setattr(permute.subprocess, "run", run)
    monkeypatch.setattr(permute.os, "nice", lambda n: 0)
    monkeypatch.setattr(permute, "permuter_args", lambda extra: list(extra))   # its own parser runs a subprocess

    def prepared(*a, **k):
        raise permute.PermuteError("stop after the build")

    monkeypatch.setattr(permute, "prepare", prepared)
    assert permute.main(["func_1", "--unit", "logo/main_1", "-j", "1"], root=tmp_path) == 2
    assert calls and calls[-1][-1] == "build/us/logo.elf"
    assert "stop after the build" in capsys.readouterr().err


# --- INCLUDE_ASM and the definition ---------------------------------------------------------------------

FOLDER = "asm/us/main/nonmatchings/game"


def test_refuses_a_function_that_is_still_asm():
    text = f'INCLUDE_ASM("{FOLDER}", func_1);\nvoid f2(void) {{}}\n'
    with pytest.raises(permute.PermuteError, match=r"still INCLUDE_ASM in src/x.c \(line 1\)"):
        permute.refuse_if_asm(text, "func_1", "src/x.c")


def test_accepts_c_and_a_functional_function():
    permute.refuse_if_asm("s32 func_1(s32 a) {\n    return a;\n}\n", "func_1", "src/x.c")
    functional = (f'#ifdef NON_MATCHING\nvoid func_1(void)\n{{\n}}\n#else\nINCLUDE_ASM("{FOLDER}", func_1);\n#endif\n')
    permute.refuse_if_asm(functional, "func_1", "src/x.c")


def test_ignores_include_asm_in_comments_and_needs_a_definition():
    permute.refuse_if_asm(f'/* INCLUDE_ASM("{FOLDER}", func_1); */\nvoid func_1(void) {{ }}\n', "func_1", "src/x.c")
    with pytest.raises(permute.PermuteError, match="no definition of func_1"):
        permute.refuse_if_asm("void func_2(void) { }\nvoid func_1(void);\n", "func_1", "src/x.c")


# --- the compile command: from the unit's compiler settings ---------------------------------------------

def test_compile_command_is_the_units_pipeline_g32_for_main():
    c, stages = comp("main")
    parts = permute.compiler_command(stages).split(" | ")
    assert [shlex.split(p)[0] for p in parts] == [configure.CPP, "bin/gcc-2.7.2-psx/cc1", ".venv/bin/python",
                                                  "mipsel-linux-gnu-as"]
    assert "-G32" in parts[1].split() and "-G32" in parts[2].split() and "-G0" in parts[3].split()
    assert "-DMASPSX_INCLUDE_ASM_HACK" in parts[0].split()
    assert "--expand-div" in parts[2] and "--aspsx-version=2.56" in parts[2]
    assert "-MD" not in permute.compiler_command(stages) and "$in" not in permute.compiler_command(stages)


def test_compile_command_logo_and_overlay_are_g0_without_the_hack():
    for name in ("logo", "overlays"):
        c, stages = comp(name)
        text = permute.compiler_command(stages)
        assert "-G0" in shlex.split(text.split(" | ")[1]) and "-DMASPSX_INCLUDE_ASM_HACK" not in text
        assert "-G32" not in text


@pytest.mark.parametrize("name", ["main", "logo", "overlays"])
def test_every_stage_is_a_piece_of_ninjas_rule(name):
    """compile.sh and build.ninja come from configure.cc_stages: each stage appears verbatim in the rule."""
    c, stages = comp(name)
    rule = configure.cc_command(c, c["g"])
    for stage in stages:
        assert shlex.join(stage) in rule.replace("'\"'\"'", "'")


def test_assembler_command_has_the_units_as_flags():
    c, stages = comp("main")
    assert permute.assembler_command(stages) == ("mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections "
                                                 "-O1 -G0 -Iinclude")


def test_settings_toml_round_trips(tmp_path):
    _, stages = comp("logo")
    s = toml.loads(permute.settings_toml(tmp_path / "prelude.inc", stages))
    assert s["compiler_type"] == "gcc"
    assert s["compiler_command"] == permute.compiler_command(stages)
    assert s["asm_prelude_file"] == str(tmp_path / "prelude.inc")
    assert s["objdump_command"].startswith("mipsel-linux-gnu-objdump ")
    assert "build_system" not in s          # import.py refuses a build system next to compiler_command


def test_import_py_puts_input_and_output_where_ninja_has_them():
    """import.py's compile.sh text for our commands: `$INPUT` after cpp, `-o $OUTPUT` on the last stage only."""
    sys.path.insert(0, str(ROOT / permute.PERMUTER_DIR))
    try:
        import importlib
        imp = importlib.import_module("import")
    finally:
        sys.path.pop(0)
    _, stages = comp("main")
    line = imp.finalize_compile_command(shlex.split(permute.compiler_command(stages)))
    parts = line.split(" | ")
    assert parts[0].endswith('-DMASPSX_INCLUDE_ASM_HACK "$INPUT"')
    assert parts[-1].endswith('-Iinclude -o "$OUTPUT"') and '"$OUTPUT"' not in " | ".join(parts[:-1])


# --- where the asm is; the target source ----------------------------------------------------------------

def expected_tree(root, unit, text, data=None):
    """A made-up expected/split/<link>/ with the full-disassembly `.s` of `unit` (`main/game`), its stamp, and an
    overlay-style data `.s` if `data` is given; returns the `.s`."""
    link, _, stem = unit.partition("/")
    out = root / "expected/split" / link
    (out / "asm/data").mkdir(parents=True)
    (out / "asm" / f"{stem}.s").write_text(text)
    (out / ".splat-stamp").touch()
    if data is not None:
        (out / "asm/data/head.data.s").write_text(data)
    return out / "asm" / f"{stem}.s"


def test_expected_paths_for_exes_and_overlays(tmp_path):
    assert permute.expected_paths(tmp_path, "main/game") == (
        tmp_path / "expected/split/main/asm/game.s", tmp_path / "expected/split/main/.splat-stamp",
        tmp_path / "expected/split/main/asm/data")
    assert permute.expected_paths(tmp_path, "st05/title_intro_raid_scenes")[0] == tmp_path / "expected/split/st05/asm/title_intro_raid_scenes.s"


def test_expected_asm_is_missing_or_stale_names_make_expected(tmp_path, monkeypatch):
    with pytest.raises(permute.PermuteError, match="make expected"):
        permute.expected_asm(tmp_path, "main/game")
    asm = expected_tree(tmp_path, "main/game", "")
    inp = tmp_path / "config.yaml"
    inp.write_text("")
    monkeypatch.setattr(permute, "splat_input_paths", lambda link, version="us": [inp])
    os.utime(asm.parent.parent / ".splat-stamp", (1000, 1000))
    os.utime(inp, (2000, 2000))
    with pytest.raises(permute.PermuteError, match="older than config.yaml.*make expected"):
        permute.expected_asm(tmp_path, "main/game")
    os.utime(asm.parent.parent / ".splat-stamp", (3000, 3000))
    assert permute.expected_asm(tmp_path, "main/game") == asm


def test_jtbl_block_stops_at_the_next_label():
    text = ("nonmatching jtbl_A\n\ndlabel jtbl_A\n    /* 0 */ .word 0x80100484\n    /* 4 */ .word 0x801004A8\n\n"
            "nonmatching jtbl_B\n\ndlabel jtbl_B\n    /* 8 */ .word 0x801004C0\n")
    assert permute.jtbl_block(text, "jtbl_A") == "dlabel jtbl_A\n    /* 0 */ .word 0x80100484\n    /* 4 */ .word 0x801004A8"
    assert permute.jtbl_block(text, "jtbl_B").endswith(".word 0x801004C0")
    assert permute.jtbl_block(text, "jtbl_C") is None


FULL = """\
.section .text, "ax"

nonmatching func_0, 0x8

glabel func_0
    jr $ra
     nop
endlabel func_0

nonmatching func_1, 0x18

glabel func_1
    lui $at, %hi(jtbl_80100004)
    addu $at, $at, $v0
    lw $v0, %lo(jtbl_80100004)($at)
    jr $v0
     nop
.L80100484:
    jr $ra
     nop
endlabel func_1

.section .rodata, "a"

.align 3
nonmatching jtbl_80100000

dlabel jtbl_80100000
    /* 0 */ .word .L80100480
enddlabel jtbl_80100000

.align 3
nonmatching jtbl_80100004

dlabel jtbl_80100004
    /* 4 */ .word .L80100484
enddlabel jtbl_80100004
"""


def test_function_block_cuts_one_function_with_its_nonmatching_line():
    body = permute.function_block(FULL, "func_1", "x.s")
    assert body.startswith("nonmatching func_1, 0x18\n\nglabel func_1\n") and body.endswith("endlabel func_1")
    assert "func_0" not in body and "jtbl_80100000" not in body
    assert permute.function_block(FULL, "func_0", "x.s") == "nonmatching func_0, 0x8\n\nglabel func_0\n    jr $ra\n     nop\nendlabel func_0"
    with pytest.raises(permute.PermuteError, match="func_2 is not a function of x.s"):
        permute.function_block(FULL, "func_2", "x.s")


def test_target_source_takes_a_self_contained_function_and_its_table_from_the_same_file(tmp_path):
    """main and LOGO: the tables are in the same `.s`, after the code."""
    asm = expected_tree(tmp_path, "main/game", FULL)
    src = permute.target_source(asm, asm.parent / "data", "func_1")
    assert src.startswith(".section .rodata\n.align 3\ndlabel jtbl_80100004\n    /* 4 */ .word .L80100484\n.section .text\n")
    assert src.count("\ndlabel ") == 1 and "func_0" not in src and src.endswith("endlabel func_1\n")
    assert permute.target_source(asm, asm.parent / "data", "func_0").startswith(".section .text\nnonmatching func_0")


def test_target_source_copies_an_overlays_jump_tables_from_its_data_s(tmp_path):
    text = FULL.split(".section .rodata")[0]
    data = ("nonmatching jtbl_80100000\n\ndlabel jtbl_80100000\n    /* 0 */ .word 1\nenddlabel jtbl_80100000\n\n"
            "nonmatching jtbl_80100004\n\ndlabel jtbl_80100004\n    /* 4 */ .word 0x80100484\nenddlabel jtbl_80100004\n")
    asm = expected_tree(tmp_path, "st05/title_intro_raid_scenes", text, data)
    src = permute.target_source(asm, asm.parent / "data", "func_1")
    assert src.startswith(".section .rodata\n.align 3\ndlabel jtbl_80100004\n    /* 4 */ .word 0x80100484\n.section .text\n")
    assert "jtbl_80100000" not in src


def test_target_source_missing_table_is_an_error(tmp_path):
    asm = expected_tree(tmp_path, "st05/title_intro_raid_scenes", FULL.split(".section .rodata")[0])
    with pytest.raises(permute.PermuteError, match="jtbl_80100004"):
        permute.target_source(asm, asm.parent / "data", "func_1")


@needs_as
def test_prelude_makes_data_labels_local_so_a_table_is_rodata_plus_offset(tmp_path):
    """The point of the prelude: `%hi(jtbl_X)` assembles to `.rodata` (+ the offset), as in the compiler's object."""
    (tmp_path / "include").mkdir()
    (tmp_path / "include" / "macro.inc").write_text((ROOT / "include" / "macro.inc").read_text())
    (tmp_path / "include" / "gte_macros.inc").write_text("")
    src = tmp_path / "t.s"
    src.write_text(permute.PRELUDE + ".section .rodata\n.align 3\ndlabel jtbl_A\n .word 0\ndlabel jtbl_B\n .word 0\n"
                   ".section .text\nglabel f\n lui $at, %hi(jtbl_B)\n lw $v0, %lo(jtbl_B)($at)\n jr $ra\n nop\nendlabel f\n")
    subprocess.run([AS, "-march=r3000", "-Iinclude", "t.s", "-o", "t.o"], cwd=tmp_path, check=True)
    out = subprocess.run(["mipsel-linux-gnu-objdump", "-drz", "t.o"], cwd=tmp_path, capture_output=True, text=True).stdout
    assert "R_MIPS_HI16\t.rodata" in out and "R_MIPS_LO16\t.rodata" in out and "jtbl_B" not in out.split("<f>:")[1]
    assert "lw\tv0,4(at)" in out            # the second table is 4 bytes into .rodata


# --- target.o against the expected object ---------------------------------------------------------------

def func(name, body):
    return f".globl {name}\n.type {name},@function\n{name}:\n{body}\n.size {name},.-{name}\n"


def assemble(path, text):
    src = path.with_suffix(".s")
    src.write_text(".set noreorder\n.text\n" + text)
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)


BODY = "lui $v0, %hi(sym)\nlw $v0, %lo(sym)($v0)\nnop\njal callee\nnop\naddiu $v0,$v0,1\njr $ra\nnop"


@needs_as
def test_check_target_accepts_the_same_function_at_another_place_in_the_file(tmp_path):
    assemble(tmp_path / "exp.o", func("other", "jr $ra\nnop") + func("f", BODY))
    assemble(tmp_path / "tgt.o", func("f", BODY))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_accepts_the_same_addends(tmp_path):
    body = BODY.replace("%hi(sym)", "%hi(sym+0x18000)").replace("%lo(sym)", "%lo(sym+0x18000)").replace(
        "jal callee", "jal callee+4") + "\n.word sym+4"
    assemble(tmp_path / "exp.o", func("other", "jr $ra\nnop") + func("f", body))
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_reads_the_addend_of_a_hi_lo_pair_with_two_lo_words(tmp_path):
    body = "lui $v0, %hi(sym+8)\nlw $v1, %lo(sym+8)($v0)\nlw $a0, %lo(sym+12)($v0)\njr $ra\nnop"
    assemble(tmp_path / "exp.o", func("f", body))
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    assemble(tmp_path / "tgt.o", func("f", body.replace("sym+12", "sym+16")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_rejects_a_different_instruction_size_or_relocation_site(tmp_path):
    assemble(tmp_path / "exp.o", func("f", BODY))
    cases = {"differs at": BODY.replace("addiu $v0,$v0,1", "addiu $v0,$v0,2"),
             "bytes": BODY + "\nnop",
             "relocations": BODY.replace("jal callee", "jal callee\nnop\nlui $a0, %hi(sym)\nlw $a0, %lo(sym)($a0)").replace(
                 "nop\naddiu", "addiu")}
    for msg, body in cases.items():
        assemble(tmp_path / "tgt.o", func("f", body))
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    assemble(tmp_path / "none.o", func("g", BODY))
    with pytest.raises(permute.PermuteError, match="defines no function f"):
        permute.check_target(tmp_path / "none.o", tmp_path / "exp.o", "f")


@needs_as
@pytest.mark.parametrize("what,old,new", [
    ("register of a %hi word", "lui $v0, %hi(sym)", "lui $v1, %hi(sym)"),
    ("opcode of a %lo word", "lw $v0, %lo(sym)($v0)", "lb $v0, %lo(sym)($v0)"),
    ("base register of a %lo word", "lw $v0, %lo(sym)($v0)", "lw $v0, %lo(sym)($v1)"),
    ("opcode of a jal (j)", "jal callee", "j callee"),
    ("relocation type", "lui $v0, %hi(sym)", "lui $v0, %lo(sym)"),
    ("external symbol of a %hi/%lo pair", "sym)", "other)"),
    ("external symbol of a jal", "jal callee", "jal elsewhere"),
    ("addend of an external %lo word", "%lo(sym)", "%lo(sym+8)"),
    ("addend of an external %hi/%lo pair", "%hi(sym)", "%hi(sym+0x10000)"),
    ("addend of an external jal", "jal callee", "jal callee+4"),
    ("addend of an external data word", "jr $ra", ".word sym\njr $ra"),
])
def test_check_target_compares_the_unrelocated_bits_and_the_relocations(tmp_path, what, old, new):
    assemble(tmp_path / "exp.o", func("f", BODY))
    assemble(tmp_path / "tgt.o", func("f", BODY.replace(old, new)))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_rejects_a_changed_addend_of_a_data_word(tmp_path):
    assemble(tmp_path / "exp.o", func("f", BODY + "\n.word sym"))
    assemble(tmp_path / "tgt.o", func("f", BODY + "\n.word sym+4"))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_accepts_own_rodata_labels_rebased_to_the_section(tmp_path):
    """The intentional rebasing: expected names a jump table (`jtbl`, global, in .rodata), target.o has it local, so
    the relocation is `.rodata + offset`. A reference to a symbol that is not the function's own data still has to match."""
    body = "lui $at, %hi(jtbl)\nlw $v0, %lo(jtbl)($at)\nnop\njr $v0\nnop"
    rodata = ".section .rodata\n.word 0\n.word 0\n.text\n"
    assemble(tmp_path / "exp.o", ".section .rodata\n.word 0\n.globl jtbl\njtbl:\n.word 0\n.text\n" + func("f", body))
    assemble(tmp_path / "tgt.o", rodata.replace(".word 0\n.word 0", ".word 0\njtbl:\n.word 0") + func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    # an overlay's expected object does not define the table (it is in the unit's data file): an undefined `jtbl`
    assemble(tmp_path / "exp_ext.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp_ext.o", "f")
    # the same function pointing at a .data symbol of the expected object is not the same target
    assemble(tmp_path / "tgt2.o", func("f", body.replace("jtbl", "sym")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt2.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_takes_a_jump_inside_the_function_relative_to_its_start(tmp_path):
    """`j .L` is `.text + offset in the whole file`: another place in the file must not matter, another label must."""
    body = "j .Lb\nnop\n.La:\nnop\nj .La\nnop\n.Lb:\njr $ra\nnop"
    assemble(tmp_path / "exp.o", func("other", "jr $ra\nnop\nnop") + func("f", body))
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    assemble(tmp_path / "tgt.o", func("f", body.replace("j .La", "j .Lb")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_takes_data_the_expected_object_defines_in_rodata_as_a_symbol(tmp_path):
    """main's expected object defines `D_80010000` (migrated .rodata) where target.o has it undefined: the same
    symbol, by name; another name or another addend is not."""
    body = "lui $v0, %hi(D_80010000)\nlw $v0, %lo(D_80010000)($v0)\njr $ra\nnop"
    assemble(tmp_path / "exp.o", ".section .rodata\n.word 7\n.globl D_80010000\nD_80010000:\n.word 0\n.text\n" + func("f", body))
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    for other in (body.replace("D_80010000", "D_80010004"), body.replace("D_80010000", "D_80010000+4")):
        assemble(tmp_path / "tgt.o", func("f", other))
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_compares_a_branch_to_a_symbol_outside_the_function(tmp_path):
    body = "beqz $v0, .Lother\nnop\njr $ra\nnop"
    assemble(tmp_path / "exp.o", func("f", body))
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    for other in (body.replace(".Lother", ".Lelse"), body.replace(".Lother", ".Lother+8")):
        assemble(tmp_path / "tgt.o", func("f", other))
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_resolves_a_branch_to_a_global_label_inside_the_function(tmp_path):
    """splat's whole-file assembly keeps a label a jump table names as a global symbol, so a branch to it is a PC16
    relocation there, while target.o (local labels) has the resolved offset and no relocation."""
    body = "beqz $v0, A\nnop\nA:\nnop\nbnez $v0, B\nnop\nB:\njr $ra\nnop"
    assemble(tmp_path / "exp.o", func("other", "jr $ra\nnop") + func("f", body.replace("A:", ".globl A\nA:").replace(
        "B:", ".globl B\nB:")))
    out = subprocess.run(["mipsel-linux-gnu-objdump", "-r", str(tmp_path / "exp.o")], capture_output=True, text=True).stdout
    assert "R_MIPS_PC16" in out                       # what this test is about: the fixture does make a relocation
    assemble(tmp_path / "tgt.o", func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    assemble(tmp_path / "tgt.o", func("f", body.replace("bnez $v0, B", "bnez $v0, A")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_names_a_label_of_another_function_by_its_address(tmp_path):
    """`j` and a branch to a label in a neighbouring function: the whole file has it (`.text` + offset, or resolved with
    no relocation at all), target.o has an undefined `.L80100024`. The address in the name says where it is."""
    body = "j {0}\nnop\nbeqz $v0, {0}\nnop\njr $ra\nnop"
    exp = (func("other", "jr $ra\nnop") + func("func_80100008", body.format(".L80100024"))
           + func("g", "nop\n.L80100024:\nnop\njr $ra\nnop"))
    assemble(tmp_path / "exp.o", exp)
    assemble(tmp_path / "tgt.o", func("func_80100008", body.format(".L80100024")))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")
    for wrong in (".L80100028", ".L80100020", ".L80100024+4"):
        assemble(tmp_path / "tgt.o", func("func_80100008", body.format(wrong)))
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")
    # a name that carries no address cannot be placed
    assemble(tmp_path / "tgt.o", func("func_80100008", body.format("elsewhere")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")


@needs_as
def test_check_target_a_far_branch_keeps_its_addend_and_range(tmp_path):
    """A branch alone (no jump relocation to reject the input first) to a label of the next function: the expected
    object resolved it. Only the branch operand changes: an addend of +4, a destination out of the 16-bit displacement
    (which the immediate would wrap back onto the expected one), an unaligned one."""
    body = "beqz $v0, {0}\nnop\njr $ra\nnop"
    exp = (func("other", "jr $ra\nnop") + func("func_80100008", body.format(".L8010001C"))
           + func("g", "nop\n.L8010001C:\nnop\njr $ra\nnop"))
    assemble(tmp_path / "exp.o", exp)
    assemble(tmp_path / "tgt.o", func("func_80100008", body.format(".L8010001C")))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")
    for wrong, why in ((".L8010001C+4", "disagrees"), (".L8010001C-4", "disagrees"), (".L8014001C", "out of range"),
                       (".L8010001D", "unaligned")):
        assemble(tmp_path / "tgt.o", func("func_80100008", body.format(wrong)))
        with pytest.raises(permute.PermuteError, match=why):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")


@needs_as
def test_check_target_places_a_named_function_by_the_symbol_files(tmp_path):
    """A function with a real name carries no address: `syms` ({name: address}, from the symbol files) gives it, so a
    branch to a label of a neighbouring function resolves as for `func_80100008`. Without `syms` it stays unplaced."""
    body = "j {0}\nnop\nbeqz $v0, {0}\nnop\njr $ra\nnop"
    exp = (func("other", "jr $ra\nnop") + func("Zz_made_up", body.format(".L80100024"))
           + func("g", "nop\n.L80100024:\nnop\njr $ra\nnop"))
    assemble(tmp_path / "exp.o", exp)
    assemble(tmp_path / "tgt.o", func("Zz_made_up", body.format(".L80100024")))
    syms = {"Zz_made_up": 0x80100008}
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "Zz_made_up", syms)
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "Zz_made_up")
    for wrong in (".L80100028", ".L80100020", ".L80100024+4"):
        assemble(tmp_path / "tgt.o", func("Zz_made_up", body.format(wrong)))
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "Zz_made_up", syms)


def test_text_base_and_named_address_take_a_named_function_from_the_symbol_files():
    syms = {"Zz_made_up": 0x80100008, "Zz_next": 0x80100024}
    assert permute.text_base("func_80100008", 8) == 0x80100000                    # a func_ name needs no table
    assert permute.text_base("Zz_made_up", 8) is None                             # a named one does
    assert permute.text_base("Zz_made_up", 8, syms) == 0x80100000
    assert permute.text_base("Zz_other", 8, syms) is None
    assert permute.named_address("func_80100024") == permute.named_address(".L80100024") == 0x80100024
    assert permute.named_address("Zz_next") is None and permute.named_address("Zz_next", syms) == 0x80100024
    assert permute.named_address("Zz_unknown", syms) is None


def test_text_namer_finds_a_named_neighbour_by_its_address_when_the_object_keeps_no_symbol():
    """The expected object has no symbol at `.text` + 0x24 (text_syms is empty); `wanted` names `Zz_next` and the symbol
    files put it at 0x80100024, the function (`Zz_made_up`, 0x80100008, at offset 8 of the object) at 0x80100008."""
    syms = {"Zz_made_up": 0x80100008, "Zz_next": 0x80100024}
    at = permute.text_namer("Zz_made_up", 8, {}, {"Zz_next", "Zz_made_up"}, syms)
    assert at(0x24) == "Zz_next" and at(0x28) is None
    assert permute.text_namer("Zz_made_up", 8, {}, {"Zz_next"})(0x24) is None           # no table: skipped as before
    assert permute.text_namer("Zz_made_up", 8, {0x24: ["Zz_other"]}, {"Zz_next"}, syms)(0x24) == "Zz_other"


def test_branch_word_rejects_an_unaligned_or_out_of_range_displacement_instead_of_wrapping():
    def word(dest):
        return int.from_bytes(permute.branch_word(0x10400000, dest, 0x1000, "x"), "little")
    assert word(0x1000) == 0x10400000
    assert word(0x1000 + 0x1FFFC) == 0x10407FFF            # +0x7FFF words
    assert word(0x1000 - 0x20000) == 0x10408000            # -0x8000 words
    for dest in (0x1000 + 0x20000, 0x1000 - 0x20004, 0x1000 + 0x40000, 0x1002):
        with pytest.raises(permute.PermuteError, match="unaligned or out of range"):
            permute.branch_word(0x10400000, dest, 0x1000, "x")


@needs_as
def test_check_target_a_jump_to_the_functions_own_start_is_not_taken_for_a_symbol_at_text_offset_0(tmp_path):
    """`j f` inside f is (this function, 0); the whole file has another function at `.text` offset 0."""
    body = "j {0}\nnop\njr $ra\nnop"
    exp = func("func_80100000", "jr $ra\nnop") + func("func_80100008", body.format(".Lstart")).replace(
        "func_80100008:\n", "func_80100008:\n.Lstart:\n")
    assemble(tmp_path / "exp.o", exp)
    assemble(tmp_path / "tgt.o", func("func_80100008", body.format(".Lstart")).replace(
        "func_80100008:\n", "func_80100008:\n.Lstart:\n"))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "func_80100008")


TABLES = ("lui $at, %hi({0})\nlw $v0, %lo({0})($at)\nlui $a0, %hi({1})\nlw $v1, %lo({1})($a0)\nnop\njr $v0\nnop")


def two_table_objects(tmp_path, first, second, global_names):
    """(expected, target) objects for a function using two jump tables: the expected object (main-style, the tables are
    global symbols in a `.rodata` that also holds another table before them; or an overlay's, undefined) and target.o
    (the function's own two tables local, at offsets 0 and 8)."""
    body = TABLES.format(first, second)
    if global_names:
        assemble(tmp_path / "exp.o", ".section .rodata\n.word 7\n.word 7\n.globl jtbl_A\njtbl_A:\n.word 0\n.word 0\n"
                 ".globl jtbl_B\njtbl_B:\n.word 0\n.word 0\n.text\n" + func("f", TABLES.format("jtbl_A", "jtbl_B")))
    else:
        assemble(tmp_path / "exp.o", func("f", TABLES.format("jtbl_A", "jtbl_B")))
    assemble(tmp_path / "tgt.o", ".section .rodata\njtbl_A:\n.word 0\n.word 0\njtbl_B:\n.word 0\n.word 0\n.text\n"
             + func("f", body))
    return tmp_path / "tgt.o", tmp_path / "exp.o"


@needs_as
@pytest.mark.parametrize("global_names", [True, False], ids=["main-style", "overlay-style"])
def test_check_target_keeps_two_tables_apart(tmp_path, global_names):
    permute.check_target(*two_table_objects(tmp_path, "jtbl_A", "jtbl_B", global_names), "f")
    # the tables swapped, one table twice, or a table plus an addend: each points at another place
    for first, second in (("jtbl_B", "jtbl_A"), ("jtbl_A", "jtbl_A"), ("jtbl_A", "jtbl_B+4"), ("jtbl_A+4", "jtbl_B")):
        with pytest.raises(permute.PermuteError, match="disagrees"):
            permute.check_target(*two_table_objects(tmp_path, first, second, global_names), "f")


@needs_as
def test_check_target_accepts_an_addend_into_the_functions_own_table(tmp_path):
    body = "lui $at, %hi(jtbl+4)\nlw $v0, %lo(jtbl+4)($at)\nnop\njr $v0\nnop"
    assemble(tmp_path / "exp.o", ".section .rodata\n.word 7\n.globl jtbl\njtbl:\n.word 0\n.word 0\n.text\n" + func("f", body))
    assemble(tmp_path / "tgt.o", ".section .rodata\njtbl:\n.word 0\n.word 0\n.text\n" + func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


@needs_as
def test_check_target_names_an_expected_section_symbol_reference_by_its_label(tmp_path):
    """gas may make the expected object's reference to a local label `.rodata + offset`: named through the labels
    that object defines, so it is still checked against the target's table."""
    body = "lui $at, %hi(loc)\nlw $v0, %lo(loc)($at)\nnop\njr $v0\nnop"
    exp = ".section .rodata\n.word 7\nloc:\n.word 0\n.globl jtbl_X\njtbl_X:\n.word 0\n.text\n"
    assemble(tmp_path / "exp.o", exp + func("f", body))
    assemble(tmp_path / "tgt.o", ".section .rodata\nloc:\n.word 0\n.word 0\n.text\n" + func("f", body))
    permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")
    assemble(tmp_path / "tgt.o", ".section .rodata\nloc:\n.word 0\nother:\n.word 0\n.text\n"
             + func("f", body.replace("loc", "other")))
    with pytest.raises(permute.PermuteError, match="disagrees"):
        permute.check_target(tmp_path / "tgt.o", tmp_path / "exp.o", "f")


# --- the layout ------------------------------------------------------------------------------------------

def test_best_output_is_the_lowest_score(tmp_path):
    assert permute.best_output(tmp_path) is None
    for n in ("output-240-1", "output-40-2", "output-40-3", "output-1000-4", "base.c"):
        (tmp_path / n).mkdir()
    score, path = permute.best_output(tmp_path)
    assert score == 40 and path.name in ("output-40-2", "output-40-3")


def prepare_project(root, monkeypatch, stale_asm_s=True):
    """A made-up project for prepare(): func_1 is C in src/main/game.c; expected/ has its original code; asm/ has a
    leftover splat `.s` (from when it was asm) that names a different symbol."""
    (root / "src/main").mkdir(parents=True)
    (root / "src/main/game.c").write_text("void func_1(void) {\n}\n")
    expected_tree(root, "main/game", "nonmatching func_1, 0x8\n\nglabel func_1\n    jr $ra\n     nop\nendlabel func_1\n")
    if stale_asm_s:
        folder = root / "asm/us/main/nonmatchings/game"
        folder.mkdir(parents=True)
        (folder / "func_1.s").write_text("glabel func_1\n    lui $at, %hi(D_STALE)\nendlabel func_1\n")
    unit = {"name": "main/game", "base": "build/us/main/src/main/game.c.o",
            "target": "expected/us/main/src/main/game.c.o", "source": "src/main/game.c"}
    calls = {}
    monkeypatch.setattr(permute.diff, "resolve", lambda r, f, u=None: unit)
    monkeypatch.setattr(permute, "splat_input_paths", lambda link, version="us": [])
    monkeypatch.setattr(permute.symfile, "for_unit",
                        lambda link, version="us": {"Zz_fn": (0x80100008, True), "Zz_data": (0x80100100, False)}
                        if link == "main" else {})

    def fake_import(r, workdir, settings, c_file, target_src):
        calls.update(workdir=workdir, settings=settings, c_file=c_file, target_src=target_src)
        d = Path(workdir) / "nonmatchings" / "func_1"
        d.mkdir(parents=True)
        # what import.py's create_write_settings_toml writes: the name, the type and the weights as comments
        (d / "settings.toml").write_text('func_name = "func_1"\ncompiler_type = "gcc"\n\n[weight_overrides]\n'
                                         '# perm_randomize_function_type = 5\n')
        return d

    monkeypatch.setattr(permute, "run_import", fake_import)
    monkeypatch.setattr(permute, "check_target", lambda *a: calls.update(checked=a))
    return unit, calls


def test_prepare_lays_out_the_directory(tmp_path, monkeypatch):
    """prepare() on a made-up project: the files it writes, what it hands to import.py and the refusal order."""
    root = tmp_path
    unit, calls = prepare_project(root, monkeypatch)
    got_unit, d = permute.prepare(root, "func_1")
    work = root / "build/us/permute/func_1"
    assert got_unit is unit and d == work / "nonmatchings" / "func_1"
    assert calls["workdir"] == work and calls["c_file"] == root / "src/main/game.c"
    assert calls["target_src"] == work / "target-src.s"
    assert (work / "prelude.inc").read_text() == permute.PRELUDE
    s = toml.loads((work / "permuter_settings.toml").read_text())
    assert "-G32" in s["compiler_command"] and s["asm_prelude_file"] == str(work / "prelude.inc")
    assert calls["checked"] == (d / "target.o", root / unit["target"], "func_1", {"Zz_fn": 0x80100008})


@pytest.mark.parametrize("type_passes", [False, True])
def test_prepare_turns_the_type_rewriting_passes_off(tmp_path, monkeypatch, type_passes):
    """m7-permtune1: the settings.toml the permuter reads (the function folder's, not permuter_settings.toml) sets
    perm_randomize_function_type and perm_randomize_external_type to 0, the passes behind every refused hit; the opt-in
    `type_passes` keeps the permuter's defaults. Its other keys stay."""
    unit, calls = prepare_project(tmp_path, monkeypatch)
    _, d = permute.prepare(tmp_path, "func_1", type_passes=type_passes)
    s = toml.loads((d / "settings.toml").read_text())
    assert s["func_name"] == "func_1" and s["compiler_type"] == "gcc"
    want = {} if type_passes else {"perm_randomize_function_type": 0, "perm_randomize_external_type": 0}
    assert s.get("weight_overrides", {}) == want
    # the names are the pinned permuter's own pass names (a typo would be ignored by its merge, silently)
    defaults = toml.loads((ROOT / "tools/decomp-permuter/default_weights.toml").read_text())
    assert all(name in defaults["base"] for name in permute.TYPE_PASSES)


@pytest.mark.parametrize("options,want", [([], False), (["--type-passes"], True)])
def test_type_passes_option_reaches_prepare(monkeypatch, options, want):
    seen = []
    monkeypatch.setattr(permute.os, "nice", lambda n: 0)
    monkeypatch.setattr(permute, "build_missing", lambda *a, **kw: None)

    def prepare(*a, **kw):
        seen.append(kw.get("type_passes"))
        raise permute.PermuteError("stop after prepare")

    monkeypatch.setattr(permute, "prepare", prepare)
    assert permute.main(["func", "--prepare", *options]) == 2
    assert seen == [want]


def test_prepare_with_a_relative_workdir(tmp_path, monkeypatch):
    """Finding 5 (permsweep1 review): a relative `workdir` is resolved once. import.py runs with the folder as its cwd, so every path handed to it
    must be absolute (a relative settings path would name rel/w/rel/w/permuter_settings.toml)."""
    root = tmp_path / "proj"
    unit, calls = prepare_project(root, monkeypatch)
    monkeypatch.chdir(tmp_path)
    _, d = permute.prepare(root, "func_1", workdir="rel/w")
    work = tmp_path / "rel/w"
    assert calls["workdir"] == work and d == work / "nonmatchings" / "func_1"
    for key in ("settings", "target_src"):
        assert Path(calls[key]).is_absolute()
        assert (Path(calls["workdir"]) / calls[key]).is_file()      # as import.py, with cwd=workdir, opens it
    assert toml.loads((work / "permuter_settings.toml").read_text())["asm_prelude_file"] == str(work / "prelude.inc")


def test_prepare_takes_the_target_from_expected_not_from_a_stale_asm_s(tmp_path, monkeypatch):
    """A function that is C has a leftover `.s` in asm/ (splat no longer rewrites it): the target is the expected
    object's code, never that file."""
    prepare_project(tmp_path, monkeypatch)
    permute.prepare(tmp_path, "func_1")
    src = (tmp_path / "build/us/permute/func_1/target-src.s").read_text()
    assert "D_STALE" not in src
    assert src == ".section .text\nnonmatching func_1, 0x8\n\nglabel func_1\n    jr $ra\n     nop\nendlabel func_1\n"


def test_prepare_needs_no_asm_s_at_all(tmp_path, monkeypatch):
    prepare_project(tmp_path, monkeypatch, stale_asm_s=False)
    permute.prepare(tmp_path, "func_1")
    assert (tmp_path / "build/us/permute/func_1/target-src.s").is_file()


def test_prepare_without_expected_names_make_expected_before_writing_anything(tmp_path, monkeypatch):
    prepare_project(tmp_path, monkeypatch)
    shutil.rmtree(tmp_path / "expected")
    with pytest.raises(permute.PermuteError, match="make expected"):
        permute.prepare(tmp_path, "func_1")
    assert not (tmp_path / "build").exists()


def test_prepare_refuses_an_asm_function_before_writing_anything(tmp_path, monkeypatch):
    (tmp_path / "src").mkdir()
    (tmp_path / "src/x.c").write_text(f'INCLUDE_ASM("{FOLDER}", func_1);\n')
    unit = {"name": "main/game", "base": "b", "target": "t", "source": "src/x.c"}
    monkeypatch.setattr(permute.diff, "resolve", lambda r, f, u=None: unit)
    with pytest.raises(permute.PermuteError, match="nothing to permute"):
        permute.prepare(tmp_path, "func_1")
    assert not (tmp_path / "build").exists()


# --- the real game (skipped without build/, expected/, asm/) ---------------------------------------------

REAL = [ROOT / "objdiff.json", ROOT / "expected/us/main/src/main/stage_sounds.c.o",
        ROOT / "expected/split/main/asm/stage_sounds.s",
        ROOT / "bin/gcc-2.7.2-psx/cc1", ROOT / ".venv/bin/python", ROOT / "tools/decomp-permuter/permuter.py"]
needs_game = pytest.mark.skipif(not all(p.exists() for p in REAL) or shutil.which(AS) is None,
                                reason="needs the built game (make, make expected)")


def prepare_real(func, workdir):
    """permute.prepare on the real game; a stale `expected/` (any edit of a symbols file or splat yaml makes it so) is
    a failure that says what to do, not an obscure PermuteError."""
    try:
        return permute.prepare(ROOT, func, workdir=workdir)
    except permute.PermuteError as e:
        if "older than" in str(e):
            pytest.fail(f"expected/ is stale ({e}): run `make expected`, then rerun this test", pytrace=False)
        raise


@needs_game
def test_real_matching_function_starts_at_score_zero(tmp_path):
    """Stage_set_city_hall_return_entry_sound_id (main, -G32, a `switch` with a jump table) is C and matches: the permuter's own starting score
    must be 0. That is the check of compile.sh and target.o together. Runs in a directory of its own (tmp_path), never
    in build/us/permute/, where the user's results are."""
    work = tmp_path / "Stage_set_city_hall_return_entry_sound_id"
    unit, d = prepare_real("Stage_set_city_hall_return_entry_sound_id", workdir=work)
    assert unit["name"] == "main/stage_sounds" and d.parent.parent == work
    r = subprocess.run([sys.executable, str(ROOT / "tools/decomp-permuter/permuter.py"), str(d), "--debug"],
                       cwd=work, capture_output=True, text=True)
    assert "base score = 0" in r.stdout, r.stdout + r.stderr


# --- linked preflight on synthetic functions -----------------------------------------------------------

@needs_as
def test_stack_frame_mismatch_scores_nonzero_with_linked_preflight(tmp_path, monkeypatch):
    source = tmp_path / "base.c"
    source.write_text("void frame(void) {}\n")
    unit = {"name": "main/test", "source": str(source)}
    template = "addiu $sp,$sp,-{0}\nsw $ra,{1}($sp)\nlw $ra,{1}($sp)\njr $ra\naddiu $sp,$sp,{0}"
    target, built = tmp_path / "target.o", tmp_path / "built.o"
    assemble(target, func("frame", template.format(16, 12)))
    assemble(built, func("frame", template.format(24, 20)))
    # Supply the assembled candidate to the real scorer. Only the frame size and stack offsets differ.
    (tmp_path / "compile.sh").write_text(f'cp {shlex.quote(str(built))} "$3"\n')
    (tmp_path / "settings.toml").write_text(toml.dumps({"func_name": "frame", "objdump_command": permute.OBJDUMP}))
    elf = tmp_path / "linked.elf"
    subprocess.run(["mipsel-linux-gnu-ld", "-e", "frame", "-o", elf, built], check=True)
    monkeypatch.setattr(permute.diff, "check_objects", lambda *args, **kwargs: (built, target))
    monkeypatch.setattr(permute.diff, "diff_elf", lambda *args, **kwargs: (elf, {}, False))

    linked_mismatch = (
        "full-unit linked 4 differing lines (score 26); "
        "single-function linked 4 differing lines (score 26)"
    )
    assert permute.check_start(ROOT, unit, "frame", tmp_path) == f"frame: imported start score 26; {linked_mismatch}"
    with pytest.raises(permute.PermuteError) as error:
        permute.check_start(ROOT, unit, "frame", tmp_path, ())
    assert str(error.value) == f"frame: imported start score 0; {linked_mismatch}; refusing to search"


def mock_zero_start(tmp_path, monkeypatch, *, full_score, single_score):
    source = tmp_path / "test.c"
    unit = {"name": "main/test", "source": str(source)}
    source.write_text(
        '#ifdef NON_MATCHING\nvoid func(void) {}\n#else\nINCLUDE_ASM("test", func);\n#endif\n'
        '#ifdef NON_MATCHING\nvoid other(void) {}\n#else\nINCLUDE_ASM("test", other);\n#endif\n'
    )
    run = subprocess.run

    def score_start(command, **kwargs):
        if Path(command[1]).name == "permuter.py":
            return subprocess.CompletedProcess(command, 0, "[func] base score = 0\n", "")
        return run(command, **kwargs)

    monkeypatch.setattr(permute.subprocess, "run", score_start)
    monkeypatch.setattr(permute, "build_missing", lambda *args, **kwargs: None)     # main() on the real root
    monkeypatch.setattr(permute.diff, "check_objects", lambda *args, **kwargs: (None, "target.o"))
    monkeypatch.setattr(permute.diff, "diff_elf", lambda *args, **kwargs: ("linked.elf", {}, False))
    monkeypatch.setattr(permute.diff, "compile_at_g", lambda *args, **kwargs: None)
    monkeypatch.setattr(permute.m2ctx, "unit_compiler", lambda *args, **kwargs: {"g": 0})

    def compile_single(root, source, comp, g, out, extra):
        assert source.read_text().startswith("#if 1\nvoid func")
        assert '#ifdef NON_MATCHING\nvoid other' in source.read_text()
        assert "-DNON_MATCHING" not in extra

    def linked_diff(root, func, base, target, **kwargs):
        score = single_score if base.name == "single-function.o" else full_score
        return score, int(score != 0), "", None

    monkeypatch.setattr(permute.gprobe, "compile_c", compile_single)
    monkeypatch.setattr(permute.diff, "diff_function", linked_diff)
    return unit


@pytest.mark.parametrize("options", [[], ["--prepare"]])
def test_local_zero_start_already_matches_with_normal_unit_placement(tmp_path, monkeypatch, capsys, options):
    unit = mock_zero_start(tmp_path, monkeypatch, full_score=5, single_score=0)
    monkeypatch.setattr(permute, "prepare", lambda *args, **kw: (unit, tmp_path))
    monkeypatch.setattr(permute, "run_permuter", lambda *args: pytest.fail("search was started"))
    assert permute.main(["func", *options]) == 2
    error = capsys.readouterr().err
    assert "imported start score 0; full-unit linked 1 differing line (score 5); single-function linked MATCH" in error
    assert "start already matches linked in the normal unit; search is pointless, the form is the problem" in error
    assert "refusing to search" not in error


def test_zero_start_refuses_single_function_mismatch_even_if_full_unit_matches(tmp_path, monkeypatch):
    unit = mock_zero_start(tmp_path, monkeypatch, full_score=0, single_score=5)
    with pytest.raises(permute.PermuteError, match=(
        r"imported start score 0; full-unit linked MATCH; single-function linked "
        r"1 differing line \(score 5\); refusing to search"
    )):
        permute.check_start(tmp_path, unit, "func", tmp_path)


# --- additional game integration coverage --------------------------------------------------------------

@needs_game
@pytest.mark.parametrize("func", ["Logo_movie_step", "Logo_cd_sync_cb"])
def test_real_logo_function_prepares_whatever_asm_holds(tmp_path, func):
    """LOGO functions that are C (their asm/ `.s` is a leftover from before their symbols were sized): the target
    comes from `make expected`, and prepare()'s own target.o-vs-expected check passes."""
    if not (ROOT / "expected/us/logo/src/logo/main.c.o").is_file():
        pytest.skip("needs make expected for LOGO")
    unit, d = prepare_real(func, workdir=tmp_path / func)
    assert unit["name"] == "logo/main" and (d / "target.o").is_file()


@needs_game
def test_real_asm_function_is_refused(capsys, monkeypatch, tmp_path):
    # m7-harden4 row 4: any INCLUDE_ASM name, named functions too (game.c has no `func_` left, so the old `func_` pattern
    # skipped). A live INCLUDE_ASM is one outside a FUNCTIONAL function's `#ifdef NON_MATCHING` group (that C is imported as C);
    # main's game.c first, then any other unit. When none is left (every function is C), a real FUNCTIONAL function of game.c
    # stands in: its real unit is resolved, and the source read is a copy with its INCLUDE_ASM line made live.
    found = guarded = None
    for path in [ROOT / "src/main/game.c"] + sorted(p for p in (ROOT / "src").rglob("*.c") if p != ROOT / "src/main/game.c"):
        text = path.read_text(errors="replace")
        for m in re.finditer(r'^(INCLUDE_ASM\("[^"]+", (\w+)\);)', text, re.M):
            live = any(not f[2] for f in permute.decompile.find_include_asm(text, m.group(2)))
            if live and found is None:
                found = m.group(2)
            if not live and guarded is None:
                guarded = (path, m.group(2), m.group(1))
        if found:
            break
    if found is None:
        if guarded is None:
            pytest.skip("no INCLUDE_ASM in src/ at all")
        path, found, line = guarded
        copy = tmp_path / path.name
        copy.write_text(path.read_text(errors="replace") + "\n" + line + "\n")
        real_resolve = permute.diff.resolve
        monkeypatch.setattr(permute.diff, "resolve",
                            lambda root, func, unit=None: dict(real_resolve(root, func, unit), source=str(copy)))
    # `--prepare` and a fail-fast `run_permuter`: were the refusal to stop firing, this cannot start a real search
    def no_search(*a, **k):
        raise AssertionError("the permuter would have been run: the refusal did not fire")
    monkeypatch.setattr(permute, "run_permuter", no_search)
    assert permute.main([found, "--prepare"]) == 2
    assert f"{found} is still INCLUDE_ASM" in capsys.readouterr().err


# --- stopping the permuter and its workers --------------------------------------------------------------

FAKE_PERMUTER = '''
import os, signal, sys, time
mode = os.environ["FAKE_MODE"]
pids = [str(os.getpid())]
armed, arm = os.pipe()                                  # one byte from each worker, once it has set its signal
for child in mode.split(",")[1:]:                       # "ignore": a worker that survives SIGINT; "exit": one that stops
    pid = os.fork()
    if pid == 0:
        if child == "ignore":
            signal.signal(signal.SIGINT, signal.SIG_IGN)
        else:
            signal.signal(signal.SIGINT, signal.SIG_DFL)
        os.write(arm, b"x")
        while True:
            time.sleep(0.05)
    pids.append(str(pid))
for _ in pids[1:]:
    os.read(armed, 1)
if mode.startswith("slow"):                             # a cooperative parent whose cleanup takes 0.5 s; counts its SIGINTs
    def cleanup(*a):
        open(os.environ["FAKE_SIGS"], "a").write("x")
        time.sleep(0.5)
        open(os.environ["FAKE_DONE"], "w").write("done")
        sys.exit(0)
    signal.signal(signal.SIGINT, cleanup)
elif mode.startswith("parent-ignore"):
    signal.signal(signal.SIGINT, signal.SIG_IGN)
else:
    signal.signal(signal.SIGINT, lambda *a: sys.exit(0))  # the real permuter's parent shuts down on SIGINT
with open(os.environ["FAKE_PIDS"] + ".new", "w") as f:  # everything is up and armed: the word "ready", by rename
    f.write(" ".join(pids))
os.rename(os.environ["FAKE_PIDS"] + ".new", os.environ["FAKE_PIDS"])
while True:
    time.sleep(0.05)
'''


# the guard is a process with a clock of its own (its backstop deadline): it gets the ready clock too, the rest is the real script
READY_GUARD = """import os, sys
sys.path[:0] = [{tools!r}, {tests!r}]
import permute_guard, ready_clock
permute_guard.time = ready_clock.ReadyClock(ready_clock.published(os.environ["FAKE_PIDS"]))
sys.exit(permute_guard.main())
"""


def pid_alive(pid):
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
    except (FileNotFoundError, ProcessLookupError):
        return False


@pytest.fixture
def fake_permuter(tmp_path, monkeypatch):
    script = tmp_path / permute.PERMUTER_DIR / "permuter.py"
    script.parent.mkdir(parents=True)
    script.write_text(FAKE_PERMUTER)
    (tmp_path / "work" / "nonmatchings" / "f").mkdir(parents=True)
    pidfile = tmp_path / "pids"
    monkeypatch.setenv("FAKE_PIDS", str(pidfile))
    guard = tmp_path / "guard" / "permute_guard.py"
    guard.parent.mkdir()
    guard.write_text(READY_GUARD.format(tools=str(ROOT / "tools"), tests=str(ROOT / "tests")))
    permute.permuter_args([])                   # warm the options cache: it runs a subprocess, whose wait is patched below
    real_wait = subprocess.Popen.wait

    def run(mode, ctrl_c=False, **kw):
        """`run_permuter` whose first wait (the run) begins when the fake says ready; with `ctrl_c` it is then interrupted like a Ctrl-C."""
        monkeypatch.setenv("FAKE_MODE", mode)
        calls = []

        def wait(self, timeout=None):
            if not calls:
                calls.append(1)
                try:
                    ready_clock.wait_ready(pidfile.exists)
                except AssertionError:
                    os.killpg(self.pid, signal.SIGKILL)
                    raise
                if ctrl_c:
                    raise KeyboardInterrupt
            return real_wait(self, timeout)
        monkeypatch.setattr(permute, "__file__", str(guard.with_name("permute.py")))
        monkeypatch.setattr(subprocess.Popen, "wait", wait)
        try:
            rc = permute.run_permuter(tmp_path, tmp_path / "work" / "nonmatchings" / "f", [], **kw)
        finally:
            pids = [int(p) for p in pidfile.read_text().split()] if pidfile.exists() else []
            leftover = [p for p in pids if pid_alive(p)]
            for p in leftover:                      # clean up on failure
                try:
                    os.kill(p, signal.SIGKILL)
                except ProcessLookupError:
                    pass
        return rc, pids, leftover
    return run


@pytest.mark.parametrize("mode, rc", [
    ("plain,exit,exit", 0),                     # everything stops on SIGINT: success
    ("plain,ignore,exit", 2),                   # a worker survives SIGINT: killed, not a success
    ("parent-ignore,exit", 2),                  # the parent survives SIGINT: killed
])
def test_time_limit_stops_every_process_of_the_permuter(fake_permuter, capfd, mode, rc):
    got, pids, leftover = fake_permuter(mode, seconds=1, grace=1 if rc else 30)
    assert len(pids) == len(mode.split(","))
    assert leftover == []                       # the parent and every worker are gone, not only the parent
    assert got == rc
    err = capfd.readouterr().err
    assert ("did not stop on SIGINT" in err) == (rc == 2)


def test_ctrl_c_to_the_wrapper_stops_the_whole_group(fake_permuter):
    got, pids, leftover = fake_permuter("plain,exit,exit", ctrl_c=True, grace=30)
    assert (got, leftover) == (0, [])


@pytest.mark.parametrize("mode", ["plain,exit,exit", "plain,ignore,exit", "parent-ignore,exit"])
def test_killing_the_wrapper_stops_the_permuter_and_its_workers(fake_permuter, tmp_path, monkeypatch, mode):
    """The permuter has its own session, so a wrapper that dies without cleaning up (SIGKILL) must not leave it, or
    a worker that outlives its parent or ignores SIGINT, running with no time limit."""
    pidfile = tmp_path / "pids"
    monkeypatch.setenv("FAKE_MODE", mode)
    monkeypatch.setenv("FAKE_PIDS", str(pidfile))
    code = ("import sys; sys.path.insert(0, %r); import permute; from pathlib import Path; "
            "permute.run_permuter(Path(%r), Path(%r), [], grace=1)"
            % (str(ROOT / "tools"), str(tmp_path), str(tmp_path / "work" / "nonmatchings" / "f")))
    wrapper = subprocess.Popen([sys.executable, "-c", code])
    n = len(mode.split(","))
    pids = []
    try:
        ready_clock.wait_ready(pidfile.exists)
        pids = pidfile.read_text().split()
        assert len(pids) == n
        wrapper.kill()
        wrapper.wait()
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline and any(pid_alive(int(p)) for p in pids):
            time.sleep(0.1)
        assert [p for p in pids if pid_alive(int(p))] == []
    finally:
        for p in pids:
            try:
                os.kill(int(p), signal.SIGKILL)
            except ProcessLookupError:
                pass
        wrapper.kill()


def run_guard(wrapper_pid, *cmd, seconds=0, grace=1, **kw):
    return subprocess.run([sys.executable, str(ROOT / "tools" / "permute_guard.py"), str(wrapper_pid), str(seconds),
                           str(grace), "--", *cmd], start_new_session=True, timeout=ready_clock.GUARD, **kw)


def test_guard_starts_nothing_when_the_wrapper_is_already_gone(tmp_path):
    """The already-reparented path, without needing a real race: the pid it is told is not its parent."""
    marker = tmp_path / "started"
    done = run_guard(os.getpid() + 1, sys.executable, "-c", f"open({str(marker)!r}, 'w').write('x')")
    assert done.returncode == 3 and not marker.exists()


def test_guard_runs_the_command_when_the_wrapper_is_its_parent(tmp_path):
    marker = tmp_path / "started"
    code = ("import os, subprocess, sys; sys.exit(subprocess.Popen([sys.executable, %r, str(os.getpid()), '0', '1', '--', "
            "sys.executable, '-c', %r], start_new_session=True).wait())"
            % (str(ROOT / "tools" / "permute_guard.py"), f"open({str(marker)!r}, 'w').write('x')"))
    done = subprocess.run([sys.executable, "-c", code], timeout=ready_clock.GUARD, capture_output=True, text=True)
    assert done.returncode == 0 and marker.read_text() == "x", done.stderr


def test_guard_refuses_to_signal_a_group_it_does_not_lead(tmp_path):
    marker = tmp_path / "started"
    # no new session: the guard shares this test process's group, so it must not signal it (nor start anything)
    done = subprocess.run([sys.executable, str(ROOT / "tools" / "permute_guard.py"), str(os.getpid()), "0", "1", "--",
                           sys.executable, "-c", f"open({str(marker)!r}, 'w').write('x')"],
                          timeout=ready_clock.GUARD, capture_output=True, text=True)
    assert done.returncode != 0 and "not a process group leader" in done.stderr and not marker.exists()


@pytest.mark.parametrize("how", ["time", "ctrl-c"])
def test_a_slow_cooperative_shutdown_gets_exactly_one_sigint(fake_permuter, tmp_path, monkeypatch, how):
    """The group is sent one SIGINT per shutdown (by the guard); a second one in the middle of the permuter's own
    cleanup would interrupt it. The fake parent needs 0.5 s to clean up, then leaves a marker."""
    sigs, done = tmp_path / "sigs", tmp_path / "done"
    monkeypatch.setenv("FAKE_SIGS", str(sigs))
    monkeypatch.setenv("FAKE_DONE", str(done))
    kw = {"ctrl_c": True} if how == "ctrl-c" else {"seconds": 1}
    got, pids, leftover = fake_permuter("slow,exit", grace=30, **kw)
    assert leftover == []
    assert done.read_text() == "done"            # its cleanup ran to the end
    assert sigs.read_text() == "x"               # and the permuter was interrupted once
    assert got == 0
