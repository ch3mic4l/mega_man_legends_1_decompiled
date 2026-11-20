"""tools/gprobe.py, the -G tripwire: the compare logic (an identical pair passes; a code difference, a relocation
difference and a data-symbol section move each fail; an acknowledged finding passes), the report and the real
pipeline at -G32 against -G64. Objects are tiny ones assembled or compiled here from source written in the test;
nothing needs game data."""
import io
import shutil
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import diff  # noqa: E402
import gprobe  # noqa: E402

AS = "mipsel-linux-gnu-as"
needs_as = pytest.mark.skipif(shutil.which(AS) is None or shutil.which("mipsel-linux-gnu-objdump") is None,
                              reason="needs the mipsel binutils")
needs_pipeline = pytest.mark.skipif(
    not all((ROOT / p).exists() for p in ("bin/gcc-2.7.2-psx/cc1", "tools/maspsx/maspsx.py", ".venv/bin/python"))
    or shutil.which(configure.CPP) is None or shutil.which(AS) is None,
    reason="needs cc1 (make tools), the maspsx submodule, the venv and the mipsel binutils")


def asm_object(path, code="addiu $v0,$zero,1", call="g", data_section=".data", data_size=40, extra=""):
    """An object with function `f` (`code`, then a call to `call`) and a `data_size`-byte data symbol `tbl`
    in `data_section`, sized like splat's/gcc's output; `extra` is more assembly appended (unnamed data)."""
    src = Path(path).with_suffix(".s")
    src.write_text(f"""
.set noreorder
.text
.globl f
.type f,@function
f:
    {code}
    jal {call}
    nop
    jr $ra
    nop
.size f,.-f
.section {data_section}
.globl tbl
.type tbl,@object
tbl:
    .space {data_size}
.size tbl,{data_size}
{extra}
""")
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)
    return path


def cmp_all(a, b, funcs=("f",), unit="main/game"):
    return gprobe.compare(a, b, list(funcs), "-G32", "-G64", unit)


def cmp(a, b, funcs=("f",)):
    """What the tripwire would print with nothing acknowledged: (kind, name, detail) triples."""
    loud, _ = gprobe.split_findings(cmp_all(a, b, funcs), {})
    return [(f.kind, f.name, f.detail) for f in loud]


@needs_as
def test_identical_objects_agree(tmp_path):
    a, b = asm_object(tmp_path / "a.o"), asm_object(tmp_path / "b.o")
    assert cmp(a, b) == []


@needs_as
def test_code_difference_fails(tmp_path):
    a = asm_object(tmp_path / "a.o")
    b = asm_object(tmp_path / "b.o", code="addiu $v0,$zero,2")
    (kind, name, detail), = cmp(a, b)
    assert (kind, name) == ("function", "f")
    assert "code differs (1 of 5 words)" in detail and "relocations" not in detail


@needs_as
def test_relocation_difference_fails_with_identical_bytes(tmp_path):
    a = asm_object(tmp_path / "a.o", call="g")
    b = asm_object(tmp_path / "b.o", call="h")
    (kind, name, detail), = cmp(a, b)
    assert (kind, name) == ("function", "f")
    assert "relocations differ" in detail and "code differs" not in detail


@needs_as
def test_data_symbol_section_move_fails_even_with_identical_code(tmp_path):
    a = asm_object(tmp_path / "a.o", data_section=".data")
    b = asm_object(tmp_path / "b.o", data_section=".sdata")
    (kind, name, detail), = cmp(a, b)
    assert (kind, name) == ("symbol", "tbl")
    assert ".data at -G32, .sdata at -G64" in detail and "(40 bytes)" in detail


@needs_as
def test_data_symbol_size_change_fails(tmp_path):
    a = asm_object(tmp_path / "a.o", data_size=40)
    b = asm_object(tmp_path / "b.o", data_size=44)
    (kind, name, detail), = cmp(a, b)
    assert (kind, name) == ("symbol", "tbl") and "size 40 at -G32, 44 at -G64" in detail


@needs_as
def test_only_named_functions_are_compared(tmp_path):
    """An INCLUDE_ASM'd or NON_MATCHING function is not in the list, so its differences do not count."""
    a = asm_object(tmp_path / "a.o")
    b = asm_object(tmp_path / "b.o", code="addiu $v0,$zero,2")
    assert cmp(a, b, funcs=()) == []


@needs_as
def test_function_missing_from_one_side_fails(tmp_path):
    a = asm_object(tmp_path / "a.o")
    (kind, name, detail), = cmp(a, a, funcs=("nope",))
    assert (kind, name) == ("function", "nope") and "not defined" in detail


@needs_as
def test_acknowledged_finding_passes(tmp_path):
    a = asm_object(tmp_path / "a.o", data_section=".data")
    b = asm_object(tmp_path / "b.o", data_section=".sdata", code="addiu $v0,$zero,2")
    findings = cmp_all(a, b)
    assert {f.name for f in findings} == {"f", "tbl", "main/game:.data", "main/game:.sdata"}
    acked = gprobe.acknowledgements({gprobe.ACK_KEY: [{"name": "tbl", "note": "settled: 40 bytes bounded, G < 40"}]})
    loud, quiet = gprobe.split_findings(findings, acked)
    # the section lines were only hidden by the symbol line: with it acknowledged they stand
    assert [f.name for f in loud] == ["f", "main/game:.data", "main/game:.sdata"] and [f.name for f in quiet] == ["tbl"]
    loud, quiet = gprobe.split_findings(findings, gprobe.acknowledgements({gprobe.ACK_KEY: [
        {"name": n, "note": "x"} for n in ("tbl", "f", "main/game:.data", "main/game:.sdata")]}))
    assert loud == [] and len(quiet) == 4


@needs_as
def test_symbol_move_is_one_line_not_three(tmp_path):
    a = asm_object(tmp_path / "a.o", data_section=".data")
    b = asm_object(tmp_path / "b.o", data_section=".sdata")
    assert len(cmp_all(a, b)) == 3 and [k for k, _, _ in cmp(a, b)] == ["symbol"]


@needs_as
def test_unnamed_data_that_changes_section_size_fails(tmp_path):
    """A string literal (no symbol of its own once assembled) present in .rodata at one -G and not the other."""
    a = asm_object(tmp_path / "a.o", extra='.section .rodata\n.asciiz "abcdefghijklmnopqrstuvwxyz"')
    b = asm_object(tmp_path / "b.o")
    (kind, name, detail), = cmp(a, b)
    assert (kind, name) == ("section", "main/game:.rodata") and "size 27 at -G32, 0 at -G64" in detail
    # ...and it is acknowledged by that name
    loud, quiet = gprobe.split_findings(cmp_all(a, b), gprobe.acknowledgements(
        {gprobe.ACK_KEY: [{"name": "main/game:.rodata", "note": "x"}]}))
    assert loud == [] and len(quiet) == 1


@needs_as
def test_data_contents_and_relocations_are_compared(tmp_path):
    a = asm_object(tmp_path / "a.o", extra=".section .data\n.word 1\n.word g")
    b = asm_object(tmp_path / "b.o", extra=".section .data\n.word 2\n.word g")
    c = asm_object(tmp_path / "c.o", extra=".section .data\n.word 1\n.word h")
    (_, name, detail), = cmp(a, b)
    assert name == "main/game:.data" and "contents differ" in detail and "relocations" not in detail
    (_, name, detail), = cmp(a, c)
    assert name == "main/game:.data" and "relocations differ (2 entries)" in detail and "contents" not in detail
    assert cmp(a, a) == []


@pytest.mark.parametrize("entry", [{"name": "f"}, {"name": "f", "note": "  "}, {"note": "no name"}, "f"])
def test_acknowledgement_needs_name_and_note(entry):
    with pytest.raises(gprobe.ProbeError, match="name.*note"):
        gprobe.acknowledgements({gprobe.ACK_KEY: [entry]})


def test_no_acknowledgements_is_fine():
    assert gprobe.acknowledgements({}) == {}
    assert gprobe.acknowledgements({gprobe.ACK_KEY: None}) == {}
    assert gprobe.acknowledgements({gprobe.ACK_KEY: []}) == {}


def test_report_silent_on_agreement_and_one_line_per_difference():
    out = io.StringIO()
    assert gprobe.report([], 0, 5, 2, 32, False, out) == gprobe.OK and out.getvalue() == ""
    assert gprobe.report([], 1, 5, 2, 32, True, out) == gprobe.OK
    assert out.getvalue().count("\n") == 1 and "5 main C function(s)" in out.getvalue() and "1 acknowledged" in out.getvalue()
    out = io.StringIO()
    bad = [("main/game", "symbol", "tbl", ".data at -G32, .sdata at -G64"),
           ("main/game", "function", "func_X", "code differs (1 of 4 words)"),
           ("main/game", "section", "main/game:.sdata", "size 4 at -G32, 44 at -G64")]
    assert gprobe.report(bad, 0, 5, 2, 32, True, out) == gprobe.DIFFERENT
    lines = out.getvalue().splitlines()
    assert len(lines) == 4 and all("docs/compiler.md" in ln for ln in lines[:3])
    assert "symbol tbl (main/game)" in lines[0] and "function func_X (main/game)" in lines[1]
    assert lines[2].startswith("gprobe: section main/game:.sdata: size 4")
    assert "g_probe_acknowledged" in lines[3]


def test_a_file_with_its_own_g_is_not_probed_and_the_summary_names_it():
    if not (ROOT / "objdiff.json").is_file():
        pytest.skip("objdiff.json is generated by `make`")
    fixed = []
    units = gprobe.probe_units(ROOT, "us", fixed)
    names = {u[0] for u in units}
    assert "main/game_80017618" not in names and "main/game_800155A4" not in names and "main/game" in names
    own_g = sorted(Path(f).stem for f, v in yaml.safe_load((ROOT / "config" / "compilers.yaml").read_text())
                   ["units"]["main"]["files"].items() if "g" in v)
    assert own_g and sorted(fixed) == own_g and "game_80017618" in fixed
    out = io.StringIO()
    assert gprobe.report([], 0, 5, 12, 32, True, out, fixed) == gprobe.OK
    assert f"{len(fixed)} file(s) with their own -G not probed: {', '.join(fixed)}" in out.getvalue()


def test_probe_path_mirrors_the_build_path():
    assert configure.probe_path("build/us/main/src/main/game.c.o", "us") == "build/us/gprobe/main/src/main/game.c.o"
    with pytest.raises(ValueError):
        configure.probe_path("expected/us/x.o", "us")


def test_config_marks_main_only_and_pins_the_d1_acknowledgements():
    compilers = configure.load_yaml("config/compilers.yaml")
    main = configure.unit_compiler(compilers, "main")
    assert main["g_provisional"] is True
    for unit in ("overlays", "logo"):
        assert not configure.unit_compiler(compilers, unit).get("g_provisional")
    # docs/compiler.md, "-G for the main EXE": the structural1 memory-viewer measurement.
    assert len(main[gprobe.ACK_KEY]) == 6
    assert gprobe.acknowledgements(main) == {
        "Title_menu_step": "game.c byte-row format moves to small data at -G64 and shifts local labels",
        "Debug_mem_view_draw": "byte-row format is in rodata at -G32 and small data at -G64",
        "Title_step_scene_hold": "game.c byte-row format moves to small data at -G64 and shifts local labels",
        "Title_continue_step": "game.c byte-row format moves to small data at -G64 and shifts local labels",
        "main/game:.rodata": "retains the 45-byte byte-row format and its alignment at -G32",
        "main/game:.sdata": "receives the 45-byte byte-row format only at -G64",
    }
    assert configure.PROBE_G == 64 and gprobe.PROBE_G == 64


# --- the real pipeline -------------------------------------------------------------------------

# a 40-byte initialized object (.data at -G32, .sdata at -G64), a 16-byte one (.sdata at both) and a function
# that uses both: only the 40-byte object's section differs
FORTY = """
int tbl[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
int small[4] = {1, 2, 3, 4};
int get(int i) { return tbl[i] + small[i]; }
"""


def main_comp():
    compilers = configure.load_yaml("config/compilers.yaml")
    return configure.unit_compiler(compilers, configure.load_units("us")["main"]["compiler"])


@needs_pipeline
def test_a_files_own_opt_is_compiled_in(tmp_path):
    """`opt` is a string of several cc1 flags: compile_c must pass them as separate words (a per-file override)."""
    src = tmp_path / "t.c"
    src.write_text("int f(void);\nint g(void) { return f() + f(); }\n")
    comp = {**main_comp(), "opt": "-O2 -fno-expensive-optimizations"}
    out = tmp_path / "noexp.o"
    gprobe.compile_c(ROOT, src, comp, 32, out)
    assert out.stat().st_size > 0
    with pytest.raises(gprobe.ProbeError):
        gprobe.compile_c(ROOT, src, {**comp, "opt": "-O2 -fno-such-flag"}, 32, tmp_path / "bad.o")


@needs_pipeline
def test_tripwire_fires_on_a_40_byte_object_defined_in_a_main_style_file(tmp_path):
    src = tmp_path / "t.c"
    src.write_text(FORTY)
    comp = main_comp()
    assert comp["g"] == 32
    a, b = tmp_path / "g32.o", tmp_path / "g64.o"
    gprobe.compile_c(ROOT, src, comp, 32, a)
    gprobe.compile_c(ROOT, src, comp, 64, b)
    findings, _ = gprobe.split_findings(gprobe.compare(a, b, ["get"], "-G32", "-G64", "t.c"), {})
    assert [(f.kind, f.name) for f in findings] == [("symbol", "tbl")]
    assert ".data at -G32, .sdata at -G64" in findings[0].detail
    # (its .data and .sdata section lines are folded into the symbol's) and the command line says so, in one line, with a failing status
    out = io.StringIO()
    assert gprobe.run_source(ROOT, src, "main", out) == gprobe.DIFFERENT
    assert out.getvalue().count("\n") == 1 and "symbol tbl (t.c)" in out.getvalue()
    assert "docs/compiler.md" in out.getvalue()


@needs_pipeline
def test_tripwire_fires_on_a_string_literal_that_changes_section(tmp_path):
    """No symbol differs (`p` stays in .sdata, `get` is identical): the 40-byte literal is .rodata at -G32 and
    joins .sdata at -G64, which only the section compare sees."""
    src = tmp_path / "t.c"
    src.write_text('char *p = "abcdefghijklmnopqrstuvwxyz0123456789abc";\nchar *get(void) { return p; }\n')
    comp = main_comp()
    a, b = tmp_path / "g32.o", tmp_path / "g64.o"
    gprobe.compile_c(ROOT, src, comp, 32, a)
    gprobe.compile_c(ROOT, src, comp, 64, b)
    assert gprobe.read_object(a)[1] == gprobe.read_object(b)[1]
    findings, _ = gprobe.split_findings(gprobe.compare(a, b, ["get"], "-G32", "-G64", "main/game"), {})
    assert [(f.kind, f.name) for f in findings] == [("section", "main/game:.rodata"), ("section", "main/game:.sdata")]
    assert "size 40 at -G32, 0 at -G64" in findings[0].detail and "size 4 at -G32, 44 at -G64" in findings[1].detail
    out = io.StringIO()
    assert gprobe.run_source(ROOT, src, "main", out) == gprobe.DIFFERENT
    assert out.getvalue().count("\n") == 2 and "section t.c:.rodata" in out.getvalue()


@needs_pipeline
def test_tripwire_passes_when_nothing_depends_on_g(tmp_path):
    src = tmp_path / "t.c"
    src.write_text("int small[4] = {1, 2, 3, 4};\nint get(int i) { return small[i]; }\n")
    out = io.StringIO()
    assert gprobe.run_source(ROOT, src, "main", out) == gprobe.OK
    assert "agree" in out.getvalue()


@needs_pipeline
def test_a_function_that_depends_on_g_fails(tmp_path):
    """A 40-byte array in the file: at -G64 it is small data, so the function reaches it through the global pointer."""
    src = tmp_path / "t.c"
    src.write_text("int tbl[10];\nint get(int i) { return tbl[i]; }\nint tbl2[10] = {1};\n"
                   "int get2(int i) { return tbl2[0]; }\n")
    comp = main_comp()
    a, b = tmp_path / "g32.o", tmp_path / "g64.o"
    gprobe.compile_c(ROOT, src, comp, 32, a)
    gprobe.compile_c(ROOT, src, comp, 64, b)
    findings = {f.name: f.detail for f in gprobe.compare(a, b, ["get", "get2"], "-G32", "-G64")}
    assert "tbl2" in findings and "get2" in findings and "relocations differ" in findings["get2"]


@needs_pipeline
def test_compile_failure_is_a_probe_error(tmp_path):
    src = tmp_path / "bad.c"
    src.write_text("int f( { \n")
    with pytest.raises(gprobe.ProbeError, match="at -G64 failed"):
        gprobe.compile_c(ROOT, src, main_comp(), 64, tmp_path / "o.o")


@needs_pipeline
def test_diff_compile_at_g_makes_the_object_diff_would_compare(tmp_path):
    src = tmp_path / "t.c"
    src.write_text(FORTY)
    out = tmp_path / "o.o"
    diff.compile_at_g(ROOT, {"name": "main/t", "source": str(src)}, 64, out)
    assert "tbl" in gprobe.read_object(out)[1] and gprobe.read_object(out)[1]["tbl"][0] == ".sdata"
    diff.compile_at_g(ROOT, {"name": "main/t", "source": str(src)}, 32, out)
    assert gprobe.read_object(out)[1]["tbl"][0] == ".data"
    with pytest.raises(diff.DiffError):
        diff.compile_at_g(ROOT, {"name": "main/t", "source": None}, 64, out)


def test_diff_verdict_names_the_g():
    unit = {"name": "main/game"}
    assert diff.verdict("f", unit, 0, 0, None, 64) == (diff.MATCH, "diff: f (main/game) at -G64: MATCH")
    assert diff.verdict("f", unit, 0, 0) == (diff.MATCH, "diff: f (main/game): MATCH")
    status, line = diff.verdict("f", unit, 120, 3, None, 0)
    assert status == diff.DIFFERENT and line == "diff: f (main/game) at -G0: 3 differing lines (score 120)"


def test_diff_verdict_names_the_nonmatching_mode():
    unit = {"name": "main/game"}
    assert diff.verdict("f", unit, 0, 0, None, None, True) == (diff.MATCH, "diff: f (main/game) (nonmatching): MATCH")
    status, line = diff.verdict("f", unit, 120, 3, None, 64, True)
    assert status == diff.DIFFERENT
    assert line == "diff: f (main/game) at -G64 (nonmatching): 3 differing lines (score 120)"


NONMATCHING_SRC = """
int get(int i) {
#ifdef NON_MATCHING
    return i + 7;
#else
    return i + 3;
#endif
}
"""


@needs_pipeline
def test_diff_compile_at_g_nonmatching_defines_non_matching(tmp_path):
    """`diff.py --nonmatching`: the scratch compile has -DNON_MATCHING (and, without -G, the file's own -G)."""
    src = tmp_path / "t.c"
    src.write_text(NONMATCHING_SRC)
    unit = {"name": "main/t", "source": str(src)}
    plain, nm, nm64 = tmp_path / "plain.o", tmp_path / "nm.o", tmp_path / "nm64.o"
    diff.compile_at_g(ROOT, unit, None, plain)
    diff.compile_at_g(ROOT, unit, None, nm, nonmatching=True)
    diff.compile_at_g(ROOT, unit, 64, nm64, nonmatching=True)
    code = lambda p: gprobe.read_object(p, ["get"])[0]["get"]  # noqa: E731
    assert code(plain) != code(nm)
    assert code(nm64) == code(nm)  # nothing here is -G dependent


def test_diff_cli_nonmatching_compiles_a_scratch_object(tmp_path, monkeypatch, capsys):
    """The CLI passes the flag (and -G) through, never touches the build, and refuses -m / --watch with it."""
    unit = {"name": "main/t", "base": "build/t.o", "target": "expected/t.o", "source": "src/t.c"}
    calls = []

    def fake_compile(root, u, g, out, nonmatching=False):
        calls.append((g, nonmatching))
        out.write_bytes(b"")

    monkeypatch.setattr(diff, "resolve", lambda root, func, name=None: unit)
    monkeypatch.setattr(diff, "compile_at_g", fake_compile)
    monkeypatch.setattr(diff, "check_objects", lambda root, u, make, built=True: (None, tmp_path / "expected.o"))
    monkeypatch.setattr(diff, "function_symbols", lambda p: {"f"})
    monkeypatch.setattr(diff, "diff_function", lambda *a: (0, 0, "", None))
    assert diff.main(["f", "--nonmatching"], root=tmp_path) == diff.MATCH
    assert diff.main(["f", "--nonmatching", "-G", "64"], root=tmp_path) == diff.MATCH
    assert calls == [(None, True), (64, True)]
    assert capsys.readouterr().out.splitlines() == ["diff: f (main/t) (nonmatching, by name): MATCH",
                                                    "diff: f (main/t) at -G64 (nonmatching, by name): MATCH"]
    for flag in ("-m", "--watch"):
        assert diff.main(["f", "--nonmatching", flag], root=tmp_path) == diff.ERROR
    assert "not with --watch or -m" in capsys.readouterr().err
    assert len(calls) == 2
