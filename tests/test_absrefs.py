"""tools/absrefs.py, the shift census and tripwire: each category is detected in a tiny object assembled here (an
absolute-symbol relocation, an unrelocated word, a lui pair, a lone lui, a half-relocated pair, an unrelocated jump,
a $gp literal); a lui shared by several partners classifies EVERY partner (one class: a group; different classes: a
lui-conflict); a relocated high half with a literal low half is a lo-literal whose target is read from the LINKED image
(real `ld`: local, absolute and linker-placed symbols, addends, `ori` vs `addiu`; without the link it is `unresolved` and
counts as main); a relocated word or pair and a value outside the ranges are not flagged; targets are classified (main
section, overlay windows, hardware); the tripwire fails on an increase, an unlisted object and an unlisted category,
notes a decrease and passes on equal; a `not_address` entry excludes a site only while its kind, instructions, partner
offsets and EVERY partner's target match; the list is validated (exit 2, one line, no traceback); the CLI's exit codes
on a miniature build tree. Nothing needs game data."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import absrefs  # noqa: E402

AS, LD = "mipsel-linux-gnu-as", "mipsel-linux-gnu-ld"
pytestmark = pytest.mark.skipif(shutil.which(AS) is None or shutil.which(LD) is None,
                                reason="needs the mipsel binutils")

LAYOUT = absrefs.Layout(
    [("rodata", 0x80010000, 0x80011000), ("text", 0x80011000, 0x80020000), ("data", 0x80020000, 0x80030000),
     ("sdata", 0x80030000, 0x80031000), ("bss", 0x80031000, 0x80040000)],
    [("shl", 0x80040000, 0x80100000), ("stage", 0x80100000, 0x80180000), ("support", 0x80180000, 0x80200000)],
    gp=0x80030000)


OPEN_END = "\n# OPEN_END\n"


def assemble(tmp_path, name, src):
    s = tmp_path / f"{name}.s"
    if OPEN_END not in src:     # close the last function: a live register at the end of .text is counted (strict)
        src += "\n.set noreorder\n.text\n jr $ra\n nop\n"
    s.write_text(src)
    o = tmp_path / f"{name}.o"
    subprocess.run([AS, "-march=r3000", "-o", str(o), str(s)], check=True)
    return o


def sites(tmp_path, src, segment="main", abs_syms=None, layout=LAYOUT):
    return absrefs.scan_object(assemble(tmp_path, "o", src), layout, segment, abs_syms)


def link(tmp_path, src, script, name="o"):
    """Assemble `src`, link it with the linker script `script` (a SECTIONS block and symbol assignments) and return
    (object path, Linked image): the way the unit's own link would place it, so its map and ELF are real."""
    obj = assemble(tmp_path, name, src)
    (tmp_path / "s.ld").write_text(script)
    subprocess.run([LD, "-T", "s.ld", "-Map", "o.map", "-o", "o.elf", obj.name], cwd=tmp_path, check=True,
                   capture_output=True)
    return obj, absrefs.Linked(tmp_path / "o.elf", absrefs.parse_map(tmp_path / "o.map"))


def linked_sites(tmp_path, src, script, segment="main", abs_syms=None, layout=LAYOUT):
    obj, image = link(tmp_path, src, script)
    return absrefs.scan_object(obj, layout, segment, abs_syms, image.word_resolver(obj.name))


def kinds(found):
    return sorted((s["kind"], s["class"]) for s in found)


# --- categories ----------------------------------------------------------------------------------

def test_abs_symbol_relocations_by_type(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $a0,%hi(D_80020010)
    lw $v0,%lo(D_80020010)($a0)
    lw $v1,%gp_rel(D_80030004)($gp)
    jr $ra
    nop
.data
    .word D_80010100
    .word elsewhere
""", abs_syms={"D_80020010": 0x80020010, "D_80030004": 0x80030004, "D_80010100": 0x80010100})
    assert sorted((s["kind"], s["class"], s["reloc"], s["symbol"]) for s in found) == [
        ("abs-sym", "data", "R_MIPS_HI16", "D_80020010"), ("abs-sym", "data", "R_MIPS_LO16", "D_80020010"),
        ("abs-sym", "rodata", "R_MIPS_32", "D_80010100"), ("abs-sym", "sdata", "R_MIPS_GPREL16", "D_80030004")]
    assert all(s["main"] for s in found)


def test_unrelocated_words_are_sites_relocated_and_foreign_values_are_not(tmp_path):
    found = sites(tmp_path, """
.data
here:
    .word 0x80021000          # main data, no relocation
    .word here                # relocated: follows the link
    .word 0x12345678          # not an address
    .word 0x80300000          # past RAM
    .word 0x80000004          # below main
    .word 0x1F801810          # hardware
    .word 0x800F0000          # shl window
""")
    assert kinds(found) == [("word", "data"), ("word", "hardware"), ("word", "shl-window")]
    assert [s["offset"] for s in found if s["class"] == "data"] == [0]
    assert [s["main"] for s in sorted(found, key=lambda s: s["offset"])] == [True, False, False]


@pytest.mark.parametrize("partner,op", [
    ("ori $v0,$v0,0x2000", "ori"), ("addiu $v0,$v0,0x2000", "addiu"), ("lw $v1,0x2000($v0)", "lw"),
    ("lhu $v1,0x2000($v0)", "lhu"), ("sw $v1,0x2000($v0)", "sw"), ("sb $v1,0x2000($v0)", "sb")])
def test_lui_pair_target_and_partner(tmp_path, partner, op):
    found = sites(tmp_path, f"""
.set noreorder
.text
f:  lui $v0,0x8002
    {partner}
    jr $ra
    nop
""")
    assert len(found) == 1
    s = found[0]
    assert (s["kind"], s["class"], s["target"], s["offset"]) == ("lui", "data", 0x80022000, 0)
    assert s["partners"] == [{"offset": 4, "op": op, "reloc": False, "target": 0x80022000, "class": "data",
                              "main": True}]
    assert s["refs"] == 1


def test_lui_shared_by_partners_of_one_class_is_one_group_counting_every_partner(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8003
    lw $v1,-0x10($v0)
    sw $v1,-0x20($v0)
    jr $ra
    nop
""")
    assert len(found) == 1 and found[0]["kind"] == "lui" and found[0]["refs"] == 2
    assert [(p["offset"], p["target"], p["class"], p["main"]) for p in found[0]["partners"]] == [
        (4, 0x8002FFF0, "data", True), (8, 0x8002FFE0, "data", True)]
    assert found[0]["target"] == 0x8002FFF0 and found[0]["class"] == "data"


@pytest.mark.parametrize("first,second", [("0x10", "-0x10"), ("-0x10", "0x10")])
def test_shared_high_half_into_main_and_a_window_is_a_conflict_in_either_order(tmp_path, first, second):
    # imm 0x8004: 0x80040010 is the shl window, 0x8003FFF0 is main's bss
    found = sites(tmp_path, f"""
.set noreorder
.text
f:  lui $v0,0x8004
    lw $v1,{first}($v0)
    sw $v1,{second}($v0)
    jr $ra
    nop
""")
    assert len(found) == 1
    s = found[0]
    assert s["kind"] == "lui-conflict" and s["main"] is True and s["class"] == "bss+shl-window"
    assert s["refs"] == 1                                # only the main-targeting partner counts
    by_offset = {p["offset"]: p for p in s["partners"]}
    assert sorted((p["class"], p["main"]) for p in by_offset.values()) == [("bss", True), ("shl-window", False)]
    assert {p["target"] for p in by_offset.values()} == {0x80040010, 0x8003FFF0}
    assert absrefs.tally([dict(s, unit="main", object="a.o")]) == {("main", "a.o", "lui-conflict.bss+shl-window"): 1}


def test_shared_high_half_into_two_main_sections_is_a_conflict(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8003
    lw $v1,-0x10($v0)         # data
    sw $v1,0x24($v0)          # sdata
    lw $a1,0x30($v0)          # sdata
    jr $ra
    nop
""")
    assert len(found) == 1
    s = found[0]
    assert (s["kind"], s["class"], s["main"], s["refs"]) == ("lui-conflict", "data+sdata", True, 3)
    assert [(p["target"], p["class"]) for p in s["partners"]] == [
        (0x8002FFF0, "data"), (0x80030024, "sdata"), (0x80030030, "sdata")]


def test_shared_high_half_conflict_between_windows_is_not_a_main_site(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8010
    lw $v1,-0x10($v0)         # shl window
    sw $v1,0x10($v0)          # stage window
    jr $ra
    nop
""")
    assert [(s["kind"], s["main"], s["class"]) for s in found] == [("lui-conflict", False, "shl-window+stage-window")]
    assert absrefs.tally([dict(found[0], unit="main", object="a.o")]) == {}


def test_partner_in_a_branch_delay_slot_is_found(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $a2,0x8002
    j g
    ori $a2,$a2,0x1234
g:  jr $ra
    nop
""")
    assert [(s["kind"], s["target"]) for s in found] == [("lui", 0x80021234)]


def test_lone_lui_overwritten_register_and_unrelated_pages(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8003            # no partner before the register is overwritten
    li $v0,5
    lui $v1,0x7FFF            # not a page of interest
    ori $v1,$v1,0x10
    jr $ra
    nop
""")
    assert [(s["kind"], s["class"], s["target"]) for s in found] == [("lui-only", "sdata", 0x80030000)]


def test_relocated_pairs_are_not_flagged_and_a_half_relocated_one_is_read_from_the_link(tmp_path):
    assert sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,%hi(lab)
    lw $v1,%lo(lab)($v0)
    jr $ra
    nop
.data
lab: .word 0
""") == []
    src = """
.set noreorder
.text
f:  lui $v0,0x8002
    lw $v1,%lo(lab)($v0)
    jr $ra
    nop
.data
lab: .word 0
"""
    # linked: the relocated partner forms 0x8002 + the low half `lab` really got (0x1000 here) = 0x80021000
    found = linked_sites(tmp_path, src, "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80021000 : { *(.data) } }\n")
    assert [(s["kind"], s["class"], s["main"], s["target"]) for s in found] == [("lui-mixed", "data", True, 0x80021000)]
    p = found[0]["partners"][0]
    assert (p["reloc"], p["target"], p["class"], p["main"]) == (True, 0x80021000, "data", True)
    assert found[0]["refs"] == 1
    assert absrefs.identity(found[0]) is None          # a relocated partner is not a literal: nothing can bind to it
    # without the link nothing is asserted about the relocated partner: unresolved, counted as main
    found = sites(tmp_path, src)
    assert [(s["kind"], s["class"], s["main"], s["target"]) for s in found] == [("lui-mixed", "unresolved", True, None)]
    p = found[0]["partners"][0]
    assert (p["reloc"], p["target"], p["class"], p["main"]) == (True, None, "unresolved", True)
    assert absrefs.tally([dict(found[0], unit="main", object="a.o")]) == {("main", "a.o", "lui-mixed.unresolved"): 1}


def test_identity_binds_every_literal_partners_formed_value_in_order_and_is_none_with_a_relocated_one(tmp_path):
    found = linked_sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8002
    ori $v1,$v0,0x1234
    lw $a0,0x2000($v0)
    lw $a1,%lo(lab)($v0)
    jr $ra
    nop
.data
lab: .word 0
""", "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80023000 : { *(.data) } }\n")
    assert absrefs.identity(found[0]) is None
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $v0,0x8002
    ori $v1,$v0,0x1234
    lw $a0,0x2000($v0)
    jr $ra
    nop
""")
    assert absrefs.identity(found[0]) == ("lui", ["lui", "ori", "lw"], [4, 8], [0x80021234, 0x80022000])


RELOCATED_HI = """
.set noreorder
.text
f:  lui $a0,%hi(D_80020010)
    lw $v0,%lo(D_80020010)($a0)       # symbolic low half
    lw $v1,0x20($a0)                  # literal low half under the relocated high half
    jr $ra
    nop
"""


ABS_LINK = "D_80020010 = 0x80020010;\nSECTIONS { .text 0x80011000 : { *(.text) } }\n"


def test_relocated_high_half_with_a_literal_low_half_is_a_lo_literal(tmp_path):
    found = linked_sites(tmp_path, RELOCATED_HI, ABS_LINK, abs_syms={"D_80020010": 0x80020010})
    lits = [s for s in found if s["kind"] == "lo-literal"]
    assert len(lits) == 1
    s = lits[0]
    assert (s["offset"], s["hi_offset"], s["op"], s["symbol"], s["target"], s["class"], s["main"]) == (
        8, 0, "lw", "D_80020010", 0x80020020, "data", True)
    # the relocations themselves are the usual abs-sym sites: hi16 and lo16
    assert sorted((x["reloc"], x["offset"]) for x in found if x["kind"] == "abs-sym") == [
        ("R_MIPS_HI16", 0), ("R_MIPS_LO16", 4)]
    assert absrefs.tally([dict(x, unit="main", object="a.o") for x in found]) == {
        ("main", "a.o", "abs-sym.data"): 2, ("main", "a.o", "lo-literal.data"): 1}


def test_fully_relocated_pair_on_an_absolute_symbol_has_no_lo_literal(tmp_path):
    found = linked_sites(tmp_path, RELOCATED_HI.replace("0x20($a0)", "%lo(D_80020010)($a0)"), ABS_LINK,
                         abs_syms={"D_80020010": 0x80020010})
    assert sorted(s["kind"] for s in found) == ["abs-sym"] * 3


def test_relocated_high_half_on_a_linker_placed_symbol_is_classified_from_the_link(tmp_path):
    src = RELOCATED_HI.replace("D_80020010", "lab") + ".data\nlab: .word 0\n"
    for segment, base, want in (("main", 0x80021000, (True, "data")), ("stage", 0x80021000, (True, "data")),
                                ("stage", 0x80101000, (False, "own-window")),
                                ("main", 0x80101000, (False, "stage-window"))):
        script = f"SECTIONS {{ .text 0x80011000 : {{ *(.text) }} .data 0x{base:x} : {{ *(.data) }} }}\n"
        found = linked_sites(tmp_path, src, script, segment=segment)
        assert [(s["kind"], s["target"], s["main"], s["class"]) for s in found] == [
            ("lo-literal", ((base + 0x8000) >> 16 << 16) + 0x20, want[0], want[1])], (segment, base)   # page + literal


def test_overlay_local_symbol_near_the_main_shl_boundary_with_a_negative_literal_lands_in_main(tmp_path):
    # `lab` sits just above the boundary (0x80040000): the high half is 0x8004, the literal -0x200 goes back into bss
    src = """
.set noreorder
.text
f:  lui $a0,%hi(lab)
    lw $v0,%lo(lab)($a0)
    lw $v1,-0x200($a0)
    jr $ra
    nop
.data
lab: .word 0
"""
    script = "SECTIONS { .text 0x80041000 : { *(.text) } .data 0x80040100 : { *(.data) } }\n"
    found = linked_sites(tmp_path, src, script, segment="shl")
    assert [(s["kind"], s["target"], s["main"], s["class"]) for s in found] == [
        ("lo-literal", 0x8003FE00, True, "bss")]
    assert absrefs.tally([dict(found[0], unit="shl_02", object="a.o")]) == {("shl_02", "a.o", "lo-literal.bss"): 1}


def test_absolute_symbol_with_a_nonzero_addend_crossing_the_boundary_follows_the_link(tmp_path):
    # D is in the shl window, but %hi(D-0x10000) links as 0x8003: the literal low half then forms a main address
    src = """
.set noreorder
.text
f:  lui $a0,%hi(D-0x10000)
    lw $v0,%lo(D-0x10000)($a0)
    lw $v1,0x10($a0)
    jr $ra
    nop
"""
    script = "D = 0x80040000;\nSECTIONS { .text 0x80041000 : { *(.text) } }\n"
    found = linked_sites(tmp_path, src, script, segment="shl", abs_syms={"D": 0x80040000})
    lit = [s for s in found if s["kind"] == "lo-literal"]
    assert [(s["target"], s["main"], s["class"]) for s in lit] == [(0x80030010, True, "sdata")]
    # the symbol itself is a window address, but both of its relocations link to main (sdata): abs-sym-cross
    cross = [s for s in found if s["kind"] == "abs-sym-cross"]
    assert sorted((s["reloc"], s["target"], s["symbol_target"], s["main"], s["class"]) for s in cross) == [
        ("R_MIPS_HI16", 0x80030000, 0x80040000, True, "sdata"), ("R_MIPS_LO16", 0x80030000, 0x80040000, True, "sdata")]
    assert not [s for s in found if s["kind"] == "abs-sym"]
    assert absrefs.tally([dict(s, unit="shl_02", object="a.o") for s in found]) == {
        ("shl_02", "a.o", "lo-literal.sdata"): 1, ("shl_02", "a.o", "abs-sym-cross.sdata"): 2}


def test_ori_is_zero_extended_and_addiu_sign_extended_at_0x8000(tmp_path):
    src = """
.set noreorder
.text
f:  lui $a0,%hi(D)
    lw $v0,%lo(D)($a0)
    ori $v1,$a0,0x8000
    addiu $v1,$a0,0x8000
    jr $ra
    nop
"""
    script = "D = 0x80040000;\nSECTIONS { .text 0x80041000 : { *(.text) } }\n"
    found = linked_sites(tmp_path, src, script, abs_syms={"D": 0x80040000})
    assert sorted((s["op"], s["target"], s["main"], s["class"]) for s in found if s["kind"] == "lo-literal") == [
        ("addiu", 0x80038000, True, "bss"), ("ori", 0x80048000, False, "shl-window")]


def test_literal_lui_with_a_relocated_negative_low_half_lands_in_main_bss_below_the_shl_boundary(tmp_path):
    # `lui 0x8004` alone is the shl window; the relocated partner's linked low half is -0x200, so the group forms
    # 0x8003FE00 (bss): a main reference, whichever way the symbol is defined
    for sym, script in (("D-0x200", "D = 0x80040000;\nSECTIONS { .text 0x80041000 : { *(.text) } }\n"),
                        ("lab", "SECTIONS { .text 0x80041000 : { *(.text) } .data 0x8003FE00 : { *(.data) } }\n")):
        src = f"""
.set noreorder
.text
f:  lui $a0,0x8004
    lw $v0,%lo({sym})($a0)
    jr $ra
    nop
.data
lab: .word 0
"""
        found = linked_sites(tmp_path, src, script, segment="shl", abs_syms={"D": 0x80040000})
        grp = [s for s in found if not s["kind"].startswith("abs-sym")]
        assert [(s["kind"], s["target"], s["main"], s["class"], s["refs"]) for s in grp] == [
            ("lui-mixed", 0x8003FE00, True, "bss", 1)], sym
        assert grp[0]["partners"][0]["target"] == 0x8003FE00
        assert absrefs.tally([dict(s, unit="shl_02", object="a.o") for s in grp]) == {
            ("shl_02", "a.o", "lui-mixed.bss"): 1}
        # the page alone would have said "shl window, not main"
        assert LAYOUT.classify(0x8004 << 16, "shl") == (False, "own-window")


def test_relocated_partner_ori_is_zero_extended_and_addiu_sign_extended_at_0x8000(tmp_path):
    src = """
.set noreorder
.text
f:  lui $a0,0x8004
    ori $v1,$a0,%lo(D)
    jr $ra
    nop
g:  lui $a1,0x8004
    addiu $v1,$a1,%lo(D)
    jr $ra
    nop
"""
    script = "D = 0x80008000;\nSECTIONS { .text 0x80041000 : { *(.text) } }\n"
    found = linked_sites(tmp_path, src, script, segment="main", abs_syms={"D": 0x80008000})
    # D's own low half is 0x8000: ori forms 0x80048000 (shl window, not main, not a site of the main list), addiu forms
    # 0x80038000 (bss, main)
    assert sorted((s["kind"], s["partners"][0]["op"], s["target"], s["main"], s["class"])
                  for s in found if "partners" in s) == [
        ("lui-mixed", "addiu", 0x80038000, True, "bss"), ("lui-mixed", "ori", 0x80048000, False, "shl-window")]
    assert absrefs.tally([dict(s, unit="main", object="a.o") for s in found if "partners" in s]) == {
        ("main", "a.o", "lui-mixed.bss"): 1}
    # the same `lui` shared by both: one patch cannot repair them, a conflict (bss + shl-window)
    both = linked_sites(tmp_path, """
.set noreorder
.text
f:  lui $a0,0x8004
    ori $v1,$a0,%lo(D)
    addiu $v0,$a0,%lo(D)
    jr $ra
    nop
""", script, segment="main", abs_syms={"D": 0x80008000})
    grp = [s for s in both if "partners" in s]
    assert [(s["kind"], s["class"], s["main"], s["refs"]) for s in grp] == [("lui-conflict", "bss+shl-window", True, 1)]
    assert [(p["op"], p["target"]) for p in grp[0]["partners"]] == [("ori", 0x80048000), ("addiu", 0x80038000)]


def test_mixed_group_partners_are_classified_one_by_one_and_unresolved_ones_are_main(tmp_path):
    src = """
.set noreorder
.text
f:  lui $a0,0x8003
    lw $v0,0x2000($a0)                 # literal: 0x80032000 bss
    lw $v1,%lo(lab)($a0)               # relocated
    jr $ra
    nop
.data
lab: .word 0
"""
    # linked low half 0x1000 (lab at 0x80031000): bss too, so one class: a plain mixed group of two references
    script = "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80031000 : { *(.data) } }\n"
    found = linked_sites(tmp_path, src, script)
    assert [(s["kind"], s["class"], s["refs"]) for s in found] == [("lui-mixed", "bss", 2)]
    assert [(p["reloc"], p["target"], p["class"]) for p in found[0]["partners"]] == [
        (False, 0x80032000, "bss"), (True, 0x80031000, "bss")]
    # relocated partner linked into sdata (0x80030010): a different class from the literal one: a conflict
    found = linked_sites(tmp_path, src, "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80030010 : { *(.data) } }\n")
    assert [(s["kind"], s["class"], s["main"], s["refs"]) for s in found] == [("lui-conflict", "bss+sdata", True, 2)]
    # no link: the relocated partner is unresolved (main): a conflict with the literal bss one, both counted
    found = sites(tmp_path, src)
    assert [(s["kind"], s["class"], s["main"], s["refs"]) for s in found] == [
        ("lui-conflict", "bss+unresolved", True, 2)]
    assert [(p["target"], p["class"], p["main"]) for p in found[0]["partners"]] == [
        (0x80032000, "bss", True), (None, "unresolved", True)]
    assert absrefs.identity(found[0]) is None


def test_mixed_partner_the_link_cannot_resolve_is_unresolved_and_counts_as_main(tmp_path):
    src = """
.set noreorder
.text
f:  lui $a0,0x8004
    lw $v1,%lo(lab)($a0)
    jr $ra
    nop
.data
lab: .word 0
"""
    obj, image = link(tmp_path, src, "SECTIONS { .text 0x80041000 : { *(.text) } .data 0x80040100 : { *(.data) } }\n")
    resolved = absrefs.scan_object(obj, LAYOUT, "shl", None, image.word_resolver(obj.name))
    assert [(s["kind"], s["target"], s["main"], s["class"]) for s in resolved] == [
        ("lui-mixed", 0x80040100, False, "own-window")]                       # the link says: not main
    missing = absrefs.Linked(tmp_path / "nope.elf", absrefs.parse_map(tmp_path / "o.map"))
    unmapped = absrefs.Linked(tmp_path / "o.elf", {})
    wrong_word = absrefs.Linked(tmp_path / "o.elf", {("o.o", ".text"): 0x80041004})     # another instruction there
    for word_at in (None, lambda section, offset: None, missing.word_resolver("o.o"), unmapped.word_resolver("o.o"),
                    wrong_word.word_resolver("o.o")):
        found = absrefs.scan_object(obj, LAYOUT, "shl", None, word_at)
        assert [(s["kind"], s["target"], s["main"], s["class"], s["refs"]) for s in found] == [
            ("lui-mixed", None, True, "unresolved", 1)]
        assert absrefs.tally([dict(found[0], unit="shl_02", object="a.o")]) == {
            ("shl_02", "a.o", "lui-mixed.unresolved"): 1}


def test_lo_literal_without_the_link_is_unresolved_and_counts_as_main(tmp_path):
    obj, image = link(tmp_path, RELOCATED_HI.replace("D_80020010", "lab") + ".data\nlab: .word 0\n",
                      "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80021000 : { *(.data) } }\n")
    resolved = absrefs.scan_object(obj, LAYOUT, "stage", None, image.word_resolver(obj.name))
    assert [(s["target"], s["class"]) for s in resolved] == [(0x80020020, "data")]
    assert absrefs.identity(resolved[0]) == ("lo-literal", ["lw"], [], [0x80020020])      # resolved: a number
    missing = absrefs.Linked(tmp_path / "nope.elf", absrefs.parse_map(tmp_path / "o.map"))
    unmapped = absrefs.Linked(tmp_path / "o.elf", {})
    shifted = absrefs.Linked(tmp_path / "o.elf", {("o.o", ".text"): 0x80011004})        # not a lui there
    for word_at in (None, lambda section, offset: None, missing.word_resolver("o.o"), unmapped.word_resolver("o.o"),
                  shifted.word_resolver("o.o")):
        found = absrefs.scan_object(obj, LAYOUT, "stage", None, word_at)              # from an overlay: still main
        assert [(s["kind"], s["target"], s["main"], s["class"]) for s in found] == [
            ("lo-literal", None, True, "unresolved")]
        assert absrefs.tally([dict(found[0], unit="st00", object="a.o")]) == {("st00", "a.o", "lo-literal.unresolved"): 1}
    assert absrefs.identity(found[0]) is None


def test_unrelocated_jump_and_gp_literal(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  .word 0x0C004004          # jal 0x80010010, no relocation
    nop
    lw $v0,8($gp)
    lw $v0,%gp_rel(lab)($gp)  # relocated
    jal g                     # relocated
    nop
g:  jr $ra
    nop
.sdata
lab: .word 0
""")
    assert sorted((s["kind"], s["class"], s["target"]) for s in found) == [
        ("gp-literal", "sdata", 0x80030008), ("jump", "rodata", 0x80010010)]


def test_targets_are_classified_by_window_and_source_segment():
    c = LAYOUT.classify
    assert c(0x80010000, "stage") == (True, "rodata") and c(0x8003FFFF, "stage") == (True, "bss")
    assert c(0x80040000, "stage") == (False, "shl-window") and c(0x80040000, "shl") == (False, "own-window")
    assert c(0x80100000, "stage") == (False, "own-window") and c(0x80100000, "main") == (False, "stage-window")
    assert c(0x801F0000, "main") == (False, "support-window")
    assert c(0xBF801070, "main") == (False, "hardware") and c(0x1F800010, "main") == (False, "hardware")
    assert c(0x80000004, "main") is None and c(0x80200000, "main") is None and c(0x1F810000, "main") is None
    assert c(0x80050000, "main", ) == (False, "shl-window")
    hole = absrefs.Layout([("bss", 0x80010000, 0x80020000)], [("shl", 0x80030000, 0x80100000)])
    assert hole.classify(0x80025000, "main") == (False, "ram-other")


# --- the list and the tripwire -----------------------------------------------------------------

def counts(**per_object):
    return {("main", obj, cat): n for obj, cats in per_object.items() for cat, n in cats.items()}


def site(unit="main", obj="a.o", kind="word", cls="data", main=True, **extra):
    return dict({"unit": unit, "object": obj, "kind": kind, "class": cls, "main": main}, **extra)


def test_tally_counts_main_targets_only_and_leaves_excluded_sites_out():
    t = absrefs.tally([site(), site(), site(kind="lui", cls="bss"), site(cls="shl-window", main=False),
                       site(excluded="a multiplier")])
    assert t == {("main", "a.o", "word.data"): 2, ("main", "a.o", "lui.bss"): 1}


def test_compare_passes_on_equal_fails_on_increase_and_new_entries_notes_decrease():
    acked = counts(**{"a.o": {"word.data": 3, "lui.bss": 2}})
    assert absrefs.compare(acked, acked) == ([], [])

    fails, notes = absrefs.compare(counts(**{"a.o": {"word.data": 4, "lui.bss": 2}}), acked)
    assert len(fails) == 1 and "word.data has 4" in fails[0] and "acknowledged 3" in fails[0] and notes == []

    fails, notes = absrefs.compare(counts(**{"a.o": {"word.data": 3, "lui.bss": 2, "jump.text": 1}}), acked)
    assert len(fails) == 1 and "jump.text" in fails[0] and "not listed" in fails[0]

    fails, notes = absrefs.compare(counts(**{"a.o": {"word.data": 3, "lui.bss": 2}, "new.o": {"word.bss": 1}}), acked)
    assert len(fails) == 1 and "new.o" in fails[0] and "not listed" in fails[0]

    fails, notes = absrefs.compare(counts(**{"a.o": {"word.data": 2, "lui.bss": 2}}), acked)
    assert fails == [] and len(notes) == 1 and "word.data has 2" in notes[0] and "lower the list" in notes[0]

    fails, notes = absrefs.compare({}, acked)       # the object is gone: two notes, no failure
    assert fails == [] and len(notes) == 2


def entry(**kw):
    return dict({"kind": "lui", "insns": ["lui", "ori"], "partner_offsets": [0xC118], "targets": [0x80020009],
                 "note": "a multiplier"}, **kw)


def write_list(tmp_path, text):
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config/shift_acknowledged.us.yaml").write_text(text)


def test_list_round_trips_and_holds_counts_never_values(tmp_path):
    c = {("main", "src/a.o", "word.data"): 3, ("main", "src/a.o", "abs-sym.bss"): 12, ("st00", "src/b.o", "lui.bss"): 1,
         ("main", "src/a.o", "lui-conflict.bss+shl-window"): 1, ("main", "src/a.o", "lo-literal.linked"): 2}
    na = {("main", "src/a.o", ".text", 0xC114): entry(),
          ("main", "src/a.o", ".data", 0x10): entry(kind="word", insns=[], partner_offsets=[], targets=[0x80021000]),
          ("main", "src/a.o", ".text", 0x20): entry(insns=["lui", "lw", "ori"], partner_offsets=[0x24, 0x28],
                                                    targets=[0x80021000, 0x80021234]),
          ("main", "src/a.o", ".text", 0x40): entry(kind="lo-literal", insns=["lw"], partner_offsets=[],
                                                    targets=[0x80020020])}
    text = absrefs.render_ack(c, "us", na)
    write_list(tmp_path, text)
    assert absrefs.load_ack(tmp_path, "us") == (c, na)
    assert text.index("  main:") < text.index("  st00:")
    assert "0x80" not in text.split("units:")[1].split("not_address")[0]
    assert absrefs.load_ack(tmp_path, "us") == absrefs.parse_ack(yaml.safe_load(text), "x")


BAD_LISTS = {
    "top-level list": "- a\n- b\n",
    "empty file": "",
    "scalar top level": "units\n",
    "no units": "not_address: []\n",
    "unknown key": "units: {}\nunit: {}\n",
    "units scalar": "units: wrong\n",
    "units list": "units: []\n",
    "unit not a mapping": "units:\n  main: 3\n",
    "unit empty": "units:\n  main:\n",
    "object not a mapping": "units:\n  main:\n    a.o: 3\n",
    "bool count": "units:\n  main:\n    a.o: {word.data: true}\n",
    "float count": "units:\n  main:\n    a.o: {word.data: 1.5}\n",
    "string count": "units:\n  main:\n    a.o: {word.data: '3'}\n",
    "negative count": "units:\n  main:\n    a.o: {word.data: -1}\n",
    "bad category": "units:\n  main:\n    a.o: {wrd.data: 1}\n",
    "category without class": "units:\n  main:\n    a.o: {word: 1}\n",
    "not_address scalar": "units: {}\nnot_address: 3\n",
    "not_address mapping": "units: {}\nnot_address: {a: b}\n",
    "entry scalar": "units: {}\nnot_address: [3]\n",
    "entry missing fields": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4}\n",
    "entry old format": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, note: x}\n",
    "entry extra field": "units: {}\nnot_address:\n  - " + "{unit: main, object: a.o, section: .text, offset: 4, kind: word, "
                        "insns: [], partner_offsets: [], targets: [5], note: x, more: 1}\n",
    "entry bool offset": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: true, "
                         "kind: word, insns: [], partner_offsets: [], targets: [5], note: x}\n",
    "entry old single target": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                               "kind: word, insns: [], partner_offsets: [], target: 5, note: x}\n",
    "entry targets scalar": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                            "kind: word, insns: [], partner_offsets: [], targets: 5, note: x}\n",
    "entry targets empty": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                           "kind: word, insns: [], partner_offsets: [], targets: [], note: x}\n",
    "entry targets bool": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                          "kind: word, insns: [], partner_offsets: [], targets: [true], note: x}\n",
    "entry targets unknown word": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                                  "kind: word, insns: [], partner_offsets: [], targets: [linked], note: x}\n",
    "entry targets reloc": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                           "kind: lui-mixed, insns: [lui, lw], partner_offsets: [8], targets: [reloc], note: x}\n",
    "entry targets unresolved": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                                "kind: lo-literal, insns: [lw], partner_offsets: [], targets: [unresolved], note: x}\n",
    "entry one partner reloc": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                               "kind: lui-mixed, insns: [lui, lw, ori], partner_offsets: [8, 12], "
                               "targets: [0x80021000, reloc], note: x}\n",
    "entry negative target": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                             "kind: word, insns: [], partner_offsets: [], targets: [-5], note: x}\n",
    "entry bad kind": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                      "kind: constant, insns: [], partner_offsets: [], targets: [5], note: x}\n",
    "entry insns scalar": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                          "kind: word, insns: lui, partner_offsets: [], targets: [5], note: x}\n",
    "entry partner offsets not ints": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, "
                                      "offset: 4, kind: lui, insns: [lui, ori], partner_offsets: [x], targets: [5], note: x}\n",
    "entry empty note": "units: {}\nnot_address:\n  - {unit: main, object: a.o, section: .text, offset: 4, "
                        "kind: word, insns: [], partner_offsets: [], targets: [5], note: ''}\n",
    "entry twice": "units: {}\nnot_address:\n" + 2 * "  - {unit: main, object: a.o, section: .text, offset: 4, "
                   "kind: word, insns: [], partner_offsets: [], targets: [5], note: x}\n",
    "invalid yaml": "units: {\n  a: [\n",
}


@pytest.mark.parametrize("text", list(BAD_LISTS.values()), ids=list(BAD_LISTS))
def test_malformed_list_is_an_absrefs_error(tmp_path, text):
    write_list(tmp_path, text)
    with pytest.raises(absrefs.AbsrefsError) as e:
        absrefs.load_ack(tmp_path, "us")
    assert "\n" not in str(e.value)                       # one line


def test_valid_minimal_lists_load(tmp_path):
    for text in ("units: {}\n", "units: {}\nnot_address: []\n", "units:\n  main:\n    a.o: {word.data: 0}\n"):
        write_list(tmp_path, text)
        absrefs.load_ack(tmp_path, "us")


# --- the CLI on a miniature build tree -------------------------------------------------------------

LINK_SCRIPT = """
main_RODATA_START = 0x80010000; main_TEXT_START = 0x80011000; main_DATA_START = 0x80020000;
main_SDATA_START = 0x80030000; main_BSS_START = 0x80031000; main_BSS_END = 0x80040000; _gp = 0x80030000;
SECTIONS { .main 0x80010000 : { *(.text) } }
"""
OVERLAYS = """
units:
- {id: st00, kind: stage, vram: '0x80100000', size: 4096}
- {id: shl_02, kind: shl, vram: '0x80040000', size: 4096}
"""


NUM_SRC = ".set noreorder\n.text\n lui $v0,0x8002\n ori $v0,$v0,0x1234\n"      # a pair into main data


@pytest.fixture
def tree(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/overlays.us.yaml").write_text(OVERLAYS)
    b = tmp_path / "build/us"
    for d in ("main/src", "ovl/st00", "ovl/shl_02"):
        (b / d).mkdir(parents=True)
    (b / "main.ld").write_text(LINK_SCRIPT)
    elf_src = assemble(b, "base", ".text\n nop\n")
    subprocess.run([LD, "-T", str(b / "main.ld"), "-o", str(b / "main.elf"), str(elf_src)], check=True)
    (b / "main.undefined_syms_auto.txt").write_text("D_80020010 = 0x80020010;\nD_80100000 = 0x80100000;\nD_80040000 = 0x80040000;\n")
    (b / "main.undefined_funcs_auto.txt").write_text("")
    (b / "ovl/st00.undefined.ld").write_text("D_80011100 = 0x80011100;\n")
    (b / "ovl/shl_02.undefined.ld").write_text("")
    objs = {
        "main/src/num.o": NUM_SRC,
        "main/src/game.o": ".data\n .word 0x80021000\n .word 0x80100010\n.text\n lui $a0,%hi(D_80020010)\n"
                           " lw $v0,%lo(D_80020010)($a0)\n",
        "ovl/st00/text.o": ".data\n .word 0x80021000\n.text\n lui $a0,%hi(D_80011100)\n lw $v0,%lo(D_80011100)($a0)\n",
        "ovl/shl_02/text.o": ".data\n .word 0x80100010\n",
    }
    for rel, src in objs.items():
        assemble(b / rel.rsplit("/", 1)[0], Path(rel).stem, src)
    return tmp_path


def run(tree, *argv):
    import io
    out = io.StringIO()
    rc = absrefs.main(list(argv), root=tree, out=out)
    return rc, out.getvalue()


def test_cli_update_then_check_passes_then_catches_growth(tree, capsys):
    rc, text = run(tree, "--update")
    assert rc == 0
    listed = (tree / "config/shift_acknowledged.us.yaml").read_text()
    assert "src/game.o: {abs-sym.data: 2, word.data: 1}" in listed
    assert "text.o: {abs-sym.text: 2, word.data: 1}" in listed
    assert "shl_02" not in listed.split("not_address")[0]     # its only word targets the stage window

    rc, text = run(tree, "--check", "--summary")
    assert rc == 0 and text.startswith("make check: shift census:") and text.count("\n") == 1

    extra = assemble(tree, "extra", ".data\n .word 0x800B51B0\n")     # not a main address here: shl window
    rc, text = run(tree, "--check", "--extra-object", str(extra))
    assert rc == 0
    extra = assemble(tree, "extra2", ".data\n .word 0x80031234\n")    # bss
    rc, text = run(tree, "--check", "--extra-object", str(extra))
    assert rc == 1 and "extra extra2.o: word.bss has 1 site(s), not listed" in text and "docs/shift.md" in text

    lines = (tree / "config/shift_acknowledged.us.yaml").read_text().replace("word.data: 1}", "word.data: 0}", 1)
    (tree / "config/shift_acknowledged.us.yaml").write_text(lines)
    rc, text = run(tree, "--check")
    assert rc == 1 and "has 1 site(s), acknowledged 0 (+1)" in text

    lines = lines.replace("word.data: 0}", "word.data: 5}", 1)
    (tree / "config/shift_acknowledged.us.yaml").write_text(lines)
    rc, text = run(tree, "--check")
    assert rc == 0 and "note:" in text and "lower the list" in text


WORD_ENTRY = ("  - {unit: main, object: src/game.o, section: .data, offset: 0x0, kind: word, insns: [], "
              "partner_offsets: [], targets: [0x80021000], note: \"a constant\"}")
PAIR_ENTRY = ("  - {unit: main, object: src/num.o, section: .text, offset: 0x0, kind: lui, insns: [lui, ori], "
              "partner_offsets: [0x4], targets: [0x80021234], note: \"a constant\"}")
TWO_ENTRY = ("  - {unit: main, object: src/num.o, section: .text, offset: 0x0, kind: lui, insns: [lui, ori, lw], "
             "partner_offsets: [0x4, 0x8], targets: [0x80021234, 0x80022000], note: \"two constants\"}")


def acknowledge(tree, *entries):
    """--update, then put `entries` (not_address list items) in the list; returns the list's path."""
    assert run(tree, "--update")[0] == 0
    p = tree / "config/shift_acknowledged.us.yaml"
    p.write_text(p.read_text().replace("not_address: []", "not_address:\n" + "\n".join(entries)))
    return p


def test_cli_not_address_entry_excludes_a_site_and_a_stale_one_is_a_note(tree):
    acknowledge(tree, WORD_ENTRY, WORD_ENTRY.replace("src/game.o", "src/gone.o"))
    rc, text = run(tree, "--check")
    assert "note: main src/game.o: word.data has 0 site(s), acknowledged 1" in text      # the list can drop it
    assert "not_address main src/gone.o .data +0x0 matches no site" in text and rc == 0
    rc, text = run(tree, "--json")
    excluded = [s for s in json.loads(text)["sites"] if "excluded" in s]
    assert len(excluded) == 1 and excluded[0]["offset"] == 0 and excluded[0]["object"] == "src/game.o"


def test_cli_not_address_pair_entry_excludes_the_whole_group_while_it_matches(tree):
    acknowledge(tree, PAIR_ENTRY)
    rc, text = run(tree, "--check")
    assert rc == 0 and "num.o: lui.data has 0 site(s), acknowledged 1" in text      # excluded: the list can drop it
    excluded = [s for s in json.loads(run(tree, "--json")[1])["sites"] if "excluded" in s]
    assert [(s["object"], s["kind"], s["offset"]) for s in excluded] == [("src/num.o", "lui", 0)]


TWO_PARTNERS = ".set noreorder\n.text\n lui $v0,0x8002\n ori $v1,$v0,0x1234\n lw $a0,{second}($v0)\n"


def test_cli_not_address_group_entry_binds_the_second_partners_target_too(tree):
    assemble(tree / "build/us/main/src", "num", TWO_PARTNERS.format(second="0x2000"))
    p = acknowledge(tree, TWO_ENTRY)
    rc, text = run(tree, "--check")
    assert rc == 0 and "num.o: lui.data has 0 site(s), acknowledged 2" in text           # both partners excluded
    assemble(tree / "build/us/main/src", "num", TWO_PARTNERS.format(second="0x2100"))     # only the SECOND target moves
    rc, text = run(tree, "--check")
    assert rc == 1 and "no longer matches" in text
    sites_now = [s for s in json.loads(run(tree, "--json")[1])["sites"] if s["object"] == "src/num.o"]
    assert [(s["kind"], s["refs"]) for s in sites_now] == [("lui", 2)] and "excluded" not in sites_now[0]
    assert [p["target"] for p in sites_now[0]["partners"]] == [0x80021234, 0x80022100]
    assert absrefs.tally([dict(s) for s in sites_now]) == {("main", "src/num.o", "lui.data"): 2}   # counted again
    rc, text = run(tree, "--update")
    assert rc == 1 and "kept as it is" in text
    kept = next(e for e in yaml.safe_load(p.read_text())["not_address"] if e["object"] == "src/num.o")
    assert kept["targets"] == [0x80021234, 0x80022000]                                   # as reviewed
    assert run(tree, "--check")[0] == 1                                                  # still failing after --update


@pytest.mark.parametrize("what,src", [
    ("a different target", ".set noreorder\n.text\n lui $v0,0x8002\n ori $v0,$v0,0x1238\n"),
    ("a different partner instruction", ".set noreorder\n.text\n lui $v0,0x8002\n addiu $v0,$v0,0x1234\n"),
    ("a different partner offset", ".set noreorder\n.text\n lui $v0,0x8002\n nop\n ori $v0,$v0,0x1234\n"),
    ("a second partner", ".set noreorder\n.text\n lui $v0,0x8002\n ori $v1,$v0,0x1234\n lw $a0,0x1234($v0)\n"),
    ("a different kind: a jump", ".text\n .word 0x0C008848\n nop\n"),
    ("a different kind: a lone lui", ".set noreorder\n.text\n lui $v0,0x8002\n li $v0,5\n"),
    ("a pair into another section", ".set noreorder\n.text\n lui $v0,0x8003\n ori $v0,$v0,0x1234\n")])
def test_cli_not_address_entry_no_longer_excludes_a_changed_site_and_fails(tree, what, src):
    acknowledge(tree, PAIR_ENTRY)
    assert run(tree, "--check")[0] == 0
    assemble(tree / "build/us/main/src", "num", src)
    rc, text = run(tree, "--check")
    assert rc == 1, what
    assert "not_address main src/num.o .text +0x0: the site there (" in text and "no longer matches" in text
    assert "re-review" in text
    sites_now = [s for s in json.loads(run(tree, "--json")[1])["sites"] if s["object"] == "src/num.o"]
    assert sites_now and all("excluded" not in s for s in sites_now)               # counted normally


def test_cli_not_address_entry_whose_site_disappeared_is_a_note_and_update_drops_it(tree):
    p = acknowledge(tree, PAIR_ENTRY)
    assemble(tree / "build/us/main/src", "num", ".text\n nop\n")
    rc, text = run(tree, "--check")
    assert rc == 0 and "note: not_address main src/num.o .text +0x0 matches no site: drop the entry" in text
    rc, text = run(tree, "--update")
    assert rc == 0 and "dropped not_address main src/num.o .text +0x0" in text
    assert "not_address: []" in p.read_text()


def test_cli_update_keeps_matching_entries_and_never_rewrites_a_mismatched_one(tree):
    p = acknowledge(tree, WORD_ENTRY, PAIR_ENTRY)
    assert run(tree, "--update")[0] == 0
    assert WORD_ENTRY.strip()[2:20] in p.read_text() and p.read_text().count("note: \"a constant\"") == 2
    assemble(tree / "build/us/main/src", "num", ".set noreorder\n.text\n lui $v0,0x8002\n ori $v0,$v0,0x1238\n")
    rc, text = run(tree, "--update")
    assert rc == 1 and "no longer matches" in text and "kept as it is" in text
    kept = yaml.safe_load(p.read_text())["not_address"]
    assert len(kept) == 2 and {e["object"] for e in kept} == {"src/game.o", "src/num.o"}
    num = next(e for e in kept if e["object"] == "src/num.o")
    assert num["targets"] == [0x80021234] and num["partner_offsets"] == [4]               # as reviewed, not the new site
    assert run(tree, "--check")[0] == 1                                                  # and still failing


def test_cli_conflict_is_a_tripwire_failure_until_acknowledged(tree):
    assert run(tree, "--update")[0] == 0
    conflict = ".set noreorder\n.text\n lui $v0,0x8004\n lw $v1,0x10($v0)\n sw $v1,-0x10($v0)\n"
    assemble(tree / "build/us/main/src", "num", conflict)
    rc, text = run(tree, "--check")
    assert rc == 1 and "lui-conflict.bss+shl-window has 1 site(s), not listed" in text
    assert "partners that need different repairs" in text
    rc, text = run(tree, "--update")
    assert rc == 0 and "acknowledging 1 lui-conflict" in text
    assert run(tree, "--check")[0] == 0


RELINK = """
main_RODATA_START = 0x80010000; main_TEXT_START = 0x80011000; main_DATA_START = 0x80020000;
main_SDATA_START = 0x80030000; main_BSS_START = 0x80031000; main_BSS_END = 0x80040000; _gp = 0x80030000;
D_80020010 = 0x80020010; D_80040000 = 0x80040000;
SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80021000 : { *(.data) } }
"""
LITERAL_LOW = ".set noreorder\n.text\n lui $a0,%hi({sym})\n lw $v0,%lo({sym})($a0)\n lw $v1,{lit}($a0)\n"


def relink(tree, source, name="num"):
    """Replace the main object `name` by `source`, link it into main.elf with a map, as the build does (cwd = root)."""
    obj = assemble(tree / "build/us/main/src", name, source)
    (tree / "relink.ld").write_text(RELINK)
    subprocess.run([LD, "-T", "relink.ld", "-Map", "build/us/main.map", "-o", "build/us/main.elf",
                    str(obj.relative_to(tree))], cwd=tree, check=True, capture_output=True)


def test_cli_lo_literal_is_classified_from_the_linked_image(tree):
    assert run(tree, "--update")[0] == 0
    relink(tree, LITERAL_LOW.format(sym="D_80020010", lit="0x20"))
    rc, text = run(tree, "--check")
    assert rc == 1 and "src/num.o: lo-literal.data has 1 site(s), not listed" in text
    site = next(s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "lo-literal")
    assert (site["target"], site["class"], site["main"], site["vaddr"], site["category"]) == (
        0x80020020, "data", True, 0x80011008, "lo-literal.data")


def test_cli_lo_literal_with_an_addend_across_the_boundary_matches_the_linked_result(tree):
    # D_80040000 (shl window) with -0x10000: the linked high half is 0x8003, so the literal 0x10 forms 0x80030010
    # (sdata); the symbol's own two relocations link to the same place: abs-sym-cross, counted with the lo-literal
    assert run(tree, "--update")[0] == 0
    relink(tree, LITERAL_LOW.format(sym="D_80040000-0x10000", lit="0x10"))
    rc, text = run(tree, "--check")
    assert rc == 1 and "src/num.o: lo-literal.sdata has 1 site(s), not listed" in text
    assert "src/num.o: abs-sym-cross.sdata has 2 site(s), not listed" in text
    sites_json = [s for s in json.loads(run(tree, "--json")[1])["sites"] if s["object"] == "src/num.o"]
    lit = next(s for s in sites_json if s["kind"] == "lo-literal")
    assert (lit["target"], lit["class"], lit["main"]) == (0x80030010, "sdata", True)
    assert [(s["class"], s["main"], s["target"], s["symbol_target"]) for s in sites_json
            if s["kind"] == "abs-sym-cross"] == [("sdata", True, 0x80030000, 0x80040000)] * 2
    linked_hi = absrefs.Linked(tree / "build/us/main.elf", {("build/us/main/src/num.o", ".text"): 0x80011000}).word(0x80011000)
    assert linked_hi & 0xFFFF == 0x8003 and lit["target"] == (linked_hi & 0xFFFF) << 16 | 0x10
    assert run(tree, "--update")[0] == 0 and run(tree, "--check")[0] == 0         # acknowledged: passes


def test_cli_mixed_partner_is_read_from_the_linked_image_and_unresolved_without_a_map(tree):
    # a literal `lui 0x8004` (shl window by its page) with a relocated low half of -0x200: the link says 0x8003FE00 (bss)
    assert run(tree, "--update")[0] == 0
    src = ".set noreorder\n.text\n lui $a0,0x8004\n lw $v0,%lo(D_80040000-0x200)($a0)\n"
    relink(tree, src)
    rc, text = run(tree, "--check")
    assert rc == 1 and "src/num.o: lui-mixed.bss has 1 site(s), not listed" in text
    site = next(s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "lui-mixed")
    assert (site["target"], site["class"], site["main"], site["refs"], site["vaddr"]) == (
        0x8003FE00, "bss", True, 1, 0x80011000)
    assert (site["partners"][0]["target"], site["partners"][0]["class"]) == (0x8003FE00, "bss")
    assert run(tree, "--update")[0] == 0 and run(tree, "--check")[0] == 0         # acknowledged: passes
    (tree / "build/us/main.map").unlink()                                         # no map: nothing to read
    rc, text = run(tree, "--check")
    assert rc == 1 and "src/num.o: lui-mixed.unresolved has 1 site(s), not listed" in text
    site = next(s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "lui-mixed")
    assert (site["target"], site["class"], site["main"], site["vaddr"]) == (None, "unresolved", True, None)


def test_cli_lo_literal_without_a_map_is_unresolved_and_a_tripwire_failure(tree):
    assert run(tree, "--update")[0] == 0
    assemble(tree / "build/us/main/src", "num", LITERAL_LOW.format(sym="D_80020010", lit="0x20"))      # no main.map
    rc, text = run(tree, "--check")
    assert rc == 1 and "lo-literal.unresolved has 1 site(s), not listed" in text
    site = next(s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "lo-literal")
    assert (site["target"], site["class"], site["main"], site["vaddr"]) == (None, "unresolved", True, None)
    # an overlay object in the same situation is counted too (and the table says so)
    (tree / "build/us/ovl/st00/text.o").unlink()
    assemble(tree / "build/us/ovl/st00", "text", LITERAL_LOW.format(sym="D_80011100", lit="0x20"))
    rc, text = run(tree, "--check")
    assert "st00 text.o: lo-literal.unresolved has 1 site(s), not listed" in text


# --- partners at any distance: the register's whole straight-line lifetime ----------------------------------------

def nops(n):
    return "    nop\n" * n


FAR_LITERAL = """
.set noreorder
.text
f:  lui $v0,0x8004
{pad}    lw $v1,-0x200($v0)                # 0x8003FE00: main bss, whatever the page says
    jr $ra
    nop
"""


@pytest.mark.parametrize("pad", [0, 10, 11, 12, 13, 40, 300])
def test_literal_high_half_partner_is_found_at_any_distance(tmp_path, pad):
    # 11 intervening nops put the partner 12 instructions after the `lui` (the old cutoff), 12 puts it at 13
    found = sites(tmp_path, FAR_LITERAL.format(pad=nops(pad)))
    assert [(s["kind"], s["class"], s["main"], s["target"], s["refs"]) for s in found] == [
        ("lui", "bss", True, 0x8003FE00, 1)]
    assert [(p["offset"], p["op"]) for p in found[0]["partners"]] == [((pad + 1) * 4, "lw")]
    assert absrefs.tally([dict(found[0], unit="stage_01", object="a.o")]) == {("stage_01", "a.o", "lui.bss"): 1}


@pytest.mark.parametrize("pad", [0, 11, 12, 13, 40, 300])
def test_relocated_high_half_with_a_literal_partner_at_any_distance(tmp_path, pad):
    src = RELOCATED_HI.replace("    lw $v1,0x20($a0)", nops(pad) + "    lw $v1,0x20($a0)")
    found = linked_sites(tmp_path, src, ABS_LINK, abs_syms={"D_80020010": 0x80020010})
    lits = [s for s in found if s["kind"] == "lo-literal"]
    assert [(s["offset"], s["hi_offset"], s["target"], s["class"], s["main"]) for s in lits] == [
        ((pad + 2) * 4, 0, 0x80020020, "data", True)]


def test_a_register_overwritten_before_the_partner_pairs_nothing(tmp_path):
    lit = FAR_LITERAL.format(pad=nops(20) + "    addiu $v0,$zero,1\n" + nops(20))
    found = sites(tmp_path, lit)
    assert [(s["kind"], s["class"], s["main"], s["target"]) for s in found] == [("lui-only", "shl-window", False, 0x80040000)]
    for killer in ("addiu $a0,$zero,1", "lw $a0,0($sp)", "move $a0,$v0", "lui $a0,0x1234"):
        src = RELOCATED_HI.replace("    lw $v1,0x20($a0)", nops(20) + f"    {killer}\n" + nops(20) + "    lw $v1,0x20($a0)")
        found = linked_sites(tmp_path, src, ABS_LINK, abs_syms={"D_80020010": 0x80020010})
        assert [s for s in found if s["kind"] == "lo-literal"] == [], killer


def test_partners_stop_after_a_control_transfers_delay_slot_not_before_it(tmp_path):
    src = """
.set noreorder
.text
f:  lui $v0,0x8004
    bnez $a0,out
    lw $v1,-0x200($v0)                # delay slot: examined
    lw $a1,-0x100($v0)                # beyond it: not
out:
    jr $ra
    nop
"""
    found = sites(tmp_path, src)
    assert [(s["kind"], s["class"], s["refs"], [p["offset"] for p in s["partners"]]) for s in found] == [
        ("lui", "bss", 1, [8])]


def test_a_live_register_at_the_end_of_the_section_is_counted_not_dropped(tmp_path):
    # no `jr`, no overwrite: the partner may follow in the next section or function; strict, counted as main
    found = sites(tmp_path, ".set noreorder\n.text\nf:  lui $v0,0x8004\n" + nops(30) + OPEN_END)
    assert [(s["kind"], s["class"], s["main"], s["target"]) for s in found] == [("lui-only", "unresolved", True, None)]
    assert absrefs.tally([dict(found[0], unit="shl_02", object="a.o")]) == {("shl_02", "a.o", "lui-only.unresolved"): 1}
    found = sites(tmp_path, ".set noreorder\n.text\nf:  lui $v0,0x8004\n" + nops(30) + "    lw $v1,-0x200($v0)\n" + OPEN_END)
    assert [(s["kind"], s["class"], s["main"], s["refs"]) for s in found] == [("lui-conflict", "bss+unresolved", True, 2)]
    assert [(p["op"], p["class"]) for p in found[0]["partners"]] == [("lw", "bss"), ("end", "unresolved")]
    assert absrefs.identity(found[0]) is None
    src = RELOCATED_HI.replace("    jr $ra\n    nop\n", OPEN_END)
    found = linked_sites(tmp_path, src, ABS_LINK, abs_syms={"D_80020010": 0x80020010})
    assert sorted((s["kind"], s["class"], s["main"], s["op"]) for s in found if s["kind"] == "lo-literal") == [
        ("lo-literal", "data", True, "lw"), ("lo-literal", "unresolved", True, "end")]
    # a function that ends (jr + its delay slot) is closed: nothing unresolved
    assert [s for s in sites(tmp_path, FAR_LITERAL.format(pad="")) if s["class"] == "unresolved"] == []


FAR_SOURCES = {
    "literal": ".set noreorder\n.text\n lui $a0,0x8004\n" + nops(40) + " lw $v0,-0x200($a0)\n jr $ra\n nop\n",
    "relocated": LITERAL_LOW.replace(" lw $v1,{lit}($a0)\n", nops(40) + " lw $v1,{lit}($a0)\n jr $ra\n nop\n"),
    "open-end": ".set noreorder\n.text\n lui $a0,0x8004\n" + nops(40) + OPEN_END,
}


@pytest.mark.parametrize("which,want", [("literal", "lui.bss"), ("relocated", "lo-literal.data"),
                                        ("open-end", "lui-only.unresolved")])
def test_cli_far_partners_are_in_check_and_json(tree, which, want):
    assert run(tree, "--update")[0] == 0
    relink(tree, FAR_SOURCES[which].format(sym="D_80020010", lit="0x20"))
    rc, text = run(tree, "--check")
    assert rc == 1 and f"src/num.o: {want} has 1 site(s), not listed" in text
    found = [s for s in json.loads(run(tree, "--json")[1])["sites"] if s["category"] == want and s["object"] == "src/num.o"]
    assert len(found) == 1 and found[0]["main"] is True
    if which == "literal":
        assert (found[0]["target"], [p["offset"] for p in found[0]["partners"]]) == (0x8003FE00, [41 * 4])
    if which == "relocated":
        assert (found[0]["target"], found[0]["offset"], found[0]["hi_offset"]) == (0x80020020, 42 * 4, 0)
    assert run(tree, "--update")[0] == 0 and run(tree, "--check")[0] == 0


def test_cli_json_has_the_sites_a_fixup_needs(tree):
    rc, text = run(tree, "--json")
    assert rc == 0
    data = json.loads(text)
    assert [r["section"] for r in data["main"]["ranges"]] == ["rodata", "text", "data", "sdata", "bss"]
    word = next(s for s in data["sites"] if s["kind"] == "word" and s["unit"] == "main")
    assert (word["segment"], word["object"], word["section"], word["offset"], word["target"], word["class"],
            word["category"], word["main"]) == ("main", "src/game.o", ".data", 0, 0x80021000, "data", "word.data", True)
    assert data["abs_symbols"]["main"] == {"defined_in_main_range": 1, "referenced": 1}
    out = tree / "sites.json"
    assert run(tree, "--json", "-o", str(out))[0] == 0 and json.loads(out.read_text()) == data


def test_cli_table_and_exit_codes(tree):
    rc, text = run(tree)
    assert rc == 0 and "abs-sym" in text and "references NOT into main" in text
    assert run(tree, "--check")[0] == absrefs.ERROR            # no list yet
    (tree / "build/us/main.elf").unlink()
    assert run(tree)[0] == absrefs.ERROR


@pytest.mark.parametrize("text", [BAD_LISTS[k] for k in ("units scalar", "units list", "bool count", "negative count",
                                                           "entry old format", "top-level list", "invalid yaml")])
@pytest.mark.parametrize("mode", [["--check"], ["--update"], ["--json"], []])
def test_cli_malformed_list_exits_2_with_one_line_and_no_traceback(tree, capsys, text, mode):
    write_list(tree, text)
    rc, out = run(tree, *mode)
    err = capsys.readouterr().err
    assert rc == absrefs.ERROR and out == ""
    assert err.startswith("absrefs: error: shift_acknowledged.us.yaml: ") and err.count("\n") == 1
    assert "Traceback" not in err
    assert write_list_unchanged(tree, text)


def write_list_unchanged(tree, text):
    return (tree / "config/shift_acknowledged.us.yaml").read_text() == text


# --- not_address never names a relocated or unresolved partner --------------------------------------

MIXED_SRC = ".set noreorder\n.text\n lui $v0,{hi}\n lw $v1,%lo(lab)($v0)\n.data\n .space 0x234\nlab: .word 0\n"
MIXED_ENTRY = ("  - {unit: main, object: src/num.o, section: .text, offset: 0x0, kind: lui-mixed, insns: [lui, lw], "
               "partner_offsets: [0x4], targets: [0x80021234], note: \"a constant\"}")


def test_cli_an_entry_on_a_lui_mixed_site_never_excludes_it(tree):
    relink(tree, MIXED_SRC.format(hi="0x8002"))             # lab links at 0x80021234: the formed value is 0x80021234
    p = acknowledge(tree, MIXED_ENTRY)                       # a number that equals the formed value changes nothing
    rc, text = run(tree, "--check")
    assert rc == 1 and "not_address main src/num.o .text +0x0: the site there (lui-mixed) no longer matches" in text
    site = next(s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "lui-mixed")
    assert "excluded" not in site and (site["target"], site["class"], site["refs"]) == (0x80021234, "data", 1)
    assert "num.o: lui-mixed.data has 1 site(s)" not in text           # counted, so the acknowledged count holds
    rc, text = run(tree, "--update")
    assert rc == 1 and "kept as it is" in text
    assert yaml.safe_load(p.read_text())["not_address"][-1]["targets"] == [0x80021234]
    assert run(tree, "--check")[0] == 1                                 # still failing after --update


def test_cli_a_literal_entry_cannot_be_carried_over_to_a_relocated_shape_or_a_changed_high_half(tree):
    p = acknowledge(tree, PAIR_ENTRY)                         # `lui 0x8002; ori 0x1234`: all literal, matches
    assert run(tree, "--check")[0] == 0
    relink(tree, MIXED_SRC.format(hi="0x8002"))               # same formed value, but the low half is now the link's
    rc, text = run(tree, "--check")
    assert rc == 1 and "no longer matches" in text
    relink(tree, MIXED_SRC.format(hi="0x8003"))               # only the literal high half changes: 0x80031234 (bss)
    rc, text = run(tree, "--check")
    assert rc == 1 and "no longer matches" in text and "lui-mixed.bss has 1 site(s), not listed" in text
    assert run(tree, "--update")[0] == 1                      # --update does not bless it either
    assert [e["targets"] for e in yaml.safe_load(p.read_text())["not_address"]] == [[0x80021234]]
    assert run(tree, "--check")[0] == 1


def test_cli_a_reloc_or_unresolved_target_in_the_list_is_a_load_error(tree):
    assert run(tree, "--update")[0] == 0
    for word in ("reloc", "unresolved"):
        write_list(tree, "units: {}\nnot_address:\n  - {unit: main, object: src/num.o, section: .text, offset: 0, "
                                   f"kind: lui-mixed, insns: [lui, lw], partner_offsets: [4], targets: [{word}], note: x}}\n")
        rc, text = run(tree, "--check")
        assert rc == 2 and text == ""


# --- absolute symbols whose addend crosses a region ----------------------------------------------------

def test_absolute_symbol_with_an_addend_inside_its_class_stays_abs_sym(tmp_path):
    found = sites(tmp_path, ".data\n .word D+8\n .word D\n", abs_syms={"D": 0x80020010})
    assert [(s["kind"], s["class"], s["target"]) for s in found] == [("abs-sym", "data", 0x80020010)] * 2


@pytest.mark.parametrize("segment,expr,want", [
    ("shl", "D-0x10000", (0x80030000, True, "sdata")),        # from the shl window into main sdata
    ("stage", "D-0xE0000", (0x80020000, True, "data")),       # from the stage window into main data (D = 0x80100000)
    ("shl", "D-0x30000", (0x80010000, True, "rodata")),
    ("main", "D+0x100000", (0x80120000, True, "stage-window"))])      # out of main into a window: main (the symbol end)
def test_relocated_data_word_on_an_absolute_symbol_crossing_a_region_is_abs_sym_cross(tmp_path, segment, expr, want):
    sym = {"main": 0x80020000, "stage": 0x80100000, "shl": 0x80040000}[segment]
    found = sites(tmp_path, f".data\n .word {expr}\n", segment=segment, abs_syms={"D": sym})
    assert [(s["kind"], s["reloc"], s["symbol"], s["symbol_target"]) for s in found] == [
        ("abs-sym-cross", "R_MIPS_32", "D", sym)]
    assert (found[0]["target"], found[0]["main"], found[0]["class"]) == want


def test_fully_relocated_pair_and_gp_relative_access_crossing_into_main_are_abs_sym_cross(tmp_path):
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $a0,%hi(D-0x10000)
    lw $v0,%lo(D-0x10000)($a0)
    lw $v1,%gp_rel(E+0x20)($gp)
    lw $a1,%gp_rel(E)($gp)
    jr $ra
    nop
""", segment="shl", abs_syms={"D": 0x80040000, "E": 0x80030FF0})
    assert sorted((s["kind"], s["reloc"], s["symbol"], s["target"], s["main"], s["class"]) for s in found) == [
        ("abs-sym", "R_MIPS_GPREL16", "E", 0x80030FF0, True, "sdata"),
        ("abs-sym-cross", "R_MIPS_GPREL16", "E", 0x80031010, True, "bss"),
        ("abs-sym-cross", "R_MIPS_HI16", "D", 0x80030000, True, "sdata"),
        ("abs-sym-cross", "R_MIPS_LO16", "D", 0x80030000, True, "sdata")]
    assert absrefs.tally([dict(s, unit="shl_02", object="a.o") for s in found]) == {
        ("shl_02", "a.o", "abs-sym.sdata"): 1, ("shl_02", "a.o", "abs-sym-cross.bss"): 1,
        ("shl_02", "a.o", "abs-sym-cross.sdata"): 2}


def test_pair_addends_come_from_the_pair_not_from_the_other_symbols(tmp_path):
    # two symbols interleaved: each hi16 takes its low half from the next LO16 against ITS symbol
    found = sites(tmp_path, """
.set noreorder
.text
f:  lui $a0,%hi(D+0x1234)
    lui $a1,%hi(E-0xFFF0)
    lw $v0,%lo(D+0x1234)($a0)
    lw $v1,%lo(E-0xFFF0)($a1)
    jr $ra
    nop
""", segment="shl", abs_syms={"D": 0x80040000, "E": 0x80100000})
    assert sorted((s["kind"], s["reloc"], s["symbol"], s["target"]) for s in found) == [
        ("abs-sym", "R_MIPS_HI16", "D", 0x80040000), ("abs-sym", "R_MIPS_LO16", "D", 0x80040000),
        ("abs-sym-cross", "R_MIPS_HI16", "E", 0x800F0010), ("abs-sym-cross", "R_MIPS_LO16", "E", 0x800F0010)]


@pytest.mark.parametrize("src", [
    ".set noreorder\n.text\nf: lw $v0,%lo(D)($a0)\n",                  # a lo16 with no hi16 before it
    ".set noreorder\n.text\nf: lui $a0,%hi(D)\n nop\n",                # a hi16 with no lo16 after it
    ".set noreorder\n.text\nf: lw $v0,%lo(D)($a0)\n lui $a0,%hi(D)\n",       # lo16 first, hi16 last: no pair either way
    ])
def test_an_unpaired_hi16_or_lo16_on_an_absolute_symbol_is_a_counted_crossing(tmp_path, src):
    found = sites(tmp_path, src, abs_syms={"D": 0x80020010})
    assert [(s["kind"], s["target"], s["main"], s["class"], s["symbol_target"]) for s in found if s["kind"] != "abs-sym"] \
        == [("abs-sym-cross", None, True, "unresolved", 0x80020010)] * len(found)
    assert found and absrefs.tally([dict(s, unit="main", object="a.o") for s in found]) == {
        ("main", "a.o", "abs-sym-cross.unresolved"): len(found)}


def test_unknown_relocation_type_on_an_absolute_symbol_is_a_counted_crossing(tmp_path):
    assert absrefs.effective_addends([(1, ".data", False, b"\0" * 8)], {1: {0: (99, 3)}}) == {(1, 0): None}
    assert absrefs.effective_addends([(1, ".data", False, b"\0" * 8)], {1: {6: (absrefs.R_32, 3)}}) == {(1, 6): None}
    assert absrefs.effective_addends([(1, ".data", False, b"\0" * 8)], {2: {0: (absrefs.R_32, 3)}}) == {(2, 0): None}


def test_cli_absolute_symbol_addends_crossing_into_main_are_in_check_and_json(tree):
    assert run(tree, "--update")[0] == 0
    # a relocated data word (stage window symbol, main data target) and a fully relocated pair (shl window symbol
    # D_80040000 with -0x10000: main sdata), no literal partner anywhere
    assemble(tree / "build/us/main/src", "cross", ".data\n .word D_80100000-0xE0000\n")
    assemble(tree / "build/us/main/src", "pair", ".set noreorder\n.text\n lui $a0,%hi(D_80040000-0x10000)\n "
                                                  "lw $v0,%lo(D_80040000-0x10000)($a0)\n")
    rc, text = run(tree, "--check")
    assert rc == 1
    assert "main src/cross.o: abs-sym-cross.data has 1 site(s), not listed" in text
    assert "main src/pair.o: abs-sym-cross.sdata has 2 site(s), not listed" in text
    found = [s for s in json.loads(run(tree, "--json")[1])["sites"] if s["kind"] == "abs-sym-cross"]
    assert sorted((s["object"], s["reloc"], s["target"], s["symbol_target"], s["class"], s["main"], s["category"])
                  for s in found) == [
        ("src/cross.o", "R_MIPS_32", 0x80020000, 0x80100000, "data", True, "abs-sym-cross.data"),
        ("src/pair.o", "R_MIPS_HI16", 0x80030000, 0x80040000, "sdata", True, "abs-sym-cross.sdata"),
        ("src/pair.o", "R_MIPS_LO16", 0x80030000, 0x80040000, "sdata", True, "abs-sym-cross.sdata")]
    assert run(tree, "--update")[0] == 0 and run(tree, "--check")[0] == 0       # acknowledged: passes


# --- the linked ELF is validated before it is read --------------------------------------------------------

def bad_elfs(tmp_path):
    """name -> path of a linked-image stand-in that is not an ELF32 little-endian MIPS executable."""
    good_obj, good = link(tmp_path, RELOCATED_HI.replace("D_80020010", "lab") + ".data\nlab: .word 0\n",
                          "SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80021000 : { *(.data) } }\n")
    raw = (tmp_path / "o.elf").read_bytes()
    out = {"garbage": b"this is not an ELF at all" * 20, "truncated": raw[:120], "empty": b"",
           "object, not an executable": good_obj.read_bytes(),
           "wrong machine": raw[:18] + b"\x03\x00" + raw[20:],                      # EM_386
           "big-endian flag": raw[:5] + b"\x02" + raw[6:],                          # EI_DATA = ELFDATA2MSB
           "ELF64 flag": raw[:4] + b"\x02" + raw[5:]}
    paths = {}
    for name, data in out.items():
        paths[name] = tmp_path / f"bad_{len(paths)}.elf"
        paths[name].write_bytes(data)
    return good_obj, good, paths


def test_a_big_endian_mips_executable_is_not_decoded_as_little_endian(tmp_path):
    src = RELOCATED_HI.replace("D_80020010", "lab") + ".data\nlab: .word 0\n"
    obj = assemble(tmp_path, "le", src)
    be = tmp_path / "be.o"
    r = subprocess.run([AS, "-EB", "-march=r3000", "-o", str(be), str(tmp_path / "le.s")], capture_output=True)
    (tmp_path / "s.ld").write_text("SECTIONS { .text 0x80011000 : { *(.text) } .data 0x80021000 : { *(.data) } }\n")
    r2 = subprocess.run([LD, "-EB", "-T", "s.ld", "-Map", "be.map", "-o", "be.elf", "be.o"], cwd=tmp_path,
                        capture_output=True)
    if r.returncode or r2.returncode:
        pytest.skip("this binutils has no big-endian MIPS target")
    image = absrefs.Linked(tmp_path / "be.elf", absrefs.parse_map(tmp_path / "be.map"))
    assert image.word(0x80011000) is None                       # refused, not read byte-swapped
    found = absrefs.scan_object(obj, LAYOUT, "stage", None, image.word_resolver("be.o"))
    assert [(s["kind"], s["target"], s["class"], s["main"]) for s in found] == [
        ("lo-literal", None, "unresolved", True)]


def test_a_linked_image_that_is_not_an_elf32_little_endian_mips_executable_resolves_nothing(tmp_path, capsys):
    obj, good, bad = bad_elfs(tmp_path)
    assert good.word(0x80011000) is not None                    # the sound one resolves, silently
    assert capsys.readouterr().err == ""
    for name, path in bad.items():
        image = absrefs.Linked(path, absrefs.parse_map(tmp_path / "o.map"))
        found = absrefs.scan_object(obj, LAYOUT, "stage", None, image.word_resolver("o.o"))        # no traceback
        assert [(s["kind"], s["target"], s["class"], s["main"]) for s in found] == [
            ("lo-literal", None, "unresolved", True)], name
        assert image.word(0x80011000) is None, name
        err = capsys.readouterr().err
        assert err.count("warning") == 1 and path.name in err, (name, err)                           # one, naming the file
        image.word(0x80011000)
        assert capsys.readouterr().err == ""                                                          # not repeated


def test_a_missing_linked_image_is_silent(tmp_path, capsys):
    assert absrefs.Linked(tmp_path / "nope.elf", {}).word(0x80011000) is None
    assert capsys.readouterr().err == ""


def test_cli_a_corrupt_overlay_image_is_unresolved_with_one_warning_and_a_corrupt_main_image_is_exit_2(tree, capsys):
    assert run(tree, "--update")[0] == 0
    (tree / "build/us/ovl/st00/text.o").unlink()
    assemble(tree / "build/us/ovl/st00", "text", LITERAL_LOW.format(sym="D_80011100", lit="0x20"))
    (tree / "build/us/ovl/st00.elf").write_bytes(b"\x7fELF" + b"\x01" * 60)
    (tree / "build/us/ovl/st00.map").write_text(" .text          0x0000000080100000       0x14 build/us/ovl/st00/text.o\n")
    capsys.readouterr()
    rc, text = run(tree, "--check")
    err = capsys.readouterr().err
    assert rc == 1 and "st00 text.o: lo-literal.unresolved has 1 site(s), not listed" in text
    assert err.count("warning") == 1 and "st00.elf" in err and "Traceback" not in err
    (tree / "build/us/main.elf").write_bytes(b"garbage")                         # the layout itself needs main.elf
    rc, text = run(tree, "--check")
    err = capsys.readouterr().err
    assert rc == absrefs.ERROR and text == "" and err.startswith("absrefs: error: main.elf: ") and err.count("\n") == 1


# --- another tree: --build-dir, and a tree that shifts main (--shift-manifest) ------------------------------------

import shutil as _shutil  # noqa: E402

SHIFT_YAML = """\
options:
  basename: main
  section_order: [.rodata, .text, .data, .sdata, .sbss, .bss]
segments:
  - name: main
    type: code
    start: 0x0
    vram: 0x80010000
    subsegments:
      - [0x0, .rodata, a]
      - [0x1000, c, a]
      - [0x10000, data, d]
      - [0x20000, sdata, s]
      - { start: 0x21000, type: bss, vram: 0x80031000 }
  - name: shl_slot
    type: code
    start: 0x30000
    vram: 0x80040000
    subsegments:
      - [0x30000, data, shl_slot]
  - [0x30004]
"""
SHIFT_PADS = {"rodata": 0x10, "text": 0x20, "data": 0x30, "sdata": 0x40, "bss": 0x50}


def shift_files(tree, copy=True):
    """`build/us-alt` beside the miniature tree: the same objects, a manifest whose pads move main, the splat yaml and
    units file the layout is derived from. No main.elf in it (the default tree's is removed by the tests)."""
    import shift
    (tree / "config/splat.us.main.yaml").write_text(SHIFT_YAML)
    (tree / "config/units.us.yaml").write_text("units:\n  main:\n    splat: config/splat.us.main.yaml\n")
    if copy:
        _shutil.copytree(tree / "build/us/main", tree / "build/us-alt/main")
        _shutil.copytree(tree / "build/us/ovl", tree / "build/us-alt/ovl")
    # the tree's own lists are the shifted ones: they must not be what the census classifies
    (tree / "build/us-alt/main.undefined_syms_auto.txt").write_text("D_80020010 = 0x80020110;\n")
    deltas, total = {}, 0
    for sec in ("rodata", "text", "data", "sdata", "bss"):
        total += SHIFT_PADS[sec]
        deltas[sec] = total
    counts = shift.yaml_input_counts(tree / "config/splat.us.main.yaml")
    (tree / "build/us-alt/main.shift.json").write_text(json.dumps(
        {"version": shift.MANIFEST_VERSION, "input_counts": counts, "section_deltas": deltas, "tail_symbol": "D_TAIL",
         "tail_address": 0x80038000, "main_size": 0x30000}))


def census_keys(text):
    return sorted((s["unit"], s["object"], s["section"], s["offset"], s["kind"], s["target"], s["class"], s["main"], s["refs"])
                  for s in json.loads(text)["sites"])


def test_cli_build_dir_scans_that_trees_objects_and_maps(tree):
    base = census_keys(run(tree, "--json")[1])
    (tree / "build/us-alt").mkdir()
    _shutil.copytree(tree / "build/us/main", tree / "build/us-alt/main")
    _shutil.copytree(tree / "build/us/ovl", tree / "build/us-alt/ovl")
    _shutil.copy(tree / "build/us/main.elf", tree / "build/us-alt/main.elf")
    # a different object only the alt tree has, and a map that places an object of the alt tree
    extra = assemble(tree / "build/us-alt/main/src", "extra", ".data\n .word 0x80021004\n")
    (tree / "build/us-alt/main.map").write_text(
        " .data          0x0000000080021000        0x4 build/us-alt/main/src/extra.o\n")
    rc, text = run(tree, "--build-dir", "./build/us-alt/", "--json")
    assert rc == 0
    got = json.loads(text)
    new = [s for s in got["sites"] if s["object"] == "src/extra.o"]
    assert len(new) == 1 and new[0]["vaddr"] == 0x80021000 and new[0]["path"] == "build/us-alt/main/src/extra.o"
    assert census_keys(text) == sorted(base + [("main", "src/extra.o", ".data", 0, "word", 0x80021004, "data", True, 1)])
    assert extra.name == "extra.o"


def test_cli_a_shifted_tree_is_classified_on_the_original_layout_and_reads_no_elf(tree):
    base = run(tree, "--json")[1]
    (tree / "build/us-alt").mkdir()
    shift_files(tree)
    (tree / "build/us/main.elf").unlink()                  # nothing of the default tree's links is read
    rc, text = run(tree, "--build-dir", "build/us-alt", "--shift-manifest", "build/us-alt/main.shift.json", "--json")
    assert rc == 0
    assert census_keys(text) == census_keys(base)           # the same sites, the same classes, the original targets
    got = json.loads(text)
    assert [(r["section"], r["lo"], r["hi"]) for r in got["main"]["ranges"]] == [
        ("rodata", 0x80010000, 0x80011000), ("text", 0x80011000, 0x80020000), ("data", 0x80020000, 0x80030000),
        ("sdata", 0x80030000, 0x80031000), ("bss", 0x80031000, 0x80040000)]
    abs_sym = [s for s in got["sites"] if s["kind"] == "abs-sym" and s["unit"] == "main"]
    assert abs_sym and all(s["symbol"] == "D_80020010" and s["target"] == 0x80020010 for s in abs_sym)   # splat's list, not the rebased one


def test_cli_a_shifted_trees_relocated_partners_are_unresolved_because_its_link_is_not_the_originals(tree):
    (tree / "build/us-alt").mkdir()
    shift_files(tree)
    obj = assemble(tree / "build/us-alt/main/src", "rel", ".text\n lui $a0,%hi(sym)\n lw $v0,%lo(sym)($a0)\n.data\n.word 0\n")
    obj.unlink()
    assemble(tree / "build/us-alt/main/src", "rel", ".set noreorder\n.text\n lui $a0,%hi(sym)\n lw $v0,0x10($a0)\n")
    rc, text = run(tree, "--build-dir", "build/us-alt", "--shift-manifest", "build/us-alt/main.shift.json", "--json")
    assert rc == 0
    found = [s for s in json.loads(text)["sites"] if s["object"] == "src/rel.o"]
    assert [(s["kind"], s["class"], s["main"], s["target"]) for s in found] == [("lo-literal", "unresolved", True, None)]


def test_cli_the_unit_option_scans_only_those_units_and_names_a_wrong_one(tree):
    rc, text = run(tree, "--json", "--unit", "main")
    assert rc == 0 and {s["unit"] for s in json.loads(text)["sites"]} == {"main"}
    rc, text = run(tree, "--json", "--unit", "st00", "--unit", "shl_02")
    assert rc == 0 and {s["unit"] for s in json.loads(text)["sites"]} == {"st00", "shl_02"}
    assert run(tree, "--json", "--unit", "st99")[0] == absrefs.ERROR


@pytest.mark.parametrize("extra", [["--unit", "main"], ["--build-dir", "build/us-alt"], ["--shift-manifest", "m.json"]])
def test_cli_update_rewrites_the_committed_list_only_for_the_default_tree_as_a_whole(tree, extra, capsys):
    assert run(tree, "--update", *extra)[0] == absrefs.ERROR
    assert "--update rewrites the committed list" in capsys.readouterr().err
    assert not (tree / "config/shift_acknowledged.us.yaml").exists()


def test_cli_check_refuses_a_partial_scan_and_a_bad_tree_option(tree, capsys):
    assert run(tree, "--check", "--unit", "main")[0] == absrefs.ERROR
    assert "scan the whole tree" in capsys.readouterr().err
    for bad in (["--build-dir", "/tmp/x"], ["--build-dir", "../x"], ["--build-dir", "."], ["--splat", "y.yaml"]):
        assert run(tree, *bad)[0] == absrefs.ERROR
        assert "absrefs: error: " in capsys.readouterr().err
    assert run(tree, "--build-dir", "build/missing")[0] == absrefs.ERROR            # no main.elf there


def test_cli_a_shift_manifest_that_does_not_fit_the_yaml_is_an_error(tree, capsys):
    (tree / "build/us-alt").mkdir()
    shift_files(tree)
    man = tree / "build/us-alt/main.shift.json"
    data = json.loads(man.read_text())
    man.write_text(json.dumps(dict(data, main_size=0x30010)))
    assert run(tree, "--build-dir", "build/us-alt", "--shift-manifest", "build/us-alt/main.shift.json")[0] == absrefs.ERROR
    assert "--shift-manifest" in capsys.readouterr().err
    assert run(tree, "--build-dir", "build/us-alt", "--shift-manifest", "build/us-alt/nope.json")[0] == absrefs.ERROR


def test_cli_the_default_tree_given_as_build_dir_is_the_default(tree):
    assert run(tree, "--build-dir", "build/us/", "--json") == run(tree, "--json")


def test_parse_map_entries_keeps_empty_inputs_and_size_and_never_lets_an_empty_one_hide_a_non_empty(tmp_path):
    (tmp_path / "m.map").write_text(
        ".main           0x0000000080010000    0x20\n"
        " .text          0x0000000080010000       0x10 a/x.o\n"
        " .text          0x0000000080010010        0x0 a/y.o\n"
        " .data\n"
        "                0x0000000080010010       0x10 a/z.o\n"
        " .text          0x0000000080010020        0x0 a/x.o\n"
        " .text          0x0000000000000040       0x40 low/q.o\n")
    entries = absrefs.parse_map_entries(tmp_path / "m.map")
    assert entries == {("a/x.o", ".text"): (0x80010000, 0x10), ("a/y.o", ".text"): (0x80010010, 0),
                       ("a/z.o", ".data"): (0x80010010, 0x10)}
    assert absrefs.parse_map(tmp_path / "m.map") == {("a/x.o", ".text"): 0x80010000, ("a/z.o", ".data"): 0x80010010}
