"""tools/diff.py and tools/reloc_resolve.py: relocations compared by the place they point at. A jump-table function
as the original's object spells it (global `.L<addr>` labels, PC16 relocations to them, the table's words relocated
against those labels) and as our C builds it (resolved branches, `.rodata` and `.text` plus an addend) must MATCH,
and every change of code, table entry or addend must not. Objects are assembled here; nothing needs game data."""
import re
import subprocess
import sys
from pathlib import Path

import pytest

from test_diff import AS, Proj, assemble, proj, run  # noqa: F401  (proj is a fixture)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import diff  # noqa: E402
import reloc_resolve  # noqa: E402

CASES = ("c0", "c1", "c2")


def switch(expected, table_sym="jtbl_f", entries=CASES, branch="def", lw_add="", tab_size=12, hi_add=""):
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
.globl jtbl_f
.type jtbl_f,@object
jtbl_f:
""" + "".join(f".word .L{c}\n" for c in entries) + f".size jtbl_f,{tab_size}\n"
    return body


def add(proj, built, expected=None):
    proj.add("a", built, switch(True) if expected is None else expected)


def verdict(proj, capsys, *extra):
    rc, out, err = run(proj, capsys, "f", *extra)
    return rc, out, err


def test_jump_table_function_matches(proj, capsys):
    add(proj, switch(False))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 0 and out == "diff: f (a): MATCH\n"


def test_jump_table_without_a_table_symbol_matches(proj, capsys):
    # our C does not name every table: the code then points at `.rodata` plus the table's offset
    add(proj, switch(False, table_sym=".Ltab").replace("jtbl_f:", ".Ltab:\njtbl_f:"))
    rc, out, _ = verdict(proj, capsys)
    assert rc == 0, out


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
    assert out.splitlines()[-1].startswith("diff: f (a): ")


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

def linked(proj, symbols):
    """A tiny object whose absolute symbols stand for the linked ELF's: {name: address}."""
    text = "".join(f".globl {n}\n.set {n}, {a:#x}\n" for n, a in symbols.items())
    path = proj / "linked.o"
    src = proj / "linked.s"
    src.write_text(text)
    subprocess.run([AS, "-march=r3000", "-o", str(path), str(src)], check=True)
    return path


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
