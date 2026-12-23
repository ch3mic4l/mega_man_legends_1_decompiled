"""tools/stagedlint.py, the pre-commit source lints on staged C (m7-hooklint20a). Throwaway repositories in pytest's tmp dirs only; the
hook itself (.githooks/pre-commit, the lines of this check alone) runs in `test_the_hook_line_*`."""
import os
import resource
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import stagedlint  # noqa: E402

FILE = "src/pc/unit.c"
FUNCTEST = "src/pc/functest/st09_Stg_throwable_fly.c"
GOOD = "void first(u8 *rec) {\n    rec[0] = 1; /* PS1-layout */\n}\n"
VIEW = "    rec[4] = 2;\n"
OTHER = "void other(u8 *rec) {\n    int n = 0;\n%s    n++;\n}\n"
MAIN = 'int usage(void) {\n    puts("usage: pc_game [--play] [--jev-log FILE]\\n"%s);\n    return 2;\n}\nint main(int argc, char **argv) {\n%s    return 0;\n}\n'
DOC = "# Commands\n\n| Command | What it does |\n|---|---|\n| `pc_game --play` | plays |\n%s"


class Repo:
    def __init__(self, path):
        self.path = path
        self.env = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_NOSYSTEM": "1"}
        path.mkdir()
        self.git("init", "-q", "-b", "work")
        self.git("config", "user.name", "t")
        self.git("config", "user.email", "t@t")
        self.write("include/types.h", "typedef unsigned char u8;\n")
        self.write("config/compilers.yaml", "{}\n")          # the lints' rename proof archives these two with include/
        self.write("config/units.us.yaml", "{}\n")
        self.write(FILE, GOOD + OTHER % VIEW)               # an old bad line
        self.commit("start")

    def git(self, *args, check=True):
        r = subprocess.run(["git", *args], cwd=self.path, env=self.env, capture_output=True, text=True)
        assert not check or r.returncode == 0, r.stderr
        return r.stdout.strip()

    def write(self, path, text):
        p = self.path / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(text) if isinstance(text, bytes) else p.write_text(text)

    def stage(self, path, text):
        self.write(path, text)
        self.git("add", path)

    def commit(self, message):
        self.git("add", "-A")
        self.git("commit", "-qm", message)

    def lint(self, **env):
        r = subprocess.run([sys.executable, str(ROOT / "tools/stagedlint.py"), "--staged"], cwd=self.path, env={**self.env, **env},
                           capture_output=True, text=True)
        assert not r.stdout
        return r.returncode, r.stderr

    def clean(self, **env):
        assert self.lint(**env) == (0, "")

    def refused(self, *texts, **env):
        code, err = self.lint(**env)
        assert code == 1, err
        for t in texts:
            assert t in err, err
        return err


@pytest.fixture
def repo(tmp_path):
    return Repo(tmp_path / "repo")


# --- which lines count ------------------------------------------------------------------------------------------------------

def test_a_new_bad_line_is_refused(repo):
    repo.stage(FILE, GOOD.replace("}\n", VIEW + "}\n") + OTHER % VIEW)
    err = repo.refused("commit adds lines", f"{FILE}: line 3: `rec[4] = 2;`")
    assert err.count("offsets a byte view") == 1            # the old one is not listed


def test_an_old_bad_line_is_left_alone_when_its_function_changes(repo):
    repo.stage(FILE, "/* moved down */\n" + GOOD + (OTHER % VIEW).replace("n = 0", "n = 1"))
    repo.clean()


def test_an_old_finding_without_a_line_number_is_left_alone(repo):
    shift = "void shift(s32 v) {\n    int n = 0;\n    n = v << 4;\n}\n"
    repo.write(FILE, shift)
    repo.commit("old shift")
    repo.stage(FILE, shift.replace("n = 0", "n = 1"))
    repo.clean()
    repo.stage(FILE, shift.replace("}\n", "    n = v << 4;\n}\n"))            # a second one with the same text
    repo.refused("shifts a s32")


def test_a_line_moved_within_its_function_counts_and_a_moved_function_does_not(repo):
    repo.stage(FILE, GOOD + "void other(u8 *rec) {\n" + VIEW + "    int n = 0;\n    n++;\n}\n")
    repo.refused("rec[4] = 2;")
    repo.stage(FILE, OTHER % VIEW + GOOD)
    code, err = repo.lint()
    assert code == 0, err


def test_the_index_counts_and_not_the_working_tree(repo):
    bad = GOOD.replace("}\n", VIEW + "}\n") + OTHER % VIEW
    repo.stage(FILE, bad)
    repo.write(FILE, GOOD)                                  # fixed on disk only
    repo.refused("line 3")
    repo.stage(FILE, GOOD)
    repo.write(FILE, bad)                                   # bad on disk only
    repo.clean()


def test_a_partial_stage_reads_the_staged_part(repo):
    both = GOOD + "\n" * 9 + OTHER % VIEW + "\n" * 9 + "void last(u8 *rec) {\n    rec[8] = 1;\n}\n"
    good_part = GOOD.replace("= 1", "= 3") + "\n" * 9 + OTHER % VIEW
    oid = subprocess.run(["git", "hash-object", "-w", "--stdin"], cwd=repo.path, input=good_part, capture_output=True, text=True).stdout.strip()
    repo.write(FILE, both)
    repo.git("update-index", "--cacheinfo", f"100644,{oid},{FILE}")
    repo.clean()
    repo.git("add", FILE)
    repo.refused("rec[8] = 1;")


def test_git_commit_with_a_path_checks_what_it_commits(repo):
    """`git commit FILE` commits from a temporary index, which the hook gets in GIT_INDEX_FILE."""
    hooks = repo.path / "hooks"
    hooks.mkdir()
    (hooks / "pre-commit").write_text(f'#!/bin/sh\nexec "{sys.executable}" "{ROOT}/tools/stagedlint.py" --staged\n')
    (hooks / "pre-commit").chmod(0o755)
    repo.git("config", "core.hooksPath", str(hooks))
    repo.write(FILE, GOOD.replace("}\n", VIEW + "}\n"))
    r = subprocess.run(["git", "commit", "-qm", "x", FILE], cwd=repo.path, env=repo.env, capture_output=True, text=True)
    assert r.returncode == 1 and "line 3" in r.stderr, r.stderr
    repo.write(FILE, GOOD)
    repo.git("commit", "-qm", "x", FILE)


def test_a_renamed_file_brings_no_finding_but_its_new_line_does(repo):
    repo.git("mv", FILE, "src/pc/renamed.c")
    repo.clean()
    repo.stage("src/pc/renamed.c", GOOD + OTHER % (VIEW + "    rec[9] = 1;\n"))
    err = repo.refused("src/pc/renamed.c: line 7: `rec[9] = 1;`")
    assert "rec[4]" not in err


def test_a_naming_pass_over_an_old_finding_is_no_new_line(repo):
    """New names for a parameter and a local of a function that has an old untagged view."""
    path, text = "src/ovl/st99/a.c", "void func_80101234(u8 *arg0) {\n    s32 temp_v0;\n    temp_v0 = 1;\n    arg0[4] = temp_v0;\n}\n"
    repo.write(path, text)
    repo.commit("old view")
    named = text.replace("arg0", "rec").replace("temp_v0", "count")
    repo.stage(path, named)
    repo.clean()
    repo.stage(path, named.replace("rec[4]", "rec[5]"))
    repo.refused("rec[5]")


def test_a_new_file_and_a_first_commit(repo, tmp_path):
    repo.stage("src/pc/new.c", OTHER % VIEW)
    repo.refused("src/pc/new.c")
    repo.git("checkout", "-q", "--orphan", "fresh")
    repo.refused("src/pc/new.c", FILE)


def test_a_function_cut_into_a_new_file_and_edited_keeps_its_old_finding(repo):
    shift = "void shift(s32 v) {\n    int n = 0;\n    n = v << 4;\n}\n"
    keep = "void keep(void) {\n" + "".join(f"    g({i});\n" for i in range(40)) + "}\n"
    repo.write("src/ovl/st99/a.c", keep + shift)
    repo.commit("old shift")
    repo.stage("src/ovl/st99/a.c", keep)
    repo.stage("src/ovl/st99/b.c", shift.replace("n = 0", "n = 1"))
    repo.clean()
    repo.stage("src/ovl/st99/b.c", shift.replace("}\n", "    n = v << 5;\n}\n"))
    repo.refused("src/ovl/st99/b.c", "v << 5")


def test_a_deleted_file_adds_nothing(repo):
    repo.git("rm", "-q", FILE)
    repo.clean()


# --- merges -----------------------------------------------------------------------------------------------------------------

def merge(repo, theirs, ours, result):
    repo.git("checkout", "-qb", "side")
    repo.write(FILE, theirs)
    repo.commit("theirs")
    repo.git("checkout", "-q", "work")
    repo.write(FILE, ours)
    repo.commit("ours")
    repo.git("merge", "--no-ff", "--no-commit", "side", check=False)
    assert (repo.path / ".git/MERGE_HEAD").exists()
    repo.stage(FILE, result)


def test_a_merge_answers_only_for_its_own_lines(repo):
    theirs = GOOD + OTHER % VIEW + "void theirs(u8 *rec) {\n    rec[5] = 1;\n}\n"
    ours = "void ours(u8 *rec) {\n    rec[6] = 1;\n}\n" + GOOD + OTHER % VIEW
    both = "void ours(u8 *rec) {\n    rec[6] = 1;\n}\n" + theirs
    merge(repo, theirs, ours, both)
    repo.clean()
    repo.stage(FILE, both.replace("void theirs(u8 *rec) {\n", "void theirs(u8 *rec) {\n    rec[7] = 1;\n"))
    err = repo.refused("rec[7] = 1;")
    assert "rec[5]" not in err and "rec[6]" not in err


def test_a_merge_with_nothing_new_for_head_is_quick(repo):
    repo.git("checkout", "-qb", "side")
    repo.write("docs/a.md", "a\n")
    repo.commit("docs")
    repo.git("checkout", "-q", "work")
    repo.git("merge", "--no-ff", "--no-commit", "side")
    repo.clean()


# --- headers and declarations -------------------------------------------------------------------------------------------------

def test_a_header_line_is_checked(repo):
    repo.stage("src/pc/unit.h", "int late();\n")
    repo.refused("src/pc/unit.h: late: declared without parameters")
    repo.stage("src/pc/unit.h", "#define REC16(rec, off) (*(s16 *)((u8 *)(rec) + (off)))\n")
    repo.refused("src/pc/unit.h", "PS1-layout")


@pytest.mark.parametrize("header,code", [
    ("void fatal(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));\n", "void fatal(const char *fmt, ...) {\n}\n"),
    ("void advance(u32 ticks);\n", "void advance(uint32_t ticks) {\n}\n"),
    ("extern s32 (*probe)(s16 *);\nextern s32 (*other)(u8 *, s32);\n", "s32 (*probe)(s16 *);\n"),
    ('#define COLD __attribute__((section("cold")))\nu32 stop(u32 why);\n', "COLD u32 stop(u32 why) {\n    return why;\n}\n"),
])
def test_a_header_that_agrees_with_its_definition_passes(repo, header, code):
    repo.stage("src/pc/part/a.c", code)
    repo.stage("src/pc/part/a.h", header)
    repo.clean()


@pytest.mark.parametrize("before", ["COLD ", "COLD\n", "u32 COLD ", '__attribute__((section("cold"))) ', "__attribute__((noinline)) COLD "])
def test_an_attribute_hides_no_disagreement(repo, before):
    repo.stage("src/pc/cold.h", '#define COLD __attribute__((section("cold")))\n')
    repo.stage("src/pc/part/a.c", f"void other(void) {{\n}}\n{before}{'' if 'u32' in before else 'u32 '}stop(u32 why) {{\n    return why;\n}}\n")
    repo.stage("src/pc/part/a.h", "u32 stop(s32 why);\n")
    repo.refused("src/pc/part/a.h: XDECL stop")


def test_a_header_that_disagrees_with_its_definition_is_refused(repo):
    repo.stage("src/pc/part/a.c", "void fatal(const char *fmt, s32 n) {\n}\n")
    repo.stage("src/pc/part/a.h", "void fatal(const char *fmt, u32 n) __attribute__((noreturn));\n")
    repo.refused("src/pc/part/a.h: XDECL fatal")


@pytest.mark.skipif(not (ROOT / ".git").exists(), reason="needs the project's own history")
def test_the_headers_of_the_pc_layer_as_they_stand_have_no_conflict(monkeypatch):
    """Every declaration of every src/pc header taken as new: what this prints would refuse a correct commit."""
    monkeypatch.chdir(ROOT)
    side = stagedlint.Side("HEAD", "HEAD", {})
    listed = stagedlint.git("ls-tree", "-r", "-z", "--name-only", "HEAD", "src/pc").decode().split("\0")
    heads = stagedlint.texts_at("HEAD", [p for p in listed if p.endswith(".h")])
    assert len(heads) > 50
    assert [line for path, text in heads.items() for line in side.header_conflicts(path, "", text)] == []


def test_a_conflicting_declaration_is_refused(repo):
    repo.write("src/ovl/st99/a.c", "extern s32 Shared_count;\n")
    repo.commit("a")
    repo.stage("src/ovl/st99/b.c", "extern s16 Shared_count;\n")
    repo.refused("src/ovl/st99/b.c: XDECL Shared_count")
    repo.git("rm", "-qf", "src/ovl/st99/b.c")
    repo.stage("include/ovl/st99_decls.h", "extern s16 Shared_count;\n")
    repo.clean()                                            # nobody includes it
    repo.write("src/ovl/st99/a.c", '#include "ovl/st99_decls.h"\nextern s32 Shared_count;\n')
    repo.git("add", "-A")
    repo.refused("include/ovl/st99_decls.h: XDECL Shared_count")


MARKED = "    u8 *p = %s; /* byte buffer p: bytes */\n    p[4] = 0; g(*(u32 *)((u8 *)p + 0x10));\n"
MARK_RECORD = "typedef struct { u8 a, b; } Record_t;\ntypedef struct { Record_t subs[4]; u8 *bytes; } Outer;\n"


@pytest.mark.parametrize("where", [FILE, "include/rec.h", "src/pc/rec.h"])
@pytest.mark.parametrize("params,local,value", [
    ("int n", "    Record_t recs[2];\n", "(u8 *)recs"),                 # a record array
    ("int n", "    Record_t rec;\n", "(u8 *)&rec"),                     # a record typedef that ends in _t
    ("Outer *r", "", "(u8 *)r->subs"),                                  # an array of records inside another record
    ("int n", "    Record_t (*recs)[2] = get();\n", "(u8 *)recs"),      # a pointer to an array
    ("int n", "", "(u8 *)Shared_bytes"),                                # a source declared in a header
])
def test_a_mark_on_a_record_is_refused(repo, where, params, local, value):
    """The record's definition in the file, in include/ and in a header of src/pc/ (m7-hooklint20afix1)."""
    records = MARK_RECORD + "extern u8 Shared_bytes[64];\n"
    code = "void marked(%s) {\n%s%s}\n" % (params, local, MARKED % value)
    if where != FILE:
        repo.stage(where, records)
        records = '#include "rec.h"\n'
    repo.stage(FILE, records + GOOD + OTHER % VIEW + code)
    repo.refused("the byte buffer mark names `p`", "builds a record view")


@pytest.mark.parametrize("params,local,value", [
    ("int n", "    u8 buf[16];\n", "buf"), ("int n", "    Cell_t buf[2][16];\n", "(u8 *)buf[1]"), ("int n", "    u32 word;\n", "(u8 *)&word"),
    ("Outer *r", "", "r->bytes"), ("u8 *raw, int n", "", "raw + n"),
])
def test_a_mark_on_plain_bytes_passes(repo, params, local, value):
    repo.stage("src/pc/rec.h", MARK_RECORD)
    repo.stage(FILE, '#include "rec.h"\ntypedef u8 Cell_t;\n' + GOOD + OTHER % VIEW + "void marked(%s) {\n%s%s}\n" % (params, local, MARKED % value))
    repo.clean()


@pytest.mark.parametrize("line,good", [
    ("(p) = (u8 *)r;", False), ("((p)) = (u8 *)r;", False), ("LVALUE(p) = (u8 *)r;", False), ("(p) = bytes;", True), ("((p)) = bytes;", True),
])
@pytest.mark.parametrize("params,local", [("u8 *p, u8 *bytes, StgRec *r", ""), ("u8 *bytes, StgRec *r", "    u8 *p = bytes;\n")], ids=["parameter", "local"])
def test_a_parenthesised_write_of_a_marked_pointer(repo, params, local, line, good):
    """Review of m7-hooklint20afix1, finding 1."""
    code = "void marked(%s) {\n%s    %s /* byte buffer p: raw bytes */\n    g(*(u32 *)((u8 *)p + 0x10));\n}\n" % (params, local, line)
    repo.stage(FILE, GOOD + OTHER % VIEW + code)
    if good:
        repo.clean()
    else:
        repo.refused("the byte buffer mark names `p`", "builds a record view")


@pytest.mark.parametrize("init", ["", " = {1, 2}"], ids=["plain", "initialised"])
def test_a_marked_local_byte_array_passes(repo, init):
    """Review of m7-hooklint20afix1, finding 2."""
    repo.stage(FILE, GOOD + OTHER % VIEW + "void marked(void) {\n    u8 raw[16]%s; /* byte buffer raw: scratch bytes */\n    raw[0] = 0;\n}\n" % init)
    repo.clean()


@pytest.mark.parametrize("top,params,mark,source", [
    ("static u8 pixels[64];\n", "StgRec *r", "", "pixels"), ("", "u8 *bytes, StgRec *r", "    /* byte buffer bytes: file bytes */\n", "bytes"),
], ids=["buffer", "marked"])
@pytest.mark.parametrize("line,good", [("", True), ("    (p) = (u8 *)r;\n", False), ("    p = (u8 *)r;\n", False), ("    set(&p, r);\n", False)],
                         ids=["once", "parens", "assigned", "address"])
def test_a_copy_of_plain_bytes(repo, top, params, mark, source, line, good):
    """Review of m7-hooklint20afix2, finding 1."""
    repo.stage(FILE, top + GOOD + OTHER % VIEW + f"void copy({params}) {{\n{mark}    u8 *p = {source};\n{line}    use(p[4]);\n}}\n")
    if good:
        repo.clean()
    else:
        repo.refused("use(p[4]);", "offsets a byte view")


def test_a_shared_header_against_main(repo):
    repo.write("src/main/actor.c", "void Actor_step(u8 *rec) {\n}\n")
    repo.commit("main")
    repo.stage("include/actor.h", "void Actor_step(s32 rec);\n")
    repo.refused("include/actor.h: XDECL Actor_step")
    repo.stage("include/actor.h", "void Actor_step(u8 *rec);\n")
    repo.clean()


# --- a lint that does not finish ----------------------------------------------------------------------------------------------

def in_process(repo, monkeypatch, capsys):
    monkeypatch.chdir(repo.path)
    code = stagedlint.main(["--staged"])
    return code, capsys.readouterr().err


@pytest.mark.parametrize("name", ["extentlint", "xdeclcheck"])
def test_a_lint_that_raises_refuses(repo, monkeypatch, capsys, name):
    import importlib
    module = importlib.import_module(name)
    repo.stage(FILE, GOOD)

    def broken(*args, **kwargs):
        raise ValueError("lint broke here")
    monkeypatch.setattr(module, {"extentlint": "lint_range", "xdeclcheck": "main_range"}[name], broken)
    code, err = in_process(repo, monkeypatch, capsys)
    assert code == 1 and "could not check" in err and "lint broke here" in err


def test_a_lint_that_warns_or_exits_2_or_prints_something_unknown_refuses(repo, monkeypatch, capsys):
    import extentlint
    repo.stage(FILE, GOOD)
    for call, text in ((lambda *a, **k: print("WARN f: check 3c skipped", file=sys.stderr) or 0, "check 3c skipped"),
                       (lambda *a, **k: 2, "exit 2"), (lambda *a, **k: print("odd line") or 0, "odd line")):
        monkeypatch.setattr(extentlint, "lint_range", call)
        code, err = in_process(repo, monkeypatch, capsys)
        assert code == 1 and text in err, err


@pytest.mark.parametrize("child", [("git", "ls-tree", "-r", "--name-only"), ("git", "archive"), ("tar", "-x")], ids=["ls-tree", "archive", "tar"])
def test_headers_that_cannot_be_unpacked_refuse(repo, monkeypatch, capsys, child):
    repo.stage(FILE, GOOD)
    assert in_process(repo, monkeypatch, capsys) == (0, "")
    real, met = subprocess.run, []

    def run(cmd, *args, **kw):
        if tuple(cmd[:len(child)]) != child:
            return real(cmd, *args, **kw)
        met.append(cmd)
        if kw.get("check"):
            raise subprocess.CalledProcessError(128, cmd)
        return subprocess.CompletedProcess(cmd, 128, b"", b"planted")
    monkeypatch.setattr(subprocess, "run", run)
    code, err = in_process(repo, monkeypatch, capsys)
    assert met and code == 1 and "could not check" in err, err


def test_a_broken_census_refuses_and_only_the_staged_one_counts(repo):
    repo.write("config/lint_baseline/extentlint.pc.unit.yaml", "not a census\n")
    repo.git("add", "-A")
    repo.stage(FILE, GOOD.replace("}\n", VIEW + "}\n"))
    repo.refused("could not check")
    repo.git("rm", "-q", "--cached", "config/lint_baseline/extentlint.pc.unit.yaml")
    repo.refused("commit adds lines")


def test_the_census_is_unpacked_only_for_a_finding(repo, monkeypatch, capsys):
    """Its unpacking was a quarter of the hook's time. Another lint's census files are never read."""
    repo.write("config/lint_baseline/extentlint.pc.unit.yaml", "not a census\n")
    repo.write("config/lint_baseline/formlint.pc.unit.yaml", "not a census\n")
    repo.commit("census")
    seen, real = [], stagedlint.git
    monkeypatch.setattr(stagedlint, "git", lambda *a, **k: seen.append(a) or real(*a, **k))
    repo.stage(FILE, OTHER % "")
    assert in_process(repo, monkeypatch, capsys) == (0, "")
    assert not [a for a in seen if any("lint_baseline" in str(x) for x in a)]
    assert len([a for a in seen if a[0] == "archive"]) == 1                    # include/ once
    repo.stage(FILE, GOOD.replace("}\n", VIEW + "}\n"))
    code, err = in_process(repo, monkeypatch, capsys)
    assert code == 1 and "could not check" in err and "extentlint.pc.unit.yaml" in err
    assert not [a for a in seen if any("formlint" in str(x) for x in a)]


@pytest.mark.parametrize("path,content,text", [
    ("src/pc/a b.c", "int x;\n", "a path the lints cannot read"),
    ("src/pc/latin.c", b"/* \xe9 */\nint x;\n", "not UTF-8"),
])
def test_a_file_the_lints_would_leave_out_refuses(repo, path, content, text):
    repo.stage(path, content)
    repo.refused("could not check", text)


def test_an_odd_name_of_a_file_no_lint_reads_passes(repo):
    repo.stage("src/pc/read me.txt", "x\n")
    repo.clean()


def test_a_python_without_yaml_refuses_with_the_way_out(repo, monkeypatch, capsys):
    monkeypatch.setitem(sys.modules, "yaml", None)
    repo.stage(FILE, GOOD)
    code, err = in_process(repo, monkeypatch, capsys)
    assert code == 1 and "has no PyYAML" in err and ".venv" in err


def test_a_symlink_refuses(repo):
    (repo.path / "src/pc/link.c").symlink_to("unit.c")
    repo.git("add", "-A")
    repo.refused("not a plain file")


# --- switches -----------------------------------------------------------------------------------------------------------------

def test_a_new_switch_needs_its_row(repo):
    repo.write(stagedlint.PC_MAIN, MAIN % ("", ""))
    repo.write(stagedlint.PC_DOC, DOC % "")
    repo.commit("game")
    parser = '    if (strcmp(argv[1], "--aim-2.0") == 0) return 1;\n'
    repo.stage(stagedlint.PC_MAIN, MAIN % ("", parser))
    repo.refused("the new switch `--aim-2.0` has no row in docs/commands/pc.md")
    repo.write(stagedlint.PC_DOC, DOC % "| `pc_game --aim-2.0` | aims |\n")
    repo.refused("--aim-2.0")                               # the row is not staged
    repo.git("add", "-A")
    repo.clean()
    repo.stage(stagedlint.PC_DOC, DOC % "\nProse about --aim-2.0, and | `--aim-2.0x` |\n| `--aim` |\n")
    repo.refused("--aim-2.0")                               # prose, or another switch's row, is no row
    repo.commit("the row was there already")
    repo.stage(stagedlint.PC_MAIN, MAIN % (' "[--scale N]"', parser))
    err = repo.refused("`--scale`")
    assert "aim" not in err                                 # an old switch without a row is left alone


def test_a_family_tail_is_a_switch_and_a_comment_is_none(repo):
    text = MAIN % ("", '    if (strncmp(argv[1], "--jev-", 6) == 0 && strcmp(name, "foe") == 0) return 1; /* "--old" */\n')
    assert stagedlint.switches(text) == {"--play", "--jev-log", "--jev-foe"}


PLAIN_OPTION = 'strcmp(argv[1], "--hook-probe") == 0'
ROW = DOC % "| `pc_game --hook-probe` | probes |\n"


def test_an_option_in_one_plain_literal(repo):
    repo.write(stagedlint.PC_MAIN, MAIN % ("", ""))
    repo.write(stagedlint.PC_DOC, DOC % "")
    repo.commit("game")
    repo.stage(stagedlint.PC_MAIN, MAIN % ("", f"    if ({PLAIN_OPTION}) return 1;\n"))
    assert "cannot tell" not in repo.refused("the new switch `--hook-probe` has no row")
    repo.stage(stagedlint.PC_DOC, ROW)
    repo.clean()


@pytest.mark.parametrize("top,test", [
    ("", 'strcmp(argv[1], "--" "hook-probe") == 0'), ("", 'strcmp(argv[1], "--hook" "-probe") == 0'), ("", 'strcmp(argv[1], "--hook"\n        /* x */ "-probe") == 0'),
    ("", 'strcmp(argv[1], "\\x2d-hook-probe") == 0'), ("", 'strcmp(argv[1], "\\55\\55hook-probe") == 0'), ("", 'strcmp(argv[1], "--hook\\-probe") == 0'),
    ('#include "opt.h"\n', "strcmp(argv[1], HOOK_PROBE) == 0"), ('#define HOOK "--hook-probe"\n', "strcmp(argv[1], HOOK) == 0"),
    ("", 'strcmp(argv[1], DASHES "hook-probe") == 0'), ("", "strcmp(argv[1], rows[0].name) == 0"), ("", 'strcmp(argv[1], n ? "--hook-probe" : "--x") == 0'),
    ("", 'strcmp(argv[1] + 2, "hook-probe") == 0'), ("", "argv[1][2] == 'h'"), ("", 'strncmp(argv[1], "--hook-probe-more", 12) == 0'),
    ("", 'strncmp(argv[1], "--hook-", 7) == 0 && strcmp("probe", name) == 0'), ("", 'strncmp(argv[1], "--hook-", 7) == 0 && strcmp(name, "pro" "be") == 0'),
    ("", 'strncmp(arg, "--hook-", 7) == 0'), ("", 'strcmp(argv[1], "--hook+probe") == 0'), ("", 'SDL_strcasecmp(argv[1], HOOK_PROBE) == 0'),
    ("", "same(argv[1], strcmp)"), ("#define IS(x) (strcmp(argv[1], x) == 0)\n", 'IS("--hook-probe")'), ("#define DASHES \"--\"\n", 'is(argv[1], DASHES "hook-probe")'),
    ("", 'is(argv[1], "--hook" PROBE)'), ("", 'is(argv[1], DASH "-hook-probe")'), ("", 'is(argv[1], "\\x2d\\x2dhook")'),
    ("", 'streq_any(argv[1], "x", "hook" "-probe")'),
], ids=["joined", "joined-later", "joined-over-lines", "hex", "octal", "escape", "header-macro", "file-macro", "macro-and-string", "table", "branch", "tail-of-argument",
        "letter", "beginning", "family-reversed", "family-joined", "family-of-a-copy", "odd-letter", "other-function", "handed-over", "in-a-macro",
        "dashes-macro", "string-and-macro", "macro-and-dash", "escape-elsewhere", "joined-beside-a-plain-one"])
def test_an_option_in_another_form_is_refused(repo, top, test):
    """Review of m7-hooklint20afix2, finding 2. The row is there, so only the form can be at fault."""
    repo.write(stagedlint.PC_MAIN, MAIN % ("", ""))
    repo.write(stagedlint.PC_DOC, ROW + "| `--hook --x --hook-probe-more` | more |\n")
    repo.commit("game")
    repo.stage(stagedlint.PC_MAIN, top + MAIN % ("", f"    if ({test}) return 1;\n"))
    err = repo.refused("compare with one plain string literal")
    assert "has no row" not in err
    repo.stage(stagedlint.PC_MAIN, MAIN % ("", f"    if ({PLAIN_OPTION}) return 1;\n"))
    repo.clean()


def test_an_old_option_in_another_form_is_left_alone_and_a_second_one_is_not(repo):
    odd = '    if (strcmp(argv[1], "--" "play") == 0) return 1;\n'
    repo.write(stagedlint.PC_MAIN, MAIN % ("", odd))
    repo.commit("game")
    repo.stage(stagedlint.PC_MAIN, MAIN % ("", "    n++;\n" + odd))
    repo.clean()
    repo.stage(stagedlint.PC_MAIN, MAIN % ("", odd + odd))
    repo.refused("compare with one plain string literal")


def test_the_options_of_pc_main_as_they_stand_are_all_read():
    """Counted by another rule: every line of the file with a comparison of `argv` holds a `"--name"` a plain search finds, and it is a switch."""
    text = (ROOT / stagedlint.PC_MAIN).read_text(encoding="utf-8")
    assert not stagedlint.unread_options(text)
    named = {part.split('"')[0] for line in text.splitlines() for part in line.split('strcmp(argv[')[1:] for part in part.split(', "', 1)[1:]}
    assert len(named) > 60 and named <= stagedlint.switches(text), named - stagedlint.switches(text)


def test_a_renamed_pc_main_refuses(repo):
    repo.write(stagedlint.PC_MAIN, MAIN % ("", ""))
    repo.commit("game")
    repo.git("mv", stagedlint.PC_MAIN, "src/pc/game/start.c")
    repo.refused("is gone from the index")
    repo.stage("src/pc/game/start.c", "int other;\n")          # no rename any more: deleted, and an unlike file is new
    repo.refused("is gone from the index")
    repo.git("rm", "-qf", "src/pc/game/start.c")
    repo.refused("is gone from the index")


# --- cost and leftovers -----------------------------------------------------------------------------------------------------------

def test_a_commit_of_documents_pays_one_git_call(repo, monkeypatch, capsys):
    calls = []
    real = stagedlint.git
    monkeypatch.setattr(stagedlint, "git", lambda *a, **k: calls.append(a[0]) or real(*a, **k))
    monkeypatch.setattr(stagedlint, "Side", None)
    repo.stage("docs/a.md", "--new-switch\n")
    assert in_process(repo, monkeypatch, capsys) == (0, "")
    assert calls.count("write-tree") == 0 and calls.count("diff") == 1


def test_the_scratch_commit_is_no_older_than_its_parent(repo, monkeypatch, capsys):
    """A tip older than its parent makes `git rev-list parent..tip` walk the whole history: 10 to 38 s a commit in this project."""
    real, dates = stagedlint.git, []

    def git(*args, **kwargs):
        out = real(*args, **kwargs)
        if args[0] == "commit-tree":
            dates.append(int(real("show", "-s", "--format=%ct", out.decode().strip())))
        return out
    monkeypatch.setattr(stagedlint, "git", git)
    monkeypatch.setenv("GIT_COMMITTER_DATE", "2000-01-01T00:00:00Z")          # the caller's own date does not count
    head = int(repo.git("show", "-s", "--format=%ct", "HEAD"))
    repo.stage(FILE, GOOD)
    assert in_process(repo, monkeypatch, capsys) == (0, "")
    assert dates and min(dates) >= head


def test_nothing_is_left_in_the_repository(repo):
    before = repo.git("count-objects", "-v"), repo.git("for-each-ref")
    repo.stage(FILE, GOOD)
    staged = repo.git("count-objects", "-v"), repo.git("status", "--porcelain")
    repo.clean()
    assert (repo.git("count-objects", "-v"), repo.git("status", "--porcelain")) == staged
    assert repo.git("for-each-ref") == before[1]


def test_git_gc_works_after_a_run_by_hand(repo):
    """`git write-tree` on the real index would note trees there that are gone with the temporary folder."""
    repo.stage(FILE, GOOD)
    index = (repo.path / ".git/index").read_bytes()
    repo.clean()
    assert (repo.path / ".git/index").read_bytes() == index
    repo.git("gc", "-q")


@pytest.mark.parametrize("venv", [True, False])
def test_the_hook_line_refuses_and_allows(repo, tmp_path, venv):
    """The three lines of the hook, run by sh in the repository: with its .venv's Python, and with python3 of PATH where it has none."""
    lines = (ROOT / ".githooks/pre-commit").read_text().splitlines()
    at = next(i for i, line in enumerate(lines) if line.startswith("top="))
    (repo.path / "tools").symlink_to(ROOT / "tools")
    place = repo.path / ".venv/bin/python" if venv else tmp_path / "path/python3"
    place.parent.mkdir(parents=True)
    place.write_text(f'#!/bin/sh\necho ran >> "{tmp_path}/ran"\nexec "{sys.executable}" "$@"\n')
    place.chmod(0o755)
    env = {**repo.env, "PATH": f"{place.parent}{os.pathsep}{os.environ['PATH']}"}

    def hook():
        return subprocess.run(["sh", "-c", "\n".join(lines[at:at + 3])], cwd=repo.path, env=env, capture_output=True, text=True)
    repo.stage(FILE, GOOD)
    assert hook().returncode == 0
    repo.stage(FILE, GOOD.replace("}\n", VIEW + "}\n"))
    r = hook()
    assert r.returncode == 1 and "line 3" in r.stderr, r.stderr
    assert (tmp_path / "ran").read_text() == "ran\n" * 2


def test_the_hook_line_runs_this_check():
    hook = (ROOT / ".githooks/pre-commit").read_text()
    assert '"$py" "$top/tools/stagedlint.py" --staged || exit 1' in hook
    assert hook.index("stagedlint.py\" --staged") < hook.index("exec python3")


@pytest.mark.skipif(not (ROOT / ".git").exists(), reason="needs the project's own history")
@pytest.mark.parametrize("paths", [
    (stagedlint.PC_MAIN, "src/main/camera.c", "src/pc/runtime/hooks.h"),
    ("src/pc/functest/wraps.h",), (FUNCTEST,),                          # the folder with the most files
])
def test_the_time_of_a_usual_commit(capsys, paths):
    """Changed files staged on the project's own tree through a temporary index. The processor time of the check and its git children is
    judged, not the clock: on a loaded job host the clock measures the other jobs (it read over 20 s with four copies of this file running at once)."""
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        env = {**os.environ, "GIT_INDEX_FILE": f"{tmp}/index", "GIT_OBJECT_DIRECTORY": f"{tmp}/objects",
               "GIT_ALTERNATE_OBJECT_DIRECTORIES": subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-path", "objects"], cwd=ROOT,
                                                                  capture_output=True, text=True).stdout.strip()}
        os.mkdir(f"{tmp}/objects")

        def git(*args, data=None):
            return subprocess.run(["git", *args], cwd=ROOT, env=env, input=data, capture_output=True, check=True).stdout
        git("read-tree", "HEAD")
        for path in paths:
            text = git("show", f"HEAD:{path}") + (b"\nvoid Stagedlint_probe(int n);\n" if path.endswith(".h") else b"\n/* one more line */\n")
            oid = git("hash-object", "-w", "--stdin", data=text).decode().strip()
            git("update-index", "--cacheinfo", f"100644,{oid},{path}")
        def used():
            u = resource.getrusage(resource.RUSAGE_CHILDREN)
            return u.ru_utime + u.ru_stime
        start, before = time.monotonic(), used()
        r = subprocess.run([sys.executable, "tools/stagedlint.py", "--staged"], cwd=ROOT, env=env, capture_output=True, text=True)
        clock, spent = time.monotonic() - start, used() - before
    with capsys.disabled():
        print(f"\nstagedlint: {spent:.1f} s of processor time ({clock:.1f} s by the clock) for {' '.join(paths)}")
    assert r.returncode == 0, r.stderr
    assert 0 < spent < 20                                   # the budget is 5 s on an idle machine; a job host's processor is slower
