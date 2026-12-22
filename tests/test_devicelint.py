"""tools/devicelint.py, the lint for scheduling devices in MATCHING functions (docs/compiler.md section 7): every rule on synthetic C (a hit, and the
allowed-reason form that passes), the matching-build reduction (`#ifdef NON_MATCHING` is not MATCHING), the review cases of 2026-10-24 and 25 in reduced
form, the table (`--rules`), and `--range BASE HEAD` on a throwaway git repository (exit 0 clean, 1 findings, 2 setup error). Nothing here needs game data."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "devicelint.py"
sys.path.insert(0, str(ROOT / "tools"))
import devicelint  # noqa: E402


def lint(new, old=None):
    return devicelint.lint_source(old, new)


def rules(new, old=None):
    return sorted({h[2] for h in lint(new, old)})


def fn(body, header="void f(StgRec *a)"):
    return f"{header} {{\n{body}\n}}\n"


def run(*args, cwd=ROOT):
    r = subprocess.run([sys.executable, str(TOOL), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout, r.stderr


@pytest.mark.parametrize(("cls", "body", "wrong"), [
    ("F1", "    do { a->state++; } while (0);", "reload-block"),
    ("D12", "    if (a->state) { a->state++; } else { a->state++; }", "F1"),
])
def test_f1_and_f2_need_their_own_marker(cls, body, wrong):
    plain = fn(body)
    marked = f"/* FAKEMATCH({cls}, edited body): device (2026-11-18) */\n" + plain
    assert rules(plain) == [cls]
    assert rules(marked.replace(f"({cls},", f"({wrong},")) == [cls]
    assert rules(marked) == []
    assert rules(plain, old=marked) == [cls]


def test_self_assign_marker_accepts_d2_in_its_family_only():
    # RULES-Q1 (a) (user 2026-12-13): FAKEMATCH(self-assign) accepts the D2 self-assignment in Stg_launch_from_third_point of the
    # four authorized files alone (m7-selfassign1fix1: exact (file, function) pairs). The same marker over another function, or
    # over the same function name in another file (another overlay, main) or with no file named, is a D17 scope finding, and the
    # class accepts nothing there, so the D2 stays too.
    mark = "/* FAKEMATCH(self-assign): the rotation copied onto itself keeps the record in s0 (RULES-Q1 (a), user 2026-12-13) */\n"
    body = "    a->f00 = 1;\n    a->rot = a->rot;"
    family = fn(body, "void Stg_launch_from_third_point(StgRec *a)")
    other = fn(body, "void Stg_launch_from_second_point(StgRec *a)")

    def at(path, text):
        return sorted({h[2] for h in devicelint.lint_source(None, text, path=path)})

    assert rules(family) == ["D2"]
    for path in ("src/ovl/st0a/woods_boss.c", "src/ovl/st0c/turning_and_leashed_actors.c", "src/ovl/st10/npcs_and_shooters.c",
                 "src/ovl/st11/npcs_and_shooters.c"):
        assert at(path, mark + family) == [], path
        assert at(path, mark + other) == ["D17", "D2"], path
    for path in ("src/ovl/st02/text_80108794.c", "src/main/game_80020000.c", "src/ovl/st0a/woods_scenes_and_hopper.c", None):
        hits = [h for h in devicelint.lint_source(None, mark + family, path=path)]
        assert sorted({h[2] for h in hits}) == ["D17", "D2"], (path, hits)
        assert any(h[2] == "D17" and "covers Stg_launch_from_third_point only in" in h[3] for h in hits), hits
    assert rules(other) == ["D2"]
    assert rules(fn("    a->f00 = 1;\n    a->f00++;\n    a->f00--;", "void Stg_launch_from_third_point(StgRec *a)")) == ["D2"]


# --- D1 empty separators ----------------------------------------------------------------------------------

def test_d1_empty_do_while_zero():
    assert rules(fn("    a->f00 = 1;\n    do { } while (0);\n    a->f04 = 2;")) == ["D1"]


def test_d1_do_semicolon_while_zero():
    assert rules(fn("    a->f00 = 1;\n    do ; while (0);\n    a->f04 = 2;")) == ["D1"]


def test_d1_bare_semicolon_and_empty_block():
    assert rules(fn("    a->f00 = 1;\n    ;\n    a->f04 = 2;")) == ["D1"]
    assert rules(fn("    a->f00 = 1;\n    { }\n    a->f04 = 2;")) == ["D1"]


def test_d1_empty_asm_barrier():
    assert rules(fn('    a->f00 = 1;\n    __asm__ volatile("" ::: "memory");\n    a->f04 = 2;')) == ["D1"]


def test_d1_a_busy_wait_and_an_empty_if_body_are_not_separators():
    assert rules(fn("    while (a->f00 == 0)\n        ;\n    for (;;) ;")) == []


def test_d1_real_do_while_is_clean():
    assert rules(fn("    do {\n        a->f00++;\n    } while (a->f00 < 4);")) == []


# --- D2 cancelling operations -------------------------------------------------------------------------------

def test_d2_increment_then_decrement():
    assert rules(fn("    u8 *p = a->p;\n    p++;\n    p--;\n    p[0] = 1;")) == ["D2"]


def test_d2_add_then_subtract_the_same_amount():
    assert rules(fn("    a->f00 += 4;\n    a->f00 -= 4;")) == ["D2"]


def test_d2_self_assignment():
    assert rules(fn("    a->pos.x = a->pos.x;")) == ["D2"]


def test_d2_different_amounts_are_clean():
    assert rules(fn("    a->f00 += 4;\n    a->f00 -= 2;")) == []


# Stg_hit_spin_step as first promoted (m7-opusform2 review 1): the calls kept, their results multiplied away.
@pytest.mark.parametrize("stmt", [
    "pos.x += (rsin((s16)heading) * 0) >> 12;",
    "pos.x += (0 * rsin((s16)heading)) >> 12;",
    "a->f00 += next() * (0);",
    "a->f00 += (0) * next();",
    "a->f00 += next() * ((0x0));",
    "a->f00 += ((0)) * next();",
    "a->f00 = a->f04 + a->f08 - a->f08;",
    "a->f00 = (a->f04 - step * 4 + step * 4) & 0xFF;",
])
def test_d2_a_term_that_cancels_inside_one_expression(stmt):
    assert "D2" in rules(fn("    StgPos pos = a->pos;\n    " + stmt + "\n    use(&pos);", "void f(StgRec *a, s32 heading, s32 step)"))


@pytest.mark.parametrize("stmt", [
    "pos.x += (rsin((s16)heading) * 10) >> 12;",
    "a->f00 += next() * (10);",
    "a->f00 += (10) * next();",
    "a->f00 += next() * (0 + step);",
    "a->f00 += rsin(0) * step;",                             # a call's argument
    "a->f00 += rsin((0)) * step;",
    "a->f00 += sizeof(0) * step;",
    "if (0) *p = step;",
    "a->f00 = a->f04 + a->f08 - a->f0A;",
    "a->f00 = rand() - rand();",                             # two values, not one
    "a->f00 = (a->f04 << 2) - (a->f08 << 2);",
    "a->f00 = a->f04 + step, a->f08 = a->f0A - step;",       # two expressions
    "a->f00 = (a->f04 + step) * (a->f08 - step);",
    "a->f00 = a->f04 + step < a->f08 - step;",
    "a->f00 = table[step + 1] - table[step];",
    "a->f00 = -step - (s16)-step;",
])
def test_d2_terms_that_do_not_cancel_are_clean(stmt):
    assert "D2" not in rules(fn("    StgPos pos = a->pos;\n    " + stmt + "\n    use(&pos);", "void f(StgRec *a, s32 heading, s32 step)"))


# --- D3 volatile locals ---------------------------------------------------------------------------------------

def test_d3_volatile_local():
    assert rules(fn("    volatile s32 v;\n    v = a->f00;\n    a->f04 = v;")) == ["D3"]


def test_d3_pointer_to_volatile_hardware_is_clean():
    assert rules(fn("    volatile u32 *reg = (volatile u32 *)D_1F801810;\n    *reg = 1;")) == []


def test_d3_hardware_comment_allows_it():
    assert rules(fn("    volatile s32 v; /* hardware status word */\n    v = a->f00;\n    a->f04 = v;")) == []


# --- D4 constants parked in a local -------------------------------------------------------------------------------

def test_d4_constant_local_read_once():
    assert "D4" in rules(fn("    s32 k = 8;\n    a->f00 = k;"))


def test_d4_assigned_later_counts_too():
    assert "D4" in rules(fn("    s32 k;\n    k = 0x10;\n    a->f00 = k;"))


def test_d4_modified_is_clean():
    assert "D4" not in rules(fn("    s32 k = 8;\n    k++;\n    a->f00 = k;"))
    assert "D4" not in rules(fn("    s32 k = 8;\n    s32 *p = &k;\n    a->f00 = *p;\n    a->f04 = k;"))


def test_d4_read_in_several_statements_is_still_a_parked_constant():
    # walkstops1 review P2 (st10 Stg_intro_step): `s16 turn = 0` added to f56 and tested `== 0`, never changed
    body = "    s16 turn = 0; /* the asm adds a register that is always 0 to f56 and tests it */\n    a->f56 = (a->f56 + turn) & 0xFFF;\n    if (turn == 0) {\n        a->f09++;\n    }"
    out = lint(fn(body))
    assert [h[2] for h in out] == ["D4"] and "2 statements" in out[0][3]
    assert "D4" in rules(fn("    s32 k = 8;\n    a->f00 = k;\n    a->f04 = k;"))                  # a short name too
    assert "D4" in rules(fn("    s32 step;\n    step = 8; /* NEEDED: the step */\n    a->f00 = step;\n    a->f04 = step;"))   # a comment does not help


def test_d4_several_reads_in_one_statement_or_a_const_local_are_clean():
    assert "D4" not in rules(fn("    s32 step = 8;\n    a->f00 = (a->f04 - step) | step;"))     # one statement: the read-once rule decides (a named constant passes)
    assert "D4" not in rules(fn("    const s32 k = 8;\n    a->f00 = k;\n    a->f04 = k;"))
    assert "D4" not in rules(fn("    s32 k = a->f04;\n    a->f00 = k;\n    a->f08 = k;"))      # not a constant


def test_d4_a_descriptive_name_or_a_comment_passes():
    assert "D4" not in rules(fn("    s32 step = 8;\n    a->f00 = step;"))
    assert "D4" not in rules(fn("    s32 k = 8; /* NEEDED: the original keeps the constant in a register */\n    a->f00 = k;"))


# --- D5 unused locals ---------------------------------------------------------------------------------------

def test_d5_unused_local_and_pad_array():
    out = lint(fn("    s32 unused0[10];\n    SVECTOR unused1;\n    a->f00 = 1;"))
    assert [h[2] for h in out] == ["D5", "D5"]
    assert "pad array" in out[0][3] and "unused local" in out[1][3]


def test_d5_a_used_local_is_clean():
    assert rules(fn("    s32 t[3];\n    t[0] = 1;\n    a->f00 = t[0];")) == []


SIBS = 'INCLUDE_ASM("asm/us/main/nonmatchings/x", func_8002831C);\nINCLUDE_ASM("asm/us/main/nonmatchings/x", func_8002DEEC);\n'


@pytest.fixture
def asm_sibs(tmp_path, monkeypatch):
    """m7-harden8fix r1: SIBS's two ASM siblings as asm files with a 0x48 frame (devicelint reads them from ASM_ROOT)."""
    d = tmp_path / "asm/us/main/nonmatchings/x"
    d.mkdir(parents=True)
    for n in ("func_8002831C", "func_8002DEEC"):
        (d / f"{n}.s").write_text(f"glabel {n}\n    /* 0 0 */  addiu      $sp, $sp, -0x48\n")
    monkeypatch.setattr(devicelint, "ASM_ROOT", str(tmp_path))
    return tmp_path


def test_d5_siblings_comment_allows_it(asm_sibs):
    """The siblings are defined in the same file (here as INCLUDE_ASM lines; m7-harden8 r1: they must be) and, as assembly,
    have the frame the comment cites (m7-harden8fix r1)."""
    body = ("    s32 tv[6]; /* unused: the sibling functions func_8002831C and func_8002DEEC have the same empty slot (frame 0x48) */"
            "\n    a->f00 = 1;")
    assert rules(SIBS + fn(body)) == []


def test_d5_a_sibling_named_by_its_capcom_style_name_allows_it():
    src = "void Logo_scene_movie(void) {\n    s32 pad[2];\n    func_8002831C();\n}\n\n"
    hits = lint(src + fn("    s32 pad[2]; /* unused local area, sibling of Logo_scene_movie */\n    a->f00 = 1;"))
    assert [h for h in hits if h[1] == "f"] == [], hits


# m7-harden8 r1 (stgapply18 review P2 #1; user 2026-11-04 and 2026-11-07): the sibling must be in the same source file
@pytest.mark.parametrize("comment", [
    "shared frame slot of the sibling handlers st1e func_80103B84, st17 func_80114B80 (they fill it)",   # the st18 case
    "unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st03:Stg_anim_palette_step",   # own name
    "unused frame slot shared with the sibling Map_part_collide (in collide_moji_hud.c)",                  # named, not defined here
])
def test_harden8_d5_a_sibling_in_another_file_is_not_accepted_on_the_name(comment):
    body = f"    u8 slot[8]; /* {comment} */\n    a->f00 = 1;"
    hits = lint(SIBS + fn(body, header="void Stg_anim_palette_step(StgRec *a)"))
    assert [h[2] for h in hits] == ["D5"] and "names no sibling this source file defines" in hits[0][3], hits


def test_harden8_d5_a_sibling_defined_in_this_file_passes(asm_sibs):
    """Controls: a C sibling, a FUNCTIONAL sibling under `#ifdef NON_MATCHING` (each with the same unused slot, m7-harden8fix
    r1) and an INCLUDE_ASM sibling of this file (its asm frame the cited one)."""
    body = "    u8 slot[8]; /* unused frame slot shared with the sibling {n} (in this file, frame 0x48) */\n    a->f00 = 1;"
    c_sib = "void Map_part_collide(void) {\n    u8 pad[8];\n    func_8002831C();\n}\n\n"
    fn_sib = ("#ifdef NON_MATCHING\nvoid Map_part_probe(s32 x) {\n    u8 unused[8];\n    func_8002831C();\n}\n#else\n"
              'INCLUDE_ASM("asm/us/main/nonmatchings/x", Map_part_probe);\n#endif\n\n')
    assert [h for h in lint(c_sib + fn(body.format(n="Map_part_collide"))) if h[1] == "f"] == []
    assert [h for h in lint(fn_sib + fn(body.format(n="Map_part_probe"))) if h[1] == "f"] == []
    assert rules(SIBS + fn(body.format(n="func_8002DEEC"))) == []
    # one sibling here is enough when others are named in other overlays
    assert rules(SIBS + fn(body.format(n="func_8002DEEC and st17 func_80114B80"))) == []


def test_d5_a_sibling_comment_without_the_names_does_not():
    assert rules(fn("    s32 tv[6]; /* a sibling has it */\n    a->f00 = 1;")) == ["D5"]


def test_d5_a_local_used_only_in_a_macro_counts_as_used():
    src = "#define ST(o) buf[o] = 1\n" + fn("    u8 buf[4];\n    ST(2);\n    a->f00 = 1;")
    assert rules(src) == ["D6"]                    # used (written) in the macro body: a dead store, not an unused local
    src = "#define LD(o) (a->f00 = buf[o])\n" + fn("    u8 buf[4];\n    buf[1] = 7;\n    LD(1);")
    assert rules(src) == []


def test_d5_struct_body_members_are_not_locals():
    assert rules(fn("    struct { u32 a, b; } t;\n    t.a = 1;\n    t.b = 2;\n    a->f00 = t.a + t.b;")) == []


# --- D6 write-only locals -------------------------------------------------------------------------------------

def test_d6_dead_store():
    assert rules(fn("    s32 w;\n    w = a->f00;\n    a->f04 = 1;")) == ["D6"]


def test_d6_comment_naming_the_dead_read_allows_it():
    assert rules(fn("    s32 w;\n    w = a->f00; /* a dead read: the original loads it and drops it */\n    a->f04 = 1;")) == []


def test_d6_a_read_in_another_declarators_initialiser_is_a_use():
    assert rules(fn("    s32 x = a->f00, y = x + 1;\n    a->f04 = y;")) == []
    assert "D6" in rules(fn("    s32 x = a->f00, y = 2;\n    a->f04 = y;"))    # the plain dead store is still caught


def test_d6_a_store_through_a_pointer_local_is_a_use():
    assert rules(fn("    u8 *p = (u8 *)a;\n    p[4] = 1;\n    *p = 2;\n    p->f = 3;")) == []


# --- D7 early address ---------------------------------------------------------------------------------------------

def test_d7_address_held_across_a_call_for_one_use():
    body = "    s16 *c;\n    c = &a->f1D8;\n    Table_lookup_entry_stage(a);\n    a->f04 = 1;\n    *c = 0;"
    assert "D7" in rules(fn(body))


def test_d7_initialiser_form():
    body = "    u8 *g = (u8 *)a + 0x348;\n    Table_lookup_entry_stage(a);\n    a->f04 = 1;\n    g[0] = 0;"
    assert "D7" in rules(fn(body))


def test_d7_an_address_snapshot_before_a_call_that_moves_its_index_is_clean():
    body = "    s32 *p = &a->items[a->index];\n    advance(a);\n    *p = 0;"
    assert "D7" not in rules(fn(body))
    assert "D7" not in rules(fn("    s32 *p;\n    p = &a->items[a->index];\n    advance(a);\n    a->f04 = 1;\n    *p = 0;"))
    assert "D7" not in rules(fn("    s32 *p = &a->next->f10;\n    advance(a);\n    *p = 0;"))     # a pointer loaded from memory on the way
    assert "D7" in rules(fn("    s32 *p = &a->items[3];\n    advance(a);\n    a->f04 = 1;\n    *p = 0;"))     # a literal subscript is stable


def test_d7_typed_subrecord_pointer_with_two_field_accesses_is_clean():
    """User ruling 2026-10-26 (docs/d7-study.md): a named, typed sub-record pointer used for 2+ field accesses is MATCHING, also across a call."""
    two = "    StgSub *sub = &a->sub;\n    Table_lookup_entry_stage(a);\n    sub->f04 = sub->f08 + 1;"
    assert "D7" not in rules(fn(two))
    assert "D7" not in rules(fn("    StgSub *sub;\n    sub = &a->sub;\n    Table_lookup_entry_stage(a);\n    sub->f04 |= 1;\n    sub->f08 = 2;"))


def test_d7_typed_pointer_used_once_and_raw_byte_pointers_stay_flagged():
    assert "D7" in rules(fn("    StgSub *sub = &a->sub;\n    Table_lookup_entry_stage(a);\n    sub->f04 = 1;"))                    # one access: the device
    assert "D7" in rules(fn("    StgSub *sub = &a->sub;\n    Table_lookup_entry_stage(a);\n    sub->f04 = sub->f04 + 1;"))           # two accesses of one field (read-modify-write): still one field (m7-d7conv1-r1 review P2)
    assert "D7" in rules(fn("    StgSub *sub = &a->sub;\n    Table_lookup_entry_stage(a);\n    sub->f04 += sub->f04;"))
    assert "D7" in rules(fn("    u8 *sub = (u8 *)a + 0x348;\n    Table_lookup_entry_stage(a);\n    sub[0] = sub[1];"))                  # raw byte pointer, two accesses
    assert "D7" in rules(fn("    u32 *sub = &a->f2C;\n    Table_lookup_entry_stage(a);\n    sub->f = sub->g;"))                    # scalar pointer


def test_d7_used_before_the_call_or_passed_to_it_is_clean():
    assert "D7" not in rules(fn("    u8 *g = (u8 *)a + 0x348;\n    g[0] = 1;\n    Table_lookup_entry_stage(a);"))
    assert "D7" not in rules(fn("    u8 *g = (u8 *)a + 0x348;\n    Table_lookup_entry_stage(g);\n    g[0] = 1;"))


def test_d7_a_base_pointer_used_through_the_function_is_clean():
    body = "    u8 *g = (u8 *)a + 0x348;\n    Table_lookup_entry_stage(a);\n    g[0] = 1;\n    g[1] = 2;"
    assert "D7" not in rules(fn(body))


def test_d7_raw_pointer_used_twice_after_the_call_gets_no_r2_exception():
    for declaration in ("u8 *p = (u8 *)a + 0x348;", "u32 *p = (u32 *)&a->f2C;"):
        single = D7_TYPES + fn(f"    {declaration}\n    advance(a);\n    *p = 1;")
        assert "D7" in rules(single)
        twice = single.replace("*p = 1;", "*p = 1;\n    *p = 2;")
        assert "D7" not in rules(twice)  # the pre-r1 multi-statement base behavior
    assert "D7" not in rules(D7_TYPES + fn("    u32 *p = &a->f2C;\n    advance(a);\n    *p = 1;"))


def test_d7_base_is_a_pointer_local_and_the_use_sits_in_one_case():
    """families16 review P2 (st09 Stg_interactive_object_talk): `s2 = (u8 *)arg0 + 0x308` with `arg0` a local copy of the parameter, used only in case 5."""
    head = "void f(u8 *h)"
    body = ("    StgRec *arg0 = (StgRec *)h;\n    u8 *s2 = (u8 *)arg0 + 0x308 /* PS1-layout */;\n\n    switch (arg0->f09) {\n"
            "    case 0:\n        func_80109FA0(arg0);\n        break;\n    case 5:\n        *(u32 *)(s2 + 4) = 1;\n        break;\n    }")
    assert "D7" in rules(fn(body, head))
    assert "D7" in rules(fn(body.replace("u8 *s2 = (u8 *)arg0 + 0x308 /* PS1-layout */;", "u8 *s2;\n    s2 = (u8 *)arg0 + 0x308;"), head))      # the assignment form


def test_d7_pointer_local_base_near_misses_stay_clean():
    head = "void f(u8 *h)"
    pre = "    StgRec *arg0 = (StgRec *)h;\n"
    # the address is used in two cases: a base held for several uses is not the device
    assert "D7" not in rules(fn(pre + "    u8 *s2 = (u8 *)arg0 + 0x308;\n    switch (arg0->f09) {\n    case 0:\n        func_80109FA0(arg0);\n        *(u32 *)(s2 + 4) = 1;\n"
                                "        break;\n    case 5:\n        *(u32 *)(s2 + 8) = 1;\n        break;\n    }", head))
    # used before any call
    assert "D7" not in rules(fn(pre + "    u8 *s2 = (u8 *)arg0 + 0x308;\n    *(u32 *)(s2 + 4) = 1;\n    func_80109FA0(arg0);", head))
    # a value loaded through the base is not an address
    assert "D7" not in rules(fn(pre + "    u8 *s2 = (u8 *)arg0->p + 0x308;\n    func_80109FA0(arg0);\n    *(u32 *)(s2 + 4) = 1;", head))
    # a plain integer base is not an address
    assert "D7" not in rules(fn(pre + "    s32 n = arg0->f04;\n    s32 m = n + 8;\n    func_80109FA0(arg0);\n    arg0->f08 = m;", head))


def test_d7_a_base_changed_between_the_address_and_its_use_is_a_snapshot():
    """m7-devicelint2 review P2: `saved = base + 8` held across a call, then `base` is reassigned or moved: `base + 8` at the use would be another address."""
    pre = "    u8 *base = a->p;\n    u8 *saved = base + 8;\n    Table_lookup_entry_stage(a);\n"
    use = "    saved[0] = 1;"
    assert "D7" in rules(fn(pre + "    base[0] = 2;\n" + use))                                      # the base only read: still the device
    assert "D7" not in rules(fn(pre + "    base = a->q;\n    base[0] = 2;\n" + use))                  # reassigned
    assert "D7" not in rules(fn(pre + "    base += 4;\n    base[0] = 2;\n" + use))                    # compound-modified
    assert "D7" not in rules(fn(pre + "    base++;\n    base[0] = 2;\n" + use))                       # incremented
    assert "D7" not in rules(fn(pre + "    func_8002F9C5(&base);\n" + use))                          # address taken and passed
    assert "D7" in rules(fn(pre + "    func_8002F9C5(&base->f08);\n" + use))                    # the address of a member leaves the base as it was
    # the same with the base a parameter and the address an assignment
    head = "void f(u8 *p)"
    assert "D7" in rules(fn("    u8 *s;\n    s = p + 8;\n    Table_lookup_entry_stage(p);\n    s[0] = 1;", head))
    assert "D7" not in rules(fn("    u8 *s;\n    s = p + 8;\n    Table_lookup_entry_stage(p);\n    p = (u8 *)a;\n    s[0] = 1;", head))


def test_d7_a_write_on_a_path_that_cannot_reach_the_use_is_not_a_change():
    """m7-devicelint2-r2 review P2 1: `base = a->q;` in a block that returns before the use: every path to the use keeps the original base."""
    pre = "    u8 *base = a->p;\n    u8 *saved = base + 8;\n    Table_lookup_entry_stage(a);\n"
    use = "    saved[0] = 1;"
    assert "D7" in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n        return;\n    }\n" + use))
    # m7-devicelint2-r3 review P2: only `return` ends the path; a `break` or `goto` may reach the use with the changed base (a snapshot, so no D7)
    assert "D7" not in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n        goto out;\n    }\n" + use + "\nout:\n    return;"))
    assert "D7" not in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n        goto use;\n    }\nuse:\n" + use))
    assert "D7" not in rules(fn(pre + "    while (a->n--) {\n        if (a->flag) {\n            base += 4;\n            break;\n        }\n    }\n" + use))
    # near misses: the block falls through, or the use sits inside the block, or the write is not in a block that ends
    assert "D7" not in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n    }\n" + use))
    assert "D7" not in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n        func_8002F9C5(a);\n        saved[0] = 1;\n        return;\n    }\n    saved[1] = 2;"))
    assert "D7" not in rules(fn(pre + "    base = a->q;\n" + use))
    assert "D7" not in rules(fn(pre + "    if (a->flag) {\n        base = a->q;\n        return;\n    }\n    base = a->r;\n" + use))


def test_d7_an_inner_variable_of_the_same_name_is_not_the_base():
    """m7-devicelint2-r2 review P2 2: `{ u8 *base = a->q; base[0] = 2; }` declares another `base`: the outer one never changes."""
    pre = "    u8 *base = a->p;\n    u8 *saved = base + 8;\n    Table_lookup_entry_stage(a);\n"
    use = "    saved[0] = 1;"
    assert "D7" in rules(fn(pre + "    {\n        u8 *base = a->q;\n        base[0] = 2;\n    }\n" + use))
    assert "D7" in rules(fn(pre + "    {\n        u8 *base = a->q;\n        base += 4;\n        base[0] = 2;\n    }\n" + use))
    # near misses: the inner variable's scope has ended, so a write after the block is the outer base again
    assert "D7" not in rules(fn(pre + "    {\n        u8 *base = a->q;\n        base[0] = 2;\n    }\n    base = a->r;\n" + use))
    # a variable of another name declared in the block does not hide a write to the outer base
    assert "D7" not in rules(fn(pre + "    {\n        u8 *other = a->q;\n        base = other;\n    }\n" + use))


def test_d7_a_pointer_loaded_from_memory_is_not_an_address():
    body = "    u8 *g = a->p;\n    Table_lookup_entry_stage(a);\n    g[0] = 1;"
    assert "D7" not in rules(fn(body))


D7_TYPES = """
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef struct { u16 flags; u16 count; } StgSub;
typedef struct { u32 f2C; u8 bytes[8]; StgSub sub; } StgRec;
typedef struct { u16 flags; u16 count; } OtherSub;
"""


@pytest.mark.parametrize("declaration,use", [
    ("u32 *p = &a->f2C;", "*p = 1;"),
    ("StgSub *p = &a->sub;", "p->flags |= 1;"),
    ("u8 *p = a->bytes;", "consume(p);"),
    ("StgSub *p = (StgSub *)((u8 *)a + 0x308);", "p->flags = 1;"),
])
def test_d7_r1_typed_field_or_view_without_call(declaration, use):
    source = D7_TYPES + fn(f"    {declaration} /* addiu a1,a0,offset at entry */\n    a->f2C = 0;\n    {use}")
    assert "D7" not in rules(source)


@pytest.mark.parametrize("declaration,use", [
    ("u32 *p = &a->f2C;", "*p = 1;"),
    ("StgSub *p = &a->sub;", "p->flags |= 1;"),
    ("u8 *p = &a->bytes;", "consume(p);"),  # pointer to an array has the wrong type
])
def test_d7_r2_real_member_type_after_one_call(declaration, use):
    source = D7_TYPES + fn(f"    {declaration}\n    advance(a);\n    {use}")
    assert ("D7" in rules(source)) == ("bytes" in declaration)


def test_d7_r2_exclusive_calls_are_one_call_per_path():
    source = D7_TYPES + fn("    u32 *p = &a->f2C;\n    if (a->sub.flags) {\n        advance(a);\n    } else {\n        retreat(a);\n    }\n    *p = 1;")
    assert "D7" not in rules(source)


def test_d7_r2_call_free_switch_before_exclusive_calls_is_clean():
    source = D7_TYPES + fn("    StgSub *p = &a->sub;\n    switch (a->f2C) {\n    case 0: a->f2C = 1; break;\n    case 1: break;\n    default: return;\n    }\n    if (a->f2C) { advance(a); } else { retreat(a); }\n    if (a->f2C) { p->flags |= 1; }")
    assert "D7" not in rules(source)


@pytest.mark.parametrize("declaration", [
    "u8 *p = (u8 *)a + 0x308;",
    "OtherSub *p = (OtherSub *)&a->sub;",
    "OtherSub *p = &a->sub;",
    "StgSub *p = (StgSub *)&a->sub;",
    "StgSub *p = (StgSub *)((u8 *)a + 0x308);",
    "s32 *p = &a->f2C;",
    "StgSub *p; p = &a->sub;",
])
def test_d7_r2_raw_cast_wrong_type_view_or_late_set_still_flagged(declaration):
    assert "D7" in rules(D7_TYPES + fn(f"    {declaration}\n    advance(a);\n    consume(p);"))


@pytest.mark.parametrize("use", ["*p = *p + 1;", "consume(p, p);", "*p = 1; *p = 2;"])
def test_d7_r2_multiple_occurrences_do_not_get_exception(use):
    source = D7_TYPES + fn(f"    u32 *p = &a->f2C;\n    advance(a);\n    {use}")
    src = devicelint.Src(source)
    func = devicelint.Fn(src, "f", src.comment_lines())
    local = func.locals[0]
    assert not devicelint.d7_real_member(func, local, local.stmt_idx, min(local.reads), local.init)
    # D7 historically counts use statements, while R2 requires one occurrence.
    assert ("D7" in rules(source)) == (use != "*p = 1; *p = 2;")


@pytest.mark.parametrize("address", ["MEMMAP_PTR(SCRATCHPAD(1))", "PS1_KUSEG_P(u8, 1)", "SCRATCHPAD(1)"])
def test_d7_memmap_address_macros_are_not_calls(address):
    source = D7_TYPES + fn(f"    u32 *p = &a->f2C;\n    *(u8 *){address} = 2;\n    *p = 1;")
    assert "D7" not in rules(source)
    assert devicelint.d7_call_count(f"*(u8 *){address} = 2;") == 0
    assert devicelint.d7_call_count(f"*(u8 *)MEMMAP_PTR(compute_address()) = 2;") == 1


@pytest.mark.parametrize("calls", [
    "advance(a); retreat(a);",
    "s32 result = advance(a); retreat(a);",
    "advance(retreat(a));",
    "if (advance(a)) { retreat(a); }",
    "if (a->sub.flags) { advance(a); } retreat(a);",
    "while (a->sub.flags) { advance(a); }",
    "(*callback)(a); retreat(a);",
    "callbacks[0](a); retreat(a);",
    "UNKNOWN_HELPER(a); retreat(a);",
    "STG_UNKNOWN_HELPER(a); retreat(a);",
])
def test_d7_r2_multiple_calls_still_flagged(calls):
    assert "D7" in rules(D7_TYPES + fn(f"    u32 *p = &a->f2C;\n    {calls}\n    *p = 1;"))


@pytest.mark.parametrize("call", ["s32 result = advance(a);", "(*callback)(a);", "callbacks[0](a);"])
def test_d7_r2_initializer_or_indirect_one_call_is_clean(call):
    assert "D7" not in rules(D7_TYPES + fn(f"    u32 *p = &a->f2C;\n    {call}\n    *p = 1;"))


def test_d7_r2_reassigned_pointer_does_not_get_exception():
    src = devicelint.Src(D7_TYPES + fn("    u32 *p = &a->f2C;\n    p = &a->f2C;\n    advance(a);\n    *p = 1;"))
    func = devicelint.Fn(src, "f", src.comment_lines())
    local = func.locals[0]
    assert not devicelint.d7_real_member(func, local, 0, len(func.stmts) - 1, local.init)


def test_d7_r2_missing_type_information_still_flagged():
    assert "D7" in rules(fn("    u32 *p = &a->f2C;\n    advance(a);\n    *p = 1;"))


@pytest.mark.parametrize("member,pointer,flagged", [
    ("unsigned int", "unsigned int", False),
    ("unsigned int", "int", True),
    ("int", "unsigned int", True),
    ("int", "int", False),
    ("const u32", "u32", True),
    ("const u32", "const u32", False),
    ("u32", "const u32", True),
])
def test_d7_r2_declared_signedness_and_qualifiers(member, pointer, flagged):
    source = f"typedef unsigned int u32; typedef struct {{ {member} word; }} Rec;\n"
    source += fn(f"    {pointer} *p = &a->word;\n    advance(a);\n    consume(p);", "void f(Rec *a)")
    assert ("D7" in rules(source)) == flagged


def test_d7_r1_cast_expression_is_not_an_intervening_call():
    assert "D7" not in rules(D7_TYPES + fn("    StgSub *p = (StgSub *)((u8 *)a + 0x308);\n    a->f2C = *(u32 *)(a->bytes);\n    p->flags = 1;"))


def test_d7_r2_exact_member_type_from_header(tmp_path):
    (tmp_path / "records.h").write_text(D7_TYPES)
    source = fn("    u32 *p = &a->f2C;\n    advance(a);\n    *p = 1;")
    assert not any(h[2] == "D7" for h in devicelint.lint_source(None, source, str(tmp_path)))


# --- D8 field-offset views ----------------------------------------------------------------------------------------

def test_d8_byte_pointer_from_one_member_to_another():
    assert rules(fn("    func_80031BEC((u8 *)&a->f10 + 8);")) == ["D8"]
    assert rules(fn("    a->f00 = ((u8 *)&a->sub)[5];")) == ["D8"]


def test_d8_a_dereferenced_cast_plus_one_is_a_value_not_a_pointer():
    assert rules(fn("    a->f0D = *(u8 *)&a->f0C + 1;")) == []
    assert rules(fn("    t = *(s8 *)&a->f352 + 1;\n    a->f00 = t;")) == []
    assert rules(fn("    *((u8 *)&a->f0C + 1) = 0;")) == ["D8"]      # the dereference of the sum is the byte view


def test_d8_the_whole_record_or_a_zero_offset_is_clean():
    assert rules(fn("    func_80031BEC((u8 *)&a->f10 + 0);")) == []
    assert rules(fn("    func_80031BEC((u8 *)a + 8);")) == []


def test_d8_overlapping_record_extern():
    src = ("typedef struct { s16 cos, sin; } SinCos;\nPS1_LAYOUT(SinCos, 4);\nextern SinCos D_80099AD8[];\nextern SinCos D_80099ADA[];\n"
           + fn("    a->f00 = D_80099ADA[1].cos;\n    a->f04 = D_80099AD8[1].cos;"))
    out = lint(src)
    assert [h[2] for h in out] == ["D8"] and "D_80099ADA" in out[0][3]


def test_d8_a_scalar_array_inside_a_record_is_the_project_form():
    src = ("typedef struct { s16 a, b; } Rec;\nPS1_LAYOUT(Rec, 4);\nextern Rec D_80099AD8[];\nextern s16 D_80099ADA[];\n"
           + fn("    a->f00 = D_80099ADA[1];\n    a->f04 = D_80099AD8[1].a;"))
    assert rules(src) == []


def test_d8_the_pair_must_be_new_in_the_range():
    src = ("typedef struct { s16 cos, sin; } SinCos;\nPS1_LAYOUT(SinCos, 4);\nextern SinCos D_80099AD8[];\nextern SinCos D_80099ADA[];\n"
           + fn("    a->f00 = D_80099ADA[1].cos;"))
    old = src.replace("a->f00 = D_80099ADA[1].cos;", "a->f00 = 1;")
    assert rules(src, old) == []                # the declarations were there already, only the body changed


# --- D9 narrow counters ----------------------------------------------------------------------------------------------

LOOP = "    {t} i;{c}\n    for (i = 0; i < 4; i++) {{\n        a->f00 += i;\n    }}"


def test_d9_narrow_counter_without_evidence():
    assert rules(fn(LOOP.format(t="s16", c=""))) == ["D9"]
    assert rules(fn(LOOP.format(t="u8", c=" /* an s32 counter makes the loop 56 B smaller (formlint) */"))) == ["D9"]


def test_d9_asm_evidence_passes():
    c = " /* sign-extended after every step: an sll / sra pair by 16, which only a halfword counter produces */"
    assert rules(fn(LOOP.format(t="s16", c=c))) == []


def test_d9_wide_counter_and_non_counter_are_clean():
    assert rules(fn(LOOP.format(t="s32", c=""))) == []
    assert rules(fn("    u8 mode;\n    mode = a->f00;\n    a->f04 = mode;")) == []


def test_d9_do_while_counter():
    assert rules(fn("    s16 i;\n    i = 0;\n    do {\n        a->f00 += i;\n        i = i + 1;\n    } while (i < 4);")) == ["D9"]


# --- D10 scheduler comments ---------------------------------------------------------------------------------------------

def test_d10_register_allocation_comment():
    assert rules(fn("    a->f08 = 1; /* stored first: it gives the constants the original registers and scheduling */")) == ["D10"]
    assert rules(fn("    u8 *g = (u8 *)a; /* a local: gcc keeps it in a saved register */\n    g[0] = 1;")) == ["D10"]


def test_d10_the_doc_comment_above_counts():
    assert rules("/* Plain C. The unused locals keep its frame (0xA8). */\n" + fn("    a->f00 = 1;")) == ["D10"]


def test_d10_needed_comment_and_formlint_site_pass():
    assert rules(fn("    a->f08 = 1; /* NEEDED: shares the original's register allocation with the next store */")) == []
    assert rules(fn("    s16 w; /* kept s16: widening changes the register allocation (formlint) */\n    w = a->f00;\n    a->f04 = w;")) == []


def test_d10_the_sibling_frame_slot_comment_that_d5_allows_is_clean(asm_sibs):
    body = ("    s32 pad[6]; /* unused frame slot shared by sibling functions func_8002831C and func_8002DEEC, frame 0x48 */\n"
            "    a->f00 = 1;")
    assert rules(SIBS + fn(body)) == []
    assert "D10" in rules(fn("    s32 pad[6]; /* unused frame slot: it fixes the frame size */\n    a->f00 = 1;"))   # without the siblings it is still a device


def test_d10_the_threads_scheduler_and_an_animation_frame_size_are_the_game():
    assert rules(fn("    a->f08 = 1; /* hands the value to the thread scheduler and switches threads */")) == []
    assert rules(fn("    a->f08 = 1; /* the counter and the 6-frame size cycle advance */")) == []
    assert rules(fn("    a->f08 = 1; /* the scheduler places the load */")) == ["D10"]
    assert rules(fn("    a->f08 = 1; /* kept: it fixes the frame size */")) == ["D10"]


def test_d10_a_comment_about_the_game_is_clean():
    assert rules(fn("    a->f08 = 1; /* the next wave of the spawn schedule starts here */")) == []


def test_d10_a_comment_that_says_the_original_schedules_it_so():
    # walkstops1 review P2 (st10 Stg_intro_step): the state read is ordered before the player address only for scheduling
    assert rules(fn("    u32 st = a->f09; /* read before the Player_work address so cc1 schedules the load first */\n    a->f00 = st;")) == ["D10"]
    assert rules(fn("    a->f10 = 1; /* stored before f158: the order the original schedules */")) == ["D10"]
    assert rules(fn("    a->f10 = 1; /* the other order schedules the f0E store earlier */")) == ["D10"]
    assert rules(fn("    a->f10 = 1; /* x, y, z: another order changes the load schedule */")) == ["D10"]
    assert rules(fn("    a->f10 = 1; /* the game schedules the next wave here */")) == []
    assert rules(fn("    a->f10 = 1; /* the same two schedules as the sibling handler */")) == []


# --- D13 early table pointer (F354) ---------------------------------------------------------------------------------------------

F354 = """    u32 *extra;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = 3;
    extra = &D_8011AD44[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(D_8011AD1C[D_800C1B61[0]]);"""


def test_d11_st17_entry_setup_shape():
    assert rules(fn(F354, "void Stg_entry_setup(u32 off)")) == ["D13"]
    h = lint(fn(F354, "void Stg_entry_setup(u32 off)"))[0]
    assert h[0] == 4 and "extra" in h[3] and "&D_8011AD44[D_800C1B61[0]]" in h[3]


def test_d11_other_forms_of_the_entry_and_the_use():
    body = "    u32 *e = D_80100DA4 + D_800C1B61[0];\n    D_800B55FE[0] = 1;\n    a->f50 = e[0];"
    assert rules(fn(body)) == ["D13"]
    body = "    StgRec *e;\n    e = &D_80100DA4[Cur_stage];\n    a->f48 = 1;\n    a->f4C = 2;\n    a->f50 = e->f00;"
    assert rules(fn(body)) == ["D13"]


def test_d11_not_flagged():
    store = "    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;\n"
    head = "    u32 *extra;\n    extra = &D_8011AD44[D_800C1B61[0]];\n"
    hdr = "void f(u32 off, s32 i)"
    assert rules(fn(head + "    a->f50 = *extra;", hdr)) == []                                       # used at once: nothing between
    assert rules(fn(head + store + "    a->f50 = *extra;\n    a->f54 = extra[1];", hdr)) == []          # used twice: a value
    assert rules(fn(head + "    func_80100000();\n    a->f50 = *extra;", hdr)) == []                 # a call between (D7's ground, and D7 refuses a variable index)
    assert rules(fn(head + "    a->f48 = func_80100000();\n    a->f50 = *extra;", hdr)) == []        # a store whose value is a call: the call guard
    assert rules(fn(head + "    off = 3;\n    a->f50 = *extra;", hdr)) == []                         # a local assigned between, not a memory store
    assert rules(fn(head + "    D_800C1B61[0] = 2;\n    a->f50 = *extra;", hdr)) == []                # the store writes the index: the early entry is a real snapshot
    assert rules(fn(head + "    D_8011AD44[0] = 2;\n    a->f50 = *extra;", hdr)) == []                # the store writes the table
    assert rules(fn(head + "    a->f48 = D_800C1B61[0]++;\n    a->f50 = *extra;", hdr)) == []         # the index moves on the store's right side
    assert rules(fn(head + store + "    a->f50 = extra[0] + extra[1];", hdr)) == []                  # two reads in one expression: a value
    assert rules(fn(head + store + "    func_80100000(extra);", hdr)) == []                           # passed on, not dereferenced
    assert rules(fn("    u32 *extra = &D_8011AD44[i];\n" + store + "    a->f50 = *extra;", hdr)) == []    # indexed by a parameter
    assert rules(fn(head + "    if (off) {\n    a->f48 = off;\n    a->f50 = *extra;\n    }", hdr)) == []  # set and use in different blocks
    assert rules(fn("    u32 *extra = &D_8011AD44[D_800C1B61[0]];\n    a->f48 = off;\n    extra = &D_8011AD44[1];\n"
                    "    a->f50 = *extra;", hdr)) == []                                                # assigned twice
    assert rules(fn(head + store + "    a->f50 = *extra;\n    extra = &D_8011AD44[1];", hdr)) == []    # assigned again after the use: the single-write guard


def test_d11_comparison_and_shift_before_the_pointer():
    store = "    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;\n"
    head = "    u32 *extra;\n    extra = &D_8011AD44[D_800C1B61[0]];\n"
    hdr = "void f(u32 off)"
    assert rules(fn(head + store + "    a->f50 = off>extra[0];", hdr)) == ["D13"]                    # `>` is a comparison, not `->`
    assert rules(fn(head + store + "    a->f50 = off>>extra[0];", hdr)) == ["D13"]                   # `>>` is a shift, not `->`


def test_d11_member_named_like_the_pointer():
    store = "    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;\n"
    head = "    u32 *extra;\n    extra = &D_8011AD44[D_800C1B61[0]];\n"
    hdr = "void f(u32 off)"
    assert rules(fn(head + store + "    a->f50 = *extra + b->extra;", hdr)) == ["D13"]               # the member is not a second read
    assert rules(fn(head + store + "    func_80100000(extra, b->extra[0]);", hdr)) == []             # the member's `[` is not the pointer's


def test_d11_ignores_functional_bodies():
    src = "#ifdef NON_MATCHING\n" + fn(F354, "void Stg_entry_setup(u32 off)") + "#else\nINCLUDE_ASM(\"asm/x\", Stg_entry_setup);\n#endif\n"
    assert rules(src) == []


# --- D14 cast word store/read at +0x15C ----------------------------------------------------------------------------------------

def test_d14_byte_offset_form_store_and_read():
    assert rules(fn("    *(u32 *)((u8 *)a + 0x15C) = 0;")) == ["D14"]
    assert rules(fn("    *(u32 *) ((u8 *)a + 0x15c) = 0; /* PS1-layout */")) == ["D14"]          # the comment does not allow it
    assert rules(fn("    a->f10 = *(u32 *)((u8 *)a + 0x15C);")) == ["D14", "D22"]
    assert rules(fn("    *(s32 *)((u8 *)a->f40 + 0x15C) = 0;")) == ["D14"]
    h = lint(fn("    *(u32 *)((u8 *)a + 0x15C) = 0;"))[0]
    assert "store" in h[3] and "*(u32 *)((u8 *)a + 0x15C)" in h[3]
    h = lint(fn("    a->f10 = *(u32 *)((u8 *)a + 0x15C);"))[0]
    assert "read" in h[3]


def test_d14_member_address_form_store_and_read():
    assert rules(fn("    *(u32 *)&a->f15C = 0x200;")) == ["D14"]
    assert rules(fn("    *(u32 *)&a->f15C |= 0x200;")) == ["D14"]
    assert rules(fn("    if (*(u32 *)&a->f15C != 0) a->f10 = 1;")) == ["D14"]
    assert "read" in lint(fn("    if (*(u32 *)&a->f15C == 0) a->f10 = 1;"))[0][3]


def test_d14_not_flagged():
    assert rules(fn("    a->f15C = 0x200;")) == []                                                 # a halfword field store
    assert rules(fn("    a->f15E = a->f15C;")) == []
    assert rules(fn("    *(u16 *)((u8 *)a + 0x15C) = 0;")) == []                                   # a halfword cast
    assert rules(fn("    *(u32 *)((u8 *)a + 0x160) = 0;")) == []                                   # another offset
    assert rules(fn("    *(u32 *)&a->f160 = 0;")) == []
    assert rules(fn("    *(u32 *)((u8 *)a + 0x15C0) = 0;")) == []


def test_d14_macro_allowed_and_checked():
    # m7-scalez1 (ruling 2026-11-07): the named macro is allowed; the hand-written cast stays flagged
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(a, 0x200, 0x4210);")) == []
    assert rules(fn("    STG_SET_SCALEZ_COLOUR((StgRec *)obj, size_b, 0);")) == []
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(&D_x[i], f(1), a->f10 >> 1);")) == []              # z/colour may be any expression
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(a, 0x200, 0);\n    *(u32 *)&a->f15C = 0;")) == ["D14"]
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(a++, 0x200, 0);")) == ["D14"]                      # record evaluated twice on PC
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(a = b, 0x200, 0);")) == ["D14"]
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(get(), 0x200, 0);")) == ["D14"]
    assert rules(fn("    STG_SET_SCALEZ_COLOUR(a, 0x42100200);")) == ["D14"]                      # two arguments
    assert "side effect" in lint(fn("    STG_SET_SCALEZ_COLOUR(a++, 0x200, 0);"))[0][3]


def test_d14_operand_is_bounded():
    # m7-cast15c1 r1 review P2-1: a later f15C read must not be attached to a word access at another offset
    assert rules(fn("    *(u32 *)&a->f160 = a->f15C;")) == []
    assert rules(fn("    *(u32 *)((u8 *)a + 0x160) = a->f15C;")) == []
    # Still no D14: the halfword read is now independently refused by M39/D22.
    assert rules(fn("    *(u32 *)&a->f160 = *(u16 *)((u8 *)a + 0x15C);")) == ["D22"]
    assert rules(fn("    *(u32 *)((u8 *)a + 0x160 + 0x15C) = 0;")) == []                       # 0x2BC
    assert rules(fn("    *(u32 *)((u8 *)a + 0x15C * 2) = 0;")) == []                           # 0x2B8
    assert rules(fn("    *(u32 *)((u8 *)a + i + 0x15C) = 0;")) == []                           # a variable offset
    assert rules(fn("    *(u32 *)&a->f15C.x = 0;")) == []                                       # a member of f15C, not f15C


def test_d14_offset_and_operand_forms():
    assert rules(fn("    *(u32 *)((u8 *)a + 0x100 + 0x5C) = 0;")) == ["D14"]                    # constants summing to 0x15C
    assert rules(fn("    *(u32 *)((u8 *)a + 0x160 - 4) = 0;")) == ["D14"]
    assert rules(fn("    *(u32 *)((u8 *)a + 348) = 0;")) == ["D14"]                             # decimal 0x15C
    assert rules(fn("    *(u32 *)(&a->f15C) = 0;")) == ["D14"]
    assert rules(fn("    *(u32 *)&(a->f15C) = 0;")) == ["D14"]
    assert rules(fn("    *(u32 *)&((StgRec *)p)->f15C = 0;")) == ["D14"]
    assert rules(fn("    *(u32 *)&tbl[i].f15C = 0;")) == ["D14"]
    assert rules(fn("    a->f160 = *(u32 *)&a->f15C;")) == ["D14"]
    assert "read" in lint(fn("    a->f160 = *(u32 *)&a->f15C;"))[0][3]
    assert "store" in lint(fn("    *(u32 *)&a->f15C = a->f160;"))[0][3]


def test_d14_ignores_functional_bodies():
    src = "#ifdef NON_MATCHING\n" + fn("    *(u32 *)((u8 *)a + 0x15C) = 0;") + "#else\nINCLUDE_ASM(\"asm/x\", f);\n#endif\n"
    assert rules(src) == []


# --- the matching-build reduction -----------------------------------------------------------------------------------------

def test_only_matching_functions_are_checked():
    src = "#ifdef NON_MATCHING\n" + fn("    s32 pad[4];\n    a->f00 = 1;") + "#else\nINCLUDE_ASM(\"asm/x\", f);\n#endif\n"
    assert lint(src) == []
    plain = fn("    s32 pad[4];\n    a->f00 = 1;")
    assert rules(plain) == ["D5"]


def test_an_else_branch_of_non_matching_is_the_matching_function():
    src = "#ifdef NON_MATCHING\nvoid f(StgRec *a) {\n}\n#else\n" + fn("    s32 pad[4];\n    a->f00 = 1;") + "#endif\n"
    assert rules(src) == ["D5"]


def test_unchanged_functions_are_not_linted():
    body = fn("    s32 pad[4];\n    a->f00 = 1;")
    assert rules(body, body) == []
    assert rules(body, body.replace("a->f00 = 1", "a->f00 = 2")) == ["D5"]


def test_comments_and_strings_are_not_code():
    assert rules(fn('    /* s32 pad[4]; do { } while (0); */\n    D_x = "x++; x--;";')) == []


# --- the review cases of 2026-10-24 / 25, reduced -----------------------------------------------------------------------------

def test_case_sweep78_narrow_counter_justified_by_a_size():
    src = fn("    s16 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint) */\n    i = 0;\n    do {\n        f(i);\n        i++;\n    } while (i < 2);")
    assert rules(src) == ["D9"]


def test_case_sweep79_early_address_for_a_saved_register():
    body = ("    s16 *clear;\n    clear = &a->f1D8; /* a pointer local set before the call: gcc keeps it in a saved register as the original does */\n"
            "    Table_lookup_entry_stage(a);\n    a->f158 = 1;\n    *clear = 0;")
    assert rules(fn(body)) == ["D10", "D7"]


def test_case_lane4jk_pad_locals_and_dead_copy():
    body = "    s32 unused0[10];\n    SVECTOR unused1;\n    SVECTOR found;\n    found = a->v;\n    a->f00 = 1;"
    assert [h[2] for h in lint(fn(body))] == ["D5", "D5", "D6"]


def test_case_families6_empty_loop_with_a_permuter_comment():
    body = "    a->f00 = 1;\n    do { } while (0); /* permuter: an empty statement here fixes the register order */\n    a->f04 = 2;"
    assert rules(fn(body)) == ["D1", "D10"]


# --- D16 hand-written cast store wider than its field ---------------------------------------------------------------------------

WIDE = ("typedef struct { u16 lo; u16 hi; u8 b0; u8 b1; u16 pad0; u32 word; u8 arr[4]; u16 f15C; u16 f15E; } WideRec;\n"
        "typedef struct { u16 a; union { u32 w; u16 h[2]; } u; } UnionRec;\n")


def d16(body, header="void f(WideRec *a)"):
    return [h for h in lint(WIDE + fn(body, header)) if h[2] == "D16"]


@pytest.mark.parametrize("body", [
    "    *(u32 *)&a->lo = 0;",
    "    *(s32 *)&a->lo |= 1;",                                     # a compound store writes too
    "    *(u32 *)(&a->lo) = 0;",
    "    *(u16 *)&a->b0 = 0;",                                      # the halfword form over two bytes
    "    *(u32 *)((u8 *)a + 0) = 0;",
    "    *(u16 *)((u8 *)a + 4) = 0;",
    "    *(u32 *)&((WideRec *)p)->lo = 0;",
])
def test_d16_flags_a_store_wider_than_its_field(body):
    assert len(d16(body, "void f(WideRec *a, void *p)")) == 1


@pytest.mark.parametrize("body", [
    "    x = *(u32 *)&a->lo;",                                      # reads are not stores
    "    if (*(u32 *)&a->lo == 0) a->hi = 1;",
    "    if (*(u32 *)&a->lo <= 3) a->hi = 1;",
    "    *(u32 *)&a->word = 0;",                                    # not wider than the field
    "    *(s32 *)&a->word = 0;",
    "    *(u16 *)&a->word = 0;",                                    # narrower
    "    *(u32 *)((u8 *)a + 8) = 0;",                               # one typed field
    "    *(u32 *)((u8 *)a + 12) = 0;",                              # one array
    "    *(u32 *)((u8 *)a + 6) = 0;",                               # a pad field in the span: not known to be two typed fields
    "    *(u32 *)((u8 *)a + 1000) = 0;",                            # past the record
    "    STG_SET_HALF_PAIR(a->lo, a->hi, 1, 2);",                   # the allowed macros' casts live in the header
    "    STG_SET_BYTE_PAIR(a->b0, a->b1, 1, 2);",
    "    STG_SET_SCALEZ_COLOUR(a, 0x200, 0);",
    "    PS1_SET_HALF_PAIR(a->lo, a->hi, 1, 2);",                   # include/ps1ops.h's names (m7-d16main1)
    "    PS1_SET_BYTE_PAIR(a->b0, a->b1, 1, 2);",
])
def test_d16_leaves_reads_equal_widths_and_the_macros(body):
    assert d16(body) == []


QUAD = ("typedef struct { u8 c0; u8 c1; u8 c2; u8 c3; s16 h; u8 d2; u8 d3; u8 e0; u8 e1; u16 eh; u8 g0; u8 gpad[2]; u8 g3; } QuadRec;\n"
        "typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;\n"
        "typedef struct { u16 k; MATRIX mat; } MatHolder;\n"
        "s32 rand(void);\n")
QUAD_HEADER = "void f(WideRec *a, QuadRec *q, QuadRec *r, s32 v, s32 *p, s32 i, MATRIX *m, MatHolder *h)"


def d16q(body):
    return [h for h in lint(WIDE + QUAD + fn(body, QUAD_HEADER)) if h[2] == "D16"]


@pytest.mark.parametrize("body", [
    "    STG_SET_BYTE_QUAD(q->c0, q->c1, q->c2, q->c3, 0, 0x80, 1, 2);",
    "    PS1_SET_BYTE_QUAD(q->c0, q->c1, q->c2, q->c3, -1, 0, 0, 0x2A);",
    "    PS1_SET_HALF_BYTE_BYTE(q->h, q->d2, q->d3, 0x1000, 0, 0);",
    "    STG_SET_BYTE_BYTE_HALF(q->e0, q->e1, q->eh, 1, 2, 0x8000);",
    "    STG_SET_HALF_PAIR_WORD(a->lo, a->hi, v + 1);",
    "    PS1_SET_HALF_PAIR_WORD(a->lo, a->hi, *p++);",                 # the value is evaluated once on both sides: a side effect is fine
    "    PS1_SET_BYTE_PAIR_HALF(a->b0, a->b1, rand());",
    "    STG_SET_HALF_PAIR_WORD(((WideRec *)q)->lo, ((WideRec *)q)->hi, PS1_A(p));",
    "    STG_SET_HALF_PAIR_WORD(u->lo, u->hi, v);",                    # an undeclared base: the layout is not checked
    "    STG_SET_HALF_BYTE_BYTE_WORD(q->h, q->d2, q->d3, v);",         # the three-field computed word (ruling 2026-11-10, question 21)
    "    PS1_SET_HALF_BYTE_BYTE_WORD(q->h, q->d2, q->d3, *p);",
])
def test_d16_accepts_the_four_field_and_computed_pair_macros(body):
    assert d16q(body) == []


@pytest.mark.parametrize("body,why", [
    ("    STG_SET_BYTE_QUAD(q->c0, q->c1, q->c2, q->c3, v, 0, 0, 0);", "not a constant"),
    ("    STG_SET_HALF_BYTE_BYTE(q->h, q->d2, q->d3, v, 0, 0);", "not a constant"),
    ("    STG_SET_BYTE_QUAD(q->c1, q->c0, q->c2, q->c3, 0, 0, 0, 0);", "not aligned"),
    ("    STG_SET_BYTE_QUAD(q->c0, q->c2, q->c1, q->c3, 0, 0, 0, 0);", "in that order"),
    ("    STG_SET_BYTE_QUAD(q->c0, r->c1, q->c2, q->c3, 0, 0, 0, 0);", "same base"),
    ("    STG_SET_BYTE_QUAD(q->c0, q->c0, q->c2, q->c3, 0, 0, 0, 0);", "named twice"),
    ("    STG_SET_BYTE_QUAD(q[i++].c0, q[i++].c1, q[i++].c2, q[i++].c3, 0, 0, 0, 0);", "side effect"),
    ("    STG_SET_HALF_PAIR_WORD(q[i++].h, q[i++].d2, v);", "side effect"),
    ("    STG_SET_HALF_PAIR_WORD(f()->lo, f()->hi, v);", "side effect"),
    ("    STG_SET_BYTE_QUAD(q->c0, q->c1, q->c2, 0, 0, 0, 0);", "argument(s)"),
    ("    STG_SET_HALF_PAIR_WORD(a->lo, a->hi);", "argument(s)"),
    ("    STG_SET_HALF_PAIR_WORD(a->hi, a->b0, v);", "not aligned"),
    ("    STG_SET_HALF_BYTE_BYTE_WORD(q->h, q->d2, v);", "argument(s)"),
    ("    STG_SET_HALF_BYTE_BYTE_WORD(q->c0, q->c2, q->c3, v);", "in that order"),  # c0 is a byte, not a halfword
    ("    STG_SET_HALF_BYTE_BYTE_WORD(q->h, q->d2, r->d3, v);", "same base"),
    ("    STG_SET_BYTE_QUAD(q->g0, q->gpad[0], q->gpad[1], q->g3, 0, 0, 0, 0);", "padding"),   # MATRIX-padding stores refused 2026-11-10; no ruling allows pad arrays
    ("    STG_SET_HALF_BYTE_BYTE(q->c0, q->c2, q->c3, 0, 0, 0);", "in that order"),      # c0 is a byte, not a halfword
    ("    STG_SET_HALF_PAIR(a->lo, a->b0, 1, 2);", "in that order"),                     # the 2026-11-08 macros get the same checks
    ("    STG_SET_BYTE_PAIR_HALF(v, a->b1, 0);", "not a member"),
])
def test_d16_flags_a_macro_call_outside_the_limits(body, why):
    hits = d16q(body)
    if why is None:
        assert hits == []
    else:
        assert len(hits) == 1 and why in hits[0][3], hits


@pytest.mark.parametrize("body", [
    "    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][1], 0x1000, 0);",       # the four MATRIX words of shl_09 Shl09_update_attachment_matrix's identity
    "    STG_SET_HALF_PAIR(m->m[0][2], m->m[1][0], 0, 0);",            # adjacent real elements across the inner bound
    "    STG_SET_HALF_PAIR(m->m[1][1], m->m[1][2], 0x1000, 0);",
    "    PS1_SET_HALF_PAIR(m->m[2][0], m->m[2][1], 0, 0);",
    "    STG_SET_HALF_PAIR_WORD(m->m[0][0], m->m[0][1], v);",
    "    STG_SET_HALF_PAIR(h->mat.m[0][0], h->mat.m[0][1], 0x1000, 0);",   # a MATRIX inside another record
    "    STG_SET_HALF_PAIR(m->m[0x1][0x1], m->m[1][2], 0x1000, 0);",
])
def test_d16_accepts_matrix_element_pairs(body):
    assert d16q(body) == []


@pytest.mark.parametrize("body,why", [
    # review m7-d16macros1 r1 P1: the two calls that passed
    ("    STG_SET_BYTE_PAIR_HALF(q->g0, q->gpad[1], v);", "padding"),
    ("    STG_SET_BYTE_QUAD(q->g0, q->gpad[1], q->gpad[0], q->g3, 0, 1, 2, 3);", "padding"),
    # non-adjacent, reversed, out of bounds
    ("    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][2], 0x1000, 0);", "not adjacent"),
    ("    STG_SET_HALF_PAIR_WORD(m->m[1][0], m->m[1][2], v);", "not aligned"),
    ("    STG_SET_HALF_PAIR(m->m[1][1], m->m[1][0], 0, 0);", "not adjacent"),          # reversed, the first aligned
    ("    STG_SET_HALF_PAIR(m->m[0][1], m->m[0][0], 0, 0);", "not aligned"),
    ("    STG_SET_HALF_PAIR(m->m[2][2], m->m[2][3], 0x1000, 0);", "out of bounds"),     # the MATRIX pad after m, named as m[2][3]
    ("    STG_SET_HALF_PAIR(m->m[0][3], m->m[1][1], 0, 0);", "out of bounds"),          # an inner-bound overrun at a valid flat offset
    ("    STG_SET_HALF_PAIR(m->m[3][0], m->m[3][1], 0, 0);", "out of bounds"),
    ("    STG_SET_HALF_PAIR(m->m[i][0], m->m[i][1], 0, 0);", "variable index"),
    ("    STG_SET_HALF_PAIR(m->m[0], m->m[1], 0, 0);", "bounds"),                       # a row, not an element
    # mixed scalar + array
    ("    STG_SET_BYTE_PAIR(q->g0, q->gpad[0], 1, 2);", "padding"),
    ("    STG_SET_BYTE_PAIR(q->gpad[1], q->g3, 1, 2);", "padding"),
    ("    PS1_SET_HALF_PAIR(m->m[2][2], m->t[0], 0, 0);", "widths"),
    ("    STG_SET_BYTE_PAIR(a->b1, a->arr[0], 1, 2);", "class B"),                    # a real array, but not a MATRIX
    ("    STG_SET_BYTE_PAIR(a->arr[0], a->arr[1], 1, 2);", "class B"),
    ("    STG_SET_HALF_PAIR(u->m[0][0], u->m[0][1], 0, 0);", "cannot read"),          # an undeclared base: refused, not passed
    ("    STG_SET_BYTE_PAIR(((WideRec *)q)->arr[0], ((WideRec *)q)->arr[1], 1, 2);", "class B"),
    ("    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][0], 0, 0);", "named twice"),
])
def test_d16_resolves_array_element_arguments(body, why):
    hits = d16q(body)
    assert len(hits) == 1 and why in hits[0][3], hits


# review m7-d16macros1 r2 P2: indices and dimensions are C integer constants (Python's int(v, 0) rejected `01` and stopped the run)
@pytest.mark.parametrize("tok,value", [
    ("0", 0), ("1", 1), ("10", 10), ("01", 1), ("010", 8), ("00", 0), ("0x1F", 31), ("0X1f", 31), ("2u", 2), ("2U", 2), ("3l", 3),
    ("3UL", 3), ("3lu", 3), ("010u", 8), ("0x10ll", 16), ("4LLU", 4), (" 7 ", 7),
    ("08", None), ("09", None), ("0x", None), ("1uu", None), ("1lul", None), ("1.0", None), ("i", None), ("1 + 1", None), ("", None), ("-1", None),
])
def test_c_int_follows_c_rules(tok, value):
    assert devicelint.c_int(tok) == value


def test_int_macros_reads_octal_and_drops_what_is_not_c():
    assert devicelint.int_macros("#define N 010\n#define H 0x10\n#define D 12\n#define B 08\n") == {"N": 8, "H": 16, "D": 12}


@pytest.mark.parametrize("body", [
    "    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][01], 0, 0);",           # the review's call
    "    STG_SET_HALF_PAIR(m->m[00][02], m->m[01][00], 0, 0);",
    "    PS1_SET_HALF_PAIR(m->m[1u][1], m->m[1][2UL], 0x1000, 0);",
])
def test_d16_accepts_leading_zero_and_suffixed_indices(body):
    assert d16q(body) == []


@pytest.mark.parametrize("body,why", [
    ("    STG_SET_HALF_PAIR(m->m[010][0], m->m[010][1], 0, 0);", "out of bounds"),     # 010 is 8 (the review's case)
    ("    STG_SET_HALF_PAIR(m->m[0][03], m->m[1][1], 0, 0);", "out of bounds"),
    ("    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][08], 0, 0);", "`08` is not a C integer constant"),   # not octal: reported, no traceback
    ("    STG_SET_HALF_PAIR(m->m[0x][0], m->m[0][1], 0, 0);", "`0x` is not a C integer constant"),
    ("    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][1uu], 0, 0);", "`1uu` is not a C integer constant"),
])
def test_d16_reports_octal_and_unparsable_indices(body, why):
    hits = d16q(body)
    assert len(hits) == 1 and why in hits[0][3], hits


def test_d16_unparsable_index_does_not_stop_the_run():
    """A bad index is one finding for its call; the calls after it are still checked."""
    hits = d16q("    STG_SET_HALF_PAIR(m->m[0][0], m->m[0][08], 0, 0);\n"
                "    STG_SET_HALF_PAIR(m->m[0][01], m->m[0][2], 0, 0);")
    assert [("not a C integer constant" in h[3], "not aligned" in h[3]) for h in hits] == [(True, False), (False, True)], hits


@pytest.mark.parametrize("decl,why", [
    ("s16 m[03][03]; s32 t[03];", None),                          # octal bounds read as C reads them
    ("s16 m[0x3][3u]; s32 t[3];", None),
    ("s16 m[08][3]; s32 t[3];", "not one member"),                # not a C constant: the layout cannot place m, so refused, not a traceback
])
def test_d16_reads_matrix_bounds_by_c_rules(decl, why):
    src = WIDE + "typedef struct { " + decl + " } MATRIX;\n" + fn("    STG_SET_HALF_PAIR(m->m[0][2], m->m[1][0], 0, 0);", "void f(MATRIX *m)")
    hits = [h for h in lint(src) if h[2] == "D16"]
    if why is None:
        assert hits == []
    else:
        assert len(hits) == 1 and why in hits[0][3], hits


def test_d16_says_nothing_when_it_cannot_tell():
    assert d16("    *(u32 *)&a->lo = 0;", "void f(Unknown *a)") == []       # an undeclared record
    assert d16("    *(u32 *)((u8 *)a + 4) = 0;", "void f(u8 *a)") == []     # a byte pointer has no fields
    assert d16("    *(u32 *)&a->u.h = 0;", "void f(UnionRec *a)") == []     # a union member may be the union's own word view
    assert d16("    *(u32 *)((u8 *)a + 2) = 0;", "void f(UnionRec *a)") == []


UNION_CHAINS = ("typedef struct { u16 lo; u16 hi; } Pair;\n"
                "typedef union { u16 lo; u32 word; } Other;\n"                                  # unrelated: its `lo` and `p` must not hide Pair's
                "typedef union { Pair p; u32 word; } PairOrWord;\n"
                "typedef struct { u16 t; union { u16 lo; u32 w; }; } AnonUnion;\n"
                "typedef struct { u16 t; union { struct { u16 lo; u16 hi; }; u32 w; }; } AnonUnionStruct;\n"
                "typedef struct { Pair p; } Holder;\n"
                "typedef struct { u16 t; union { u32 w; Pair p; } u; } NamedUnion;\n"
                "typedef struct { union { Pair *ptr; u32 w; } u; } PtrInUnion;\n"
                "typedef struct { Pair arr[2]; } PairArr;\n"
                "typedef struct { Other o[2]; } UnionArr;\n")


def d16_chain(body, header):
    return [h for h in lint(UNION_CHAINS + fn(body, header)) if h[2] == "D16"]


@pytest.mark.parametrize("body, header", [
    ("    *(u32 *)&a->lo = 0;", "void f(Pair *a)"),                                 # the review's probe: `lo` of an unrelated union
    ("    *(u32 *)&a->p.lo = 0;", "void f(Holder *a)"),                             # `p` is also a member of an unrelated union
    ("    *(u32 *)&a->arr[1].lo = 0;", "void f(PairArr *a)"),
    ("    *(u32 *)&a->u.ptr->lo = 0;", "void f(PtrInUnion *a)"),                    # a pointer inside a union leads to a plain Pair
    ("    *(u32 *)&((Pair *)p)->lo = 0;", "void f(void *p)"),
])
def test_d16_finds_a_record_whose_field_names_collide_with_a_union(body, header):
    assert len(d16_chain(body, header)) == 1


@pytest.mark.parametrize("body, header", [
    ("    *(u32 *)&a->lo = 0;", "void f(Other *a)"),                                # the union itself
    ("    *(u32 *)&((Other *)p)->lo = 0;", "void f(void *p)"),
    ("    *(u32 *)&a->lo = 0;", "void f(AnonUnion *a)"),                            # an anonymous union, flattened into its record
    ("    *(u32 *)&a->hi = 0;", "void f(AnonUnionStruct *a)"),                      # a struct inside an anonymous union
    ("    *(u32 *)&a->u.p.lo = 0;", "void f(NamedUnion *a)"),                       # a struct inside a named union
    ("    *(u32 *)&a->p.lo = 0;", "void f(PairOrWord *a)"),
    ("    *(u32 *)&a->o[1].lo = 0;", "void f(UnionArr *a)"),                        # an element of an array of unions
])
def test_d16_still_leaves_a_real_union_access(body, header):
    assert d16_chain(body, header) == []


def test_d16_reads_union_membership_from_the_headers_as_well(tmp_path):
    (tmp_path / "a.h").write_text("typedef struct { u16 lo; u16 hi; } Pair;\ntypedef union { u16 lo; u32 word; } Other;\n")
    assert [h[2] for h in devicelint.lint_source(None, fn("    *(u32 *)&a->lo = 0;", "void f(Pair *a)"), str(tmp_path))] == ["D16"]
    assert devicelint.lint_source(None, fn("    *(u32 *)&a->lo = 0;", "void f(Other *a)"), str(tmp_path)) == []


def test_d16_leaves_the_15c_word_to_d14():
    hits = lint(WIDE + fn("    *(u32 *)&a->f15C = 0;", "void f(WideRec *a)"))
    assert [h[2] for h in hits] == ["D14"]


def test_d16_is_not_applied_to_a_non_matching_body():
    src = WIDE + "#ifdef NON_MATCHING\n" + fn("    *(u32 *)&a->lo = 0;", "void f(WideRec *a)") + "#else\nINCLUDE_ASM(\"asm/x\", f);\n#endif\n"
    assert [h for h in lint(src) if h[2] == "D16"] == []


def test_d16_reads_a_header_record_and_skips_one_two_headers_disagree_on(tmp_path):
    (tmp_path / "a.h").write_text("typedef struct { u16 lo; u16 hi; } Pair;\ntypedef struct { u8 x; u8 y; u16 z; } Twin;\n")
    (tmp_path / "b.h").write_text("typedef struct { u32 x; } Twin;\n")
    src = fn("    *(u32 *)((u8 *)a + 0) = 0;", "void f(Pair *a)")
    assert [h[2] for h in devicelint.lint_source(None, src, str(tmp_path))] == ["D16"]
    src = fn("    *(u32 *)((u8 *)a + 0) = 0;", "void f(Twin *a)")
    assert devicelint.lint_source(None, src, str(tmp_path)) == []
    src = fn("    *(u32 *)&a->x = 0;", "void f(Twin *a)")
    assert devicelint.lint_source(None, src, str(tmp_path)) == []


def test_d16_is_in_the_rule_table():
    assert devicelint.RULE["D16"][1] == "cast-wide-store"


# --- D15 carry temp across an unrelated store ----------------------------------------------------------------------------------

def d15(body, header="void f(StgRec *fx, u8 *step)", preamble=""):
    return [h for h in lint(preamble + fn(body, header)) if h[2] == "D15"]


def test_d15_retry15b_form():
    hits = d15("    u16 source_x;\n    source_x = *(u16 *)(step + 0x180);\n    fx->f1E = -0x14;\n    fx->f1C = source_x;")
    assert len(hits) == 1
    assert hits[0][:3] == (3, "f", "D15")
    assert "line 4" in hits[0][3] and "line 5" in hits[0][3]


@pytest.mark.parametrize("source", ["step->x", "step[2]", "*step", "*(u16 *)((step) + 0x180)", "(u16)step[2]", "Global_x", "D_80000000", "D_80000000 + 1"])
def test_d15_memory_read_forms(source):
    assert len(d15(f"    u16 source_x = {source};\n    fx->f1E = 1;\n    fx->f1C = source_x;",
                   preamble="extern u16 Global_x;\nextern u16 D_80000000;\n")) == 1


@pytest.mark.parametrize("middle", ["fx->f1E = -0x14;", "fx->f1E = 1; fx->f20 = 2;", "Global_y = 1;", "*(u16 *)(fx + 4) = 1;",
                                    "fx->f1E = (3 + 1) | 2;", "Global_y = (3 + 1) | 2;"])
def test_d15_plain_intervening_stores(middle):
    assert len(d15(f"    u16 source_x = step[2];\n    {middle}\n    fx->f1C = source_x;", preamble="extern u16 Global_y;\n")) == 1


def test_d15_global_destination():
    assert d15("    u16 source_x = step[2];\n    fx->f1E = 1;\n    Global_y = source_x;", preamble="extern u16 Global_y;\n")


@pytest.mark.parametrize("initialized", [False, True])
def test_d15_group_of_four_carry_temps(initialized):
    names = ["scene_flags0", "scene_flags1", "scene_flags2", "mode"]
    declarations = "" if initialized else "\n".join(f"u8 {name};" for name in names)
    reads = "\n".join(f"{'u8 ' if initialized else ''}{name} = step[{i}];" for i, name in enumerate(names))
    stores = "\n".join(f"fx->f{i} = {name};" for i, name in enumerate(names))
    body = declarations + "\n" + reads + "\nGlobal_y = 0;\n" + stores
    hits = d15(body, preamble="extern u8 Global_y;\n")
    assert len(hits) == 4
    store_line = next(i for i, line in enumerate(("extern u8 Global_y;\n" + fn(body)).splitlines(), 1) if line == "Global_y = 0;")
    for name, hit in zip(names, hits):
        assert f"local `{name}`" in hit[3]
        assert f"unrelated store at line {store_line}" in hit[3]


@pytest.mark.parametrize("middle", ["table = step + 0x88;", "u8 *table = step + 0x88;"])
@pytest.mark.parametrize("later", ["", "*(&table[2] + 4) = 7;"])
def test_d15_rowtab_pointer_assignment_is_not_a_barrier(middle, later):
    declaration = "u8 *table;" if middle.startswith("table =") else ""
    assert len(d15(f"{declaration} u8 t = owner->f01; {middle} fx->f1E = 1; fx->f1C = t; {later}",
                   "void f(StgRec *fx, u8 *step, StgRec *owner)")) == 1


@pytest.mark.parametrize("middle", [
    "u8 *q = step + 2; *q = 5;",
    "q = step; q[2] = 5;",
    "u8 *q = step; q[2] = 5;",
])
def test_d15_store_through_derived_pointer_is_a_barrier(middle):
    declaration = "u8 *q;" if middle.startswith("q =") else ""
    assert not d15(f"{declaration} u16 t = step[2]; {middle} fx->f1C = t;")


def test_d15_store_to_address_taken_scalar_is_a_barrier():
    assert not d15("u16 k; u16 *kp = &k; u16 t; t = *kp; k = 3; fx->f1E = 1; fx->f1C = t;")


@pytest.mark.parametrize("middle", ["other = step[3];", "u16 other = step[3];", "other = (u16)step[3];",
                                    "other = ((u16 *)step)[3];", "u16 other = ((u16 *)step)[3];"])
def test_d15_independent_local_between_read_and_store(middle):
    declaration = "u16 other;" if middle.startswith("other =") else ""
    assert len(d15(f"{declaration} u16 t = step[2]; {middle} fx->f1E = 1; fx->f1C = t;")) == 1


@pytest.mark.parametrize("middle", [
    "i = 3;",                                                  # source dependency reassigned
    "other = call();", "u16 other = MACRO();",                 # calls, including unknown macros
    "other = (*cb)();", "other = callbacks[0]();",             # indirect calls
    "other = i++;", "u16 other = --i;",                        # increments/decrements
    "other = (i, 3);", "u16 other = (i, 3);",                  # comma expression
    "other = i = 3;", "u16 other = i = 3;",                    # embedded assignment
    "other += 1;", "u16 a = 1, b = 2;",                        # compound assignment/multiple declarators
    "u16 other;", "{ other = 1; }", "again: other = 1;",       # no initializer/block/label
    "u16 values[2] = {1, 2};", "Pair pair = source;",           # aggregates are not scalars
    "static u16 saved = 1;", "volatile u16 observed = 1;",      # not a harmless automatic local
])
def test_d15_intervening_local_barriers(middle):
    declaration = "" if middle.startswith("u16 other") else "u16 other;"
    assert not d15(f"{declaration} u16 t = step[i]; {middle} fx->f1E = 1; fx->f1C = t;",
                   "void f(StgRec *fx, u8 *step, u16 i)", preamble="typedef struct { u16 x; } Pair;\nextern Pair source;\n")


@pytest.mark.parametrize("middle", ["other = step[3];", "u16 other = step[3];", "u8 *table = step + 4;"])
def test_d15_locals_alone_do_not_count_as_memory_stores(middle):
    declaration = "u16 other;" if middle.startswith("other =") else ""
    assert not d15(f"{declaration} u16 t = step[2]; {middle} fx->f1C = t;")


def test_d15_batched_four_word_copy():
    hits = d15("u32 w0 = step[0]; u32 w1 = step[1]; u32 w2 = step[2]; u32 w3 = step[3];\n"
               "fx->f0 = w0; fx->f1 = w1; fx->f2 = w2; fx->f3 = w3; use(w3);")
    assert len(hits) == 2
    assert "local `w1`" in hits[0][3] and "local `w2`" in hits[1][3]


@pytest.mark.parametrize("body", [
    "u16 t = step[2]; fx->f1E = t; fx->f1C = t;",                  # two reads in different statements
    "u16 t = step[2]; fx->f1E = 1; fx->f1C = t + t;",            # two reads in the same statement
    "u16 t = step[2]; fx->f1E = 1; fx->f1C = t + 1;",            # expression, not a plain copy
    "u16 t = step[2]; call(); fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = call(); fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = MACRO(); fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = (*cb)(); fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = callbacks[0](); fx->f1C = t;",
    "u16 t = step[2]; step = next; fx->f1E = 1; fx->f1C = t;",    # base reassigned
    "u16 t = step[2]; step++; fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = step++; fx->f1C = t;",            # base changed on the RHS
    "u16 t = step[2]; step[2] = 1; fx->f1C = t;",                # source overwritten
    "u16 t = step[2]; step[3] = 1; fx->f1C = t;",                # conservative: same object, different element
    "u16 t = step->x; step->y = 1; fx->f1C = t;",                # same record object
    "u16 t = step[2]; if (flag) fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; if (flag) { fx->f1E = 1; } fx->f1C = t;",
    "u16 t = step[2]; while (flag) fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; again: fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = 1; again: fx->f1C = t;",
    "u16 t = step[2]; fx->f1E += 1; fx->f1C = t;",                # compound store
    "u16 t = step[2]; fx->f1E = fx->f20 = 1; fx->f1C = t;",      # chained assignment
    "u16 t = step[2]; fx->f1C = t;",                            # no intervening store
    "u16 t = step[2]; t = step[3]; fx->f1E = 1; fx->f1C = t;",   # multiple assignments
    "u16 *t = &step[2]; fx->f1E = 1; fx->f1C = *t;",             # pointer local
    "u16 t = 1; fx->f1E = 1; fx->f1C = t;",                     # no memory read
    "u16 t = value; fx->f1E = 1; fx->f1C = t;",                  # scalar parameter
    "u16 t = value * 2; fx->f1E = 1; fx->f1C = t;",              # multiplication is not a dereference
    "u16 t = (value) * 2; fx->f1E = 1; fx->f1C = t;",
    "u16 t = step[2]; fx->f1E = 1; local = t;",                  # local destination
    "u16 t = step[2]; fx->f1E = 1; fx->f1C += t;",               # compound final store
])
def test_d15_near_misses(body):
    assert not d15(body, "void f(StgRec *fx, u8 *step, u16 value, u16 local)")


def test_d15_changed_global_and_index_are_semantic_snapshots():
    assert not d15("u16 t = Global_x; Global_x = 1; fx->f1C = t;", preamble="extern u16 Global_x;\n")
    assert not d15("u16 t = step[Global_x]; Global_x = 1; fx->f1C = t;", preamble="extern u16 Global_x;\n")
    assert not d15("u16 t = step[fx->index]; fx->index = 1; fx->f1C = t;")


def test_d15_same_field_name_in_unrelated_objects_is_not_a_dependency():
    assert d15("u16 t = step->x; fx->x = 1; fx->y = t;")


def test_d15_functional_and_other_blocks_are_ignored():
    body = fn("u16 t = step[2]; fx->f1E = 1; fx->f1C = t;", "void f(StgRec *fx, u8 *step)")
    assert "D15" not in rules("#ifdef NON_MATCHING\n" + body + "#endif\n")
    assert not d15("u16 t = step[2]; { fx->f1E = 1; fx->f1C = t; }")


# --- the command line ---------------------------------------------------------------------------------------------------------

def test_rules_table_lists_every_rule_with_its_ruling():
    code, out, _ = run("--rules")
    assert code == 0
    for rid, name, *_ in devicelint.RULES:
        assert f"{rid} {name}" in out
    assert out.count("ruling:") == len(devicelint.RULES) and out.count("allowed:") == len(devicelint.RULES)


def test_usage_error_is_2():
    code, _, err = run()
    assert code == 2 and "devicelint.py" in err


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), "-c", "user.name=t", "-c", "user.email=t@t", *args], capture_output=True, text=True, check=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    git(tmp_path, "init", "-q")
    (tmp_path / "src" / "main").mkdir(parents=True)
    (tmp_path / "src" / "pc").mkdir(parents=True)
    (tmp_path / "include").mkdir()
    return tmp_path


def commit(repo, name, text, msg):
    p = repo / name
    p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", msg)
    return git(repo, "rev-parse", "HEAD")


def test_range_clean_and_findings(repo):
    a = commit(repo, "src/main/a.c", fn("    a->f00 = 1;"), "base")
    b = commit(repo, "src/main/a.c", fn("    a->f00 = 2;"), "clean change")
    c = commit(repo, "src/main/a.c", fn("    s32 pad[4];\n    a->f00 = 2;"), "device")
    r = subprocess.run([sys.executable, str(TOOL), "--range", a, b], capture_output=True, text=True, cwd=repo)
    assert r.returncode == 0 and "0 finding" in r.stderr
    r = subprocess.run([sys.executable, str(TOOL), "--range", b, c], capture_output=True, text=True, cwd=repo)
    assert r.returncode == 1
    assert r.stdout.startswith("src/main/a.c:") and "[D5 unused-local]" in r.stdout and ": f: " in r.stdout
    r = subprocess.run([sys.executable, str(TOOL), "--range", a], capture_output=True, text=True, cwd=repo)      # HEAD defaults
    assert r.returncode == 1


def test_range_ignores_the_pc_layer_and_unchanged_files(repo):
    a = commit(repo, "src/main/a.c", fn("    a->f00 = 1;"), "base")
    b = commit(repo, "src/pc/t.c", fn("    s32 pad[4];\n    a->f00 = 2;"), "a functest")
    r = subprocess.run([sys.executable, str(TOOL), "--range", a, b], capture_output=True, text=True, cwd=repo)
    assert r.returncode == 0


@pytest.mark.parametrize("call", ["__builtin_memcpy", "__builtin_memset"])
def test_d18_flags_unruled_memory_calls_in_game_code(repo, call):
    old = fn("    a->f00 = 1;")
    new = fn(f"    {call} /* copy or fill */\n        (a, 0, 4);")
    base = commit(repo, "src/main/a.c", old, "base")
    pc = commit(repo, "src/pc/t.c", new, "port")
    functional = commit(repo, "src/main/a.c", f"#ifdef NON_MATCHING\n{new}#endif\n{old}", "functional")
    matching = commit(repo, "src/main/a.c", new, "matching")
    assert run("--range", base, pc, cwd=repo)[0] == 0
    assert run("--range", pc, functional, cwd=repo)[0] == 0
    code, out, err = run("--range", functional, matching, cwd=repo)
    assert code == 1
    assert f"src/main/a.c:2: f: [D18 unruled-memory-call] `{call}`" in out
    assert "1 finding(s)" in err


def test_d18_allows_libc_memcpy():
    text = '#include "psyq/libc.h"\n' + fn("    memcpy(a, b, 4);")
    assert "D18" not in rules(text)


def test_d18_ignores_comments_literals_and_other_names():
    text = fn('    report("memcpy(a, b, 4)"); /* __builtin_memcpy(a, b, 4); */\n'
              '    pc_memcpy(a, b, 4); // __builtin_memset(a, 0, 4);')
    assert "D18" not in rules(text)


def test_range_with_a_bad_commit_is_2(repo):
    a = commit(repo, "src/main/a.c", fn("    a->f00 = 1;"), "base")
    r = subprocess.run([sys.executable, str(TOOL), "--range", a, "deadbeef"], capture_output=True, text=True, cwd=repo)
    assert r.returncode == 2 and "devicelint --range" in r.stderr


def test_a_new_function_in_the_range_is_checked_whole(repo):
    a = commit(repo, "src/main/a.c", "INCLUDE_ASM(\"asm/x\", f);\n", "asm")
    b = commit(repo, "src/main/a.c", fn("    s32 pad[4];\n    a->f00 = 2;"), "now C")
    r = subprocess.run([sys.executable, str(TOOL), "--range", a, b], capture_output=True, text=True, cwd=repo)
    assert r.returncode == 1 and "D5" in r.stdout


def test_a_value_used_write_is_a_read():
    assert rules(fn("    s32 n;\n    n = 4;\n    while (--n >= 0) {\n        a->f00++;\n    }")) == []
    assert rules(fn("    u8 *p;\n    if (a->f00 > ((p = a->q) + 1)[0]) {\n        a->f04 = 1;\n    }")) == []
    assert rules(fn("    s32 w;\n    a->f00 = w = a->f04;")) == []
    assert rules(fn("    s32 w;\n    w = a->f04;")) == ["D6"]


# --- D11 always-true tests, D12 identical arms ------------------------------------------------------------

REC = """typedef struct {
    s16 vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    s32 f000;
    u8 *f004;
    union {
        struct {
            s16 f008[4];
        } inner;
        s32 f008w;
    } u;
    SVECTOR f180[11];
} StgRec;

extern s32 D_80001000[];
extern s32 D_80001004[4];
extern s32 D_80001008;

"""


def d11(body):
    return [h for h in lint(REC + fn(body)) if h[2] == "D11"]


def test_d11_st19_member_array():
    hits = d11("    if (a->f180) {\n        a->f000 = 1;\n    }")
    assert len(hits) == 1 and "a->f180" in hits[0][3]


def test_d11_nested_member_array_and_logical_operands():
    assert d11("    if (a->f000 && a->u.inner.f008) {\n        a->f000 = 1;\n    }")
    assert d11("    a->f000 = a->f180 ? 1 : 2;")
    assert d11("    if (!a->f180) {\n        a->f000 = 1;\n    }")


def test_d11_local_array():
    assert d11("    s32 buf[4];\n    while (buf) {\n        a->f000++;\n    }")


def test_d11_extern_array():
    assert d11("    if (D_80001000) {\n        a->f000 = 1;\n    }")
    assert d11("    if (a->f000 || D_80001004) {\n        a->f000 = 1;\n    }")


def test_d11_address_of_an_object():
    assert d11("    if (&D_80001008) {\n        a->f000 = 1;\n    }")
    assert d11("    if (&a->f000) {\n        a->f000 = 1;\n    }")


def test_d11_pointer_scalar_and_element_are_clean():
    assert d11("    if (a->f004) {\n        a->f000 = 1;\n    }") == []
    assert d11("    if (a->f000 && D_80001008) {\n        a->f000 = 1;\n    }") == []
    assert d11("    if (a->f180[2].vx) {\n        a->f000 = 1;\n    }") == []
    assert d11("    if (D_80001000[a->f000] & 1) {\n        a->f000 = 1;\n    }") == []
    assert d11("    if (a->f000 & 1) {\n        a->f000 = 1;\n    }") == []


def test_d11_array_parameter_is_a_pointer():
    assert [h for h in lint(REC + fn("    if (p) {\n        p[0] = 1;\n    }", header="void f(s32 p[])")) if h[2] == "D11"] == []


def test_d11_unknown_type_is_clean():
    assert d11("    if (a->nosuch) {\n        a->f000 = 1;\n    }") == []


def test_d12_identical_arms():
    body = "    if (a->f000) {\n        a->f004 = 0; /* x */\n    } else {\n        a->f004 = 0;\n    }"
    assert rules(REC + fn(body)) == ["D12"]
    assert rules(REC + fn("    if (a->f000)\n        a->f000 = 2;\n    else\n        a->f000 = 2;")) == ["D12"]


def test_d12_arms_that_differ_in_a_constant_are_clean():
    body = "    if (a->f000) {\n        a->f004 = 0;\n    } else {\n        a->f004 = (u8 *)4;\n    }"
    assert "D12" not in rules(REC + fn(body))
    assert "D12" not in rules(REC + fn("    if (a->f000) {\n        a->f000 = 1;\n    } else {\n        a->f000 = 2;\n    }"))


def test_d12_condition_with_a_side_effect_is_clean():
    assert "D12" not in rules(REC + fn("    if (g(a)) {\n        a->f000 = 1;\n    } else {\n        a->f000 = 1;\n    }"))
    assert "D12" not in rules(REC + fn("    if (a->f000++) {\n        a->f004 = 0;\n    } else {\n        a->f004 = 0;\n    }"))


def test_d12_else_if_chain_is_not_an_arm():
    body = "    if (a->f000) {\n        a->f004 = 0;\n    } else if (a->f004) {\n        a->f004 = 0;\n    }"
    assert "D12" not in rules(REC + fn(body))


def test_d12_string_literals_are_whole_tokens():
    body = '    if (a->f000) {\n        g("a b");\n    } else {\n        g("a  b");\n    }'
    assert "D12" not in rules(REC + fn(body))
    assert "D12" not in rules(REC + fn("    if (a->f000) {\n        g('a');\n    } else {\n        g('b');\n    }"))
    body = '    if (a->f000) {\n        g("a \\" b", \'\\n\');\n    } else {\n        g("a \\" b", \'\\n\');\n    }'
    assert "D12" in rules(REC + fn(body))


def test_d12_call_through_a_pointer_or_a_table_is_a_side_effect():
    assert "D12" not in rules(REC + fn("    if ((*cb)()) {\n        a->f000 = 1;\n    } else {\n        a->f000 = 1;\n    }"))
    assert "D12" not in rules(REC + fn("    if (cb[a->f000]()) {\n        a->f000 = 1;\n    } else {\n        a->f000 = 1;\n    }"))


def test_d11_pointer_to_array_parameter_is_a_nullable_pointer():
    def d11p(body):
        return [h for h in lint(REC + fn(body, header="void f(s32 p[][4])")) if h[2] == "D11"]
    assert d11p("    if (p) {\n        p[0][0] = 1;\n    }") == []
    assert d11p("    if (p[1][2]) {\n        p[0][0] = 1;\n    }") == []
    assert d11p("    if (p[1]) {\n        p[0][0] = 1;\n    }")


def test_d11_narrowing_cast_is_not_always_true():
    assert d11("    s32 buf[4];\n    if ((unsigned char)buf) {\n        a->f000 = 1;\n    }") == []
    assert d11("    s32 buf[4];\n    if ((u16)buf) {\n        a->f000 = 1;\n    }") == []
    assert d11("    s32 buf[4];\n    if ((s32)buf) {\n        a->f000 = 1;\n    }")
    assert d11("    s32 buf[4];\n    if ((u8 *)buf) {\n        a->f000 = 1;\n    }")


# --- the D16 census by class (--classify) -------------------------------------------------------------------------------------------

HAND_COMPOUND = "by hand: a compound store reads the word (no allowed form)"
HAND_WIDE = "by hand: a computed value over three or four fields (no allowed form)"


CLASSIFY_TYPES = ("#define K 0x10\n"
                  "typedef struct { s16 x, y, z, w; } Vec;\n"
                  "typedef struct { u8 r0, g0, b0, code; } Colour;\n"
                  "typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;\n"
                  "typedef struct {\n"
                  "    u16 lo; u16 hi; s16 slo; s16 shi;\n"                 # 0x00 .. 0x07
                  "    u8 b0; u8 b1; u16 h4;\n"                            # 0x08 .. 0x0B
                  "    u8 pad0[2]; u16 after;\n"                           # 0x0C .. 0x0F
                  "    u8 c0; u8 c1; u8 c2; u8 c3;\n"                      # 0x10 .. 0x13
                  "    Vec pos;\n"                                         # 0x14 .. 0x1B
                  "    u16 wa; u16 wb;\n"                                  # 0x1C .. 0x1F
                  "    u8 arr[2]; u16 tail;\n"                             # 0x20 .. 0x23
                  "    u16 list[4];\n"                                     # 0x24 .. 0x2B
                  "    s16 hb; u8 hb2; u8 hb3;\n"                          # 0x2C .. 0x2F
                  "    u8 bh0; u8 bh1; u16 bh2;\n"                         # 0x30 .. 0x33
                  "} Rec;\n"
                  "typedef struct { u8 g0; u8 gpad[1]; u8 g2; u8 g3; } Gap;\n")    # g0 and g2 are not adjacent fields


def classify(tmp_path, *bodies, header="void f{n}(Rec *a, s32 v)"):
    """[D16Row] of functions f0, f1, ... with these bodies, one file; the file is under `tmp_path`/src/ovl/st00."""
    d = tmp_path / "src" / "ovl" / "st00"
    d.mkdir(parents=True, exist_ok=True)
    (tmp_path / "include").mkdir(exist_ok=True)
    (d / "text.c").write_text(CLASSIFY_TYPES + "".join(fn(b, header.format(n=i)) for i, b in enumerate(bodies)))
    return devicelint.classify_tree([str(tmp_path / "src")], str(tmp_path / "include"))


def one(tmp_path, body, header="void f{n}(Rec *a, s32 v)"):
    rows = classify(tmp_path, body, header=header)
    assert len(rows) == 1, rows
    return rows[0]


@pytest.mark.parametrize("body,cls,fields,macro", [
    ("    *(u32 *)((u8 *)a + 0) = 0x00020001;", "A1", "lo,hi", "STG_SET_HALF_PAIR(a->lo, a->hi, 0x1, 0x2)"),
    ("    *(u32 *)&a->lo = 0;", "A1", "lo,hi", "STG_SET_HALF_PAIR(a->lo, a->hi, 0, 0)"),
    ("    *(u32 *)&a->lo = 0x8000;", "A1", "lo,hi", "STG_SET_HALF_PAIR(a->lo, a->hi, 0x8000, 0)"),      # a negative low half matters only for a signed field
    ("    *(u32 *)&a->lo = K;", "A1", "lo,hi", "STG_SET_HALF_PAIR(a->lo, a->hi, 0x10, 0)"),             # the file's own #define
    ("    *(u32 *)&a->lo = (u32)0x10000U;", "A1", "lo,hi", "STG_SET_HALF_PAIR(a->lo, a->hi, 0, 0x1)"),
    ("    *(u16 *)&a->b0 = 0x0201;", "A1", "b0,b1", "STG_SET_BYTE_PAIR(a->b0, a->b1, 0x1, 0x2)"),
    ("    *(u32 *)&a->slo = 0x8000;", "A-neg", "slo,shi", "STG_SET_HALF_PAIR(a->slo, a->shi, 0x8000, 0)"),
    ("    *(u32 *)&a->pos.z = 0x1000;", "A1", "z,w", "STG_SET_HALF_PAIR(a->pos.z, a->pos.w, 0x1000, 0)"),
    ("    *(u32 *)((u8 *)a + 0x18) = 0x1000;", "A1", "pos.z,pos.w", "STG_SET_HALF_PAIR(a->pos.z, a->pos.w, 0x1000, 0)"),
    ("    *(u32 *)((u8 *)&a->pos + 4) = 0;", "A1", "z,w", "STG_SET_HALF_PAIR(a->pos.z, a->pos.w, 0, 0)"),
])
def test_classify_constant_pairs_get_their_macro(tmp_path, body, cls, fields, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.fields, r.macro) == (cls, fields, macro)


@pytest.mark.parametrize("sub,prefix", [("src/main", "PS1"), ("src/ovl/shl_04", "PS1"), ("src/ovl/st1a", "STG"), ("src/ovl/st00", "STG")])
def test_classify_macro_prefix_follows_the_file(tmp_path, sub, prefix):
    """Stage overlays keep the STG aliases (include/ovl/stgrec.h); main and the other overlays get include/ps1ops.h's PS1 names."""
    d = tmp_path / sub
    d.mkdir(parents=True)
    (tmp_path / "include").mkdir()
    (d / "text.c").write_text(CLASSIFY_TYPES + fn("    *(u32 *)&a->lo = 0;\n    *(u16 *)&a->b0 = 0x0201;", "void f0(Rec *a, s32 v)"))
    rows = devicelint.classify_tree([str(tmp_path / "src")], str(tmp_path / "include"))
    assert [r.macro for r in rows] == [f"{prefix}_SET_HALF_PAIR(a->lo, a->hi, 0, 0)", f"{prefix}_SET_BYTE_PAIR(a->b0, a->b1, 0x1, 0x2)"]


def test_classify_cast_base_keeps_its_spelling(tmp_path):
    r = one(tmp_path, "    *(u32 *)&((Rec *)p)->lo = 0;", header="void f{n}(void *p)")
    assert r.cls == "A1"
    assert r.macro == "STG_SET_HALF_PAIR(((Rec *)p)->lo, ((Rec *)p)->hi, 0, 0)"


@pytest.mark.parametrize("body,fields,macro", [
    ("    *(u32 *)&m->m[0][2] = 0;", "m[0][2],m[1][0]", "STG_SET_HALF_PAIR(m->m[0][2], m->m[1][0], 0, 0)"),
    ("    *(u32 *)&m->m[1][1] = 0x1000;", "m[1][1],m[1][2]", "STG_SET_HALF_PAIR(m->m[1][1], m->m[1][2], 0x1000, 0)"),
    ("    *(u32 *)&m->m[2][2] = 0x1000;", "m", "by hand: no second array element for the high half"),    # the word's high half is MATRIX's pad
])
def test_classify_matrix_elements(tmp_path, body, fields, macro):
    r = one(tmp_path, body, header="void f{n}(MATRIX *m)")
    assert (r.cls, r.fields, r.macro) == ("A1", fields, macro)


@pytest.mark.parametrize("body,cls,fields,macro", [
    ("    *(u32 *)&m->m[1][0] = 0x1000;", "C-wide", "m[1][0],m[1][1]", "by hand: not aligned to the word"),       # offset 6: not aligned
    ("    *(u32 *)&m->m[0][1] = 0;", "C-wide", "m[0][1],m[0][2]", "by hand: not aligned to the word"),            # offset 2
    ("    *(u32 *)&m->m[0][0] = 0x8000;", "A-neg", "m[0][0],m[0][1]", "STG_SET_HALF_PAIR(m->m[0][0], m->m[0][1], 0x8000, 0)"),  # as for a signed scalar pair
    ("    *(u32 *)&m->m[2][2] = 0x8000;", "A-neg", "m", "by hand: no second array element for the high half"),
    ("    *(u32 *)&m->m[0][0] += 0x1000;", "E", "m[0][0],m[0][1]", HAND_COMPOUND),                                # the macro would overwrite, not add
    ("    *(u32 *)&m->m[0][0] = 0x18000;", "A-neg", "m[0][0],m[0][1]", "STG_SET_HALF_PAIR(m->m[0][0], m->m[0][1], 0x8000, 0x1)"),
])
def test_classify_matrix_elements_take_the_scalar_checks(tmp_path, body, cls, fields, macro):
    r = one(tmp_path, body, header="void f{n}(MATRIX *m)")
    assert (r.cls, r.fields, r.macro) == (cls, fields, macro)


@pytest.mark.parametrize("body,cls,fields,macro", [
    ("    *(u32 *)&m->m[01][01] = 0x1000;", "A1", "m[1][1],m[1][2]", "STG_SET_HALF_PAIR(m->m[1][1], m->m[1][2], 0x1000, 0)"),   # octal: review r2 P2
    ("    *(u32 *)&m->m[0][02u] = 0;", "A1", "m[0][2],m[1][0]", "STG_SET_HALF_PAIR(m->m[0][2], m->m[1][0], 0, 0)"),
    ("    *(u32 *)&m->m[0][08] = 0;", "B", "", ""),                                                                         # not a C constant: no traceback
])
def test_classify_matrix_indices_by_c_rules(tmp_path, body, cls, fields, macro):
    r = one(tmp_path, body, header="void f{n}(MATRIX *m)")
    assert (r.cls, r.fields if cls != "B" else "", r.macro) == (cls, fields, macro)


def test_classify_matrix_computed_is_e_and_a_variable_index_has_no_macro(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&m->m[0][0] = v;", "    *(u32 *)&m->m[v][0] = 0;", "    *(u32 *)&m->m[v][0] += 1;",
                    header="void f{n}(MATRIX *m, s32 v)")
    assert [(r.cls, r.macro) for r in rows] == [("E", "STG_SET_HALF_PAIR_WORD(m->m[0][0], m->m[0][1], v)"), ("B", ""), ("E", HAND_COMPOUND)]


def test_classify_matrix_word_evidence_makes_it_a2(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&m->m[0][0] = 0x1000;", "    *(u32 *)&m->m[0][0] = v;", "    *(u32 *)&m->m[1][1] = 0;",
                    header="void f{n}(MATRIX *m, s32 v)")
    assert [r.cls for r in rows] == ["A2", "E", "A1"]


def test_classify_a_pair_with_an_array_half_is_written_by_hand(tmp_path):
    r = one(tmp_path, "    *(u32 *)((u8 *)a + 0x20) = 0;")
    assert (r.cls, r.fields, r.macro) == ("A1", "arr,tail", "by hand: a field is an array")


def test_classify_a_base_with_a_side_effect_is_written_by_hand(tmp_path):
    r = one(tmp_path, "    *(u32 *)&a[v++].lo = 0;")
    assert r.cls == "A1"
    assert r.macro.startswith("by hand: the base has a side effect")


@pytest.mark.parametrize("body,cls,macro", [
    ("    *(u32 *)&a->h4 = 0;", "B", ""),                                 # the span holds a pad
    ("    *(u32 *)&a->list[0] = 0;", "B", ""),                            # an element of an array that is not a MATRIX
    ("    *(u32 *)&a->c0 = 0;", "C-wide", "STG_SET_BYTE_QUAD(a->c0, a->c1, a->c2, a->c3, 0, 0, 0, 0)"),     # four byte fields
    ("    *(u32 *)((u8 *)a + 2) = 0;", "C-wide", "by hand: not aligned to the word"),                         # a pair, but not aligned
    ("    *(u32 *)&a->c0 = v;", "C-wide-computed", HAND_WIDE),
    ("    *(u32 *)&a->lo = v;", "E", "STG_SET_HALF_PAIR_WORD(a->lo, a->hi, v)"),
    ("    *(u32 *)&a->lo = v + 1;", "E", "STG_SET_HALF_PAIR_WORD(a->lo, a->hi, v + 1)"),
    ("    *(u32 *)((u8 *)a + 0x2C) = v;", "C-wide-computed", "STG_SET_HALF_BYTE_BYTE_WORD(a->hb, a->hb2, a->hb3, v)"),  # half, byte, byte
    ("    *(u32 *)&a->bh0 = v;", "C-wide-computed", HAND_WIDE),               # byte, byte, half: no computed form
    ("    *(u32 *)&a->lo += 0x100;", "E", HAND_COMPOUND),                  # a compound store of a constant is still a computed word
])
def test_classify_other_classes(tmp_path, body, cls, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.macro) == (cls, macro)


@pytest.mark.parametrize("body,cls,macro", [
    ("    *(u32 *)&a->c0 = 0x2A808080;", "C-wide", "STG_SET_BYTE_QUAD(a->c0, a->c1, a->c2, a->c3, 0x80, 0x80, 0x80, 0x2a)"),
    ("    *(u32 *)&a->c0 = -1;", "C-wide", "STG_SET_BYTE_QUAD(a->c0, a->c1, a->c2, a->c3, 0xff, 0xff, 0xff, 0xff)"),
    ("    *(u32 *)((u8 *)a + 0x2C) = 0x1000;", "C-wide", "STG_SET_HALF_BYTE_BYTE(a->hb, a->hb2, a->hb3, 0x1000, 0, 0)"),   # half, byte, byte
    ("    *(u32 *)&a->bh0 = 0x80000201;", "C-wide", "STG_SET_BYTE_BYTE_HALF(a->bh0, a->bh1, a->bh2, 0x1, 0x2, 0x8000)"),  # byte, byte, half
    ("    *(u32 *)&a->c0 -= 1;", "C-wide", "by hand: a compound store reads the word (the four-field macros set constants)"),
    ("    *(u16 *)&a->b0 = rand();", "E", "STG_SET_BYTE_PAIR_HALF(a->b0, a->b1, rand())"),
    ("    *(u32 *)((u8 *)a + 0x18) = PS1_A(v);", "E", "STG_SET_HALF_PAIR_WORD(a->pos.z, a->pos.w, PS1_A(v))"),
    ("    *(u32 *)&a[v++].lo = v;", "E", "by hand: the base has a side effect (the PC expansion evaluates it once per field)"),
    ("    *(u32 *)((u8 *)a + 0x20) = v;", "E", "by hand: a field is an array"),
])
def test_classify_four_field_and_computed_pair_macros(tmp_path, body, cls, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.macro) == (cls, macro)


# User 2026-11-24 (class E compound stores): a halfword `+= K` / `-= K` over two adjacent real byte fields takes the computed-pair store of
# the pair read; every other compound store keeps the by-hand text.
@pytest.mark.parametrize("body,macro", [
    ("    *(u16 *)&a->b0 += 0x18;", "STG_SET_BYTE_PAIR_HALF(a->b0, a->b1, STG_GET_BYTE_PAIR_HALF(a->b0, a->b1) + 0x18)"),
    ("    *(u16 *)&a->b0 -= 1;", "STG_SET_BYTE_PAIR_HALF(a->b0, a->b1, STG_GET_BYTE_PAIR_HALF(a->b0, a->b1) - 1)"),
    ("    *(u16 *)((u8 *)a + 0x10) += K;", "STG_SET_BYTE_PAIR_HALF(a->c0, a->c1, STG_GET_BYTE_PAIR_HALF(a->c0, a->c1) + K)"),
    ("    *(u16 *)&a->c2 -= 0x100 + 2;", "STG_SET_BYTE_PAIR_HALF(a->c2, a->c3, STG_GET_BYTE_PAIR_HALF(a->c2, a->c3) - (0x100 + 2))"),
])
def test_classify_byte_pair_compound_store_takes_the_pair_macros(tmp_path, body, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.macro) == ("E", macro)


@pytest.mark.parametrize("body,cls,macro", [
    ("    *(u16 *)&a->b0 += v;", "E", HAND_COMPOUND),                                  # not a constant K
    ("    *(u16 *)&a->b0 *= 2;", "E", HAND_COMPOUND),                                  # not + or -
    ("    *(u16 *)&a->b0 |= 1;", "E", HAND_COMPOUND),
    ("    *(u32 *)&a->lo += 0x100;", "E", HAND_COMPOUND),                              # a word over two halfwords: not a byte pair
    ("    *(u32 *)((u8 *)a + 0x2C) += 1;", "C-wide", "by hand: a compound store reads the word (the four-field macros set constants)"),  # three fields
    ("    *(u32 *)&a->c0 -= 1;", "C-wide", "by hand: a compound store reads the word (the four-field macros set constants)"),           # four bytes
    ("    *(u16 *)((u8 *)a + 0x11) += 1;", "C-wide", "by hand: a compound store reads the word (the four-field macros set constants)"),  # c1/c2: odd
    ("    *(u16 *)&a->arr[0] += 1;", "B", ""),                                          # an array, not two fields
])
def test_classify_other_compound_stores_stay_by_hand(tmp_path, body, cls, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.macro) == (cls, macro)


@pytest.mark.parametrize("body,cls,macro", [
    ("    *(u16 *)&g->g0 += 1;", "E", HAND_COMPOUND),                                # g0 and an array element: g2 is not g0's neighbour
    ("    *(u16 *)((u8 *)g + 1) -= 1;", "C-wide", "by hand: a compound store reads the word (the four-field macros set constants)"),  # odd
    ("    *(u16 *)&g->g2 += 1;", "E", "STG_SET_BYTE_PAIR_HALF(g->g2, g->g3, STG_GET_BYTE_PAIR_HALF(g->g2, g->g3) + 1)"),  # the control
])
def test_classify_byte_pair_compound_store_needs_adjacent_fields(tmp_path, body, cls, macro):
    r = one(tmp_path, body, header="void f{n}(Gap *g)")
    assert (r.cls, r.macro) == (cls, macro)


def test_classify_byte_pair_compound_store_with_a_side_effect_stays_by_hand(tmp_path):
    r = one(tmp_path, "    *(u16 *)&a[v++].b0 += 1;")
    assert (r.cls, r.macro) == ("E", HAND_COMPOUND)


def test_classify_byte_pair_compound_store_follows_the_file(tmp_path):
    d = tmp_path / "src" / "main"
    d.mkdir(parents=True)
    (tmp_path / "include").mkdir()
    (d / "text.c").write_text(CLASSIFY_TYPES + fn("    *(u16 *)&a->b0 += 0x11;", "void f0(Rec *a, s32 v)"))
    rows = devicelint.classify_tree([str(tmp_path / "src")], str(tmp_path / "include"))
    assert [r.macro for r in rows] == ["PS1_SET_BYTE_PAIR_HALF(a->b0, a->b1, PS1_GET_BYTE_PAIR_HALF(a->b0, a->b1) + 0x11)"]


def test_classify_four_field_macro_follows_the_file(tmp_path):
    d = tmp_path / "src" / "main"
    d.mkdir(parents=True)
    (tmp_path / "include").mkdir()
    (d / "text.c").write_text(CLASSIFY_TYPES + fn("    *(u32 *)&a->c0 = 0;\n    *(u32 *)&a->lo = v;", "void f0(Rec *a, s32 v)"))
    rows = devicelint.classify_tree([str(tmp_path / "src")], str(tmp_path / "include"))
    assert [r.macro for r in rows] == ["PS1_SET_BYTE_QUAD(a->c0, a->c1, a->c2, a->c3, 0, 0, 0, 0)", "PS1_SET_HALF_PAIR_WORD(a->lo, a->hi, v)"]


def test_classify_primitive_colour_word(tmp_path):
    r = one(tmp_path, "    *(u32 *)&c->r0 = 0x2C808080;", header="void f{n}(Colour *c)")
    assert (r.cls, r.macro) == ("C-prim", "STG_SET_BYTE_QUAD(c->r0, c->g0, c->b0, c->code, 0x80, 0x80, 0x80, 0x2c)")
    assert one(tmp_path, "    *(u32 *)&c->r0 = v | 0x2C000000;", header="void f{n}(Colour *c, s32 v)").macro == HAND_WIDE


def test_classify_value_is_the_text_and_keeps_a_compound_operator(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&a->lo = v + 1;\n    *(u32 *)&a->wa += 0x100;")
    assert [r.value for r in rows] == ["v + 1", "+= 0x100"]


def test_classify_a_cast_read_of_the_offset_makes_it_a2(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&a->wa = 0;", "    v = *(u32 *)((u8 *)a + 0x1C);\n    func(v);")
    assert [r.cls for r in rows] == ["A2"]


def test_classify_an_e_store_at_the_offset_makes_it_a2(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&a->wa = 0;", "    *(u32 *)&a->wa = v;")
    assert [r.cls for r in rows] == ["A2", "E"]


def test_classify_other_offsets_stay_a1(tmp_path):
    rows = classify(tmp_path, "    *(u32 *)&a->lo = 0;", "    *(u32 *)&a->wa = v;")
    assert [r.cls for r in rows] == ["A1", "E"]


@pytest.mark.parametrize("rhs,value", [
    ("0", 0), ("0x10", 16), ("(u32)0x10U", 16), ("1 << 16 | (s32)2", 65538), ("~0", -1), ("-1", -1), ("K", 7), ("(K + 1) * 2", 16), ("8 / 3", 2),
    ("v", None), ("func()", None), ("v + 1", None), ("1 << 9999", None), ("1 / 0", None),
    # casts convert
    ("(u16)0x10000", 0), ("(u16)0x12345", 0x2345), ("(s16)0x8000", -0x8000), ("(u8)-1", 0xFF), ("(s8)0xFF", -1), ("(short)0xFFFF", -1), ("(unsigned int)-1", 0xFFFFFFFF),
    ("(u16)(0x10000 + 1)", 1), ("(u8)0x100 + 1", 1), ("(K)", 7), ("(u32)(u8)0x1FF", 0xFF),
    # division truncates
    ("-3 / 2", -1), ("3 / -2", -1), ("-3 / -2", 1), ("-8 / 3", -2), ("(-3) / 2", -1),
    # unsigned arithmetic and right shifts
    ("~0U >> 4", 0x0FFFFFFF), ("~0 >> 4", -1), ("-16 >> 2", -4), ("0xFFFFFFFF >> 4", 0x0FFFFFFF), ("-1U", 0xFFFFFFFF), ("-1U / 2", 0x7FFFFFFF), ("0xFFFFFFFF + 1", 0),
    ("(u32)-16 >> 2", 0x3FFFFFFC), ("0x80000000 / 2", 0x40000000), ("1 << 31", -0x80000000), ("0x1000 | 1 << 16", 0x11000), ("2 + 3 * 4", 14), ("1 + 2 << 3", 24),
    # what C leaves undefined, and what is not an expression of this set: unknown
    ("0x7FFFFFFF + 1", None), ("0x10000 * 0x10000", None), ("1 << 32", None), ("1 << -1", None), ("0x100000000", None), ("1LL", None), ("(char)1", None), ("(v)", None),
    ("(u16)v", None), ("1 % 2", None), ("1 == 1", None), ("()", None), ("(1", None), ("1)", None), ("1 2", None), ("", None), ("1.5", None), ("0x", None), ("-", None),
])
def test_classify_const_value(rhs, value):
    assert devicelint._const_value(rhs, {"K": 7}) == value


@pytest.mark.parametrize("body,cls,macro", [
    ("    *(u32 *)&a->lo = (u16)0x10000;", "A1", "STG_SET_HALF_PAIR(a->lo, a->hi, 0, 0)"),                # the cast truncates to zero
    ("    *(u32 *)&a->lo = (u16)0x18000;", "A1", "STG_SET_HALF_PAIR(a->lo, a->hi, 0x8000, 0)"),
    ("    *(u32 *)&a->lo = (s16)0x8000;", "A1", "STG_SET_HALF_PAIR(a->lo, a->hi, 0x8000, 0xffff)"),       # sign-extended into the high half
    ("    *(u32 *)&a->lo = -3 / 2;", "A1", "STG_SET_HALF_PAIR(a->lo, a->hi, 0xffff, 0xffff)"),            # -1, not Python's -2
    ("    *(u32 *)&a->lo = 0x7FFFFFFF + 1;", "E", "by hand: the value is a constant expression C leaves undefined"),                                                     # undefined: no replacement is claimed
])
def test_classify_macro_value_is_the_value_c_stores(tmp_path, body, cls, macro):
    r = one(tmp_path, body)
    assert (r.cls, r.macro) == (cls, macro)


def _classify_cli_tree(tmp_path):
    (tmp_path / "include").mkdir()
    a, b = tmp_path / "src/ovl/st00", tmp_path / "src/main"
    a.mkdir(parents=True)
    b.mkdir(parents=True)
    (a / "text.c").write_text(CLASSIFY_TYPES + fn("    *(u32 *)&a->lo = 0;", "void f0(Rec *a, s32 v)") + fn("    *(u32 *)&a->wa = 0;", "void f1(Rec *a, s32 v)"))
    (b / "game.c").write_text(CLASSIFY_TYPES + fn("    v = *(u32 *)((u8 *)a + 0x1C);\n    func(v);", "void f2(Rec *a, s32 v)") + fn("    *(u32 *)&a->c0 = v;", "void f3(Rec *a, s32 v)"))


def test_classify_cli_rows_and_tsv(tmp_path):
    _classify_cli_tree(tmp_path)
    code, out, _ = run("--classify", cwd=tmp_path)
    assert code == 0
    assert "src/ovl/st00/stage_entry_and_intro_cues.c:" in out and ": f0: [A1] lo,hi = 0 -> STG_SET_HALF_PAIR(a->lo, a->hi, 0, 0)" in out
    code, out, _ = run("--classify", "--tsv", cwd=tmp_path)
    lines = out.splitlines()
    assert code == 0 and lines[0] == "file\tline\tfunction\tclass\tfields\tvalue\tmacro" and len(lines) == 4
    assert lines[1].split("\t")[2:] == ["f3", "C-wide-computed", "c0,c1,c2,c3", "v", HAND_WIDE]


def test_classify_cli_filters_keep_the_whole_tree_evidence(tmp_path):
    _classify_cli_tree(tmp_path)
    code, out, _ = run("--classify", "--tsv", "--files", "src/ovl/st00/stage_entry_and_intro_cues.c", cwd=tmp_path)
    rows = [l.split("\t") for l in out.splitlines()[1:]]
    assert code == 0 and [(r[2], r[3]) for r in rows] == [("f0", "A1"), ("f1", "A2")]     # f1's A2 comes from the read in src/main
    code, out, _ = run("--classify", "--tsv", "--class", "A2", cwd=tmp_path)
    assert [l.split("\t")[2] for l in out.splitlines()[1:]] == ["f1"]
    code, out, _ = run("--classify", "--tsv", "--files", "src/ovl", "--class", "C-wide-computed", cwd=tmp_path)
    assert (code, out.splitlines()[1:]) == (0, [])


def test_classify_cli_bad_arguments(tmp_path):
    _classify_cli_tree(tmp_path)
    assert run("--classify", "--files", "src/nope.c", cwd=tmp_path)[0] == 2
    assert run("--classify", "--class", "Z", cwd=tmp_path)[0] == 2


def test_classify_cli_summary(tmp_path):
    _classify_cli_tree(tmp_path)
    code, out, _ = run("--classify", "--summary", cwd=tmp_path)
    lines = out.splitlines()
    assert code == 0
    assert lines[0] == "D16 sites: 3 in 3 functions, 2 files"
    assert lines[1:9] == ["A1  1", "A2  1", "A-neg  0", "B  0", "C-wide  0", "C-wide-computed  1", "C-prim  0", "E  0"]
    assert lines[9] == "file  sites  A1  A2  A-neg  B  C-wide  C-wide-computed  C-prim  E"
    assert lines[10] == "src/ovl/st00/stage_entry_and_intro_cues.c  2  1  1  0  0  0  0  0  0"
    assert lines[11] == "src/main/game.c  1  0  0  0  0  0  1  0  0"
    code, out, _ = run("--classify", "--summary", "--tsv", cwd=tmp_path)
    assert code == 0 and out.splitlines()[1] == "A1\t1"


def test_classify_sees_exactly_the_sites_d16_flags(tmp_path):
    # Invented records keep the positive control valid as real devices are removed.
    _classify_cli_tree(tmp_path)
    synthetic_inc = str(tmp_path / "include")
    synthetic_src = tmp_path / "src"
    flagged = sum(1 for p in sorted(synthetic_src.rglob("*.c"))
                  for h in devicelint.lint_source(None, p.read_text(), synthetic_inc) if h[2] == "D16")
    assert flagged == 3
    assert len(devicelint.classify_tree([str(synthetic_src)], synthetic_inc)) == flagged

    # Real-source classification must still agree with the lint, including zero sites.
    inc = str(ROOT / "include")
    for unit in ("st04", "st06", "st10", "st14"):
        d = ROOT / "src" / "ovl" / unit
        flagged = sum(1 for p in sorted(d.glob("*.c")) for h in devicelint.lint_source(None, p.read_text(), inc) if h[2] == "D16")
        assert len(devicelint.classify_tree([str(d)], inc)) == flagged, unit


# --- the byte-pair read macro and SVECTOR.pad (user rulings 2026-11-10, questions 31 and 33) ----------------------------------------

PAIRREAD = ("typedef struct { s16 vx, vy, vz, pad; } SVECTOR;\n"
            "typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;\n"
            "typedef struct { u16 k; u16 j; SVECTOR v; s16 h; s16 pad; u8 b0; u8 b1; } PrRec;\n"
            "typedef struct { s16 vx, vy, vz; s16 pad[1]; } NotSvec;\n"
            "typedef struct { u32 a; NotSvec n; } NsRec;\n"
            "extern s8 Game_stage[];\nextern s8 D_800C1B61[];\nextern u8 D_80010000[], D_80010001[], D_80010002[], D_80010003[];\n"
            "extern u16 D_80010004[];\nextern s8 G_unknown_place[];\n")
PAIRREAD_HEADER = "void f(PrRec *r, PrRec *q, WideRec *a, NsRec *n, s32 i, u8 *p)"


def d16r(body):
    return [h for h in lint(WIDE + PAIRREAD + fn(body, PAIRREAD_HEADER)) if h[2] == "D16"]


@pytest.mark.parametrize("body", [
    "    r->k = (STG_GET_BYTE_PAIR_HALF(a->b0, a->b1) & 0x3F) + 0x10;",
    "    if (PS1_GET_BYTE_PAIR_HALF(r->b0, r->b1) == 0xA) r->k = 1;",
    "    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA) r->k = 1;",   # the F356 / st10 Stg_turning_actor_init form
    "    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010000[0], D_80010001[0]);",
    "    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010002[ 0 ], D_80010003[0]);",
    "    r->k = PS1_GET_BYTE_PAIR_HALF(u->lo, u->hi);",                  # an undeclared base: the layout is not checked, as for the stores
    "    STG_SET_HALF_PAIR(r->v.vz, r->v.pad, 0, 0);",                   # SVECTOR's fourth halfword is a real field (question 33)
    "    STG_SET_HALF_PAIR_WORD(r->v.vz, r->v.pad, i);",
    "    PS1_SET_HALF_PAIR(r->v.vx, r->v.vy, 0, 0);",
])
def test_d16_accepts_the_pair_read_and_svector_pad(body):
    assert d16r(body) == []


@pytest.mark.parametrize("body,why", [
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->b1, a->b0);", "not aligned"),
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->lo, a->hi);", "in that order"),          # halfwords, not bytes
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->b0, q->b1);", "same base"),
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->b0, a->b0);", "named twice"),
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->b0);", "argument(s)"),
    ("    r->k = STG_GET_BYTE_PAIR_HALF(a->b0, a->b1, 0);", "argument(s)"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(f()->b0, f()->b1);", "side effect"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_800C1B61[0], Game_stage[0]);", "not aligned"),   # reversed
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010000[0], D_80010002[0]);", "not adjacent"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010001[0], D_80010002[0]);", "not aligned"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010000[0], D_80010000[0]);", "named twice"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010004[0], D_80010001[0]);", "not a byte object"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(Game_stage, D_800C1B61);", "not a byte object"),   # the whole arrays, not their bytes
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(D_80010000[1], D_80010001[0]);", "neither a member"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(p[0], p[1]);", "local or a parameter"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(G_unknown_place[0], D_80010001[0]);", "address"),
    ("    r->k = PS1_GET_BYTE_PAIR_HALF(G_undeclared[0], D_80010001[0]);", "cannot read the type"),
    ("    STG_SET_HALF_PAIR(r->h, r->pad, 0, 0);", "pad"),                        # a pad member of any other record stays padding
    ("    STG_SET_HALF_PAIR(n->n.vz, n->n.pad[0], 0, 0);", "padding"),           # a pad array, even in an SVECTOR look-alike
])
def test_d16_refuses_the_pair_read_and_pads_outside_the_limits(body, why):
    hits = d16r(body)
    assert len(hits) == 1 and why in hits[0][3], hits


@pytest.mark.parametrize("pair,why", [
    ("D_80010000[0], D_80010001[0]", None),
    ("D_80010002, D_80010003", None),
    ("D_80010000[0], D_80010003", "not adjacent"),
    ("D_80010001[0], D_80010000[0]", "reverse address order"),
    ("D_80010004, D_80010005", "declared u8"),
    ("D_80010001[0], D_80010002", "not aligned"),
    ("D_80010006[0], D_80010007", "declared u8"),
    ("D_80010008, D_80010009", "not a byte object"),
    ("D_80010000[0], a->b1", "not a member"),
    ("D_80010002, unknown_address", "address"),
])
def test_d16_global_byte_pair_store(pair, why):
    decls = ("extern u8 D_80010000[], D_80010001[], D_80010002, D_80010003, D_80010005;\n"
             "extern s8 D_80010004;\n"
             "extern u8 *D_80010006, D_80010007, D_80010009, unknown_address;\n"
             "extern u16 D_80010008;\n")
    hits = [h for h in lint(WIDE + decls + fn(f"    PS1_SET_BYTE_PAIR({pair}, 0, 0);", "void f(WideRec *a)")) if h[2] == "D16"]
    if why is None:
        assert hits == []
    else:
        assert len(hits) == 1 and why in hits[0][3], hits


def test_matrix_padding_stays_refused_with_svector_pad_allowed():
    hits = [h for h in lint(WIDE + QUAD + fn("    STG_SET_HALF_PAIR(m->m[2][2], m->m[2][3], 0x1000, 0);", QUAD_HEADER)) if h[2] == "D16"]
    assert len(hits) == 1 and "out of bounds" in hits[0][3]


# --- D17 FAKEMATCH markers (user ruling 2026-11-16) ------------------------------------------------------------------

D7_BODY = "    s16 *c;\n    c = &a->f1D8;\n    Table_lookup_entry_stage(a);\n    a->f04 = 1;\n    *c = 0;"
D1_BODY = "    a->f00 = 1;\n    do { } while (0);\n    a->f04 = 2;"


def marked(cls, body):
    return f"/* FAKEMATCH({cls}): test device (refused 2026-11-02) */\n" + fn(body)


def test_d17_a_marked_d7_device_is_accepted():
    assert "D7" in rules(fn(D7_BODY))
    assert rules(marked("D7", D7_BODY)) == []
    assert rules(marked("addr-across-call", D7_BODY)) == []
    assert rules(marked("countdown-row", D7_BODY)) == []


def test_d17_an_unmarked_device_is_still_flagged():
    assert rules(fn(D1_BODY)) == ["D1"]
    other = "/* FAKEMATCH(D7): somewhere else (refused 2026-11-02) */\nvoid g(StgRec *a) {\n}\n" + fn(D1_BODY)
    assert rules(other) == ["D1"]                       # the marker belongs to g, not to f


def test_d17_a_marker_accepts_only_its_own_class():
    assert rules(marked("D7", D1_BODY)) == ["D1"]
    assert rules(marked("reload-block", D1_BODY)) == []
    both = "    s16 *c;\n    c = &a->f1D8;\n    Table_lookup_entry_stage(a);\n    do { } while (0);\n    a->f04 = 1;\n    *c = 0;"
    assert rules(fn(both)) == ["D1", "D7"]
    assert rules(marked("reload-block, D7", both)) == []
    assert rules(marked("D7", both)) == ["D1"]


def test_d17_accepts_ps1_varargs_without_suppressing_other_findings():
    def fe38(body):
        return "/* FAKEMATCH(ps1-varargs, edited body): test device (user 2026-11-19) */\n" + fn(body, "void Debug_text_append(StgRec *a)")
    assert rules(fe38("    a->f00 = 1;")) == []
    assert rules(fe38(D1_BODY)) == ["D1"]


def test_d17_ps1_varargs_on_another_function_is_a_finding():
    assert rules(marked("ps1-varargs, edited body", "    a->f00 = 1;")) == ["D17"]


@pytest.mark.parametrize("cls", ["D14", "D16", "cast-read", "f15C-union", "scalar-extern", "unset-local", "bound-overrun",
                                 "unprototyped-args", "narrow-param"])
def test_d17_an_excluded_class_is_flagged_even_when_marked(cls):
    assert "D17" in rules(marked(cls, "    a->f00 = 1;"))


def test_d17_an_excluded_marker_does_not_hide_a_cast_word_store():
    body = "    *(u32 *)((u8 *)a + 0x15C) = 0;"
    assert "D14" in rules(fn(body))
    found = rules(marked("D14", body))
    assert "D14" in found and "D17" in found


def test_d17_an_unknown_class_is_flagged():
    assert rules(marked("style", "    a->f00 = 1;")) == ["D17"]
    assert rules("/* FAKEMATCH(): no class */\n" + fn("    a->f00 = 1;")) == ["D17"]


# --- D16 through a pointer local (m7-retrolint3, retry33a Q1): the cast in a declaration's initialiser or an assignment ----------------

@pytest.mark.parametrize("body", [
    "    u32 *w = (u32 *)&a->lo;\n    *w = 0;",                      # the cast in the initialiser, a store through the local
    "    u32 *w;\n    w = (u32 *)&a->lo;\n    *w |= 1;",               # in an assignment; a compound store
    "    s32 *w = (s32 *)a;\n    w[0] = 0x1000;",                      # the record pointer itself, indexed: +0 covers lo, hi
    "    u32 *w = (u32 *)((u8 *)a + 0);\n    *(w + 0) = 1;",
    "    u16 *h = (u16 *)&a->b0;\n    h[0] = 0;",                       # the halfword form over two bytes
])
def test_d16_flags_a_wide_store_through_a_pointer_local(body):
    hits = d16(body)
    assert len(hits) == 1 and "through the pointer" in hits[0][3]


@pytest.mark.parametrize("body", [
    "    s32 *w = (s32 *)a;\n    w[2] = 1;",                           # +8: the u32 field `word`, not wider
    "    u32 *w = (u32 *)&a->lo;\n    x = *w;",                       # a read, not a store
    "    u32 *w = (u32 *)&a->lo;\n    g(&w[0]);",                     # an address, no access
    "    u32 *w = (u32 *)&a->lo;\n    w = (u32 *)&a->word;\n    *w = 1;",  # assigned again: the walk stops at the first pointer
    "    u32 *w = (u32 *)&a->lo;\n    w++;\n    *w = 1;",              # moved: no longer known
    "    u32 *w = (u32 *)&a->lo;\n    w[1] = 1;",                      # past a member's address: not one known field
    "    u8 *w = (u8 *)&a->lo;\n    *w = 0;",                          # a byte pointer is never wider
])
def test_d16_leaves_a_pointer_local_that_is_no_wide_store(body):
    assert d16(body, "void f(WideRec *a, s32 x)") == []


# review m7-retrolint3 P2: the walk followed the pointer's spelling through the rest of the function. Each access now sees the declaration
# C's block scope makes visible there, and a cast in one branch of an if does not reach its else part.
@pytest.mark.parametrize("body,lines", [
    # the review's probe 1: the block-local cast pointer has ended; the final store goes through the outer `w` to the real word
    ("    u32 *w = &a->word;\n    if (x) {\n        u32 *w = (u32 *)&a->lo;\n        *w = 0;\n    }\n    *w = 1;", [7]),
    # the review's probe 2: the cast assignment in the then part, the store in the exclusive else part
    ("    u32 *w;\n    if (x) {\n        w = (u32 *)&a->lo;\n        *w = 0;\n    } else {\n        *w = 1;\n    }", [7]),
    # the same without braces, and an else-if chain
    ("    u32 *w = &a->word;\n    if (x) w = (u32 *)&a->lo; else *w = 1;", []),
    ("    u32 *w;\n    if (x) {\n        w = (u32 *)&a->lo;\n        *w = 0;\n    } else if (x > 1) {\n        *w = 1;\n    } else {\n"
     "        w[0] = 1;\n    }", [7]),
    # an outer cast pointer shadowed by an inner local
    ("    u32 *w = (u32 *)&a->lo;\n    *w = 0;\n    if (x) {\n        u32 *w = &a->word;\n        *w = 1;\n    }", [5]),
])
def test_d16_through_a_pointer_local_follows_block_scope_and_exclusive_branches(body, lines):
    assert [h[0] for h in d16(body, "void f(WideRec *a, s32 x)")] == lines


# review m7-retrolint3fix P2: the else test looked only right after the cast statement or its brace block, and the first textual
# reassignment of the spelling ended the walk before scope or path were applied. The stated rule (devicelint.py, above TEMP_CAST): an access
# is a site when its visible binding is the cast's, it is not exclusive with the cast under any enclosing if, and no reassignment of that same
# binding that can reach it lies between; a reassignment that may or may not run ends what the walk knows (not flagged).
@pytest.mark.parametrize("body,lines", [
    # the review's probe 1: the cast is the then part of an inner if (with its own else), itself the then part of the outer if
    ("    u32 *w = &a->word;\n    if (x) if (x > 1) w = (u32 *)&a->lo; else x++; else *w = 1;", []),
    # the review's probe 2: an inner `w`'s assignment does not end the outer cast pointer's walk
    ("    u32 *w = (u32 *)&a->lo;\n    if (x) {\n        u32 *w;\n        w = &a->word;\n    }\n    *w = 1;", [9]),
    # a reassignment exclusive with the access does not end the walk; one that may run before it does (the stated rule)
    ("    u32 *w = (u32 *)&a->lo;\n    if (x) w = &a->word; else *w = 1;", [5]),
    ("    u32 *w = (u32 *)&a->lo;\n    if (x) w = &a->word;\n    *w = 1;", []),
])
def test_d16_through_a_pointer_local_resolves_nested_branches_and_reassignments_by_binding(body, lines):
    assert [h[0] for h in d16(body, "void f(WideRec *a, s32 x)")] == lines


def test_d16_through_a_pointer_local_still_reaches_past_its_if():
    hits = d16("    u32 *w = &a->word;\n    if (x) {\n        w = (u32 *)&a->lo;\n    }\n    *w = 1;", "void f(WideRec *a, s32 x)")
    assert len(hits) == 1                       # one path stores the cast pointer: still a site


# retry33a Q1's real example: st00 Stg_scaling_object_init's FUNCTIONAL body writes the matrix words over StgRec's halfword fields through a
# word view of the record (the fields as in include/, shortened to the ones the stores cover).
RETRY33A_Q1 = """typedef struct { s16 x; s16 y; } PairS;
typedef struct { u8 f00; u8 f01; u8 f02; u8 f03; u32 f04; u8 f08; u8 f09; u8 f0A; u8 f0B; u16 f0C; u8 f0D; u8 f0E;
                 u32 f10; u32 f14; s16 z; s16 w; u32 f1C; u32 f20; u32 f24; u32 f28; u32 f2C; u32 f30; u32 f34; } StgRecQ1;
void func_801129D4(StgRecQ1 *obj) {
    /* PS1-layout: the matrix words +0x18..+0x34 are written as whole words over the record's halfword fields */
    s32 *record_words = (s32 *)obj;

    obj->f0D = 100;
    record_words[6] = 0x1000;
    record_words[7] = 0;
    obj->f08 += 1;
}
"""


def test_d16_flags_retry33a_q1_the_word_view_in_an_initialiser():
    hits = [h for h in lint(RETRY33A_Q1) if h[2] == "D16"]
    assert [(h[0], h[1]) for h in hits] == [(9, "func_801129D4")]
    assert "+0x18 covers the typed fields `z`, `w`" in hits[0][3] and "through the pointer `record_words`" in hits[0][3]


# --- the bare global array cast read (m7-retrolint3, bytepair2 item 4): `*(u16 *)Game_stage` ----------------------------------------------

BARE = "extern s8 Game_stage[];\nextern u32 Words[2];\nextern u8 *Ptr;\ntypedef struct { u8 a; } BareRec;\n"


@pytest.mark.parametrize("expr,hit", [
    ("*(u16 *)Game_stage == 0x0302", True),                         # bytepair2's form: one halfword over the stage and area bytes
    ("*(u32 *)Game_stage != 0", True),
    ("*(u32 *)Words == 1", False),                                  # elements as wide as the read
    ("*(u16 *)Ptr == 1", False),                                    # a pointer object: what it points to is not known
    ("*(u16 *)Game_stage[0] == 1", False),                          # an element, not the bare array
    ("Game_stage[0] == 3", False),
])
def test_cast_read_sees_a_bare_global_array(expr, hit):
    src = BARE + f"void f(BareRec *r) {{\n    if ({expr}) r->a = 1;\n}}\n"
    sites = devicelint.source_ub_sites(src).get("f", [])
    assert [s[1] for s in sites] == (["cast-read"] if hit else [])


def test_cast_read_leaves_a_local_of_the_same_name_and_a_store():
    src = BARE + "void f(BareRec *r) {\n    u8 Game_stage[4];\n    r->a = *(u16 *)Game_stage;\n}\nvoid g(void) {\n    *(u16 *)Game_stage = 0;\n}\n"
    assert devicelint.source_ub_sites(src) == {}


def test_cast_read_sees_the_global_after_a_block_local_of_the_same_name_has_ended():
    # review m7-retrolint3 P2: any local named Game_stage anywhere in the function hid the global's cast read
    src = BARE + ("void f(BareRec *r, s32 x) {\n    if (x) {\n        u8 Game_stage[4];\n        r->a = *(u16 *)Game_stage;\n    }\n"
                  "    r->a = *(u16 *)Game_stage;\n}\n")
    assert [(s[0], s[1]) for s in devicelint.source_ub_sites(src)["f"]] == [(10, "cast-read")]


def test_cast_read_finds_bytepair2s_st13_site_as_it_was():
    # st13 Stg_actor_variant_wait_player_near before m7-retrolint3 (src/ovl/st13/text_80104F90.c:4523, shortened): the read bytepair2 could not see
    src = ("extern s8 Game_stage[];\ntypedef struct { u8 f08; u32 f80; } StgRecB;\nvoid func_8010D408(StgRecB *rec) {\n"
           "    if (((u32)rec->f80 <= 0x80000U) || (*(u16 *)Game_stage == 0x0A02)) {\n        rec->f08 = 1;\n    }\n}\n")
    sites = devicelint.source_ub_sites(src)["func_8010D408"]
    assert sites == [(4, "cast-read", "*(u16 *)Game_stage", "a 2-byte read through a cast over the 1-byte elements of the array `Game_stage` (s8[])")]


# ps1-split (user 2026-11-19, R1/R2; m7-ps1split1): the named split macros of include/ps1ops.h carry the access; D17 flags what is
# left by hand in the marked body.
def test_d17_ps1_split_accepts_the_macro_form():
    assert rules(marked("ps1-split, edited body", "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);")) == []
    unset = "    s32 v;\n\n    PS1_RESIDUE(v);\n    if (v) {\n        a->f04 = 1;\n    }"
    assert rules(marked("ps1-split, edited body", unset)) == []


@pytest.mark.parametrize("body, shows", [
    ("    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + *(s32 *)&a->f1D8;", "an access through a pointer cast"),
    ("    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + *(u32 *)((u8 *)a + 0x1D8);", "an access through a pointer cast"),
    ("    Table_lookup_entry_stage((s32 *)&a->f1D8);\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);", "a scalar pointer cast of an address"),
    ("    u32 *w = (u32 *)&a->f1D8;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + *w;", "a scalar pointer cast of an address"),
    ("    s32 v;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);\n    if (v) {\n        a->f04 = 1;\n    }", "never set"),
    ("    a->f04 = 1;", "calls no ps1-split macro"),
    # r2 review 2: the wide access through a named byte-pointer local, beside a legitimate split call
    ("    u8 *p = &a->f74;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);\n    a->f08 = *(u32 *)p;",
     "an access through a pointer cast"),
    # r2 review 3: a read macro's argument is a read, not an initialization (a whole local, and a member of a local record)
    ("    s16 v;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(v, a->f1DA);", "reads the local `v`, which is never set"),
    ("    StgPos p;\n\n    p.x = 1;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);", "reads `p.y`, which is never set"),
    ("    s32 w[4];\n\n    w[0] = 1;\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + w[3];", "reads `w[3]`, which is never set"),
])
def test_d17_ps1_split_flags_what_is_left_by_hand(body, shows):
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert hits and any(shows in h[3] for h in hits), hits


def test_d17_ps1_split_residue_initializer_clears_the_member_finding():
    # the promoted packet functions' shape: PS1_RESIDUE on the exact member, then the read macro over it
    body = "    StgPos p;\n\n    p.x = 1;\n    PS1_RESIDUE(p.y);\n    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);"
    assert rules(marked("ps1-split, edited body", body)) == []
    body = "    s32 w[4];\n\n    w[0] = 1;\n    PS1_RESIDUE(w[3]);\n    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + w[3];"
    assert rules(marked("ps1-split, edited body", body)) == []
    # the initializer clears only the lvalue it names
    body = "    StgPos p;\n\n    p.x = 1;\n    PS1_RESIDUE(p.z);\n    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);"
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `p.y`" in h[3] for h in hits) and not any("`p.z`" in h[3] for h in hits), hits


def test_d17_ps1_split_keeps_other_devices_flagged():
    body = "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);\n" + D1_BODY
    assert rules(marked("ps1-split, edited body", body)) == ["D1"]


def test_d17_ps1_split_pair_store_macros_set_their_field_arguments():
    # m7-ps1split2: an identity MATRIX local written word-wise through PS1_SET_HALF_PAIR_WORD; its field arguments are sets
    body = ("    MATRIX m;\n\n    PS1_SET_HALF_PAIR_WORD(m.m[0][0], m.m[0][1], 0x1000);\n    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.m[0][1] + m.m[2][2];")
    src = marked("ps1-split, edited body", body)
    assert sorted({h[2] for h in devicelint.lint_source(None, src, include_dir=devicelint.DEFAULT_INCLUDE)}) == []
    assert devicelint._field_setter_count("PS1_GET_BYTE_PAIR_HALF") == 0 and devicelint._field_setter_count("STG_SET_BYTE_QUAD") == 4
    # only the field arguments: a value argument stays a read, and a field the macro does not name stays unset
    body = ("    MATRIX m;\n    s16 v;\n\n    PS1_SET_HALF_PAIR_WORD(m.m[0][0], m.m[0][1], v);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.m[1][0];")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads the local `v`" in h[3] for h in hits) and any("reads `m.m[1][0]`" in h[3] for h in hits), hits
    # the set takes effect at the macro: a read before it is still a finding
    body = ("    StgPos p;\n\n    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);\n    STG_SET_HALF_PAIR(p.x, p.y, 1, 2);")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `p.x`" in h[3] for h in hits), hits


def test_d17_pair_store_value_argument_reads_its_destination_unset():
    # m7-ps1split2fix r1 (review finding 4): a pair store's field arguments are its destinations, but the store takes effect at the
    # end of the call: a value argument of the same call that reads a destination field reads it unset (either arm)
    body = ("    StgPos p;\n\n    PS1_SET_HALF_PAIR_WORD(p.x, p.y, p.x);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `p.x`" in h[3] for h in hits), hits
    # the same through the four-argument stage alias
    body = ("    StgPos p;\n\n    STG_SET_HALF_PAIR(p.x, p.y, 1, p.y);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y);")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `p.y`" in h[3] for h in hits), hits


def test_d17_pair_store_valid_value_sets_its_destinations():
    # the valid twin: a value that reads no destination; the fields count as set from the end of the call on, so the later
    # registered read is clean, and a value read of an earlier-set field is clean too
    body = ("    StgPos p;\n\n    PS1_SET_HALF_PAIR_WORD(p.x, p.y, 0x10);\n    STG_SET_HALF_PAIR(p.z, p.w, p.x, 0);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, p.y) + p.z;")
    assert [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"] == []


def test_d17_byte_offset_view_passed_after_member_access():
    body = ("    MATRIX *mat = (MATRIX *)((u8 *)a + 0x18);\n"
            "    mat->m[0][0] = 0x1000;\n    RotMatrixYXZ(&a->rot, mat);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA);")
    hits = lint(marked("ps1-split, edited body", body))
    assert any(rule == "D17" and "pointer cast over a byte offset" in msg for _, _, rule, msg in hits)


def test_d17_matrix_pad_word_sets_only_m22():
    # PS1_SET_MATRIX_PAD_WORD takes the whole MATRIX (review finding 3) and sets its m[2][2] (plus the padding no C names)
    body = ("    MATRIX m;\n\n    PS1_SET_HALF_PAIR_WORD(m.m[0][0], m.m[0][1], 0x1000);\n    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.m[2][2] + m.m[0][0];")
    assert [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"] == []
    body = ("    MATRIX m;\n\n    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.m[1][1];")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `m.m[1][1]`" in h[3] for h in hits), hits


def test_d17_matrix_rot_words_sets_the_rotation_part_only():
    # PS1_SET_MATRIX_ROT_WORDS (m7-promo4 r1) takes the whole MATRIX and sets its nine rotation halfwords, never t
    body = ("    MATRIX m;\n\n    PS1_SET_MATRIX_ROT_WORDS(m, 0x1000, 0, 0x1000, 0, 0x1000);\n    m.t[0] = 0;\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.m[0][0] + m.m[1][2] + m.m[2][2] + m.t[0];")
    assert [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"] == []
    body = ("    MATRIX m;\n\n    PS1_SET_MATRIX_ROT_WORDS(m, 0x1000, 0, 0x1000, 0, 0x1000);\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + m.t[1];")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads `m.t[1]`" in h[3] for h in hits), hits


def test_d7_a_call_in_an_arm_that_returns_still_flags():
    """m7-linttool1fix2 (orchestrator 2026-11-22 11:50): no general relaxation of D7. The Stg_chase_player_timed shape (the calls before
    the one read sit in an arm that returns) flags as before linttool1, under `#if` or not; only the exact findings listed in
    config/lint_accepted.yaml are accepted (tests/test_lint_accepted.py)."""
    ret = ("    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        if (a->fCB < 3) {\n            Table_lookup_entry_stage(a);\n            return;\n        }\n"
           "        a->f04 = 0;\n        return;\n    }\n    a->f56 = g[0];\n    Table_lookup_entry_stage(a);")
    assert "D7" in rules(fn(ret))
    assert "D7" in rules(fn(ret.replace("            return;\n        }\n", "        }\n")))
    assert "D7" in rules(fn(ret.replace("        return;\n    }\n", "    }\n")))
    assert "D7" in rules("#define EARLY_EXIT 0\n" + fn(ret.replace("        return;\n    }\n", "#if EARLY_EXIT\n        return;\n#endif\n    }\n")))


# --- m7-harden8fix r1 (harden8 review P2 #6): the D5 sibling exists outside comments and carries the same frame device -------

SLOT = "    u8 slot[8]; /* unused frame slot shared with the sibling {n}{extra} */\n    a->f00 = 1;"


def d5(src, name="f"):
    """NAME's D5 hits (a C sibling's own slot is a D5 of its own)."""
    return [h for h in lint(src) if h[2] == "D5" and h[1] == name]


def test_harden8fix_d5_a_commented_out_sibling_is_none():
    """A sibling that exists only inside `/* ... */` (an INCLUDE_ASM line or a C body) is no definition."""
    for sib in ('/* INCLUDE_ASM("asm/us/main/nonmatchings/x", func_8002831C); */\n',
                "/*\nvoid Map_part_collide(void) {\n    u8 pad[8];\n}\n*/\n",
                '// INCLUDE_ASM("asm/us/main/nonmatchings/x", func_8002831C);\n'):
        n = "func_8002831C" if "8002831C" in sib else "Map_part_collide"
        hits = d5(sib + fn(SLOT.format(n=n, extra=", frame 0x48")))
        assert len(hits) == 1 and "names no sibling this source file defines" in hits[0][3], (sib, hits)


@pytest.mark.parametrize("sib", [
    "void Map_part_collide(void) {\n    func_8002831C();\n}\n\n",                   # no slot at all
    "void Map_part_collide(void) {\n    u8 pad[8];\n    pad[0] = 1;\n}\n\n",          # a used array, not a slot
    "void Map_part_collide(void) {\n    s32 n;\n    n = func_8002831C();\n    a(n);\n}\n\n",   # its locals all used
])
def test_harden8fix_d5_an_unrelated_c_sibling_is_not_enough(sib):
    hits = d5(sib + fn(SLOT.format(n="Map_part_collide", extra="")))
    assert len(hits) == 1 and "not the same frame device" in hits[0][3], hits


@pytest.mark.parametrize("sib", [
    "void Map_part_collide(void) {\n    u8 keep[8];\n    func_8002831C();\n}\n\n",
    "void Map_part_collide(void) {\n    s32 pad[6]; /* frame slot */\n    func_8002831C();\n}\n\n",     # its own size
    "#ifdef NON_MATCHING\nvoid Map_part_collide(s32 x) {\n    s32 pad[2];\n    func_8002831C();\n}\n#else\n"
    'INCLUDE_ASM("asm/us/main/nonmatchings/x", Map_part_collide);\n#endif\n\n',                         # FUNCTIONAL
])
def test_harden8fix_d5_a_genuine_shared_slot_passes(sib):
    assert d5(sib + fn(SLOT.format(n="Map_part_collide", extra=""))) == []


@pytest.mark.parametrize("extra, ok, why", [
    (", frame 0x48", True, None),
    ("", False, "must cite the sibling's frame"),
    (", frame 0x50", False, "is not the cited 0x50"),
])
def test_harden8fix_d5_an_asm_sibling_needs_its_frame_confirmed(asm_sibs, extra, ok, why):
    hits = d5(SIBS + fn(SLOT.format(n="func_8002831C", extra=extra)))
    assert (hits == []) is ok and (ok or why in hits[0][3]), hits


def test_harden8fix_d5_an_asm_sibling_without_its_asm_file(tmp_path, monkeypatch):
    monkeypatch.setattr(devicelint, "ASM_ROOT", str(tmp_path))
    hits = d5(SIBS + fn(SLOT.format(n="func_8002831C", extra=", frame 0x48")))
    assert len(hits) == 1 and "cannot be read" in hits[0][3], hits


def test_harden8fix_d5_a_functional_sibling_passes_on_its_asm_frame(asm_sibs):
    """A FUNCTIONAL sibling with no unused local in its C body is assembly on PS1: a cited frame its asm confirms passes it."""
    sib = ("#ifdef NON_MATCHING\nvoid func_8002831C(s32 x) {\n    g(x);\n}\n#else\n"
           'INCLUDE_ASM("asm/us/main/nonmatchings/x", func_8002831C);\n#endif\n\n')
    assert d5(sib + fn(SLOT.format(n="func_8002831C", extra=", frame 0x48"))) == []
    hits = d5(sib + fn(SLOT.format(n="func_8002831C", extra="")))
    assert len(hits) == 1 and "(FUNCTIONAL) has no unused local slot" in hits[0][3], hits
    hits = d5(sib + fn(SLOT.format(n="func_8002831C", extra=", frame 0x50")))
    assert len(hits) == 1 and "is not the cited 0x50" in hits[0][3], hits


# --- m7-mainpromo6 r1 (carried from m7-mainpromo5 r1): D17 credits a local set in every arm of an if/else --------------------

SPLIT_READ = "    a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + w;"


def d17(body):
    return [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]


@pytest.mark.parametrize("arms", [
    "    if (a->f00) {\n        w = 1;\n    } else {\n        w = 2;\n    }\n",                      # braced arms
    "    if (a->f00)\n        w = 1;\n    else\n        w = 2;\n",                                     # unbraced arms
    "    if (a->f00 && a->f04) {\n        a->f00 = 0;\n        w = 1;\n    } else {\n        w = 2;\n        a->f00 = 1;\n    }\n",
    "    if (a->f00) {\n        w = 1;\n    } else if (a->f04) {\n        w = 2;\n    } else {\n        w = 3;\n    }\n",   # else-if chain
    "    if (a->f00) {\n        if (a->f04) {\n            w = 1;\n        } else {\n            w = 2;\n        }\n    } else {\n        w = 3;\n    }\n",
    "    if (a->f00) {\n        w = 1;\n    } else {\n        return;\n    }\n",                       # BASE-style: falls back below
])
def test_mainpromo6_d17_a_set_in_every_arm_is_credited(arms):
    body = "    s16 w;\n\n" + arms + SPLIT_READ
    hits = d17(body)
    if "return;" in arms:
        # an arm that returns never reaches the read, but the scan proves only arms that set: still a finding (refuse, don't model)
        assert any("`w`" in h[3] for h in hits), hits
    else:
        assert hits == [], hits


@pytest.mark.parametrize("arms", [
    "    if (a->f00) {\n        w = 1;\n    }\n",                                                     # no else arm
    "    if (a->f00) {\n        w = 1;\n    } else {\n        a->f00 = 2;\n    }\n",                   # the else arm does not set
    "    if (a->f00) {\n        w = 1;\n    } else if (a->f04) {\n        w = 2;\n    }\n",            # the chain has no last else
    "    if (a->f00) {\n        if (a->f04) {\n            w = 1;\n        }\n    } else {\n        w = 3;\n    }\n",   # a nested if
    "    if (a->f00) {\n        a->f04 && (w = 1);\n    } else {\n        w = 2;\n    }\n",          # a short-circuit operand
    "    if (a->f00) {\n        if (a->f04) goto out;\n        w = 1;\n    } else {\n        w = 2;\n    }\nout:\n",   # a jump past the set
    "    while (a->f00) {\n        if (a->f04) {\n            w = 1;\n        } else {\n            w = 2;\n        }\n        a->f00--;\n    }\n",
    "    if (a->f00) {\n        w = 1;\n    } else {\n        w = 2;\n    }\n    goto skip;\nskip:\n    if (a->f04) goto in;\n",
])
def test_mainpromo6_d17_an_arm_that_may_not_set_is_still_a_finding(arms):
    body = "    s16 w;\n\n" + arms + SPLIT_READ
    assert any("`w`" in h[3] for h in d17(body)), d17(body)


def test_mainpromo6_d17_a_read_inside_the_if_else_is_still_a_finding():
    # the credit starts after the whole if/else: a read in the condition or in an arm before that arm's set is unset
    body = ("    s16 w;\n\n    if (a->f00 + w) {\n        w = 1;\n    } else {\n        w = 2;\n    }\n" + SPLIT_READ)
    assert any("`w`" in h[3] for h in d17(body))
    body = ("    s16 w;\n\n    if (a->f00) {\n        a->f04 = w;\n        w = 1;\n    } else {\n        w = 2;\n    }\n" + SPLIT_READ)
    assert any("`w`" in h[3] for h in d17(body))


def test_mainpromo6_d17_members_set_in_every_arm():
    # a part set in every arm is credited for that part only (whole components, as for plain sets)
    body = ("    StgPos p;\n\n    if (a->f00) {\n        p.x = 1;\n        p.y = 2;\n    } else {\n        p.x = 3;\n    }\n"
            "    a->f04 = PS1_GET_HALF_PAIR_WORD(p.x, a->f1DA);")
    assert d17(body) == []
    body = body.replace("PS1_GET_HALF_PAIR_WORD(p.x, a->f1DA)", "PS1_GET_HALF_PAIR_WORD(p.x, p.y)")
    assert any("`p.y`" in h[3] for h in d17(body)), d17(body)


def d17_aggregate(decl, stores, source="p", records="", copy=False):
    read = (f"PS1_COPY_BYTES8(a->pos, {source});" if copy else
            f"consume({source}, PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA));")
    body = f"    {decl};\n{stores}\n    {read}"
    return [h[3] for h in lint(records + marked("ps1-split", body)) if h[2] == "D17"]


@pytest.mark.parametrize(("last_store", "covered"), [
    ("PS1_RESIDUE(p.w);", True),
    ("if (a->f00) p.w = 4; else PS1_RESIDUE(p.w);", True),
    ("", False),
    ("if (a->f00) PS1_RESIDUE(p.w);", False),
])
def test_d17_whole_record_copy_needs_every_member_on_every_path(last_store, covered):
    hits = d17_aggregate("StgPos p", f"p.x = 1; p.y = 2; p.z = 3; {last_store}", copy=True)
    if covered:
        assert hits == []
    else:
        assert len(hits) == 1 and "local `p`" in hits[0]


@pytest.mark.parametrize(("definition", "stores"), [
    ("union { s16 x, y; }", "p.x = 1; p.y = 2;"),
    ("struct { u8 x; u32 y; }", "p.x = 1; p.y = 2;"),
    ("struct { u32 x; u8 y; }", "p.x = 1; p.y = 2;"),
    ("struct { u32 x : 16, y : 16; }", "p.x = 1; p.y = 2;"),
    ("struct { s16 x, y[]; }", "p.x = 1; p.y[0] = 2;"),
    ("struct { s16 x, y[COUNT]; }", "p.x = 1; p.y[0] = 2;"),
    ("struct { s16 x; Unknown y; }", "p.x = 1; p.y = 2;"),
    ("struct { union { s16 a, b; } x; s16 y; }", "p.x.a = 1; p.x.b = 2; p.y = 3;"),
    ("struct { struct { u32 a; u8 b; } x; u8 y[4]; }",
     "p.x.a = 1; p.x.b = 2; p.y[0] = 0; p.y[1] = 0; p.y[2] = 0; p.y[3] = 0;"),
    ("struct { s16 x, y; } __attribute__((aligned(8)))", "p.x = 1; p.y = 2;"),
])
def test_d17_refuses_unproved_layouts(definition, stores):
    hits = d17_aggregate("Sample p", stores, records=f"typedef {definition} Sample;\n")
    assert len(hits) == 1 and "local `p`" in hits[0]


@pytest.mark.parametrize("records", ["", "typedef struct Sample Sample;\n"])
def test_d17_refuses_unknown_or_incomplete_record(records):
    hits = d17_aggregate("Sample p", "p.x = 1; p.y = 2;", records=records)
    assert len(hits) == 1 and "local `p`" in hits[0]


def test_d17_refuses_different_layouts_in_preprocessor_arms():
    records = """#ifdef VERSION_PC
typedef struct { s16 x; u32 y; } Sample;
#else
typedef struct { s16 x, y; } Sample;
#endif
"""
    hits = d17_aggregate("Sample p", "p.x = 1; p.y = 2;", records=records)
    assert len(hits) == 1 and "local `p`" in hits[0]


@pytest.mark.parametrize(("source", "stores", "covered"), [
    ("p", "p.inner.y = 2; p.words[0] = 3; p.words[1] = 4;", True),
    ("p", "p.words[0] = 3; p.words[1] = 4;", False),
    ("p", "p.inner.y = 2; p.words[0] = 3; p.words[2] = 4;", False),
    ("p.inner", "p.inner.y = 2;", True),
    ("p.inner", "", False),
    ("p.words", "p.words[0] = 3; p.words[01] = 4;", True),
    ("p.words", "p.words[0] = 3;", False),
])
def test_d17_nested_record_and_array_coverage(source, stores, covered):
    records = "struct Point { s16 x, y; };\ntypedef struct { struct Point inner; s16 words[2]; } Sample;\n"
    hits = d17_aggregate("Sample p", f"p.inner.x = 1; {stores}", source, records)
    if covered:
        assert hits == []
    else:
        assert len(hits) == 1 and f"`{source}`" in hits[0]


def test_d17_local_array_element_can_be_covered_by_its_members():
    hits = d17_aggregate("StgPos p[2]", "p[1].x = 1; p[1].y = 2; p[1].z = 3; PS1_RESIDUE(p[1].w);", "p[1]")
    assert hits == []


def test_d17_padding_outside_the_read_part_does_not_block_coverage():
    records = "typedef struct { StgPos inner; u8 x; } Sample;\n"
    assert d17_aggregate("Sample p", "p.inner.x = 1; p.inner.y = 2; p.inner.z = 3; PS1_RESIDUE(p.inner.w);",
                         "p.inner", records) == []


# m7-reportfill1 (user 2026-11-26 item 9.5): every printed finding says what to change to clear it; the message itself stays the key of the
# accepted list and the baseline.
def test_every_rule_has_a_fix_hint():
    assert set(devicelint.FIX) == set(devicelint.RULE)
    assert all(v.strip() and "\n" not in v for v in devicelint.FIX.values())


def test_a_printed_finding_ends_with_its_fix_hint():
    h = lint(fn("    s32 unused;\n    a->state = 1;"))
    assert [x[2] for x in h] == ["D5"]
    line = devicelint.fmt("src/ovl/st05/title_intro_raid_scenes.c", h[0])
    msg, hint = line.split(" -- to clear: ")
    assert msg.endswith(h[0][3]) and hint == devicelint.FIX["D5"] and "sibling" in hint


def test_the_rules_table_shows_the_fix_hint():
    rc, out, _ = run("--rules")
    assert rc == 0 and out.count("    clear:   ") == len(devicelint.RULES)


@pytest.mark.parametrize("braced", [False, True])
def test_lintcarry1_d17_braceless_case_if_else(braced):
    then, otherwise = "w = 1;", "w = 2;"
    if braced:
        then, otherwise = "{ " + then + " }", "{ " + otherwise + " }"
    body = ("s16 w; switch (a->f00) { case 1: "
            "if (a->f04 && a->f00) " + then + " else " + otherwise + "\n" + SPLIT_READ + " break; }")
    assert d17(body) == []


def test_lintcarry1_d17_conditional_assignment_in_braceless_arm_stays_unset():
    body = ("s16 w; switch (a->f00) { case 1: "
            "if (a->f04 && a->f00) a->f04 && (w = 1); else w = 2;\n" + SPLIT_READ + " break; }")
    assert any("`w`" in h[3] for h in d17(body))


@pytest.mark.parametrize("source,bridge,ok", [
    ('int f(void) { return PS1_TEST_SPLIT(1); }', '', False),
    ('#include "ps1ops.h"\nint f(void) { return PS1_TEST_SPLIT(1); }', '', True),
    ('#include "bridge.h"\nint f(void) { return PS1_TEST_SPLIT(1); }', '#include "ps1ops.h"\n', True),
    ('#include "ps1ops.h"\n#undef PS1_TEST_SPLIT\nint f(void) { return PS1_TEST_SPLIT(1); }', '', False),
    ('#ifdef VERSION_PC\n#include "ps1ops.h"\n#endif\nint f(void) { return PS1_TEST_SPLIT(1); }', '', False),
    ('/* PS1_TEST_SPLIT(1) */\nconst char *s = "PS1_TEST_SPLIT(1)";\n#if 0\nint f(void) { return PS1_TEST_SPLIT(1); }\n#endif', '', True),
    ('#include "bridge.h"\nint f(void) { return WRAPPED(1); }', '#define WRAPPED(x) PS1_TEST_SPLIT(x)\n', False),
    ('#ifdef NON_MATCHING\nint f(void) { return PS1_TEST_SPLIT(1); }\n#endif', '', False),
])
def test_lintcarry1_split_include_guard(tmp_path, source, bridge, ok):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "ps1ops.h").write_text('#ifdef VERSION_PC\n#define PS1_TEST_SPLIT(x) ((x) + 0)\n#else\n#define PS1_TEST_SPLIT(x) (x)\n#endif\n')
    (inc / "bridge.h").write_text(bridge)
    src = tmp_path / "src/main"
    src.mkdir(parents=True)
    (src / "test.c").write_text(source + "\n")
    code, out, err = run("--split-includes", cwd=tmp_path)
    assert code == (0 if ok else 1), out + err
    assert ("PS1_TEST_SPLIT remains unexpanded" in out) is (not ok), out + err


def test_lintcarry1_all_alias(monkeypatch):
    seen = []
    monkeypatch.setattr(devicelint, "lint_tree", lambda paths: seen.extend(paths) or 0)
    assert devicelint.main(["--all"]) == 0
    assert seen == ["src/main", "src/ovl", "src/logo"]


def test_d17_camera_probe_is_registered_split_macro():
    assert "PS1_SET_CAMERA_PROBE" in devicelint.fakematch.split_macros(devicelint.DEFAULT_INCLUDE)
    assert rules(marked("ps1-split, edited body", "    PS1_SET_CAMERA_PROBE(probe, py, pz, a->f04, 2, 3);")) == []

# retrotool15: reduced, project-authored forms from the cited reviews. No game data.
RETRO_CARRY = '''
    u32 z_word;
    z_word = corner.vz_word;
    p->wC = 0x3EC0E0E0;
    p->w1C = 0xFFE0;
    p->w24 = 0xFFFF;
    p->w14 = 0x25E0FF;
    p->w18 = 0x20;
    p->w20 = 0;
    p->w10 = z_word;
'''
RETRO_CARRY_HEAD = '''typedef struct { u32 vz_word; } Corner;
void f(Corner corner, Packet *p)'''
RETRO_NARROW = '''
    u32 old;
    u16 first;
    old = r->f328 & 0xfff;
    first = old;
    pl->fC4 = pl->pos;
    r->f328 = second;
    if (old < 0x800) { Stg_retarget_angle_away(r, old, second); }
    if (first >= 0x800 && first < 0xfff) { Stg_retarget_angle_toward(r, first, second); }
'''


def test_retro_carry_dot_member_and_correct_marker():
    text = fn(RETRO_CARRY, RETRO_CARRY_HEAD)
    assert 'D15' in rules(text)
    assert 'D15' in rules('/* FAKEMATCH(ps1-split, frame-pad): other devices 2026-11-19 */\n' + text)
    assert 'D15' not in rules(text.replace('void f', '/* FAKEMATCH(carry-temp): early load, refused 2026-11-02 */\nvoid f'))
    assert 'D15' not in rules(text.replace('    z_word = corner.vz_word;\n', '').replace('p->w10 = z_word;', 'p->w10 = corner.vz_word;'))
    # A real snapshot: changing the source object explains the early copy.
    assert 'D15' not in rules(text.replace('p->w20 = 0;', 'corner.vz_word = 0;'))


@pytest.mark.parametrize('narrow', ['u16', 's16', 'u8', 's8', 'uint16', 'sint8'])
def test_retro_narrow_copy_names_its_own_device(narrow):
    text = fn(RETRO_NARROW.replace('u16 first', narrow + ' first'), 'void f(StgRec *r, PlWork *pl, u32 second)')
    assert 'D20' in rules(text)
    assert 'D20' in rules('/* FAKEMATCH(D7): other device 2026-11-02 */\n' + text)
    assert 'D20' not in rules('/* FAKEMATCH(narrow-latch): masked 0..0xFFF copy, P-Q1 2026-11-29 */\n' + text)
    assert 'D20' not in rules(text.replace(narrow + ' first', 'u32 first'))
    assert 'D20' not in rules(text.replace('if (old < 0x800) { Stg_retarget_angle_away(r, old, second); }', ''))
    assert 'D20' not in rules(text.replace('r->f328 = second;', 'old = second;'))


@pytest.mark.parametrize('expr', [
    '*PS1_P(u32, PS1_A(table) + index * sizeof(u32)) = PS1_A(slot);',
    'row = PS1_P(Row, PS1_A(table) + (u32)rec->f0C * sizeof(Row));',
])
def test_retro_array_roundtrip_and_plain_index(expr):
    pre = 'typedef struct { u32 x; } Row;\nextern u32 table[7];\n'
    text = pre + fn(expr, 'void f(StgRec *rec, u32 index, Row *slot)')
    assert 'D21' in rules(text)
    assert 'D21' in rules(text.replace('void f', '/* FAKEMATCH(F1): other device 2026-11-18 */\nvoid f'))
    assert 'D21' not in rules(pre + fn('table[index] = PS1_A(slot);'))
    assert 'D21' not in rules(text.replace('extern u32 table[7];', 'extern u32 table;'))
    assert 'D21' not in rules(text.replace('PS1_A(table)', 'rec->address'))


@pytest.mark.parametrize('expr', [
    '*(u32 *)((u8 *)table + (i + 1) * sizeof(u32) + row)',
    '*(u32 *)((u8 *)table + off)',
    '*(u32 *)(off + (u8 *)table)',
    '*((u32 *)((u8 *)table + off))',
    '*(u32 *)&((u8 *)table)[off]',
])
def test_retro_m39_same_width_byte_offset_read(expr):
    text = 'extern u32 table[8];\n' + fn('u32 value = ' + expr + '; consume(value);', 'void f(u32 i, u32 row, u32 off)')
    assert 'D22' in rules(text)
    assert 'D22' in rules(text.replace('void f', '/* FAKEMATCH(D7): other device 2026-11-02 */\nvoid f'))
    assert 'D22' not in rules(text.replace(expr, 'table[i + 1]'))
    assert 'D22' not in rules(text.replace('extern u32 table[8]', 'extern u8 table[32]'))
    assert 'D22' not in rules(text.replace('u32 value = ' + expr + '; consume(value);', expr + ' = i;'))


def test_retro_m39_typed_record_address_and_byte_buffer():
    text = 'typedef struct { u32 words[2]; } Record;\nextern Record record;\n' + fn(
        'consume(*(u32 *)((u8 *)&record + off));', 'void f(u32 off)')
    assert 'D22' in rules(text)
    assert 'D22' not in rules(text.replace('extern Record record;', 'extern u8 record;'))


@pytest.mark.parametrize('body,header,rid', [
    (RETRO_CARRY, RETRO_CARRY_HEAD, 'D15'),
    (RETRO_NARROW, 'void f(StgRec *r, PlWork *pl, u32 second)', 'D20'),
    ('*PS1_P(u32, PS1_A(table) + index * sizeof(u32)) = 0;', 'extern u32 table[7];\nvoid f(u32 index)', 'D21'),
    ('consume(*(u32 *)((u8 *)table + off));', 'extern u32 table[8];\nvoid f(u32 off)', 'D22'),
])
def test_retro_promotions_changes_and_inherited_controls(body, header, rid):
    text = fn(body, header)
    functional = '#ifdef NON_MATCHING\n' + text + '#else\nINCLUDE_ASM("x", f);\n#endif\n'
    assert rid in rules(text, functional)
    assert rid not in rules(text, text)
    assert rid not in rules(functional)
    assert rid in rules(text.rsplit('}', 1)[0] + 'consume(1); }\n', text)


@pytest.mark.parametrize('body,header,rid', [
    ('s32 wide = read_value(); s16 latch; latch = wide; consume(wide); consume(latch);', 'void f(void)', 'D20'),
    ('consume(PS1_P(u32, PS1_A(table) + index * sizeof(u32)));', 'void f(u32 index)', 'D21'),
    ('consume(*(u32 *)((u8 *)table + off));', 'void f(u32 off)', 'D22'),
])
def test_range_inherited_devices_survive_renames_but_new_sites_fail(repo, body, header, rid):
    text = 'extern u32 table[8];\n' + fn(body, header)
    base = commit(repo, 'src/main/a.c', text, 'inherited matching body')
    renamed = text.replace('table', 'renamed_table').replace('void f(', 'void renamed_f(')
    tip = commit(repo, 'src/main/a.c', renamed, '[sym] rename inherited body')
    code, out, err = run('--range', base, tip, cwd=repo)
    assert code == 0, out + err
    # Tree census continues to show the inherited site.
    assert rid in rules(renamed)
    commented = commit(repo, 'src/main/a.c', renamed.replace('consume(', '/* read */ consume('), 'comments')
    code, out, err = run('--range', base, commented, cwd=repo)
    assert code == 0, out + err
    # An unrelated statement does not make the old flagged statement new.
    unrelated = commit(repo, 'src/main/a.c', text.replace('\n}', '\n consume(1);\n}'), 'other edit')
    code, out, err = run('--range', base, unrelated, cwd=repo)
    assert code == 0, out + err
    # Promotion of the same body, including a renamed function, is checked whole.
    functional = commit(repo, 'src/main/a.c', '#ifdef NON_MATCHING\n' + text +
                        '#else\nINCLUDE_ASM("x", f);\n#endif\n', 'functional')
    promoted = commit(repo, 'src/main/a.c', renamed, 'promote')
    code, out, err = run('--range', functional, promoted, cwd=repo)
    assert code == 1 and '[' + rid + ' ' in out, out + err


def test_range_changed_or_duplicated_byte_offset_read_fails(repo):
    text = 'extern u32 table[8];\n' + fn('consume(*(u32 *)((u8 *)table + 4));', 'void f(void)')
    base = commit(repo, 'src/main/a.c', text, 'inherited')
    changed = commit(repo, 'src/main/a.c', text.replace('+ 4', '+ 8'), 'new offset')
    assert run('--range', base, changed, cwd=repo)[0] == 1
    duplicated = commit(repo, 'src/main/a.c', text.replace('\n}', '\n consume(*(u32 *)((u8 *)table + 4));\n}'), 'extra read')
    code, out, err = run('--range', base, duplicated, cwd=repo)
    assert code == 1 and out.count('[D22 ') == 1, out + err


def test_range_switch_to_existing_typed_object_is_not_a_rename(repo):
    text = 'extern u32 table[8], other[8];\n' + fn('consume(*(u32 *)((u8 *)table + 4));', 'void f(void)')
    base = commit(repo, 'src/main/a.c', text, 'inherited')
    tip = commit(repo, 'src/main/a.c', text.replace('(u8 *)table', '(u8 *)other'), 'different object')
    code, out, err = run('--range', base, tip, cwd=repo)
    assert code == 1 and '[D22 ' in out, out + err


# --- the retro 2026-12-03 gaps (m7-retrotool18): each reviewed body's shape, and a near-miss ------------------------------------------

# Stg_draw_slot_pair_spiral (m7-fablepass6 review 1): the halfword radius kept a second time for the second point.
SPIRAL = """    SVECTOR pos;
    s16 radius;
    s16 radius2;
    radius = step * 15;
    radius2 = radius;
    pos.vx = a->x + ((rsin(angle) * radius) >> 12);
    draw(&pos);
    pos.vx = a->x + ((rsin(angle + 0x800) * radius2) >> 12);
    draw(&pos);"""


@pytest.mark.parametrize("wide,narrow", [("s16", "s16"), ("s16", "s8"), ("u16", "u8"), ("s32", "s16")])
def test_d20_copy_of_a_live_halfword_local(wide, narrow):
    head = "void f(StgRec *a, s32 angle, s32 step)"
    text = fn(SPIRAL.replace("s16 radius;", wide + " radius;").replace("s16 radius2;", narrow + " radius2;"), head)
    assert "D20" in rules(text)
    assert "D20" in rules("/* FAKEMATCH(parked-const): other device 2026-11-18 */\n" + text)
    assert "D20" not in rules("/* FAKEMATCH(narrow-latch): bounded copy, P-Q1 2026-11-29 */\n" + text)
    assert "D20" not in rules(text.replace("radius2 = radius;", "radius2 = a->radius;"))                        # a load
    assert "D20" not in rules(text.replace("draw(&pos);\n    pos", "radius = next();\n    pos", 1).replace("* radius)", "* 3)"))   # the source ends


# Stg_player_in_box (m7-opusform3 review 1): (s8) of a halfword shifted right by 9, which fits a byte already.
BOX_PRE = "typedef struct { u8 b[4]; } Blob;\nextern s16 D_800B51C4[];\nextern s32 D_800B51D0[];\n"


def test_d20_narrowing_cast_of_a_value_that_already_fits():
    text = BOX_PRE + fn("    return (u16)((s8)(D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2];", "s32 f(StgRec *a, Blob *rect)")
    assert "D20" in rules(text)
    assert "D20" in rules(text.replace("s32 f(", "/* FAKEMATCH(narrow-latch): no local copy here, P-Q1 2026-11-29 */\ns32 f("))
    assert "D20" not in rules(text.replace("(s8)(D_800B51C4[0] >> 9)", "(D_800B51C4[0] >> 9)"))                 # the byte loads' casts stay
    assert "D20" not in rules(text.replace("D_800B51C4[0] >> 9", "D_800B51C4[0] >> 4"))                         # a real truncation
    assert "D20" not in rules(text.replace("D_800B51C4[0] >> 9", "D_800B51D0[0] >> 9"))


def test_d20_narrowing_cast_of_a_live_wider_local():
    text = fn("    s32 wide = next();\n    a->f00 = (s16)wide + a->f04;\n    use(wide);")
    assert "D20" in rules(text)
    assert "D20" not in rules(text.replace("    use(wide);", ""))                                               # the local ends here
    assert "D20" not in rules(text.replace("(s16)wide + a->f04", "(s16)wide"))                                  # stored at its narrow width
    assert "D20" not in rules(text.replace("(s16)wide + a->f04", "(s16)a->f08 + a->f04"))                       # a narrowing load
    assert "D20" not in rules(text.replace("s32 wide", "s16 wide"))
    assert "D20" not in rules(text.replace("a->f04;", "a->f04; /* the asm sign-extends it (sll/sra 16) */"))
    assert "D20" in rules(text.replace("a->f04;", "a->f04; /* NEEDED: 4 differing lines */"))


@pytest.mark.parametrize("expr", ["(s16)i + 1", "(s16)(i >> 16) + 1"])
def test_d20_a_cast_of_a_loop_counter_is_clean(expr):
    head = "void f(s32 *out, s32 n)"
    text = fn("    s32 i;\n    for (i = 0; i < 10; i++) {\n        out[i] = " + expr + ";\n        use(i);\n    }", head)
    assert "D20" not in rules(text)
    assert "D20" in rules(text.replace("for (i = 0; i < 10; i++) {", "i = next();\n    if (n) {"))               # the same cast, no counter


def test_d20_a_truncation_in_place_and_a_selected_minimum_are_not_copies():
    assert "D20" not in rules(fn("    s16 step = next();\n    step = (s8)step;\n    a->f00 = step;\n    use(step);"))
    assert "D20" not in rules(fn("    s16 x = next(); s16 y = next(); s16 lo;\n    if (x < y) { lo = x; } else { lo = y; }\n    use(lo);\n    use(x + y);"))


# Stage_fade_step (m7-fablepass7 review 1): two scalar members through a halfword cursor.
FADE_PRE = "typedef struct { u8 pad0[0x44]; s16 f44; s16 f46; } FadeRec;\ntypedef struct { s16 grow; s16 step; } Rates;\n"
FADE = "    FadeRec *fx = (FadeRec *)rec;\n    s16 *rates = (s16 *)((u8 *)fx + 0x44); /* PS1-layout: f44, then f46 */\n    rates[0] += rates[1];"


def test_d22_byte_offset_cast_kept_in_a_cursor():
    text = FADE_PRE + fn(FADE, "void f(u8 *rec)")
    assert "D22" in rules(text)
    assert "D22" in rules(text.replace("rates[0] += rates[1]", "*rates = 0"))
    assert "D22" in rules(text.replace("s16 *rates = (s16", "s16 *rates;\n    rates = (s16"))
    assert "D22" in rules(text.replace("void f", "/* FAKEMATCH(D7): other device 2026-11-02 */\nvoid f"))
    assert "D22" not in rules(text.replace("(s16 *)((u8 *)fx + 0x44)", "&fx->f44"))
    assert "D22" not in rules(text.replace("(u8 *)fx + 0x44", "rec + 0x44"))                                    # a byte buffer, no typed object
    sub = text.replace("s16 *rates = (s16 *)", "Rates *rates = (Rates *)").replace("rates[0] += rates[1]", "rates->grow += rates->step")
    assert "D22" not in rules(sub)                                                                              # a typed sub-record (M12)


# Camera_scene_reset (m7-fablepass8 review 1): the extern stands at the table's last word.
@pytest.mark.parametrize("expr,bad", [
    ("(&PS1_RAM_REF(s32, D_8009A598[0]) - 15)[i] = 0", True),
    ("(&D_8009A598[0] - 15)[i] = 0", True),
    ("a->p = D_8009A598 - 1", True),
    ("a->p = &D_8009A598[-1]", True),
    ("a->p = &D_8009A598[2] - 3", True),
    ("a->p = (s32 *)D_8009A598 - 0x10", True),
    ("a->p = &D_8009A598[3] - 3", False),
    ("a->p = &PS1_RAM_REF(s32, D_8009A598[15]) - 15", False),
    ("a->p = &D_8009A598[i] - 1", False),
    ("a->f00 = D_8009A598[0] - 15", False),
    ("a->f00 = *D_8009A598 - 15", False),
    ("a->f00 = sizeof(D_8009A598) - 15", False),
    ("a->f00 = (u32)D_8009A598 - 15", False),
    ("a->f00 = a->p - D_8009A598 - 1", False),
    ("a->p = D_8009A598 + i - 1", False),
    ("a->p = cursor - 1", False),
])
def test_d23_pointer_before_the_start_of_an_array(expr, bad):
    text = "extern s32 D_8009A598[];\n" + fn("    " + expr + ";", "void f(StgRec *a, s32 *cursor, s32 i)")
    assert ("D23" in rules(text)) == bad
    if bad:
        assert "D23" in rules(text.replace("void f", "/* FAKEMATCH(D7): other device 2026-11-02 */\nvoid f"))


# --- dual entries: PS1_ENTRY_ALIAS ([M42]) ---------------------------------------------------------------------------------------

ENTRY_ALIAS_SRC = """typedef struct { int a; } StgRec;
void f_tail(StgRec *a);
void f_host(StgRec *a) {
    a->a = 1;
}

/* the second entry: the last 12 bytes of f_host */
PS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);
PS1_ENTRY_ALIAS(f_face, f_host, 28, 192, FORWARD(f_body));
"""


def test_an_entry_alias_line_is_not_a_device():
    """Neither a whole file with the lines nor a change that adds them is a finding: the line is a declaration, not a body."""
    assert lint(ENTRY_ALIAS_SRC) == []
    assert lint(ENTRY_ALIAS_SRC, ENTRY_ALIAS_SRC.split("/* the second")[0]) == []


def test_d17_unset_scan_keeps_to_the_locals_scope():
    # m7-promo1hits1fix1 (review m7-promo1hits1 r1 item 1): a member of a typedef above the local, spelled like it, is no use of the
    # local (Map_probe_trigger_part's `Part.type` and its local `type`)
    body = ("    typedef struct {u16 y0, y1, type, flags;} Part;\n    Part *part = (Part *)a;\n\n"
            "    {\n        u32 type;\n\n        type = part->type;\n"
            "        a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + type;\n    }")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert not any("never set" in h[3] for h in hits), hits
    # inside the scope the rule still holds: the same read before the store is a finding
    body = ("    typedef struct {u16 y0, y1, type, flags;} Part;\n    Part *part = (Part *)a;\n\n"
            "    {\n        u32 type;\n\n        a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + type;\n"
            "        type = part->type;\n        a->f08 = type;\n    }")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads the local `type`, which is never set" in h[3] for h in hits), hits


def test_d17_initialization_evidence_keeps_to_its_declaration():
    # m7-promo1hits1fix2 (review m7-promo1hits1fix1 r1 finding 1): an outer local's split-macro initializer is no set of a
    # shadowing inner local of the same spelling; the inner read stays unset
    body = ("    s32 x;\n\n    PS1_RESIDUE(x);\n    {\n        s32 x;\n\n"
            "        a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + x;\n    }\n    a->f08 = x;")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads the local `x`, which is never set" in h[3] for h in hits), hits
    # an initializer in the same declaration's scope still sets it
    body = ("    s32 x;\n\n    PS1_RESIDUE(x);\n    {\n        s32 x;\n\n        PS1_RESIDUE(x);\n"
            "        a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + x;\n    }\n    a->f08 = x;")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert not any("never set" in h[3] for h in hits), hits
    # and the other way: the inner local's initializer is no set of the outer local read after its block
    body = ("    s32 x;\n\n    {\n        s32 x;\n\n        PS1_RESIDUE(x);\n"
            "        a->f04 = PS1_GET_HALF_PAIR_WORD(a->f1D8, a->f1DA) + x;\n    }\n    a->f08 = x;")
    hits = [h for h in lint(marked("ps1-split, edited body", body)) if h[2] == "D17"]
    assert any("reads the local `x`, which is never set" in h[3] for h in hits), hits
    assert len([h for h in hits if "never set" in h[3]]) == 1, hits
