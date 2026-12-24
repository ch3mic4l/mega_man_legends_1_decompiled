"""tools/extentlint.py, the review lint for the 64-bit PC build's rules (promoted from the swarm's copy): the checks on synthetic C, the swarm's
`ORIG NEW FUNC...` call, the built-in recall cases (`--selftest`), the two documented recall gaps, and `--range A B` on a throwaway git repository
(exit 0 clean, 1 findings, 2 usage or setup error). Nothing here needs game data."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "extentlint.py"
sys.path.insert(0, str(ROOT / "tools"))
import extentlint  # noqa: E402

SCALAR_ADDR = "extern u8 D_80100000;\nvoid f(void) {\n    g(&D_80100000);\n}\n"
CLEAN = "extern u8 D_80100000[];\nvoid f(void) {\n    g(D_80100000);\n}\n"


def lint(new, orig="", funcs=None):
    return extentlint.lint(orig, new, funcs)


def run(*args, cwd=ROOT):
    r = subprocess.run([sys.executable, str(TOOL), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout, r.stderr


def test_player_work_byte_accessor():
    assert not lint("void f(void) { PLW_U8(9)++; PLW_U8(0) &= 0xFC; PLW_U8(0x76) = 0; }")
    assert any("Player_work" in h for h in lint("void f(void) { Player_work[9]++; }"))


@pytest.mark.parametrize("offset", ["i", "i + 1", "-1", "0x5F4"])
def test_player_work_byte_requires_constant_in_record(offset):
    hits = lint(f"void f(int i) {{ PLW_U8({offset}) = 0; }}")
    assert any("PLW_U8 requires" in h for h in hits)


def test_scalar_extern_whose_address_is_used():
    hits = lint(SCALAR_ADDR)
    assert len(hits) == 1 and hits[0].startswith("f:") and "scalar" in hits[0]


def test_array_extern_is_clean():
    assert lint(CLEAN) == []


def test_stage_lookup_only_uses_one_byte_of_its_key():
    prefix = "void indexed(u8 *rec, u8 *key) { rec[0] = key[1]; }\n"
    for call, expected in [
        ("Table_lookup_entry_stage((u8 *)r, (u8 *)&r->f0C)", 0),
        ("indexed((u8 *)r, (u8 *)&r->f0C)", 1),
        ("Table_lookup_entry_stage((u8 *)&r->f0C, 0)", 1),
        ("Table_lookup_entry_stage((u8 *)r, (u8 *)&r->f0C + 1)", 1),
    ]:
        text = prefix + "void f(StgRec *r) {\n    " + call + ";\n}\n"
        hits = [h for h in lint(text, funcs=["f"]) if "field's address as a byte pointer" in h]
        assert len(hits) == expected, (call, hits)


@pytest.mark.parametrize("args", [
    "(s32 *)&r->f1C, (s16 *)&r->pos",
    "(s32 *)((u8 *)r + 0x1C) /* PS1-layout */,\n"
    "        (s16 *)((u8 *)r + 0x14) /* PS1-layout */",
    "fix, (s16 *)&local",
    "(signed int *)&local, pos",
    "fix, (signed short *)&local",
    "(const s32 *)&local, pos",
    "fix, (s16 volatile *)&local",
    "PS1_P(s32, addr + 0x1C), PS1_P(s16, addr + 0x14) /* PS1-layout */",
])
def test_indexed_motion_callee_rejects_cast_arguments_even_when_tagged(args):
    hits = lint("void f(void) {\n    Math_round_fixed_to_s16(" + args + ");\n}\n")
    assert sum("[3e]" in h for h in hits) == 1


def test_indexed_motion_callee_accepts_array_members_and_local_arrays():
    text = """void f(StgMotionArr *r) {
    s32 fix[3];
    s16 pos[3];
    Math_round_fixed_to_s16(r->fix.values, r->pos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values,
                  ((StgMotionArr *)r)->pos.values);
    Math_round_fixed_to_s16(fix, pos);
}
"""
    assert not any("[3e]" in h for h in lint(text))


def test_indexed_motion_scalar_coordinate_addresses_still_fail_extent_check():
    text = extentlint.SELFTEST_PRELUDE + """void f(Mv *m) {
    Math_round_fixed_to_s16(&m->fix.x, &m->pos.x); /* PS1-layout */
}
"""
    assert sum("[3d]" in h for h in lint(text)) == 2


def test_indexed_motion_guard_checks_each_call_and_ignores_comments():
    text = """void f(void) {
    /* Math_round_fixed_to_s16((s32 *)&x, (s16 *)&y); */
    Math_round_fixed_to_s16(fix, pos);
    Math_round_fixed_to_s16(fix, (s16 *)&p); /* PS1-layout */
    Math_round_fixed_to_s16((s32 *)&v, pos);
}
"""
    assert sum("[3e]" in h for h in lint(text)) == 2


def test_logical_and_with_the_scalar_is_not_an_address():
    assert lint("extern u8 D_80100000;\nvoid f(void) {\n    s32 x;\n    x = 1 && D_80100000;\n}\n") == []


def test_return_of_element_zero_is_not_a_declared_extent():
    """`return D[0];` is a read, not a declaration of extent 0 (rule 6); a real declared extent still finds the index past it."""
    assert lint("extern s16 D_80100000[];\ns32 f(void) {\n    return D_80100000[0];\n}\n") == []
    hits = lint("extern s16 D_80100000[2];\ns32 f(void) {\n    return D_80100000[2];\n}\n")
    assert len(hits) == 1 and "past the declared extent 2" in hits[0]


def test_asm_labels_do_not_hide_repeated_c_declarations():
    word = 'extern s32 Head __asm__("Data");\n'
    array = 'extern u8 Bytes[] __asm__("Data");\n'
    assert not lint(word + array)
    assert lint(word + array + word)[0].startswith("Head: declared 2 times (lines 1, 3)")
    assert lint(array + "extern u8 Bytes[];\n")[0].startswith("Bytes: declared 2 times")


def test_only_opposite_ps1exact_arms_can_split_a_prototype():
    pc = "void Visit(u32 *a, s16 *keep);\n"
    ps1 = "void Visit(u32 *a);\n"
    text = ("#ifdef NON_MATCHING\n" + pc + "void Step(void) {}\n#else\n" + ps1
            + "/* PS1EXACT(M11): the PS1 callee retains its own state. */\nvoid Step(void) {}\n#endif\n")
    assert not lint(text)
    assert lint(text + ps1, text)[0].startswith("Visit: declared 3 times")
    assert lint(text.replace("#else", "#elif OTHER\n#else"))[0].startswith("Visit: declared 2 times")
    assert lint(text.replace(ps1, "").replace(pc, pc + ps1), text)[0].startswith("Visit: declared 2 times")


def test_declaration_without_prototype_is_new_only():
    assert lint("void Lint_probe();\n")[0].startswith("Lint_probe: declared without parameters")
    assert lint("void Lint_probe();\n", orig="void Lint_probe();\n") == []        # the line stood in ORIG


@pytest.mark.parametrize("stmt", ["return same();", "else same();", "do same();"])
def test_a_statement_calling_a_parameterless_function_is_no_declaration(stmt):
    # m7-checkhard4 #3 (lane3 m7-stgfn2 review P3 #6): st00_Stg_tile_trigger_wait.c's `return same();` beside `same(void)`
    src = f"static int same(void) {{\n    return 1;\n}}\nint f(void) {{\n    if (g)\n        h();\n    {stmt}\n}}\n"
    assert lint(src) == []
    # a real parameterless declaration on the next line is still a finding
    assert lint(src + "int same2();\n")[0].startswith("same2: declared without parameters")
    assert lint("static int returned();\n")[0].startswith("returned: declared without parameters")


def test_only_changed_functions_are_judged():
    old = SCALAR_ADDR
    new = SCALAR_ADDR + "void h(void) {\n    g(D_80100000);\n}\n"
    assert lint(new, orig=old) == []          # f is unchanged against ORIG, h is clean


def test_known_gap_unspaced_and_ampersand_is_missed():
    """KNOWN GAP (docs/extentlint-known-gaps.md, 1): `x&&&D` written without spaces: the unary `&` after `&&` is skipped. This asserts the gap so
    the day it is fixed this test fails and is flipped to expect the hit; no such spelling exists in src/."""
    assert lint("extern u8 D_80100000;\nvoid f(void) {\n    s32 x;\n    x = 1 &&&D_80100000;\n}\n") == []
    assert lint("extern u8 D_80100000;\nvoid f(void) {\n    s32 x;\n    x = 1 && &D_80100000;\n}\n") != []     # the spaced form is caught


def test_known_gap_cast_to_unknown_lowercase_typedef_is_missed():
    """KNOWN GAP (docs/extentlint-known-gaps.md, 2): `(word_t)&D`, a cast to a lowercase typedef not in SIZE, is read as a parenthesised operand."""
    assert lint("extern u8 D_80100000;\nvoid f(void) {\n    s32 x;\n    x = (word_t)&D_80100000;\n}\n") == []
    assert lint("extern u8 D_80100000;\nvoid f(void) {\n    s32 x;\n    x = (u32)&D_80100000;\n}\n") != []


def test_selftest_recall_cases_pass():
    rc, out, err = run("--selftest")
    assert rc == 0, out + err
    assert "FAIL" not in out


def test_swarm_call_orig_new_funcs(tmp_path):
    (tmp_path / "o.c").write_text("")
    (tmp_path / "n.c").write_text(SCALAR_ADDR)
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), "f")
    assert rc == 1 and out.startswith("LINT f:")
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), "other")        # the listed function is not the bad one
    assert rc == 0 and out == ""


def test_usage_errors_exit_2():
    assert run()[0] == 2
    assert run("--nonsense")[0] == 2
    assert run("--range", "onlyone")[0] == 2


@pytest.fixture()
def repo(tmp_path):
    def git(*a):
        subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp_path, check=True, capture_output=True)
    git("init", "-q")
    (tmp_path / "include" / "ovl").mkdir(parents=True)
    (tmp_path / "include" / "ovl" / "empty.h").write_text("")
    (tmp_path / "src" / "ovl" / "st99").mkdir(parents=True)
    (tmp_path / "src" / "ovl" / "st99" / "text.c").write_text(CLEAN)
    git("add", "-A")
    git("commit", "-qm", "a")
    sha = lambda: subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, capture_output=True, text=True, check=True).stdout.strip()
    return tmp_path, git, sha


def test_range_clean_and_finding(repo):
    d, git, sha = repo
    a = sha()
    (d / "src" / "ovl" / "st99" / "text.c").write_text(CLEAN + "void Fine_one(void) {\n    g(D_80100000);\n}\n")
    git("commit", "-qam", "b")
    b = sha()
    rc, out, err = run("--range", a, b, cwd=d)
    assert rc == 0 and out == "" and "0 hit(s)" in err
    (d / "src" / "ovl" / "st99" / "text.c").write_text(CLEAN + "void Lint_probe();\n")
    git("commit", "-qam", "c")
    c = sha()
    rc, out, err = run("--range", b, c, cwd=d)
    assert rc == 1 and "LINT src/ovl/st99/text.c: Lint_probe" in out
    rc, out, err = run("--range", a, b, cwd=d)          # reads the commits, not the working tree: the earlier range stays clean
    assert rc == 0


def test_range_reads_git_not_the_working_tree(repo):
    d, git, sha = repo
    a = sha()
    (d / "src" / "ovl" / "st99" / "text.c").write_text(CLEAN + "void Lint_probe();\n")
    git("commit", "-qam", "b")
    b = sha()
    (d / "src" / "ovl" / "st99" / "text.c").write_text(CLEAN)              # an uncommitted edit that would hide it
    rc, out, _ = run("--range", a, b, cwd=d)
    assert rc == 1 and "Lint_probe" in out


def test_range_a_new_file_counts_every_line(repo):
    d, git, sha = repo
    a = sha()
    (d / "src" / "ovl" / "st99" / "text_new.c").write_text(SCALAR_ADDR)
    git("add", "-A")
    git("commit", "-qm", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "text_new.c: f:" in out


def test_range_bad_commit_exits_2(repo):
    d, _, sha = repo
    rc, out, err = run("--range", "no-such-commit", sha(), cwd=d)
    assert rc == 2 and "extentlint --range" in err


def test_range_renamed_file_with_changed_function_is_judged(repo):
    d, git, sha = repo
    pad = CLEAN + "".join(f"void Pad_{i}(void) {{\n    g(D_80100000);\n}}\n" for i in range(30))
    (d / "src" / "ovl" / "st99" / "text.c").write_text(pad)
    git("commit", "-qam", "pad")
    a = sha()
    git("mv", "src/ovl/st99/text.c", "src/ovl/st99/text_9.c")
    (d / "src" / "ovl" / "st99" / "text_9.c").write_text(pad + "void Lint_probe();\n")      # git reports R09x: the old filter skipped it
    git("add", "-A")
    git("commit", "-qm", "rename and change")
    assert subprocess.run(["git", "diff", "--name-status", a, sha()], cwd=d, capture_output=True, text=True).stdout.startswith("R")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "LINT src/ovl/st99/text_9.c: Lint_probe" in out


@pytest.mark.parametrize("text, count", [
    ("void func_80100010();\n", 1),
    ("void func_80100010(void);\n" * 2, 1),
    ("void func_80100010();\nvoid func_80100010(s32 x) {\n}\n", 2),
])
def test_range_inherits_renamed_declaration_checks(repo, text, count):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text(text)
    git("commit", "-qam", "inherited declarations")
    base = sha()
    p.write_text(text.replace("func_80100010", "Scene_stop"))
    git("commit", "-qam", "name function")
    git("mv", "src/ovl/st99/text.c", "src/ovl/st99/moved.c")
    git("commit", "-qm", "move file")
    tip = sha()
    (d / "src/ovl/st99/moved.c").write_text("void New_bad();\n")
    rc, out, err = run("--range", base, tip, cwd=d)
    assert rc == 0, out + err
    assert len(out.splitlines()) == count
    assert all(line.startswith("inherited: LINT src/ovl/st99/moved.c: Scene_stop:") for line in out.splitlines())
    assert "0 hit(s)" in err


@pytest.mark.parametrize("old, new, finding", [
    ("void func_80100010(void);\n" * 2, "void Scene_stop(void);\n" * 3, "declared 3 times"),
    ("void func_80100010();\nvoid func_80100010(void) {\n}\n",
     "void Scene_stop();\nvoid Scene_stop(s32 x) {\n}\n", "but defined with parameters"),
    ("void func_80100010();\n" + CLEAN, "void Scene_stop();\n" + SCALAR_ADDR, "scalar"),
])
def test_range_rename_does_not_hide_new_declarations_or_body_findings(repo, old, new, finding):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text(old)
    git("commit", "-qam", "before rename")
    base = sha()
    p.write_text(new)
    git("commit", "-qam", "rename and change")
    rc, out, err = run("--range", base, sha(), cwd=d)
    assert rc == 1, out + err
    assert any(line.startswith("LINT ") and finding in line for line in out.splitlines())


EMPTY_BODY_COMMENT = (
    "typedef struct { s32 vx, vy, vz, pad; } VECTOR;\n"
    "void f(StgRec *arg0) {} /* called through a table; the parameter is unused */\n"
    "\n"
    "extern VECTOR D_8011E4FC[1];\n"
    "\n"
    "void g(void) {\n"
    "    h(D_8011E4FC[0].vx);\n"
    "}\n"
)


def test_empty_function_with_a_trailing_comment_does_not_swallow_the_next_declaration():
    # the BODY regex took `{} /* ... */` for an unclosed brace and ran on to the next `^}`, so the `[1]` declaration below counted as an access in f
    assert lint(EMPTY_BODY_COMMENT) == []
    assert lint(EMPTY_BODY_COMMENT.replace("/* called", "// called").replace(" */", "")) == []


def test_comma_expression_assignment_makes_a_table_alias():
    """8b: a byte pointer set as the first operand of a parenthesized comma expression to a table `D_x` is a table alias (st00 Stg_watch_update's
    `slot = D_801224EC` cursor); one set that way to a record is still a byte view of the record."""
    table = ("extern u8 D_80100000[], D_80100001[];\nvoid f(StgRec *rec) {\n    u8 *code, *slot;\n\n"
             "    if (g() && (slot = D_80100000, D_80100001[0] != 0xFF)) {\n        code = slot + 1;\n        h(code[0], slot[0]);\n    }\n}\n")
    assert not [h for h in lint(table) if "byte view of a record" in h]
    record = table.replace("(slot = D_80100000,", "(slot = (u8 *)rec,")
    assert [h for h in lint(record) if "byte view of a record" in h]


# Check 10 and its one ruled site (m7-mainname34 r1, orchestrator 2026-11-25 20:40): st0e's `void St0e_step_cardon_scene_actor();` (was `func_801021D4`) is allowed by the user
# ruling of 2026-11-01 (fewer arguments from St0e_init_scene_actor; the callee never reads the other two). The allow entry names the path, the
# function and the exact declaration, so no other empty-paren declaration passes.
RULED_PATH = "src/ovl/st0e/ruins_actors.c"
RULED_SRC = ("typedef struct { s32 f00; } StgRec;\nvoid St0e_step_cardon_scene_actor();\nvoid St0e_caller(StgRec *actor) {\n    St0e_step_cardon_scene_actor(actor);\n}\n"
             "void St0e_step_cardon_scene_actor(StgRec *rec, s32 unused1, s32 unused2) {\n    rec->f00 = 0;\n}\n")
CHECK10 = "declared `St0e_step_cardon_scene_actor()` (no prototype) but defined with parameters"


def check10_hits(src, path, name="St0e_step_cardon_scene_actor"):
    return [h for h in extentlint.lint(src, src, None, path=path) + extentlint.lint("", src, {name}, path=path)
            if "(no prototype) but defined with parameters" in h]


def test_check1_honours_the_same_ruled_site_only():
    assert extentlint.lint("", "void St0e_step_cardon_scene_actor();\n", path=RULED_PATH) == []
    assert extentlint.lint("", "void St0e_step_cardon_scene_actor();\n", path="src/ovl/st0e/stage_entry_and_cutscene.c")[0].startswith("St0e_step_cardon_scene_actor: declared without parameters")
    assert extentlint.lint("", "void func_80102104();\n", path=RULED_PATH)[0].startswith("func_80102104: declared without parameters")


def test_check10_ruled_site_passes():
    assert check10_hits(RULED_SRC, RULED_PATH) == []
    assert check10_hits(RULED_SRC, "/home/x/MML1-lane3/" + RULED_PATH) == []     # any worktree's copy of that path
    assert extentlint.ruled_empty_paren(RULED_PATH, "St0e_step_cardon_scene_actor", "void St0e_step_cardon_scene_actor();").startswith("user 2026-11-01")


@pytest.mark.parametrize("path", [None, "src/ovl/st0e/stage_entry_and_cutscene.c", "src/ovl/st13/text_8010148C.c", "src/ovl/st0e/xtext_8010148C.c"])
def test_check10_same_declaration_elsewhere_still_fails(path):
    hits = check10_hits(RULED_SRC, path)
    assert hits and all(CHECK10 in h for h in hits)


def test_check10_unruled_declaration_in_the_ruled_file_still_fails():
    src = RULED_SRC.replace("St0e_step_cardon_scene_actor", "func_80102104")
    hits = check10_hits(src, RULED_PATH, "func_80102104")
    assert hits and "func_80102104: declared `func_80102104()`" in hits[0]
    # another spelling of the ruled declaration is not the ruled line either
    src = RULED_SRC.replace("void St0e_step_cardon_scene_actor();", "extern void St0e_step_cardon_scene_actor();")
    assert check10_hits(src, RULED_PATH)


@pytest.mark.parametrize("inherited", [False, True])
def test_check10_range_honours_the_ruled_path_only(repo, inherited):
    d, git, sha = repo
    (d / "src" / "ovl" / "st0e").mkdir(parents=True)
    old = RULED_SRC if inherited else RULED_SRC.replace("void St0e_step_cardon_scene_actor();\n", "")
    (d / "src" / "ovl" / "st0e" / "ruins_actors.c").write_text(old)
    (d / "src" / "ovl" / "st99" / "text.c").write_text(old)
    git("add", "-A")
    git("commit", "-qm", "b")
    a = sha()
    for p in ("src/ovl/st0e/ruins_actors.c", "src/ovl/st99/text.c"):        # change St0e_step_cardon_scene_actor's body in both files
        (d / p).write_text(RULED_SRC.replace("rec->f00 = 0;", "rec->f00 = 1;"))
    git("commit", "-qam", "c")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    # An unchanged declaration stays visible as inherited after a body edit;
    # introducing the same declaration must still fail outside the ruled path.
    assert rc == (0 if inherited else 1)
    prefix = "inherited: " if inherited else ""
    assert f"{prefix}LINT src/ovl/st99/text.c: St0e_step_cardon_scene_actor: declared `St0e_step_cardon_scene_actor()`" in out
    assert "src/ovl/st0e/" not in out


@pytest.mark.parametrize("search", ["strchr", "strrchr"])
@pytest.mark.parametrize("qual", ["", "const "])
def test_toolcarry1_string_search_cursor(search, qual):
    text = f"""void f({qual}char *line) {{
    {qual}char *p, *end;
    end = {search}(line, ';');
    p = end + 1;
    p = p + 1;
}}
"""
    assert lint(text) == []


def test_toolcarry1_string_search_keeps_byte_record_checks():
    text = """void f(u8 *record) {
    u8 *end = strchr(record, ';');
    u8 *p = end + 1;
}
"""
    assert any("end + CONST" in h for h in lint(text))


@pytest.mark.parametrize("view", [
    "char *rec = (char *)r;",
    "const char *rec = (const char *)r;",
    "char *rec;\n    rec = (char *)r;",
    "char *v = (char *)r;\n    char *rec = v;",
])
def test_toolcarry2_string_search_keeps_cast_record_view_checks(view):
    """toolcarry1 review #2: a char pointer cast from a record is a byte view, not a string; its strchr cursor stays checked."""
    text = f"""void f(Rec *r) {{
    {view}
    char *end = strchr(rec, 0);
    char *p = end + 4;
}}
"""
    assert any("end + CONST" in h for h in lint(text))


@pytest.mark.parametrize("view", [
    "char *rec = ((char *)r);",
    "char *rec = ( (const char *) r );",
    "char *rec;\n    rec = ((char *)r);",
    "char *v = ((char *)r);\n    char *rec = (v);",
    "char *v = (char *)r;\n    char *rec = ((v));",
])
def test_decompprep1_string_search_keeps_parenthesized_cast_view_checks(view):
    """toolcarry2 review #2 (m7-decompprep1): enclosing parentheses do not hide the cast record view or its copies."""
    text = f"""void f(Rec *r) {{
    {view}
    char *end = strchr(rec, 0);
    char *p = end + 4;
}}
"""
    assert any("end + CONST" in h for h in lint(text))


@pytest.mark.parametrize("qual", ["", "const "])
def test_decompprep1_string_search_cursor_from_parenthesized_string(qual):
    """String-buffer controls stay clean with parentheses: a copy `(line)` of a string parameter is no record view."""
    text = f"""void f({qual}char *line) {{
    {qual}char *s = (line);
    {qual}char *end = strchr(s, ';');
    {qual}char *p = end + 1;
}}
"""
    assert lint(text) == []


def test_toolcarry1_string_search_cursor_from_buffer():
    text = """void f(void) {
    char input[80];
    for (const char *p = input; *p;) {
        const char *end = strchr(p, ';');
        if (!end) break;
        p = end + 1;
    }
}
"""
    assert lint(text) == []


# --- m7-toolcarry5 r1 (carried row 201 #1): string cursors from strchr/strrchr/strstr/strpbrk are strings, not record views -----

def test_toolcarry5_row201_card_host_shape():
    """The exact shape carrysweep1's review found at src/pc/win/card_host_win.c:86 and :104."""
    text = """void f(const char *s) {
    const char *p;
    const char *end = strchr(s, ':');
    p = end + 1;
}
"""
    assert lint(text) == []


@pytest.mark.parametrize("init", [
    'strstr(s, "--")',                  # the other libc searches return cursors too
    'strpbrk(s, ":/")',
    "strchr(s + 1, ':')",               # a search started past the first byte
    "strrchr(s - 0, '/')",
    "strchr(strchr(s, ':') + 1, ':')",  # a search over another search's cursor
    'strpbrk(strstr(s, "x"), ":")',
    "(char *)strchr((s), ':')",
])
def test_toolcarry5_string_search_cursor_shapes(init):
    text = f"""void f(char *s) {{
    char *end = {init};
    char *p = end + 2;
}}
"""
    assert not [h for h in lint(text) if "end + CONST" in h]


@pytest.mark.parametrize("view,init", [
    ("char *rec = (char *)r;", 'strstr(rec, "x")'),
    ("char *rec = (char *)r;", "strchr(rec + 4, 0)"),
    ("char *rec = (char *)r;", "strchr(strchr(rec, 0) + 1, 0)"),
    ("", 'strpbrk((char *)r, "x")'),
    ("", "strchr(r->name, 0)"),                       # a member: its type is not read, so no string verdict
])
def test_toolcarry5_record_views_through_new_shapes_still_report(view, init):
    text = f"""void f(Rec *r) {{
    {view}
    char *end = {init};
    char *p = end + 4;
}}
"""
    assert any("end + CONST" in h for h in lint(text))


@pytest.mark.parametrize("init", [
    'strstr(s + n ? rec : s, "x")',                   # toolcarry5 review #1: a conditional is no offset (plain cursor branch)
    'strstr(strchr(s, 0) + n ? rec : s, "x")',        # the same through the nested-search branch
    'strstr(s - 1 ? rec : s, "x")',
    'strstr((s + n, rec), "x")',                      # a comma expression's value is its last operand
    'strstr(s + (n ? 1 : 0) ? rec : s, "x")',         # a conditional inside parentheses hides none at the top level
    'strstr(s += n, "x")',                            # an assignment is not an offset
    'strstr(s + n || rec, "x")',
])
def test_toolcarry5fix1_conditional_offsets_still_report(init):
    """m7-toolcarry5fix1: the offset suffix after a string base may not swallow a top-level conditional, comma, assignment or
    logical expression that can pick the record view `rec` instead; these report as at BASE."""
    text = f"""void f(char *s, Rec *r, int n) {{
    char *rec = (char *)r;
    char *end = {init};
    char *p = end + 4;
}}
"""
    assert any("end + CONST" in h for h in lint(text))


@pytest.mark.parametrize("init", [
    "strchr(s + n, ':')",                              # plain offsets still clear
    "strchr(s - 1, ':')",
    "strchr(s + (n ? 1 : 2), ':')",                    # a conditional inside parentheses is part of the offset
    "strchr(s + t[n] * 2, ':')",
    "strchr(strchr(s, ':') + n, ':')",
    "strchr(strchr(s, ':') - 1, ':')",
])
def test_toolcarry5fix1_plain_offsets_still_clear(init):
    text = f"""void f(char *s, Rec *r, int n, int *t) {{
    char *rec = (char *)r;
    char *end = {init};
    char *p = end + 4;
}}
"""
    assert not [h for h in lint(text) if "end + CONST" in h]


def test_toolcarry5_byte_pointer_from_strstr_still_reports():
    text = """void f(u8 *record) {
    u8 *end = strstr(record, "x");
    u8 *p = end + 1;
}
"""
    assert any("end + CONST" in h for h in lint(text))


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


def test_an_entry_alias_line_is_not_an_extent_finding():
    """The line names an offset and a size, but it is the declared, lint-checked form (tools/dualentry.py checks its bounds): no hit
    for the new file, for the change that adds the lines, or when the host and the alias are the functions asked for."""
    assert lint(ENTRY_ALIAS_SRC) == []
    assert lint(ENTRY_ALIAS_SRC, ENTRY_ALIAS_SRC.split("/* the second")[0]) == []
    assert lint(ENTRY_ALIAS_SRC, "", {"f_host", "f_tail"}) == []


def test_toolcarry6fix1_in_file_chained_globals(repo):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text("extern s32 D_80100000[4];\nextern s32 D_80100004[4];\n")
    git("commit", "-qam", "distinct names")
    base = sha()
    for old in ("D_80100000", "D_80100004"):
        p.write_text(p.read_text().replace(old, "Scene_shared"))
        git("commit", "-qam", "name global")
    rc, out, err = run("--range", base, sha(), cwd=d)
    assert rc == 1, out + err
    assert any(line.startswith("LINT ") and "declared 2 times" in line for line in out.splitlines()), out


def test_toolcarry6fix1_new_block_scope_prototype(repo):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text("void func_80100010();\nvoid caller(void) {\n}\n")
    git("commit", "-qam", "old file scope declaration")
    base = sha()
    p.write_text("void func_80100010();\nvoid caller(void) {\n    extern void func_80100010();\n}\n")
    git("commit", "-qam", "new block scope declaration")
    rc, out, err = run("--range", base, sha(), cwd=d)
    assert rc == 1, out + err
    assert any(line.startswith("LINT ") and "declared without parameters" in line for line in out.splitlines()), out


@pytest.mark.parametrize("decl", ["char **argv", "char *argv[]", "char * /* vector */ * argv"])
def test_main_argv(decl):
    assert not lint(f'int main(int argc, {decl}) {{\n    return strcmp(argv[1], "--version");\n}}')


@pytest.mark.parametrize("head, local, view", [
    # a pointer to pointers: `argv[1]` is an element, no byte offset, whatever the function (m7-hooklint20a; hits before the two rules met)
    ("int helper(int argc, char **argv)", "", False),
    ("int main(int argc, char *argv)", "", True),
    ("int main(int argc, u8 **argv)", "", False),
    ("int main(char **argv, int argc)", "", False),
    ("int main(char **argv)", "", False),
    ("int main(int argc, char **argv, int extra)", "", False),
    ("int main(void)", "char *argv;", True),
    ("int main(int argc, char **argv)", "char *argv;", True),
    ("int helper(int argc, char **argv)", "char *argv;", True),
    ("int helper(int argc, u8 **argv)", "u8 *argv;", True),
])
def test_record_named_argv(head, local, view):
    source = f"{head} {{\n    {{ {local}\n        use(argv[1]);\n    }}\n}}"
    assert any("argv[CONST]" in h for h in lint(source)) == view


FLOAT_PLANE = """void Picture(const u8 *rgb, float *plane, float *out, int stride) {
    int x;
    for (x = 0; x < 4; x++) {
        const u8 *p = rgb + x * 3;
        out[x] = (float)p[x];
    }
    for (x = 0; x < 4; x++) {
        const float *p = plane + x;
        out[x] = p[1] - p[-1] + p[stride];
    }
%s}
"""


def test_an_index_into_a_float_array_is_no_record_view():
    """A `float *p` in one block and a `u8 *p` in another (src/pc/features/fsr1/fsr1.c, pc_fsr1_picture)."""
    assert lint(FLOAT_PLANE % "") == []


@pytest.mark.parametrize("line", [
    "    { const u8 *p = rgb; out[0] = p[1]; }\n",                                                 # a byte pointer after the float's block
    "    { float *p = plane; { const u8 *p = rgb; out[0] = p[1]; } }\n",                           # inside it
    "    for (float *p = plane; p < out; p++) x++;\n    { const u8 *p = rgb; out[0] = p[1]; }\n",
    "    { float *p = plane; out[0] = p[0]; }\n    { const u8 *q = rgb, *p = q; out[0] = p[1]; }\n",
    "    { const u8 *p = rgb; float y = *p; out[0] = y + p[1]; }\n",                                  # `= *p` declares nothing
    "    { float *p = plane; out[0] = ((u8 *)p)[4]; }\n",                                          # a byte view of the floats themselves
])
def test_a_byte_pointer_beside_a_float_one_of_its_name_is_still_a_view(line):
    hits = lint(FLOAT_PLANE % line)
    assert len(hits) == 1 and "offsets a byte view of a record" in hits[0], hits


# --- m7-bindings20afix1 r1: text parameters and cursors into arguments are no record views -------------------------------------------------

@pytest.mark.parametrize("source", [
    # src/pc/features/options/bindings.c, pc_bindings_label; an empty text
    "void label(int row, char *out, size_t size) {\n    if (size > 0) out[0] = (char)toupper((unsigned char)out[0]);\n    use(out + 4);\n}",
    "void inputs(const Table *t, char *out, size_t size) {\n    *out = 0;\n    out[1] = 0;\n}",
    # src/pc/features/overlay/overlay_font.c, point
    "static void point(const char *s, float out[2]) {\n    out[0] = (float)(s[0] - 'A');\n    out[1] = (float)(s[1] - 'A');\n}",
    # fbcensus.c, fbcensus_begin_dir
    "int begin(const char *dir, const char *leg) {\n    const char *base = leg != NULL ? strrchr(leg, '/') : NULL;\n"
    "    base = base != NULL ? base + 1 : leg != NULL && *leg != '\\0' ? leg : \"run\";\n    return use(base);\n}",
    "int main(int argc, char **argv) {\n    const char *name = argv[1];\n    return name[0] == '-' && name[1] == 'x';\n}",
    "int other(int n, char *argv[]) {\n    char *name = argv[n - 1];\n    return use(name + 2);\n}",
    "int env(void) {\n    const char *home = getenv(\"HOME\");\n    return home != NULL && home[0] == '/';\n}",
], ids=["label", "empty", "point", "fbcensus", "argv", "argv-vector", "getenv"])
def test_text_is_no_record_view(source):
    assert lint(source) == []


@pytest.mark.parametrize("source,view", [
    ("void f(REC *r) {\n    char *rec = (char *)r;\n    rec[4] = 0;\n}", "rec[CONST]"),
    ("void f(REC *r) {\n    const char *rec = (const char *)r;\n    use(rec[4]);\n}", "rec[CONST]"),
    ("void f(u8 *out, size_t size) {\n    out[4] = 0;\n}", "out[CONST]"),
    ("void f(char *out) {\n    out[4] = 0;\n}", "out[CONST]"),
    ("void f(char *out, int row) {\n    out[4] = 0;\n}", "out[CONST]"),
    ("void f(char *out, REC *r, size_t size) {\n    out[4] = 0;\n}", "out[CONST]"),                  # the size is not its own
    ("void f(char *out, size_t size, REC *r) {\n    out = (char *)r;\n    out[4] = 0;\n}", "out[CONST]"),
    ("void f(const char *s, REC *r) {\n    if (r) s = r->bytes;\n    use(s[4]);\n}", "s[CONST]"),
    ("void f(const char *s, REC *r) {\n    { u8 *s = (u8 *)r; s[4] = 0; }\n}", "s[CONST]"),            # another variable of the name
    ("void f(const char *s) {\n    find(&s);\n    use(s[4]);\n}", "s[CONST]"),
    ("void f(const char *s) {\n    if (ready && &s) use(s[4]);\n}", "s[CONST]"),
    ("void f(const char *s) {\n    if (ready&&&s) use(s[4]);\n}", "s[CONST]"),
    ("void f(const char *s) {\n    use(((u8 *)s)[4]);\n}", "((u8 *)NAME)[CONST]"),
    ("void f(const char *s, char *rec) {\n    const char *p = s ? s : rec;\n    use(p[4]);\n}", "p[CONST]"),
    ("void f(int n, u8 **argv) {\n    char *p = argv[1];\n    use(p[4]);\n}", "p[CONST]"),
    ("void f(int n) {\n    char *p = Record_of(n);\n    use(p[4]);\n}", "p[CONST]"),
], ids=["cast", "const-cast", "u8-with-size", "no-size", "int-is-no-size", "anothers-size", "set-to-record", "set-to-member", "hidden", "address",
        "and-address", "and-address-close",
        "cast-text", "one-branch", "u8-vector", "a-call"])
def test_the_nearest_record_views_still_hit(source, view):
    hits = lint(source)
    assert any("offsets a byte view of a record" in h and view in h for h in hits), hits


# --- m7-bindings20afix2 r1: the exemption needs every write of the pointer to be a form the rule knows ----------------------------------------

@pytest.mark.parametrize("line", [
    "p = text, p = (char *)r;",                                 # bindings20afix1 review #1
    "for (p = text; n; n--, p = (char *)r) use(n);",
    "for (p = text, p = (char *)r; n; n--) use(n);",
    "if ((p = (char *)r) != NULL) use(n);",
    "while (n && (p = r->bytes)) n--;",
    "set(&p, r);",
    "set(&(p), r);",
    "set(n, &((p)));",
    "use(next(n, p = (char *)r));",
    "use(n ? p = (char *)r : text);",
    "q = p = (char *)r;",
    "(p) = (char *)r;",
    "if (n) (p) = (char *)r;",
    "else_of(n); if (n) use(n); else (p) = (char *)r;",
    "LVALUE(p) = (char *)r;",
    "p += (char *)r - p;",
    "p -= p - r->bytes;",
    "p ^= n;",
    "p = n ? text, (char *)r : text;",
    "p = \"x\" + ((char *)r - text);",
    "p = getenv(\"HOME\") + (r->bytes - text);",
    "p = strchr(rec, ':');",                                    # a search over a pointer that is no text
    "asm(\"\" : \"=r\"(p) : \"r\"(r));",
    "typeof(text) *p = r;",
    "p =\n#ifdef X\n    text\n#else\n    (char *)r\n#endif\n    ;",
], ids=["comma", "for-step", "for-start", "condition", "loop-condition", "address", "address-parens", "address-2-parens", "nested-call", "branch", "chain",
        "parens", "parens-after-if", "parens-after-else", "macro", "add-difference", "subtract-difference", "other-operator", "comma-in-branch",
        "literal-offset", "getenv-offset", "search-of-a-record", "asm", "typeof", "preprocessor"])
def test_one_write_not_understood_ends_the_text_exemption(line):
    source = "void f(const char *text, int n, REC *r) {\n    char *rec = r->bytes;\n    const char *p = text, *q;\n    %s\n    use(p[4]);\n}" % line
    info = extentlint.byte_pointer_info
    assert "p" not in info(source.replace(line, "use(n);"))[0]                       # without the line it is text
    if "strchr" in line or '"x"' in line:                       # string cursors and aliases by the older rules of byte_pointer_info; the text rule alone:
        head, body = extentlint.blank_noncode(source).split("{", 1)
        args = ["const char *text", " int n", " REC *r"]
        text = lambda b: extentlint.text_pointers(head, b, args, {"text", "rec", "p", "q"}, lambda e: e.startswith("strchr"))
        assert "p" in text(extentlint.blank_noncode(source.replace(line, "use(n);")).split("{", 1)[1])
        assert "p" not in text(body)
        return
    hits = lint(source)
    assert any("offsets a byte view of a record" in h and "p[CONST]" in h for h in hits), hits


@pytest.mark.parametrize("line", [
    "argv = (char **)r;", "argv[1] = (char *)r;", "*argv = (char *)r;", "set(&argv, r);", "n = 0, argv = r->list;", "*(argv + 1) = (char *)r;",
    "set(&argv[1], r);", "argv[n]++;", "(argv[1]) = (char *)r;", "char **v = argv; v[1] = (char *)r;", "use((n, argv)[1] = (char *)r);",
    "LVALUE(argv) = (char **)r;",
], ids=["set", "element", "first-element", "address", "comma", "offset", "element-address", "element-step", "element-parens", "alias", "comma-value",
        "macro"])
def test_a_written_argument_vector_is_no_text_source(line):
    source = "void f(int n, char **argv, REC *r) {\n    const char *p;\n    %s\n    p = argv[n];\n    use(p[4]);\n}"
    assert lint(source % "use(n);") == []
    hits = lint(source % line)
    assert any("p[CONST]" in h for h in hits), hits


@pytest.mark.parametrize("line", [
    "p = text, p = text + 1;", "for (p = text; *p; p++) use(*p);", "for (p = text; *p; ++p, n--) use(*p);", "if ((p = strchr(text, ':')) != NULL) use(n);",
    "p += n;", "p -= 2;", "use(p = text);", "q = p = text;", "(p) = text;", "use(n ? p = text : text);", "if (n && *p == 0 && p != text) use(p);",
    "r->p = (char *)r;", "r.p = (char *)r;", "use(strlen(p));",
], ids=["comma", "for", "for-comma", "condition", "add", "subtract", "argument", "chain", "parens", "branch", "reads", "member", "dot-member", "passed"])
def test_every_known_write_of_text_keeps_the_exemption(line):
    assert lint("void f(const char *text, int n, REC *r) {\n    const char *p = text, *q;\n    %s\n    use(p[4]);\n}" % line) == []


@pytest.mark.parametrize("line", [
    "if (*argv[n] < '0' || *argv[n + 1] > '9') use(n);", "argv[n][0] = 0;", "*argv[n] = 0;", "parse(n, argv);", "parse(argv, n);", "if (argv[n] == NULL) use(n);",
    "use(argv[n++]);", "asm_model(n);",
], ids=["reads", "character", "first-character", "last-argument", "first-argument", "compare", "index-step", "asm-in-a-name"])
def test_a_read_argument_vector_stays_a_text_source(line):
    assert lint("void f(int n, char **argv, REC *r) {\n    const char *p;\n    %s\n    p = argv[n];\n    use(p[4]);\n}" % line) == []
# --- plain bytes are no record (m7-hooklint20a) ---------------------------------------------------------------------------------

BYTES = "%s\nvoid f(%s) {\n%s\n}\n"


@pytest.mark.parametrize("top,params,body", [
    ("", "int n", "    char name[16];\n    name[3] = 0; g(name + 4);"),
    ("", "int n", "    u8 buf[16], *p = buf;\n    p[3] = 0; g(p + 4);"),
    ("static const u8 ink[16] = {0};", "int n", "    const u8 *p = ink + n;\n    g(p[3]);"),
    ("static u8 pixels[64];", "int n", "    u8 *p = pixels, *q = &pixels[n];\n    p[3] = q[3];"),
    ("", "const char *text", "    g(text[1], text + 2);"),
    ("", "int argc, char **argv", "    g(argv[1], argv + 2);"),
    ("static const char *const names[4] = {0};", "int n", "    const char *p = names[n];\n    g(p[1]);"),
    ("", "const void *data", "    const u8 *p = (const u8 *)data; /* byte buffer p: file bytes */\n    g(p[1]);"),
    ("", "char const *text", "    g(text[1]);"),
    # src/pc/gpu/fbcensus.c, fbcensus_begin_dir and the name rule after it
    ("", "const char *leg", '    const char *base = "run", *why = NULL, *p;\n    base = pc_path_basename(leg, sep);\n    base += 2;\n'
                              "    if (base[0] == '.' && base[1] == '.') g(base + 1);\n    for (p = base; p < base + 9; p++) g(p[1]);"),
    ("", "const char *leg", "    const char *base = strrchr(leg, '/');\n    base = base != NULL ? base + 1 : leg;\n    g(base[1]);"),
    ("typedef struct Row { int id; const char *name; } Row;", "Row *row", "    const char *name = row->name;\n    g(name[1]);"),
    ("", "const char *s", "    const u8 *p = (const u8 *)s;\n    g(p[1]);"),
    # src/pc/features/overlay/overlay.c, flat_color and pc_overlay_inside_mix
    ("/* one colour\n * byte buffer is below */\n/* byte buffer c: three colour bytes of the font */", "const u8 *c", "    g(c[0] >> 3, c[1], c[2]);"),
    ("", "const Inside *in, u8 *rgba /* byte buffer rgba: picture bytes */, size_t count", "    rgba[3] = 255;"),
    ("", "int n", "    u8 *a = get(), *b = get(); /* byte buffer a, b: rows of a picture */\n    a[1] = b[1];"),
    ("", "const u8 *pix, int y, int stride", "    const u8 *row = pix + y * stride; /* byte buffer row, pix: picture rows */\n    g(row[3], pix[1]);"),
    ("", "const u8 *raw, int *len", "    const u8 *end = raw + *len + len[2]; /* byte buffer end: file bytes */\n    g(end[1]);"),
    ("", "const u8 *raw, int n, int mask", "    const u8 *p = raw + (n & mask); /* byte buffer p: file bytes */\n    g(p[1]);"),
    ("", "Surface *s", "    u8 *p = (u8 *)s->pixels; /* byte buffer p: the window's picture */\n    p[3] = 0;"),
    ("static const u8 font[64];", "int n", "    u8 *p = (u8 *)font; /* byte buffer p: font bytes */\n    p[3] = 0;"),
    ("", "int n", "    u8 head[32];\n    n = *(u32 *)((u8 *)head + 0x10);"),
    ("", "u8 *head", "    /* byte buffer head: a file's first bytes */\n    g(*(u32 *)((u8 *)head + 0x10));"),
])
def test_plain_bytes_are_accepted_by_their_declaration_or_mark(top, params, body):
    assert lint(BYTES % (top, params, body)) == []


@pytest.mark.parametrize("top,params,body", [
    ("", "u8 *rec", "    rec[3] = 0;"),
    ("", "const u8 *rec", "    g(rec[3]);"),
    ("", "char *rec", "    rec[3] = 0;"),
    ("", "StgRec *r", "    const char *p = (const char *)r;\n    g(p[3]);"),
    ("", "StgRec *r", "    const char *p;\n    p = n ? \"x\" : (const char *)r;\n    g(p[3]);"),
    ("", "StgRec *r", "    const char *q = (const char *)r, *p = q + 1;\n    g(p[3]);"),
    ("", "u32 a", "    const char *p = PS1_P(char, a);\n    g(p[3]);"),
    ("", "void *rec", "    const char *p = rec;\n    g(p[3]);"),
    ("", "u8 *rec", "    const char *p = strchr(rec, 'x');\n    g(p[3]);"),
    ("extern u8 *Game_ptr;", "int n", "    const char *p = Game_ptr;\n    g(p[3]);"),
    ("static u8 *recs[4];", "int n", "    const char *p = recs[n];\n    g(p[3]);"),
    ("", "Rec *r, int n", "    { u8 *p = pix(n); p[3] = 0; } /* byte buffer p: picture bytes */\n    { u8 *p = (u8 *)r; p[4] = 1; }"),
    ("", "StgRec *r", "    u8 *p = (u8 *)r; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "u32 a", "    u8 *q = PS1_P(u8, a); u8 *p = q; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "int n", "    StgRec *r, *q; u8 *p = (u8 *)q; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "struct Rec *r", "    u8 *p = (u8 *)r; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "StgRec *r", "    u8 *p = (u8 *)&r->sub; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "StgRec *r", "    u8 *p = (u8 *)&r[2]; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "int n", "    StgRec rec; u8 *p = (u8 *)&rec; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "int n", "    u8 *p = (u8 *)Game_work; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "int n", "    u8 *p = (u8 *)(void *)&Game_work; /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "int n", "    u8 *p = SCRATCHPAD(0x10); /* byte buffer p: bytes */\n    p[3] = 0;"),
    ("", "const char *p, u8 *r", "    { u8 *p = r; p[3] = 0; }"),                                        # another p of the function is no text
    ("extern u8 Game_table[64];", "int n", "    u8 *p = Game_table;\n    p[3] = 0;"),                    # an extern array may be a record
    ("static u8 pixels[64];", "u8 *pixels", "    u8 *p = pixels;\n    p[3] = 0;"),                       # the parameter hides the array
    ("/* byte buffer a: bytes */", "u8 *a, u8 *b", "    b[3] = 0;"),                                      # the mark names the other one
    ("/* byte buffer a: bytes */\nint x;", "u8 *a", "    a[3] = 0;"),                                     # not right above
])
def test_a_pointer_that_could_be_a_record_stays_reported(top, params, body):
    hits = lint(BYTES % (top, params, body))
    assert any("offsets a byte view of a record" in h for h in hits), hits


@pytest.mark.parametrize("mark,why", [
    ("byte buffer rec:", "needs names and a reason"), ("byte buffer: it is one", "needs names and a reason"),
    ("byte buffer rec", "needs names and a reason"), ("byte buffer row: bytes", "does not declare as a byte pointer"),
])
def test_a_mark_that_records_nothing_is_reported(mark, why):
    hits = lint(BYTES % ("", "u8 *rec, Row *row", f"    rec[3] = 0; /* {mark} */"))
    assert any(why in h for h in hits), hits
    assert any("offsets a byte view of a record" in h for h in hits), hits


def test_a_view_expression_of_a_record_stays_reported():
    """Check 8: `*(u32 *)((u8 *)x + 0x10)` of a pointer without a mark, and of an array that is no byte array."""
    for params, body in (("u8 *rec", "    g(*(u32 *)((u8 *)rec + 0x10));"), ("int n", "    StgRec recs[2];\n    g(*(u32 *)((u8 *)recs + 0x10));")):
        hits = lint(BYTES % ("", params, body))
        assert any("builds a record view" in h for h in hits), hits


def test_a_mark_cannot_cover_ps1_memory():
    hits = lint(BYTES % ("", "u32 a", "    u8 *p = PS1_P(u8, a); /* byte buffer p: bytes */"))
    assert any("which holds PS1 memory" in h for h in hits), hits


# --- the exemption of a file's buffer or of a marked pointer is that name's alone (m7-hooklint20afix3) ---

COPY_OF = {"buffer": ("static u8 pixels[64];", "StgRec *r, int n", "", "pixels"),
           "marked": ("", "u8 *bytes, StgRec *r, int n", "    /* byte buffer bytes: file bytes */\n", "bytes")}
copies = pytest.mark.parametrize("source", list(COPY_OF))


def copy_hits(source, body):
    top, params, mark, name = COPY_OF[source]
    return lint(BYTES % (top, params, mark + body.replace("SRC", name)))


@copies
@pytest.mark.parametrize("body", [
    "u8 *p = SRC;\n    use(p[4]);", "u8 *p = SRC + n;\n    use(p[4]);", "const u8 *p = (const u8 *)(SRC + 4 * n);\n    use(p[4]);",
    "u8 *p = &SRC[n];\n    use(p[4]);", "u8 *const p = SRC;\n    use(p[4]);", "u8 *p = SRC;\n    *p = 1; p[4] = 2; use(&p[8]);",
    "u8 *q = SRC, *p = SRC;\n    use(p[4]);",
], ids=["plain", "offset", "cast", "element", "const", "stores", "second-declarator"])
def test_a_copy_written_once_is_accepted(source, body):
    assert copy_hits(source, body) == []


@copies
@pytest.mark.parametrize("body", [
    "u8 *p = SRC;\n    (p) = (u8 *)r;\n    use(p[4]);",                 # the review's example
    "u8 *p = SRC;\n    p = (u8 *)r;\n    use(p[4]);", "u8 *p = SRC;\n    LVALUE(p) = (u8 *)r;\n    use(p[4]);",
    "u8 *p = SRC;\n    if ((p = (u8 *)r) != NULL) use(p[4]);", "u8 *p = SRC;\n    p += (u8 *)r - p;\n    use(p[4]);",
    "u8 *p = SRC;\n    set(&p, r);\n    use(p[4]);", "u8 *p = SRC;\n    set(&(p), r);\n    use(p[4]);",
    "u8 *p = SRC;\n    p = SRC + 4;\n    use(p[4]);", "u8 *p = SRC;\n    p++;\n    use(p[4]);", "u8 *p = SRC;\n    --(p);\n    use(p[4]);",
    "u8 *p;\n    p = SRC;\n    use(p[4]);", "u8 *p = n ? SRC : (u8 *)r;\n    use(p[4]);", "u8 *p = SRC + ((u8 *)r - SRC);\n    use(p[4]);",
    "u8 *p = SRC;\n    { u8 *p = (u8 *)r; use(p[4]); }", "u8 *q = SRC;\n    u8 *p = q;\n    use(p[4]);",
    "u8 *p = SRC;\n    asm(\"\" : \"=r\"(p) : \"r\"(r));\n    use(p[4]);", "char *p = strchr(SRC, 'x');\n    use(p[4]);",
], ids=["parens", "assigned", "macro", "condition", "difference", "address", "address-parens", "same-source-again", "step", "step-before", "no-initialiser",
        "branch", "offset-to-a-record", "two-declarations", "copy-of-a-copy", "asm", "search"])
def test_a_copy_that_is_not_written_once_needs_its_own_mark(source, body):
    hits = copy_hits(source, body)
    assert any("offsets a byte view of a record" in h and "p[CONST]" in h for h in hits), hits


@copies
def test_a_copy_with_its_own_mark_may_move(source):
    assert copy_hits(source, "u8 *p = SRC; /* byte buffer p: a cursor */\n    p++;\n    use(p[4]);") == []
    assert any("names `p`" in h for h in copy_hits(source, "u8 *p = SRC; /* byte buffer p: a cursor */\n    (p) = (u8 *)r;\n    use(p[4]);"))


def test_a_parameter_that_hides_a_constant_buffer_is_judged_itself():
    assert lint(BYTES % ("static const u8 font[64];", "int n", "    use(font[4], (u8 *)font + 0x10);")) == []
    for params, body in (("const u8 *font", "    use(font[4]);"), ("StgRec *font", "    use((u8 *)font + 0x10);")):
        hits = lint(BYTES % ("static const u8 font[64];", params, body))
        assert any("offsets a byte view of a record" in h for h in hits), hits


# --- what a byte buffer mark may record (m7-hooklint20afix1): a list of what is allowed, everything else refused ---

MARKED = "    /* byte buffer p: bytes */\n    p[3] = 0; g(*(u32 *)((u8 *)p + 0x10));"
RECORDS = ("typedef struct { u32 a, b; } Record_t;\ntypedef u8 Byte_t;\ntypedef Byte_t Cell_t;\ntypedef u32 Word_t;\ntypedef Record_t Other_t;\n"
           "typedef Record_t *Record_p;\ntypedef u8 *Bytes_p;\n"
           "struct Outer { Record_t subs[4]; Record_t one; Record_t *next; u8 raw[8]; u8 *bytes; void *pixels; union { u8 *inner; }; };\n"
           "typedef struct Outer Outer;\n")


@pytest.mark.parametrize("params,body,why", [
    ("int n", "    StgRec recs[2];\n    u8 *p = (u8 *)recs;", "its type `StgRec` is not proven"),                 # the review's record array
    ("int n", "    Record_t rec;\n    u8 *p = (u8 *)&rec;", "its type `Record_t` is not proven"),                # and its typedef that ends in _t
    ("int n", "    Other_t recs[2];\n    u8 *p = (u8 *)recs;", "its type `Other_t` is not proven"),
    ("int n", "    Unknown_t rec;\n    u8 *p = (u8 *)&rec;", "its type `Unknown_t` is not proven"),
    ("int n", "    struct Outer recs[2];\n    u8 *p = (u8 *)&recs[1];", "its type `struct Outer` is not proven"),
    ("int n", "    struct { u32 a; } recs[2];\n    u8 *p = (u8 *)recs;", "is not proven"),
    ("Outer *r", "    u8 *p = (u8 *)r->subs;", "points into the record of `r->subs`"),                             # records inside a record
    ("Outer *r", "    u8 *p = (u8 *)&r->subs[1];", "points into the record of `r->subs`"),
    ("struct Outer *r", "    u8 *p = r->raw;", "points into the record of `r->raw`"),
    ("Outer *r", "    u8 *p = (u8 *)&r->one;", "points into the record of `r->one`"),
    ("Outer *r", "    u8 *p = (u8 *)r->next;", "a `Record_t *`"),
    ("Outer *r", "    u8 *p = (u8 *)r->gone;", "cannot read what the member `r->gone` is"),
    ("DbgMenuRec *m", "    u8 *p = (u8 *)m->sub;", "points into the record of `m->sub`"),                             # the record of a header
    ("int n", "    StgRec (*recs)[4] = get();\n    u8 *p = (u8 *)recs;", "cannot read the declaration of `recs`"),   # a pointer to an array
    ("int n", "    u8 (*rows)[4] = get();\n    u8 *p = (u8 *)rows;", "cannot read the declaration of `rows`"),
    ("StgRec *recs[4]", "    u8 *p = (u8 *)recs[1];", "is not proven to be plain bytes"),
    ("u8 *rows[4]", "    u8 *p = rows[1];", "is not proven to be plain bytes"),
    ("u8 **rows", "    u8 *p = *rows;", "is not proven to be plain bytes"),
    ("u16 *words", "    u8 *p = (u8 *)words;", "is no plain array, scalar address or byte pointer"),
    ("Record_p r", "    u8 *p = (u8 *)r;", "its type `Record_p` is not proven"),
    ("Bytes_p b", "    u8 *p = b;", "its type `Bytes_p` is not proven"),
    ("int n", "    u8 *p = Game_bytes;", "the global `Game_bytes`"),                                              # declared in a header: no definition here
    ("int n", "    u8 *p = (u8 *)Player_work;", "the global `Player_work`"),
    ("int n", "    extern u8 Game_bytes[];\n    u8 *p = Game_bytes;", "its type `extern u8` is not proven"),
    ("int n", "    u8 *p = (u8 *)n;", "is no plain array"),
    ("int n", "    u8 *p = (u8 *)0x1000;", "is not proven to be plain bytes"),
    ("int n", "    u8 *p = (u8 *)(u32)get();", "is not proven to be plain bytes"),
    ("u8 *b, StgRec *r", "    u8 *p = b + ((u8 *)r - b);", "the offset added to it"),
    ("u8 *b, StgRec *r", "    u8 *p = b;\n    p += (u8 *)r - p;", "the offset added to it"),
    ("u8 *b, StgRec *r", "    u8 *p = n ? b : (u8 *)r;", "`StgRec *` is not proven"),
    ("u8 *b, StgRec *r", "    u8 *q, *p;\n    p = q = (u8 *)r;", "`StgRec *` is not proven"),
    ("u8 *b, StgRec *r", "    u8 *q = b, *p = q;\n    if ((q = (u8 *)r) != 0) g(q);", "`StgRec *` is not proven"),
    ("int n", "    u8 *p = get();\n    fill(&p);", "`&p` lets something else set the pointer"),
    ("int n", "    u8 *p;", "no value of `p` is shown"),
    ("int n", "    u8 *p = get();\n    AIM(p, n);", "the macro `AIM` takes `p`"),
    ("int n", "    u8 *p = VIEW(n);", "`VIEW` is a macro"),
    ("int n", "    u8 *p = (u8 *)find_rec(n);", "what `find_rec` returns, a `StgRec *`"),
    ("int n", "    u8 *p = (u8 *)ops->get(n);", "is not proven to be plain bytes"),
    ("int n", "    u8 *p = (StgRec *)get();", "is cast through `StgRec *`"),
    ("int n", "    StgRec *q; u8 a[4];\n    { u8 *p = a; }\n    { StgRec *p = q; }", "declares more than once"),
    ("int n", "    StgRec *q; u8 a[4], *p = a, (*ink)[4] = q;\n    p = ink;", "cannot read the declaration of `ink`"),    # hides the file's array
])
def test_a_mark_is_refused_when_a_source_is_not_proven_plain_bytes(params, body, why):
    top = RECORDS + "#define AIM(p, n) ((p) = (u8 *)&Game_work[n])\n#define VIEW(n) ((u8 *)&Game_work[n])\nextern StgRec *find_rec(int n);\nstatic u8 ink[16];\n"
    hits = lint(BYTES % (top, params, body + "\n" + MARKED))
    assert any("the byte buffer mark names `p`" in h and why in h for h in hits), hits
    assert any("builds a record view" in h for h in hits), hits


@pytest.mark.parametrize("params,body", [
    ("int n", "    u8 buf[16], *p = buf;"),
    ("int n", "    unsigned char buf[16];\n    u8 *p = &buf[n];"),
    ("int n", "    Cell_t buf[16];\n    u8 *p = (u8 *)buf + n * 4;"),
    ("int n", "    u8 rows[4][8];\n    u8 *p = rows[n] + 2;"),
    ("int n", "    Word_t words[4] = {1, 2};\n    u8 *p = (u8 *)words;"),
    ("int n", "    u32 word = 0;\n    u8 *p = (u8 *)&word;"),
    ("int n", "    u8 buf[16] __attribute__((aligned(4)));\n    u8 *p = (u8 *)(void *)buf;"),
    ("int n", "    static u8 buf[2][16];\n    u8 *p;\n    for (p = buf[0]; p < buf[1]; p++) g(*p);"),
    ("int n", "    u8 *p = n > 0 ? ink + n : NULL;\n    p += 2;"),
    ("int n", "    u8 *p = &ink[n - 1];\n    if ((p = get()) == 0) return;\n    *p = 5;"),
    ("u8 raw[], int n", "    u8 *q = raw, *p = q++;"),
    ("void *data, int n", "    Byte_t *q = data;\n    u8 *p = q + (n & 3) - n;"),
    ("Outer *r", "    u8 *p = r->bytes;"),
    ("Outer *r", "    u8 *p = (u8 *)r[1].pixels;"),
    ("Outer *r", "    u8 *p = r->inner;"),
    ("int n", "    u8 *p = (u8 *)window->pixels;"),
    ("int n", "    u8 *p = load_bytes(n);"),
    ("SDL_Surface *s", "    u8 *p = (u8 *)s->pixels;"),                      # a library's record: the mark's reason is the record
])
def test_a_mark_records_what_is_proven_plain_bytes(params, body):
    top = RECORDS + "static u8 ink[16];\nstatic Outer *window;\nextern u8 *load_bytes(int n);\n"
    assert lint(BYTES % (top, params, body + "\n" + MARKED)) == []


# --- m7-hooklint20afix2: every form that writes the pointer, and arrays that need no value ---

@pytest.mark.parametrize("line,why", [
    ("(p) = (u8 *)r;", "`StgRec *` is not proven"), ("((p)) = (u8 *)r;", "`StgRec *` is not proven"), ("( ( p ) )\n        = (u8 *)r;", "`StgRec *` is not proven"),
    ("if (n) (p) = (u8 *)r;", "`StgRec *` is not proven"), ("for (; n; n--, (p) = (u8 *)r) g(n);", "`StgRec *` is not proven"),
    ("g(n, (p) = (u8 *)r);", "`StgRec *` is not proven"), ("p \\\n = (u8 *)r;", "`StgRec *` is not proven"),
    ("q = bytes, q = (u8 *)r; (p) = q;", "`StgRec *` is not proven"), ("(q) = (u8 *)r; p = q;", "`StgRec *` is not proven"),
    ("(p) += (u8 *)r - p;", "the offset added to it"), ("fill(&(p));", "lets something else set the pointer"),
    ("LVALUE(p) = (u8 *)r;", "declares more than once"), ("p ^= n;", "`p ^= n` is not proven"), ("(p) |= n;", "`p |= n` is not proven"),
    ("asm(\"\" : \"=r\"(p) : \"r\"(r));", "`typeof` or `asm`"), ("__typeof__(p) *v = 0;", "`typeof` or `asm`"),
    ("p =\n#ifdef X\n    bytes\n#else\n    (u8 *)r\n#endif\n    ;", "does not know the form"),
    ("NEXT;", "the macro `NEXT` names `p`"), ("AGAIN(n);", "the macro `AGAIN` names `p`"),
], ids=["parens", "nested", "spaced", "after-if", "for-step", "argument", "line-splice", "comma-copy", "copy-source", "add", "address", "macro-lvalue",
        "xor", "or", "asm", "typeof", "preprocessor", "macro-of-its-own", "macro-in-a-macro"])
@pytest.mark.parametrize("param", [True, False], ids=["parameter", "local"])
def test_a_write_of_a_marked_pointer_is_read_or_refuses_the_mark(line, why, param):
    top = "#define NEXT (p = (u8 *)r)\n#define AGAIN(n) do { g(n); \\\n    NEXT; } while (0)\n#define SAFE(p) g(*(p))\n"
    params, local = ("u8 *p, u8 *bytes, StgRec *r, int n", "    u8 *q;\n") if param else ("u8 *bytes, StgRec *r, int n", "    u8 *q, *p = bytes;\n")
    assert lint(BYTES % (top, params, local + "    SAFE(n);\n" + MARKED)) == []                   # without the line the mark stands
    hits = lint(BYTES % (top, params, local + "    " + line + "\n" + MARKED))
    assert any("the byte buffer mark names `p`" in h and why in h for h in hits), hits
    assert any("builds a record view" in h for h in hits), hits


@pytest.mark.parametrize("line", [
    "(p) = bytes;", "((p)) = bytes + n;", "(p) += n;", "(p)++;", "*(p) = 5;", "(*p) = 5;", "if (n) g(n); else *p = n;", "g(*p = n);", "n = 1, *p = n;",
    "g(&p[2], &(p)[n]);", "if ((p) == bytes || p <= bytes) g(n);", "r->p = (u8 *)r;",
])
def test_a_permitted_write_of_a_marked_pointer_keeps_the_mark(line):
    assert lint(BYTES % ("", "u8 *p, u8 *bytes, StgRec *r, int n", "    " + line + "\n" + MARKED)) == []


@pytest.mark.parametrize("decl", ["u8 raw[16]", "u8 raw[16] = {1, 2}", "static const u8 raw[] = {1, 2}", 'char raw[] = "abc"', "u8 raw[4][8]", "u8 (raw)[16]", "Byte_t raw[N]"])
def test_a_local_byte_array_needs_no_pointer_value(decl):
    body = "    " + decl + "; /* byte buffer raw: scratch bytes */\n    g(raw[3], *(u32 *)((u8 *)raw + 0xC));"
    assert lint(BYTES % ("#define N 16\n" + RECORDS, "int n", body)) == []


@pytest.mark.parametrize("decl,why", [
    ("StgRec raw[2]", "does not declare as a byte pointer"), ("u8 *raw[4]", "does not declare as a byte pointer"), ("u8 *raw", "no value of `raw` is shown"),
    ("u8 *raw; raw += 2", "no value of `raw` is shown"), ("u8 raw", "does not declare as a byte pointer"),
])
def test_a_local_that_is_no_byte_array_still_needs_one(decl, why):
    hits = lint(BYTES % ("", "int n", "    " + decl + "; /* byte buffer raw: scratch bytes */\n    raw[3] = 0;"))
    assert any("the byte buffer mark names `raw`" in h and why in h for h in hits), hits


# --- m7-hooklint20afix2: the one text rule takes three more sources where they are proven ---

TEXT_ROW = "typedef struct Row { int id; const char *name; char *edit; char tag[8]; u8 *raw; struct Row *next; } Row;\n"


@pytest.mark.parametrize("params,body", [
    ("Row *row", "    const char *p = row->name;"), ("Row *row, int n", "    const char *p = row[n].next->name + 1;"), ("Row *row", "    const u8 *p = (const u8 *)row->name;"),
    ("int n", "    const char *p = names[n];"), ("int n", "    const char *p = n ? names[n] : \"none\";"), ("const char *s", "    const u8 *p = (const u8 *)s;"),
    ("char *s, size_t size", "    u8 *q = (u8 *)s, *p = q + 1;"),
])
def test_proven_text_sources(params, body):
    top = TEXT_ROW + 'static const char *const names[4] = {"a", [2] = "b", NULL};\n'
    assert lint(BYTES % (top, params, body + "\n    g(p[1]);")) == []


@pytest.mark.parametrize("top,params,body", [
    ("", "Row *row", "    const char *p = row->edit;"), ("", "Row *row", "    const char *p = row->tag;"), ("", "Row *row", "    const char *p = row->raw;"),
    ("", "Row *row", "    const char *p = row->gone;"), ("", "Gone *row", "    const char *p = row->name;"),
    ("typedef struct { char *name; } Row;", "Row *row", "    const char *p = row->name;"),                                    # two definitions that differ
    ("", "Row *row, int n", "    const char *p = row->edit + n;"), ("", "Row *row", "    const char *p = row->raw + 1;"), ("", "Row *row, Row *q", "    const char *p = q - row->name + 1;"),
    ("", "Row *row", "    const u8 *p = (const u8 *)row;"), ("", "u8 *s", "    const u8 *p = (const u8 *)s;"), ("", "char *s", "    const u8 *p = (const u8 *)s;"),
    ("", "const char *s, StgRec *r", "    const u8 *p = (const u8 *)s;\n    (p) = (const u8 *)r;"),
    ("", "const char *s, StgRec *r", "    { const u8 *p = (const u8 *)s; g(p[2]); }\n    StgRec *p = r;\n    { const u8 *p = (const u8 *)s; g(p[2]); }"),
    ("", "const char *s, u8 *p", "    if (s) p = (u8 *)s;"), ("", "const char *s, char *p", "    if (s) p = (char *)s;"),        # what the caller passed is still in it
    ('static const char *names[4] = {"a"};', "int n", "    const char *p = names[n];"),                                         # its elements can be written
    ("static const char *const names[2] = {(const char *)&Rec_a};", "int n", "    const char *p = names[n];"),
    ("static const char *const names[2] = {Rec_a};", "int n", "    const char *p = names[n];"),
    ("extern const char *const names[2];", "int n", "    const char *p = names[n];"),
    ('static const char *const names[2] = {"a"};', "int n, u8 **names", "    const char *p = names[n];"),                       # the parameter hides it
], ids=["char-member", "array-member", "byte-member", "no-member", "unknown-record", "two-records", "char-member-offset", "byte-member-offset", "difference-offset", "cast-record", "bytes", "unsized", "parens", "two-types",
        "byte-parameter", "char-parameter", "written-table", "cast-in-table", "name-in-table", "extern-table", "hidden-table"])
def test_the_nearest_sources_that_are_no_proven_text(top, params, body):
    hits = lint(BYTES % (TEXT_ROW + top, params, body + "\n    g(p[1]);"))
    assert any("offsets a byte view of a record" in h for h in hits), hits


def test_both_rules_read_the_same_places():
    """One table of writes, by hand; the text rule and the mark rule read it through the same helper."""
    body = "u8 *p = a; (p) = b; ((p)) += n; p -= 2; *p = c; g(1, *p = d); set(&p); g(&p[1]); M(p) = e; p ^= f; p++; q->p = h; g(p == i);"
    assert extentlint.pointer_places("p", body) == [
        ("=", "a"), ("=", "b"), ("+=", "n"), ("-=", "2"), ("*", "c"), ("*?", "d"), ("&", ""), ("&[", ""), ("?", "M(p) ="), ("?", "p ^= f")]
    assert extentlint.pointer_writes("p", body) == ["a", "b", "d", "?", "?", "?", "?"]


def test_every_definition_of_a_type_counts_and_a_header_that_was_not_seen_settles_nothing():
    body = BYTES % ("%s", "int n", "    Cell cell;\n    u8 *p = (u8 *)&cell;\n" + MARKED)
    assert lint(body % "typedef u16 Cell;") == []
    for top in ("typedef struct { u16 a; } Cell;\ntypedef u16 Cell;", "typedef Cell Cell;", "#define Cell StgRec\ntypedef u16 Cell;", "typedef u16 Cell[2];", ""):
        assert any("`Cell` is not proven" in h for h in lint(body % top)), top
    member = BYTES % ("%s", "Window *w", "    u8 *p = (u8 *)w->pixels;\n" + MARKED)
    assert lint(member % "#include <window.h>") == []
    for top in ('#include "gone/window.h"', "typedef struct Window PACKED_BY(4) { StgRec pixels[4]; } Window;", "typedef struct Window { StgRec pixels; } Window;"):
        assert any("the byte buffer mark names `p`" in h for h in lint(member % top)), top


def test_the_headers_are_kept_per_tree_they_were_read_from(tmp_path):
    """One process asks for several revisions, each unpacked under a root of its own: the same C text gets the answer of the root it is asked under."""
    text = BYTES % ("", "int n", "    Cell cell;\n    u8 *p = (u8 *)&cell;\n" + MARKED)
    for name, cell in (("word", "typedef u16 Cell;"), ("record", "typedef struct { u16 a; } Cell;")):
        (tmp_path / name / "include" / "ovl").mkdir(parents=True)
        (tmp_path / name / "include" / "cell.h").write_text(cell + "\n")
    refused = []
    for name in ("word", "record", "word"):
        with extentlint.at_root(str(tmp_path / name)):
            refused.append(any("`Cell` is not proven" in h for h in lint(text)))
    assert refused == [False, True, False]


@pytest.mark.parametrize("chunk,name,shown", [
    ("void Fn(u8 *)", "Fn", "?"), ("s32 Fn(u8 *obj, u8 *pl)", "Fn", "?"), ("u16 *Fn(u8 *)", "Fn", "?"), ("void (*Fn)(u8 *)", "Fn", "?"),
    ("u8 (x)", "x", "u8"), ("unsigned int (x)", "x", "unsigned int"), ("const Rec (x)", "x", "Rec"), ("struct Rec (x)", "x", "struct Rec"),
    ("unsigned char uint8", "uint8", "unsigned char"), ("const Rec (*x)[4]", "x", "?"),
])
def test_a_declaration_names_what_it_declares(chunk, name, shown):
    """`typedef void Fn(u8 *);` once gave `u8` a definition that could not be read, so no byte was proven any more."""
    assert {n: str(d) for n, d in extentlint.read_names(chunk, lambda word: True).items()} == {name: shown}


def test_the_plain_types_of_the_real_headers_are_proven():
    types = extentlint.SourceTypes("")
    assert {t: types.plain(t) for t in ("u8", "s8", "uint8", "u16", "s32", "uint32")} == {
        "u8": "byte", "s8": "byte", "uint8": "byte", "u16": "scalar", "s32": "scalar", "uint32": "scalar"}
    assert [types.plain(t) for t in ("StgRec", "SVECTOR", "PL_WORK")] == [None] * 3


# 200 declarations made from a fixed seed. The expected answer comes from the pieces a declaration is made of (this table), never from the tool.
MADE_TYPES = [          # (spelling, "byte" / "scalar" / None for a record or anything unknown)
    ("u8", "byte"), ("s8", "byte"), ("char", "byte"), ("unsigned char", "byte"), ("uint8_t", "byte"), ("Byte_t", "byte"), ("Cell_t", "byte"),
    ("u16", "scalar"), ("s32", "scalar"), ("unsigned int", "scalar"), ("float", "scalar"), ("uint32_t", "scalar"), ("Word_t", "scalar"),
    ("StgRec", None), ("SVECTOR", None), ("Record_t", None), ("Other_t", None), ("struct Outer", None), ("Outer", None), ("Unknown_t", None),
    ("Record_p", None), ("Bytes_p", None)]


def made_declarations(count=200, seed=20261222):
    """[(C text of one function, whether its mark must be accepted)]."""
    import random
    rng, out = random.Random(seed), []
    for i in range(count):
        ty, kind = rng.choice(MADE_TYPES)
        stars, dims, param, to_array = rng.choice((0, 0, 0, 1, 1, 2)), rng.choice((0, 0, 1, 1, 2)), rng.random() < 0.3, rng.random() < 0.1
        name = f"(*{'*' * stars}x)[4]" if to_array else "*" * stars + "x" + "[4]" * dims
        decl = rng.choice(("", "const ", "volatile ")) + f"{ty} {name}"
        address = not to_array and stars == 0 and dims == 0
        if to_array:
            good = False
        elif param and dims:                                    # `u8 x[4]` as a parameter is a `u8 *`
            good = kind == "byte" and stars == 0 and dims == 1
        elif stars:
            good = kind == "byte" and stars == 1 and dims == 0
        else:
            good = kind is not None
        local = "" if param else "    " + (rng.choice(("", "static ")) if not stars else "") + decl + (" = get()" if stars == 1 and not dims else "") + ";\n"
        source = rng.choice(("(u8 *)", "(u8 *)(void *)", "(const u8 *)")) + ("&" if address else "") + "x"
        out.append((f"void f{i}({decl if param else 'int n'}) {{\n{local}    const u8 *p = {source}; /* byte buffer p: made */\n    g(*(u32 *)((u8 *)p + 0x10));\n}}\n", good))
    return out


def wrong_answers(made):
    """The functions whose mark the lint judged otherwise than MADE says, by the mark's own finding and by the view it covers."""
    text = RECORDS + "\n" + "\n".join(code for code, _ in made)
    marks, views = set(), set()
    for hit in lint(text):
        func = extentlint.hit_function(text, hit)
        (marks if "the byte buffer mark names `p`" in hit else views if "builds a record view" in hit else set()).add(func)
    return [code for i, (code, good) in enumerate(made) if not (f"f{i}" in marks) == (f"f{i}" in views) == (not good)]


def test_made_declarations_get_the_answer_of_their_type():
    made = made_declarations()
    assert len(made) == 200 and 50 <= sum(good for _, good in made) <= 150
    wrong = wrong_answers(made)
    assert not wrong, "\n".join(wrong)


@pytest.mark.parametrize("fault", ["a name in _t is a scalar", "any array is plain"])
def test_the_made_declarations_catch_a_planted_fault(monkeypatch, fault):
    """The two faults of the review, put back into the tool: the made declarations must see each."""
    plain = extentlint.SourceTypes.plain
    if fault.startswith("a name"):
        monkeypatch.setattr(extentlint.SourceTypes, "plain", lambda self, ty, seen=(): "scalar" if ty and ty.endswith("_t") else plain(self, ty, seen))
        expected = "Record_t"
    else:
        source = extentlint.MarkSource.name_source
        monkeypatch.setattr(extentlint.MarkSource, "name_source",
                            lambda self, name, address=False: None if any(d.dims for d in self.names.get(name, ())) else source(self, name, address))
        expected = "StgRec"
    wrong = wrong_answers(made_declarations())
    assert any(expected in code for code in wrong), wrong


def test_the_marks_of_the_tree():
    """Every mark that stands in src/ and include/, accepted: a refused one is a finding of the lint and must not be in the tree."""
    accepted, refused = [], []
    for path in sorted(p for d in ("src", "include") for e in ("*.c", "*.h") for p in (ROOT / d).rglob(e)):
        text = path.read_text(encoding="utf-8", errors="replace")
        marks = extentlint.buffer_marks(text)
        if marks:
            wrong = extentlint.buffer_mark_hits(text, set(range(text.count("\n") + 1)))
            refused += [f"{path.relative_to(ROOT)}:{line}: {why}" for line, why in wrong]
            accepted += [str(path.relative_to(ROOT))] * (len(marks) - len({line for line, _ in wrong}))
    print(f"byte buffer marks in the tree: {len(accepted)} accepted, {len(refused)} refused")
    assert not refused, "\n".join(refused)


def failing_child(monkeypatch, argv):
    """Every child process whose command starts with the words ARGV ends with 128 and says `planted`; returns the commands it met."""
    real, met = subprocess.run, []

    def run(cmd, *args, **kw):
        if list(cmd[:len(argv)]) != argv:
            return real(cmd, *args, **kw)
        met.append(cmd)
        if kw.get("check"):
            raise subprocess.CalledProcessError(128, cmd, stderr="planted")
        return subprocess.CompletedProcess(cmd, 128, *(("", "planted") if kw.get("text") else (b"", b"planted")))
    monkeypatch.setattr(subprocess, "run", run)
    return met


@pytest.mark.parametrize("argv", [["git", "ls-tree", "-r", "--name-only"], ["git", "archive"], ["tar", "-x"]], ids=["ls-tree", "archive", "tar"])
def test_headers_that_cannot_be_unpacked_are_an_error(monkeypatch, tmp_path, capsys, argv):
    import lint_accepted
    monkeypatch.chdir(ROOT)
    assert extentlint.lint_range(["HEAD", "HEAD"]) == 0
    lint_accepted._include(str(ROOT), "HEAD", str(tmp_path))
    assert (tmp_path / "include").is_dir() and list((tmp_path / "src").rglob("*.h"))
    capsys.readouterr()
    met = failing_child(monkeypatch, argv)
    assert extentlint.lint_range(["HEAD", "HEAD"]) == 2 and met
    assert argv[0] == "tar" or "planted" in capsys.readouterr().err
    met.clear()
    with pytest.raises((lint_accepted.LoadError, subprocess.CalledProcessError)):
        lint_accepted._include(str(ROOT), "HEAD", str(tmp_path))
    assert met


def test_a_header_whose_name_git_quotes_is_an_error():
    assert extentlint.src_headers("src/pc/a.h\nsrc/pc/a.c\n") == ["src/pc/a.h"]
    with pytest.raises(RuntimeError, match="cannot read"):
        extentlint.src_headers('src/pc/a.h\n"src/pc/\\303\\251.h"\n')
