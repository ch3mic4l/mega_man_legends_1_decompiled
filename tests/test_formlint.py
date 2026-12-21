"""tools/formlint.py, the plain-form check: the parser (narrow locals, masks, casts, field rereads, their contexts and
comments) on text written here, then the whole tool on synthetic functions compiled through the real pipeline against an
object compiled from the same file (a baseline that matches by construction), and on two real functions of the swarm
commit d48e5653 whose answers reviewers measured by hand. Nothing here needs game data except the real functions, which
are skipped without the expected objects."""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import formlint  # noqa: E402
import gprobe  # noqa: E402
import m2ctx  # noqa: E402

needs_pipeline = pytest.mark.skipif(
    not all((ROOT / p).exists() for p in ("bin/gcc-2.7.2-psx/cc1", "tools/maspsx/maspsx.py", ".venv/bin/python",
                                            "tools/asm-differ/diff.py"))
    or shutil.which(configure.CPP) is None or shutil.which("mipsel-linux-gnu-as") is None
    or shutil.which("mipsel-linux-gnu-objdump") is None or shutil.which("ninja") is None,
    reason="needs cc1 (make tools), the maspsx and asm-differ submodules, the venv, ninja and the mipsel binutils")

TYPES = ("typedef signed char s8; typedef unsigned char u8; typedef short s16; typedef unsigned short u16;\n"
         "typedef int s32; typedef unsigned int u32;\n")


def src_of(body, func="f", head="void f(s32 a, u8 *p)"):
    return formlint.Source(f"{TYPES}{head} {{\n{body}\n}}\n", func)


def descs(variants):
    return [v.desc for v in variants]


# --- the parser: narrow locals ----------------------------------------------------------------------------

def test_narrow_local_signed_one_widening():
    v = formlint.narrow_locals(src_of("    s16 h;\n    h = a;"), True)
    assert descs(v) == ["local `h`: s16 -> s32"]
    assert formlint.apply_edits(src_of("    s16 h;\n    h = a;").text, v[0].edits).count("s32 h;") == 1


def test_narrow_local_unsigned_widens_to_u32_and_s32():
    assert descs(formlint.narrow_locals(src_of("    u8 x = a;"), True)) == ["local `x`: u8 -> u32", "local `x`: u8 -> s32"]


def test_plain_char_follows_the_unit_signedness():
    assert len(formlint.narrow_locals(src_of("    char c = a;"), True)) == 2
    assert len(formlint.narrow_locals(src_of("    char c = a;"), False)) == 1


def test_multi_declarator_changes_only_its_name():
    s = src_of("    u8 a1 = 1, b1, *q;")
    v = formlint.narrow_locals(s, True)
    assert descs(v) == ["local `a1`: u8 -> u32", "local `a1`: u8 -> s32", "local `b1`: u8 -> u32", "local `b1`: u8 -> s32"]
    text = formlint.apply_edits(s.text, v[3].edits)
    assert "u8 a1 = 1; s32 b1; u8 *q;" in text


def test_narrow_local_not_for_pointers_arrays_statics_params_or_address_taken():
    body = "    u8 *q;\n    u8 tab[4];\n    static u8 st;\n    u8 taken;\n    foo(&taken);\n    s32 w;"
    assert formlint.narrow_locals(src_of(body), True) == []
    assert formlint.narrow_locals(src_of("    s32 w;", head="void f(u8 param)"), True) == []


def test_binary_and_before_name_is_not_address_taken():
    assert len(formlint.narrow_locals(src_of("    u8 m;\n    s32 r = a & m;"), True)) == 2


def test_sites_in_a_conditional_group_are_skipped():
    body = "#ifdef VERSION_PC\n    u8 only_pc = 1;\n#endif\n    u8 x = a;"
    assert [d.split("`")[1] for d in descs(formlint.narrow_locals(src_of(body), True))] == ["x", "x"]


# --- masks and casts ----------------------------------------------------------------------------------------

def test_masks_found_and_gated_by_context():
    body = ("    s32 x = a & 0xFF;\n    *p = a & 0xFFFF;\n    x = 0xFF & a;\n    x = (a & 0xFF) << 8;\n"
            "    if ((a & 0xFF) == 3) { x = 1; }\n    return a & 255;")
    v = formlint.narrow_masks_and_casts(src_of(body, head="s32 f(s32 a, u8 *p)"))
    assert [x.gate for x in v] == [True, True, True, False, False, True]
    assert descs(v)[0] == "mask `& 0xFF` removed"
    assert descs(v)[3].endswith("(expression)")


def test_mask_and_cast_on_a_call_result_are_gated_even_in_a_condition():
    body = ("    if ((foo(a) & 0xFF) != 0) { return 1; }\n    if ((a & 0xFF) != 0) { return 2; }\n"
            "    if (SOME(a) & 0xFF) { return 3; }\n    if ((u8)foo(a) != 0) { return 4; }\n    return 0;")
    v = formlint.narrow_masks_and_casts(src_of(body, head="s32 f(s32 a)"))
    assert [x.gate for x in v] == [True, False, False, True]


def test_mask_not_for_logical_and_compound_or_wider_masks():
    body = "    s32 x = a && 0xFF;\n    x &= 0xFF;\n    x = a & 0xFF00;\n    x = a & 0xFFFFFF;"
    assert formlint.narrow_masks_and_casts(src_of(body)) == []


def test_mask_removal_edit_is_a_space():
    s = src_of("    s32 x = a & 0xFF;")
    v = formlint.narrow_masks_and_casts(s)
    assert "s32 x = a  ;" in formlint.apply_edits(s.text, v[0].edits)


def test_casts_found_and_gated_by_context():
    body = ("    s32 x = (u8)a;\n    *p = (s16)a;\n    x = (u8)a + 1;\n    x = sizeof(u8);\n    x = (u8 *)p - p;\n"
            "    x = foo((u8)a);\n    return (s16)x;")
    v = formlint.narrow_masks_and_casts(src_of(body, head="s32 f(s32 a, u8 *p)"))
    assert [(x.desc.split("`")[1], x.gate) for x in v] == [("(u8)", True), ("(s16)", True), ("(u8)", False),
                                                           ("(u8)", False), ("(s16)", True)]


def test_cast_after_return_without_space_stays_a_token():
    s = src_of("    return(u8)a;", head="s32 f(s32 a)")
    v = formlint.narrow_masks_and_casts(s)
    assert "return a;" in formlint.apply_edits(s.text, v[0].edits).replace("  ", " ")


# --- rereads --------------------------------------------------------------------------------------------------

REREAD = """    s32 x;
    x = c->obj->a;
    c->obj->b = x;
    return c->obj->a + c->f;"""


def test_reread_chain_with_prefix_counts_as_read():
    s = src_of(REREAD, head="s32 f(Cx *c)")
    v = formlint.rereads(s)
    assert [x.desc for x in v] == ["reread `c->obj` x3 cached in a new local of the field's own type",
                                  "reread `c->obj->a` x2 cached in a new local of the field's own type"]
    text = formlint.apply_edits(s.text, v[0].edits)
    assert "__typeof__(c->obj) _fl0;" in text and "_fl0 = c->obj; x = _fl0->a;" in text and "_fl0->b = x;" in text


def test_reread_not_across_a_call_a_store_to_it_or_for_a_member_prefix():
    for body in ("    x = c->v;\n    foo();\n    x += c->v;", "    x = c->v;\n    c->v = 2;\n    x += c->v;",
                 "    x = c->in.a;\n    x += c->in.b;"):
        assert formlint.rereads(src_of(f"    s32 x;\n{body}", head="void f(Cx *c)")) == []


STG_MACROS = ("typedef struct { s16 f64; s16 f66; u8 b0; u8 b1; s32 v; Cx *next; u16 f15C; u16 f15E; } Sx;\n"
              "typedef struct { u8 q0; u8 q1; u8 q2; u8 q3; s16 f64; u8 g2; u8 g3; u8 b0; u8 b1; s16 f66; s32 v; } Qx;\n"
              "#define STG_SET_HALF_PAIR(lo_field, hi_field, lo, hi) (*(u32 *)&(lo_field) = (u32)(lo) | ((u32)(hi) << 16))\n"
              "#define STG_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) (*(u16 *)&(lo_field) = (u16)((u32)(lo) | ((u32)(hi) << 8)))\n"
              "#define STG_SET_SCALEZ_COLOUR(rec, z, colour) (*(u32 *)&(rec)->f15C = (u32)(z) | ((u32)(colour) << 16))\n"
              "#define PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) (*(u32 *)&(lo_field) = (u32)(lo) | ((u32)(hi) << 16))\n"
              "#define PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) (*(u16 *)&(lo_field) = (u16)((u32)(lo) | ((u32)(hi) << 8)))\n"
              "#define PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3) (*(u32 *)&(f0) = (u32)(u8)(v0) | ((u32)(u8)(v1) << 8) | ((u32)(u8)(v2) << 16) | ((u32)(u8)(v3) << 24))\n"
              "#define PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3) (*(u32 *)&(h0) = (u32)(u16)(v0) | ((u32)(u8)(v2) << 16) | ((u32)(u8)(v3) << 24))\n"
              "#define PS1_SET_HALF_PAIR_WORD(lo_field, hi_field, word) (*(u32 *)&(lo_field) = (u32)(word))\n"
              "#define STG_SET_BYTE_PAIR_HALF(lo_field, hi_field, half) (*(u16 *)&(lo_field) = (u16)(half))\n"
              "#define STG_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2) (*(u32 *)&(b0) = (u32)(u8)(v0) | ((u32)(u8)(v1) << 8) | ((u32)(u16)(v2) << 16))\n"
              "#define PS1_GET_BYTE_PAIR_HALF(lo, hi) (*(u16 *)&(lo))\n"
              "#define STG_GET_BYTE_PAIR_HALF(lo, hi) (*(u16 *)&(lo))\n"
              "#define PS1_GET_HALF_PAIR_WORD(lo, hi) (*(u32 *)&(lo))\n"
              "#define PS1_RESIDUE(lv) ((void)0)\n")


def macro_src(body, head="void f(Sx *r, s32 a)"):
    return formlint.Source(f"{TYPES}{STG_MACROS}{head} {{\n{body}\n}}\n", "f")


# the sites of the m7-st19tail1 report (branch lane4: st08 walkers_and_painter.c): the original stores the pair twice
TWICE = "    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);\n    r->v = 0;\n    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);"


def test_reread_macro_lvalues_were_a_false_positive(monkeypatch):
    """The finding the fix removes: with the macros unknown, the fields of a pair written twice look like two reads."""
    monkeypatch.setattr(formlint, "LVALUE_MACRO_RE", re.compile(r"(?!)"))
    assert sorted(descs(formlint.rereads(macro_src(TWICE)))) == ["reread `r->f64` x2 cached in a new local of the field's own type",
                                                                 "reread `r->f66` x2 cached in a new local of the field's own type"]


@pytest.mark.parametrize("body", [
    TWICE,
    "    STG_SET_BYTE_PAIR(r->b0, r->b1, 1, 2);\n    STG_SET_BYTE_PAIR(r->b0, r->b1, 3, 4);",
    "    STG_SET_SCALEZ_COLOUR(r->next, 1, 2);\n    STG_SET_SCALEZ_COLOUR(r->next, 3, 4);",
    "    STG_SET_HALF_PAIR(r->next->x, r->next->y, 0, 0);",                   # the base in the two field arguments: one store, nothing to cache
])
def test_reread_macro_lvalues_are_no_reads(body):
    assert formlint.rereads(macro_src(body)) == []


def test_reread_macro_lvalue_is_a_store_between_reads():
    body = "    s32 x;\n    x = r->f64;\n    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);\n    x += r->f64;"
    assert formlint.rereads(macro_src(body)) == []


# include/ps1ops.h's names (m7-d16main1): the same lvalue arguments, outside the stage overlays
PS1_TWICE = "    PS1_SET_BYTE_PAIR(r->b0, r->b1, 0, 0);\n    r->v = 0;\n    PS1_SET_BYTE_PAIR(r->b0, r->b1, 0, 0);"


def test_reread_ps1_macro_lvalues_were_a_false_positive(monkeypatch):
    monkeypatch.setattr(formlint, "LVALUE_MACRO_RE", re.compile(r"(?!)"))
    assert sorted(descs(formlint.rereads(macro_src(PS1_TWICE)))) == ["reread `r->b0` x2 cached in a new local of the field's own type",
                                                                     "reread `r->b1` x2 cached in a new local of the field's own type"]


@pytest.mark.parametrize("body", [
    PS1_TWICE,
    "    PS1_SET_HALF_PAIR(r->f64, r->f66, 0, 0);\n    r->v = 0;\n    PS1_SET_HALF_PAIR(r->f64, r->f66, 0, 0);",
    "    PS1_SET_HALF_PAIR(r->next->x, r->next->y, 0, 0);",
])
def test_reread_ps1_macro_lvalues_are_no_reads(body):
    assert formlint.rereads(macro_src(body)) == []


def test_reread_ps1_macro_lvalue_is_a_store_between_reads():
    body = "    s32 x;\n    x = r->b0;\n    PS1_SET_BYTE_PAIR(r->b0, r->b1, 0, 0);\n    x += r->b0;"
    assert formlint.rereads(macro_src(body)) == []


# the four-field and computed-pair macros (m7-d16macros1): every field argument is a store, the value argument a read
NEW_TWICE = [
    "    PS1_SET_BYTE_QUAD(r->q0, r->q1, r->q2, r->q3, 0, 0, 0, 0);\n    r->v = 0;\n    PS1_SET_BYTE_QUAD(r->q0, r->q1, r->q2, r->q3, 1, 0, 0, 0);",
    "    PS1_SET_HALF_BYTE_BYTE(r->f64, r->g2, r->g3, 0, 0, 0);\n    r->v = 0;\n    PS1_SET_HALF_BYTE_BYTE(r->f64, r->g2, r->g3, 1, 0, 0);",
    "    STG_SET_BYTE_BYTE_HALF(r->b0, r->b1, r->f66, 0, 0, 0);\n    r->v = 0;\n    STG_SET_BYTE_BYTE_HALF(r->b0, r->b1, r->f66, 1, 0, 0);",
    "    PS1_SET_HALF_PAIR_WORD(r->f64, r->f66, a);\n    r->v = 0;\n    PS1_SET_HALF_PAIR_WORD(r->f64, r->f66, a + 1);",
    "    STG_SET_BYTE_PAIR_HALF(r->b0, r->b1, a);\n    r->v = 0;\n    STG_SET_BYTE_PAIR_HALF(r->b0, r->b1, a);",
]


@pytest.mark.parametrize("body", NEW_TWICE)
def test_reread_new_macro_lvalues_were_a_false_positive(monkeypatch, body):
    monkeypatch.setattr(formlint, "LVALUE_MACRO_RE", re.compile(r"(?!)"))
    assert formlint.rereads(macro_src(body, head="void f(Qx *r, s32 a)")) != []


@pytest.mark.parametrize("body", NEW_TWICE)
def test_reread_new_macro_lvalues_are_no_reads(body):
    assert formlint.rereads(macro_src(body, head="void f(Qx *r, s32 a)")) == []


def test_reread_computed_pair_value_is_a_read():
    body = "    s32 x;\n    x = r->v;\n    PS1_SET_HALF_PAIR_WORD(r->f64, r->f66, r->v);"
    assert descs(formlint.rereads(macro_src(body, head="void f(Qx *r, s32 a)"))) == [
        "reread `r->v` x2 cached in a new local of the field's own type"]


@pytest.mark.parametrize("call", [
    "STG_SET_HALF_PAIR((r->f64), (r->f66), 0, 0);",
    "STG_SET_HALF_PAIR( ( r->f64 ) , ((r->f66)), 0, 0);",
])
def test_reread_parenthesized_macro_lvalue_is_a_store_between_reads(call):
    assert formlint.rereads(macro_src(f"    s32 x;\n    x = r->f64;\n    {call}\n    x += r->f64;")) == []


def test_reread_parenthesized_macro_lvalues_are_no_reads():
    assert formlint.rereads(macro_src("    STG_SET_HALF_PAIR((r->f64), (r->f66), 0, 0);\n    STG_SET_HALF_PAIR((r->f64), (r->f66), 0, 0);")) == []


@pytest.mark.parametrize("field", ["f15C", "f15E"])
@pytest.mark.parametrize("arg", ["r", "(r)", "((Sx *)r)"])
def test_reread_scale_macro_is_a_store_between_reads(field, arg):
    assert formlint.rereads(macro_src(f"    s32 x;\n    x = r->{field};\n    STG_SET_SCALEZ_COLOUR({arg}, 1, 2);\n    x += r->{field};")) == []


def test_reread_of_a_scale_field_beside_the_macro_is_still_reported():
    body = "    s32 x;\n    x = r->f15C;\n    x += r->f15C;\n    STG_SET_SCALEZ_COLOUR(r, 1, 2);"
    assert descs(formlint.rereads(macro_src(body))) == ["reread `r->f15C` x2 cached in a new local of the field's own type"]


def test_reread_next_to_a_macro_is_still_reported():
    for body in ("    s32 x;\n    x = r->v;\n    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);\n    x += r->v;",        # across it
                 "    s32 x;\n    x = r->v;\n    x += r->v;\n    STG_SET_SCALEZ_COLOUR(r, 1, 2);",                 # beside it
                 "    s32 x;\n    x = r->v;\n    STG_SET_SCALEZ_COLOUR(r, 1, 2);\n    x += r->v;",                    # across the scale macro: not one of its fields
                 "    STG_SET_HALF_PAIR(r->f64, r->f66, r->v, r->v);"):                                               # a value argument is a read
        assert descs(formlint.rereads(macro_src(body))) == ["reread `r->v` x2 cached in a new local of the field's own type"]


def test_reread_in_else_body_has_no_insertion_point():
    body = "    s32 x;\n    if (a) {\n        x = 1;\n    } else\n        x = c->v + c->v;"
    v = formlint.rereads(src_of(body, head="void f(s32 a, Cx *c)"))
    assert len(v) == 1 and v[0].edits is None


def test_reread_after_a_case_label_assigns_after_the_label():
    body = "    s32 x;\n    switch (a) {\n    case 1:\n        x = c->v;\n        x += c->v;\n        break;\n    }"
    s = src_of(body, head="void f(s32 a, Cx *c)")
    v = formlint.rereads(s)
    assert "case 1:\n        _fl0 = c->v; x = _fl0;" in formlint.apply_edits(s.text, v[0].edits)


# --- comments ------------------------------------------------------------------------------------------------

def test_comment_within_two_lines_counts_but_a_layout_tag_does_not():
    s = src_of("    s32 a1;\n    /* why */\n    s32 b1;\n    s32 c1;\n    s32 d1;\n    s32 e1;\n    s32 f1;"
               "\n    s32 g1 = 0; /* PS1-layout */")
    line = lambda name: s.line_of(s.text.index(f"s32 {name}"))  # noqa: E731
    assert s.comment_near([line("a1")]) and s.comment_near([line("b1")]) and s.comment_near([line("c1")])
    assert not s.comment_near([line("d1")]) and not s.comment_near([line("f1")])
    assert not s.comment_near([line("g1")])


# --- the tool on synthetic functions ---------------------------------------------------------------------------

def make_root(tmp_path, text, name="syn", expected_text=None):
    """A project root with the real tools, headers and compilers linked in, one main-unit source `src/main/<name>.c` and the
    expected object compiled from `expected_text` (default: the same text, so every function matches by construction)."""
    root = tmp_path / "root"
    root.mkdir()
    for n in ("bin", "include", "tools", ".venv", "diff_settings.py"):
        (root / n).symlink_to(ROOT / n)
    for d in ("src/main", "expected/us/main", "build/us/main"):
        (root / d).mkdir(parents=True)
    src = root / f"src/main/{name}.c"
    src.write_text(text)
    comp = m2ctx.unit_compiler(f"main/{name}", source=f"src/main/{name}.c")
    if expected_text is not None:
        alt = tmp_path / f"{name}-expected.c"
        alt.write_text(expected_text)
        gprobe.compile_c(root, alt, comp, comp["g"], root / f"expected/us/main/{name}.c.o",
                         ("-DNON_MATCHING",) if "NON_MATCHING" in expected_text else ())
    else:
        gprobe.compile_c(root, f"src/main/{name}.c", comp, comp["g"], root / f"expected/us/main/{name}.c.o",
                         ("-DNON_MATCHING",) if "NON_MATCHING" in text else ())
    (root / "build.ninja").write_text("rule cc\n  command = true\n  generator = 1\n"
                                      f"build expected/us/main/{name}.c.o: phony\n")
    (root / "objdiff.json").write_text(json.dumps({"units": [{
        "name": f"main/{name}", "base_path": f"build/us/main/{name}.c.o", "target_path": f"expected/us/main/{name}.c.o",
        "metadata": {"source_path": f"src/main/{name}.c"}}]}))
    return root


SYN = TYPES + """
s32 needed_u8(s32 a) {
    u8 x = a;
    return x + 1;
}

s32 plain_s16(s16 *p) {
    s16 h = *p;
    return h;
}

s32 needed_mask(s32 a) {
    s32 x = a & 0xFF;
    return x;
}

void plain_mask(u8 *p, s32 a) {
    *p = a & 0xFF;
}

s32 commented(s32 a) {
    /* the mask keeps the byte */
    s32 x = a & 0xFF;
    return x;
}
"""


def run(root, capsys, *args):
    rc = formlint.main(list(args), root=root)
    out = capsys.readouterr()
    return rc, out.out, out.err


def test_range_summary_includes_zero_baseline_skips(tmp_path, capsys):
    """Pin the visible shared baseline note, including its comma separator."""
    def git(*args):
        return subprocess.run(["git", *args], cwd=tmp_path, check=True,
                              capture_output=True, text=True).stdout.strip()

    git("init", "-q")
    (tmp_path / "objdiff.json").write_text('{"units": []}\n')
    (tmp_path / "config/lint_baseline").mkdir(parents=True)
    git("add", "objdiff.json")
    git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    base = git("rev-parse", "HEAD")
    rc, out, err = run(tmp_path, capsys, "--range", base, base)
    assert rc == 0, out + err
    assert out == "formlint: 0 functions in the range: clean, 0 baseline finding(s) skipped\n"
    assert not err


@pytest.fixture(scope="module")
def syn_root(tmp_path_factory):
    return make_root(tmp_path_factory.mktemp("formlint"), SYN)


@needs_pipeline
def test_needed_narrow_local_without_a_comment_is_a_finding(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "needed_u8")
    assert rc == 1
    assert "NEEDED" in out and "local `x`: u8 -> s32" in out and "comment: NO" in out and "PLAIN" not in out.split("\n", 1)[1]
    assert "size 12 -> 8 B" in out


@needs_pipeline
def test_plain_matching_narrow_local_is_a_finding(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "plain_s16")
    assert rc == 1 and "PLAIN MATCHES" in out and "local `h`: s16 -> s32" in out


@needs_pipeline
def test_needed_mask_and_plain_mask(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "needed_mask")
    assert rc == 1 and "NEEDED" in out and "1 differing line" in out and "comment: NO" in out
    rc, out, _ = run(syn_root, capsys, "plain_mask")
    assert rc == 1 and "PLAIN MATCHES" in out and "mask `& 0xFF` removed" in out


@needs_pipeline
def test_commented_needed_site_is_clean(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "commented")
    assert rc == 0 and "NEEDED" in out and "comment: yes" in out


@needs_pipeline
def test_functional_function_is_skipped_with_a_note(tmp_path, capsys):
    root = make_root(tmp_path, TYPES + '#include "include_asm.h"\n#ifdef NON_MATCHING\nvoid fn(s16 *p) { s16 h = *p; *p = h; }\n'
                     '#else\nINCLUDE_ASM("asm/us/main/nonmatchings/syn", fn);\n#endif\n')
    rc, out, _ = run(root, capsys, "fn")
    assert rc == 0 and "FUNCTIONAL" in out and "skipped" in out


@needs_pipeline
@pytest.mark.parametrize("cls", ["D16", "scalar-extern", "style"])
def test_an_excluded_or_unknown_fakematch_marker_is_an_error(tmp_path, capsys, cls):
    root = make_root(tmp_path, TYPES + f'/* FAKEMATCH({cls}): test (refused 2026-11-04) */\nvoid fn(s16 *p) {{ s16 h = *p; *p = h; }}\n')
    rc, out, _ = run(root, capsys, "fn")
    assert rc != 0 and "FAKEMATCH marker" in out and cls in out


@needs_pipeline
def test_an_allowed_fakematch_marker_is_linted_as_plain_c(tmp_path):
    root = make_root(tmp_path, TYPES + '/* FAKEMATCH(D7): test (refused 2026-11-02) */\nvoid fn(s16 *p) { s16 h = *p; *p = h; }\n')
    unit = formlint.unit_for(root, "fn", None)
    job = formlint.prepare_job(root, unit, "fn")
    assert job.fakematch == ["D7"] and not job.error and job.variants


@needs_pipeline
@pytest.mark.parametrize(("cls", "body"), [
    ("F1", "do { ++*p; } while (0);"),
    ("D12", "if (*p) { ++*p; } else { ++*p; }"),
])
def test_f1_and_f2_require_their_marker(tmp_path, cls, body):
    plain = f"void fn(s16 *p) {{ {body} }}\n"
    root = make_root(tmp_path, TYPES + plain)
    unit = formlint.unit_for(root, "fn", None)
    job = formlint.prepare_job(root, unit, "fn")
    assert job.error and f"[{cls}]" in job.note
    source = root / unit["source"]
    source.write_text(TYPES + f"/* FAKEMATCH({cls}, edited body): device (2026-11-18) */\n" + plain)
    job = formlint.prepare_job(root, unit, "fn")
    assert not job.error and job.fakematch == [cls]


@needs_pipeline
def test_json_output(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "needed_u8", "--json")
    data = json.loads(out)
    assert rc == 1 and data["status"] == 1
    item = data["functions"][0]["variants"][0]
    assert item["result"] == "needed" and item["kind"] == "local" and item["comment"] is False and item["size"] == [12, 8]


@needs_pipeline
def test_list_compiles_nothing(syn_root, capsys):
    rc, out, _ = run(syn_root, capsys, "plain_mask", "--list")
    assert rc == 0 and "mask" in out and "PLAIN" not in out


@needs_pipeline
def test_baseline_that_does_not_match_is_an_error(tmp_path, capsys):
    root = make_root(tmp_path, TYPES + "s32 g(s32 a) { return a + 1; }\n", expected_text=TYPES + "s32 g(s32 a) { return a + 2; }\n")
    rc, out, _ = run(root, capsys, "g")
    assert rc == 2 and "the baseline does not match" in out


ALIAS_EXPECTED = TYPES + "extern u8 D_800B51B0[];\nextern u8 D_800B51B8[];\ns32 f(s32 a) {\n    s16 h = a;\n    D_800B51B8[0] = h;\n    return h;\n}\n"
ALIAS_SOURCE = ALIAS_EXPECTED.replace("D_800B51B8[0]", "D_800B51B0[8]")


def alias_root(tmp_path):
    """The swarm's wave-25 case: the original reaches the global through the alias symbol D_800B51B8, the C through D_800B51B0+8 (the bytes
    are identical, the relocations differ by name); the unit's linked ELF exists in the build tree but is out of date (a worker's own edit)."""
    root = make_root(tmp_path, ALIAS_SOURCE, expected_text=ALIAS_EXPECTED)
    empty = tmp_path / "empty.o"
    subprocess.run("echo | mipsel-linux-gnu-as -o " + str(empty) + " -", shell=True, check=True)
    elf = tmp_path / "current.elf"          # the private relink of `swarm.sh check`: the two symbols at their original addresses
    subprocess.run(["mipsel-linux-gnu-ld", "-e", "0", "--defsym", "D_800B51B0=0x800B51B0", "--defsym", "D_800B51B8=0x800B51B8",
                    "-o", str(elf), str(empty)], check=True)
    stale = root / "build/us/main.elf"
    shutil.copy(elf, stale)
    with open(root / "build.ninja", "a") as f:
        f.write("build build/us/main.elf: cc src/main/syn.c\n")
    import os
    os.utime(root / "src/main/syn.c", (stale.stat().st_mtime + 10,) * 2)     # the source is newer than the ELF: ninja has work to do
    return root, elf


@needs_pipeline
def test_a_stale_linked_elf_gives_a_by_name_baseline_error_that_says_so(tmp_path, capsys):
    root, _ = alias_root(tmp_path)
    rc, out, _ = run(root, capsys, "f")
    assert rc == 2 and "the baseline does not match" in out and "linked ELF is out of date" in out and "--elf" in out


# --- file-local typed views and the missing linked ELF (m7-formview1) ----------------------------------------------
# The reported case (three st00 functions, "the baseline does not match ... (2 differing lines)") was not the scratch
# compile losing a file-local view: the whole file is compiled, so its own typedefs and structs are there (the two
# controls below). The lint job had run `make expected` without `ninja`, so the unit had no linked ELF and the C's
# literal address was compared by name against the original's symbol.

VIEW_TYPEDEF = TYPES + """typedef s32 *WordView;
extern u8 D_800B51B0[];
s32 f(s32 i) {
    WordView v = (WordView)(D_800B51B0 + 8);
    v[i] = 5;
    return v[i + 1];
}
"""
VIEW_STRUCT = TYPES + """typedef struct { s32 f00; s16 f04; s16 f06; } LocalRec;
extern u8 D_800B51B0[];
s32 f(s32 i) {
    LocalRec *r = (LocalRec *)(D_800B51B0 + i * 8);
    r->f00 = 5;
    return r->f06;
}
"""


@needs_pipeline
@pytest.mark.parametrize("text", [VIEW_TYPEDEF, VIEW_STRUCT], ids=["typedef-pointer-view", "struct-view"])
def test_a_file_local_typed_view_compiles_in_the_scratch_as_in_the_build(tmp_path, capsys, text):
    """Controls (they pass before m7-formview1 too): the baseline matches with the file's own typedef or struct in use."""
    rc, out, _ = run(make_root(tmp_path, text), capsys, "f")
    assert rc in (0, 1) and "the baseline does not match" not in out and "variants" in out


@needs_pipeline
def test_a_file_local_view_with_a_really_different_baseline_is_still_an_error(tmp_path, capsys):
    root = make_root(tmp_path, VIEW_TYPEDEF, expected_text=VIEW_TYPEDEF.replace("v[i] = 5", "v[i] = 6"))
    rc, out, _ = run(root, capsys, "f")
    assert rc == 2 and "the baseline does not match" in out and "no linked ELF" in out   # no ELF here either: said, never a pass


# The shape of the st00 sites: the C stores into a record array at its literal address through a file-local record type; the
# original holds the same instructions, and the splitter's disassembly names the address by a symbol (`%hi(sym)` / `%lo(sym)`).
# The expected object is therefore assembled here (synthetic text, no game bytes), not compiled from C: C that indexes the
# symbol is other code (the assembler's `sw ..,sym(reg)` expansion adds `at,at,reg`, the literal's `at,reg,at`: the first two
# forms of this fixture, red in MJS 261209-164720-507f66 and 261209-194556-56cb49), which no linked ELF reconciles.
LITERAL_REC = "typedef struct { s32 node; s32 pad; } LocalIdxRec;\n"
LITERAL_SOURCE = TYPES + LITERAL_REC + ("#define IDX_BASE 0x800B51B8\n"
                                        "s32 f(s32 i) {\n    ((LocalIdxRec *)IDX_BASE)[i].node = 5;\n    return i;\n}\n")
LITERAL_EXPECTED_ASM = """.set noreorder
.set noat
.text
.globl f
.type f, @function
.ent f
f:
    addu $2, $4, $0
    sll $4, $2, 3
    addiu $3, $0, 5
    lui $1, %hi(D_800B51B8)
    addu $1, $4, $1
    sw $3, %lo(D_800B51B8)($1)
    jr $31
    nop
.end f
.size f, . - f
"""


def literal_root(tmp_path):
    """The st00 case in small: the original's store is disassembled with a symbol (`lui at,%hi(sym)` / `sw ..,%lo(sym)(at)`),
    the C stores through a file-local view at the literal address. The bytes are the same once linked; by name they differ."""
    root = make_root(tmp_path, LITERAL_SOURCE)
    comp = m2ctx.unit_compiler("main/syn", source="src/main/syn.c")
    asm = tmp_path / "syn-expected.s"
    asm.write_text(LITERAL_EXPECTED_ASM)
    subprocess.run([*configure.cc_stages(comp, comp["g"])[3], "-o", str(root / "expected/us/main/syn.c.o"), str(asm)],
                   check=True, cwd=root)
    empty = tmp_path / "empty.o"
    subprocess.run("echo | mipsel-linux-gnu-as -o " + str(empty) + " -", shell=True, check=True)
    elf = tmp_path / "current.elf"
    subprocess.run(["mipsel-linux-gnu-ld", "-e", "0", "--defsym", "D_800B51B8=0x800B51B8", "-o", str(elf), str(empty)], check=True)
    return root, elf


@needs_pipeline
def test_no_linked_elf_gives_a_by_name_baseline_error_that_says_so(tmp_path, capsys):
    root, _ = literal_root(tmp_path)
    rc, out, _ = run(root, capsys, "f")
    assert rc == 2 and "the baseline does not match" in out                # still a finding: never a silent pass
    assert "(2 differing lines)" in out                                    # the `lui` and the store, as in the st00 report
    assert "no linked ELF (`build/us/main.elf` is not built)" in out and "`ninja build/us/main.elf`" in out and "--elf" in out
    assert "out of date" not in out


@needs_pipeline
def test_the_literal_view_matches_once_the_unit_is_linked(tmp_path, capsys):
    root, elf = literal_root(tmp_path)
    rc, out, _ = run(root, capsys, "f", "--elf", str(elf))
    assert rc in (0, 1) and "the baseline does not match" not in out and "variants" in out
    shutil.copy(elf, root / "build/us/main.elf")                             # the shared link, current: no --elf needed
    with open(root / "build.ninja", "a") as f:
        f.write("build build/us/main.elf: phony\n")
    rc, out, _ = run(root, capsys, "f")
    assert rc in (0, 1) and "the baseline does not match" not in out and "variants" in out


def test_no_elf_hint_names_the_path_or_says_there_is_none(tmp_path):
    assert "`build/us/ovl/st00.elf` is not built" in formlint.no_elf_hint(tmp_path, tmp_path / "build/us/ovl/st00.elf")
    assert "`ninja build/us/ovl/st00.elf`" in formlint.no_elf_hint(tmp_path, tmp_path / "build/us/ovl/st00.elf")
    none = formlint.no_elf_hint(tmp_path, None)
    assert "there is none in the build tree" in none and "(`ninja` before formlint" in none


@needs_pipeline
def test_elf_option_compares_relocations_by_address_like_check(tmp_path, capsys):
    root, elf = alias_root(tmp_path)
    rc, out, _ = run(root, capsys, "f", "--elf", str(elf))
    assert rc in (0, 1) and "the baseline does not match" not in out and "variants" in out


@needs_pipeline
def test_elf_option_needs_an_existing_file_and_no_range(tmp_path, capsys):
    root, elf = alias_root(tmp_path)
    rc, _, err = run(root, capsys, "f", "--elf", str(tmp_path / "missing.elf"))
    assert rc == 2 and "no such file" in err
    rc, _, err = run(root, capsys, "--range", "HEAD", "--elf", str(elf))
    assert rc == 2 and "--elf" in err


@needs_pipeline
def test_reread_and_reread_with_a_call_between(tmp_path, capsys):
    text = TYPES + "typedef struct { s32 v; s32 w; } Cx;\n" \
        "s32 two(Cx *c) {\n    s32 x;\n    x = c->v;\n    return x + c->v;\n}\n"
    root = make_root(tmp_path, text)
    rc, out, _ = run(root, capsys, "two")
    assert rc == 1 and "reread `c->v` x2" in out and ("PLAIN MATCHES" in out or "NEEDED" in out)


@needs_pipeline
def test_range_lists_only_changed_matching_functions(tmp_path, capsys):
    base = TYPES + "s32 keep(s16 *p) {\n    s16 h = *p;\n    return h;\n}\n\ns32 other(s32 a) {\n    return a;\n}\n"
    root = make_root(tmp_path, base)
    git = lambda *a: subprocess.run(["git", *a], cwd=root, check=True, capture_output=True, text=True)  # noqa: E731
    git("init", "-q")
    git("config", "user.email", "t@example.com")
    git("config", "user.name", "t")
    git("add", "src")
    git("commit", "-q", "-m", "base")
    rev = git("rev-parse", "HEAD").stdout.strip()
    new = base.replace("return a;", "u8 x = a;\n    return x;")
    (root / "src/main/syn.c").write_text(new)
    comp = m2ctx.unit_compiler("main/syn", source="src/main/syn.c")
    gprobe.compile_c(root, "src/main/syn.c", comp, comp["g"], root / "expected/us/main/syn.c.o")
    rc, out, _ = run(root, capsys, "--range", rev, "--json")
    funcs = json.loads(out)["functions"]
    assert [f["function"] for f in funcs] == ["other"]
    assert rc == 1 and funcs[0]["variants"][0]["what"].startswith("local `x`: u8")


@needs_pipeline
def test_range_lists_a_promotion_whose_body_is_unchanged(tmp_path):
    body = "s32 keep(s16 *p) {\n    s16 h = *p;\n    return h;\n}\n"
    base = TYPES + '#include "include_asm.h"\n#ifdef NON_MATCHING\n' + body + '#else\nINCLUDE_ASM("asm/us/main/nonmatchings/syn", keep);\n#endif\n'
    root = make_root(tmp_path, base)
    git = lambda *a: subprocess.run(["git", *a], cwd=root, check=True, capture_output=True, text=True)  # noqa: E731
    git("init", "-q")
    git("config", "user.email", "t@example.com")
    git("config", "user.name", "t")
    git("add", "src")
    git("commit", "-q", "-m", "base")
    rev = git("rev-parse", "HEAD").stdout.strip()
    (root / "src/main/syn.c").write_text(TYPES + '#include "include_asm.h"\n/* FAKEMATCH(D7): test (refused 2026-11-02) */\n' + body)
    found, _ = formlint.functions_changed(root, rev, None)
    assert [f for _, f in found] == ["keep"]


@needs_pipeline
def test_range_a_function_moved_by_a_file_cut_is_not_new(tmp_path):
    keep = "s32 keep(s32 a) {\n    return a;\n}\n"
    moved = "s32 moved(s16 *p) {\n    s16 h = *p;\n    return h;\n}\n"
    root = make_root(tmp_path, TYPES + keep + moved)
    git = lambda *a: subprocess.run(["git", *a], cwd=root, check=True, capture_output=True, text=True)  # noqa: E731
    git("init", "-q")
    git("config", "user.email", "t@example.com")
    git("config", "user.name", "t")
    git("add", "src")
    git("commit", "-q", "-m", "base")
    rev = git("rev-parse", "HEAD").stdout.strip()
    (root / "src/main/syn.c").write_text(TYPES + keep)
    (root / "src/main/cut.c").write_text(TYPES + moved)
    git("add", "src")
    units = json.loads((root / "objdiff.json").read_text())
    units["units"].append({"name": "main/cut", "base_path": "build/us/main/cut.c.o", "target_path": "expected/us/main/cut.c.o",
                           "metadata": {"source_path": "src/main/cut.c"}})
    (root / "objdiff.json").write_text(json.dumps(units))
    assert formlint.functions_changed(root, rev, None)[0] == []
    (root / "src/main/cut.c").write_text(TYPES + moved.replace("return h;", "return h + 1;"))
    assert formlint.functions_changed(root, rev, None)[0] == [("src/main/cut.c", "moved")]


# --- real functions of the swarm commit d48e5653 (reviewers' hand measurements) ------------------------------------

REV = "d48e5653"
REAL_EXPECTED = ROOT / "expected/us/ovl/st00/src/ovl/st00"


def old_source(old, unit):
    """`src/ovl/st00/{old}.c` at REV under its renamed stem `unit` (m7-filenames1: the expected object and the asm/ folder take the
    new stem, the REV source the old one): its INCLUDE_ASM/RODATA folders `.../nonmatchings/{old}` read `.../nonmatchings/{unit}`."""
    src = subprocess.run(["git", "show", f"{REV}:src/ovl/st00/{old}.c"], cwd=ROOT, capture_output=True, text=True).stdout
    return src.replace(f'/nonmatchings/{old}"', f'/nonmatchings/{unit}"')


def real_root(tmp_path, old, unit):
    root = tmp_path / "real"
    root.mkdir()
    subprocess.run(f"git archive {REV} include src/ovl/st00 | tar -x -C {root}", shell=True, cwd=ROOT, check=True)
    (root / f"src/ovl/st00/{unit}.c").write_text(old_source(old, unit))
    (root / f"src/ovl/st00/{old}.c").unlink()
    for n in ("bin", "tools", ".venv", "diff_settings.py", "asm", "expected"):
        (root / n).symlink_to(ROOT / n)
    tgt = f"expected/us/ovl/st00/src/ovl/st00/{unit}.c.o"
    (root / "build.ninja").write_text(f"rule cc\n  command = true\n  generator = 1\nbuild {tgt}: phony\n")
    (root / "objdiff.json").write_text(json.dumps({"units": [{
        "name": f"st00/{unit}", "base_path": f"build/us/ovl/st00/src/ovl/st00/{unit}.c.o", "target_path": tgt,
        "metadata": {"source_path": f"src/ovl/st00/{unit}.c"}}]}))
    return root


def needs_real(old, unit):
    ok = ((REAL_EXPECTED / f"{unit}.c.o").is_file() and (ROOT / "asm").is_dir()
          and subprocess.run(["git", "cat-file", "-e", f"{REV}^{{commit}}"], cwd=ROOT, capture_output=True).returncode == 0)
    if not ok:
        return pytest.mark.skipif(True, reason=f"needs the expected objects, asm/ and git commit {REV}")
    # The old source splices asm/ files for the functions it had not converted yet. Once one of them is C, a fresh split
    # no longer writes its .s, and the old source cannot compile: the premise is gone, not formlint (m7-pyfix1).
    src = old_source(old, unit)
    gone = [f"{d}/{n}.s" for d, n in re.findall(r'INCLUDE_(?:ASM|RODATA)\("([^"]+)",\s*(\w+)\)', src)
            if not (ROOT / d / f"{n}.s").is_file()]
    return pytest.mark.skipif(bool(gone), reason=f"asm/ no longer holds what the {REV} source includes: {gone[:1]} "
                                                 f"({len(gone)} missing; the function is C now and a fresh split omits it)")


@needs_pipeline
@needs_real("text_80102C9C", "charging_actors")
def test_real_func_80104E64_s16_h_widens(tmp_path, capsys):
    rc, out, _ = run(real_root(tmp_path, "text_80102C9C", "charging_actors"), capsys, "func_80104E64")
    if "baseline" in out:
        pytest.skip("the expected object has moved on from the d48e5653 source: " + out.strip().splitlines()[0])
    assert rc == 1 and "PLAIN MATCHES" in out and "local `h`: s16 -> s32" in out        # r1a item 2


@needs_pipeline
@needs_real("text_801053B8", "leaping_actors")
def test_real_func_80106218_nx_widening_breaks(tmp_path, capsys):
    rc, out, _ = run(real_root(tmp_path, "text_801053B8", "leaping_actors"), capsys, "func_80106218")
    if "baseline" in out:
        pytest.skip("the expected object has moved on from the d48e5653 source: " + out.strip().splitlines()[0])
    assert rc == 1 and "NEEDED" in out and "local `nx`: s16 -> s32" in out and "8 differing lines" in out
    assert "size 212 -> 204 B" in out and "comment: NO" in out                          # r1a item 3


# --- review fixes (m7-formlint r1): data outside the function, returns behind a control-flow header or a label --------

RETURNS = TYPES + """
s32 if_return(s32 a) {
    if (a) return a & 0xFF;
    return 0;
}

s32 else_return(s32 a) {
    if (a == 1) return 3;
    else return a & 0xFF;
}

s32 case_return(s32 a) {
    switch (a) {
    case 1: return a & 0xFFFF;
    default: return a & 0xFFFF;
    }
}

s32 cast_if_else(s32 a) {
    if (a) return (u8)a;
    else return (s16)a;
}

s32 case_cast(s32 a) {
    switch (a) {
    case 1: return (u8)a;
    }
    return 0;
}

s32 inside_larger(s32 a) {
    if (a) return (a & 0xFF) + 1;
    return 0;
}

s32 if_return_commented(s32 a) {
    /* the byte */
    if (a) return a & 0xFF;
    return 0;
}

s32 conditional_case(s32 a, s32 b) {
    switch (a) {
    case 1 ? 2 : 3: return b & 0xFF;
    default: return 0;
    }
}

s32 conditional_case_cast(s32 a, s32 b) {
    switch (a) {
    case 0 ? 1 : 2: return (u8)b;
    default: return 0;
    }
}

s32 nested_conditional_case(s32 a, s32 b) {
    switch (a) {
    case 1 ? 0 ? 5 : 6 : 7: return b & 0xFF;
    default: return 0;
    }
}

s32 bracketed_conditional_case(s32 a, s32 b) {
    switch (a) {
    case (1 ? 2 : 3): return b & 0xFF;
    default: return 0;
    }
}

s32 char_case(s32 a, s32 b) {
    switch (a) {
    case ':': return b & 0xFF;
    default: return 0;
    }
}

s32 stacked_labels(s32 a, s32 b) {
    switch (a) {
    case 1: case 2 ? 3 : 4: default: return b & 0xFF;
    }
}

s32 unbraced_do(s32 a) {
    do return a & 0xFF; while (a);
}

s32 unbraced_do_cast(s32 a) {
    do return (u8)a; while (a);
}

s32 if_do(s32 a) {
    if (a) do return a & 0xFF; while (a);
    return 0;
}

s32 else_if_do(s32 a) {
    if (a == 1) return 3;
    else if (a == 2) return 4;
    else do return (s16)a; while (a);
}

s32 label_do(s32 a) {
    switch (a) {
    case 1 ? 2 : 3: do return a & 0xFF; while (a);
    }
    return 0;
}

s32 goto_label(s32 a) {
    if (a) goto out;
    return 0;
out: do return (u8)a; while (a);
}

s32 do_cond_return_larger(s32 a) {
    do return (a & 0xFF) + 1; while (a);
}
"""


@pytest.fixture(scope="module")
def returns_root(tmp_path_factory):
    return make_root(tmp_path_factory.mktemp("formlint-ret"), RETURNS, name="ret")


@needs_pipeline
@pytest.mark.parametrize("func", ["if_return", "else_return", "case_return", "cast_if_else", "case_cast",
                                  "conditional_case", "conditional_case_cast", "nested_conditional_case",
                                  "bracketed_conditional_case", "char_case", "stacked_labels", "unbraced_do",
                                  "unbraced_do_cast", "if_do", "else_if_do", "label_do", "goto_label"])
def test_whole_return_narrowing_behind_a_header_or_label_needs_a_comment(returns_root, capsys, func):
    rc, out, _ = run(returns_root, capsys, func)
    assert rc == 1, out
    assert "NEEDED " in out and "(expression)" not in out and "comment: NO" in out and "none required" not in out, out


@needs_pipeline
def test_return_narrowing_inside_a_larger_expression_stays_optional(returns_root, capsys):
    for func in ("inside_larger", "do_cond_return_larger"):
        rc, out, _ = run(returns_root, capsys, func)
        assert rc == 0 and "NEEDED (expression)" in out and "none required" in out, out


@needs_pipeline
def test_commented_return_behind_a_header_is_clean(returns_root, capsys):
    rc, out, _ = run(returns_root, capsys, "if_return_commented")
    assert rc == 0 and "NEEDED " in out and "comment: yes" in out, out


DATA = TYPES + """
#define STR(x) #x

s32 *static_init(void) {
    static s32 x = 511 & 0xFF;
    return &x;
}

const char *stringified(s32 a) {
    return STR(a & 0xFF);
}

s32 plain(u8 *p, s32 a) {
    *p = a & 0xFF;
    return 0;
}

s32 two_plain(u8 *p, u8 *q, s32 a) {
    *p = a & 0xFF;
    *q = (a >> 8) & 0xFF;
    return 0;
}
"""


@pytest.fixture(scope="module")
def data_root(tmp_path_factory):
    return make_root(tmp_path_factory.mktemp("formlint-data"), DATA, name="dat")


@needs_pipeline
@pytest.mark.parametrize("func", ["static_init", "stringified"])
def test_a_variant_that_changes_data_outside_the_function_is_never_a_plain_match(data_root, capsys, func):
    rc, out, _ = run(data_root, capsys, func)
    assert "PLAIN MATCHES" not in out.split("\n", 1)[1], out              # (the head line counts them: "0 PLAIN MATCHES")
    assert "NEEDED" in out and "data outside the function" in out, out
    assert rc == (1 if func == "static_init" else 0)                       # a mask inside a macro argument is an optional expression


@needs_pipeline
def test_a_variant_that_leaves_every_section_alone_is_still_a_plain_match(data_root, capsys):
    rc, out, _ = run(data_root, capsys, "plain")
    assert rc == 1 and "PLAIN MATCHES" in out, out


# --- variants that match alone but not together (m7-formlintfp1) -------------------------------------------

def test_edits_clash_only_for_overlapping_text():
    assert formlint.edits_clash([(5, 8, "x")], [(7, 9, "y")])
    assert formlint.edits_clash([(5, 8, "x")], [(6, 6, "y")])                      # an insertion inside a replaced range
    assert not formlint.edits_clash([(5, 8, "x")], [(8, 9, "y")])
    assert not formlint.edits_clash([(5, 5, "x")], [(5, 5, "y")])                  # two insertions at one point


def _combine_args(text, cands):
    return (None, None, None, "f", text, None, "n", cands, None, None, None, None, None)


def test_combine_drops_the_variants_that_fail_together(monkeypatch):
    """Each of three edits matches alone; `b` and `c` together change the code (the st1a func_80126914 shape)."""
    seen = []

    def fake_work(args):
        seen.append(args[4])
        return {"status": "match" if not ("B" in args[4] and "C" in args[4]) else "needed"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(2, 3, "B")]), (2, [(4, 5, "C")])]
    assert formlint._combine(_combine_args("0.2.4", cands)) == {0: True, 1: True, 2: False}
    assert seen[0] == "A.B.C"                                                      # all together first


def test_combine_a_clash_keeps_the_first_and_calls_the_other_an_alternative(monkeypatch):
    seen = []

    def fake_work(args):
        seen.append(args[4])
        return {"status": "match"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(0, 1, "a")]), (2, [(2, 3, "B")])]
    assert formlint._combine(_combine_args("0.2", cands)) == {0: True, 1: "alternative", 2: True}
    assert seen == ["A.B"]                                                         # the claimed set, compiled once


def test_combine_never_claims_a_set_it_did_not_compile(monkeypatch):
    """Review r2/r3 probes: `A/a`, `B/b` with `a.b` failing, and a component that is not a clique (`a` over A+B, `b` over B+C,
    `e` beside D). Whatever is claimed True must be exactly a set whose compile matched."""
    compiled = {}

    def fake_work(args):
        text = args[4]
        res = {"status": "needed" if text in ("a.2.C.e", "a.b") else "match"}
        compiled[text] = res["status"]
        return res
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(2, 3, "B")]), (2, [(4, 5, "C")]), (3, [(6, 7, "D")]),
             (4, [(0, 3, "a.2")]), (5, [(2, 5, "b.4")]), (6, [(6, 7, "e")])]
    verdict = formlint._combine(_combine_args("0.2.4.6", cands))
    claimed = formlint.apply_edits("0.2.4.6", [e for i, ed in cands if verdict[i] is True for e in ed])
    assert compiled[claimed] == "match"                                            # the claimed set was compiled as a whole
    assert [i for i in verdict if verdict[i] is True] == [0, 1, 2, 3]
    assert verdict[4] == verdict[5] == verdict[6] == "alternative"


def test_combine_claims_only_the_set_its_last_addition_compiled(monkeypatch):
    """`A.B.C.D` fails as a whole; each addition is then compiled with the whole set so far, and the claim (A, B, C) is the
    last set that matched: `A.B.C.6` was compiled."""
    seen = []

    def fake_work(args):
        seen.append(args[4])
        return {"status": "needed" if args[4] == "A.B.C.D" else "match"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(2, 3, "B")]), (2, [(4, 5, "C")]), (3, [(6, 7, "D")])]
    verdict = formlint._combine(_combine_args("0.2.4.6", cands))
    assert seen == ["A.B.C.D", "A.2.4.6", "A.B.4.6", "A.B.C.6", "A.B.C.D"]
    assert verdict == {0: True, 1: True, 2: True, 3: False}


def test_render_names_an_alternative_variant():
    s = src_of("    s32 x;\n    x = a;\n    return x;")
    v = formlint.Variant("mask", "mask `& 0xFF` removed", s.text.index("x = a"), [(0, 0, "")], True)
    job = formlint.Job.__new__(formlint.Job)
    job.func, job.unit, job.note, job.src, job.variants = "f", {"name": "u", "source": "u.c"}, None, s, [v]
    job.results = [(v, {"status": "alternative"})]
    lines, bad = formlint.render(job, False)
    assert bad == 0 and "ALTERNATIVE" in lines[1] and "0 PLAIN MATCHES" in lines[0]


def test_combine_keeps_a_compile_error_as_an_error(monkeypatch):
    def fake_work(args):
        return {"status": "error", "message": "compile failed"} if "B" in args[4] else {"status": "match"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(2, 3, "B")])]
    assert formlint._combine(_combine_args("0.2", cands)) == {None: {"status": "error", "message": "compile failed"}, 0: True,
                                                              1: {"status": "error", "message": "compile failed"}}


def test_combine_keeps_an_error_found_only_in_a_combined_compile(monkeypatch):
    """Review r3 P2 probe: `a.2.4.e` fails to compile; no alternative enumeration may skip it (a and e are alternatives here)."""
    def fake_work(args):
        return {"status": "error", "message": "compile failed"} if args[4] == "A.2.C.e" else {"status": "match"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(4, 5, "C")]), (2, [(6, 7, "e")])]
    verdict = formlint._combine(_combine_args("0.2.4.6", cands))
    assert verdict == {None: {"status": "error", "message": "compile failed"}, 0: True, 1: True,
                       2: {"status": "error", "message": "compile failed"}}


def test_combine_keeps_the_error_of_the_whole_set_whatever_the_greedy_pass_finds(monkeypatch):
    """Review r4 probe: three disjoint candidates; `A.B.C` fails to compile, `A.B.4` changes the code, the rest match. The
    greedy pass never compiles `A.B.C` again, so the first error is kept on its own under `None`."""
    seen = []

    def fake_work(args):
        seen.append(args[4])
        text = args[4]
        if text == "A.B.C":
            return {"status": "error", "message": "compile failed"}
        return {"status": "needed" if text == "A.B.4" else "match"}
    monkeypatch.setattr(formlint, "_work", fake_work)
    cands = [(0, [(0, 1, "A")]), (1, [(2, 3, "B")]), (2, [(4, 5, "C")])]
    verdict = formlint._combine(_combine_args("0.2.4", cands))
    assert seen == ["A.B.C", "A.2.4", "A.B.4", "A.2.C"]
    assert verdict == {None: {"status": "error", "message": "compile failed"}, 0: True, 1: False, 2: True}


@needs_pipeline
def test_an_error_of_the_whole_set_probe_is_exit_2_even_when_the_greedy_pass_matches(monkeypatch, data_root, capsys):
    """The reviewer's A/B/C shape through `run_jobs`: the verdict has a whole-set error and only True/False entries."""
    real = formlint._combine

    def fake_combine(args):
        verdict = real(args)
        verdict[None] = {"status": "error", "message": "whole set failed"}
        return verdict
    fake_combine.__module__, fake_combine.__qualname__, fake_combine.__name__ = "formlint", "_combine", "_combine"
    monkeypatch.setattr(formlint, "_combine", fake_combine)
    rc, out, _ = run(data_root, capsys, "two_plain")
    assert rc == 2 and "whole set failed" in out and "NOT TESTED" in out, out


@needs_pipeline
def test_a_combined_compile_error_is_not_tested_and_exit_2(monkeypatch, data_root, capsys):
    """The `error` result of a combined compile reaches the report as NOT TESTED and the exit status as 2, never ALONE ONLY."""
    real = formlint._work

    def fake_work(args):
        if args[6].startswith("c"):                                                # the combine phase's probes are named c<n>_<k>
            return {"status": "error", "message": "compile failed"}
        return real(args)
    fake_work.__module__, fake_work.__qualname__, fake_work.__name__ = "formlint", "_work", "_work"   # (the pool pickles it by name)
    monkeypatch.setattr(formlint, "_work", fake_work)
    rc, out, _ = run(data_root, capsys, "two_plain")
    assert rc == 2 and "NOT TESTED" in out and "compile failed" in out and "ALONE ONLY" not in out, out


def test_render_names_a_variant_that_matches_alone_only():
    s = src_of("    s32 x;\n    x = a;\n    return x;")
    v = formlint.Variant("mask", "mask `& 0xFF` removed", s.text.index("x = a"), [(0, 0, "")], True)
    job = formlint.Job.__new__(formlint.Job)
    job.func, job.unit, job.note, job.src, job.variants = "f", {"name": "u", "source": "u.c"}, None, s, [v]
    job.results = [(v, {"status": "alone"})]
    lines, bad = formlint.render(job, False)
    assert bad == 0 and "ALONE ONLY" in lines[1] and "0 PLAIN MATCHES" in lines[0]


# the byte-pair read (ruling 2026-11-10, question 31): its fields are never cached (the PS1 form loads through the first one's address)
GET_TWICE = "    s32 x;\n    x = STG_GET_BYTE_PAIR_HALF(r->b0, r->b1) & 0x1F;\n    x += PS1_GET_BYTE_PAIR_HALF(r->b0, r->b1) & 0x3F;\n    r->v = x;"


def test_reread_pair_read_fields_were_a_false_positive(monkeypatch):
    monkeypatch.setattr(formlint, "LVALUE_MACRO_RE", re.compile(r"(?!)"))
    assert formlint.rereads(macro_src(GET_TWICE)) != []


def test_reread_pair_read_fields_are_not_cached():
    assert formlint.rereads(macro_src(GET_TWICE)) == []


def test_reread_pair_read_leaves_plain_reads_of_the_same_field():
    body = "    s32 x;\n    x = r->b0;\n    x += STG_GET_BYTE_PAIR_HALF(r->b0, r->b1);\n    x += r->b0;\n    r->v = x;"
    assert descs(formlint.rereads(macro_src(body))) == ["reread `r->b0` x2 cached in a new local of the field's own type"]


# the ps1-split macros (user 2026-11-19): st0d Stg_draw_slot_single's p.w, named in PS1_RESIDUE and in a split read, is not a reread to cache
SPLIT_TWICE = "    u32 x;\n    PS1_RESIDUE(r->b1);\n    x = PS1_GET_HALF_PAIR_WORD(r->b0, r->b1);\n    x += PS1_GET_HALF_PAIR_WORD(r->b0, r->b1);\n    r->v = x;"


def test_reread_split_macro_arguments_are_not_cached():
    assert formlint.rereads(macro_src(SPLIT_TWICE)) == []


# main Hud_draw_sprite (m7-mainpromo6 r1 review P2): spr->v read once on its own and named once in the byte/byte/half word read; the
# macro's PS1 branch reads the word at &spr->u, so caching spr->v in a local would put a local where the macro takes a field
SPLIT_WORD3 = ("    u32 u, v, w;\n    u = r->b0;\n    v = r->b1;\n    w = PS1_GET_BYTE_BYTE_HALF_WORD(r->b0, r->b1, r->h2);\n"
               "    PS1_SET_BYTE_BYTE_HALF_WORD(r->c0, r->c1, r->k2, w);\n    a = PS1_GET_HALF_BYTE_BYTE_WORD(r->h2, r->b2, r->b3) + r->b2;\n"
               "    r->v = u + v + a;")
# a field read on both sides of a byte-quad word store: the store writes it, so the two reads are not one value to cache
SPLIT_QUAD = "    a = r->b0;\n    PS1_SET_BYTE_QUAD_WORD(r->b0, r->b1, r->b2, r->b3, 0);\n    r->v = a + r->b0;"
NEW_WORD_MACROS = ("PS1_GET_HALF_BYTE_BYTE_WORD", "PS1_GET_BYTE_BYTE_HALF_WORD", "PS1_SET_BYTE_QUAD_WORD", "PS1_SET_BYTE_BYTE_HALF_WORD")


def test_reread_word_split_macro_arguments_are_not_cached():
    assert formlint.rereads(macro_src(SPLIT_WORD3)) == []
    assert formlint.rereads(macro_src(SPLIT_QUAD)) == []


def test_reread_word_split_macros_were_a_false_positive(monkeypatch):
    """The findings the m7-mainpromo6fix r1 entries remove: with those four macros unknown, their field arguments look like rereads."""
    known = {k: v for k, v in formlint.LVALUE_MACROS.items() if k not in NEW_WORD_MACROS}
    monkeypatch.setattr(formlint, "LVALUE_MACROS", known)
    monkeypatch.setattr(formlint, "LVALUE_MACRO_RE", re.compile(r"\b(" + "|".join(known) + r")\s*\("))
    assert sorted(descs(formlint.rereads(macro_src(SPLIT_WORD3)))) == [
        "reread `r->b0` x2 cached in a new local of the field's own type", "reread `r->b1` x2 cached in a new local of the field's own type",
        "reread `r->b2` x2 cached in a new local of the field's own type", "reread `r->h2` x2 cached in a new local of the field's own type"]
    assert descs(formlint.rereads(macro_src(SPLIT_QUAD))) == ["reread `r->b0` x3 cached in a new local of the field's own type"]


def test_camera_probe_marks_only_destinations_as_stored_lvalues():
    src = macro_src("PS1_SET_CAMERA_PROBE(r->f64, r->f66, r->v, r->f04, a, 0);")
    args = formlint.lvalue_arguments(src)
    assert [(src.lit[a:b], stored) for a, b, stored in args] == [
        ("r->f64", True), ("r->f66", True), ("r->v", True)]


# --- dual entries: PS1_ENTRY_ALIAS ([M42]) ---------------------------------------------------------------------------------------

def test_an_entry_alias_line_after_the_function_changes_no_variant():
    """The host's variants are the same with and without the alias line after it; the line itself is never edited."""
    body = "    s16 h;\n    h = a;"
    plain = src_of(body)
    with_alias = formlint.Source(plain.text + "\nPS1_ENTRY_ALIAS(f_tail, f, 8, 12, STOP);\n", "f")
    v = formlint.narrow_locals(with_alias, True)
    assert descs(v) == descs(formlint.narrow_locals(plain, True)) == ["local `h`: s16 -> s32"]
    assert formlint.apply_edits(with_alias.text, v[0].edits).endswith("PS1_ENTRY_ALIAS(f_tail, f, 8, 12, STOP);\n")
