"""tools/subreclint.py: the sub-record typing lint, on a throwaway repository with synthetic C and synthetic opcodes (no game bytes)."""
import struct
import subprocess
import sys
from pathlib import Path

import pytest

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


def test_a_store_over_a_view_of_the_other_signedness_is_cast_sign_even_with_a_proving_load(tmp_path):
    # retrotool28 (strict): the load in ld proves the FIELD is u16, not that st may turn its s16 store into a u16 one
    repo, base, tip = _store_repo(tmp_path)
    out = findings(repo, base, tip, {"st": [("sh", 4)], "ld": [("lhu", 4)]})
    assert len(out) == 1 and " sh cast-sign: declared u16, replaced *(s16 *)((u8 *)r + 0x4) (BASE s16): keep the access raw" in out[0], out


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


def test_m33_unrelated_raw_packet_readers_do_not_count(tmp_path):
    text = ('typedef struct {\n    s16 value;\n} NewRec;\n'
            'void store(NewRec *r) {\n    r->value = 0;\n}\n'
            'void a(u8 *packet) {\n    g(*(s16 *)((u8 *)packet + 0));\n}\n'
            'void b(u8 *packet) {\n    g(*(s16 *)((u8 *)packet + 0));\n}\n')
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": text})
    out = findings(repo, base, tip, {"store": [("sh", 0)], "a": [("lh", 0)], "b": [("lh", 0)]})
    assert any('NewRec.value +0x0 lh M33: 0 reading' in x for x in out), out


def test_m33_raw_record_readers_require_record_and_register(tmp_path):
    text = ('typedef struct {\n    s16 value;\n} NewRec;\n'
            'void a(NewRec *r) {\n    g(*(s16 *)((u8 *)r + 0));\n}\n'
            'void b(NewRec *r) {\n    g(*(s16 *)((u8 *)r + 0));\n}\n')
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": text})
    assert findings(repo, base, tip, {"a": [("lh", 0)], "b": [("lh", 0)]}) == []
    out = findings(repo, base, tip, {"a": [("lh", 0, 5)], "b": [("lh", 0, 5)]})
    assert any('M33: 0 reading' in x for x in out), out


def test_access_requires_source_direction(tmp_path):
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    out = findings(repo, base, tip, {"rd1": [("sh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert any('unproven: no matching load' in x for x in out), out
    tip = commit(repo, {"src/ovl/zz/a.c": TIP_C.replace('g(r->cnt);', 'r->cnt = 0;')}, 'store')
    out = findings(repo, base, tip, {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert any('unproven: no matching store' in x for x in out), out


def test_read_modify_write_needs_both_directions(tmp_path):
    for expression in ('r->cnt += 1;', 'r->cnt++;', '++r->cnt;'):
        repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C.replace('g(r->cnt);', expression)})
        for ops, missing in (([("lh", 2)], 'store'), ([("sh", 2)], 'load')):
            out = findings(repo, base, tip, {"rd1": ops, "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
            assert any('unproven: no matching ' + missing in x for x in out), out
        import shutil
        shutil.rmtree(repo)


def test_retyped_local_and_header_fields_check_unchanged_readers(tmp_path):
    import shutil
    for header in (False, True):
        repo = tmp_path / 'r'
        repo.mkdir()
        git(repo, 'init', '-q', '-b', 'master')
        git(repo, 'config', 'user.email', 't@example.invalid')
        git(repo, 'config', 'user.name', 't')
        decl = 'typedef struct {\n    s32 value;\n} WordRec;\n'
        users = 'void a(WordRec *r) {\n    g(r->value);\n}\nvoid b(WordRec *r) {\n    g(r->value);\n}\n'
        path = 'include/word.h' if header else 'src/ovl/zz/b.c'
        files = {path: decl if header else decl + users}
        if header:
            files['src/ovl/zz/b.c'] = '#include "word.h"\n' + users
        base = commit(repo, files, 'base')
        tip = commit(repo, {path: files[path].replace('s32 value', 'u32 value')}, 'type only')
        out = findings(repo, base, tip, {'a': [('lw', 0)], 'b': [('lw', 0)]})
        assert sum('cast-sign:' in x for x in out) == 2, out
        out = findings(repo, base, tip, {'a': [('lh', 0)], 'b': [('lh', 0)]})
        assert sum(' width:' in x for x in out) == 2, out
        shutil.rmtree(repo)


def test_global_record_pointer_resolved_or_unproven(tmp_path):
    import shutil
    for declaration in ('Rec *global_rec;', 'extern Rec *global_rec;', 'Mystery *global_rec;', ''):
        for header in (False, True):
            tip_c = '#include "rec.h"\n' + ('' if header else declaration + '\n') + 'void rd1(void) {\n    g(global_rec->cnt);\n}\n'
            files = {'src/ovl/zz/a.c': tip_c}
            if header:
                files['include/rec.h'] = HDR + declaration + '\n'
            repo, base, tip = repo_with(tmp_path, files)
            out = findings(repo, base, tip, {'rd1': [('lhu', 2)]})
            if declaration.startswith(('Rec ', 'extern Rec ')):
                assert any('Rec.cnt +0x2 lhu sign:' in x for x in out), out
            else:
                assert any('unproven:' in x and 'global_rec' in x for x in out), out
            shutil.rmtree(repo)


def test_existing_read_changed_to_increment_requires_store(tmp_path):
    repo, _, base = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    tip = commit(repo, {"src/ovl/zz/a.c": TIP_C.replace('g(r->cnt);', 'r->cnt++;')}, 'increment')
    out = findings(repo, base, tip, {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert any('unproven: no matching store' in x for x in out), out


def test_m33_typed_readers_through_locals_are_unproven_not_m33(tmp_path):
    text = ('typedef struct {\n    s16 value;\n} NewRec;\n'
            'void a(u32 p) {\n    NewRec *obj = PS1_P(NewRec, p);\n    g(obj->value);\n}\n'
            'void b(u32 p) {\n    NewRec *obj = PS1_P(NewRec, p);\n    g(obj->value);\n}\n')
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": text})
    out = findings(repo, base, tip, {"a": [("lh", 0, 16)], "b": [("lh", 0, 16)]})
    assert not any(' M33:' in x for x in out), out
    assert any('NewRec.value +0x0 - unproven: 0 proven reading function(s) (none); 2 reader(s) whose object loads cannot be tied '
               'to the record: a, b' in x for x in out), out


def test_m33_typed_readers_through_saved_parameter_registers_are_unproven_not_m33(tmp_path):
    text = ('typedef struct {\n    s16 value;\n} NewRec;\n'
            'void a(NewRec *r) {\n    h();\n    g(r->value);\n}\n'
            'void b(NewRec *r) {\n    h();\n    g(r->value);\n}\n')
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/b.c": text})
    out = findings(repo, base, tip, {"a": [("lh", 0, 16)], "b": [("lh", 0, 16)]})
    assert not any(' M33:' in x for x in out), out
    assert any('NewRec.value +0x0 - unproven: 0 proven reading function(s) (none); 2 reader(s) whose object loads cannot be tied '
               'to the record: a, b' in x for x in out), out
    # one proven ($a0) reader plus one unproven ($s0) reader is still unproven; two proven readers are clean; a wrong-width load is no reader
    out = findings(repo, base, tip, {"a": [("lh", 0)], "b": [("lh", 0, 16)]})
    assert any('unproven: 1 proven reading function(s) (a); 1 reader(s) whose object loads cannot be tied to the record: b' in x
               for x in out), out
    assert findings(repo, base, tip, {"a": [("lh", 0)], "b": [("lh", 0)]}) == []
    out = findings(repo, base, tip, {"a": [("lb", 0, 16)], "b": [("lb", 0, 16)]})
    assert any('NewRec.value +0x0 lh M33: 0 reading' in x for x in out), out


PAIR_HDR = ('typedef struct {\n    s16 a;\n    s16 b;\n    s16 cnt;\n    s16 pad6;\n} Pair;\nPS1_LAYOUT(Pair, 8);\n')


def _pair_repo(tmp_path, body):
    repo = tmp_path / 'r'
    repo.mkdir()
    git(repo, 'init', '-q', '-b', 'master')
    git(repo, 'config', 'user.email', 't@example.invalid')
    git(repo, 'config', 'user.name', 't')
    base = commit(repo, {'include/pair.h': PAIR_HDR, 'src/ovl/zz/p.c': '#include "pair.h"\nvoid f(Pair *r) {\n    g(0);\n}\n'}, 'base')
    tip = commit(repo, {'src/ovl/zz/p.c': '#include "pair.h"\nvoid f(Pair *r) {\n    ' + body + '\n}\n'}, 'tip')
    return repo, base, tip


def test_set_macro_value_argument_is_a_read(tmp_path):
    repo, base, tip = _pair_repo(tmp_path, 'STG_SET_HALF_PAIR(r->a, r->b, r->cnt + 1);')
    assert findings(repo, base, tip, {'f': [('lh', 4), ('sh', 0), ('sh', 2)]}) == []
    out = findings(repo, base, tip, {'f': [('sh', 4), ('sh', 0), ('sh', 2)]})
    assert any('Pair.cnt +0x4 sh unproven: no matching load' in x for x in out), out
    out = findings(repo, base, tip, {'f': [('lh', 4), ('lh', 0), ('lh', 2)]})
    assert any('Pair.a +0x0 lh unproven: no matching store' in x for x in out), out


def test_set_macro_nested_get_value_and_unknown_set_macro(tmp_path):
    # a GET macro inside a SET value argument is a read (its combined word load proves both halves); the destination is a store
    repo, base, tip = _pair_repo(tmp_path, 'PS1_SET_HALF_VIA(r, 0, r->a, PS1_GET_HALF_PAIR_WORD(r->b, r->cnt));')
    assert findings(repo, base, tip, {'f': [('lw', 2), ('sh', 0)]}) == []
    out = findings(repo, base, tip, {'f': [('sw', 2), ('sh', 0)]})
    assert sum('unproven: no matching load' in x for x in out) == 2, out
    import shutil
    shutil.rmtree(repo)
    repo, base, tip = _pair_repo(tmp_path, 'STG_SET_NEW_THING(r->a, r->cnt);')
    out = findings(repo, base, tip, {'f': [('lh', 4), ('sh', 0)]})
    assert sum('unproven: argument roles of the SET macro STG_SET_NEW_THING unknown' in x for x in out) == 2, out


# --- retrotool28: scalar view locals (subrec79 #1 shape) and the strict sign rule ---------------------------------------------------
W_HDR = ("typedef struct {\n    s32 current;\n    s8 key;\n    s8 f09;\n    u8 pad0A[2];\n} WArea;\nPS1_LAYOUT(WArea, 8);\n"
         "typedef struct {\n    s32 current;\n    u8 key;\n    u8 f09;\n    u8 pad0A[2];\n} UArea;\nPS1_LAYOUT(UArea, 8);\n"
         "typedef struct {\n    s32 f0;\n    u8 body[8];\n} WRec;\nPS1_LAYOUT(WRec, 0xC);\n")
W_BASE = ('#include "w.h"\n'
          "void sp(WRec *r, s32 a, s32 b) {\n    u8 *w = (u8 *)r + 0x4;\n\n    w[4] = a; /* PS1-layout */\n    w[5] = b; /* PS1-layout */\n}\n")


def _w_repo(tmp_path, base_c, tip_c):
    repo = tmp_path / "w"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/w.h": W_HDR, "src/ovl/zz/w.c": base_c}, "base")
    return repo, base, commit(repo, {"src/ovl/zz/w.c": tip_c}, "tip")


def _w_tip(area):
    return ('#include "w.h"\n'
            f"void sp(WRec *r, s32 a, s32 b) {{\n    {area} *w = ({area} *)((u8 *)r + 0x4); /* PS1-layout */\n\n"
            "    w->key = a;\n    w->f09 = b;\n}\n")


def test_subrec79_shape_u8_local_index_stores_to_s8_fields_are_cast_sign(tmp_path):
    repo, base, tip = _w_repo(tmp_path, W_BASE, _w_tip("WArea"))
    # a load of key elsewhere would not waive it either: the rule is strict for stores
    out = findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]})
    assert len(out) == 2, out
    assert any("WArea.key +0x4 sb cast-sign: declared s8, replaced w[4] (BASE u8): keep the access raw" in x for x in out), out
    assert any("WArea.f09 +0x5 sb cast-sign: declared s8, replaced w[5] (BASE u8)" in x for x in out), out


def test_same_sign_replacement_of_a_u8_local_index_view_passes(tmp_path):
    repo, base, tip = _w_repo(tmp_path, W_BASE, _w_tip("UArea"))
    assert findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]}) == []


def test_u16_local_plain_cast_index_load_to_s16_field_is_cast_sign(tmp_path):
    base_c = '#include "rec.h"\nvoid ld2(Rec *r) {\n    u16 *p = (u16 *)r;\n\n    g(p[1]); /* PS1-layout */\n}\n'
    tip_c = '#include "rec.h"\nvoid ld2(Rec *r) {\n    g(r->cnt);\n}\n'
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": BASE_C + base_c.replace('#include "rec.h"\n', "")})
    tip2 = commit(repo, {"src/ovl/zz/a.c": BASE_C + tip_c.replace('#include "rec.h"\n', "")}, "tip2")
    out = findings(repo, tip, tip2, {"ld2": [("lh", 2)]})
    assert len(out) == 1 and "Rec.cnt +0x2 - cast-sign: declared s16, replaced p[1] (BASE u16)" in out[0], out


def test_a_walking_scalar_pointer_is_no_view(tmp_path):
    # negative control of the new view forms: `w++` makes w[K] no fixed offset, so nothing pairs with the field
    base_c = W_BASE.replace("u8 *w = (u8 *)r + 0x4;\n", "u8 *w = (u8 *)r + 0x4;\n\n    w++;\n")
    repo, base, tip = _w_repo(tmp_path, base_c, _w_tip("WArea"))
    assert findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]}) == []


CHAR_BASE = ('#include "rec.h"\n'
             "void st(u8 *r) {\n    *(char *)((u8 *)r + 0x1) = 1; /* PS1-layout */\n}\n"
             "void ld(Rec *r) {\n    g(r->f1);\n}\n")
CHAR_TIP = CHAR_BASE.replace("void st(u8 *r) {\n    *(char *)((u8 *)r + 0x1) = 1; /* PS1-layout */", "void st(Rec *r) {\n    r->f1 = 1;")


def test_a_store_over_an_undecidable_char_view_keeps_the_proving_load_waiver(tmp_path):
    repo = tmp_path / "c"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": HDR, "src/ovl/zz/c.c": CHAR_BASE}, "base")
    tip = commit(repo, {"src/ovl/zz/c.c": CHAR_TIP}, "tip")
    assert findings(repo, base, tip, {"st": [("sb", 1)], "ld": [("lbu", 1)]}) == []
    out = findings(repo, base, tip, {"st": [("sb", 1)], "ld": [("lb", 1)]})
    assert len(out) == 1 and "Rec.f1 +0x1 sb cast-sign: declared u8, replaced *(char *)((u8 *)r + 0x1) (signedness undecidable)" in out[0], out


# --- retrotool28fix1: a write THROUGH a view local is no write TO it (review m7-retrotool28 r1 #1) ----------------------------------
W_KEY = "WArea.key +0x4 sb cast-sign: declared s8, replaced w[4] (BASE u8): keep the access raw"
W_F09 = "WArea.f09 +0x5 sb cast-sign: declared s8, replaced w[5] (BASE u8)"


def _w_with(stmt):
    return W_BASE.replace("u8 *w = (u8 *)r + 0x4;\n", "u8 *w = (u8 *)r + 0x4;\n\n    " + stmt + "\n")


def test_reviewer_probe_deref_store_before_the_index_stores_keeps_both_findings(tmp_path):
    # the review's probe exactly: `*w = 0;` before W_BASE's two indexed stores; the BASE tool printed `[]` (MJS 261209-204537-6d3b8b)
    base_c = _w_with("*w = 0;")
    func = subreclint.Func("sp", base_c[base_c.index("void sp"):], 1, None)
    assert "w" in func.scalar_views and func.scalar_views["w"] == ("u8", 4), func.scalar_views
    repo, base, tip = _w_repo(tmp_path, base_c, _w_tip("WArea"))
    out = findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]})
    assert len(out) == 2, out
    assert any(W_KEY in x for x in out) and any(W_F09 in x for x in out), out


def test_index_zero_store_before_the_index_stores_keeps_both_findings(tmp_path):
    # neighbouring form the tool already supported: `w[0] = 0;` is a write through w too, so both stores stay findings.
    # WArea.key's candidate offsets are {+0x4 in the area, +0x8 from r} (candidates()), and w[0] sits at r+0x4, so the key finding
    # names w[0] as the replaced view (the first decided paired view); the f09 one still names w[5]
    repo, base, tip = _w_repo(tmp_path, _w_with("w[0] = 0;"), _w_tip("WArea"))
    out = findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]})
    assert out == [
        "src/ovl/zz/w.c:5 WArea.key +0x4 sb cast-sign: declared s8, replaced w[0] (BASE u8): keep the access raw and /* PS1-layout */-tagged "
        "(a cast to the field's type on the new access is no fix)",
        "src/ovl/zz/w.c:6 WArea.f09 +0x5 sb cast-sign: declared s8, replaced w[5] (BASE u8): keep the access raw and /* PS1-layout */-tagged "
        "(a cast to the field's type on the new access is no fix)",
    ], out


def test_index_store_off_the_candidate_offsets_keeps_both_findings_by_their_own_views(tmp_path):
    # the same write-through form at an offset no field candidate holds (w[2] = r+0x6): the findings name w[4] and w[5]
    repo, base, tip = _w_repo(tmp_path, _w_with("w[2] = 0;"), _w_tip("WArea"))
    out = findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]})
    assert len(out) == 2, out
    assert any(W_KEY in x for x in out) and any(W_F09 in x for x in out), out
    assert all(" sb cast-sign: " in x for x in out), out




@pytest.mark.parametrize("stmt", ["w = p;", "w += 2;", "w++;"])
def test_real_reassignments_still_make_no_view(tmp_path, stmt):
    base_c = _w_with(stmt)
    func = subreclint.Func("sp", base_c[base_c.index("void sp"):], 1, None)
    assert "w" not in func.scalar_views, func.scalar_views
    repo, base, tip = _w_repo(tmp_path, base_c, _w_tip("WArea"))
    assert findings(repo, base, tip, {"sp": [("sb", 8), ("sb", 9)]}) == []


# Contract matrix of reassigned(): (statement after `u8 *w = (u8 *)r + 0x4;`, written TO w?)
REASSIGN_MATRIX = [
    ("", False),                         # declaration only
    ("*w = 0;", False),                  # the review's probe: store through
    ("*w += 1;", False),                 # compound store through
    ("**w = 0;", False),                 # double deref
    ("x = 1, *w = 0;", False),           # comma expression, then a store through
    ("return *w = 0;", False),           # keyword before the unary `*`
    ("w[0] = 0;", False),                # index store
    ("w[i] = 0;", False),
    ("*(w + 1) = 0;", False),            # pointer-arithmetic store through
    ("w->f = 0;", False),                # member store through
    ("(*w)++;", False),                  # increment of the pointee
    ("++*w;", False),
    ("g(&w[2]);", False),                # address of an element
    ("if (*w == 0) g(0);", False),       # comparison, no write
    ("w = p;", True),                    # real reassignments
    ("w += 2;", True),
    ("w -= 1;", True),
    ("w <<= 1;", True),
    ("w++;", True),
    ("++w;", True),
    ("w--;", True),
    ("--w;", True),
    ("*w++ = 0;", True),                 # store through AND post-increment: w walks
    ("g(&w);", True),                    # address taken
    ("*w = 0; w = p;", True),            # a store through does not hide a later reassignment
]


@pytest.mark.parametrize("stmt,expected", REASSIGN_MATRIX)
def test_reassigned_contract_matrix(stmt, expected):
    body = "void sp(WRec *r, u8 *p, s32 x) {\n    u8 *w = (u8 *)r + 0x4;\n\n    " + stmt + "\n}\n"
    assert subreclint.reassigned(body, "w") is expected


@pytest.mark.parametrize("decl,expected", [
    ("u8 *a, *w = (u8 *)r + 0x4;\n    w = p;", True),    # a later declarator's `*` is the declaration, so `w = p` is the 2nd write
    ("u8 *a, *w = (u8 *)r + 0x4;\n    *w = 0;", False),
    ("u8 **w = 0;\n    *w = p;", False),                 # `u8 **w`: declarator; `*w = p` writes through
])
def test_reassigned_declarator_forms(decl, expected):
    assert subreclint.reassigned("void sp(WRec *r, u8 *p) {\n    " + decl + "\n}\n", "w") is expected


# --- m7-subreclint3: the nine subrechdr2 false positives (MJS 261209-094339-d2e380 at ef970aad40) as synthetic shapes -----------------
def _word(op, rs=0, rt=0, rd=0, fn=0, imm=0):
    return struct.pack("<I", (op << 26) | (rs << 21) | (rt << 16) | (rd << 11) | fn | (imm & 0xFFFF))


MOVE_S0_A0 = _word(0, rs=4, rd=16, fn=0x21)          # addu $s0, $a0, $zero
JAL = _word(3)
BEQ = _word(4, rs=2, imm=2)
NOP = _word(0)
ADDIU_S0 = _word(9, rs=16, rt=16, imm=4)             # addiu $s0, $s0, 4
RESTORE_S0 = _word(0x23, rs=29, rt=16, imm=0x10)     # lw $s0, 0x10($sp)


def code(*items):
    """Function code from raw words (bytes) and (opcode, offset[, base]) memory ops."""
    return b"".join(x if isinstance(x, bytes) else enc(*x) for x in items)


class PathObjects:
    """{path: {function: code bytes}}: each file's object (a held function's asm included)."""

    def __init__(self, table):
        self.table = {p: {n: subreclint.decode_ops(c, 0) for n, c in fs.items()} for p, fs in table.items()}

    def funcs(self, path):
        return self.table.get(path)


def mkrepo(tmp_path, base_files, tip_files):
    repo = tmp_path / "s3"
    repo.mkdir(parents=True)
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, base_files, "base")
    return repo, base, commit(repo, tip_files, "tip")


def run(repo, base, tip, table):
    out = []
    subreclint.range_findings(subreclint.Git(str(repo)), base, tip, PathObjects(table), out)
    return out


# finding 1: st05 stage_objects.c:2753 `((St05Kind9Rec *)rec)->linked_slot`: a file-local record built from header regions
K9_HDR = ("#define HEAD \\\n    u8 kind; \\\n    u8 f1; \\\n    s16 cnt;\n"
          "typedef struct {\n    HEAD\n    s32 w4;\n} HRec;\nPS1_LAYOUT(HRec, 8);\n")
K9_TYPE = ("typedef struct {\n    HEAD\n    u8 pad4[4];\n    u32 linked_slot;\n} K9;\nPS1_LAYOUT(K9, 0xC);\n"
           "STATIC_ASSERT(STG_OFF(K9, linked_slot) == 8, k9_link);\n")
K9_BASE = K9_TYPE + "void k9(HRec *rec) {\n    g(*(u32 *)((u8 *)rec + 0x8)); /* PS1-layout */\n}\n"
K9_TIP = K9_TYPE + "void k9(HRec *rec) {\n    g(((K9 *)rec)->linked_slot);\n}\n"


def test_finding1_file_local_record_with_header_regions_has_its_layout(tmp_path):
    repo, base, tip = mkrepo(tmp_path, {"include/h.h": K9_HDR, "src/ovl/zz/k.c": K9_BASE}, {"src/ovl/zz/k.c": K9_TIP})
    assert run(repo, base, tip, {"src/ovl/zz/k.c": {"k9": code(("lw", 8))}}) == []
    # near miss: the object loads another offset -> still unproven (a layout is no pass by itself)
    out = run(repo, base, tip, {"src/ovl/zz/k.c": {"k9": code(("lw", 0xC))}})
    assert len(out) == 1 and "K9.linked_slot +0x8 - unproven: no load or store at this offset" in out[0], out


def test_finding1_negative_a_header_and_the_file_define_the_type_differently_is_unproven(tmp_path):
    hdr = K9_HDR + "typedef struct {\n    u8 pad0[4];\n    u32 linked_slot;\n    u32 x;\n} K9;\nPS1_LAYOUT(K9, 0xC);\n"
    repo, base, tip = mkrepo(tmp_path, {"include/h.h": hdr, "src/ovl/zz/k.c": K9_BASE}, {"src/ovl/zz/k.c": K9_TIP})
    out = run(repo, base, tip, {"src/ovl/zz/k.c": {"k9": code(("lw", 8))}})
    assert len(out) == 1 and "unproven: type K9 has two layouts" in out[0], out
    # the same layout in both places is no conflict
    same = K9_HDR + K9_TYPE.split("STATIC_ASSERT")[0]
    repo2, base2, tip2 = mkrepo(tmp_path / "same", {"include/h.h": same, "src/ovl/zz/k.c": K9_BASE}, {"src/ovl/zz/k.c": K9_TIP})
    assert run(repo2, base2, tip2, {"src/ovl/zz/k.c": {"k9": code(("lw", 8))}}) == []


# findings 2-4: st09 :1065 f04 and st09 :1079 / st1d :1093 f4C: same-width casts keep the replaced view's signedness
G_HDR = ("typedef struct {\n    u8 pad0[4];\n    s16 f04;\n    u8 pad6[2];\n    s32 f08;\n} Grp;\nPS1_LAYOUT(Grp, 0xC);\n"
         "typedef struct {\n    u8 pad0[0x20];\n} Rec20;\nPS1_LAYOUT(Rec20, 0x20);\n")
G_BASE = ("void gp(Rec20 *r) {\n    u8 *g = (u8 *)r + 0x10; /* PS1-layout */\n    u32 t;\n\n"
          "    t = *(u16 *)(g + 4) - 1; /* PS1-layout */\n    h(PS1_P(u8, *(u32 *)(g + 0x8))); /* PS1-layout */\n}\n")


def _g_tip(cast16, cast32):
    return ("void gp(Rec20 *r) {\n    Grp *g = (Grp *)((u8 *)r + 0x10); /* PS1-layout */\n    u32 t;\n\n"
            f"    t = {cast16}g->f04 - 1;\n    h(PS1_P(u8, {cast32}g->f08));\n}}\n")


def test_findings2_4_same_width_cast_is_the_effective_type_for_cast_sign(tmp_path):
    repo, base, tip = mkrepo(tmp_path, {"include/g.h": G_HDR, "src/ovl/zz/g.c": G_BASE}, {"src/ovl/zz/g.c": _g_tip("(u16)", "(u32)")})
    assert run(repo, base, tip, {"src/ovl/zz/g.c": {"gp": code(("lhu", 0x14), ("lw", 0x18))}}) == []


@pytest.mark.parametrize("cast16,cast32,want", [
    ("", "", 2),                  # no cast: the field's types s16/s32 over u16/u32 views
    ("(s16)", "(s32)", 2),        # a cast to the field's own type is no fix
    ("(u32)", "(u16)", 2),        # a cast of another width is not the access's type
])
def test_findings2_4_negative_controls_still_cast_sign(tmp_path, cast16, cast32, want):
    repo, base, tip = mkrepo(tmp_path, {"include/g.h": G_HDR, "src/ovl/zz/g.c": G_BASE}, {"src/ovl/zz/g.c": _g_tip(cast16, cast32)})
    out = run(repo, base, tip, {"src/ovl/zz/g.c": {"gp": code(("lh", 0x14), ("lw", 0x18))}})
    assert sum(" cast-sign: " in x for x in out) == want, out


# findings 5-6: StgGrp328.child0/child1 read in st09 and st1d `Stg_actor_with_children_defeat` through a view local `g` of `r`
# (moved to $s0); finding 7: StgHdlRec.countdown read in st0b and st0c `Stg_stage_start_step`; finding 8: link30 read by kept raw
# views in st02 and typed in st12; finding 9: StgFx.anchor read through a file-local cast type in two st17 functions
N_HDR = ("typedef struct {\n    u8 pad0[0x50];\n    u32 child0;\n} Grp;\nPS1_LAYOUT(Grp, 0x54);\n"
         "typedef struct {\n    u8 pad0[0xC];\n    s32 countdown;\n    u8 pad10[0x20];\n    u32 link30;\n} Hdl;\nPS1_LAYOUT(Hdl, 0x34);\n"
         "typedef struct {\n    u8 pad0[0x44];\n    u32 anchor;\n} Fx;\nPS1_LAYOUT(Fx, 0x48);\n")
N_BASE_HDR = N_HDR.replace("    u32 child0;\n", "    u8 pad50[4];\n").replace("    s32 countdown;\n", "    u8 padC[4];\n") \
    .replace("    u32 link30;\n", "    u8 pad30[4];\n").replace("    u32 anchor;\n", "    u8 pad44[4];\n")
CHILD = ("void defeat(u8 *r) {\n    Grp *g = (Grp *)((u8 *)r + 0x328); /* PS1-layout */\n\n    h();\n    free_rec(PS1_P(u8, g->child0));\n}\n")
COUNT_C = "void start(Hdl *hdl) {\n    h();\n    hdl->countdown -= 1;\n    if (hdl->countdown == 0) {\n        h();\n    }\n}\n"
COUNT_RAW = ("void start(Hdl *rec) {\n    h();\n    *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */\n"
             "    if (*(s32 *)((u8 *)rec + 0xC) == 0) { /* PS1-layout */\n        h();\n    }\n}\n")
LINK_TYPED = "void step2(Hdl *obj) {\n    h();\n    use(PS1_P(u8, obj->link30));\n}\n"
LINK_RAW = "void scene_step(Hdl *scene) {\n    h();\n    use(PS1_P(u8, *(u32 *)((u8 *)scene + 0x30))); /* PS1-layout */\n}\n"
LINK_HELD = ("#ifdef NON_MATCHING\nvoid held(Hdl *scene) {\n    h();\n    use(PS1_P(u8, *(u32 *)((u8 *)scene + 0x30))); /* PS1-layout */\n}\n"
             "#else\nINCLUDE_ASM(\"asm/us/ovl/st02/nonmatchings/opening_flight_scene\", held);\n#endif\n")
SPARK = ("typedef struct {\n    u8 pad0[0x44];\n    u32 anchor;\n} Spark;\nPS1_LAYOUT(Spark, 0x48);\n"
         "void emit_a(Fx *emitter) {\n    h();\n    use(PS1_P(u8, ((Spark *)emitter)->anchor));\n}\n"
         "void emit_b(Fx *emitter) {\n    h();\n    use(PS1_P(u8, ((Spark *)emitter)->anchor));\n}\n")
SAVED = lambda *ops: code(MOVE_S0_A0, JAL, *[(n, o, 16) for n, o in ops], RESTORE_S0)  # noqa: E731
N_FILES = {"src/ovl/s09/a.c": CHILD, "src/ovl/s1d/a.c": CHILD, "src/ovl/s0b/a.c": COUNT_RAW, "src/ovl/s0c/a.c": COUNT_C,
           "src/ovl/s12/a.c": LINK_TYPED, "src/ovl/s02/a.c": LINK_RAW, "src/ovl/s17/a.c": SPARK}
N_OBJ = {"src/ovl/s09/a.c": {"defeat": SAVED(("lw", 0x378))}, "src/ovl/s1d/a.c": {"defeat": SAVED(("lw", 0x378))},
         "src/ovl/s0b/a.c": {"start": SAVED(("lw", 0xC), ("sw", 0xC), ("lw", 0xC))},
         "src/ovl/s0c/a.c": {"start": SAVED(("lw", 0xC), ("sw", 0xC), ("lw", 0xC))},
         "src/ovl/s12/a.c": {"step2": SAVED(("lw", 0x30))}, "src/ovl/s02/a.c": {"scene_step": SAVED(("lw", 0x30))},
         "src/ovl/s17/a.c": {"emit_a": SAVED(("lw", 0x44)), "emit_b": SAVED(("lw", 0x44))}}


def _n_repo(tmp_path, files=None):
    base_files = {"include/n.h": N_BASE_HDR, **{p: t.replace("hdl->countdown", "*(s32 *)((u8 *)hdl + 0xC)") for p, t in N_FILES.items()}}
    return mkrepo(tmp_path, base_files, {"include/n.h": N_HDR, **(files or {})})


def test_findings5_9_m33_readers_by_file_function_saved_registers_views_and_casts(tmp_path):
    repo, base, tip = _n_repo(tmp_path)
    assert run(repo, base, tip, N_OBJ) == []


def test_findings5_9_negative_saved_register_written_again_is_unproven(tmp_path):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    rewritten = code(MOVE_S0_A0, ADDIU_S0, ("lw", 0x378, 16))
    obj["src/ovl/s09/a.c"] = {"defeat": rewritten}
    obj["src/ovl/s1d/a.c"] = {"defeat": rewritten}
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Grp.child0 +0x50 - unproven: 0 proven reading function(s) (none); 2 reader(s) whose object loads" in out[0]
    assert "s09/a.c:defeat, s1d/a.c:defeat" in out[0], out


@pytest.mark.parametrize("words", [
    (BEQ, NOP, MOVE_S0_A0, ("lw", 0x378, 16)),                 # the move past the first branch does not dominate
    (MOVE_S0_A0, ("lw", 0x378, 16), ADDIU_S0, BEQ),            # a later write (a loop) rewrites it
    (_word(0, rs=5, rd=16, fn=0x21), ("lw", 0x378, 16)),       # $s0 holds $a1, not the record parameter $a0
    (_word(9, rs=0, rt=4, imm=1), MOVE_S0_A0, ("lw", 0x378, 16)),  # $a0 was written before the move
])
def test_saved_register_provenance_near_misses(tmp_path, words):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s09/a.c"] = {"defeat": code(*words)}
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Grp.child0 +0x50 - unproven: 1 proven reading function(s) (s1d/a.c:defeat)" in out[0], out


def test_findings5_9_negative_one_load_missing_in_one_copy_is_m33(tmp_path):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s0b/a.c"] = {"start": SAVED(("sw", 0xC))}
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Hdl.countdown +0xc lw M33: 1 reading function(s) (start)" in out[0], out


def test_findings5_9_negative_view_load_at_the_member_offset_only_is_not_tied(tmp_path):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s09/a.c"] = {"defeat": SAVED(("lw", 0x50))}      # 0x50 off r: another record's field, not g's
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Grp.child0 +0x50 - unproven: 1 proven reading function(s) (s1d/a.c:defeat); 1 reader(s)" in out[0], out


def test_findings5_9_negative_cast_view_of_another_type_does_not_count(tmp_path):
    repo, base, tip = _n_repo(tmp_path, {"src/ovl/s17/a.c": SPARK.replace("void emit_b(Fx *emitter)", "void emit_b(u8 *emitter)")})
    out = run(repo, base, tip, N_OBJ)
    assert len(out) == 1 and "Fx.anchor +0x44 lw M33: 1 reading function(s) (emit_a)" in out[0], out


def test_a_held_functional_body_reads_by_its_asm_load(tmp_path):
    repo, base, tip = _n_repo(tmp_path, {"src/ovl/s02/a.c": LINK_HELD})
    obj = dict(N_OBJ)
    obj["src/ovl/s02/a.c"] = {"held": SAVED(("lw", 0x30))}
    assert run(repo, base, tip, obj) == []
    obj["src/ovl/s02/a.c"] = {"held": SAVED(("lh", 0x30))}           # its asm loads another width: no reader
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Hdl.link30 +0x30 lw M33: 1 reading function(s) (step2)" in out[0], out


def test_a_version_pc_only_body_is_no_reader(tmp_path):
    pc = LINK_RAW.replace("void scene_step(", "#ifdef VERSION_PC\nvoid scene_step(").rstrip("\n") + "\n#endif\n"
    repo, base, tip = _n_repo(tmp_path, {"src/ovl/s02/a.c": pc})
    out = run(repo, base, tip, N_OBJ)
    assert len(out) == 1 and "Hdl.link30 +0x30 lw M33: 1 reading function(s) (step2)" in out[0], out


def test_every_finding_class_still_fires_on_a_true_positive(tmp_path):
    """No class disappears (retro 2026-12-07 #3): sign, width, cast-sign, M33 and unproven on the subrec31/32/33 shapes."""
    repo, base, tip = repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C})
    assert any(" sign: " in x for x in findings(repo, base, tip, {"rd1": [("lhu", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]}))
    assert any(" width: " in x for x in findings(repo, base, tip, {"rd1": [("lb", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]}))
    assert any(" unproven: " in x for x in findings(repo, base, tip, {"rd1": [("lh", 0x40)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]}))
    repo2, base2, tip2 = mkrepo(tmp_path / "cs", {"include/g.h": G_HDR, "src/ovl/zz/g.c": G_BASE}, {"src/ovl/zz/g.c": _g_tip("", "")})
    assert any(" cast-sign: " in x for x in run(repo2, base2, tip2, {"src/ovl/zz/g.c": {"gp": code(("lh", 0x14), ("lw", 0x18))}}))
    repo3, base3, tip3 = _n_repo(tmp_path / "m")
    obj = dict(N_OBJ)
    obj["src/ovl/s17/a.c"] = {"emit_a": SAVED(("lw", 0x44)), "emit_b": SAVED(("sw", 0x44))}
    assert any(" M33: " in x for x in run(repo3, base3, tip3, obj))


# m7-subreclint3 r1: the st09/st1d `Stg_actor_with_children_defeat` object keeps the view `g` in $s1 (`move $s0,$a0`, then
# `addiu $s1,$s0,0x328`) and loads child0 as `lw 0x50($s1)`: r + 0x378 through a traced view base (MJS 261210-091323-cf43b9 objdump)
ADDIU_S1_S0_328 = _word(9, rs=16, rt=17, imm=0x328)  # addiu $s1, $s0, 0x328
VIEW_BASE = lambda *pre: code(*pre, JAL, ("lw", 0x50, 17), RESTORE_S0)  # noqa: E731


def test_saved_view_base_register_ties_the_reader_to_the_record(tmp_path):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s09/a.c"] = {"defeat": VIEW_BASE(MOVE_S0_A0, ADDIU_S1_S0_328)}
    obj["src/ovl/s1d/a.c"] = {"defeat": VIEW_BASE(_word(9, rs=4, rt=17, imm=0x328))}     # addiu $s1, $a0, 0x328: from $a0 directly
    assert run(repo, base, tip, obj) == []


@pytest.mark.parametrize("pre", [
    (MOVE_S0_A0, BEQ, NOP, ADDIU_S1_S0_328),                       # the addiu past the first branch does not dominate
    (MOVE_S0_A0, ADDIU_S1_S0_328, _word(9, rs=17, rt=17, imm=4)),  # $s1 written twice
    (MOVE_S0_A0, _word(9, rs=16, rt=17, imm=0x320)),               # another view offset: the load is r + 0x370
    (_word(9, rs=18, rt=17, imm=0x328),),                          # from $s2, which holds no parameter
    (MOVE_S0_A0, ADDIU_S0, ADDIU_S1_S0_328),                       # from $s0 after $s0 was rewritten
])
def test_saved_view_base_near_misses_stay_unproven(tmp_path, pre):
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s09/a.c"] = {"defeat": VIEW_BASE(*pre)}
    out = run(repo, base, tip, obj)
    assert len(out) == 1 and "Grp.child0 +0x50 - unproven: 1 proven reading function(s) (s1d/a.c:defeat)" in out[0], out


def test_a_store_over_a_view_of_the_other_signedness_stays_cast_sign(tmp_path):
    """The st09 :1065 / st1d :1079 shape (`g->f04 = t;` over `*(u16 *)(g + 4) = t;`, f04 s16): no effective type on a plain store,
    and retrotool28's strict rule keeps it a cast-sign finding even though `sh` is the same instruction (a true finding by the rule)."""
    base_c = G_BASE.replace("    h(PS1_P", "    *(u16 *)(g + 4) = t; /* PS1-layout */\n    h(PS1_P")
    tip_c = _g_tip("(u16)", "(u32)").replace("    h(PS1_P", "    g->f04 = t;\n    h(PS1_P")
    repo, base, tip = mkrepo(tmp_path, {"include/g.h": G_HDR, "src/ovl/zz/g.c": base_c}, {"src/ovl/zz/g.c": tip_c})
    out = run(repo, base, tip, {"src/ovl/zz/g.c": {"gp": code(("lhu", 0x14), ("sh", 0x14), ("lw", 0x18))}})
    assert len(out) == 1 and "Grp.f04 +0x4 sh cast-sign: declared s16" in out[0], out


# m7-subreclint3fix1 (review m7-subreclint3-r1 P2 #1, P2 #2). Each test asserts the returned record (TypeDB conflict / layout, or
# Provenance.trace's (parameter, delta)) AND the lint's disposition on a range (finding text or a clean pass).
#
# P2 #1: a local redefinition of a header record that TypeDB cannot lay out must not leave the header layout trusted.
U_HDR = "typedef struct {\n    u32 link;\n} R;\nPS1_LAYOUT(R, 4);\n"
U_LOCAL = "#define N 2\ntypedef struct {\n    u32 pad[N];\n    u32 link;\n} R;\n"
U_BASE = "void rd(u8 *r) {\n    g(*(u32 *)((u8 *)r + 0x8)); /* PS1-layout */\n}\n"
U_TIP = "void rd(R *r) {\n    g(r->link);\n}\n"


def _u_run(tmp_path, local, op):
    repo, base, tip = mkrepo(tmp_path, {"include/u.h": U_HDR, "src/ovl/zz/u.c": local + U_BASE}, {"src/ovl/zz/u.c": local + U_TIP})
    return run(repo, base, tip, {"src/ovl/zz/u.c": {"rd": code(op)}})


def test_T1_unreadable_local_redefinition_is_a_conflict_never_the_header_layout(tmp_path):
    db = subreclint.typedb([U_HDR], U_LOCAL)
    assert "R" in db.conflict and db.t["R"].get("bad") is True
    # the reviewer's example: the header's link is at 0, the local one at 8; an opcode at EITHER offset proves nothing
    for op in (("lw", 0), ("lw", 8)):
        out = _u_run(tmp_path / op[0] / str(op[1]), U_LOCAL, op)
        assert len(out) == 1 and "unproven: type R has two layouts" in out[0], out


def test_T2_equal_local_redefinition_stays_accepted(tmp_path):
    same = "typedef struct {\n    u32 link;\n} R;\n"
    db = subreclint.typedb([U_HDR], same)
    assert db.conflict == set() and db.t["R"]["members"]["link"][2] == 0 and not db.t["R"].get("bad")
    assert _u_run(tmp_path, same, ("lw", 0)) == []


def test_T3_laid_out_but_different_local_redefinition_stays_a_conflict(tmp_path):
    other = "typedef struct {\n    u32 pad[2];\n    u32 link;\n} R;\n"
    db = subreclint.typedb([U_HDR], other)
    assert "R" in db.conflict and db.t["R"]["members"]["link"][2] == 8
    out = _u_run(tmp_path, other, ("lw", 8))
    assert len(out) == 1 and "unproven: type R has two layouts" in out[0], out


def test_T3b_one_unreadable_copy_among_equal_copies_is_a_conflict(tmp_path):
    """Aggregate: two local copies (#ifdef branches), the last equal to the header, an earlier one unreadable: still unproven."""
    two = "#ifdef VERSION_X\n" + U_LOCAL + "#else\ntypedef struct {\n    u32 link;\n} R;\n#endif\n"
    db = subreclint.typedb([U_HDR], two)
    assert "R" in db.conflict
    out = _u_run(tmp_path, two, ("lw", 0))
    assert len(out) == 1 and "unproven: type R has two layouts" in out[0], out


# P2 #2: a call between the function's entry and a saved-register capture of $a0-$a3 voids the capture's provenance; a capture
# before the call, or in its delay slot (it executes before control reaches the callee), keeps it.
JALR = _word(0, rs=2, rd=31, fn=9)                    # jalr $v0
MOVE_S0_A0_W = MOVE_S0_A0
ADDIU_S1_A0_328 = _word(9, rs=4, rt=17, imm=0x328)    # addiu $s1, $a0, 0x328
ADDIU_S1_S0_328_W = _word(9, rs=16, rt=17, imm=0x328)

PROV_CASES = [
    # (test id, words, index of the load, base register, expected trace, proven reader?)
    ("T4_move_after_jal", (JAL, NOP, MOVE_S0_A0_W, ("lw", 0x378, 16)), 3, 16, None, False),
    ("T5_addiu_after_jal", (JAL, NOP, ADDIU_S1_A0_328, ("lw", 0x50, 17)), 3, 17, None, False),
    ("T5b_move_addiu_after_jal", (JAL, NOP, MOVE_S0_A0_W, ADDIU_S1_S0_328_W, ("lw", 0x50, 17)), 4, 17, None, False),
    ("T5c_move_after_jalr", (JALR, NOP, MOVE_S0_A0_W, ("lw", 0x378, 16)), 3, 16, None, False),
    ("T6_move_before_jal", (MOVE_S0_A0_W, JAL, NOP, ("lw", 0x378, 16)), 3, 16, (4, 0), True),
    ("T6b_addiu_before_jal", (ADDIU_S1_A0_328, JAL, NOP, ("lw", 0x50, 17)), 3, 17, (4, 0x328), True),
    ("T6c_move_before_jal_addiu_after", (MOVE_S0_A0_W, JAL, NOP, ADDIU_S1_S0_328_W, ("lw", 0x50, 17)), 4, 17, (4, 0x328), True),
    ("T7_move_in_jal_delay_slot", (JAL, MOVE_S0_A0_W, ("lw", 0x378, 16)), 2, 16, (4, 0), True),
    ("T7b_addiu_in_jalr_delay_slot", (JALR, ADDIU_S1_A0_328, ("lw", 0x50, 17)), 2, 17, (4, 0x328), True),
    ("T8_second_call_after_capture", (MOVE_S0_A0_W, JAL, NOP, JAL, NOP, ("lw", 0x378, 16)), 5, 16, (4, 0), True),
]


@pytest.mark.parametrize("words,load,reg,want,proven", [c[1:] for c in PROV_CASES], ids=[c[0] for c in PROV_CASES])
def test_T4_T8_call_before_capture_voids_argument_provenance(tmp_path, words, load, reg, want, proven):
    raw = code(*words)
    ws = [struct.unpack_from("<I", raw, i)[0] for i in range(0, len(raw), 4)]
    assert subreclint.Provenance(ws).trace(load, reg) == want
    repo, base, tip = _n_repo(tmp_path)
    obj = dict(N_OBJ)
    obj["src/ovl/s09/a.c"] = {"defeat": raw}
    out = run(repo, base, tip, obj)
    if proven:
        assert out == [], out
    else:
        assert len(out) == 1 and "Grp.child0 +0x50 - unproven: 1 proven reading function(s) (s1d/a.c:defeat)" in out[0], out


def test_T9_selftest_names_the_fix_round_cases(capsys):
    assert subreclint.selftest() == 0
    out = capsys.readouterr().out
    assert "fail" in out and " 0 fail" in out
    names = {c for _, a, b in subreclint.ACCEPTED for c in (a, b)}
    assert {"accept_filelocal_same", "neg_filelocal_unreadable", "accept_m33_saved_delay_slot", "neg_m33_saved_after_call"} <= names


# --- m7-subreclint4: `PS1_P(T, x)->F` readers (subrec188 review P3 #3) ---------------------------------------------------------------
# PC rule C1: a u32 PS1 address followed as a typed pointer. On the PS1 side `PS1_P(T, v)` is `((T *)(v))`, so the reader's load is
# `lw $v0, cb($a0)` (the u32 field) then `lw $v1, handler($v0)`: the typed load's base register holds the word loaded from the record
# parameter at the field's offset.
P_HDR = "typedef struct {\n    u8 pad0[8];\n    u32 cb;\n} Hdr;\nPS1_LAYOUT(Hdr, 0xC);\n"
P_CUE = ("typedef struct {\n    u8 flag;\n    u8 pad1[3];\n    u32 handler;\n} Cue;\nPS1_LAYOUT(Cue, 8);\n"
         "typedef struct {\n    u8 flag;\n    u8 pad1[3];\n    u32 handler;\n} Other;\nPS1_LAYOUT(Other, 8);\n")
P_BASE = ('#include "hdr.h"\n'
          "void ra(u8 *p) {\n    g(*(u32 *)(*(u32 *)((u8 *)p + 8) + 4)); /* PS1-layout */\n}\n"
          "void rb(u32 cue) {\n    g(*(u32 *)(cue + 4)); /* PS1-layout */\n}\n")
P_TIP = ('#include "hdr.h"\n' + P_CUE +
         "void ra(u8 *p) {\n    g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);\n}\n"
         "void rb(u32 cue) {\n    g(PS1_P(Cue, cue)->handler);\n}\n")
LW_V0_CB = ("lw", 8, 4)                                  # lw $v0, 8($a0): the u32 field Hdr.cb
P_OBJ = {"src/ovl/zz/p.c": {"ra": code(LW_V0_CB, NOP, ("lw", 4, 2)), "rb": code(("lw", 4, 4))}}


def _p_repo(tmp_path, tip_c=P_TIP):
    return mkrepo(tmp_path, {"include/hdr.h": P_HDR, "src/ovl/zz/p.c": P_BASE}, {"src/ovl/zz/p.c": tip_c})


def _handler_lines(out):
    return [x for x in out if "Cue.handler" in x]


def test_ps1p_readers_count_for_m33(tmp_path):
    repo, base, tip = _p_repo(tmp_path)
    out = run(repo, base, tip, P_OBJ)
    assert _handler_lines(out) == [], out                # two readers: ra (via Hdr.cb) and rb (the parameter itself)


def test_ps1p_inner_with_a_named_local_record_variable(tmp_path):
    tip_c = P_TIP.replace("void ra(u8 *p) {\n    g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);",
                          "void ra(Hdr *h) {\n    g(PS1_P(Cue, h->cb)->handler);")
    repo, base, tip = _p_repo(tmp_path, tip_c)
    assert _handler_lines(run(repo, base, tip, P_OBJ)) == []


def test_ps1p_local_initialised_from_ps1p_is_a_reader(tmp_path):
    tip_c = P_TIP.replace("void ra(u8 *p) {\n    g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);",
                          "void ra(u8 *p) {\n    Cue *e = PS1_P(Cue, ((Hdr *)p)->cb);\n    g(e->handler);")
    repo, base, tip = _p_repo(tmp_path, tip_c)
    assert _handler_lines(run(repo, base, tip, P_OBJ)) == []


def test_ps1p_chain_and_leading_index_resolve():
    hdr = ("typedef struct {\n    s16 b[2];\n} Sub;\n"
           "typedef struct {\n    u32 w0;\n    Sub a;\n} Cue2;\nPS1_LAYOUT(Cue2, 8);\n")
    db = subreclint.typedb([hdr], "")
    text = "void f(u32 x) {\n    g(PS1_P(Cue2, x)->a.b[1]);\n    g(PS1_P(Cue2, x)[2].w0);\n    g(PS1_P(Cue2, x)[1].a.b[0]);\n}\n"
    acc = [a for a in subreclint.Func("f", text, 1, db).all_accesses() if not a.raw]
    got = sorted((a.owner, a.member, a.off, a.width, a.signed, a.register) for a in acc)
    assert got == [("Cue2", "w0", 0x10, 4, False, 4), ("Sub", "b", 6, 2, True, 4), ("Sub", "b", 0xC, 2, True, 4)], got


def test_ps1p_whole_value_is_no_field_reader(tmp_path):
    tip_c = (P_TIP.replace("g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);", "use(PS1_P(Cue, ((Hdr *)p)->cb));")
             .replace("g(PS1_P(Cue, cue)->handler);", "use(PS1_P(Cue, cue));"))
    repo, base, tip = _p_repo(tmp_path, tip_c)
    out = _handler_lines(run(repo, base, tip, P_OBJ))
    assert len(out) == 1 and "Cue.handler +0x4 lw M33: 0 reading function(s) (none)" in out[0], out


def test_ps1p_of_another_type_does_not_count(tmp_path):
    repo, base, tip = _p_repo(tmp_path, P_TIP.replace("g(PS1_P(Cue, cue)->handler);", "g(PS1_P(Other, cue)->handler);"))
    out = _handler_lines(run(repo, base, tip, P_OBJ))
    assert len(out) == 1 and "Cue.handler +0x4 lw M33: 1 reading function(s) (ra)" in out[0], out


def test_ps1p_width_and_sign_mismatches_are_still_findings(tmp_path):
    tip_c = P_TIP.replace("g(PS1_P(Cue, cue)->handler);", "g(PS1_P(Cue, cue)->handler, PS1_P(Cue, cue)->flag);")
    repo, base, tip = _p_repo(tmp_path, tip_c)
    obj = {"src/ovl/zz/p.c": {"ra": P_OBJ["src/ovl/zz/p.c"]["ra"], "rb": code(("lw", 4, 4), ("lb", 0, 4))}}
    out = run(repo, base, tip, obj)
    assert any("Cue.flag" in x and " lb sign: declared u8" in x for x in out), out
    obj["src/ovl/zz/p.c"]["rb"] = code(("lhu", 4, 4), ("lbu", 0, 4))
    out = run(repo, base, tip, obj)
    assert any("Cue.handler" in x and " width: " in x for x in out), out


@pytest.mark.parametrize("ra", [
    code(("lw", 0xC, 4), NOP, ("lw", 4, 2)),           # the pointer word comes from another offset of the record
    code(("lw", 8, 5), NOP, ("lw", 4, 2)),             # ... or from another parameter
    code(LW_V0_CB, _word(4, rs=3, imm=0), ("lw", 4, 2)),  # a branch lands between the pointer load and the typed load (a join)
    code(LW_V0_CB, JAL, NOP, ("lw", 4, 2)),            # a call returns in between ($v0 clobbered)
    code(LW_V0_CB, _word(9, rs=2, rt=2, imm=4), ("lw", 4, 2)),  # $v0 rewritten in between
])
def test_ps1p_pointer_load_near_misses_stay_unproven(tmp_path, ra):
    repo, base, tip = _p_repo(tmp_path)
    out = _handler_lines(run(repo, base, tip, {"src/ovl/zz/p.c": {"ra": ra, "rb": code(("lw", 4, 4))}}))
    assert len(out) == 1 and "Cue.handler +0x4 - unproven: 1 proven reading function(s) (rb); 1 reader(s)" in out[0], out


def test_ps1p_selftest_cases_are_named(capsys):
    assert subreclint.selftest() == 0
    names = {c for _, a, b in subreclint.ACCEPTED for c in (a, b)}
    assert {"accept_m33_ps1p", "neg_m33_ps1p_other_type", "accept_m33_ps1p_local", "neg_m33_ps1p_whole_value"} <= names


# --- m7-subreclint4 r1 (resume): the real C1 readers sit in switch functions and use `T *e; ... e = PS1_P(T, ...);` ---------------
# Stg_step_intro_scene_phase / Stg_step_title_controller_scene (st05) dispatch through a jump table: a `jr $v0` made every
# straight-line proof fail. The table is now read from the linked image; St04_step_scene_script_table assigns its `entry` once.
LUI_AT = _word(0xF, rt=1, imm=0x8010)                    # lui $at, 0x8010
ADDU_AT_V0 = _word(0, rs=1, rt=2, rd=1, fn=0x21)         # addu $at, $at, $v0
LW_V0_JT = _word(0x23, rs=1, rt=2, imm=0x20)             # lw $v0, 0x20($at): the table at 0x80100020
JR_V0 = _word(0, rs=2, fn=8)                             # jr $v0


def _jt_mem(table):
    return lambda a: table.get(a)


def test_jump_table_targets_are_read_from_the_image():
    words = [struct.unpack("<I", w)[0] for w in (LUI_AT, ADDU_AT_V0, LW_V0_JT, NOP, JR_V0, NOP, NOP, NOP, NOP)]
    mem = _jt_mem({0x80100020: 0x1018, 0x80100024: 0x1020, 0x80100028: 0x2000})  # two in the function, then the table ends
    assert subreclint.branch_targets(words, 0x1000, mem) == ({6, 8}, False)
    assert subreclint.branch_targets(words, 0x1000)[1] is True               # no image: targets unknown
    assert subreclint.branch_targets(words, 0x1000, _jt_mem({}))[1] is True  # an empty table: unknown
    bad = list(words)
    bad[1] = struct.unpack("<I", _word(9, rs=1, rt=1, imm=4))[0]             # addiu $at, $at, 4: not the table form
    assert subreclint.branch_targets(bad, 0x1000, mem)[1] is True


def test_jump_table_with_a_repeated_target_ends():
    """Two cases landing on one label (a repeated table word) must not stop the table read from advancing: the 2026-12-13
    validation run hung on such a table (the read index was the size of the target set)."""
    words = [struct.unpack("<I", w)[0] for w in (LUI_AT, ADDU_AT_V0, LW_V0_JT, NOP, JR_V0, NOP, NOP, NOP, NOP)]
    table, reads = {0x80100020: 0x1018, 0x80100024: 0x1018, 0x80100028: 0x1020, 0x8010002C: 0x2000}, []

    def mem(a):
        reads.append(a)
        assert len(reads) < 100, "the table read does not advance"
        return table.get(a)
    assert subreclint.branch_targets(words, 0x1000, mem) == ({6, 8}, False)


def _jt_ops(target_index):
    """ra: a jump table, then the pointer load and the typed load (indexes 6..8); the table's one target is `target_index`."""
    c = code(LUI_AT, ADDU_AT_V0, LW_V0_JT, NOP, JR_V0, NOP, LW_V0_CB, NOP, ("lw", 4, 2))
    return subreclint.decode_ops(c, 0x1000, _jt_mem({0x80100020: 0x1000 + 4 * target_index}))


@pytest.mark.parametrize("target,proven", [(6, True), (8, False), (7, False)])
def test_ps1p_proof_in_a_switch_function(tmp_path, target, proven):
    repo, base, tip = _p_repo(tmp_path)
    objs = PathObjects({"src/ovl/zz/p.c": {"rb": code(("lw", 4, 4))}})
    objs.table["src/ovl/zz/p.c"]["ra"] = _jt_ops(target)
    out = []
    subreclint.range_findings(subreclint.Git(str(repo)), base, tip, objs, out)
    out = _handler_lines(out)
    if proven:
        assert out == [], out                           # the case lands on the pointer load: a straight line to the typed load
    else:
        assert len(out) == 1 and "unproven: 1 proven reading function(s) (rb)" in out[0], out  # a case lands in between: a join


def test_ps1p_local_assigned_once_is_a_reader(tmp_path):
    tip_c = P_TIP.replace("void ra(u8 *p) {\n    g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);",
                          "void ra(u8 *p) {\n    Cue *e;\n\n    e = PS1_P(Cue, ((Hdr *)p)->cb);\n    g(e->handler);")
    repo, base, tip = _p_repo(tmp_path, tip_c)
    assert _handler_lines(run(repo, base, tip, P_OBJ)) == []


@pytest.mark.parametrize("body", [
    "Cue *e;\n\n    e = PS1_P(Cue, ((Hdr *)p)->cb);\n    e = PS1_P(Cue, ((Hdr *)p)->cb);\n    g(e->handler);",  # written twice
    "Cue *e;\n\n    e = PS1_P(Cue, ((Hdr *)p)->cb) + 1;\n    g(e->handler);",                                   # not the whole value
    "Cue *e;\n\n    e = PS1_P(Other, ((Hdr *)p)->cb);\n    g(e->handler);",                                   # another type
])
def test_ps1p_local_assigned_near_misses_stay_unproven(tmp_path, body):
    tip_c = P_TIP.replace("void ra(u8 *p) {\n    g(PS1_P(Cue, ((Hdr *)p)->cb)->handler);", "void ra(u8 *p) {\n    " + body)
    repo, base, tip = _p_repo(tmp_path, tip_c)
    out = _handler_lines(run(repo, base, tip, P_OBJ))
    assert len(out) == 1 and ("unproven: 1 proven reading function(s) (rb)" in out[0]
                              or "M33: 1 reading function(s) (rb)" in out[0]), out  # ra is never a proven reader


# --- m7-subreclint5 (retro 2026-12-13 #3): the subrec keep-rules: renamed locals, changed strides, file-local twins of shared types ----
WALK_BYTE = "    quad = (Rec *)((u8 *)quad + 0xC); /* PS1-layout */\n"
WALK_TYPED = "    quad = quad + 1;\n"
FX_BASE = "    u8 *slot_bytes;\n    slot_bytes = (u8 *)r;\n    h(slot_bytes);\n"


def _keep_repo(tmp_path, base_body, tip_body, fn="void walk(Rec *quad, s32 n) {\n    while (n--) {\n        h(quad);\n", end="    }\n}\n",
               extra="", header=HDR):
    repo = tmp_path / "k"
    repo.mkdir(parents=True)
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": header, "src/ovl/zz/a.c": '#include "rec.h"\n' + fn + base_body + end}, "base")
    tip = commit(repo, {"src/ovl/zz/a.c": '#include "rec.h"\n' + fn + tip_body + end + extra}, "tip")
    return repo, base, tip


def _keep(tmp_path, *a, **k):
    repo, base, tip = _keep_repo(tmp_path, *a, **k)
    out, notes = [], []
    subreclint.range_findings(subreclint.Git(str(repo)), base, tip, FakeObjects({}), out, notes)
    return out, notes


def test_keep_renamed_parameter_is_a_finding(tmp_path):
    out = findings(*repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C.replace("rd1(Rec *r) {\n    g(r->cnt)", "rd1(Rec *rec) {\n    g(rec->cnt)")}),
                   {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert out == ["src/ovl/zz/a.c:2 rec +? - rename: parameter 1 of rd1 is `r` at BASE and `rec` at TIP: keep the existing name"]


def test_keep_retyped_parameter_with_its_name_is_no_rename(tmp_path):
    out = findings(*repo_with(tmp_path, {"src/ovl/zz/a.c": TIP_C}), {"rd1": [("lh", 2)], "rd2": [("lhu", 4)], "rd3": [("lw", 8)]})
    assert not [x for x in out if " rename: " in x]


def test_keep_renamed_local_is_a_finding(tmp_path):
    # subrec209: `u8 *slot_bytes` became `EffectRec *rec` with all its uses
    out, _ = _keep(tmp_path, FX_BASE, "    Rec *rec;\n    rec = r;\n    h(rec);\n", fn="void fx(Rec *r) {\n", end="}\n")
    assert out == ["src/ovl/zz/a.c:3 rec +? - rename: local 1 of fx is `slot_bytes` at BASE and `rec` at TIP: keep the existing name"]


@pytest.mark.parametrize("tip_body", [
    FX_BASE.replace("    h(slot_bytes);\n", "    h(slot_bytes);\n    {\n        Rec *rec = r;\n        h(rec);\n    }\n"),  # a new local beside
    "    Rec *slot_bytes;\n    slot_bytes = r;\n    h(slot_bytes);\n",                                                  # retyped, name kept
    "    s32 n;\n    n = 0;\n    h(n);\n",                                                                                # pointer -> scalar slot
])
def test_keep_new_or_retyped_local_is_no_rename(tmp_path, tip_body):
    out, _ = _keep(tmp_path, FX_BASE, tip_body, fn="void fx(Rec *r) {\n", end="}\n")
    assert not [x for x in out if " rename: " in x]


def test_keep_byte_stride_to_element_step_is_a_finding(tmp_path):
    # subrec227: `PS1_A((u8 *)quad + 0x28)` became `PS1_A(quad + 1)` (MapQuad 0x28 bytes): same bytes, another form
    out, _ = _keep(tmp_path, WALK_BYTE, WALK_TYPED)
    assert out == ["src/ovl/zz/a.c:5 quad +0xc - stride: `(u8 *)quad + 0xC` (byte offset) became `quad + 1` (element step) in walk: a "
                   "pointer stride is not a field, keep its form (or tag the line `stride-allowed` where the brief allows it)"]


def test_keep_element_step_to_byte_stride_is_a_finding(tmp_path):
    out, _ = _keep(tmp_path, WALK_TYPED, WALK_BYTE)
    assert len(out) == 1 and " stride: `quad + 1` (element step) became `(u8 *)quad + 0xC` (byte offset)" in out[0]


def test_keep_walking_byte_pointer_retyped_to_increment_is_a_finding(tmp_path):
    loop = "    while (n--) {\n        h(p);\n"
    out, _ = _keep(tmp_path, "    u8 *p = (u8 *)quad;\n" + loop + "        p += 0xC;\n", "    u8 *p = (u8 *)quad;\n" + loop + "        p++;\n",
                   fn="void walk(Rec *quad, s32 n) {\n")
    assert out == []                     # `p` stays `u8 *`: `p++` is one byte, both are byte offsets (the step changed, not the form)
    out, _ = _keep(tmp_path / "x", "    u8 *p = (u8 *)quad;\n" + loop + "        p += 0xC;\n", "    Rec *p = quad;\n" + loop + "        p++;\n",
                   fn="void walk(Rec *quad, s32 n) {\n")
    assert len(out) == 1 and " stride: `p += 0xC` (byte offset) became `p++` (element step)" in out[0]


@pytest.mark.parametrize("base_body,tip_body", [
    (WALK_BYTE, WALK_TYPED.replace("\n", " /* stride-allowed */\n")),                        # the brief-allowed tag
    (WALK_BYTE, WALK_BYTE.replace(" /* PS1-layout */", " h(0); /* PS1-layout */")),            # same bytes, same form, line changed
    (WALK_TYPED, WALK_TYPED.replace("\n", " h(0);\n")),
    ("        g(*(s16 *)((u8 *)quad + 0x2)); /* PS1-layout */\n", "        g(quad->cnt);\n"),  # a raw field view is no stride
    ("        n = n + 1;\n", "        n = n + 2;\n"),                                            # arithmetic on a scalar
])
def test_keep_stride_accept_cases(tmp_path, base_body, tip_body):
    out, _ = _keep(tmp_path, base_body, tip_body)
    assert not [x for x in out if " stride: " in x]


TWIN = "typedef struct {\n    u8 a;\n    u8 b;\n    s16 c;\n    u16 d;\n    s16 pad6;\n    s32 e;\n} LocRec;\n"


def test_keep_file_local_twin_of_a_shared_type_is_a_note(tmp_path):
    out, notes = _keep(tmp_path, WALK_BYTE, WALK_BYTE, extra=TWIN)
    assert notes == ["src/ovl/zz/a.c:8 LocRec +0x0 - note: a new file-local type with the member offsets and widths of the shared type Rec "
                     "(include/rec.h): use the shared type where it fits"]
    assert not [x for x in out if "note" in x]           # a note is no finding


@pytest.mark.parametrize("twin", [
    TWIN.replace("    s32 e;\n", "    s16 e;\n    s16 pad_e;\n"),       # a differing width at +8
    TWIN.replace("    u8 b;\n    s16 c;\n", "    u8 b;\n    u8 c;\n    u8 c2;\n"),  # a differing offset/width at +2
])
def test_keep_file_local_type_that_differs_is_no_note(tmp_path, twin):
    _, notes = _keep(tmp_path, WALK_BYTE, WALK_BYTE, extra=twin)
    assert notes == []


def test_keep_cli_prints_notes_before_findings_and_reportlint_reads_them(tmp_path, monkeypatch, capsys):
    import reportlint
    repo, base, tip = _keep_repo(tmp_path, WALK_BYTE, WALK_TYPED, extra=TWIN)
    monkeypatch.setattr(subreclint, "Objects", lambda d: FakeObjects({}))
    rc = subreclint.main(["--range", f"{base}..{tip}", "--root", str(repo)])
    lines = capsys.readouterr().out.strip().split("\n")
    assert rc == 1 and " note: " in lines[0] and lines[-1] == f"subreclint: {len(lines) - 2} finding(s)"
    assert not reportlint.SUBREC_FINDING_RE.fullmatch(lines[0])
    assert all(reportlint.SUBREC_FINDING_RE.fullmatch(x) for x in lines[1:-1])
    assert [x for x in lines[1:-1] if " stride: " in x]


def test_keep_mixed_strides_on_edited_line(tmp_path):
    both = "    h((u8 *)quad + 12, quad + 1);\n"
    out, _ = _keep(tmp_path, both, both.replace("h(", "g("))
    assert not [x for x in out if " stride: " in x]


def test_keep_stride_tag_requires_exact_word(tmp_path):
    out, _ = _keep(tmp_path, WALK_BYTE, WALK_TYPED.rstrip() + " /* no-stride-allowed */\n")
    assert len(out) == 1 and " stride: " in out[0]


def test_keep_explicit_padding_width_matters(tmp_path):
    _, notes = _keep(tmp_path, WALK_BYTE, WALK_BYTE, extra=TWIN.replace("s16 pad6", "u8 pad6"))
    assert notes == []


def test_keep_one_member_twin(tmp_path):
    _, notes = _keep(tmp_path, WALK_BYTE, WALK_BYTE, extra="typedef struct { u32 value; } Single;\n",
                     header=HDR + "typedef struct { s32 word; } Shared;\n")
    assert len(notes) == 1 and "Shared (include/rec.h)" in notes[0]
