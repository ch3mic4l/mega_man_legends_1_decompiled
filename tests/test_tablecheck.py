"""tools/tablecheck.py on invented units: a little-endian MIPS ELF written here (a function, a table, a few
instructions) and a C source in a scratch tree. No game data, no build.

What is checked: a table whose C handler has another type than the call (the finding line), a matching one (clean),
an asm handler (never a finding), a table that nothing calls (unresolved, not a failure), a table installed by code
into a record field (`sw rt, 0xA4(reg)`) and called through that field, a table of tables, a scratchpad slot
called from main's C, a typedef'd function type and a declared function-pointer element, the `--funcs` filter and
`--json`, a handler word in a record, and the setup errors (exit 2); the `--funcs` selection by dispatcher, initialised
record words read from the ELF, qualifiers below the parameter's outermost level, and untagged record identity."""
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import tablecheck  # noqa: E402
import symfile  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which(__import__("configure").CPP) is None, reason="needs the MIPS cpp")

BASE = 0x80100000


def mips(op, rs=0, rt=0, imm=0):
    return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


JR_RA, NOP = 0x03E00008, 0


def lui(rt, imm):
    return mips(0x0F, 0, rt, imm)


def addiu(rt, rs, imm):
    return mips(0x09, rs, rt, imm)


def sw(rt, off, base):
    return mips(0x2B, base, rt, off)


def write_elf(path, code, data, funcs, objects, data_addr=BASE + 0x100):
    """An ELF32 LE MIPS file: .text at BASE with `code` (words), .data at `data_addr` with `data` (words), a symbol
    table with FUNC symbols `funcs` {name: (addr, size)} and OBJECT symbols `objects` {name: (addr, size)}."""
    text = b"".join(struct.pack("<I", w) for w in code)
    dat = b"".join(struct.pack("<I", w) for w in data)
    shstr = b"\0.text\0.data\0.symtab\0.strtab\0.shstrtab\0"
    names = {n: shstr.index(n.encode()) for n in (".text", ".data", ".symtab", ".strtab", ".shstrtab")}
    strtab, symtab = b"\0", struct.pack("<IIIBBH", 0, 0, 0, 0, 0, 0)
    for table, typ in ((funcs, 2), (objects, 1)):
        for name, (addr, size) in table.items():
            symtab += struct.pack("<IIIBBH", len(strtab), addr, size, (1 << 4) | typ, 0, 1 if typ == 2 else 2)
            strtab += name.encode() + b"\0"
    parts = [text, dat, symtab, strtab, shstr]
    off = 52
    offs = []
    for part in parts:
        offs.append(off)
        off += len(part)
    shoff = (off + 3) & ~3
    sh = [struct.pack("<IIIIIIIIII", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)]
    sh.append(struct.pack("<IIIIIIIIII", names[".text"], 1, 7, BASE, offs[0], len(text), 0, 0, 4, 0))
    sh.append(struct.pack("<IIIIIIIIII", names[".data"], 1, 3, data_addr, offs[1], len(dat), 0, 0, 4, 0))
    sh.append(struct.pack("<IIIIIIIIII", names[".symtab"], 2, 0, 0, offs[2], len(symtab), 4, 1, 4, 16))
    sh.append(struct.pack("<IIIIIIIIII", names[".strtab"], 3, 0, 0, offs[3], len(strtab), 0, 0, 1, 0))
    sh.append(struct.pack("<IIIIIIIIII", names[".shstrtab"], 3, 0, 0, offs[4], len(shstr), 0, 0, 1, 0))
    header = b"\x7fELF\x01\x01\x01" + b"\0" * 9 + struct.pack("<HHIIIIIHHHHHH", 2, 8, 1, BASE, 0, shoff, 0, 52, 32, 0, 40, 6, 5)
    blob = header + b"".join(parts)
    blob += b"\0" * (shoff - len(blob)) + b"".join(sh)
    Path(path).write_bytes(blob)


COMMON_H = """
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
#ifdef TABLECHECK
void *ps1_fn_mark(u32 v);
#define PS1_FN(T, v) ((T *)ps1_fn_mark(v))
#else
#define PS1_FN(T, v) ((T *)(v))
#endif
#define PS1_P(T, v) ((T *)(v))
#define PS1_A(p) ((u32)(p))
typedef struct { u8 pad0[0x8]; u8 f08; u8 pad9[0x9B]; u32 fA4; } Rec;
typedef void RecFn(Rec *);
typedef void (*PtrFn)(Rec *);
"""


def tree(tmp_path, source, *, main=None):
    (tmp_path / "include").mkdir()
    (tmp_path / "include" / "common.h").write_text(COMMON_H)
    unit = tmp_path / "src" / "ovl" / "stzz"
    unit.mkdir(parents=True)
    (unit / "text.c").write_text('#include "common.h"\n' + source)
    if main:
        (tmp_path / "src" / "main").mkdir(parents=True)
        (tmp_path / "src" / "main" / "m.c").write_text('#include "common.h"\n' + main)
    return tmp_path


def run(tmp_path, capsys, elf, *args):
    code = tablecheck.main(["--root", str(tmp_path), "--unit", "stzz", "--elf", str(elf), *args])
    cap = capsys.readouterr()
    return code, cap.out, cap.err


FUNC_SIZE = 8                     # two words each: jr ra; nop
A, B, C = BASE, BASE + 8, BASE + 16
TABLE = BASE + 0x100


def table_elf(tmp_path, words=(A, B, C), extra_code=(), extra_funcs=None, objects=None):
    code = [JR_RA, NOP] * 3 + list(extra_code)
    funcs = {"func_80100000": (A, 8), "func_80100008": (B, 8), "func_80100010": (C, 8), **(extra_funcs or {})}
    write_elf(tmp_path / "stzz.elf", code, list(words), funcs, objects or {"D_80100100": (TABLE, 4 * len(words))})
    return tmp_path / "stzz.elf"


def test_mismatched_handler_is_reported(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(u8 *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "src/ovl/stzz/text.c:" in out
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    assert "func_80100010 (definition void (u8 *)) is called through D_80100100 as void (Rec *)" in out
    assert "func_80100008" not in out
    assert "2 mismatch" in out


def test_matching_table_is_clean(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 0 and "clean" in out


def test_knr_dispatcher_parameters_are_typed(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(u8 *arg0) {}
void run(r, unused)
Rec *r;
int unused;
{ PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100010 (definition void (u8 *)) is called through D_80100100 as void (Rec *)" in out
    assert "func_80100000" not in out and "func_80100008" not in out
    assert "1 mismatch" in out


def test_knr_handler_parameters_are_typed(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(arg0) Rec *arg0; {}
void func_80100008(arg0) u8 *arg0; {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100008" in out and "1 mismatch" in out
    assert "func_80100000" not in out and "func_80100010" not in out


def test_knr_handler_default_promotions():
    ast = tablecheck.parse("void f(a, b, c, d) unsigned char a; short b; float c; {}", "test.c")
    env = tablecheck.Env(ast)
    assert env.canon_funcdef(env.funcdefs["f"]) == (
        "f", ("v",), (("i", 4, True), ("i", 4, True), ("fl", 8), ("i", 4, True)), False)
    assert env.canon(env.funcdefs["f"].decl.type) == ("f", ("v",), None, False)


def test_asm_handlers_and_uncalled_tables(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void run(Rec *r) { }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--verbose")
    assert code == 0
    assert "unresolved: stzz: D_80100100: 1 C function(s): func_80100000" in out


def test_return_type_and_parameter_count_differ(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
s32 func_80100000(Rec *arg0) { return 0; }
void func_80100008(Rec *arg0, s32 arg1) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100000 (definition s32 (Rec *))" in out
    assert "func_80100008 (definition void (Rec *, s32))" in out
    assert "func_80100010" not in out


def test_typedef_chain_and_pointer_typedef_compare_equal(tmp_path, capsys):
    tree(tmp_path, """
typedef RecFn AlsoRecFn;
typedef Rec *RecP;
extern u32 D_80100100[];
void func_80100000(RecP arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *const arg0) {}
void run(Rec *r) { PS1_FN(AlsoRecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 0, out


def test_table_installed_into_a_record_field(tmp_path, capsys):
    # func_80100018 (code): lui v0,hi; addiu v0,v0,lo; sw v0,0xA4(s3): stores the table address at +0xA4 of a record
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), sw(2, 0xA4, 19), JR_RA, NOP]
    tree(tmp_path, """
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, PS1_P(u32, r->fA4)[1])(r); }
""")
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 20)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    assert "func_80100008" not in out and "func_80100010" not in out


def test_install_through_a_branch_target_is_not_followed(tmp_path, capsys):
    # the same install with a branch target between lui and sw: the constant is not trusted, the call stays unresolved
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), mips(5, 0, 0, 1), NOP, sw(2, 0xA4, 19), JR_RA, NOP]
    tree(tmp_path, """
void func_80100000(void) {}
void run(Rec *r) { PS1_FN(RecFn, PS1_P(u32, r->fA4)[1])(r); }
""")
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 28)})
    code, out, _ = run(tmp_path, capsys, elf, "--verbose")
    assert code == 0
    assert "unresolved" in out


def test_table_of_tables(tmp_path, capsys):
    sub = BASE + 0x108
    words = [sub, 0, A, B, C]
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(void) {}
void run(Rec *r) { PS1_FN(RecFn, PS1_P(u32, D_80100100[0])[r->f08])(r); }
""")
    elf = table_elf(tmp_path, words=words, objects={"D_80100100": (TABLE, 8), "D_80100108": (sub, 12)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100010 (definition void (void)) is called through D_80100108 as void (Rec *)" in out


def test_scratchpad_slot_called_from_main(tmp_path, capsys):
    # the unit stores the table at the scratchpad slot 0x1F80005C; main's C calls the slot's table as RecFn
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), lui(3, 0x1F80), sw(2, 0x5C, 3), JR_RA, NOP]
    tree(tmp_path, """
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
""", main="""
#define SCRATCHPAD(off) (0x1F800000u + (off))
void drive(Rec *r) { PS1_FN(RecFn, PS1_P(u32, *(u32 *)SCRATCHPAD(0x5C))[r->f08])(r); }
""")
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 24)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *)" in out


def test_a_main_site_with_an_unsupported_call_type_keeps_the_other_main_sites(tmp_path, capsys, monkeypatch):
    """A main slot call site whose call type has no canonical form drops only itself: a later site of the same file still reports."""
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), lui(3, 0x1F80), sw(2, 0x5C, 3), JR_RA, NOP]
    tree(tmp_path, """
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
""", main="""
#define SCRATCHPAD(off) (0x1F800000u + (off))
void drive_bad(Rec *r) { PS1_FN(RecFn, PS1_P(u32, *(u32 *)SCRATCHPAD(0x5C))[r->f08])(r); }
void drive(Rec *r) { PS1_FN(RecFn, PS1_P(u32, *(u32 *)SCRATCHPAD(0x5C))[r->f08])(r); }
""")
    real = tablecheck.MainSite

    class Picky(real):
        def __init__(self, env, site):
            if site.caller == "drive_bad":
                raise tablecheck.Unsupported("type")
            super().__init__(env, site)

    monkeypatch.setattr(tablecheck, "MainSite", Picky)
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 24)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *)" in out


def test_anonymous_record_typedefs_of_two_translation_units_compare_by_members(tmp_path, capsys):
    # main and the unit each declare `typedef struct {...} Hdr;` (no tag): the same members are the same type, another member list is not
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), lui(3, 0x1F80), sw(2, 0x5C, 3), JR_RA, NOP]
    tree(tmp_path, """
typedef struct { s32 flag; u8 kind; } Hdr;
typedef struct { s32 flag; u8 other; } Hdr2;
void func_80100000(Hdr *arg0) {}
void func_80100008(Hdr2 *arg0) {}
void func_80100010(Hdr *arg0) {}
""", main="""
#define SCRATCHPAD(off) (0x1F800000u + (off))
typedef struct { s32 flag; u8 kind; } Hdr;
typedef void HdrFn(Hdr *);
void drive(Hdr *r) { PS1_FN(HdrFn, PS1_P(u32, *(u32 *)SCRATCHPAD(0x5C))[r->kind])(r); }
""")
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 24)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100008 (definition void (Hdr2 *)) is called through D_80100100 as void (Hdr *)" in out
    assert "func_80100000" not in out and "func_80100010" not in out


def test_declared_function_pointer_table_and_handler_word(tmp_path, capsys):
    tree(tmp_path, """
extern PtrFn D_80100100[];
extern u32 D_80100200;
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { D_80100100[r->f08](r); PS1_FN(RecFn, D_80100200)(r); }
""")
    elf = table_elf(tmp_path, objects={"D_80100100": (TABLE, 12)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *)" in out


def test_locals_assigned_from_a_table(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { u32 *t; u32 fn; t = D_80100100; fn = t[r->f08]; PS1_FN(RecFn, fn)(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1 and "func_80100000" in out


def test_funcs_filter_and_json(tmp_path, capsys):
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void func_80100008(u8 *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    elf = table_elf(tmp_path)
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "func_80100008")
    assert code == 1
    assert "func_80100008" in out and "func_80100000" not in out
    code, out, _ = run(tmp_path, capsys, elf, "--json")
    data = json.loads(out)
    assert code == 1
    assert {f["func"] for f in data["findings"]} == {"func_80100000", "func_80100008"}
    assert data["findings"][0]["table"] == "D_80100100"
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "func_80100010")
    assert code == 0


def test_one_handler_called_two_ways_is_reported_for_each(tmp_path, capsys):
    tree(tmp_path, """
typedef void OtherFn(u8 *);
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[0])(r); PS1_FN(OtherFn, D_80100100[1])((u8 *)r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert out.count("is called through D_80100100 as void (u8 *)") == 3


def test_setup_errors(tmp_path, capsys):
    tree(tmp_path, "void func_80100000(void) {}\n")
    code, _, err = run(tmp_path, capsys, tmp_path / "missing.elf")
    assert code == 2 and "missing.elf" in err
    bad = tmp_path / "bad.elf"
    bad.write_bytes(b"not an elf")
    code, _, err = run(tmp_path, capsys, bad)
    assert code == 2 and "not a little-endian ELF32" in err
    tree_ = tmp_path / "other"
    tree_.mkdir()
    code = tablecheck.main(["--root", str(tree_), "--unit", "stzz", "--elf", str(table_elf(tmp_path))])
    assert code == 2
    assert "no C files" in capsys.readouterr().err


# --- the r2 review's findings ----------------------------------------------------------------------------------

def test_funcs_selecting_a_dispatcher_reports_its_calls_of_existing_handlers(tmp_path, capsys):
    # the handlers are not selected (they are pre-existing C): the dispatcher that was converted is, and its call is wrong
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void old_dispatch(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
void new_dispatch(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
void other(Rec *r) { }
""")
    elf = table_elf(tmp_path)
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "new_dispatch")
    assert code == 1
    assert "func_80100000 (definition void (void)) is called through D_80100100 as void (Rec *) [call in new_dispatch at " in out
    assert "old_dispatch" not in out and "func_80100008" not in out
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "other", "func_80100010")
    assert code == 0
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "old_dispatch", "new_dispatch", "--json")
    data = json.loads(out)
    assert code == 1 and {f["caller"] for f in data["findings"]} == {"old_dispatch", "new_dispatch"}
    # the handler itself selected: one finding for it however many dispatchers call it, without the "[call in" tail
    code, out, _ = run(tmp_path, capsys, elf, "--funcs", "func_80100000")
    assert code == 1 and out.count("func_80100000 (definition") == 1 and "[call in" not in out


def test_a_preexisting_dispatcher_cannot_hide_a_selected_one(tmp_path, capsys):
    # the unselected dispatcher comes first in the source and calls the same table with the same type
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(void) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void a_first(Rec *r) { PS1_FN(RecFn, D_80100100[0])(r); }
void z_last(Rec *r) { PS1_FN(RecFn, D_80100100[1])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--funcs", "z_last", "--json")
    data = json.loads(out)
    assert code == 1 and [(f["func"], f["caller"]) for f in data["findings"]] == [("func_80100000", "z_last")]


RECORD_SRC = """
typedef struct { u32 pad; u32 callback; } CallRec;
extern CallRec D_80100110;
void func_80100000(Rec *arg0) {}
void func_80100008(void) {}
void func_80100010(Rec *arg0) {}
"""
RECORD_WORDS = [A, B, C, 0, 0, B]            # D_80100100 (3 words), D_80100110: {pad 0, callback B}
RECORD_OBJECTS = {"D_80100100": (TABLE, 12), "D_80100110": (TABLE + 0x10, 8)}


def test_an_initialised_record_field_holds_the_handler(tmp_path, capsys):
    tree(tmp_path, RECORD_SRC + "void run(Rec *r) { PS1_FN(RecFn, D_80100110.callback)(r); }")
    elf = table_elf(tmp_path, words=RECORD_WORDS, objects=RECORD_OBJECTS)
    code, out, _ = run(tmp_path, capsys, elf, "--verbose")
    assert code == 1
    assert "func_80100008 (definition void (void)) is called through D_80100110 as void (Rec *)" in out
    assert "unresolved: stzz: D_80100110" not in out
    # the right type is clean and the word counts as reached
    (tmp_path / "src/ovl/stzz/text.c").write_text(
        (tmp_path / "src/ovl/stzz/text.c").read_text().replace("void func_80100008(void) {}", "void func_80100008(Rec *a) {}"))
    code, out, _ = run(tmp_path, capsys, elf, "--verbose")
    assert code == 0 and "unresolved: stzz: D_80100110" not in out


def test_an_initialised_record_field_holds_a_table(tmp_path, capsys):
    words = [A, B, C, 0, 0, TABLE]               # D_80100110: {pad 0, table D_80100100}
    tree(tmp_path, """
typedef struct { u32 pad; u32 tbl; } TblRec;
extern TblRec D_80100110;
void func_80100000(Rec *arg0) {}
void func_80100008(u8 *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, PS1_P(u32, D_80100110.tbl)[1])(r); }
""")
    elf = table_elf(tmp_path, words=words, objects=RECORD_OBJECTS)
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100008 (definition void (u8 *)) is called through D_80100100 as void (Rec *)" in out


def test_qualifiers_below_the_parameter_level_are_kept(tmp_path, capsys):
    tree(tmp_path, """
typedef void PtrFn2(Rec **);
extern u32 D_80100100[];
void func_80100000(const Rec *arg0) {}
void func_80100008(Rec *const arg0) {}
void func_80100010(const Rec *const arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100000 (definition void (const Rec *))" in out
    assert "func_80100010 (definition void (const Rec * const))" in out
    assert "func_80100008" not in out and out.count("is called through") == 2


def test_nested_pointer_qualifiers_and_top_level_scalar_qualifiers(tmp_path, capsys):
    tree(tmp_path, """
typedef void PFn(Rec **, s32);
extern u32 D_80100100[];
void func_80100000(Rec *const *arg0, s32 arg1) {}
void func_80100008(Rec **arg0, const s32 arg1) {}
void func_80100010(Rec **const arg0, volatile s32 arg1) {}
void run(Rec **r) { PS1_FN(PFn, D_80100100[0])(r, 0); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100000" in out and "func_80100008" not in out and "func_80100010" not in out


def test_two_untagged_records_of_one_unit_are_different_types(tmp_path, capsys):
    tree(tmp_path, """
typedef struct { s32 x; } R1;
typedef struct { s32 x; } R2;
typedef void R1Fn(R1 *);
extern u32 D_80100100[];
void func_80100000(R1 *arg0) {}
void func_80100008(R2 *arg0) {}
void func_80100010(R1 *arg0) {}
void run(R1 *r) { PS1_FN(R1Fn, D_80100100[0])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 1
    assert "func_80100008 (definition void (R2 *)) is called through D_80100100 as void (R1 *)" in out
    assert "func_80100000" not in out and "func_80100010" not in out


def test_untagged_records_of_two_units_differ_in_array_bounds(tmp_path, capsys):
    install = [lui(2, 0x8010), addiu(2, 2, 0x100), lui(3, 0x1F80), sw(2, 0x5C, 3), JR_RA, NOP]
    tree(tmp_path, """
typedef struct { s32 flag; u8 bytes[2]; } Hdr;
typedef struct { s32 flag; u8 bytes[1]; } Hdr1;
void func_80100000(Hdr1 *arg0) {}
void func_80100008(Hdr *arg0) {}
void func_80100010(Hdr1 *arg0) {}
""", main="""
#define SCRATCHPAD(off) (0x1F800000u + (off))
typedef struct { s32 flag; u8 bytes[1]; } Hdr;
typedef void HdrFn(Hdr *);
void drive(Hdr *r) { PS1_FN(HdrFn, PS1_P(u32, *(u32 *)SCRATCHPAD(0x5C))[r->flag])(r); }
""")
    elf = table_elf(tmp_path, extra_code=install, extra_funcs={"func_80100018": (BASE + 24, 24)})
    code, out, _ = run(tmp_path, capsys, elf)
    assert code == 1
    assert "func_80100008 (definition void (Hdr *)) is called through D_80100100 as void (Hdr *)" in out
    assert "func_80100000" not in out and "func_80100010" not in out


class FakeElf:
    """The two attributes Facts reads: sections (name, addr, size, flags, bytes) and symbols (name, value, size, type, bind, shndx)."""

    def __init__(self, symbols):
        self.sections = [(".data", BASE + 0x100, 8, 3, bytes(8))]
        self.symbols = symbols


def test_facts_takes_a_named_absolute_symbol_as_a_data_container():
    """splat's undefined-symbol list defines an address no object owns as an absolute NOTYPE symbol; once it is named it no longer starts with `D_`."""
    syms = [("D_80100100", BASE + 0x100, 0, 0, 1, 0xFFF1), ("Zz_named", BASE + 0x104, 0, 0, 1, 0xFFF1), ("main_ROM_START", 0x800, 0, 0, 1, 0xFFF1)]
    plain = tablecheck.Facts(FakeElf(syms))
    assert set(plain.name_addr) == {"D_80100100"}
    named = tablecheck.Facts(FakeElf(syms), {"Zz_named"})
    assert named.name_addr == {"D_80100100": BASE + 0x100, "Zz_named": BASE + 0x104}


def test_unit_check_asks_the_symbol_files_for_the_data_names(tmp_path):
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.main.txt").write_text("Zz_named = 0x80100104;\nZz_fn = 0x80100000; // type:func\n")
    assert symfile.data_names(tmp_path) == {"Zz_named"}
    elf = tmp_path / "u.elf"
    write_elf(elf, [JR_RA, NOP], [0, 0], {"func_80100000": (BASE, 8)}, {})
    uc = tablecheck.UnitCheck(tree(tmp_path, "void func_80100000(void) {}\n"), "stzz", elf, [])
    assert uc.facts.name_addr == {}


# --- handlers that are functions of main's executable -------------------------------------------------------

MAIN_FN = 0x8001DEDC


def main_target_case(tmp_path, main_source, unit_source=None):
    """A unit table {A, main function, C} called as void(Rec *); main's ELF names the function, main's C defines it."""
    tree(tmp_path, unit_source or """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""", main=main_source)
    main_elf = tmp_path / "main.elf"
    write_elf(main_elf, [JR_RA, NOP], [0], {"func_8001DEDC": (MAIN_FN, 8)}, {})
    return table_elf(tmp_path, words=(A, MAIN_FN, C)), main_elf


def test_a_main_handler_with_another_type_is_reported(tmp_path, capsys):
    elf, main_elf = main_target_case(tmp_path, "void func_8001DEDC(void) {}\n")
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    assert code == 1
    assert "src/main/m.c:" in out
    assert "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    assert "1 mismatch" in out
    # the old behaviour: main's functions are not looked at
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf), "--no-main-targets")
    assert code == 0 and "clean" in out


def test_a_main_handler_with_the_table_type_is_clean(tmp_path, capsys):
    elf, main_elf = main_target_case(tmp_path, "void func_8001DEDC(Rec *arg0) {}\n")
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    assert code == 0, out


@pytest.mark.parametrize("param_type, expected", [("u8", 1), ("Rec", 0)])
def test_a_main_knr_handler_is_typed(tmp_path, capsys, param_type, expected):
    elf, main_elf = main_target_case(tmp_path, f"void func_8001DEDC(arg0)\n{param_type} *arg0;\n{{}}\n")
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf), "--funcs", "func_8001DEDC")
    assert code == expected, out
    if expected:
        assert "func_8001DEDC (definition void (arg0)) is called through D_80100100 as void (Rec *)" in out
    else:
        assert "clean" in out


@pytest.mark.parametrize("param_type, expected", [("u8", 1), ("Rec", 0)])
def test_a_main_knr_handler_with_trailing_comment_is_typed(tmp_path, capsys, param_type, expected):
    elf, main_elf = main_target_case(tmp_path, f"void func_8001DEDC(arg0) /* head */\n{param_type} *arg0; /* tail */\n{{}}\n")
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf), "--funcs", "func_8001DEDC")
    assert code == expected, out
    assert ("1 mismatch" if expected else "clean") in out


def test_main_prototype_does_not_select_an_unrelated_definition(tmp_path):
    tree(tmp_path, "", main="void func_8001DEDC(Rec *);\nvoid unrelated(void) {}\n")
    assert tablecheck.MainDefs(tmp_path).get("func_8001DEDC") is None


def test_a_main_asm_handler_and_a_missing_main_elf_are_not_findings(tmp_path, capsys):
    elf, main_elf = main_target_case(tmp_path, 'INCLUDE_ASM("asm/us/nonmatchings/m", func_8001DEDC);\n')
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    assert code == 0, out
    (tmp_path / "src" / "main" / "m.c").write_text('#include "common.h"\nvoid func_8001DEDC(void) {}\n')
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(tmp_path / "absent.elf"))
    assert code == 0, out


def test_a_main_handler_stored_into_a_record_field_is_followed(tmp_path, capsys):
    """Overlay code installs main's function into a record field (`sw rt, 0xA4(reg)`); the field is called as void(Rec *)."""
    tree(tmp_path, """
void func_80100000(Rec *r) { r->fA4 = 0x8001DEDC; }
void run(Rec *r) { PS1_FN(RecFn, r->fA4)(r); }
""", main="void func_8001DEDC(void) {}\n")
    main_elf = tmp_path / "main.elf"
    write_elf(main_elf, [JR_RA, NOP], [0], {"func_8001DEDC": (MAIN_FN, 8)}, {})
    code_words = [lui(8, 0x8001), mips(0x0D, 8, 8, 0xDEDC), sw(8, 0xA4, 4), JR_RA, NOP]
    write_elf(tmp_path / "stzz.elf", code_words, [0], {"func_80100000": (A, 20)}, {})
    code, out, _ = run(tmp_path, capsys, tmp_path / "stzz.elf", "--main-elf", str(main_elf))
    assert code == 1, out
    assert "func_8001DEDC (definition void (void))" in out and "field +0xA4" in out


KIND_H = """#define PS1_FN_KIND_LIST(X) X(1u, struct Rec *) X(2u, s32 *)
#define PS1_FN_KIND_CASE(kind, param) void (*)(param): kind,
#define PS1_FN_KIND_OF(p) _Generic((p), PS1_FN_KIND_LIST(PS1_FN_KIND_CASE) default: 0u)
"""


def write_twins(tmp_path, text, kinds=KIND_H):
    """src/pc/runtime/fntwins.c (the twins; the macro as the real file defines it) and include/ps1ptr.h (the list of supported types)."""
    d = tmp_path / "src" / "pc" / "runtime"
    d.mkdir(parents=True, exist_ok=True)
    (d / "fntwins.c").write_text('#include "ps1ptr.h"\n' + text)
    (tmp_path / "include" / "ps1ptr.h").write_text(kinds)


TWIN_FILE = """void func_8001DEDC_rec(Rec *arg0) {
}

#define PS1_FN_TWIN(fn, twin) {(void (*)(void))(fn), PS1_FN_KIND_OF(&twin), (void (*)(void))(twin)}
const Ps1FnTwin pc_fn_twins[] = {
    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_rec),
};
"""
ENTRY = "    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_rec),\n"


def twin_finding(tmp_path, capsys, text, kinds=KIND_H, unit=None):
    """Run the main-target case with `text` as fntwins.c: (exit code, output)."""
    elf, main_elf = main_target_case(tmp_path, "void func_8001DEDC(void) {}\n", unit)
    write_twins(tmp_path, text, kinds)
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    return code, out


def test_a_typed_twin_of_the_call_type_excuses_a_main_handler(tmp_path, capsys):
    """src/pc/runtime/fntwins.c: a registered PS1_FN_TWIN(main function, twin) whose twin is defined with the call type, a supported one, is the
    PC definition of that PS1_FN call."""
    code, out = twin_finding(tmp_path, capsys, TWIN_FILE)
    assert code == 0, out


def overlay_twin_case(tmp_path, capsys, twin_text):
    """An overlay handler `s32 func_80100000(Rec *)` called as void(Rec *); `twin_text` is fntwins.c."""
    tree(tmp_path, """
extern u32 D_80100100[];
s32 func_80100000(Rec *arg0) { return 0; }
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""", main="void unrelated(void) {}\n")
    main_elf = tmp_path / "main.elf"
    write_elf(main_elf, [JR_RA, NOP], [0], {"unrelated": (MAIN_FN, 8)}, {})
    elf = table_elf(tmp_path)
    write_twins(tmp_path, twin_text)
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    return code, out


OVL_TWIN = TWIN_FILE.replace("func_8001DEDC_rec", "func_80100000_rec").replace("PS1_FN_TWIN(func_8001DEDC,", "PS1_FN_TWIN(stzz__func_80100000,")


def test_a_typed_twin_of_an_overlay_function_is_registered_by_its_prefixed_name(tmp_path, capsys):
    """An overlay handler that returns s32 but is called as void(Rec *): the twin entry names it `<id>__<function>` (ovl_link's name)."""
    code, out = overlay_twin_case(tmp_path, capsys, OVL_TWIN)
    assert code == 0, out
    # the unprefixed name is main's function, not the overlay's: still a finding
    write_twins(tmp_path, OVL_TWIN.replace("stzz__func_80100000", "func_80100000"))
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1 and "func_80100000 (definition s32 (Rec *)) is called through D_80100100 as void (Rec *)" in out
    # another overlay's prefix is not this unit's
    write_twins(tmp_path, OVL_TWIN.replace("stzz__func_80100000", "st01__func_80100000"))
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1


def test_a_typed_twin_of_another_type_or_function_excuses_nothing(tmp_path, capsys):
    code, out = twin_finding(tmp_path, capsys, TWIN_FILE.replace("func_8001DEDC_rec(Rec *arg0)", "func_8001DEDC_rec(s32 *arg0)"))
    assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    write_twins(tmp_path, TWIN_FILE.replace("PS1_FN_TWIN(func_8001DEDC,", "PS1_FN_TWIN(func_80017618,"))
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1 and "func_8001DEDC" in out
    # the macro's own definition line is not a twin
    write_twins(tmp_path, TWIN_FILE.replace(ENTRY, ""))
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1


def twin_finding_rerun(tmp_path, capsys):
    code, out, _ = run(tmp_path, capsys, tmp_path / "stzz.elf", "--main-elf", str(tmp_path / "main.elf"))
    return code, out


def test_a_twin_of_a_type_without_a_kind_excuses_nothing(tmp_path, capsys):
    """PS1_FN_KIND_OF gives the twin's type kind 0, so PS1_FN would never select it (and the PC compile refuses it): still a finding."""
    code, out = twin_finding(tmp_path, capsys, TWIN_FILE, kinds=KIND_H.replace("X(1u, struct Rec *) ", ""))
    assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    # no list at all (a tree without the kinds) excuses nothing either
    (tmp_path / "include" / "ps1ptr.h").unlink()
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1


def test_a_disabled_or_commented_registration_excuses_nothing(tmp_path, capsys):
    """Only an entry the PC preprocessor leaves in the pc_fn_twins initializer counts."""
    code, out = twin_finding(tmp_path, capsys, TWIN_FILE.replace(ENTRY, "#if 0\n" + ENTRY + "#endif\n"))
    assert code == 1 and "func_8001DEDC" in out
    for text in (TWIN_FILE.replace(ENTRY, "/*\n" + ENTRY + "*/\n"), TWIN_FILE.replace(ENTRY, "//" + ENTRY),
                 TWIN_FILE.replace(ENTRY, "") + "#if 0\nvoid f(void) {\n" + ENTRY + "}\n#endif\n"):
        write_twins(tmp_path, text)
        code, out = twin_finding_rerun(tmp_path, capsys)
        assert code == 1, text
    # an entry that is active, outside the initializer, is no registration either
    write_twins(tmp_path, TWIN_FILE.replace(ENTRY, "") + "const Ps1FnTwin other[] = {\n" + ENTRY + "};\n")
    code, out = twin_finding_rerun(tmp_path, capsys)
    assert code == 1


UNIT_CAST = """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void run(Rec *r) { ((RecFn *)D_80100100[r->f08])(r); }
"""


def test_a_twin_excuses_a_ps1_fn_call_not_an_explicit_cast(tmp_path, capsys):
    """Only PS1_FN selects a twin on the PC: the same table called through a plain cast stays a finding."""
    code, out = twin_finding(tmp_path, capsys, TWIN_FILE, unit=UNIT_CAST)
    assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    # the same fntwins.c with the PS1_FN call is clean (the positive test above), and a unit with both reports the cast only
    both = UNIT_CAST.replace("void run(", "void run2(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }\nvoid run(")
    other = tmp_path / "b"
    other.mkdir()
    code, out = twin_finding(other, capsys, TWIN_FILE, unit=both)
    assert code == 1 and "1 mismatch" in out


LOCAL_UNITS = {
    "initializer": "void run(Rec *r) { RecFn *f = PS1_FN(RecFn, D_80100100[r->f08]); f(r); }",
    "assignment": "void run(Rec *r) { RecFn *f; f = PS1_FN(RecFn, D_80100100[r->f08]); f(r); }",
}
LOCAL_HEAD = """
typedef void OtherFn(u8 *);
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
"""


def local_case(tmp_path, capsys, run_src, twins):
    """The table called through `run_src` (a local holding the PS1_FN result), main's handler of another type: (code, output);
    with `twins` the supported twin of the call type is registered."""
    elf, main_elf = main_target_case(tmp_path, "void func_8001DEDC(void) {}\n", LOCAL_HEAD + run_src)
    if twins:
        write_twins(tmp_path, TWIN_FILE)
    code, out, _ = run(tmp_path, capsys, elf, "--main-elf", str(main_elf))
    return code, out


def test_a_ps1_fn_result_through_a_local_is_still_resolved(tmp_path, capsys):
    """RecFn *f = PS1_FN(...); f(r) and f = PS1_FN(...); f(r) read the same table as the direct call: an incompatible handler is a finding."""
    for i, (how, src) in enumerate(LOCAL_UNITS.items()):
        d = tmp_path / how
        d.mkdir()
        code, out = local_case(d, capsys, src, twins=False)
        assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out, how


def test_a_supported_twin_excuses_a_ps1_fn_call_through_a_local(tmp_path, capsys):
    for how, src in LOCAL_UNITS.items():
        d = tmp_path / how
        d.mkdir()
        code, out = local_case(d, capsys, src, twins=True)
        assert code == 0, (how, out)


def test_a_mixed_local_excuses_only_the_ps1_fn_path(tmp_path, capsys):
    """One local assigned by PS1_FN and by a plain cast of the same table: the cast path stays a finding, twin or not."""
    mixed = "void run(Rec *r) { RecFn *f; f = PS1_FN(RecFn, D_80100100[r->f08]); if (r->f08 == 1) { f = (RecFn *)D_80100100[1]; } f(r); }"
    code, out = local_case(tmp_path, capsys, mixed, twins=True)
    assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out
    # a PS1_FN of another type through a local of the call type selects another twin: no excuse for this call type
    other = tmp_path / "o"
    other.mkdir()
    wrong = "void run(Rec *r) { RecFn *f = (RecFn *)PS1_FN(OtherFn, D_80100100[r->f08]); f(r); }"
    code, out = local_case(other, capsys, wrong, twins=True)
    assert code == 1 and "func_8001DEDC" in out


SHARED_ADDR = {
    # the plain-cast initializer, then a PS1_FN assignment of the same address local (the r3 review's body)
    "cast first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; RecFn *f = (RecFn *)addr; if (r->f08) { f = PS1_FN(RecFn, addr); } f(r); }",
    # the PS1_FN assignment first, the plain cast after it
    "ps1fn first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; RecFn *f; f = PS1_FN(RecFn, addr); if (r->f08) { f = (RecFn *)addr; } f(r); }",
    # the same through an alias local between the address and the cast
    "alias, cast first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; u32 a2 = addr; RecFn *f = (RecFn *)a2; if (r->f08) { f = PS1_FN(RecFn, addr); } f(r); }",
    "alias, ps1fn first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; u32 a2 = addr; RecFn *f; f = PS1_FN(RecFn, a2); if (r->f08) { f = (RecFn *)addr; } f(r); }",
    "alias on both": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; u32 a2 = addr; RecFn *f = (RecFn *)a2; if (r->f08) { f = PS1_FN(RecFn, a2); } f(r); }",
}


def test_a_shared_address_local_keeps_the_plain_cast_path(tmp_path, capsys):
    """One u32 local feeding both a plain-cast path and a PS1_FN path of the call: the plain path is a finding in either assignment
    order, directly or through an alias local, with the supported twin registered (the exemption is per path, not per local)."""
    for how, src in SHARED_ADDR.items():
        d = tmp_path / how.replace(", ", "_").replace(" ", "_")
        d.mkdir()
        code, out = local_case(d, capsys, src, twins=True)
        assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out, how


def test_a_shared_table_pointer_local_keeps_the_plain_cast_path(tmp_path, capsys):
    """The same collapse through a table pointer local (tables(), not just the address word): the pointer feeds a plain-cast path and a
    PS1_FN path, in either order, with the supported twin registered."""
    cases = {
        "cast first": "void run(Rec *r) { u32 *t = (u32 *)D_80100100; RecFn *f = (RecFn *)t[r->f08]; if (r->f08) { f = PS1_FN(RecFn, t[1]); } f(r); }",
        "ps1fn first": "void run(Rec *r) { u32 *t = (u32 *)D_80100100; RecFn *f; f = PS1_FN(RecFn, t[1]); if (r->f08) { f = (RecFn *)t[r->f08]; } f(r); }",
    }
    for how, src in cases.items():
        d = tmp_path / how.replace(" ", "_")
        d.mkdir()
        code, out = local_case(d, capsys, src, twins=True)
        assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out, how


def test_a_shared_address_local_with_only_ps1_fn_paths_is_excused(tmp_path, capsys):
    """The same shared local when every path is a PS1_FN of the call type: clean with the twin (the fix removes no exemption)."""
    both = ("void run(Rec *r) { u32 addr = D_80100100[r->f08]; u32 a2 = addr; RecFn *f = PS1_FN(RecFn, a2); "
            "if (r->f08) { f = PS1_FN(RecFn, addr); } f(r); }")
    code, out = local_case(tmp_path, capsys, both, twins=True)
    assert code == 0, out


CHAIN = "u32 a1 = addr; u32 a2 = a1; u32 a3 = a2; u32 a4 = a3; u32 a5 = a4; u32 a6 = a5; u32 a7 = a6; u32 a8 = a7; "
UNSUPPORTED_SIBLING = {
    # the r4 review's body: a short plain-cast assignment, and a PS1_FN one whose alias chain exceeds the resolver's depth
    "over-depth, cast first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; " + CHAIN +
                              "RecFn *f = (RecFn *)addr; if (r->f08) { f = PS1_FN(RecFn, a8); } f(r); }",
    "over-depth, cast last": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; " + CHAIN +
                             "RecFn *f = PS1_FN(RecFn, a8); if (r->f08) { f = (RecFn *)addr; } f(r); }",
    "over-depth, assigned first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; " + CHAIN +
                                  "RecFn *f; f = (RecFn *)addr; if (r->f08) { f = PS1_FN(RecFn, a8); } f(r); }",
    "over-depth in the initializer": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; " + CHAIN +
                                     "RecFn *f = PS1_FN(RecFn, a8); if (r->f08) { f = (RecFn *)addr; } f(r); }",
    # the sibling is an expression the resolver does not support at all
    "unsupported expression": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; RecFn *f = (RecFn *)addr; if (r->f08) { f = (RecFn *)(addr + 4); } f(r); }",
    "unsupported expression first": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; RecFn *f = (RecFn *)(addr + 4); if (r->f08) { f = (RecFn *)addr; } f(r); }",
    # the same on the address local itself: one alternative of `addr` is unsupported, the other reads the table
    "unsupported address alternative": "void run(Rec *r) { u32 addr = D_80100100[r->f08]; if (r->f08) { addr = (u32)(r + 1); } RecFn *f = (RecFn *)addr; f(r); }",
    # and on a table pointer local (tables())
    "unsupported table alternative": "void run(Rec *r) { u32 *t = (u32 *)D_80100100; if (r->f08) { t = (u32 *)(r + 1); } RecFn *f = (RecFn *)t[1]; f(r); }",
}


def test_an_unsupported_alternative_keeps_the_resolved_siblings(tmp_path, capsys):
    """One alternative assignment the resolver cannot follow (over the depth limit, or an expression it does not support) drops only
    its own path: a resolvable plain-cast sibling is still a finding, in either order, with and without a registered twin."""
    for twins in (False, True):
        for how, src in UNSUPPORTED_SIBLING.items():
            d = tmp_path / f"{int(twins)}{how.replace(' ', '_').replace(',', '')}"
            d.mkdir()
            code, out = local_case(d, capsys, src, twins=twins)
            assert code == 1 and "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out, (how, twins, out)


def test_a_local_with_only_unsupported_alternatives_stays_unresolved(tmp_path, capsys):
    """Every alternative unsupported: the site resolves nothing (no finding), the function stays in the unresolved list."""
    src = "void run(Rec *r) { u32 addr = (u32)(r + 1); RecFn *f = (RecFn *)addr; if (r->f08) { f = (RecFn *)(addr + 4); } f(r); }"
    code, out = local_case(tmp_path, capsys, src, twins=False)
    assert code == 0 and "func_8001DEDC (definition" not in out, out


def compile_twin(tmp_path, twin_type):
    """gcc -fsyntax-only of a pc_fn_twins registration of a twin of `twin_type`, with the real headers: (exit code, stderr)."""
    src = tmp_path / "t.c"
    src.write_text('#include "common.h"\n#include "ovl/stgrec.h"\n#include "fntwins.h"\n'
                   f"void tw({twin_type} *a) {{ (void)a; }}\nvoid orig(void) {{}}\n"
                   "const Ps1FnTwin pc_fn_twins[] = { PS1_FN_TWIN(orig, tw), };\n")
    r = subprocess.run(["gcc", "-m64", "-fsyntax-only", "-funsigned-char", "-DVERSION_PC", "-Iinclude", "-Isrc/pc/runtime", str(src)],
                       cwd=ROOT, capture_output=True, text=True)
    return r.returncode, r.stderr


def test_a_twin_registration_of_a_type_without_a_kind_does_not_compile(tmp_path):
    """PS1_FN_TWIN: a kind-0 twin would be installed and never selected, so it is an error at compile time (the supported types compile)."""
    for ok in ("StgRec", "s32"):
        assert compile_twin(tmp_path, ok)[0] == 0, ok
    code, err = compile_twin(tmp_path, "u8")
    assert code != 0 and "is negative" in err


# --- --range ---------------------------------------------------------------------------------------

def git_in(tmp_path, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tmp_path, capture_output=True, text=True, check=True).stdout


def commit_all(tmp_path, msg):
    git_in(tmp_path, "add", "-A")
    git_in(tmp_path, "commit", "-q", "-m", msg)
    return git_in(tmp_path, "rev-parse", "HEAD").strip()


RANGE_BASE_SRC = """
typedef void OtherFn(u8 *);
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(Rec *arg0) {}
void old_dispatch(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
"""


def range_case(tmp_path, capsys, new_src, *extra):
    """Commit RANGE_BASE_SRC, then new_src; run --range over the two. (exit code, stdout)."""
    tree(tmp_path, RANGE_BASE_SRC)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    (tmp_path / "src" / "ovl" / "stzz" / "text.c").write_text('#include "common.h"\n' + new_src)
    head = commit_all(tmp_path, "head")
    elf = table_elf(tmp_path)
    code = tablecheck.main(["--root", str(tmp_path), "--elf", str(elf), "--range", base, head, *extra])
    return code, capsys.readouterr().out


def test_range_over_a_clean_change_is_clean(tmp_path, capsys):
    code, out = range_case(tmp_path, capsys, RANGE_BASE_SRC.replace("void func_80100008(Rec *arg0) {}", "void func_80100008(Rec *arg0) { arg0->f08 = 1; }"))
    assert code == 0 and "clean" in out


def test_range_reports_a_changed_handler_of_another_type_and_only_that_one(tmp_path, capsys):
    # func_80100010 is already wrong in the base and not in the range: not reported
    src = RANGE_BASE_SRC.replace("void func_80100010(Rec *arg0) {}", "void func_80100010(u8 *arg0) {}")
    src = src.replace("void func_80100008(Rec *arg0) {}", "void func_80100008(u8 *arg0) {}")
    tree(tmp_path, src)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    (tmp_path / "src" / "ovl" / "stzz" / "text.c").write_text('#include "common.h"\n' + src.replace(
        "void func_80100008(u8 *arg0) {}", "void func_80100008(u8 *arg0) { arg0[0] = 1; }"))
    head = commit_all(tmp_path, "head")
    code = tablecheck.main(["--root", str(tmp_path), "--elf", str(table_elf(tmp_path)), "--range", base, head])
    out = capsys.readouterr().out
    assert code == 1
    assert "func_80100008 (definition void (u8 *)) is called through D_80100100 as void (Rec *)" in out
    assert "func_80100010" not in out
    assert len([ln for ln in out.splitlines() if "is called through" in ln]) == 1


def test_range_reports_a_new_dispatcher_calling_through_another_type(tmp_path, capsys):
    code, out = range_case(tmp_path, capsys, RANGE_BASE_SRC +
                           "void new_dispatch(Rec *r) { PS1_FN(OtherFn, D_80100100[r->f08])((u8 *)r); }\n")
    assert code == 1
    assert out.count("[call in new_dispatch at ") == 3 and "old_dispatch" not in out


def test_range_with_only_an_unrelated_declaration_changed_is_clean(tmp_path, capsys):
    # the unit is checked whole (an extern changed), and is clean
    code, out = range_case(tmp_path, capsys, RANGE_BASE_SRC + "extern u32 D_80100200[];\n")
    assert code == 0 and "clean" in out


# a unit whose func_80100010 takes u8 * (the table calls Rec *) and whose table entry 2 is changed from func_80100000 to it
TABLE_BASE_SRC = """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(u8 *arg0) {}
u32 D_80100100[] = { (u32)func_80100000, (u32)func_80100008, (u32)func_80100000 };
void old_dispatch(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
"""


def table_range(tmp_path, capsys, new_src, header=None, extra_files=None):
    """Commit TABLE_BASE_SRC (the ELF of the head has the table A, B, C), then new_src and, when given, a new include/common.h text."""
    tree(tmp_path, TABLE_BASE_SRC)
    for rel, text in (extra_files or {}).items():
        (tmp_path / rel).write_text(text)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    (tmp_path / "src" / "ovl" / "stzz" / "text.c").write_text('#include "common.h"\n' + new_src)
    if header is not None:
        (tmp_path / "include" / "common.h").write_text(header)
    head = commit_all(tmp_path, "head")
    code = tablecheck.main(["--root", str(tmp_path), "--elf", str(table_elf(tmp_path)), "--range", base, head])
    return code, capsys.readouterr().out


def test_range_reports_a_table_entry_changed_to_an_incompatible_handler(tmp_path, capsys):
    # only the table text changes: no handler and no dispatcher is touched, the finding is the table's
    code, out = table_range(tmp_path, capsys, TABLE_BASE_SRC.replace(
        "(u32)func_80100008, (u32)func_80100000 }", "(u32)func_80100008, (u32)func_80100010 }"))
    assert code == 1
    assert "func_80100010 (definition void (u8 *)) is called through D_80100100 as void (Rec *)" in out


def test_range_with_a_comment_or_asm_line_changed_in_the_unit_is_not_checked_whole(tmp_path, capsys):
    # func_80100010 is wrong in the base (the table is the ELF's); a comment, a blank line and an INCLUDE_ASM line are no change
    code, out = table_range(tmp_path, capsys, TABLE_BASE_SRC.replace("u32 D_80100100[] =", "/* the table */\n\nINCLUDE_ASM(\"x\", func_80100020);\nu32 D_80100100[] ="))
    assert code == 0 and "clean" in out


def test_range_reports_a_header_typedef_changed_under_the_dispatcher(tmp_path, capsys):
    # the dispatch type changes in the header only: every handler of Rec * is now the wrong type
    code, out = table_range(tmp_path, capsys, TABLE_BASE_SRC, header=COMMON_H.replace("typedef void RecFn(Rec *);", "typedef void RecFn(u8 *);"))
    assert code == 1
    assert "func_80100000 (definition void (Rec *)) is called through D_80100100 as void (u8 *)" in out


def test_range_with_a_header_comment_or_an_unincluded_header_changed_is_clean(tmp_path, capsys):
    # a comment in the included header and a typedef change in a header the unit does not include: nothing to check
    code, out = table_range(tmp_path, capsys, TABLE_BASE_SRC, header=COMMON_H + "/* a comment */\n",
                            extra_files={"include/other.h": "typedef void RecFn(Rec *);\n"})
    assert code == 0 and "clean" in out
    (tmp_path / "include" / "other.h").write_text("typedef void RecFn(u8 *);\n")
    head = commit_all(tmp_path, "other")
    assert tablecheck.main(["--root", str(tmp_path), "--elf", str(table_elf(tmp_path)), "--range", "HEAD~1", head]) == 0


def test_range_follows_a_header_through_another_header(tmp_path, capsys):
    # common.h includes inner.h which holds the dispatch typedef; the unit includes only common.h
    inner = "typedef void RecFn(Rec *);\n"
    outer = COMMON_H.replace("typedef void RecFn(Rec *);\n", '#include "inner.h"\n')
    tree(tmp_path, TABLE_BASE_SRC)
    (tmp_path / "include" / "common.h").write_text(outer)
    (tmp_path / "include" / "inner.h").write_text(inner)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    (tmp_path / "include" / "inner.h").write_text("typedef void RecFn(u8 *);\n")
    head = commit_all(tmp_path, "head")
    code = tablecheck.main(["--root", str(tmp_path), "--elf", str(table_elf(tmp_path)), "--range", base, head])
    assert code == 1 and "func_80100000 (definition void (Rec *)) is called through D_80100100 as void (u8 *)" in capsys.readouterr().out


TWIN_H_MACRO = "#define PS1_FN_TWIN(fn, twin) {(void (*)(void))(fn), PS1_FN_KIND_OF(&twin), (void (*)(void))(twin)}\n"


def test_range_with_only_the_twin_header_changed_checks_every_unit(tmp_path, capsys):
    """A header whose only includer is src/pc/runtime/fntwins.c changes what the registry registers: the range is checked whole (every unit,
    as for a change to fntwins.c itself) and reports the main handler the twin no longer excuses."""
    elf, main_elf = main_target_case(tmp_path, "void func_8001DEDC(void) {}\n")
    write_twins(tmp_path, TWIN_FILE.replace(TWIN_H_MACRO, '#include "fntwins.h"\n'))
    (tmp_path / "src" / "pc" / "runtime" / "fntwins.h").write_text(TWIN_H_MACRO)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    # the registrations as the PC preprocessor leaves them: with the new macro the initializer holds no entry
    (tmp_path / "src" / "pc" / "runtime" / "fntwins.h").write_text("#define PS1_FN_TWIN(fn, twin)\n")
    head = commit_all(tmp_path, "head")
    clean = tablecheck.main(["--root", str(tmp_path), "--unit", "stzz", "--elf", str(elf), "--main-elf", str(main_elf), "--range", base, base])
    capsys.readouterr()
    assert clean == 0
    code = tablecheck.main(["--root", str(tmp_path), "--unit", "stzz", "--elf", str(elf), "--main-elf", str(main_elf), "--range", base, head])
    out = capsys.readouterr().out
    assert code == 1, out
    assert "func_8001DEDC (definition void (void)) is called through D_80100100 as void (Rec *)" in out


def test_residue_ignores_functions_comments_and_asm_lines():
    text = "/* c */\nextern u32 D;\nINCLUDE_ASM(\"a\", f);\nvoid f(void) { /* x */ }\n\nu32 T[] = { 1 }; // t\n"
    assert tablecheck.residue(text) == ["extern u32 D;", "u32 T[] = { 1 };"]


def test_range_without_head_reads_the_working_tree(tmp_path, capsys):
    tree(tmp_path, RANGE_BASE_SRC)
    git_in(tmp_path, "init", "-q")
    base = commit_all(tmp_path, "base")
    (tmp_path / "src" / "ovl" / "stzz" / "text.c").write_text('#include "common.h"\n' + RANGE_BASE_SRC.replace(
        "void func_80100000(Rec *arg0) {}", "void func_80100000(void) {}"))
    code = tablecheck.main(["--root", str(tmp_path), "--elf", str(table_elf(tmp_path)), "--range", base])
    assert code == 1 and "func_80100000 (definition void (void))" in capsys.readouterr().out


def test_range_errors(tmp_path, capsys):
    tree(tmp_path, RANGE_BASE_SRC)
    git_in(tmp_path, "init", "-q")
    commit_all(tmp_path, "base")
    assert tablecheck.main(["--root", str(tmp_path), "--range", "nosuchrev"]) == 2
    assert tablecheck.main(["--root", str(tmp_path), "--range", "HEAD", "--funcs", "f"]) == 2


def test_function_blocks_finds_definitions_of_every_shape():
    text = ('#include "x.h"\nINCLUDE_ASM(a, b);\nextern u32 D_1[];\nvoid empty(void) {}\n'
            "static const u32 tbl[] = {\n    1,\n};\ntypedef struct {\n    int a;\n} T;\n"
            "void f(Rec *a,\n       s32 b) {\n    if (a) {\n        b++;\n    }\n}\nvoid proto(void);\n"
            "#ifdef NON_MATCHING\nvoid g(void) {\n}\n#endif\n")
    blocks = tablecheck.function_blocks(text)
    assert sorted(blocks) == ["empty", "f", "g"] and "b++" in blocks["f"] and blocks["f"].startswith("void f(Rec *a,")


CONSENSUS_SRC = """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(u8 *arg0) {}
void run(Rec *r) { }
"""


def test_consensus_is_off_by_default(tmp_path, capsys):
    tree(tmp_path, CONSENSUS_SRC)
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path))
    assert code == 0 and "consensus" not in out


def test_consensus_names_the_minority_of_an_uncalled_table(tmp_path, capsys):
    tree(tmp_path, CONSENSUS_SRC)
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus")
    assert code == 1
    assert ("src/ovl/stzz/text.c:6: func_80100010 (definition void (u8 *)) is in D_80100100+0x8, "
            "whose other handlers have type void (Rec *) (func_80100000 func_80100008) [consensus]") in out
    assert "func_80100000 (" not in out and "[tie]" not in out
    assert "1 consensus finding(s)" in out


def test_consensus_agreeing_table_is_clean(tmp_path, capsys):
    tree(tmp_path, CONSENSUS_SRC.replace("u8 *arg0", "Rec *arg0"))
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus")
    assert code == 0 and "clean" in out


def test_consensus_a_tie_is_marked_and_names_the_later_group(tmp_path, capsys):
    tree(tmp_path, CONSENSUS_SRC.replace("void func_80100008(Rec *arg0) {}\n", ""))
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path, words=(A, C)), "--consensus")
    assert code == 1 and "func_80100010 (definition void (u8 *))" in out and "[tie]" in out
    assert "func_80100000 (" not in out


def test_consensus_ignores_asm_handlers_and_same_type_spelled_differently(tmp_path, capsys):
    """A handler with no C definition (asm) has no type to disagree with; a typedef'd pointee is the same type."""
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
typedef Rec RecAlias;
void func_80100010(RecAlias *arg0) {}
void run(Rec *r) { }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus")
    assert code == 0 and "clean" in out


def test_consensus_leaves_a_call_finding_alone_and_skips_resolved_tables(tmp_path, capsys):
    """The call check already names func_80100010 (called as RecFn); the consensus does not repeat it, and a table whose
    every word is resolved is not a consensus table at all."""
    tree(tmp_path, """
extern u32 D_80100100[];
void func_80100000(Rec *arg0) {}
void func_80100008(Rec *arg0) {}
void func_80100010(u8 *arg0) {}
void run(Rec *r) { PS1_FN(RecFn, D_80100100[r->f08])(r); }
""")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus")
    assert code == 1 and "func_80100010 (definition void (u8 *)) is called through D_80100100" in out
    assert "[consensus]" not in out and "0 consensus" not in out.replace("0 consensus finding(s)", "")


def test_consensus_in_json_and_with_funcs_filter(tmp_path, capsys):
    tree(tmp_path, CONSENSUS_SRC)
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus", "--json")
    data = json.loads(out)
    assert code == 1 and data["findings"] == []
    (f,) = data["consensus"]
    assert (f["func"], f["table"], f["word"], f["majority"], f["agree"], f["tie"], f["unit"]) == (
        "func_80100010", "D_80100100", "D_80100100+0x8", "void (Rec *)", ["func_80100000", "func_80100008"], False, "stzz")
    code, out, _ = run(tmp_path, capsys, table_elf(tmp_path), "--consensus", "--funcs", "func_80100000")
    assert code == 0 and "clean" in out
