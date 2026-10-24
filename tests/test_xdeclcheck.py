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
def repo_main(repo):
    """The throwaway repository plus a main definition, a header declaration and an overlay that redeclares them."""
    d, git, sha = repo
    (d / "src/main").mkdir()
    (d / "src/main/game_x.c").write_text("void func_80036470(u8 *block) {\n}\nvoid func_80036500(s32 a);\n")
    (d / "include").mkdir()
    (d / "include/gamehelpers.h").write_text("void func_80036470(u8 *block);\nvoid func_80036500(s32 a);\nextern s32 D_80098000;\n")
    (d / "include/ovl").mkdir()
    (d / "include/ovl/st98_decls.h").write_text("void func_80100010(s32 a);\n")
    git("add", "-A")
    git("commit", "-qm", "main")
    return d, git, sha


def test_range_overlay_function_against_main_definition(repo_main):
    """The m7-card-t9zz4 review case: st05 declared `void func_80036470(void *);`, main defines it with `u8 *`."""
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nvoid func_80036470(void *);\n")
    git("commit", "-qam", "b")
    rc, out, _ = run("--range", a, sha(), cwd=d)
    assert rc == 1 and "src/ovl/st99/text_2.c: XDECL func_80036470" in out
    assert "src/main/game_x.c" in out and "include/gamehelpers.h" in out


def test_range_overlay_redeclaring_main_the_same_way_is_clean(repo_main):
    d, git, sha = repo_main
    a = sha()
    (d / "src/ovl/st99/text_2.c").write_text("extern s32 D_80100004;\nvoid func_80036470(u8 *p);\nvoid func_80036500();\n")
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
    assert {"D_800989CC", "D_800989F0", "D_800987E8", "D_80098B20", "D_800987CC", "D_800987EC", "D_8009883C"} == names and reason
    assert "src/main/pool_alloc.c" in files and "src/main/game_800485E4.c" in files


def _single_file_pair(tmp_path, ovl):
    d = tmp_path / "src" / "ovl" / ovl
    d.mkdir(parents=True)
    (d / "text.c").write_text("extern s8 D_800C356C[];\n")
    (d / "text_80105994.c").write_text("extern s8 D_800C356C;\n")
    (tmp_path / "o.c").write_text("")
    return d


def test_single_file_listed_pair_is_xdecl_ok(tmp_path):
    d = _single_file_pair(tmp_path, "st12")
    rc, out, _ = run(str(tmp_path / "o.c"), str(d / "text_80105994.c"), str(d))
    assert rc == 0 and out.startswith("XDECL-OK (exception: ") and "D_800C356C" in out


def test_single_file_same_basenames_in_an_unlisted_overlay_still_fail(tmp_path):
    d = _single_file_pair(tmp_path, "st0c")
    rc, out, _ = run(str(tmp_path / "o.c"), str(d / "text_80105994.c"), str(d))
    assert rc == 1 and out.startswith("XDECL D_800C356C:")


def test_single_file_scratch_new_is_excused_only_with_an_explicit_target(tmp_path):
    d = _single_file_pair(tmp_path, "st12")
    (tmp_path / "n.c").write_text("extern s8 D_800C356C;\n")
    (d / "text_80105994.c").unlink()
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d))
    assert rc == 1 and out.startswith("XDECL D_800C356C:")                       # the scratch file's identity is unknown
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d), "src/ovl/st12/text_80105994.c")
    assert rc == 0 and out.startswith("XDECL-OK")
    rc, out, _ = run(str(tmp_path / "o.c"), str(tmp_path / "n.c"), str(d), "src/ovl/st0c/text_80105994.c")
    assert rc == 1
