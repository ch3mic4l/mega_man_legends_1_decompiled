"""The rename-only proof's regression matrix (m7-checkhard2, retro 2026-11-20 proposal 1): every bad input the renamefm1 reviews (r1,
fix1-fix8) cited, each its own case, plus paired valid and invalid cases for macro-expanded members, macro-produced names, unrelated macro
edits and member versus non-member renames. Each case runs through the real entry point (`tools/fakematch.py --check --range HEAD~1` on a
throwaway repo: a promoted func_A, then one commit changing include/rec.h and the body). A case whose header carries a mode arm runs twice:
the arm under `#ifndef VERSION_PC` (only the PS1 preprocessor sees it, the PC one a neutral definition) and under `#ifdef VERSION_PC` (the
PC build's preprocessor sees it). A review case not re-expressed here keeps its own test in tests/test_fakematch.py (named in CITED below,
and the test there must still exist). Synthetic C only, no game data."""
import importlib.util
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def _load(name, rel):
    if name in sys.modules:
        return sys.modules[name]
    spec = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


tfm = _load("test_fakematch", "tests/test_fakematch.py")

PROOF, SYM = "Name the fields", "[sym] Name the fields"
VALID, INVALID = "valid", "invalid"


def rec(body, name="Rec"):
    return f"typedef struct {name} {{ {body} }} {name};\n"


USE = "int func_A(Rec *r, int i) { return %s; }\n"
SHARED = "typedef struct Shared { int %s; } Shared;\n"
SUSE = "int func_A(Shared *s) { return s->%s; }\n"
LOCAL = "int func_A(Shared *s) {\n    struct { int left; int right; } local = {1, 2};\n    return local.%s;\n}\n"
SELECT = "#define SELECT_A 1\ntypedef struct Shared {\n#if defined(%s)\n    int lead;\n#endif\n    int %s;\n} Shared;\n"
PICK = "#ifdef VERSION_PC\n#define SELECT(x) (x)\n#else\n#define SELECT(x) 0\n#endif\n" + SHARED
PICK_USE = "int func_A(Shared *s) { return s->%s + SELECT(%s); }\n"
CALLBACK = "typedef int Callback(int {0}, int n);\nextern int {0}(int);\n"
WRAP_REC = rec("int sub;", "Wrap")
SUB = lambda m: rec(m, "Sub")   # noqa: E731
# a PC-only arm the PC build selects through a builtin its flags define (m7-checkhard2 r1 P5)
OPT = "#if defined(VERSION_PC) && defined(%s)\n#define OTHER(s) ((s)->%s)\n#else\n#define OTHER(s) 0\n#endif\n"

# a callee a macro produces: `A()` expands to DROP, which then takes the trailing `(r->f10)` (m7-checkhard2fix r1 P2)
ALIAS_CALLEE = ("#define DROP(x) 0\n#define TWICE(x) ((x) + (x))\n#define PICK_DROP() DROP\n#define PICK_TWICE() TWICE\n"
                "#define A PICK_DROP\n#define B PICK_TWICE\n")

# the same callees formed by `##` (m7-lintharden1, checkhard3 r1 P3): the pasted name is a macro only after the paste
ALIAS_PASTED = ALIAS_CALLEE.replace("PICK_DROP() DROP", "PICK_DROP() DR ## OP").replace("PICK_TWICE() TWICE", "PICK_TWICE() TWI ## CE")

# The six carried gaps (carried-findings.md, the swfix and t163 rows): the rename proof's three.
G1 = "fix8-P1"      # [sym] fallback: a macro-expanded member introduced at the new revision
G2 = "fix8-P2"      # equal occurrence counts hiding a macro-produced member name
G3 = "fix8-P3"      # an unrelated macro edit riding along with a member rename

# (id, review, category, validity, old header, new header, old body, new body, subject, reason substring or None, arm, gap)
# arm: (old arm, new arm, neutral) macro definitions at the top of the header, wrapped per mode; None: the header as written, one run.
# gap: the carried gap an invalid case belongs to, as (gap, modes) when only some modes accepted it before the fix (a PC-only arm the PS1-only
# checks never saw), else None. They were xfail (strict) in the matrix commit; m7-checkhard2's rename-proof fix flipped them.
CASES = [
    # --- member versus non-member renames --------------------------------------------------------------------------------------------
    ("member_leaf_rename", "control", "member", VALID, rec("int f10;"), rec("int count;"), USE % "r->f10", USE % "r->count", PROOF,
     None, None, None),
    ("member_pad_collapse", "ruling 8", "member", VALID, rec("char pad386[1];"), rec("char f386;"), USE % "r->pad386[0]",
     USE % "r->f386", PROOF, None, None, None),
    ("r1_p2_sym_default_name_through_index", "renamefm1 r1 P2", "member", VALID, SUB("int f10;") + rec("Sub sub[4];"),
     SUB("int count;") + rec("Sub sub[4];"), USE % "r->sub[i].f10", USE % "r->sub[i].count", SYM, None, None, None),
    ("fix_p1_indexed_offset_change", "renamefm1fix P1", "member", INVALID, SUB("int f10;") + rec("Sub sub[4];"),
     SUB("int count;") + rec("int lead; Sub sub[4];"), USE % "r->sub[i].f10", USE % "r->sub[i].count", PROOF,
     "not an identifier replacement", None, None),
    ("fix2_p1_flattened_name_collision", "renamefm1fix2 P1", "member", INVALID, WRAP_REC + SUB("int f10;") + rec("Wrap wrap; Sub sub;"),
     WRAP_REC + SUB("int count;") + rec("Wrap wrap; int lead; Sub sub;"), USE % "r->sub.f10", USE % "r->sub.count", PROOF,
     "not an identifier replacement", None, None),
    ("fix2_p2_two_renames_one_access", "renamefm1fix2 P2", "member", VALID, SUB("int f10;") + rec("Sub *f0;"),
     SUB("int count;") + rec("Sub *sub;"), USE % "r->f0[i].f10", USE % "r->sub[i].count", PROOF, None, None, None),
    ("fix3_p1_union_tail_padding", "renamefm1fix3 P1", "member", INVALID,
     "typedef union U { int word; char bytes[5]; } U;\n" + SUB("char f10;") + rec("char pad[5]; Sub sub;"),
     "typedef union U { int word; char bytes[5]; } U;\n" + SUB("char count;") + rec("U pad; Sub sub;"), USE % "r->sub.f10",
     USE % "r->sub.count", PROOF, None, None, None),
    ("fix3_p2_anonymous_struct_offset", "renamefm1fix3 P2", "member", INVALID,
     WRAP_REC + SUB("int f10;") + rec("Wrap extra; struct { Wrap wrap; Sub sub; };"),
     WRAP_REC + SUB("int count;") + rec("Wrap extra; struct { Wrap wrap; int lead; Sub sub; };"), USE % "r->sub.f10",
     USE % "r->sub.count", PROOF, "not an identifier replacement", None, None),
    ("fix5_p1_member_switch", "renamefm1fix5 P1", "member", INVALID, SHARED % "left", SHARED % "right", LOCAL % "left",
     LOCAL % "right", PROOF, "right is already a name in the old unit", None, None),
    ("fix5_p1_tag_rename_local", "renamefm1fix5 P1", "non-member", INVALID, "struct left { int v; };\n", "struct right { int v; };\n",
     "int func_A(int x) {\n    int left = x;\n    return left;\n}\n", "int func_A(int x) {\n    int right = x;\n    return right;\n}\n",
     PROOF, "a tag name, not a struct or union member declarator", None, None),
    ("fix5_p2_conditional_switch", "renamefm1fix5 P2", "non-member", INVALID, SELECT % ("SELECT_A", "left"),
     SELECT % ("SELECT_B", "right"), SUSE % "left", SUSE % "right", PROOF, "a #if directive", None, None),
    # renamefm1fix5 P3's shapes are proved per record since m7-renameproof1 (NP17F-Q1 option 1): `s` is a `Shared *` parameter.
    ("fix5_p3_independent_record_kept", "renamefm1fix5 P3", "member", VALID, SHARED % "f10" + rec("int f10;", "Wrap"),
     SHARED % "count" + rec("int f10;", "Wrap"), SUSE % "f10", SUSE % "count", PROOF, None, None, None),
    ("fix5_p3_independent_record_renamed", "renamefm1fix5 P3", "member", VALID, SHARED % "f10" + rec("int f10;", "Wrap"),
     SHARED % "count" + rec("int total;", "Wrap"), SUSE % "f10", SUSE % "count", PROOF, None, None, None),
    # ... but an access the proof cannot type stays refused while another record holds both names apart (it keeps the one-map reason).
    ("renameproof1_unresolved_access_ambiguous", "m7-renameproof1 item 4a", "member", INVALID,
     SHARED % "f10" + rec("int f10; int count;", "Wrap"), SHARED % "count" + rec("int f10; int count;", "Wrap"),
     "int func_A(void **s) { return ((Shared *)*s)->f10 + (*(Wrap **)s)->f10; }\n",
     "int func_A(void **s) { return ((Shared *)*s)->count + (*(Wrap **)s)->count; }\n", PROOF, "a partial rename", None, None),
    ("fix6_p1_erased_arg_mapped_name", "renamefm1fix6 P1", "macro-expanded", INVALID, PICK % "left", PICK % "right",
     PICK_USE % ("left", "left"), PICK_USE % ("right", "other"), PROOF, "the body is not the header rename applied", None, None),
    ("fix6_p1_erased_arg_unmapped_name", "renamefm1fix6 P1", "macro-expanded", INVALID, PICK % "left", PICK % "right",
     PICK_USE % ("left", "foo"), PICK_USE % ("right", "bar"), PROOF, "the body is not the header rename applied", None, None),
    ("fix6_p2_typedef_param_link_symbol", "renamefm1fix6 P2", "non-member", INVALID, CALLBACK.format("left"), CALLBACK.format("right"),
     "int func_A(int n) { return left(n); }\n", "int func_A(int n) { return right(n); }\n", PROOF, "a typedef name", None, None),
    ("fix6_p3_sym_member_insert", "renamefm1fix6 P3", "member", INVALID, rec("int f10;"), rec("int lead; int count;"),
     USE % "r->f10", USE % "r->count", SYM, "the [sym] default-name exception does not cover", None, None),
    ("fix7_p1_parenthesized_extern", "renamefm1fix7 P1", "non-member", INVALID, "typedef int Val;\n", "typedef int Lvl;\n",
     "int func_A(int x) {\n    extern int (Val)(int);\n    return (Val)(x);\n}\n",
     "int func_A(int x) {\n    extern int (Lvl)(int);\n    return (Lvl)(x);\n}\n", PROOF, "a typedef name", None, None),
    ("fix7_p2_sym_macro_member_moved", "renamefm1fix7 P2", "macro-expanded", INVALID,
     "#define GET(r, m) ((r)->m)\n" + rec("int f10;") + "int helper(int f10) { return f10; }\n",
     "#define GET(r, m) ((r)->m)\n" + rec("int lead; int count;") + "int helper(int f10) { return f10; }\n",
     "int func_A(Rec *r) { return GET(r, f10); }\n", "int func_A(Rec *r) { return GET(r, count); }\n", SYM,
     "the [sym] default-name exception does not cover", None, None),
    ("fix8_extern_object", "renamefm1fix8 (refused kinds)", "non-member", INVALID, "extern int left;\n", "extern int right;\n",
     "int func_A(int x) { return left + x; }\n", "int func_A(int x) { return right + x; }\n", PROOF, "an ordinary name", None, None),
    ("fix8_enum_constant", "renamefm1fix8 (refused kinds)", "non-member", INVALID, "enum { left };\n", "enum { right };\n",
     "int func_A(int x) { return left + x; }\n", "int func_A(int x) { return right + x; }\n", PROOF, "an ordinary name", None, None),
    ("fix8_macro_parameter", "renamefm1fix8 (refused kinds)", "non-member", INVALID, "#define GET(r, m) ((r)->m)\n" + SHARED % "left",
     "#define GET(r, n) ((r)->n)\n" + SHARED % "right", SUSE % "left", SUSE % "right", PROOF, "a macro parameter", None, None),

    # --- macro-expanded members (paired) ---------------------------------------------------------------------------------------------
    ("macro_arg_passed_through_once", "checkhard2 pair", "macro-expanded", VALID, rec("int f10;"), rec("int count;"),
     USE % "PASS(r->f10)", USE % "PASS(r->count)", PROOF, None,
     ("#define PASS(x) (x)\n", "#define PASS(x) (x)\n", "#define PASS(x) (x)\n"), None),
    ("macro_arg_dropped", "checkhard2 pair", "macro-expanded", INVALID, rec("int f10;"), rec("int count;"),
     USE % "r->f10 + DROP(r->f10)", USE % "r->count + DROP(r->count)", PROOF, "macro",
     ("#define DROP(x) 0\n", "#define DROP(x) 0\n", "#define DROP(x) (x)\n"), (G2, ("pc",))),
    ("macro_arg_doubled", "checkhard2 pair", "macro-expanded", INVALID, rec("int f10;"), rec("int count;"),
     USE % "TWICE(r->f10)", USE % "TWICE(r->count)", PROOF, "macro",
     ("#define TWICE(x) ((x) + (x))\n", "#define TWICE(x) ((x) + (x))\n", "#define TWICE(x) (x)\n"), (G2, ("pc",))),
    ("macro_args_balanced_drop_and_double", "checkhard2 pair (provenance, equal counts)", "macro-expanded", INVALID, rec("int f10;"),
     rec("int count;"), USE % "DROP(r->f10) + TWICE(r->f10)", USE % "DROP(r->count) + TWICE(r->count)", PROOF,
     "and its definition uses that parameter 0 times",
     ("#define DROP(x) 0\n#define TWICE(x) ((x) + (x))\n", "#define DROP(x) 0\n#define TWICE(x) ((x) + (x))\n",
      "#define DROP(x) (x)\n#define TWICE(x) (x)\n"), (G2, ("ps1", "pc"))),
    ("fix8_p1_sym_member_from_new_macro", "renamefm1fix8 P1", "macro-expanded", INVALID, rec("int count;"), rec("int count;"),
     "int func_A(Rec *r) { int f10 = 0; return PICK(f10); }\n", "int func_A(Rec *r) { int count = 0; return PICK(count); }\n", SYM,
     "the [sym] default-name exception does not cover", ("#define PICK(x) x\n", "#define PICK(x) r->x\n", "#define PICK(x) x\n"), G1),
    ("sym_local_rename_beside_a_macro", "checkhard2 pair (fix8 P1 control)", "macro-expanded", VALID, rec("int total;"),
     rec("int total;"), "int func_A(Rec *r) { int f10 = 0; return PICK(f10); }\n",
     "int func_A(Rec *r) { int count = 0; return PICK(count); }\n", SYM, None,
     ("#define PICK(x) x\n", "#define PICK(x) x\n", "#define PICK(x) x\n"), None),

    # --- macro-produced names (paired) -----------------------------------------------------------------------------------------------
    ("macro_declared_member", "checkhard2 pair (StgRec control)", "macro-produced", VALID,
     "#define FIELDS \\\n    int lead; \\\n    int left;\n" + "typedef struct Shared { FIELDS } Shared;\n",
     "#define FIELDS \\\n    int lead; \\\n    int right;\n" + "typedef struct Shared { FIELDS } Shared;\n", SUSE % "left",
     SUSE % "right", PROOF, None, None, None),
    ("fix8_body_macro_expansion_count", "renamefm1fix8 (count rule)", "macro-produced", INVALID, SHARED % "left", SHARED % "right",
     "int func_A(Shared *s) { return s->left + OTHER(s); }\n", "int func_A(Shared *s) { return s->right + OTHER(s); }\n", PROOF,
     "macro", ("#define OTHER(s) ((s)->left)\n", "#define OTHER(s) ((s)->right)\n", "#define OTHER(s) 0\n"), (G2, ("pc",))),
    ("fix8_p2_balanced_drop_and_expansion", "renamefm1fix8 P2", "macro-produced", INVALID, SHARED % "left", SHARED % "right",
     "int func_A(Shared *s) { return DROP(s->left) + READ(s); }\n", "int func_A(Shared *s) { return DROP(s->right) + READ(s); }\n",
     PROOF, "macro", ("#define DROP(x) 0\n#define READ(r) ((r)->left)\n", "#define DROP(x) 0\n#define READ(r) ((r)->right)\n",
                      "#define DROP(x) (x)\n#define READ(r) 0\n"), G2),
    ("fix8_body_macro_argument", "renamefm1fix8 (source rule)", "macro-produced", INVALID,
     "#define GET(r, m) ((r)->m)\n" + SHARED % "left", "#define GET(r, m) ((r)->m)\n" + SHARED % "right",
     "int func_A(Shared *s) { return GET(s, left); }\n", "int func_A(Shared *s) { return GET(s, right); }\n", PROOF,
     "other than as a member access", None, None),

    # --- unrelated macro edits (paired) ----------------------------------------------------------------------------------------------
    ("macro_edit_declares_the_member", "checkhard2 pair", "macro-edit", VALID,
     "#define BODY int left; short h;\n" + "typedef struct Shared { int a; BODY } Shared;\n",
     "#define BODY int right; short h;\n" + "typedef struct Shared { int a; BODY } Shared;\n", SUSE % "left", SUSE % "right",
     PROOF, None, None, None),
    ("macro_argument_in_a_record_is_refused", "checkhard2 (refused by design)", "macro-edit", INVALID,
     "#define LAYOUT(n) int lead; int n;\n" + "typedef struct Shared { LAYOUT(left) } Shared;\n",
     "#define LAYOUT(n) int lead; int n;\n" + "typedef struct Shared { LAYOUT(right) } Shared;\n", SUSE % "left", SUSE % "right",
     PROOF, "a parenthesized name", None, None),
    ("fix8_p3_unrelated_unused_macro_edit", "renamefm1fix8 P3", "macro-edit", INVALID, SHARED % "left", SHARED % "right",
     SUSE % "left", SUSE % "right", PROOF, "target_before",
     ("#define UNUSED target_before\n", "#define UNUSED target_after\n", "#define UNUSED 0\n"), G3),
    ("fix8_macro_text_lands_outside_a_record", "renamefm1fix8 (landing rule)", "macro-edit", INVALID,
     SHARED % "left" + "#define NAME left\nextern int NAME;\n", SHARED % "right" + "#define NAME right\nextern int NAME;\n",
     SUSE % "left", SUSE % "right", PROOF, "is not only a struct or union member", None, None),

    # --- m7-checkhard2 r1 review: one case per finding, each its reviewer's input -------------------------------------------------------
    ("r1_p3_alias_balanced_drop_and_double", "checkhard2 r1 P3 (object-like aliases)", "macro-expanded", INVALID, rec("int f10;"),
     rec("int count;"), USE % "A(r->f10) + B(r->f10)", USE % "A(r->count) + B(r->count)", PROOF, "passes f10 to the macro A",
     ("#define DROP(x) 0\n#define TWICE(x) ((x) + (x))\n#define A DROP\n#define B TWICE\n",
      "#define DROP(x) 0\n#define TWICE(x) ((x) + (x))\n#define A DROP\n#define B TWICE\n", "#define A(x) (x)\n#define B(x) (x)\n"), None),
    ("r1_p3_alias_to_a_function_passes", "checkhard2 r1 P3 (control)", "macro-expanded", VALID, rec("int f10;"), rec("int count;"),
     USE % "CALL(r->f10)", USE % "CALL(r->count)", PROOF, None,
     ("int helper(int);\n#define CALL helper\n", "int helper(int);\n#define CALL helper\n", "int helper(int);\n#define CALL helper\n"),
     None),
    ("r1_p4_unused_macro_same_pair", "checkhard2 r1 P4 (same pair, unused macro)", "macro-edit", INVALID,
     SHARED % "left" + "#define UNUSED left\n", SHARED % "right" + "#define UNUSED right\n", SUSE % "left", SUSE % "right", PROOF,
     "does not land as a struct or union member declarator", None, None),
    ("r1_p4_dead_declarator_same_pair", "checkhard2 r1 P4 (same pair, #if 0 declarator)", "member", INVALID,
     SHARED % "left" + "#if 0\ntypedef struct Dead { int left; } Dead;\n#endif\n",
     SHARED % "right" + "#if 0\ntypedef struct Dead { int right; } Dead;\n#endif\n", SUSE % "left", SUSE % "right", PROOF,
     "does not land as a struct or union member declarator", None, None),
    ("r1_p5_pc_arm_gated_on_optimize", "checkhard2 r1 P5 (-O2: __OPTIMIZE__)", "macro-produced", INVALID,
     OPT % ("__OPTIMIZE__", "left") + SHARED % "left", OPT % ("__OPTIMIZE__", "right") + SHARED % "right",
     "int func_A(Shared *s) { return s->left + OTHER(s); }\n", "int func_A(Shared *s) { return s->right + OTHER(s); }\n", PROOF,
     "(PC preprocessor)", None, None),
    ("r1_p5_pc_arm_gated_on_unsigned_char", "checkhard2 r1 P5 (-funsigned-char: __CHAR_UNSIGNED__)", "macro-produced", INVALID,
     OPT % ("__CHAR_UNSIGNED__", "left") + SHARED % "left", OPT % ("__CHAR_UNSIGNED__", "right") + SHARED % "right",
     "int func_A(Shared *s) { return s->left + OTHER(s); }\n", "int func_A(Shared *s) { return s->right + OTHER(s); }\n", PROOF,
     "(PC preprocessor)", None, None),

    # --- m7-checkhard2fix r1 review (m7-checkhard3) ------------------------------------------------------------------------------------
    ("r2fix_p2_alias_callee_drop_and_double", "checkhard2fix r1 P2 (macro-produced callee)", "macro-expanded", INVALID, rec("int f10;"),
     rec("int count;"), USE % "A()(r->f10) + B()(r->f10)", USE % "A()(r->count) + B()(r->count)", PROOF, "trailing argument list",
     (ALIAS_CALLEE, ALIAS_CALLEE, "#define A()\n#define B()\n"), None),
    ("r2fix_p2_alias_callee_in_a_macro_body", "checkhard2fix r1 P2 (macro-produced callee inside a body)", "macro-expanded", INVALID,
     rec("int f10;"), rec("int count;"), USE % "H(r->f10) + K(r->f10)", USE % "H(r->count) + K(r->count)", PROOF,
     "trailing argument list", (ALIAS_CALLEE + "#define H(y) A()(y)\n#define K(y) B()(y)\n",
                                ALIAS_CALLEE + "#define H(y) A()(y)\n#define K(y) B()(y)\n", "#define H(y) (y)\n#define K(y) (y)\n"),
     None),
    ("lintharden1_pasted_alias_callee", "checkhard3 r1 P3 (a pasted macro-produced callee)", "macro-expanded", INVALID, rec("int f10;"),
     rec("int count;"), USE % "A()(r->f10) + B()(r->f10)", USE % "A()(r->count) + B()(r->count)", PROOF, "trailing argument list",
     (ALIAS_PASTED, ALIAS_PASTED, "#define A()\n#define B()\n"), None),
    ("lintharden1_pasted_name_without_trailing_group_passes", "checkhard3 r1 P3 (control: a pasted name, no trailing group)",
     "macro-expanded", VALID, rec("int f10;"), rec("int count;"), USE % "A() + r->f10", USE % "A() + r->count", PROOF, None,
     ("#define DROP 0\n#define A() DR ## OP\n",) * 3, None),
    ("r2fix_p2_call_result_called_passes", "checkhard2fix r1 P2 (control: a function call's result called)", "macro-expanded", VALID,
     rec("int f10;"), rec("int count;"), USE % "GET()(r->f10)", USE % "GET()(r->count)", PROOF, None,
     ("typedef int Fn(int);\nFn *getter(void);\n#define GET() getter()\n",) * 3, None),
    ("r2fix_p2_existing_marker_name_supplies_no_landing", "checkhard2fix r1 P2 (an existing marker-shaped member)", "macro-edit",
     INVALID, "typedef struct Shared { int left; int __fakematch_changed_1; } Shared;\n#define UNUSED left\n",
     "typedef struct Shared { int right; int __fakematch_changed_1; } Shared;\n#define UNUSED right\n", SUSE % "left", SUSE % "right",
     PROOF, "does not land as a struct or union member declarator", None, None),
    ("r2fix_p2_out_of_range_marker_name", "checkhard2fix r1 P2 (an out-of-range marker-shaped member)", "member", VALID,
     "typedef struct Shared { int left; int __fakematch_changed_9; } Shared;\n",
     "typedef struct Shared { int right; int __fakematch_changed_9; } Shared;\n", SUSE % "left", SUSE % "right", PROOF, None, None,
     None),
]

# Review cases kept in tests/test_fakematch.py (their own fixtures), each must still exist there.
CITED = {
    "renamefm1fix5 P2 (command-line macro)": "conditional_switch_command_line",
    "renamefm1fix7 P2 (plain rename, helper parameter)": "test_rename_only_proof_sym_macro_member",
    "ruling 8 on the real StgRec header": "test_rename_only_proof_real_stgrec_pad386",
    "renamefm1fix8 typedef rename": "test_post_promotion_shared_type_rename_is_refused",
    "renamefm1fix6 P1 crash on an unmapped name": "fix6_p1_erased_arg_unmapped_name",
}


def _header(case_h, arm, side, mode):
    if arm is None:
        return case_h
    text = arm[0] if side == "old" else arm[1]
    neutral = arm[2]
    test = "#ifndef VERSION_PC" if mode == "ps1" else "#ifdef VERSION_PC"
    return f"{test}\n{text}#else\n{neutral}#endif\n" + case_h


def _params():
    out = []
    for c in CASES:
        modes = ("ps1", "pc") if c[10] is not None else ("both",)
        for mode in modes:
            out.append(pytest.param(c, mode, id=f"{c[2]}-{c[3]}-{c[0]}-{mode}"))
    return out


@pytest.mark.parametrize("case, mode", _params())
def test_rename_proof_matrix(tmp_path, case, mode):
    cid, review, category, validity, old_h, new_h, old_body, new_body, subject, reason, arm, _gap = case
    r = tfm._rename_probe(tmp_path, _header(old_h, arm, "old", mode), _header(new_h, arm, "new", mode), old_body, new_body,
                          subject=subject)
    out = f"{cid} ({review}, {mode})\n{r.stdout}{r.stderr}"
    if validity == VALID:
        assert r.returncode == 0, out
        if subject == PROOF:
            assert "shared-header rename at" in r.stdout, out
        return
    assert r.returncode == 1, out
    assert "differs from the body promoted" in r.stdout and "shared-header rename at" not in r.stdout, out
    if reason:
        assert reason in r.stdout, out


def test_rename_proof_matrix_covers_every_category_both_ways():
    seen = {(c[2], c[3]) for c in CASES}
    for category in ("member", "macro-expanded", "macro-produced", "macro-edit"):
        assert (category, VALID) in seen and (category, INVALID) in seen, category
    assert {c[11] if isinstance(c[11], str) else c[11][0] for c in CASES if c[11]} == {G1, G2, G3}


@pytest.mark.parametrize("review, name", sorted(CITED.items()))
def test_cited_review_cases_keep_their_tests(review, name):
    text = (ROOT / "tests/test_fakematch.py").read_text()
    assert f"def {name}(" in text or f'("{name}",' in text, review
