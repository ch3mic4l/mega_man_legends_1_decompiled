"""tools/subreclint.py: the sub-record typing lint, on a throwaway repository with synthetic C and synthetic opcodes (no game bytes)."""
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import subreclint  # noqa: E402

HDR = ("typedef struct {\n    u8 kind;\n    u8 f1;\n    s16 cnt;\n    u16 ucnt;\n    s16 pad6;\n    s32 w8;\n} Rec;\nPS1_LAYOUT(Rec, 0xC);\n")
BASE_C = ('#include "rec.h"\n'
          "void rd1(u8 *r) {\n    g(*(s16 *)((u8 *)r + 0x2)); /* PS1-layout */\n}\n"
          "void rd2(u8 *r) {\n    g(*(u16 *)((u8 *)r + 0x4)); /* PS1-layout */\n}\n"
          "void rd3(u8 *r) {\n    g(*(u32 *)((u8 *)r + 0x8)); /* PS1-layout */\n}\n")
TIP_C = ('#include "rec.h"\n'
         "void rd1(Rec *r) {\n    g(r->cnt);\n}\n"
         "void rd2(Rec *r) {\n    g(r->ucnt);\n}\n"
         "void rd3(u8 *r) {\n    g(*(u32 *)((u8 *)r + 0x8)); /* PS1-layout */\n}\n")


def enc(name, off, base=4):
    code = {v[0]: k for k, v in subreclint.LOADS.items()}
    code.update({v[0]: k for k, v in subreclint.STORES.items()})
    return struct.pack("<I", (code[name] << 26) | (base << 21) | (2 << 16) | (off & 0xFFFF))


class FakeObjects:
    def __init__(self, table):
        self.table = {k: subreclint.decode_ops(b"".join(enc(*o) for o in v), 0) for k, v in table.items()}

    def funcs(self, path):
        return self.table


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def commit(repo, files, msg):
    for path, text in files.items():
        p = repo / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", msg)
    return git(repo, "rev-parse", "HEAD")


def repo_with(tmp_path, tip_files):
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": HDR, "src/ovl/zz/a.c": BASE_C}, "base")
    tip = commit(repo, tip_files, "tip")
    return repo, base, tip


def findings(repo, base, tip, table):
    out = []
    subreclint.range_findings(subreclint.Git(str(repo)), base, tip, FakeObjects(table), out)
    return out


def test_selftest_passes(capsys):
    assert subreclint.selftest() == 0
    assert "0 fail" in capsys.readouterr().out


def test_every_accepted_form_has_a_negative_control():
    for form, accept, negative in subreclint.ACCEPTED:
        assert accept.startswith("accept_") and negative.startswith("neg_"), form


def test_decode_skips_stack_and_gp_and_normalises_lwl():
    ops = subreclint.decode_ops(enc("lh", 2) + enc("lw", 0x10, base=29) + enc("lw", 0x10, base=28) + enc("lwl", 0x0B), 0x100)
    assert [(o.name, o.off, o.addr) for o in ops] == [("lh", 2, 0x100), ("lwl", 8, 0x10C)]


def test_shared_type_right_opcodes_is_clean(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    assert findings(repo, base, tip, {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]}) == []


def test_lhu_on_signed_field_is_a_sign_finding(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    out = findings(repo, base, tip, {"rd1": [("lhu", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert len(out) == 1 and out[0].startswith("src/ovl/zz/a.c:3 Rec.cnt +0x2 lhu sign:"), out


def test_signed_word_view_replaced_by_unsigned_field_is_cast_sign(tmp_path):
    tip_c = TIP_C.replace("void rd3(u8 *r) {\n    g(*(u32 *)((u8 *)r + 0x8)); /* PS1-layout */",
                          "void rd3(Rec *r) {\n    g(r->w8);")
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": tip_c})
    out = findings(repo, base, tip, {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert len(out) == 1 and " lw cast-sign: declared s32" in out[0], out


def test_no_opcode_at_offset_is_unproven_never_a_pass(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    out = findings(repo, base, tip, {"rd1": [("lh", 0x40)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert len(out) == 1 and " unproven: " in out[0], out


def test_missing_symbol_is_unproven(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    out = findings(repo, base, tip, {"rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert len(out) == 1 and "no symbol rd1" in out[0], out


LOCAL_C = ('#include "rec.h"\n'
           "typedef struct {\n    s16 a;\n    u8 b;\n    u8 pad3;\n} Loc;\nPS1_LAYOUT(Loc, 4);\n"
           "void r1(Loc *p) {\n    g(p->a, p->b);\n}\n"
           "void r2(Loc *p) {\n    g(p->a);\n}\n"
           "void w1(Loc *p) {\n    p->b = 0;\n}\n")


def test_m33_new_field_needs_two_distinct_readers(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": LOCAL_C})
    out = findings(repo, base, tip, {"r1": [("lh", 0), ("lbu", 2)], "r2": [("lh", 0)], "w1": [("sb", 2)]})
    # a: two readers (r1, r2) -> clean; b: r1 reads, w1 only stores -> M33; pad3 is padding
    assert len(out) == 1 and out[0].startswith("src/ovl/zz/b.c:4 Loc.b +0x2 lbu M33: 1 reading function(s) (r1)"), out


def test_m33_repeat_in_one_function_does_not_count(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": LOCAL_C})
    out = findings(repo, base, tip, {"r1": [("lh", 0), ("lh", 0), ("lbu", 2)], "r2": [("sh", 0)], "w1": [("lbu", 2)]})
    assert any("Loc.a +0x0 lh M33: 1 reading function(s) (r1)" in x for x in out), out


def test_m33_wrong_signedness_reader_does_not_count(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": LOCAL_C})
    out = findings(repo, base, tip, {"r1": [("lh", 0), ("lbu", 2)], "r2": [("lhu", 0)], "w1": [("lbu", 2)]})
    assert any("Loc.a +0x0 lh M33" in x for x in out), out


def test_cli_refuses_when_head_is_not_tip(tmp_path, capsys):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    git(repo, "checkout", "-q", base)
    assert subreclint.main(["--range", f"{base}..{tip}", "--root", str(repo)]) == 2
    assert "is not TIP" in capsys.readouterr().err


def test_cli_missing_elf_is_a_tool_error(tmp_path, capsys):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    assert subreclint.main(["--range", f"{base}..{tip}", "--root", str(repo)]) == 2
    assert "missing (build TIP first)" in capsys.readouterr().err


def test_region_made_of_regions_dims_and_ps1_branch_lay_out():
    hdr = ("#define REG_A \\\n    u8 kind; /* 0x0 */ \\\n    u8 f1;\n#define REG_B \\\n    s16 cnt;\n#define REG_AB \\\n    REG_A \\\n    REG_B\n"
           "typedef struct {\n    REG_AB\n#ifdef VERSION_PC\n    void *p;\n    u8 pcpad[0x10];\n#else\n    u32 p;\n#endif\n"
           "    u8 pad8[0x10 - 0x8];\n} Big;\nPS1_LAYOUT(Big, 0x10);\n")
    db = subreclint.typedb([hdr], "")
    rec = db.t["Big"]
    assert not rec.get("bad") and rec["size"] == 0x10
    assert rec["members"]["cnt"][2] == 2 and rec["members"]["p"][:3] == ("u32", None, 4) and "pcpad" not in rec["members"]
    assert rec["members"]["pad8"][1:] == (8, 8, 8)


RENAME_BASE = ('#include "rec.h"\n'
               "typedef struct {\n    s16 f0;\n    s16 f2;\n} OldSub;\n"
               "void tick(u8 *o) {\n    OldSub *s = (OldSub *)((u8 *)o + 0x40);\n    s->f2--;\n}\n")
RENAME_TIP = ('#include "rec.h"\n'
              "typedef struct {\n    s16 f0;\n    s16 countdown;\n} NewSub;\n"
              "void tick(u8 *o) {\n    NewSub *s = (NewSub *)((u8 *)o + 0x40);\n    s->countdown--;\n}\n")


def test_a_renamed_field_at_the_same_slot_is_not_a_new_site(tmp_path):
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": HDR, "src/ovl/zz/c.c": RENAME_BASE}, "base")
    tip = commit(repo, {"src/ovl/zz/c.c": RENAME_TIP}, "tip")
    # the BASE code already loaded it with lhu: inherited, not this range's; the type's slots are unchanged (no M33 either)
    assert findings(repo, base, tip, {"tick": [("lhu", 0x42), ("sh", 0x42)]}) == []


def test_a_pure_store_is_not_charged_with_a_load_of_the_offset(tmp_path):
    tip_c = TIP_C.replace("g(r->cnt);", "r->cnt = h(r);")
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": tip_c})
    assert findings(repo, base, tip, {"rd1": [("lhu", 2), ("sh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]}) == []


ADDR_C = ('#include "rec.h"\n'
          "typedef struct {\n    s16 m[4];\n} Mat;\nPS1_LAYOUT(Mat, 8);\n"
          "void a1(Mat *p) {\n    h(&p->m);\n}\n"
          "void a2(Mat *p) {\n    h(&p->m);\n}\n")


def test_an_aggregate_used_only_by_address_is_unproven_not_m33(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/d.c": ADDR_C})
    out = findings(repo, base, tip, {"a1": [], "a2": []})
    assert len(out) == 1 and " Mat.m +0x0 - unproven: 0 reading function(s) (none); its address is taken in a1, a2" in out[0], out


def test_a_partial_record_is_trusted_only_when_its_offset_asserts_agree():
    good = ("typedef struct {\n    u8 a;\n    s16 b;\n} P;\nSTATIC_ASSERT(sizeof(P) == 0x10, p_partial_end);\nSTATIC_ASSERT(STG_OFF(P, b) == 2, p_b);\n")
    db = subreclint.typedb([good], "")
    assert not db.t["P"].get("bad") and db.t["P"]["checked"] == 1
    bad = good.replace("STG_OFF(P, b) == 2", "STG_OFF(P, b) == 4")
    assert subreclint.typedb([bad], "").t["P"].get("bad")
    larger = good.replace("== 0x10", "== 2")           # computed 4 > asserted 2: never trusted
    assert subreclint.typedb([larger], "").t["P"].get("bad")


STORE_BASE = ('#include "rec.h"\n'
              "void st(u8 *r) {\n    *(s16 *)((u8 *)r + 0x4) = 1; /* PS1-layout */\n}\n"
              "void ld(Rec *r) {\n    g(r->ucnt);\n}\n")
STORE_TIP = STORE_BASE.replace("void st(u8 *r) {\n    *(s16 *)((u8 *)r + 0x4) = 1; /* PS1-layout */", "void st(Rec *r) {\n    r->ucnt = 1;")


def _store_repo(tmp_path):
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": HDR, "src/ovl/zz/e.c": STORE_BASE}, "base")
    return repo, base, commit(repo, {"src/ovl/zz/e.c": STORE_TIP}, "tip")


def test_a_store_over_a_view_of_the_other_signedness_is_waived_by_a_proving_load(tmp_path):
    repo, base, tip = _store_repo(tmp_path)
    assert findings(repo, base, tip, {"st": [("sh", 4)], "ld": [("lhu", 4)]}) == []


def test_a_store_over_a_view_of_the_other_signedness_without_a_proving_load_is_cast_sign(tmp_path):
    repo, base, tip = _store_repo(tmp_path)
    out = findings(repo, base, tip, {"st": [("sh", 4)], "ld": [("lh", 4)]})
    assert len(out) == 1 and " cast-sign: declared u16, replaced *(s16 *)((u8 *)r + 0x4) (BASE s16)" in out[0], out


def test_a_scalar_pointer_view_is_a_kept_raw_reader():
    db = subreclint.typedb([HDR], "")
    f = subreclint.Func("f", "void f(u8 *rec) {\n    u16 *p = (u16 *)((u8 *)rec + 0xBC);\n    g(p[2]);\n}", 1, db)
    raw = [x for x in f.all_accesses() if x.raw and not x.why]
    assert [(sorted(subreclint.candidates(x)), x.width, x.signed, x.store) for x in raw] == [([4, 0xC0], 2, False, False)]


def test_a_comment_line_inside_a_region_does_not_end_it():
    hdr = ("#define REG \\\n    u8 a; \\\n    /* a note that runs \\\n     * over two lines */ \\\n    s16 b; /* 0x2 */ \\\n    u32 c;\n"
           "typedef struct {\n    REG\n} T3;\nPS1_LAYOUT(T3, 8);\n")
    rec = subreclint.typedb([hdr], "").t["T3"]
    assert not rec.get("bad") and rec["members"]["c"][2] == 4
