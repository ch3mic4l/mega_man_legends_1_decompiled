"""tools/diff.py: finding the unit of a function, cutting one function out of an object, the verdict and exit
codes. The objects are tiny ones assembled here from source written in the test; nothing needs game data."""
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

import pytest
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import diff  # noqa: E402

AS = "mipsel-linux-gnu-as"
pytestmark = pytest.mark.skipif(
    shutil.which(AS) is None or shutil.which("mipsel-linux-gnu-objdump") is None or shutil.which("ninja") is None,
    reason="needs the mipsel binutils and ninja")


def func(name, body, marker=False):
    """Assembly for one function, with a size like splat's/gcc's, optionally with the `.NON_MATCHING` marker."""
    s = f".globl {name}\n.type {name},@function\n{name}:\n{body}\n.size {name},.-{name}\n"
    if marker:
        m = f"{name}.NON_MATCHING"
        s += f".globl {m}\n.type {m},@function\n{m}:\n.size {m},0\n"
    return s


def assemble(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    src = path.with_suffix(".s")
    src.write_text(".set noreorder\n.text\n" + text)
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)
    src.unlink()


RET = "jr $ra\nnop"
LOOP = "addiu $a0,$a0,-1\nbnez $a0,.Lloop\nnop\n.Lloop:\n" + RET


class Proj:
    """A project root with the real tools/ and diff_settings.py, and a way to add units."""

    def __init__(self, root):
        self.root = root
        (root / "tools").symlink_to(ROOT / "tools")
        (root / "diff_settings.py").symlink_to(ROOT / "diff_settings.py")
        self.units = []
        self.edges = []

    def __truediv__(self, other):
        return self.root / other

    def add(self, name, built, expected):
        assemble(self.root / "build" / f"{name}.o", built)
        assemble(self.root / "expected" / f"{name}.o", expected)
        src = self.root / "src" / f"{name}.c"
        src.parent.mkdir(exist_ok=True)
        src.write_text("")
        old = time.time() - 100  # the source is older than the built object
        os.utime(src, (old, old))
        (self.root / "build" / f"{name}.o.d").write_text(f"build/{name}.o: src/{name}.c\n")  # a missing one is dirty
        # the built object depends on its C file and on whatever its depfile lists; the expected object on
        # nothing (both exist, so a fresh project is "no work to do")
        self.edges.append(f"build build/{name}.o: cc src/{name}.c\n  depfile = build/{name}.o.d\n"
                          f"build expected/{name}.o: phony\n")
        # generator: an edge whose output needs no .ninja_log entry to count as built
        (self.root / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n" + "".join(self.edges))
        self.units.append({"name": name, "base_path": f"build/{name}.o", "target_path": f"expected/{name}.o",
                           "metadata": {"source_path": f"src/{name}.c"}})
        (self.root / "objdiff.json").write_text(json.dumps({"units": self.units}))


@pytest.fixture
def proj(tmp_path):
    return Proj(tmp_path)


def run(proj, capsys, *args):
    rc = diff.main(list(args), root=proj.root)
    out = capsys.readouterr()
    return rc, out.out, out.err


# --- the unit of a function ---------------------------------------------------------------------------

def test_function_table_has_sizes_and_skips_markers(proj):
    proj.add("a", func("f1", RET, marker=True) + func("f2", LOOP), func("f1", RET, marker=True) + func("f2", LOOP))
    t = diff.function_table(proj / "expected" / "a.o")
    assert t == {"f1": (0, 8), "f2": (8, 20)}


def test_function_table_sizeless_symbol_runs_to_the_next_function(proj):
    text = ".globl g1\n.type g1,@function\ng1:\n" + RET + "\n" + func("g2", RET)
    proj.add("a", text, text)
    assert diff.function_table(proj / "expected" / "a.o") == {"g1": (0, 8), "g2": (8, 8)}


def test_resolve_finds_the_one_unit(proj):
    proj.add("a", func("f1", RET), func("f1", RET))
    proj.add("b", func("f2", RET), func("f2", RET))
    assert diff.resolve(proj.root, "f2")["name"] == "b"


def test_resolve_unknown_name_and_marker_symbol(proj):
    proj.add("a", func("f1", RET, marker=True), func("f1", RET, marker=True))
    for name in ("nope", "f1.NON_MATCHING"):
        with pytest.raises(diff.DiffError, match="no unit has"):
            diff.resolve(proj.root, name)


def test_resolve_duplicate_needs_unit(proj):
    proj.add("a", func("dup", RET), func("dup", RET))
    proj.add("b", func("dup", RET), func("dup", RET))
    with pytest.raises(diff.DiffError, match="2 units: a, b"):
        diff.resolve(proj.root, "dup")
    assert diff.resolve(proj.root, "dup", "b")["name"] == "b"


def test_resolve_unit_errors(proj):
    proj.add("a", func("f1", RET), func("f1", RET))
    proj.add("b", func("f2", RET), func("f2", RET))
    with pytest.raises(diff.DiffError, match="no unit named"):
        diff.resolve(proj.root, "f1", "zzz")
    with pytest.raises(diff.DiffError, match="unit b has no function f1"):
        diff.resolve(proj.root, "f1", "b")


def test_no_expected_objects_at_all(proj):
    proj.add("a", func("f1", RET), func("f1", RET))
    (proj / "expected" / "a.o").unlink()
    with pytest.raises(diff.DiffError, match="make expected"):
        diff.resolve(proj.root, "f1")


def test_missing_objdiff_json(tmp_path):
    with pytest.raises(diff.DiffError, match="objdiff.json"):
        diff.load_units(tmp_path)


# --- the diff and its exit codes -----------------------------------------------------------------------

def test_match(proj, capsys):
    proj.add("a", func("f1", LOOP), func("f1", LOOP))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 0 and out == "diff: f1 (a) (by name): MATCH\n"


def test_match_verbose_lists_every_line(proj, capsys):
    proj.add("a", func("f1", LOOP), func("f1", LOOP))
    rc, out, _ = run(proj, capsys, "f1", "-v")
    assert rc == 0 and "addiu" in out and out.endswith("diff: f1 (a) (by name): MATCH\n")


def test_different_instruction(proj, capsys):
    proj.add("a", func("f1", "jr $ra\nli $v0,1"), func("f1", RET))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 1
    assert out.splitlines()[-1].startswith("diff: f1 (a) (by name): 1 differing line (score ")
    assert "li" in out and "nop" in out


def test_wrong_callee_symbol_is_a_difference(proj, capsys):
    proj.add("a", func("f1", "jal foo\nnop\n" + RET), func("f1", "jal bar\nnop\n" + RET))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 1 and "foo" in out and "bar" in out


def test_same_code_at_another_offset_matches(proj, capsys):
    # an address-only difference (a function that starts elsewhere in .text, so its branch offsets and
    # addresses differ) is not a difference
    body = "jal foo\nnop\n" + LOOP
    proj.add("a", func("pad", RET) + func("f1", body), func("f1", body) + func("pad", RET))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 0, out


def test_only_the_named_function_is_compared(proj, capsys):
    # the function after f1 differs, f1 does not; f1 is not the last function of its object
    proj.add("a", func("f1", RET) + func("f2", "li $v0,1\n" + RET), func("f1", RET) + func("f2", RET))
    assert run(proj, capsys, "f1")[0] == 0
    assert run(proj, capsys, "f2")[0] == 1


def test_marker_symbol_is_not_code(proj, capsys):
    proj.add("a", func("f1", RET, marker=True) + func("f2", RET), func("f1", RET, marker=True) + func("f2", RET))
    assert run(proj, capsys, "f1")[0] == 0


def test_different_length(proj, capsys):
    proj.add("a", func("f1", "nop\n" + RET), func("f1", RET))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 1 and "differing line" in out


def test_unknown_function_exits_2(proj, capsys):
    proj.add("a", func("f1", RET), func("f1", RET))
    rc, out, err = run(proj, capsys, "nope")
    assert rc == 2 and out == "" and "no unit has a function named nope" in err


def test_duplicate_exits_2_and_unit_picks(proj, capsys):
    proj.add("a", func("dup", RET), func("dup", RET))
    proj.add("b", func("dup", "nop\n" + RET), func("dup", RET))
    rc, _, err = run(proj, capsys, "dup")
    assert rc == 2 and "--unit" in err
    assert run(proj, capsys, "dup", "--unit", "a")[0] == 0
    assert run(proj, capsys, "dup", "--unit", "b")[0] == 1


def test_missing_built_object_exits_2(proj, capsys):
    proj.add("a", func("f1", RET), func("f1", RET))
    (proj / "build" / "a.o").unlink()
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "run `ninja`" in err


def test_function_missing_from_built_object_exits_2(proj, capsys):
    proj.add("a", func("f2", RET), func("f1", RET))
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "has no function f1" in err


def newer(path):
    new = time.time() + 100
    os.utime(path, (new, new))


def test_stale_built_object_exits_2(proj, capsys):
    proj.add("a", func("f1", RET), func("f1", RET))
    newer(proj / "src" / "a.c")
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "build/a.o is out of date" in err and "run `ninja`" in err


@pytest.mark.parametrize("dep", ["inc/h.h", "asm/f1.s", "asm/f1.inc"])
def test_newer_dependency_with_untouched_c_file_exits_2(proj, capsys, dep):
    # an edited header, INCLUDE_ASM .s or .inc changes the object though the C file is untouched: Ninja knows
    # them from the depfile
    proj.add("a", func("f1", RET), func("f1", RET))
    (proj / "inc").mkdir()
    (proj / "asm").mkdir()
    (proj / dep).write_text("")
    os.utime(proj / dep, (time.time() - 100,) * 2)
    (proj / "build" / "a.o.d").write_text(f"build/a.o: src/a.c {dep}\n")
    assert run(proj, capsys, "f1")[0] == 0  # the dependency is older than the object
    newer(proj / dep)
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "out of date" in err


def test_stale_expected_object_exits_2(proj, capsys):
    proj.add("a", func("f1", RET), func("f1", RET))
    (proj / "expected" / "a.in").write_text("")
    (proj / "build.ninja").write_text((proj / "build.ninja").read_text().replace(
        "build expected/a.o: phony", "build expected/a.o: cc expected/a.in"))
    old = time.time() - 100
    os.utime(proj / "expected" / "a.o", (old, old))
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "make expected" in err and "expected/a.o is out of date" in err


def test_missing_build_ninja_exits_2(proj, capsys):
    proj.add("a", func("f1", RET), func("f1", RET))
    (proj / "build.ninja").unlink()
    rc, _, err = run(proj, capsys, "f1")
    assert rc == 2 and "build.ninja not found" in err


def test_make_flag_runs_ninja_on_the_built_object(proj, capsys, monkeypatch):
    proj.add("a", func("f1", RET), func("f1", RET))
    calls = []
    monkeypatch.setattr(diff.subprocess, "run",
                        lambda cmd, **kw: calls.append((cmd, kw.get("cwd"))) or subprocess.CompletedProcess(cmd, 0))
    monkeypatch.setattr(diff, "ninja_dirty", lambda root, target: False)
    diff.check_objects(proj.root, diff.load_units(proj.root)[0], make=True)
    assert calls == [(["ninja", "build/a.o"], proj.root)]


@pytest.mark.parametrize("name,sizes", [("extra", "size 12 vs 8"), ("missing", "size 8 vs 12")])
def test_trailing_nop_inside_the_function_is_a_difference(proj, capsys, name, sizes):
    # asm-differ drops trailing nops before scoring; inside a sized symbol they are code
    proj.add("a", func("extra", RET + "\nnop") + func("missing", RET),
             func("extra", RET) + func("missing", RET + "\nnop"))
    rc, out, _ = run(proj, capsys, name)
    last = out.splitlines()[-1]
    assert rc == 1, out
    assert re.search(r"[1-9]\d* differing line", last) and sizes in last, last
    assert "function size:" in out


def test_size_difference_alone_is_a_difference(proj, capsys):
    # same code, but the built symbol claims 4 more bytes (sized by hand)
    a = ".globl f1\n.type f1,@function\nf1:\n" + RET + "\n.size f1,.-f1+4\n"
    proj.add("a", a, func("f1", RET))
    rc, out, _ = run(proj, capsys, "f1")
    assert rc == 1 and "size 12 vs 8 bytes" in out.splitlines()[-1]


# --- the linked ELF: stale is refused in the scratch modes, a by-name comparison is tagged --------------------

def linked_elf_at(proj, stale):
    """A tiny object standing for the unit's linked ELF, a Ninja output of its own source (newer than the object
    if `stale`, so `ninja -n` has work to do for it)."""
    path, src = proj / "linked.elf", proj / "linked.elf.s"
    src.write_text(".globl other\n.set other, 0x80010000\n")
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)
    t = time.time() + (100 if stale else -100)
    os.utime(src, (t, t))
    proj.edges.append("build linked.elf: cc linked.elf.s\n")
    (proj / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n" + "".join(proj.edges))
    return path


@pytest.fixture
def scratch(proj, monkeypatch):
    """Project with unit `a` (f1 matching), its linked ELF given by `scratch.elf`, and a scratch compile that copies
    the built object; `scratch.compiled` counts the compiles."""
    proj.add("a", func("f1", LOOP), func("f1", LOOP))
    proj.elf = None
    proj.compiled = 0

    def fake_compile(root, unit, g, out, nonmatching=False):
        proj.compiled += 1
        shutil.copy(proj / "build" / "a.o", out)

    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: proj.elf)
    monkeypatch.setattr(diff, "compile_at_g", fake_compile)
    return proj


@pytest.mark.parametrize("mode", [["--nonmatching"], ["-G", "0"]])
def test_stale_linked_elf_in_a_scratch_mode_exits_2_without_compiling(scratch, capsys, mode):
    scratch.elf = linked_elf_at(scratch, stale=True)
    rc, out, err = run(scratch, capsys, "f1", *mode)
    assert rc == diff.ERROR and out == ""
    assert "linked.elf is out of date" in err and "nice ninja -j16 linked.elf" in err and "--by-name" in err
    assert "symbols are compared by name" not in err  # the refusal, not the fallback note
    assert scratch.compiled == 0


@pytest.mark.parametrize("mode,tag", [(["--nonmatching"], "(nonmatching, by name)"), (["-G", "0"], "at -G0 (by name)")])
def test_by_name_runs_a_scratch_mode_on_a_stale_elf_and_says_so(scratch, capsys, mode, tag):
    scratch.elf = linked_elf_at(scratch, stale=True)
    rc, out, err = run(scratch, capsys, "f1", *mode, "--by-name")
    assert rc == diff.MATCH and out.splitlines()[-1] == f"diff: f1 (a) {tag}: MATCH"
    assert "out of date" in err and scratch.compiled == 1


@pytest.mark.parametrize("mode,line", [([], "diff: f1 (a): MATCH"), (["--nonmatching"], "diff: f1 (a) (nonmatching): MATCH"),
                                       (["-G", "0"], "diff: f1 (a) at -G0: MATCH")])
def test_fresh_linked_elf_verdict_is_unchanged(scratch, capsys, mode, line):
    scratch.elf = linked_elf_at(scratch, stale=False)
    rc, out, err = run(scratch, capsys, "f1", *mode)
    assert rc == diff.MATCH and out.splitlines()[-1] == line and err == ""


@pytest.mark.parametrize("mode,tag", [([], " (by name)"), (["--nonmatching"], " (nonmatching, by name)"),
                                      (["-G", "0"], " at -G0 (by name)")])
def test_no_linked_elf_is_a_by_name_verdict(scratch, capsys, mode, tag):
    rc, out, _ = run(scratch, capsys, "f1", *mode)
    assert rc == diff.MATCH and out.splitlines()[-1] == f"diff: f1 (a){tag}: MATCH"


def test_stale_linked_elf_in_the_default_mode_is_a_by_name_verdict(scratch, capsys):
    scratch.elf = linked_elf_at(scratch, stale=True)
    rc, out, err = run(scratch, capsys, "f1")
    assert rc == diff.MATCH and out.splitlines()[-1] == "diff: f1 (a) (by name): MATCH"
    assert "symbols are compared by name" in err


def test_unreadable_linked_elf_is_a_by_name_verdict(scratch, capsys):
    scratch.elf = linked_elf_at(scratch, stale=False)
    scratch.elf.write_bytes(b"not an elf")
    os.utime(scratch.elf, (time.time(), time.time()))  # still newer than its source
    rc, out, err = run(scratch, capsys, "f1")
    assert rc == diff.MATCH and out.splitlines()[-1] == "diff: f1 (a) (by name): MATCH"
    assert "could not be read" in err


def patch_section_offset(path, name, offset):
    """Point section `name`'s contents at `offset` (past the end of the file: unreadable) in its section header."""
    data = bytearray(path.read_bytes())
    with open(path, "rb") as f:
        elf = ELFFile(f)
        index = next(i for i, s in enumerate(elf.iter_sections()) if s.name == name)
        header = elf["e_shoff"] + index * elf["e_shentsize"]
    data[header + 16:header + 20] = offset.to_bytes(4, "little")  # Elf32_Shdr.sh_offset
    path.write_bytes(bytes(data))


@pytest.mark.parametrize("damage,note", [
    ("no-symtab", "no .symtab section"),
    ("symtab", "could not be read"),
    ("strtab", "could not be read"),
])
def test_linked_elf_without_a_readable_symbol_table_is_a_by_name_verdict(scratch, capsys, damage, note):
    """A linked ELF whose headers read but whose symbol table is missing (renamed in the section-name table) or
    whose symbol entries or symbol names can't be read: a tagged by-name verdict and the note, no traceback."""
    scratch.elf = linked_elf_at(scratch, stale=False)
    if damage == "no-symtab":
        data = scratch.elf.read_bytes()
        assert data.count(b".symtab\0") == 1
        scratch.elf.write_bytes(data.replace(b".symtab\0", b".nosyms\0"))
    else:
        patch_section_offset(scratch.elf, "." + damage, 1 << 24)
    os.utime(scratch.elf, (time.time(), time.time()))  # still newer than its source
    rc, out, err = run(scratch, capsys, "f1")
    assert rc == diff.MATCH and out.splitlines()[-1] == "diff: f1 (a) (by name): MATCH"
    assert "could not be read" in err and note in err and "Traceback" not in err


def test_trim_dump_stops_at_the_end_of_the_function():
    dump = "00000000 <f>:\n   0:\t03e00008 \tjr\tra\n   4:\t00000000 \tnop\n" \
           "\t\t\t4: R_MIPS_26\tx\n00000008 <g>:\n   8:\t00000000 \tnop\n"
    assert diff.trim_dump(dump, 0, 8).count("\n") == 3
    assert "<g>" not in diff.trim_dump(dump, 0, 8)
    assert "R_MIPS_26" in diff.trim_dump(dump, 0, 8)


def test_trim_dump_from_an_earlier_label_drops_the_lines_before_the_start():
    dump = "00000000 <f>:\n   0:\t00000000 \tnop\n   4:\t03e00008 \tjr\tra\n   8:\t00000000 \tnop\n"
    got = diff.trim_dump(dump, 4, 8, from_label=True)
    assert "<f>" not in got and "   0:" not in got and "jr" in got and "   8:" in got
    assert "   0:" in diff.trim_dump(dump, 4, 8)                  # without it: the old behaviour, from the label on


# --- the real objects (skipped without `make` and `make expected`) ------------------------------------------

def real_units():
    try:
        units = json.loads((ROOT / "objdiff.json").read_text())["units"]
    except FileNotFoundError:
        return []
    by_cat = {}
    for u in units:
        by_cat.setdefault(u["metadata"]["progress_categories"][0], u)
    return [u["name"] for u in by_cat.values()]  # one unit per progress category


@pytest.mark.parametrize("name", real_units())
def test_real_unit_first_and_last_function_match(name, capsys):
    unit = next(u for u in diff.load_units(ROOT) if u["name"] == name)
    if not ((ROOT / unit["base"]).is_file() and (ROOT / unit["target"]).is_file()):
        pytest.skip("needs the built and expected objects")
    try:
        diff.check_objects(ROOT, unit, make=False)
    except diff.DiffError as e:
        pytest.skip(f"objects not current: {e}")
    table = diff.function_table(ROOT / unit["target"])
    with open(ROOT / unit["base"], "rb") as f:
        spliced = {s.name[:-len(diff.MARKER)] for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols()
                   if s.name.endswith(diff.MARKER)}
    by_offset = [n for n in sorted(table, key=lambda n: table[n][0]) if n in spliced]  # still INCLUDE_ASM
    if not by_offset:
        pytest.skip("no function of this unit is still INCLUDE_ASM")
    for func_name in (by_offset[0], by_offset[-1]):
        rc = diff.main([func_name, "--unit", name])
        assert rc == 0, capsys.readouterr().out


def test_alias_originals_give_an_overlay_alias_its_targets_original_address(tmp_path):
    """m7-sceneal1: the second link names compare by place, not by name; main links them too (m7-funcretry1), the logo does not."""
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "link_aliases.us.txt").write_text("Scene_work = D_800C4C48;\nNamed_alias = Some_name;\nGone = Missing;\n")
    got = diff.alias_originals(tmp_path, "st17", {"Some_name": 0x800B51B0})
    assert got == {"Scene_work": 0x800C4C48, "Named_alias": 0x800B51B0}   # the auto name spells its address; Missing has none
    assert diff.alias_originals(tmp_path, "main", {}) == {"Scene_work": 0x800C4C48} and diff.alias_originals(tmp_path, "logo", {}) == {}
    assert diff.alias_originals(tmp_path / "nowhere", "st17", {}) == {}


# --- dual entries: PS1_ENTRY_ALIAS ([M42]) ---------------------------------------------------------------------------------------

def test_alias_extents_form_i_grows_the_host_to_the_end_of_its_alias():
    """The split has the host at 208 B and its tail as a 60 B symbol; the C host is 268 B with the tail as an alias at +208."""
    built = {"host": (0x100, 268), "tail": (0x100 + 208, 60), "other": (0x300, 8)}
    expected = {"host": (0x40, 208), "tail": (0x40 + 208, 60), "other": (0x240, 8)}
    assert diff.alias_extents(built, expected) == {"host": (0x40, 268), "tail": (0x40 + 208, 60), "other": (0x240, 8)}
    # no alias in the built object (the host still stops at the split's end): the split's extents
    assert diff.alias_extents({"host": (0x100, 208), "tail": (0x100 + 208, 60), "other": (0x300, 8)}, expected) == expected


def test_alias_extents_form_ii_gives_the_owner_its_nop_prefix_and_the_target_the_rest():
    """The split has idle at 28 B and the entry at +28 (192 B); the C has idle at 32 B (with the nop), the body at +32 (188 B)."""
    built = {"idle": (0x0, 32), "body": (0x20, 188), "face": (0x1C, 192)}
    expected = {"idle": (0x0, 28), "face": (0x1C, 192)}
    assert diff.alias_extents(built, expected) == {"idle": (0x0, 32), "body": (0x20, 188), "face": (0x1C, 192)}


def test_alias_extents_ignores_names_the_expected_object_lacks():
    assert diff.alias_extents({"host": (0, 268), "tail": (208, 60)}, {"other": (0, 8)}) == {"other": (0, 8)}


def test_a_host_with_its_alias_is_compared_over_both_extents(tmp_path):
    """End to end on scratch objects: the expected object has the host cut in two symbols, the built one a host over both with the
    tail as an alias symbol inside it. The host is a MATCH (no size line), and so is the alias."""
    body = "addiu $2,$2,1\njr $31\nnop\n"
    tail = "addiu $3,$3,1\njr $31\nnop\n"
    expected, built = tmp_path / "expected.o", tmp_path / "built.o"
    assemble(expected, func("host", body) + func("tail", tail))
    assemble(built, f".globl host\n.type host,@function\nhost:\n{body}{tail}.size host,.-host\n"
                    ".globl tail\n.type tail,@function\n.set tail, host + 12\n.size tail, 12\n")
    assert diff.function_table(built) == {"host": (0, 24), "tail": (12, 12)}
    for name in ("host", "tail"):
        score, n, listing, size = diff.diff_function(ROOT, name, built, expected)
        assert (score, n, size) == (0, 0, None), listing


def test_a_forward_target_without_its_own_expected_label_is_compared_from_its_start(tmp_path):
    """Form (ii) end to end: the expected object has idle cut before its delay-slot nop and the entry `face` from that nop; the
    built one has idle with the nop, the body `body` after it and `face` as an alias at idle + 4. The body has no expected label
    (the split never named D404): it is compared from the word after the nop, a MATCH, and so are idle and face."""
    idle = "jr $31\nnop\n"
    rest = "addiu $2,$2,1\njr $31\nnop\n"
    expected, built = tmp_path / "expected.o", tmp_path / "built.o"
    assemble(expected, ".globl idle\n.type idle,@function\nidle:\njr $31\n.size idle,.-idle\n"
                       + func("face", "nop\n" + rest))
    assemble(built, func("idle", idle) + func("body", rest)
                    + ".globl face\n.type face,@function\n.set face, idle + 4\n.size face, 16\n")
    assert diff.function_table(expected) == {"idle": (0, 4), "face": (4, 16)}
    assert diff.function_table(built) == {"idle": (0, 8), "body": (8, 12), "face": (4, 16)}
    for name in ("idle", "body", "face"):
        score, n, listing, size = diff.diff_function(ROOT, name, built, expected)
        assert (score, n, size) == (0, 0, None), listing


def test_has_function_finds_a_forward_target_through_the_built_objects_alias(tmp_path):
    """`diff.py BODY` resolves the unit of a FORWARD target although the expected object has no symbol of that name."""
    rest = "addiu $2,$2,1\njr $31\nnop\n"
    assemble(tmp_path / "e.o", ".globl idle\n.type idle,@function\nidle:\njr $31\n.size idle,.-idle\n" + func("face", "nop\n" + rest))
    assemble(tmp_path / "b.o", func("idle", "jr $31\nnop\n") + func("body", rest) + func("other", "jr $31\nnop\n")
             + ".globl face\n.type face,@function\n.set face, idle + 4\n.size face, 16\n")
    unit = {"name": "u", "target": "e.o", "base": "b.o"}
    assert diff.has_function(tmp_path, unit, "face") and diff.has_function(tmp_path, unit, "body")
    assert not diff.has_function(tmp_path, unit, "other")            # in the built object only, no alias gives it a place
    assert not diff.has_function(tmp_path, {"name": "u", "target": "e.o", "base": "missing.o"}, "body")
