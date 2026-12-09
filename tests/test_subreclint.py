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


def test_a_store_over_a_view_of_the_other_signedness_is_cast_sign_even_with_a_proving_load(tmp_path):
    # m7-retrotool28 (retro 2026-12-09 #2): the load elsewhere proves the FIELD's type, not this site's access type; no waiver
    repo, base, tip = _store_repo(tmp_path)
    out = findings(repo, base, tip, {"st": [("sh", 4)], "ld": [("lhu", 4)]})
    assert len(out) == 1 and " cast-sign: declared u16, replaced *(s16 *)((u8 *)r + 0x4) (BASE s16)" in out[0], out
    assert "keep the access raw and tagged" in out[0] and "never a cast on the field" in out[0], out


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


# --- m7-retrotool28: strict signedness for replaced raw views (retro 2026-12-09 #2, the subrec79 shape) ---------------------------
AREA_HDR = HDR + ("typedef struct {\n    s32 pad0;\n    u32 current;\n    s8 key;\n    s8 f09;\n    u8 f0A;\n    u8 f0B;\n} Area;\n"
                  "PS1_LAYOUT(Area, 0xC);\n")


def _view_repo(tmp_path, base_c, tip_c):
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    base = commit(repo, {"include/rec.h": AREA_HDR, "src/ovl/zz/v.c": base_c}, "base")
    return repo, base, commit(repo, {"src/ovl/zz/v.c": tip_c}, "tip")


# BASE: unsigned byte stores through a `u8 *w` local cut from the record at +0x14; a typed load of Area.key elsewhere in the file.
W79_BASE = ('#include "rec.h"\n'
            "void sp(Rec *record, u8 h2, u8 h0) {\n    u8 *w = (u8 *)record + 0x14;\n    w[8] = h2;\n    w[9] = h0;\n}\n"
            "void up(Rec *record) {\n    Area *a = (Area *)((u8 *)record + 0x14);\n    g(a->key);\n}\n")
W79_VIEW = "    u8 *w = (u8 *)record + 0x14;\n    w[8] = h2;\n    w[9] = h0;"
W79_TIP = W79_BASE.replace(W79_VIEW, "    Area *w = (Area *)((u8 *)record + 0x14);\n    w->key = h2;\n    w->f09 = h0;")
W79_OPS = {"sp": [("sb", 0x1C), ("sb", 0x1D)], "up": [("lb", 0x1C)]}


def test_subrec79_shape_u8_local_stores_to_s8_fields_is_cast_sign(tmp_path):
    repo, base, tip = _view_repo(tmp_path, W79_BASE, W79_TIP)
    out = findings(repo, base, tip, W79_OPS)
    assert len(out) == 2, out
    assert out[0].startswith("src/ovl/zz/v.c:4 Area.key +0x8 sb cast-sign: declared s8, replaced w[8] (BASE u8) by a store"), out
    assert out[1].startswith("src/ovl/zz/v.c:5 Area.f09 +0x9 sb cast-sign: declared s8, replaced w[9] (BASE u8) by a store"), out


def test_same_sign_replacement_of_an_indexed_view_passes(tmp_path):
    base_c = W79_BASE.replace("w[8]", "w[10]").replace("w[9]", "w[11]")
    tip_c = base_c.replace("    u8 *w = (u8 *)record + 0x14;\n    w[10] = h2;\n    w[11] = h0;",
                           "    Area *w = (Area *)((u8 *)record + 0x14);\n    w->f0A = h2;\n    w->f0B = h0;")
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    assert findings(repo, base, tip, {"sp": [("sb", 0x1E), ("sb", 0x1F)], "up": [("lb", 0x1C)]}) == []


def test_u16_local_view_load_replaced_by_s16_field_is_cast_sign(tmp_path):
    base_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    u16 *p = (u16 *)r;\n    g(p[1]);\n}\n'
    tip_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    g(r->cnt);\n}\n'
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    out = findings(repo, base, tip, {"rd": [("lh", 2)]})
    assert len(out) == 1 and " cast-sign: declared s16, replaced p[1] (BASE u16) by a load" in out[0], out


def test_u16_local_p2_load_replaced_by_s16_field_is_cast_sign(tmp_path):
    # the brief's form: a `u16 *p` cut from the record, `p[2]` (+0x4) loaded, replaced by an s16 field at +0x4 (here `ucnt` retyped s16)
    base_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    u16 *p = (u16 *)((u8 *)r + 0x0);\n    g(p[2]);\n}\n'
    tip_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    g(r->ucnt);\n}\n'
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    assert findings(repo, base, tip, {"rd": [("lhu", 4)]}) == []          # same signedness: u16 view -> u16 ucnt passes
    repo2 = tmp_path / "r2"
    repo2.mkdir()
    git(repo2, "init", "-q", "-b", "master")
    git(repo2, "config", "user.email", "t@example.invalid")
    git(repo2, "config", "user.name", "t")
    b2 = commit(repo2, {"include/rec.h": AREA_HDR.replace("    u16 ucnt;\n", "    s16 ucnt;\n"), "src/ovl/zz/v.c": base_c}, "base")
    t2 = commit(repo2, {"src/ovl/zz/v.c": tip_c}, "tip")
    out = findings(repo2, b2, t2, {"rd": [("lh", 4)]})
    assert len(out) == 1 and " cast-sign: declared s16, replaced p[2] (BASE u16) by a load" in out[0], out


def test_u16_view_with_offset_and_index_maps_to_the_byte_offset(tmp_path):
    # `(s16 *)r + 1` is +2 (pointer arithmetic counts elements), p[1] then +4: the u16 field ucnt, the other signedness
    base_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    s16 *p = (s16 *)r + 1;\n    g(p[1]);\n}\n'
    tip_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    g(r->ucnt);\n}\n'
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    out = findings(repo, base, tip, {"rd": [("lhu", 4)]})
    assert len(out) == 1 and " cast-sign: declared u16, replaced p[1] (BASE s16)" in out[0], out


def test_scalar_pointer_parameter_index_replaced_by_other_sign_word_is_cast_sign(tmp_path):
    base_c = '#include "rec.h"\nvoid st(u32 *r) {\n    r[2] = 0;\n}\n'
    tip_c = '#include "rec.h"\nvoid st(Rec *r) {\n    r->w8 = 0;\n}\n'
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    out = findings(repo, base, tip, {"st": [("sw", 8)]})
    assert len(out) == 1 and " sw cast-sign: declared s32, replaced r[2] (BASE u32) by a store" in out[0], out


def test_a_cast_on_the_new_load_is_no_fix(tmp_path):
    base_c = '#include "rec.h"\nvoid rd(Rec *r) {\n    u8 *b = (u8 *)r;\n    g(b[8]);\n}\n'
    tip_c = '#include "rec.h"\nvoid rd(Area *r) {\n    g((u8)r->key);\n}\n'
    repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
    out = findings(repo, base, tip, {"rd": [("lbu", 8)]})
    assert len(out) == 1 and " cast-sign: declared s8, replaced b[8] (BASE u8)" in out[0], out


UNDEC_BASE = ('#include "rec.h"\n'
              "void st(u8 *r) {\n    *(ptr *)((u8 *)r + 0x8) = 0; /* PS1-layout */\n}\n"
              "void ld(Rec *r) {\n    g(r->w8);\n}\n")
UNDEC_TIP = UNDEC_BASE.replace("void st(u8 *r) {\n    *(ptr *)((u8 *)r + 0x8) = 0; /* PS1-layout */", "void st(Rec *r) {\n    r->w8 = 0;")


def test_an_undecidable_view_without_a_proving_load_is_cast_sign(tmp_path):
    repo, base, tip = _view_repo(tmp_path, UNDEC_BASE, UNDEC_TIP)
    out = findings(repo, base, tip, {"st": [("sw", 8)], "ld": [("lw", 8)]})   # `lw` shows no signedness: no proof
    assert len(out) == 1 and "whose signedness is undecidable" in out[0], out


def test_the_waiver_stays_for_a_replaced_view_of_undecidable_signedness(tmp_path):
    base_c = ('#include "rec.h"\n'
              "void st(u8 *r) {\n    *(Hptr *)((u8 *)r + 0x2) = 0; /* PS1-layout */\n}\n"
              "void ld(Rec *r) {\n    g(r->cnt);\n}\n")
    tip_c = base_c.replace("void st(u8 *r) {\n    *(Hptr *)((u8 *)r + 0x2) = 0; /* PS1-layout */", "void st(Rec *r) {\n    r->cnt = 0;")
    saved = dict(subreclint.SCALAR)
    subreclint.SCALAR["Hptr"] = (2, None)                    # a halfword view whose signedness the lint cannot decide
    try:
        repo, base, tip = _view_repo(tmp_path, base_c, tip_c)
        assert findings(repo, base, tip, {"st": [("sh", 2)], "ld": [("lh", 2)]}) == []
        out = findings(repo, base, tip, {"st": [("sh", 2)], "ld": [("lhu", 2)]})
        assert any("whose signedness is undecidable" in o for o in out), out
    finally:
        subreclint.SCALAR.clear()
        subreclint.SCALAR.update(saved)
