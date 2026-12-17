"""tools/pc/gen_syms.py on tiny ELF objects built here with the host assembler (symbol tables only; no game data):
which symbols get a slot in ps1ram/g_scratch, which are skipped and why, what a C definition drops, and the errors."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gen_syms  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc/as")


def asm_object(tmp_path, name, text):
    """Assemble `text` (host assembler) into tmp_path/name and return its path. On macOS Apple clang also assembles the
    fixture as an ELF object with -target, so the ELF-reader tests run there too."""
    src = tmp_path / (name + ".s")
    src.write_text(text)
    obj = tmp_path / name
    cmd = ["gcc", "-c", str(src), "-o", str(obj)]
    if sys.platform == "darwin":
        cmd[1:1] = ["-target", "x86_64-unknown-linux-gnu"]
    subprocess.run(cmd, check=True)
    return obj


def abs_sym(name, value, kind="object", glob=True):
    """Assembler text of an absolute symbol: kind object / func / none."""
    lines = []
    if glob and not (sys.platform == "darwin" and name.startswith(".")):
        lines.append(f".globl {name}")
    if kind != "none":
        lines.append(f".type {name}, @{'object' if kind == 'object' else 'function'}")
    lines.append(f"{name} = 0x{value:X}")
    return "\n".join(lines) + "\n"


def main_elf(tmp_path):
    """A stand-in for the matching build's main ELF with one symbol of every class."""
    text = "".join([
        abs_sym("D_800C3560", 0x800C3560),                 # RAM object, splat name
        abs_sym("Game_stage", 0x800C1B60),                 # RAM object, a named one
        abs_sym("D_8015D556", 0x8015D556, "none"),         # splat's absolute NOTYPE (undefined_syms)
        abs_sym("main_BSS_START", 0x80098158, "none"),     # linker constant: NOTYPE, not D_xxxxxxxx
        abs_sym("func_80013418", 0x80013418, "func"),      # function
        abs_sym("jtbl_80011C90", 0x80011C90),              # jump table
        abs_sym("D_80000004", 0x80000004),                 # first RAM page
        abs_sym("D_801FFFFC", 0x801FFFFC),                 # last word of RAM
        abs_sym("D_80200000", 0x80200000),                 # one past RAM
        abs_sym("D_1F800048", 0x1F800048),                 # scratchpad
        abs_sym("D_1F801FFC", 0x1F801FFC),                 # last scratchpad word we back
        abs_sym("D_1F802000", 0x1F802000),                 # beyond the backed scratchpad
        abs_sym("D_00001000", 0x00001000),                 # KUSEG: not a main-image symbol
        abs_sym("hidden_local", 0x800C0000, glob=False),   # not global
        abs_sym("D_80098000.NON_MATCHING", 0x80098000),    # the matching build's twin of a symbol
        abs_sym(".L80070554", 0x80070554, "none"),         # an assembler label
    ])
    return asm_object(tmp_path, "main.o", text)


def test_classify_table():
    c = gen_syms.classify
    assert c("D_800C3560", 0x800C3560, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS") == ("data", "ps1ram + 0xC3560")
    assert c("D_1F800048", 0x1F800048, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS") == ("data", "g_scratch + 0x48")
    assert c("D_8015D556", 0x8015D556, "STB_GLOBAL", "STT_NOTYPE", "SHN_ABS") == ("data", "ps1ram + 0x15D556")
    assert c("Foo", 0x800C0000, "STB_GLOBAL", "STT_NOTYPE", "SHN_ABS")[0] == "skip"      # only splat's names
    assert c("D_8015D556", 0x8015D556, "STB_GLOBAL", "STT_NOTYPE", "SHN_UNDEF")[0] == "skip"
    assert c("Foo", 0x800C0000, "STB_LOCAL", "STT_OBJECT", "SHN_ABS") == ("skip", "not global")
    assert c("Foo", 0x800C0000, "STB_GLOBAL", "STT_FUNC", "SHN_ABS") == ("skip", "function")
    assert c("jtbl_80011C90", 0x80011C90, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS") == ("skip", "jump table")
    assert c("a.b", 0x800C0000, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS")[0] == "skip"
    assert c("Foo", 0x80200000, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS")[0] == "skip"
    assert c("Foo", 0x1F802000, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS")[0] == "skip"
    assert c("Foo", 0, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS")[0] == "skip"
    assert c("Foo", 0x801FFFFF, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS") == ("data", "ps1ram + 0x1FFFFF")
    assert c("Foo", 0x80000000, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS") == ("data", "ps1ram + 0x0")


def test_classify_accepts_a_named_absolute_data_symbol():
    """A D_ global that was renamed (docs/naming.md) is still an absolute NOTYPE symbol of splat's undefined list: its name is in the symbol files."""
    c = gen_syms.classify
    assert c("Zz_named", 0x8015D556, "STB_GLOBAL", "STT_NOTYPE", "SHN_ABS", {"Zz_named"}) == ("data", "ps1ram + 0x15D556")
    assert c("main_ROM_START", 0x800, "STB_GLOBAL", "STT_NOTYPE", "SHN_ABS", {"Zz_named"})[0] == "skip"     # linker-script boilerplate stays out
    assert c("Zz_named", 0x8015D556, "STB_GLOBAL", "STT_NOTYPE", "SHN_ABS")[0] == "skip"


def test_named_data_reads_the_symbol_files_without_functions(tmp_path):
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.main.txt").write_text("Zz_data = 0x80090000;\nZz_fn = 0x80010400; // type:func\nZz_sized = 0x80090010; // size:0x4\n")
    (cfg / "symbols.us.ovl.st05.txt").write_text("Zz_ovl_data = 0x80120000;\n")
    (cfg / "symbols.us.main.psyq.txt").write_text("Zz_lib_data = 0x80091000;\n")
    assert gen_syms.named_data(tmp_path) == {"Zz_data", "Zz_sized", "Zz_ovl_data"}


def test_data_symbols_of_a_main_elf(tmp_path):
    syms, skipped = gen_syms.data_symbols(main_elf(tmp_path))
    assert {n: e for n, (_, e) in syms.items()} == {
        "D_800C3560": "ps1ram + 0xC3560",
        "Game_stage": "ps1ram + 0xC1B60",
        "D_8015D556": "ps1ram + 0x15D556",
        "D_80000004": "ps1ram + 0x4",
        "D_801FFFFC": "ps1ram + 0x1FFFFC",
        "D_1F800048": "g_scratch + 0x48",
        "D_1F801FFC": "g_scratch + 0x1FFC",
    }
    assert skipped["function"] == 1 and skipped["jump table"] == 1
    assert skipped["address outside RAM and scratchpad"] == 3     # D_80200000, D_1F802000, D_00001000
    assert syms["Game_stage"][0] == 0x800C1B60


def test_output_file_and_c_defined_symbols_dropped(tmp_path, capsys):
    elf = main_elf(tmp_path)
    c_obj = asm_object(tmp_path, "game.o", "\n".join([
        ".bss", ".globl Game_stage", ".type Game_stage, @object", "Game_stage: .skip 1",    # a definition
        ".weak D_80000004", ".type D_80000004, @object", "D_80000004: .skip 4",              # weak: counts
        ".comm D_801FFFFC, 4, 4",                                                              # common: counts
        ".globl D_800C3560_user", ".type D_800C3560_user, @object", "D_800C3560_user: .skip 4",
        ".text", ".globl use", "use: .long D_800C3560, D_1F800048",                          # only references
    ]) + "\n")
    out = tmp_path / "out" / "syms.ld"
    assert gen_syms.main(["--elf", str(elf), "--out", str(out), str(c_obj)]) == 0
    text = out.read_text()
    lines = [ln for ln in text.splitlines() if ln.startswith("PROVIDE")]
    assert "PROVIDE(D_800C3560 = ps1ram + 0xC3560);" in lines          # referenced only: still emitted
    assert "PROVIDE(D_1F800048 = g_scratch + 0x48);" in lines
    assert "PROVIDE(D_1F801FFC = g_scratch + 0x1FFC);" in lines
    assert not any("Game_stage" in l or "D_80000004 " in l or "D_801FFFFC" in l for l in lines)
    # sorted by PS1 address: the scratchpad (0x1F...) before RAM (0x80...), each ascending
    names = [l[len("PROVIDE("):].split(" ")[0] for l in lines]
    assert names == ["D_1F800048", "D_1F801FFC", "D_800C3560", "D_8015D556"]
    err = capsys.readouterr().err
    assert "3 defined in C" in err and "4 data symbols written" in err
    # no game bytes: the file holds only names and the expression text
    assert all(l.startswith(("PROVIDE(", "/*", " *")) for l in text.splitlines())


def test_output_is_deterministic(tmp_path):
    elf = main_elf(tmp_path)
    a, b = tmp_path / "a.ld", tmp_path / "b.ld"
    assert gen_syms.main(["--elf", str(elf), "--out", str(a)]) == 0
    assert gen_syms.main(["--elf", str(elf), "--out", str(b)]) == 0
    assert a.read_text() == b.read_text()


def test_conflicting_addresses_are_an_error(tmp_path, capsys, monkeypatch):
    elf = main_elf(tmp_path)
    # one assembler file cannot hold two entries of one name, so the table the ELF reader returns is replaced
    two = [("dup", 0x800C0000, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS"),
           ("dup", 0x800C0004, "STB_GLOBAL", "STT_OBJECT", "SHN_ABS")]
    monkeypatch.setattr(gen_syms, "symbols", lambda elf_: two)
    assert gen_syms.main(["--elf", str(elf), "--out", str(tmp_path / "o.ld")]) == 1
    assert "dup is defined at 0x800C0000 and at 0x800C0004" in capsys.readouterr().err
    assert not (tmp_path / "o.ld").exists()
    # the same name at the same address twice is not a conflict (a local label and its global)
    same = [two[0], two[0]]
    monkeypatch.setattr(gen_syms, "symbols", lambda elf_: same)
    assert gen_syms.main(["--elf", str(elf), "--out", str(tmp_path / "o.ld")]) == 0


def test_missing_and_malformed_inputs(tmp_path, capsys):
    assert gen_syms.main(["--elf", str(tmp_path / "nope.elf"), "--out", str(tmp_path / "o.ld")]) == 2
    assert "nope.elf" in capsys.readouterr().err
    junk = tmp_path / "junk"
    junk.write_bytes(b"not an elf at all")
    assert gen_syms.main(["--elf", str(junk), "--out", str(tmp_path / "o.ld")]) == 1
    assert "not an ELF file" in capsys.readouterr().err
    elf = main_elf(tmp_path)
    assert gen_syms.main(["--elf", str(elf), "--out", str(tmp_path / "o.ld"), str(tmp_path / "missing.o")]) == 2


def bss_elf(tmp_path, start=0x80098158, end=0x800C5688):
    return asm_object(tmp_path, "bss.o", abs_sym("D_80098158", start) + abs_sym("D_800C5688", end) + abs_sym("main_BSS_END", 0x800D8800, "none"))


def test_bss_bounds_are_crt0s_two_symbols(tmp_path):
    assert gen_syms.bss_bounds(bss_elf(tmp_path)) == (0x80098158, 0x800C5688)      # not main_BSS_END
    assert gen_syms.bss_bounds(main_elf(tmp_path)) is None                          # the stand-in ELF has neither: nothing is emitted
    only_start = asm_object(tmp_path, "one.o", abs_sym("D_80098158", 0x80098158))
    assert gen_syms.bss_bounds(only_start) is None
    for bad in ((0x800C5688, 0x80098158), (0x80098158, 0x80098158), (0x80098158, 0x80200004), (0x1000, 0x2000)):
        with pytest.raises(gen_syms.GenError, match="not a range inside RAM"):
            gen_syms.bss_bounds(bss_elf(tmp_path, *bad))
    assert gen_syms.bss_bounds(bss_elf(tmp_path, 0x80098158, 0x80200000)) == (0x80098158, 0x80200000)    # the end may be the end of RAM


def test_the_two_bss_symbols_are_in_syms_ld_after_the_data_symbols(tmp_path):
    out = tmp_path / "syms.ld"
    assert gen_syms.main(["--elf", str(bss_elf(tmp_path)), "--out", str(out)]) == 0
    lines = [ln for ln in out.read_text().splitlines() if ln.startswith("PROVIDE")]
    assert lines[-2:] == ["PROVIDE(pc_main_bss_start = ps1ram + 0x98158);", "PROVIDE(pc_main_bss_end = ps1ram + 0xC5688);"]
    # the end of RAM is expressible, and no ELF without the symbols gets them
    out2 = tmp_path / "syms2.ld"
    assert gen_syms.main(["--elf", str(main_elf(tmp_path)), "--out", str(out2)]) == 0
    assert "pc_main_bss" not in out2.read_text()


# second link names (m7-sceneal1): --aliases config/link_aliases.us.txt


def test_apply_aliases_gives_the_alias_its_targets_slot():
    syms = {"D_800C4C48": (0x800C4C48, "ps1ram + 0xC4C48")}
    added = gen_syms.apply_aliases(syms, [("Scene_work", "D_800C4C48")], set(), {"Scene_work": 0x800C4C48})
    assert added == [("Scene_work", "D_800C4C48")]
    assert syms["Scene_work"] == syms["D_800C4C48"]


def test_apply_aliases_names_a_c_defined_target_and_drops_a_c_defined_alias():
    syms = {}
    gen_syms.apply_aliases(syms, [("Scene_work", "D_800C4C48")], {"D_800C4C48"}, {"D_800C4C48": 0x800C4C48})
    assert syms["Scene_work"] == (0x800C4C48, "D_800C4C48")
    syms = {"D_800C4C48": (0x800C4C48, "ps1ram + 0xC4C48")}
    assert gen_syms.apply_aliases(syms, [("Scene_work", "D_800C4C48")], {"Scene_work"}) == []
    assert "Scene_work" not in syms


def test_apply_aliases_refuses_an_unknown_target_or_another_address():
    with pytest.raises(gen_syms.GenError, match="D_800C4C4C is not a data symbol"):
        gen_syms.apply_aliases({}, [("Scene_work", "D_800C4C4C")], set())
    syms = {"D_800C4C4C": (0x800C4C4C, "ps1ram + 0xC4C4C")}
    with pytest.raises(gen_syms.GenError, match="Scene_work is at 0x800C4C48 in an ELF, its target D_800C4C4C at 0x800C4C4C"):
        gen_syms.apply_aliases(syms, [("Scene_work", "D_800C4C4C")], set(), {"Scene_work": 0x800C4C48})


def test_cli_aliases(tmp_path, capsys):
    elf = main_elf(tmp_path)
    aliases, out = tmp_path / "aliases.txt", tmp_path / "syms.ld"
    aliases.write_text("# second names\nScene_like = D_800C3560;\n")
    assert gen_syms.main(["--elf", str(elf), "--aliases", str(aliases), "--out", str(out)]) == 0
    lines = out.read_text().splitlines()
    assert "PROVIDE(D_800C3560 = ps1ram + 0xC3560);" in lines and "PROVIDE(Scene_like = ps1ram + 0xC3560);" in lines
    assert "1 alias(es)" in capsys.readouterr().err
    aliases.write_text("Scene_like = 0x800C3560;\n")
    assert gen_syms.main(["--elf", str(elf), "--aliases", str(aliases), "--out", str(out)]) == 1
    assert gen_syms.main(["--elf", str(elf), "--aliases", str(tmp_path / "missing.txt"), "--out", str(out)]) == 2


# --- the binutils reader (`--nm`, m7-wincfg1) -------------------------------------------------------------------------------------

PC_DEFS = """
.globl text_global
.type text_global, @function
text_global: ret
.weak weak_global
weak_global: ret
.data
.globl data_global
data_global: .long 1
local_only: .long 2
.comm common_one, 8
.globl absolute_one
absolute_one = 0x1234
.weak weak_undefined
.text
call undefined_one
call weak_undefined
"""


@pytest.mark.skipif(shutil.which("nm") is None, reason="needs the host nm")
def test_nm_reader_matches_the_elf_reader(tmp_path):
    """The host nm on an ELF object gives the names the ELF reader gives: globals, a defined weak, a common and an absolute one; not a local,
    an undefined or a weak undefined symbol."""
    obj = asm_object(tmp_path, "pc.o", PC_DEFS)
    elf = gen_syms.defined_by([obj])
    assert elf == {"text_global", "weak_global", "data_global", "common_one", "absolute_one"}
    assert gen_syms.defined_by_nm([obj], "nm") == elf
    rows = gen_syms.nm_listing("nm", [str(obj)])[str(obj)]
    letters = {name: letter for name, letter, _ in rows}
    assert letters["undefined_one"] == "U" and letters["weak_undefined"] == "w" and letters["local_only"] == "d"
    assert dict((n, s) for n, _, s in rows)["text_global"] == ".text"


def test_nm_class_letters():
    assert all(gen_syms.nm_defines(c) for c in "TDBRCAWVGSu")
    assert not any(gen_syms.nm_defines(c) for c in "Uwvtdbrn N")


def test_nm_reader_refuses_a_failing_tool(tmp_path):
    bad = tmp_path / "not_an_object.o"
    bad.write_text("text\n")
    with pytest.raises(gen_syms.GenError, match="exit"):
        gen_syms.defined_by_nm([bad], "nm")


def test_cli_nm_writes_what_the_elf_reader_writes(tmp_path):
    elf = main_elf(tmp_path)
    obj = asm_object(tmp_path, "c.o", ".data\n.globl D_800C3560\nD_800C3560: .long 0\n")
    a, b = tmp_path / "a.ld", tmp_path / "b.ld"
    assert gen_syms.main(["--elf", str(elf), "--out", str(a), str(obj)]) == 0
    assert gen_syms.main(["--elf", str(elf), "--out", str(b), "--nm", "nm", str(obj)]) == 0
    assert a.read_text() == b.read_text() and "D_800C3560 =" not in a.read_text()


# --- the Mach-O assembly output (--format macho) -----------------------------------------------------------------------------------

def test_macho_render_has_the_arena_provider_weak_assignments_and_bss(tmp_path):
    syms = {
        "D_800C3560": (0x800C3560, "ps1ram + 0xC3560"),
        "D_1F800048": (0x1F800048, "g_scratch + 0x48"),
        "Scene_like": (0x800C3560, "ps1ram + 0xC3560"),
        "Scene_work": (0x800C4C48, "D_800C4C48"),
    }
    text = gen_syms.render_macho(syms, "fixture", (0x80098158, 0x800C5688))
    lines = text.splitlines()
    # the Mach-O arena provider (guard, ps1ram, empty psxprim section, g_scratch, g_arena/g_arena_end)
    for want in (".section __ARENA,__ps1guard,zerofill", ".section __ARENA,__ps1ram,zerofill",
                 ".section __ARENA,__psxprim,zerofill", ".section __DATA,__ps1scratch,zerofill",
                 ".globl _ps1ram", ".globl _g_scratch", "_g_arena = _ps1ram",
                 "_g_arena_end = section$end$__ARENA$__psxprim"):
        assert want in lines, want
    # weak definitions, sorted by address then name; scratchpad, alias and C-target alias
    assert ".weak_definition _D_800C3560" in lines and "_D_800C3560 = _ps1ram + 0xC3560" in lines
    assert ".weak_definition _D_1F800048" in lines and "_D_1F800048 = _g_scratch + 0x48" in lines
    assert "_Scene_like = _ps1ram + 0xC3560" in lines
    assert "_Scene_work = _D_800C4C48" in lines
    assert "_pc_main_bss_start = _ps1ram + 0x98158" in lines and "_pc_main_bss_end = _ps1ram + 0xC5688" in lines
    assert not any(ln.startswith("PROVIDE") for ln in lines)
    # sorted order in the symbol part: scratchpad (0x1F...) before RAM (0x80...)
    i_scratch = lines.index(".globl _D_1F800048")
    i_ram = lines.index(".globl _D_800C3560")
    assert i_scratch < i_ram


def test_macho_cli_aliases_and_determinism(tmp_path, capsys):
    elf = main_elf(tmp_path)
    aliases = tmp_path / "aliases.txt"
    aliases.write_text("Scene_like = D_800C3560;\n")
    a, b = tmp_path / "a.s", tmp_path / "b.s"
    assert gen_syms.main(["--elf", str(elf), "--aliases", str(aliases), "--format", "macho", "--out", str(a)]) == 0
    assert gen_syms.main(["--elf", str(elf), "--aliases", str(aliases), "--format", "macho", "--out", str(b)]) == 0
    assert a.read_text() == b.read_text()
    text = a.read_text()
    assert ".weak_definition _Scene_like" in text and "_Scene_like = _ps1ram + 0xC3560" in text
    assert "_D_1F800048 = _g_scratch + 0x48" in text
    # the default (ld) output is untouched by --format macho
    ld = tmp_path / "syms.ld"
    assert gen_syms.main(["--elf", str(elf), "--out", str(ld)]) == 0
    assert ld.read_text().splitlines()[2].startswith("PROVIDE(")
