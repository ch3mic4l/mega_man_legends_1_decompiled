"""tools/xdeclcheck.py, the cross-file declaration rule for an overlay split into several translation units (promoted from the swarm's copy): the
declaration reader and the compatibility rule on synthetic C, the swarm's `ORIG NEW OTHERDIR` call, and `--range A B` on a throwaway git repository
(exit 0 clean, 1 conflicts, 2 usage or setup error). Nothing here needs game data."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "xdeclcheck.py"
sys.path.insert(0, str(ROOT / "tools"))
import xdeclcheck  # noqa: E402


def run(*args, cwd=ROOT):
    r = subprocess.run([sys.executable, str(TOOL), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout, r.stderr


def conflicts(new, other, old=""):
    return xdeclcheck.conflicts(old, new, [("other.c", other)])


def test_same_type_is_compatible():
    assert conflicts("extern s32 D_80100000;\n", "extern s32 D_80100000;\n") == []


def test_different_scalar_type_conflicts():
    c = conflicts("extern u8 D_80100000;\n", "extern s32 D_80100000;\n")
    assert len(c) == 1 and "D_80100000" in c[0] and "other.c" in c[0]


def test_qualifiers_do_not_matter_and_unsized_array_matches_any_bound():
    assert conflicts("extern u8 D_80100000[];\n", "extern u8 D_80100000[4];\n") == []
    assert conflicts("extern u8 D_80100000[4];\n", "extern u8 D_80100000[8];\n") != []


def test_array_against_scalar_conflicts():
    assert conflicts("extern u8 D_80100000[];\n", "extern u8 D_80100000;\n") != []


def test_extern_asm_label_keeps_the_c_name_and_shape():
    first = 'extern u32 Head __asm__("Bank");\n'
    second = 'extern u8 Slots[4] __asm__("Bank");\n'
    assert xdeclcheck.decls(first + second) == {("Head", ("v", "u32", ())), ("Slots", ("v", "u8", ("4",)))}
    assert not conflicts(first, second)
    assert conflicts(first, "extern s32 Head;\n")
    assert conflicts(second, "extern u8 Slots[5];\n")
    assert not conflicts(second, "extern u8 Slots[];\n")
    assert xdeclcheck.declaration_counts(first * 2) == {("Head", ("v", "u32", ())): 2}
    assert xdeclcheck.declaration_lints(first, first * 2, "src/main/a.c")[0].startswith("Head: declared 2 times")


def test_a_typedefs_attribute_is_no_declaration():
    """GNU vector types (src/pc/features/fsr1/fsr1.c); a function declared twice behind them is still found."""
    text = ("typedef float Vec __attribute__((vector_size(16)));\n"
            "typedef float VecAt __attribute__((vector_size(16), aligned(4), may_alias)); /* anywhere in a row */\n"
            "typedef u32 Bits __attribute__((vector_size(16)));\n")
    assert not xdeclcheck.declaration_lints("", text, "src/pc/a.c")
    assert not xdeclcheck.decls(text)
    twice = "void Visit(u32 *a) __attribute__((noinline));\n" * 2
    assert any("declared 2 times" in hit for hit in xdeclcheck.declaration_lints("", text + "void Visit(u32 *a);\n" * 2, "src/pc/a.c"))
    assert any("declared 2 times" in hit for hit in xdeclcheck.declaration_lints("", text + twice, "src/pc/a.c"))


def test_ps1exact_distinct_prototypes_remain_checked_when_the_guard_moves():
    pc = "void Visit(u32 *a, s16 *keep); /* PC state */\n"
    ps1 = "void Visit(u32 *a);\n"
    text = ("#ifdef NON_MATCHING\n" + pc + "void Step(void) {}\n#else\n" + ps1
            + "/* PS1EXACT(M11): the PS1 callee retains its own state. */\nvoid Step(void) {}\n#endif\n")
    assert not xdeclcheck.declaration_lints("", text, "src/main/a.c")
    assert conflicts(text, "void Visit(u32 *a);\n")  # both signatures still participate in cross-file checks
    together = text.replace(ps1, "").replace(pc, pc + ps1)
    assert "Visit" not in xdeclcheck.inherited_declaration_names(text, together)
    hits = xdeclcheck.declaration_lints(text, together, "src/main/a.c")
    assert len(hits) == 1 and hits[0].startswith("Visit: declared 2 times (lines 2, 3)")


def test_prototypes_compare_by_parameter_types_not_names():
    assert conflicts("void func_80100000(s32 a);\n", "void func_80100000(s32 b);\n") == []
    assert conflicts("void func_80100000(s32 a);\n", "void func_80100000(u8 *b);\n") != []
    assert conflicts("void func_80100000(s32 a);\n", "void func_80100000();\n") == []       # `()` matches any


def test_return_type_conflicts():
    assert conflicts("s32 func_80100000(void);\n", "void func_80100000(void);\n") != []


def test_a_definition_counts_as_a_declaration():
    assert conflicts("s32 func_80100000(s32 a) {\n", "s32 func_80100000(u8 a);\n") != []


def test_unchanged_declarations_are_not_judged():
    bad = "extern u8 D_80100000;\n"
    assert conflicts(bad, "extern s32 D_80100000;\n", old=bad) == []


def test_statement_at_column_zero_is_not_a_declaration():
    assert xdeclcheck.decls("return Card_probe(x);\n") == set()


def test_function_pointer_typedefs_do_not_declare_a_global():
    for typedef in ("typedef void (*SceneStep)(u8 *);", "typedef void (*Fn)(void);",
                    "typedef void (*Kill)(Img *, u32);"):
        assert xdeclcheck.decls(typedef + "\n") == set()


def test_static_functions_are_file_local():
    # two test files' own helpers of the same name (m7-lane6big4: `static void model(void)` against another file's `static void model(Stat *st)`)
    assert conflicts("static void model(void) {\n", "static void model(Stat *st) {\n") == []
    assert conflicts("static u32 rd32(u32 off) {\n", "u32 rd32(u8 *p);\n") == []
    assert conflicts("u32 rd32(u32 off);\n", "static u32 rd32(u8 *p) {\n") == []
    assert conflicts("u32 rd32(u32 off);\n", "u32 rd32(u8 *p);\n") != []


def test_swarm_call_orig_new_otherdir(tmp_path):
    d = tmp_path / "ovl"
    d.mkdir()
    (d / "a.c").write_text("extern s32 D_80100000;\n")
    (tmp_path / "o.c").write_text("")
    (tmp_path / "n.c").write_text("extern u8 D_80100000;\n")
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d))
    assert rc == 1 and out.startswith("XDECL D_80100000:") and "a.c" in out
    (tmp_path / "n.c").write_text("extern s32 D_80100000;\n")
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d))
    assert rc == 0 and out == ""


def test_usage_errors_exit_2():
    assert run()[0] == 2
    assert run("--range", "onlyone")[0] == 2


@pytest.fixture()
def repo(tmp_path):
    def git(*a):
        subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp_path, check=True, capture_output=True)
    git("init", "-q")
    u = tmp_path / "src" / "ovl" / "st99"
    u.mkdir(parents=True)
    (u / "text.c").write_text("extern s32 D_80100000;\n")
    (u / "text_2.c").write_text("extern s32 D_80100004;\n")
    (tmp_path / "src" / "ovl" / "st98").mkdir()
    (tmp_path / "src" / "ovl" / "st98" / "text.c").write_text("extern u8 D_80100000;\n")        # another overlay may differ
    git("add", "-A")
    git("commit", "-qm", "a")
    sha = lambda: subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, capture_output=True, text=True, check=True).stdout.strip()
    return tmp_path, git, sha


def test_range_clean_then_conflict(repo):
    d, git, sha = repo
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nextern s32 D_80100000;\n")
    git("commit", "-qam", "b")
    b = sha()
    rc, out, err = run("--range", a, b, cwd=d)
    assert rc == 0 and out == ""
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nextern u8 D_80100000;\n")
    git("commit", "-qam", "c")
    rc, out, err = run("--range", b, sha(), cwd=d)
    assert rc == 1 and "src/ovl/st99/text_2.c: XDECL D_80100000" in out and "text.c" in out
    assert "st98" not in out


def test_range_new_file_is_compared_with_its_siblings(repo):
    d, git, sha = repo
    a = sha()
    (d / "src/ovl/st99/text_3.c").write_text("extern u16 D_80100004;\n")
    git("add", "-A")
    git("commit", "-qm", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "text_3.c: XDECL D_80100004" in out


def test_range_renamed_file_judges_only_what_changed(repo):
    d, git, sha = repo
    (d / "src/ovl/st99/text_3.c").write_text("static void helper(u32 x);\nextern s32 D_80100004;\n")
    (d / "src/ovl/st99/text_4.c").write_text("static void helper(const char *s);\n")       # file-local, another file's own helper
    git("add", "-A")
    git("commit", "-qm", "b")
    a = sha()
    git("mv", "src/ovl/st99/text_3.c", "src/ovl/st99/named.c")
    git("commit", "-qm", "c")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 0 and out == ""                                                   # a rename alone adds no declaration
    (d / "src/ovl/st99/named.c").write_text("static void helper(u32 x);\nextern u16 D_80100004;\n")
    git("commit", "-qam", "d")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "named.c: XDECL D_80100004" in out and "helper" not in out


def test_range_reads_git_not_the_working_tree(repo):
    d, git, sha = repo
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern u8 D_80100000;\n")
    git("commit", "-qam", "b")
    b = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100000;\n")        # an uncommitted edit that would hide it
    rc, out, _ = run("--range", a, b, cwd=d)
    assert rc == 1


def test_range_bad_commit_exits_2(repo):
    d, _, sha = repo
    rc, out, err = run("--range", "no-such-commit", sha(), cwd=d)
    assert rc == 2 and "xdeclcheck --range" in err


def test_range_renamed_file_with_changed_declaration_is_judged(repo):
    d, git, sha = repo
    pad = "".join(f"extern s32 D_801001{i:02x};\n" for i in range(40))
    (d / "src/ovl/st99/text_2.c").write_text(pad)
    git("commit", "-qam", "pad")
    a = sha()
    git("mv", "src/ovl/st99/text_2.c", "src/ovl/st99/text_9.c")
    (d / "src/ovl/st99/text_9.c").write_text(pad + "extern u8 D_80100000;\n")       # git reports R097: the old filter skipped it
    git("add", "-A")
    git("commit", "-qm", "rename and change")
    assert "R" in subprocess.run(["git", "diff", "--name-status", a, sha()], cwd=d, capture_output=True, text=True).stdout.split()[0]
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "text_9.c: XDECL D_80100000" in out


@pytest.fixture()
def rename_repo(repo):
    """Synthetic symbols plus inherited conflicts, duplicate declarations and a missing prototype."""
    d, git, sha = repo
    (d / "src/ovl/st99/text.c").write_text(
        "extern s32 D_80100000[4];\nvoid func_80100010();\nvoid func_80100010();\n")
    (d / "src/ovl/st99/text_2.c").write_text("extern u8 D_80100000[4];\n")
    (d / "config").mkdir()
    (d / "config/symbols.us.ovl.st99.txt").write_text(
        "D_80100000 = 0x80100000; // size:0x10\nfunc_80100010 = 0x80100010; // type:func\n")
    git("add", "-A")
    git("commit", "-qm", "inherited declaration shapes")
    base = sha()

    def rename(old="D_80100000", new="Scene_counts"):
        for p in [*d.glob("src/ovl/st99/*.c"), d / "config/symbols.us.ovl.st99.txt"]:
            p.write_text(p.read_text().replace(old, new).replace("func_80100010", "Scene_stop"))
        git("add", "-A")
        git("commit", "-qm", "rename symbols")
    return d, git, sha, base, rename


def test_base_pure_rename_reports_inherited_xdecl_and_lint(rename_repo):
    d, git, sha, base, rename = rename_repo
    rename()
    # The legacy mode still exposes the conflicts; the baseline mode carries their shapes.
    assert run("--range", base, sha(), cwd=d)[0] == 1
    rc, out, err = run("--base", base, cwd=d)
    assert rc == 0, err
    hits = out.splitlines()[:-1]
    assert len(hits) == 4 and all(l.startswith("inherited: ") for l in hits)
    assert "XDECL Scene_counts:" in out and "LINT src/ovl/st99/text.c: Scene_stop:" in out
    assert "declared without parameters" in out and "declared 2 times" in out
    assert out.endswith("xdeclcheck --base: 0 new finding(s), 4 inherited\n")


@pytest.mark.parametrize("shape", ["extern u16 Scene_counts[4];", "extern s32 Scene_counts[8];", "extern s32 Scene_counts;"])
def test_base_rename_plus_changed_shape_fails(rename_repo, shape):
    d, git, sha, base, rename = rename_repo
    rename()
    p = d / "src/ovl/st99/text.c"
    p.write_text(p.read_text().replace("extern s32 Scene_counts[4];", shape))
    git("commit", "-qam", "change declaration shape")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 1, err
    assert "\nsrc/ovl/st99/text_2.c: XDECL Scene_counts:" in out
    assert out.startswith("src/ovl/st99/text.c: XDECL Scene_counts:")
    assert "2 new finding(s)" in out  # both sides must exist with these shapes at BASE


def test_base_new_declaration_fails(rename_repo):
    d, git, sha, base, rename = rename_repo
    rename()
    (d / "src/ovl/st99/new.c").write_text("extern u16 Scene_counts[4];\n")
    git("add", "-A")
    git("commit", "-qm", "new conflicting declaration")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 1, err
    assert "src/ovl/st99/new.c: XDECL Scene_counts:" in out
    assert "inherited: src/ovl/st99/new.c" not in out


@pytest.mark.parametrize("chained", [False, True])
def test_base_merging_distinct_globals_is_a_new_conflict(repo, chained):
    d, git, sha = repo
    left, right = (d / "src/ovl/st99" / name for name in ("text.c", "text_2.c"))
    left.write_text("extern s32 D_80100000[4];\n")
    right.write_text("extern u8 D_80100004[4];\n")
    git("commit", "-qam", "distinct globals at BASE")
    base = sha()
    left.write_text(left.read_text().replace("D_80100000", "Scene_shared"))
    right.write_text(right.read_text().replace("D_80100004", "Scene_other" if chained else "Scene_shared"))
    git("commit", "-qam", "name globals")
    if chained:
        right.write_text(right.read_text().replace("Scene_other", "Scene_shared"))
        git("commit", "-qam", "merge global names")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 1, out + err
    conflicts = [line for line in out.splitlines() if "XDECL Scene_shared:" in line]
    assert len(conflicts) == 2 and all(not line.startswith("inherited:") for line in conflicts)
    assert "2 new finding(s), 0 inherited" in out


def test_base_renaming_does_not_hide_an_added_duplicate(rename_repo):
    d, git, sha, base, rename = rename_repo
    rename()
    p = d / "src/ovl/st99/text.c"
    p.write_text(p.read_text() + "void Scene_stop();\n")
    git("commit", "-qam", "add duplicate")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 1, err
    assert "\nLINT src/ovl/st99/text.c: Scene_stop: declared 3 times" in out


def test_base_new_missing_prototype_fails(repo):
    d, git, sha = repo
    base = sha()
    p = d / "src/ovl/st99/text.c"
    p.write_text(p.read_text() + "void New_stop();\n")
    git("commit", "-qam", "new unprototyped declaration")
    rc, out, err = run("--base", base, cwd=d)
    assert rc == 1, err
    assert out.startswith("LINT src/ovl/st99/text.c: New_stop: declared without parameters")


@pytest.mark.parametrize("prototype", ["u8 Scene_stop();", "void Scene_stop(u8 *p);"])
def test_base_rename_plus_changed_function_shape_fails(rename_repo, prototype):
    d, git, sha, _, rename = rename_repo
    peer = d / "src/ovl/st99/text_2.c"
    peer.write_text(peer.read_text() + "s32 func_80100010(s32 x);\n")
    git("commit", "-qam", "inherited return-type conflict")
    base = sha()
    rename()
    p = d / "src/ovl/st99/text.c"
    p.write_text(p.read_text().replace("void Scene_stop();", prototype))
    git("commit", "-qam", "change function shape")
    rc, out, err = run("--base", base, cwd=d)
    assert rc == 1, err
    hits = [line for line in out.splitlines() if "XDECL Scene_stop:" in line]
    assert len(hits) == 2 and all(not line.startswith("inherited:") for line in hits)


def test_base_uses_namepreflight_default_rename_mapping_without_symbols(repo):
    d, git, sha = repo
    p = d / "src/ovl/st99/text_2.c"
    p.write_text("extern u8 D_80100000;\n")
    git("commit", "-qam", "inherited conflict")
    base = sha()
    for p in d.glob("src/ovl/st99/*.c"):
        p.write_text(p.read_text().replace("D_80100000", "Scene_count"))
    git("commit", "-qam", "default symbol rename")
    rc, out, err = run("--base", base, cwd=d)
    assert rc == 0, err
    assert "0 new finding(s), 2 inherited" in out


def test_base_chained_rename_and_file_move_use_git_not_dirty_tree(rename_repo):
    d, git, sha, base, rename = rename_repo
    rename()
    git("mv", "src/ovl/st99/text.c", "src/ovl/st99/moved.c")
    git("commit", "-qm", "move file")
    rename("Scene_counts", "Scene_slots")
    tip = sha()
    (d / "src/ovl/st99/moved.c").write_text("extern u16 Scene_slots;\n")
    (d / "config/symbols.us.ovl.st99.txt").write_text("")
    rc, out, err = run("--base", base, "--head", tip, cwd=d)
    assert rc == 0, err
    assert "inherited: src/ovl/st99/moved.c: XDECL Scene_slots:" in out
    assert "0 new finding(s), 4 inherited" in out


def test_base_bad_revision_and_missing_argument_exit_2(repo):
    d, _, _ = repo
    assert run("--base", cwd=d)[0] == 2
    assert run("--base", "no-such-commit", cwd=d)[0] == 2


@pytest.fixture()
def repo_main(repo):
    """The throwaway repository plus a main definition, a header declaration and an overlay that redeclares them."""
    d, git, sha = repo
    (d / "src/main").mkdir()
    (d / "src/main/game_x.c").write_text("void Chase_reset(u8 *block) {\n}\nvoid func_80036500(s32 a);\n")
    (d / "include").mkdir()
    (d / "include/gamehelpers.h").write_text("void Chase_reset(u8 *block);\nvoid func_80036500(s32 a);\nextern s32 D_80098000;\n")
    (d / "include/ovl").mkdir()
    (d / "include/ovl/st98_decls.h").write_text("void func_80100010(s32 a);\n")
    git("add", "-A")
    git("commit", "-qm", "main")
    return d, git, sha


def test_range_overlay_function_against_main_definition(repo_main):
    """The m7-card-t9zz4 review case: st05 declared `void Chase_reset(void *);`, main defines it with `u8 *`."""
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nvoid Chase_reset(void *);\n")
    git("commit", "-qam", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "src/ovl/st99/text_2.c: XDECL Chase_reset" in out
    assert "src/main/game_x.c" in out and "include/gamehelpers.h" in out


def test_range_overlay_redeclaring_main_the_same_way_is_clean(repo_main):
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nvoid Chase_reset(u8 *p);\nvoid func_80036500();\n")
    git("commit", "-qam", "b")
    assert run("--range", a, sha(), cwd=d)[0] == 0


def test_range_main_globals_are_not_judged(repo_main):
    """A global is read as an array here and a scalar there on purpose: only functions are compared with main and the headers."""
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nextern u8 D_80098000[];\n")
    git("commit", "-qam", "b")
    assert run("--range", a, sha(), cwd=d)[0] == 0


def test_range_overlay_only_function_with_another_overlays_address_is_not_main(repo_main):
    """`include/ovl/` holds other overlays' declarations (overlays share addresses), and main does not define func_80100010."""
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nvoid func_80100010(u8 *p);\n")
    git("commit", "-qam", "b")
    assert run("--range", a, sha(), cwd=d)[0] == 0


def test_range_a_main_file_is_not_compared_with_main(repo_main):
    d, git, sha = repo_main
    a = sha()
    (d / "src/main/game_y.c").write_text("void func_80036500(u8 *a);\n")
    git("add", "-A")
    git("commit", "-qm", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert "include/" not in out


def test_static_functions_and_objects_are_not_compared():
    """File-local helpers of the same name in two files (src/pc/functest/*.c) have internal linkage: no cross-file conflict."""
    assert conflicts("static void rd(int a) {\n", "static s32 rd(u8 *p) {\n") == []
    assert conflicts("static s32 rd(int a);\n", "s32 rd(u8 *p);\n") == []
    assert xdeclcheck.decls("static u8 tab[4];\nstatic void wr(int);\n") == set()
    assert conflicts("void wr(int a);\n", "void wr(u8 *p);\n") != []                    # an external one still counts


def test_multi_name_extern_yields_every_name():
    """`extern s32 a, b[2], *c;` is three declarations (before, only the last name was read, with the whole line as its type)."""
    assert xdeclcheck.decls("extern s32 D_80100000, D_80100004[], D_80100008[2];\n") == {
        ("D_80100000", ("v", "s32", ())), ("D_80100004", ("v", "s32", ("",))), ("D_80100008", ("v", "s32", ("2",)))}
    assert xdeclcheck.decls("extern u8 *D_80100000, D_80100004, *D_80100008[3];\n") == {
        ("D_80100000", ("v", "u8 *", ())), ("D_80100004", ("v", "u8", ())), ("D_80100008", ("v", "u8 *", ("3",)))}
    # the first name of a list conflicts too (it used to be invisible)
    assert conflicts("extern s32 D_80100000, D_80100004;\n", "extern u8 D_80100000;\n") != []
    assert conflicts("extern s32 D_80100000, D_80100004;\n", "extern s32 D_80100000;\nextern s32 D_80100004[];\n") != []


EXC = """
exceptions:
  - globals: [D_80100000]
    files: [src/ovl/st99/text.c, src/ovl/st99/text_2.c]
    reason: -G0 here needs the array form
"""


def test_listed_pair_is_xdecl_ok_and_unlisted_still_fails():
    exc = xdeclcheck.load_exceptions(EXC)
    c = xdeclcheck.conflicts("", "extern u8 D_80100000[];\nextern u8 D_80100004[];\n",
                             [("src/ovl/st99/text.c", "extern u8 D_80100000;\nextern u8 D_80100004;\n"),
                              ("src/ovl/st99/text_3.c", "extern u8 D_80100000;\n")],
                             here="src/ovl/st99/text_2.c", exceptions=exc)
    assert len(c) == 3
    ok = [l for l in c if l.startswith("XDECL-OK")]
    assert len(ok) == 1 and "D_80100000" in ok[0] and "exception: -G0 here needs the array form" in ok[0] and "text.c" in ok[0]
    assert sorted(l.split()[1] for l in c if l.startswith("XDECL ")) == ["D_80100000:", "D_80100004:"]   # text_3.c not listed; D_80100004 not listed


def test_range_exception_list_is_read_at_b(repo):
    d, git, sha = repo
    (d / "config").mkdir()
    (d / "config/xdecl_exceptions.yaml").write_text(EXC)
    (d / "src/ovl/st99/text_3.c").write_text("extern s32 D_80100008;\n")
    git("add", "-A")
    git("commit", "-qm", "exceptions")
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nextern u8 D_80100000[];\n")
    git("commit", "-qam", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 0 and out.startswith("src/ovl/st99/text_2.c: XDECL-OK (exception: -G0 here needs the array form) D_80100000")
    (d / "src/ovl/st99/text_2.c").write_text("extern u8 D_80100000[];\nextern s32 D_80100008[];\n")      # D_80100008 is not listed
    git("commit", "-qam", "c")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "XDECL D_80100008" in out and "XDECL-OK" in out


def test_real_exception_file_parses_and_lists_the_pool_words():
    exc = xdeclcheck.load_exceptions((ROOT / "config/xdecl_exceptions.yaml").read_text())
    names, files, reason = exc[0]
    assert {"Pool_classE0_in_use", "Pool_child_effect_in_use", "Pool_class20_in_use", "Pool_class40_in_use", "Pool_class60_in_use", "Pool_classC0_in_use", "Pool_class80_in_use_high"} == names and reason
    assert "src/main/pool_alloc.c" in files and "src/main/collide_moji_hud.c" in files


def _single_file_pair(tmp_path, ovl):
    d = tmp_path / "src" / "ovl" / ovl
    d.mkdir(parents=True)
    (d / "gate_entry_scene_and_tile_cubes.c").write_text("extern s8 D_800C356C[];\n")
    (d / "walker_route_actor.c").write_text("extern s8 D_800C356C;\n")
    (tmp_path / "o.c").write_text("")
    return d


def test_single_file_listed_pair_is_xdecl_ok(tmp_path):
    d = _single_file_pair(tmp_path, "st12")
    rc, out, _ = run(str(tmp_path / "o.c"), str(d / "walker_route_actor.c"), str(d))
    assert rc == 0 and out.startswith("XDECL-OK (exception: ") and "D_800C356C" in out


def test_single_file_same_basenames_in_an_unlisted_overlay_still_fail(tmp_path):
    d = _single_file_pair(tmp_path, "st0c")
    rc, out, _ = run(str(tmp_path / "o.c"), str(d / "walker_route_actor.c"), str(d))
    assert rc == 1 and out.startswith("XDECL D_800C356C:")


def test_single_file_scratch_new_is_excused_only_with_an_explicit_target(tmp_path):
    d = _single_file_pair(tmp_path, "st12")
    (tmp_path / "n.c").write_text("extern s8 D_800C356C;\n")
    (d / "walker_route_actor.c").unlink()
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d))
    assert rc == 1 and out.startswith("XDECL D_800C356C:")                       # the scratch file's identity is unknown
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d), "src/ovl/st12/walker_route_actor.c")
    assert rc == 0 and out.startswith("XDECL-OK")
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d), "src/ovl/st0c/text_80105994.c")
    assert rc == 1


# --- --all: every declaration in the tree against the function's real signature (gcc -aux-info) -----------------------

def _types(extra=""):
    return xdeclcheck.Types(xdeclcheck.read_typedefs([
        "typedef signed int sint32;\ntypedef unsigned int uint32;\ntypedef signed short sint16;\ntypedef unsigned char uint8;\n"
        "typedef sint32 s32;\ntypedef uint32 u32;\ntypedef sint16 s16;\ntypedef uint8 u8;\n"
        "typedef struct Rec { s32 a; } Rec, *RecPtr;\ntypedef void (*Hook)(s32);\ntypedef enum { A, B } Kind;\n" + extra]))


def test_all_type_classes_resolve_typedef_chains():
    t = _types()
    assert t.cls("s32") == t.cls("int") == t.cls("signed") == ("i", 32, "s")
    assert t.cls("u32") == t.cls("unsigned int") == ("i", 32, "u")
    assert t.cls("const u8") == t.cls("char") == ("i", 8, "u")              # -funsigned-char
    assert t.cls("s16") == ("i", 16, "s") and t.cls("long") == ("i", "L", "s")
    assert t.cls("u8 *") == t.cls("RecPtr") == t.cls("Hook") == t.cls("void (*) (void)") == ("p",)
    assert t.cls("Rec") == t.cls("struct Rec") == ("agg", "Rec") and t.cls("Kind") == ("i", 32, "s")


def test_all_parses_aux_info_declarations_and_definitions():
    p = xdeclcheck.parse_aux_decl
    assert p("extern void func_80010000 (u8 *, s32, ...)", False) == ("func_80010000", "void", ["u8 *", "s32"], True, False)
    assert p("extern s32 f (u8 *rec, void (*cb) (s32), u8 tab[4])", True) == ("f", "s32", ["u8 *", "void (*) (s32)", "u8 [4]"], False, False)
    assert p("extern void g (void)", False)[2] == [] and p("extern void g (/* ??? */)", False)[2] is None
    assert p("static s32 h (s32 x)", True)[4] is True
    assert p("extern void (*pc_ps1_fn (u32)) (void)", False)[:3] == ("pc_ps1_fn", "void (*) (void)", ["u32"])


def test_all_mismatch_classes():
    t = _types()
    d = lambda a, b: xdeclcheck.diff_classes(t, a, b)
    assert d(("void", ["s32"], False), ("void", ["u8 *"], False)) == {"PTRINT"}
    assert d(("void", ["u8 *"], False), ("void", ["Rec *"], False)) == set()             # pointee types are not compared
    assert d(("void", ["s16"], False), ("void", ["s32"], False)) == {"WIDTH"}
    assert d(("void", ["u32"], False), ("void", ["s32"], False)) == {"SIGN"}
    assert d(("void", ["s32"], False), ("void", ["s32", "s32"], False)) == {"COUNT"}
    assert d(("void", None, False), ("void", ["s32", "s32"], False)) == set()              # K&R `()`: any arguments
    assert d(("s32", None, False), ("void", ["s32"], False)) == {"RET"}
    assert d(("u8 *", ["s32"], False), ("s32", ["s32"], False)) == {"PTRINT"}


def _all_tree(tmp_path, st02_extra=""):
    (tmp_path / "include").mkdir()
    (tmp_path / "include" / "common.h").write_text(
        "typedef signed int s32;\ntypedef unsigned int u32;\ntypedef signed short s16;\ntypedef unsigned char u8;\n")
    (tmp_path / "include" / "h.h").write_text('#include "common.h"\nvoid Hdr_fn(u8 *p);\n')
    for d in ("src/main", "src/ovl/st02", "src/ovl/st03"):
        (tmp_path / d).mkdir(parents=True)
    (tmp_path / "src/main/a.c").write_text(
        '#include "h.h"\nvoid func_80010000(u32 x) { (void)x; }\ns32 func_80010010(s16 v) { return v; }\n'
        "void Hdr_fn(u8 *p) { (void)p; }\n")
    (tmp_path / "src/ovl/st02/opening_flight_scene.c").write_text(
        '#include "common.h"\nvoid func_80100000(s32 a) { (void)a; }\n'
        "void caller(void) {\n    s32 func_80010010(s16);\n    func_80010010(1);\n}\n" + st02_extra)
    (tmp_path / "src/ovl/st02/b.c").write_text(
        '#include "h.h"\nvoid func_80100000(s32);\nvoid func_80010000();\nvoid Hdr_fn(u8 *);\n')
    (tmp_path / "src/ovl/st03/area_spawns_and_forest_scenes.c").write_text(       # st03's own func_80100000: another function than st02's
        '#include "common.h"\nvoid func_80100000(u8 *p);\nvoid user(void) { func_80100000(0); }\n')


def test_all_clean_tree_exits_0(tmp_path):
    _all_tree(tmp_path)
    rc, out, err = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == 0, out + err
    assert "4 units" in out and "0 mismatch(es)" in out


def test_all_finds_block_scope_and_file_scope_mismatches_in_their_link_scope(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "src/ovl/st02/c.c").write_text(          # one unit cannot hold both prototypes: gcc itself rejects that
        '#include "common.h"\nvoid other(u8 *r) {\n    void func_80010000(u8 *);\n    func_80010000(r);\n}\n'
        "s32 func_80010010(s32);\n")
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    lines = [l for l in out.splitlines() if "XDECL-ALL" in l]
    assert rc == 1 and len(lines) == 2, out
    assert lines[0].startswith("src/ovl/st02/c.c:3: XDECL-ALL crash [PTRINT] func_80010000 (main):")
    assert "src/main/a.c:2 (definition)" in lines[0]
    assert lines[1].startswith("src/ovl/st02/c.c:6: XDECL-ALL value [WIDTH] func_80010010 (main):")
    assert "crash 1, value 1" in out


def test_all_without_a_definition_compares_with_the_header(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "src/main/a.c").write_text('#include "h.h"\nvoid func_80010000(u32 x) { (void)x; }\ns32 func_80010010(s16 v) { return v; }\n')
    (tmp_path / "src/main/c.c").write_text('#include "common.h"\nvoid Hdr_fn(s32);\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == 1 and "src/main/c.c:2: XDECL-ALL crash [PTRINT] Hdr_fn (main):" in out and "include/h.h:2 (header)" in out


def test_all_old_style_definition_takes_promoted_arguments(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "src/main/k.c").write_text('#include "common.h"\ns32 func_80010030(a, b)\nu8 *a;\ns16 b;\n{ return a[b]; }\n')
    (tmp_path / "src/ovl/st02/k.c").write_text('#include "common.h"\ns32 func_80010030(u8 *, s32);\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == 0, out                                  # s32 is the prototype an old-style s16 parameter is called through
    (tmp_path / "src/ovl/st02/k.c").write_text('#include "common.h"\ns32 func_80010030(u8 *, s16);\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == 1 and "[WIDTH] func_80010030" in out


# xdeclall1 review finding 1: each declaration's typedefs are its own unit's, as preprocessed (not one tree-wide map)
@pytest.mark.parametrize("decl_t, def_t, cls", [
    ("unsigned int", "unsigned char *", "crash [PTRINT]"),
    ("unsigned short", "unsigned int", "value [WIDTH]"),
    ("signed int", "unsigned int", "value [SIGN]"),
])
def test_all_same_alias_defined_differently_in_two_units(tmp_path, decl_t, def_t, cls):
    _all_tree(tmp_path)
    (tmp_path / "src/main/x.c").write_text(f"typedef {decl_t} Arg;\nvoid func_80010040(Arg);\n")
    (tmp_path / "src/main/y.c").write_text(f"typedef {def_t} Arg;\nvoid func_80010040(Arg a) {{ (void)a; }}\n")
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == 1 and f"src/main/x.c:2: XDECL-ALL {cls} func_80010040 (main):" in out, out
    assert "src/main/y.c:2 (definition)" in out


def test_all_conditional_typedef_is_read_as_each_unit_preprocesses_it(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "include/cond.h").write_text(
        '#include "common.h"\n#ifdef WIDE\ntypedef u8 *CArg;\n#else\ntypedef u32 CArg;\n#endif\nvoid func_80010050(CArg);\n')
    (tmp_path / "src/main/c1.c").write_text('#define WIDE\n#include "cond.h"\nvoid func_80010050(CArg p) { (void)p; }\n')
    (tmp_path / "src/main/c2.c").write_text('#include "cond.h"\nvoid use(void) { func_80010050(0); }\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    lines = [l for l in out.splitlines() if "XDECL-ALL" in l]
    assert rc == 1 and len(lines) == 1, out              # c1 reads the header line as u8 *, c2 as u32
    assert lines[0].startswith("include/cond.h:7: XDECL-ALL crash [PTRINT] func_80010050 (main):") and "src/main/c1.c:3" in lines[0]


@pytest.mark.parametrize("def_t, rc_", [("u8 *p", 0), ("u32 p", 1)])
def test_all_block_scope_typedef_hides_the_file_scope_one_in_its_block(tmp_path, def_t, rc_):
    _all_tree(tmp_path)
    (tmp_path / "src/main/z.c").write_text(
        '#include "common.h"\ntypedef u32 B;\nvoid f(void) {\n    typedef u8 *B;\n    void func_80010060(B);\n}\nB g(void) { return 0; }\n')
    (tmp_path / "src/main/w.c").write_text(f'#include "common.h"\nvoid func_80010060({def_t}) {{ (void)p; }}\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == rc_, out
    if rc_:
        assert "src/main/z.c:5: XDECL-ALL crash [PTRINT] func_80010060 (main):" in out



# xdeclall2 review finding 1: an alias keeps the meaning of the names it used where it was defined; an inner
# typedef that shadows one of them cannot change it (C11 6.7.8p3)
_SHADOW = {
    # the review's exact example: B is the outer A (unsigned int) inside the block too
    "file": "typedef unsigned int A;\ntypedef A B;\nvoid caller(void) {\n    typedef unsigned char *A;\n"
            "    void func_80010060(B);\n}\n",
    # the same one level down: an outer block's alias, shadowed in an inner block
    "block": "void caller(void) {\n    typedef unsigned int A;\n    typedef A B;\n    {\n"
             "        typedef unsigned char *A;\n        void func_80010060(B);\n    }\n}\n",
    # a block's `typedef A A;` reads the outer A: its own name is not in scope in its specifiers
    "self": "typedef unsigned int A;\nvoid caller(void) {\n    typedef A A;\n    void func_80010060(A);\n}\n",
}


@pytest.mark.parametrize("case", sorted(_SHADOW))
@pytest.mark.parametrize("def_t, rc_", [("u32 p", 0), ("u8 *p", 1)])
def test_all_alias_resolves_where_it_was_defined(tmp_path, case, def_t, rc_):
    _all_tree(tmp_path)
    (tmp_path / "src/main/z.c").write_text(_SHADOW[case])
    (tmp_path / "src/main/w.c").write_text(f'#include "common.h"\nvoid func_80010060({def_t}) {{ (void)p; }}\n')
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc")
    assert rc == rc_, out
    if rc_:
        assert "XDECL-ALL crash [PTRINT] func_80010060 (main):" in out and "src/main/z.c:" in out, out


def test_all_unit_typedefs_resolve_block_aliases_where_they_stand():
    text = ('# 1 "src/main/a.c"\ntypedef unsigned int A;\nvoid f(void) {\n  typedef A B;\n  {\n  typedef char *A;\n'
            '  typedef A C;\n  }\n}\n')
    filescope, blocks, _ = xdeclcheck.unit_typedefs(text)
    assert [(b[2], b[3]) for b in blocks] == [("B", ("res", ("i", 32, "u"))), ("A", ("p",)), ("C", ("res", ("p",)))]

def test_all_unit_typedefs_scopes():
    text = ('# 1 "src/main/a.c"\ntypedef unsigned int T;\nvoid f(void) {\n  typedef char *T;\n  int x;\n}\nint y;\n'
            '# 1 "/usr/include/stdint.h" 1 3 4\ntypedef unsigned long int uint64_t;\n')
    filescope, blocks, loc = xdeclcheck.unit_typedefs(text)
    assert filescope == {"T": ("base", ("unsigned", "int"))}           # the host header's typedef is not read
    assert [(b[2], b[3]) for b in blocks] == [("T", ("p",))]
    after, until = blocks[0][:2]                                       # offsets: the typedef's `;`, its block's `}`
    line = lambda n: loc.starts[loc.lines[("src/main/a.c", n)][0]]
    assert line(3) < after < line(4) <= until == line(5)


def test_all_positions_pick_the_declaration_not_a_call_and_follow_repeated_lines():
    text = ('# 1 "src/main/a.c"\nvoid g(int);\nvoid f(void) { typedef char *T; g(1); void g(int); }\n'
            '# 1 "include/h.h" 1\nvoid g(int);\n# 4 "src/main/a.c" 2\nvoid k(void) {\n# 1 "include/h.h" 1\nvoid g(int);\n')
    _, blocks, loc = xdeclcheck.unit_typedefs(text)
    code = loc.text                                                    # offsets: linemarker lines blanked
    assert loc.at("src/main/a.c", 2, "g") == code.index("g(int); }")      # the declaration, not the call before it
    h1, h2 = loc.at("include/h.h", 1, "g"), loc.at("include/h.h", 1, "g")   # the header's two copies, in order
    assert code.index("void f") < h1 < code.index("void k") < h2
    assert loc.at("src/main/a.c", 99, "g") is None


# xdeclall1 review finding 2: missing PC coverage is a setup error unless --no-pc asks for it
@pytest.mark.parametrize("extra", [[], ["--summary"]])
def test_all_without_a_pc_build_fails_unless_no_pc(tmp_path, extra):
    _all_tree(tmp_path)
    rc, out, err = run("--all", "--root", str(tmp_path), *extra)
    assert rc == 2 and "no build/pc/build.ninja" in err and "--no-pc" in err, out + err
    rc, out, err = run("--all", "--root", str(tmp_path), "--no-pc", *extra)
    assert rc == 0, out + err


def test_all_failed_ninja_commands_is_a_setup_error(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "build/pc").mkdir(parents=True)
    (tmp_path / "build/pc/build.ninja").write_text("this is not ninja syntax\n")
    rc, out, err = run("--all", "--root", str(tmp_path), "--summary")
    assert rc == 2 and "ninja -f build/pc/build.ninja -t commands` failed" in err, out + err
    (tmp_path / "build/pc/build.ninja").write_text("rule cc\n  command = true\nbuild x.o: cc x.c\n")
    rc, out, err = run("--all", "--root", str(tmp_path))
    assert rc == 2 and "lists no src/pc/ compile command" in err, out + err


# m7-xdeclall2: make pc-check runs --all --no-pc with an explicit allowlist (config/xdecl_allow.txt)
def _allow_tree(tmp_path):
    _all_tree(tmp_path)
    (tmp_path / "src/ovl/st02/c.c").write_text(
        '#include "common.h"\nvoid other(u8 *r) {\n    void func_80010000(u8 *);\n    func_80010000(r);\n}\n')
    allow = tmp_path / "allow.txt"
    allow.write_text("# known sites\nsrc/ovl/st02/c.c func_80010000 PTRINT  # a reason\n")
    return allow


def test_all_allow_lists_known_sites_and_a_new_mismatch_still_fails(tmp_path):
    allow = _allow_tree(tmp_path)
    rc, out, err = run("--all", "--root", str(tmp_path), "--no-pc", "--allow", str(allow))
    assert rc == 0, out + err
    assert "src/ovl/st02/c.c:3: XDECL-ALLOWED crash [PTRINT] func_80010000 (main):" in out and "-- allowed: a reason" in out
    assert "0 mismatch(es) (crash 0, value 0, type 0), 1 allowed" in out
    (tmp_path / "src/ovl/st02/d.c").write_text('#include "common.h"\ns32 func_80010010(s32);\n')     # a new site: fails
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc", "--allow", str(allow))
    assert rc == 1 and "src/ovl/st02/d.c:2: XDECL-ALL value [WIDTH] func_80010010" in out and "1 allowed" in out, out
    allow.write_text("src/ovl/st02/c.c func_80010000 COUNT  # another class: not this site\n")
    rc, out, _ = run("--all", "--root", str(tmp_path), "--no-pc", "--allow", str(allow))
    assert rc == 1 and "src/ovl/st02/c.c:3: XDECL-ALL crash [PTRINT]" in out
    assert "allow entry `src/ovl/st02/c.c func_80010000 COUNT` matches no site: remove it" in out


def test_all_allow_entry_needs_a_reason(tmp_path):
    allow = _allow_tree(tmp_path)
    allow.write_text("src/ovl/st02/c.c func_80010000 PTRINT\n")
    rc, out, err = run("--all", "--root", str(tmp_path), "--no-pc", "--allow", str(allow))
    assert rc == 2 and "expected `<file> <name> <CLASSES>  # reason`" in err, out + err


def test_pc_check_runs_the_whole_tree_check_with_the_allowlist():
    mk = (ROOT / "Makefile").read_text()
    recipe = mk[mk.index("\npc-check:\n"):].split("\n\n")[0]
    assert "$(PYTHON) tools/xdeclcheck.py --all --no-pc --allow config/xdecl_allow.txt" in recipe


def test_real_allowlist_is_empty():
    # m7-xdeclall3: lane6's st02 func_800334C4 fix removed the last two sites; the file stays for the next approved one
    assert xdeclcheck.load_allow(ROOT / "config/xdecl_allow.txt") == []


# xdeclall3 review finding 1: scopes are ordered by position in the preprocessed text, not by line: a prototype after a
# typedef on the same line sees it, one after the `}` that closes its block on the same line does not
_SAMELINE = {
    # the review's example: the block's pointer A, declared on the prototype's own line, before it
    "after": ("typedef unsigned int A;\nvoid caller(void) {\n    typedef unsigned char *A; void func_80010060(A);\n}\n", "p"),
    # the converse: the block closes on the prototype's line, before it; A is the file-scope unsigned int again
    "closed": ("typedef unsigned int A;\nvoid caller(void) {\n    {\n        typedef unsigned char *A;\n"
               "    } void func_80010060(A);\n}\n", "u"),
    # the converse at file scope: `}` of the function, then the prototype on the same line
    "closed_file": ("typedef unsigned int A;\nvoid caller(void) {\n    typedef unsigned char *A;\n} void func_80010060(A);\n", "u"),
    # the prototype before the typedef on one line: the outer A
    "before": ("typedef unsigned int A;\nvoid caller(void) {\n    void func_80010060(A); typedef unsigned char *A;\n"
               "    (void)(A)0;\n}\n", "u"),
    # a macro that emits the typedef and the prototype together (one preprocessed line)
    "macro": ("typedef unsigned int A;\n#define DECL_PTR(f) typedef unsigned char *A; void f(A);\n"
              "void caller(void) {\n    DECL_PTR(func_80010060)\n}\n", "p"),
    # the same macro after a block closed on its line: the block's typedef is gone
    "macro_closed": ("typedef unsigned int A;\n#define DECL_INT(f) } void f(A);\n"
                     "void caller(void) {\n    {\n        typedef unsigned char *A;\n    DECL_INT(func_80010060)\n}\n", "u"),
    # a call to the function earlier on the declaration's line does not stand for the declaration
    # a parenthesized declarator name after the typedef on its line, and a declaration that spans two lines
    "paren": ("typedef unsigned int A;\nvoid caller(void) {\n    typedef unsigned char *A; void (func_80010060)(A);\n}\n", "p"),
    "two_lines": ("typedef unsigned int A;\nvoid caller(void) {\n    typedef unsigned char *A; void func_80010070(A),\n"
                  "        func_80010060(A);\n}\n", "p"),
    "call_first": ("typedef unsigned int A;\nvoid func_80010060();\nvoid caller(void) {\n"
                   "    func_80010060(0); { typedef unsigned char *A; void func_80010060(A); }\n}\n", "p"),
}


@pytest.mark.parametrize("case", sorted(_SAMELINE))
@pytest.mark.parametrize("def_t", ["u32 p", "u8 *p"])
def test_all_same_line_scope_follows_position(tmp_path, case, def_t):
    _all_tree(tmp_path)
    src, means = _SAMELINE[case]
    (tmp_path / "src/main/z.c").write_text(src)
    (tmp_path / "src/main/w.c").write_text(f'#include "common.h"\nvoid func_80010060({def_t}) {{ (void)p; }}\n')
    rc, out, err = run("--all", "--root", str(tmp_path), "--no-pc")
    compatible = (means == "p") == ("*" in def_t)
    assert rc == (0 if compatible else 1), out + err
    if not compatible:
        assert "XDECL-ALL crash [PTRINT] func_80010060 (main):" in out and "src/main/z.c:" in out, out


@pytest.mark.parametrize("merged", [False, True])
def test_toolcarry6fix1_in_file_chained_globals(repo, merged):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text("extern s32 D_80100000[4];\nextern s32 D_80100004[4];\n")
    git("commit", "-qam", "distinct names")
    base = sha()
    if merged:
        git("checkout", "-qb", "integration")
    for old in ("D_80100000", "D_80100004"):
        p.write_text(p.read_text().replace(old, "Scene_shared"))
        git("commit", "-qam", "name global")
    if merged:
        git("checkout", "--detach", base)
        git("merge", "--no-ff", "--no-edit", "integration")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 1, out + err
    assert any(line.startswith("LINT ") and "declared 2 times" in line for line in out.splitlines()), out


def test_a_function_pointer_declares_no_function_of_its_type():
    pointers = "extern s32 (*Hook_probe)(s16 *);\nextern s32 (*Hook_other)(u8 *, s32);\n"
    assert xdeclcheck.decls(pointers) == set()
    assert xdeclcheck.declaration_lints("", pointers, "src/pc/a.c") == []
    assert {name for name, _ in xdeclcheck.decls("s32 Visit(s32 (*step)(u8 *), u8 *rec);\n")} == {"Visit"}


def test_toolcarry6fix1_mid_range_merge_inherits_duplicate(repo):
    d, git, sha = repo
    p = d / "src/ovl/st99/text.c"
    p.write_text("extern s32 D_80100000[4];\n" * 2)
    git("commit", "-qam", "existing duplicate")
    base = sha()
    git("checkout", "-qb", "integration")
    p.write_text(p.read_text().replace("D_80100000", "Scene_counts"))
    git("commit", "-qam", "name inherited duplicate")
    git("checkout", "--detach", base)
    git("merge", "--no-ff", "--no-edit", "integration")
    rc, out, err = run("--base", base, "--head", sha(), cwd=d)
    assert rc == 0, out + err
    assert "inherited: LINT" in out and "Scene_counts: declared 2 times" in out, out
