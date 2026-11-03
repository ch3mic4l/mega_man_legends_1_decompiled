"""tools/diff.py and tools/reloc_resolve.py: relocations compared by the place they point at. A jump-table function
as the original's object spells it (global `.L<addr>` labels, PC16 relocations to them, the table's words relocated
against those labels) and as our C builds it (resolved branches, `.rodata` and `.text` plus an addend) must MATCH,
and every change of code, table entry or addend must not. Objects are assembled here; nothing needs game data."""
import os
import re
import subprocess
import time
import sys
from pathlib import Path

import pytest

from test_diff import AS, Proj, assemble, proj, run  # noqa: F401  (proj is a fixture)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import diff  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402
import reloc_resolve  # noqa: E402

CASES = ("c0", "c1", "c2")


def switch(expected, table_sym="jtbl_f", entries=CASES, branch="def", lw_add="", tab_size=12, hi_add="", named=True):
    """`f`: a three-case switch through `table_sym`, then the three cases and the default. `expected` spells
    labels as the original's object does: global (so every branch and table word keeps a relocation)."""
    label = lambda n: (f".globl .L{n}\n" if expected else "") + f".L{n}:\n"  # noqa: E731
    body = f"""
.globl f
.type f,@function
f:
sltiu $v0,$a0,3
beqz $v0,.L{branch}
sll $v1,$a0,2
lui $at,%hi({table_sym}{hi_add})
addu $at,$at,$v1
lw $v0,%lo({table_sym}{lw_add})($at)
nop
jr $v0
nop
""" + "".join(label(c) + f"li $v0,{10 + i}\njr $ra\nnop\n" for i, c in enumerate(CASES)) \
        + label("def") + "li $v0,0\njr $ra\nnop\n" + """.size f,.-f
.section .rodata
""" + (".globl jtbl_f\n.type jtbl_f,@object\njtbl_f:\n" if named else f"{table_sym}:\n") \
        + "".join(f".word .L{c}\n" for c in entries) + (f".size jtbl_f,{tab_size}\n" if named else "")
    return body


def add(proj, built, expected=None):
    proj.add("a", built, switch(True) if expected is None else expected)


def verdict(proj, capsys, *extra):
    rc, out, err = run(proj, capsys, "f", *extra)
    return rc, out, err


def test_jump_table_function_matches(proj, capsys):
    add(proj, switch(False))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 0 and out == "diff: f (a) (by name): MATCH\n"


def unnamed(**kw):
    """Our C does not name every table: no symbol and no size for it, the code points at a local label in `.rodata`."""
    return switch(False, table_sym=".Ltab", named=False, **kw)


def test_jump_table_without_a_table_symbol_matches(proj, capsys):
    add(proj, unnamed())
    assert "jtbl_f" not in unnamed() and ".size jtbl_f" not in unnamed()  # the fixture really omits symbol and size
    assemble(proj / "chk.o", unnamed())
    assert not [s for s in reloc_resolve.Obj(proj / "chk.o").symbols if s["name"] == "jtbl_f"]
    rc, out, _ = verdict(proj, capsys)
    assert rc == 0, out


def test_truncated_unnamed_table_is_a_difference_not_a_crash(proj, capsys):
    add(proj, unnamed(entries=("c0",)))
    rc, out, err = verdict(proj, capsys)
    assert rc == 1, (out, err)
    assert "jtbl_f[1]: built missing" in out and "jtbl_f[2]: built missing" in out and "jtbl_f[0]" not in out


def test_unnamed_table_with_a_code_addend_is_a_difference(proj, capsys):
    # a spelling with a "." (`.rodata+0x4`) is forgiven by asm-differ unless it is made dot-free: it must not be
    add(proj, unnamed(lw_add="+4", hi_add="+4"))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1, out


def test_unnamed_table_with_a_wrong_entry_is_a_difference(proj, capsys):
    add(proj, unnamed(entries=("c0", "c2", "c2")))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1 and "jtbl_f[1]" in out


def test_unnamed_table_without_any_rodata_is_a_difference(proj, capsys):
    # the code points at a table that is not there at all (an undefined symbol, no .rodata in the object)
    built = switch(False, table_sym="jtbl_f", named=False).split(".section .rodata")[0]
    add(proj, built)
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1, out


MUTANTS = {
    "swapped_case_targets": dict(entries=("c1", "c0", "c2")),
    "entry_off_by_one_case": dict(entries=("c0", "c2", "c2")),
    "branch_to_another_label": dict(branch="c2"),
    "code_addend": dict(lw_add="+4"),
    "table_symbol_addend": dict(lw_add="+4", hi_add="+4"),
}


@pytest.mark.parametrize("name", MUTANTS)
def test_mutant_is_a_difference(proj, capsys, name):
    add(proj, switch(False, **MUTANTS[name]))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1, out
    assert out.splitlines()[-1].startswith("diff: f (a) (by name): ")


def test_table_entry_difference_is_reported_by_entry(proj, capsys):
    add(proj, switch(False, entries=("c0", "c2", "c2")))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1
    assert re.search(r"jump table jtbl_f\[1\]: built \.Lc2 \(\.text\+0x[0-9a-f]+\), expected \.Lc1 \(\.text\+0x[0-9a-f]+\)", out)
    assert "jtbl_f[0]" not in out and "jtbl_f[2]" not in out  # the other entries are fine


def test_table_word_addend_is_a_difference(proj, capsys):
    # the same label plus 4: a word that is not any case's start
    built = switch(False).replace(".word .Lc1\n", ".word .Lc1+4\n")
    add(proj, built)
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1 and "jump table jtbl_f[1]" in out


def test_shorter_table_is_a_difference(proj, capsys):
    built = switch(False, entries=("c0", "c1"), tab_size=8)
    add(proj, built)
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1 and "size built 8 bytes, expected 12 bytes" in out


def test_table_entry_bytes_are_compared_not_only_relocations(proj, capsys):
    # a literal word in place of a relocated one
    built = switch(False).replace(".word .Lc2\n", ".word 0x24\n")
    add(proj, built)
    rc, out, _ = verdict(proj, capsys)
    assert rc == 1 and "jtbl_f[2]: built 0x00000024" in out


def test_other_functions_tables_are_not_compared(proj, capsys):
    # g uses no table; a wrong table that only f uses must not fail g
    both = lambda s: s + ".text\n.globl g\n.type g,@function\ng:\njr $ra\nnop\n.size g,.-g\n"  # noqa: E731
    add(proj, both(switch(False, entries=("c1", "c0", "c2"))), both(switch(True)))
    assert run(proj, capsys, "g")[0] == 0
    assert run(proj, capsys, "f")[0] == 1


# --- undefined symbols resolved through the linked ELF -----------------------------------------------------

def linked(proj, symbols, stale=False, name="linked.o"):
    """A tiny object whose absolute symbols stand for the linked ELF's: {name: address}. It is a Ninja output of
    its source, so `stale=True` (the source newer than the object) is an ELF that `ninja` would relink."""
    text = "".join(f".globl {n}\n.set {n}, {a:#x}\n" for n, a in symbols.items())
    path = proj / name
    src = proj / (name + ".s")
    src.write_text(text)
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)
    t = time.time()
    os.utime(src, (t - 100, t - 100) if not stale else (t + 100, t + 100))
    proj.edges.append(f"build {name}: cc {name}.s\n")
    (proj / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n" + "".join(proj.edges))
    return path


def trust(monkeypatch, symbols):
    """The project's original symbol definitions (diff.original_symbols) say these absolute symbols have these addresses."""
    monkeypatch.setattr(diff, "original_symbols", lambda root, unit: dict(symbols))


ARRAY = {"D_8011CA70": 0x8011CA70, "D_8011CA74": 0x8011CA74, "D_8011CA78": 0x8011CA78}


def array_fn(sym, add_, name="h"):
    return f".globl {name}\n.type {name},@function\n{name}:\nlui $at,%hi({sym}{add_})\nlw $v0,%lo({sym}{add_})($at)\nnop\njr $ra\nnop\n.size {name},.-{name}\n"


def run_h(proj, capsys, monkeypatch, elf):
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: elf)
    return run(proj, capsys, "h")


def test_array_element_and_separate_symbol_match(proj, capsys, monkeypatch):
    proj.add("a", array_fn("D_8011CA70", "+4"), array_fn("D_8011CA74", ""))
    rc, out, _ = run_h(proj, capsys, monkeypatch, linked(proj, ARRAY))
    assert rc == 0, out


def test_array_element_two_words_further_is_a_difference(proj, capsys, monkeypatch):
    proj.add("a", array_fn("D_8011CA70", "+8"), array_fn("D_8011CA74", ""))
    rc, out, _ = run_h(proj, capsys, monkeypatch, linked(proj, ARRAY))
    assert rc == 1 and "D_8011CA74" in out and "D_8011CA78" in out


def test_without_the_linked_elf_symbols_are_compared_by_name(proj, capsys, monkeypatch):
    proj.add("a", array_fn("D_8011CA70", "+4"), array_fn("D_8011CA74", ""))
    rc, out, _ = run_h(proj, capsys, monkeypatch, None)
    assert rc == 1


def test_hi_lo_pair_with_a_negative_low_half(proj, capsys, monkeypatch):
    # an offset of 0x8000 makes the low half negative and carries into the high half
    syms = {"base": 0x80100000, "far": 0x80108000}
    trust(monkeypatch, syms)
    proj.add("a", array_fn("base", "+0x8000"), array_fn("far", ""))
    rc, out, _ = run_h(proj, capsys, monkeypatch, linked(proj, syms))
    assert rc == 0, out


def test_resolved_undefined_symbol_is_still_checked_for_the_name_when_unknown(proj, capsys, monkeypatch):
    proj.add("a", array_fn("only_ours", ""), array_fn("only_theirs", ""))
    rc, out, _ = run_h(proj, capsys, monkeypatch, linked(proj, ARRAY))
    assert rc == 1 and "only_ours" in out and "only_theirs" in out


# --- the module's own pieces -------------------------------------------------------------------------------

def test_hi16_addend_pairs_with_the_next_lo16(proj):
    assemble(proj / "x.o", array_fn("sym", "+0x8000"))
    obj = reloc_resolve.Obj(proj / "x.o")
    hi, lo = obj.relocs[".text"]
    assert obj.addend(".text", 0) == 0x8000 and obj.addend(".text", 1) == 0x8000  # both halves: the whole offset
    assert obj.target(".text", 0) == obj.target(".text", 1) == ("und", "sym", 0x8000)


def test_pc16_target_is_the_label(proj):
    text = ".globl .Lend\nf:\nbeqz $a0,.Lend\nnop\nnop\n.Lend:\njr $ra\nnop\n"
    assemble(proj / "x.o", text)
    obj = reloc_resolve.Obj(proj / "x.o")
    assert obj.target(".text", 0) == ("sec", ".text", 12)


def test_names_prefer_functions_and_objects_over_labels_and_aliases():
    n = reloc_resolve.Names([(".text", 8, 0, ".L80100008", "STT_NOTYPE"), (".text", 8, 16, "func_80100008", "STT_FUNC"),
                             (".text", 8, 0, "LM3", "STT_NOTYPE")])
    assert n.at(".text", 8) == "func_80100008"
    assert n.at(".text", 12) == "func_80100008+0x4"
    assert n.at(".text", 24) == ".text+0x18"
    assert n.at(".rodata", 0) == ".rodata"


# --- jumps to labels, and addresses held as literals -----------------------------------------------------------

def jump_fn(expected, target="c"):
    lab = lambda n: (f".globl .L{n}\n" if expected else "") + f".L{n}:\n"  # noqa: E731
    return (".globl k\n.type k,@function\nk:\nbeqz $a0,.Lc\nnop\nj .L" + target + "\nnop\n" + lab("c") + "li $v0,1\njr $ra\nnop\n"
            + lab("d") + "li $v0,2\njr $ra\nnop\n.size k,.-k\n")


def test_jump_to_a_global_label_matches_the_resolved_jump(proj, capsys):
    proj.add("a", jump_fn(False), jump_fn(True))
    assert run(proj, capsys, "k")[0] == 0


def test_jump_to_another_label_is_a_difference(proj, capsys):
    proj.add("a", jump_fn(False, "d"), jump_fn(True))
    assert run(proj, capsys, "k")[0] == 1


def literal_fn(hi, lo):
    return f".globl m\n.type m,@function\nm:\nlui $at,{hi}\nlw $v0,{lo}($at)\nnop\njr $ra\nnop\n.size m,.-m\n"


def test_address_literal_equals_the_named_symbol(proj, capsys, monkeypatch):
    # 0x800DC780 = lui 0x800E, -0x3880
    proj.add("a", literal_fn("0x800e", "-0x3880"), array_fn("D_800DC780", "", "m"))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"D_800DC780": 0x800DC780}))
    assert run(proj, capsys, "m")[0] == 0


def test_address_literal_of_another_address_is_a_difference(proj, capsys, monkeypatch):
    proj.add("a", literal_fn("0x800e", "-0x387c"), array_fn("D_800DC780", "", "m"))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"D_800DC780": 0x800DC780}))
    assert run(proj, capsys, "m")[0] == 1


# --- finding 1: places are typed keys, names are only for display ---------------------------------------------

def item_fn(pad):
    """`h` loads `item`, a symbol this object defines in `.data` after `pad` words."""
    return (".globl h\n.type h,@function\nh:\nlui $at,%hi(item)\nlw $v0,%lo(item)($at)\nnop\njr $ra\nnop\n.size h,.-h\n"
            ".data\n" + ".word 0\n" * pad + ".globl item\n.type item,@object\nitem:\n.word 1\n.size item,4\n")


def test_same_name_at_different_offsets_is_a_difference(proj, capsys):
    proj.add("a", item_fn(0), item_fn(1))
    rc, out, _ = run(proj, capsys, "h")
    assert rc == 1 and "item" in out  # the same name, told apart by place


def test_same_name_at_the_same_offset_matches(proj, capsys):
    proj.add("a", item_fn(1), item_fn(1))
    assert run(proj, capsys, "h")[0] == 0


def test_a_defined_place_is_not_an_undefined_symbol_of_the_same_name(proj, capsys, monkeypatch):
    # ours defines `item`, the original's object names it undefined (and the linked ELF knows an address): different kinds
    ours = item_fn(0)
    theirs = array_fn("item", "", "h")
    proj.add("a", ours, theirs)
    rc, out, _ = run_h(proj, capsys, monkeypatch, linked(proj, {"item": 0x80100000}))
    assert rc == 1, out


STRINGS = ["", ".item", "_item", ".abc", "_abc", "abc", "Q", "QQ", "Q2E", "q", "a.b", "a_b", "a b", "@1", "@1+4", "%lo", "x\u00e9", ".text"]


def test_tokens_are_injective_and_outside_every_asm_differ_forgiveness():
    places = ([("sec", sec, off) for sec in STRINGS for off in (-4, 0, 1, 4, 0x10, 0x80000000)]
              + [("abs", a) for a in (0, 1, 4, 0x80100000, 0x80100004, 0xFFFFFFFF)]
              + [("und", n, a) for n in STRINGS for a in (-4, 0, 4, 0x1000)])
    toks = {}
    for p in places:
        t = reloc_resolve.token(p)
        assert t not in toks, (p, toks[t])
        toks[t] = p
        assert re.fullmatch(r"[A-Za-z0-9_]+", t), t  # no ".", no "@", no "%": nothing asm-differ forgives or reads
    # the friendly name in front never makes two places alike, whatever it is
    r = reloc_resolve.Resolver.__new__(reloc_resolve.Resolver)
    r.sec_names = reloc_resolve.Names([(".data", 4, 4, "item", "STT_OBJECT"), (".data", 8, 4, "item", "STT_OBJECT")])
    r.abs_names = reloc_resolve.Names([(None, 0x80100000, 4, "item", "STT_OBJECT")])
    every = set(places + [("sec", ".data", 4), ("sec", ".data", 8)])
    words = {r.text(p) for p in every}
    assert len(words) == len(every)
    assert all(re.fullmatch(r"[A-Za-z0-9_]+", w) for w in words)


def link_script(proj, obj, script, name="x.elf"):
    """The first function's bytes (offset 0 of `.text`) of `obj` linked with the linker script text `script`."""
    (proj / "x.ld").write_text(script)
    subprocess.run(["mipsel-linux-gnu-ld", "-T", str(proj / "x.ld"), "-e", "0", "-o", str(proj / name), str(obj)],
                   check=True, cwd=proj.root)
    with open(proj / name, "rb") as f:
        return ELFFile(f).get_section_by_name(".text").data()[:24]


PLACES_LD = ("SECTIONS { .text 0x80100000 : { *(.text) } abc 0x80200000 : { *(abc) } .abc 0x80300000 : { *(.abc) } "
             "_abc 0x80400000 : { *(_abc) } }\n")


def two_places_fn(section2):
    """`h` loads `.item` (section `abc`), then `_item` (a section named `section2`); both are global symbols."""
    return (".set noat\n.globl h\n.type h,@function\nh:\nlui $at,%hi(\".item\")\nlw $v0,%lo(\".item\")($at)\n"
            "lui $at,%hi(_item)\nlw $v0,%lo(_item)($at)\njr $ra\nnop\n.size h,.-h\n"
            f'.section abc,"aw"\n.globl ".item"\n".item": .word 1\n.section {section2},"aw"\n.globl _item\n_item: .word 2\n')


def test_three_places_with_alike_spellings_are_told_apart(proj, capsys):
    # `.item` in `abc`, then `_item` in `.abc` (original's object) or in `_abc` (ours): the 2nd place differs, and
    # linking each object with the same section placements gives different bytes
    proj.add("a", two_places_fn("_abc"), two_places_fn(".abc"))
    assert link_script(proj, proj / "build/a.o", PLACES_LD, "b.elf") != link_script(proj, proj / "expected/a.o", PLACES_LD, "e.elf")
    rc, out, _ = run(proj, capsys, "h")
    assert rc == 1, out


def test_the_same_three_places_match(proj, capsys):
    proj.add("a", two_places_fn(".abc"), two_places_fn(".abc"))
    assert link_script(proj, proj / "build/a.o", PLACES_LD, "b.elf") == link_script(proj, proj / "expected/a.o", PLACES_LD, "e.elf")
    assert run(proj, capsys, "h")[0] == 0


def at_fn(addend):
    """`h` loads the undefined symbol `@1` (an MWCC literal's spelling, which asm-differ forgives) plus `addend`."""
    return (f".set noat\n.globl h\n.type h,@function\nh:\nlui $at,%hi(\"@1\"{addend})\nlw $v0,%lo(\"@1\"{addend})($at)\n"
            "jr $ra\nnop\n.size h,.-h\n")


def test_an_mwcc_style_literal_symbol_with_another_addend_is_a_difference(proj, capsys):
    proj.add("a", at_fn(""), at_fn("+4"))
    script = 'SECTIONS { .text 0x80100000 : { *(.text) } }\n"@1" = 0x80200000;\n'
    assert link_script(proj, proj / "build/a.o", script, "b.elf") != link_script(proj, proj / "expected/a.o", script, "e.elf")
    rc, out, _ = run(proj, capsys, "h")
    assert rc == 1, out


def test_an_mwcc_style_literal_symbol_with_the_same_addend_matches(proj, capsys):
    proj.add("a", at_fn("+4"), at_fn("+4"))
    assert run(proj, capsys, "h")[0] == 0


# --- finding 2: only a current linked ELF, and only original-layout addresses -----------------------------------

def test_a_stale_linked_elf_is_not_used(proj, capsys, monkeypatch):
    # objects current, the link target needs rebuilding: the old map says sym = 0x800dc780 (the literal ours holds)
    proj.add("a", literal_fn("0x800e", "-0x3880"), array_fn("sym", "", "m"))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"sym": 0x800DC780}, stale=True))
    trust(monkeypatch, {"sym": 0x800DC780})
    rc, out, err = run(proj, capsys, "m")
    assert rc == 1, out
    assert "linked.o is out of date" in err and "compared by name" in err


def test_a_current_linked_elf_with_a_moved_symbol_is_a_difference(proj, capsys, monkeypatch):
    proj.add("a", literal_fn("0x800e", "-0x3880"), array_fn("sym", "", "m"))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"sym": 0x800DC784}))
    trust(monkeypatch, {"sym": 0x800DC784})
    rc, out, err = run(proj, capsys, "m")
    assert rc == 1 and "out of date" not in err


def test_a_current_linked_elf_with_the_literal_address_matches(proj, capsys, monkeypatch):
    proj.add("a", literal_fn("0x800e", "-0x3880"), array_fn("sym", "", "m"))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"sym": 0x800DC780}))
    trust(monkeypatch, {"sym": 0x800DC780})
    assert run(proj, capsys, "m")[0] == 0


def ld_link(proj, objs, base, defsyms=(), name="out.elf"):
    cmd = ["mipsel-linux-gnu-ld", "-Ttext", hex(base), "-e", "0", "-o", str(proj / name)]
    cmd += [f"--defsym={n}={v:#x}" for n, v in defsyms] + [str(o) for o in objs]
    subprocess.run(cmd, check=True, cwd=proj.root)
    return proj / name


def test_a_symbol_moved_by_the_build_is_not_an_original_address(proj, capsys, monkeypatch):
    # `func_80100008` is named for the address it had in the original; the build placed it at 0x80100010, so the
    # build's address is not the original's and must not be used: ours holds the literal 0x80100010
    sym = proj / "sym.o"
    assemble(sym, ".org 0x10\n.globl func_80100008\n.type func_80100008,@function\nfunc_80100008:\njr $ra\nnop\n")
    elf = ld_link(proj, [sym], 0x80100000)
    proj.add("a", literal_fn("0x8010", "0x10"), array_fn("func_80100008", "", "m"))
    proj.edges.append("build out.elf: cc sym.o\n")
    (proj / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n" + "".join(proj.edges))
    (proj / "sym.o").touch()
    os.utime(proj / "out.elf", (time.time() + 50, time.time() + 50))
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: elf)
    assert run(proj, capsys, "m")[0] == 1
    names = {s[3]: s[1] for s in reloc_resolve.linked_names(elf)}
    assert "func_80100008" not in names  # moved: dropped
    sym2 = proj / "sym2.o"
    assemble(sym2, ".org 0x8\n.globl func_80100008\n.type func_80100008,@function\nfunc_80100008:\njr $ra\nnop\n")
    assert "func_80100008" in {s[3] for s in reloc_resolve.linked_names(ld_link(proj, [sym2], 0x80100000, name="o2.elf"))}


def current_elf(proj, elf, source):
    """Make `elf` (linked from `source`, an object of the project) a Ninja output that is up to date."""
    proj.edges.append(f"build {elf.name}: cc {source.name}\n")
    (proj / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n" + "".join(proj.edges))
    source.touch()
    os.utime(elf, (time.time() + 50, time.time() + 50))


ALIAS_LD = ("SECTIONS { . = 0x80100000; .text : { *(.text) } }\nfunc_80100008 = ABSOLUTE(moved);\n"
            "plain_alias = 0x80100008;\n")


def moved_elf(proj, label_at=0x10):
    """An ELF where `moved` sits at 0x80100000+label_at, the linker defines the absolute `func_80100008 = moved` (a computed
    alias, named for the address 0x80100008) and the absolute `plain_alias = 0x80100008`."""
    obj = proj / "moved.o"
    assemble(obj, f".org {label_at:#x}\n.globl moved\nmoved:\njr $ra\nnop\n")
    (proj / "al.ld").write_text(ALIAS_LD)
    subprocess.run(["mipsel-linux-gnu-ld", "-T", str(proj / "al.ld"), "-e", "0", "-o", str(proj / "al.elf"), str(obj)],
                   check=True, cwd=proj.root)
    return proj / "al.elf", obj


def test_an_absolute_alias_of_a_moved_symbol_is_not_an_original_address(proj, capsys, monkeypatch):
    elf, obj = moved_elf(proj)  # `moved` is at 0x80100010; func_80100008 = 0x80100010 (absolute, computed)
    with open(elf, "rb") as f:
        sym = {s.name: s for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols()}["func_80100008"]
    assert sym["st_shndx"] == "SHN_ABS" and sym["st_value"] == 0x80100010
    assert "func_80100008" not in {p[3] for p in reloc_resolve.linked_names(elf)}
    # ours holds the literal 0x80100010, the original's object names func_80100008: whose original address 0x80100008
    # differs, as linking the original's object at that address says; so a difference
    proj.add("a", literal_fn("0x8010", "0x10"), array_fn("func_80100008", "", "m"))
    current_elf(proj, elf, obj)
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: elf)
    trust(monkeypatch, {})
    rc, out, err = run(proj, capsys, "m")
    assert rc == 1 and "out of date" not in err, out
    linked_o = ld_link(proj, [proj / "expected/a.o"], 0x80100000, [("func_80100008", 0x80100008)], name="orig.elf")
    ours = ld_link(proj, [proj / "build/a.o"], 0x80100000, name="ours.elf")
    text = lambda p: ELFFile(open(p, "rb")).get_section_by_name(".text").data()[:8]  # noqa: E731
    assert text(linked_o) != text(ours)


def test_an_absolute_symbol_is_trusted_only_at_the_address_the_original_definitions_give():
    # build the ELF by hand: only absolute symbols, so the check is the one in linked_names
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        src = Path(d) / "s.s"
        src.write_text("".join(f".globl {n}\n.set {n}, {a:#x}\n" for n, a in
                               {"sym": 0x80100100, "other": 0x80100200, "unknown": 0x80100300, "func_80100008": 0x80100008,
                                "func_80100010": 0x80100014}.items()))
        obj = Path(d) / "s.o"
        subprocess.run([AS, "-march=r3000", "-o", str(obj), str(src)], check=True)
        names = lambda orig: {p[3] for p in reloc_resolve.linked_names(obj, orig)}  # noqa: E731
        assert names({"sym": 0x80100100, "other": 0x80100204}) == {"sym", "func_80100008"}
        assert names(None) == {"func_80100008"}  # an address-named symbol agrees with its name, the rest is unknown
        assert "func_80100010" not in names({"func_80100010": 0x80100014})  # the name's address wins over the definition


def test_original_symbols_read_the_undefined_scripts_next_to_the_elf(tmp_path):
    ovl = tmp_path / "build/us/ovl"
    ovl.mkdir(parents=True)
    (ovl / "zz.elf").write_bytes(b"")
    (ovl / "zz.undefined_funcs_auto.txt").write_text("VSync = 0x80012345;\n")
    (ovl / "zz.undefined_syms_auto.txt").write_text("D_80100000 = 0x80100000; // type:u8\n")
    got = diff.original_symbols(tmp_path, {"base": "build/us/ovl/zz/a.c.o"})
    assert got == {"VSync": 0x80012345, "D_80100000": 0x80100000}


# --- finding 3: R_MIPS_26 addends, checked against GNU ld ----------------------------------------------------------

def linked_jal_target(proj, text, base=0x80100000, defsyms=()):
    """The target address ld puts in the `jal`/`j` at offset 0 of `text` (linked at `base`)."""
    obj = proj / "j.o"
    assemble(obj, text)
    elf = ld_link(proj, [obj], base, defsyms, name="j.elf")
    with open(elf, "rb") as f:
        e = ELFFile(f)
        sec = e.get_section_by_name(".text")
        w = int.from_bytes(sec.data()[:4], "little")
        return ((sec["sh_addr"] + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2), obj


@pytest.mark.parametrize("addend", ["", "+8", "-4", "-0x100", "+0x1000"])
def test_r26_against_an_undefined_symbol_matches_ld(proj, addend):
    s = 0x80100400
    want, obj = linked_jal_target(proj, f".globl f\nf:\njal target{addend}\nnop\n", defsyms=[("target", s)])
    o = reloc_resolve.Obj(obj)
    kind, name, a = o.target(".text", 0)
    assert (kind, name) == ("und", "target") and (s + a) & 0xFFFFFFFF == want


@pytest.mark.parametrize("addend", ["", "+8", "-4"])
def test_r26_against_a_global_label_matches_ld(proj, addend):
    # a global label defined in the object, spelled with an addend: ld applies the signed external rule
    text = f".globl f\nf:\njal lab{addend}\nnop\nnop\nnop\n.globl lab\nlab:\njr $ra\nnop\n"
    want, obj = linked_jal_target(proj, text)
    o = reloc_resolve.Obj(obj)
    kind, sec, off = o.target(".text", 0)
    assert kind == "sec" and sec == ".text" and 0x80100000 + off == want


@pytest.mark.parametrize("addend", ["", "+4", "+8"])
def test_r26_against_a_local_label_matches_ld(proj, addend):
    text = f".globl f\nf:\njal .Ll{addend}\nnop\nnop\nnop\n.Ll:\njr $ra\nnop\nnop\nnop\n"
    want, obj = linked_jal_target(proj, text)
    o = reloc_resolve.Obj(obj)
    kind, sec, off = o.target(".text", 0)
    assert kind == "sec" and sec == ".text" and 0x80100000 + off == want


def test_jal_minus_4_equals_the_alias_in_the_other_object(proj, capsys, monkeypatch):
    a = ".globl f\n.type f,@function\nf:\njal target-4\nnop\njr $ra\nnop\n.size f,.-f\n"
    b = ".globl f\n.type f,@function\nf:\njal alias\nnop\njr $ra\nnop\n.size f,.-f\n"
    proj.add("a", a, b)
    monkeypatch.setattr(diff, "linked_elf", lambda root, unit: linked(proj, {"target": 0x80100004, "alias": 0x80100000}))
    trust(monkeypatch, {"target": 0x80100004, "alias": 0x80100000})
    assert run(proj, capsys, "f")[0] == 0
