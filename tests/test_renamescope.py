"""tools/renamescope.py: a commit of a `Scope: rename-only` task holds identifiers and paths only (m7-renametool20a)."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gitrec  # noqa: E402
import renamescope as rs  # noqa: E402

TASK = "mml-m7-names9-r1"
C_OLD = """#include "common.h"
/* walks the list */
INCLUDE_ASM("asm/us/main/nonmatchings/game_80010400", func_80010400);
s32 func_80010500(s32 a, s32 b) {
    return a + b * 2; // sum
}
"""
PY_OLD = 'import os\n\nTABLE = {"game_80010400": 1}\n\n\ndef first(a, mode="r"):\n    return open(a, mode), len(a)   # opens\n'


def git(tree, *args):
    r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return r.stdout.strip()


class Lane:
    """A repository with a fake `servbot` first on PATH; `current` and `show` are files it prints, with an exit status each."""

    def __init__(self, tmp_path, monkeypatch):
        self.tree, self.brief, self.bin = tmp_path / "tree", tmp_path / "brief.md", tmp_path / "bin"
        self.tree.mkdir()
        self.bin.mkdir()
        fake = self.bin / "servbot"
        fake.write_text(f'#!/bin/sh\necho "$@" >> {tmp_path}/calls\ncat {tmp_path}/$1.out\nexit $(cat {tmp_path}/$1.rc)\n')
        fake.chmod(0o755)
        monkeypatch.setenv("PATH", f"{self.bin}{os.pathsep}{os.environ['PATH']}")
        self.tmp = tmp_path
        self.brief.write_text("# Task\n\nScope: rename-only\nmore\n")
        self.answer("current", TASK + "\n")
        self.answer("show", json.dumps({"task": {"id": TASK, "brief": str(self.brief)}}))
        git(self.tree, "init", "-q", "-b", "lane")
        self.put({"src/main/game_80010400.c": C_OLD, "tools/t.py": PY_OLD, "tools/pc/list.yaml": "files:\n  - game_80010400: 3\n",
                  "docs/claims.md": "a\n", "config/c.yaml": "a: 1\n"})
        git(self.tree, "commit", "-qm", "base")

    def answer(self, verb, text, code=0):
        (self.tmp / f"{verb}.out").write_text(text)
        (self.tmp / f"{verb}.rc").write_text(str(code))

    def put(self, files):
        for rel, text in files.items():
            path = self.tree / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text if isinstance(text, bytes) else text.encode())
        git(self.tree, "add", "-A")

    def edit(self, rel, old, new):
        text = (self.tree / rel).read_text()
        assert old in text
        self.put({rel: text.replace(old, new)})

    def gate(self):
        return rs.staged(self.tree)

    def refused(self, *parts):
        code, message = self.gate()
        assert code == 1 and "move to a tools task" in message and all(p in message for p in parts), message


@pytest.fixture
def lane(tmp_path, monkeypatch):
    return Lane(tmp_path, monkeypatch)


# --- what a rename may change -----------------------------------------------------------------------------------------------------

def test_a_file_rename_with_its_consumers_passes(lane):
    git(lane.tree, "mv", "src/main/game_80010400.c", "src/main/loader.c")
    lane.edit("src/main/loader.c", "game_80010400", "loader")
    lane.edit("tools/t.py", "game_80010400", "loader")
    lane.edit("tools/pc/list.yaml", "game_80010400", "loader")
    assert lane.gate() == (0, None)


def test_identifiers_comments_and_layout_pass(lane):
    lane.edit("src/main/game_80010400.c", "func_80010500(s32 a, s32 b)", "Sum_pair(s32 left,\n    s32 right)")
    lane.edit("src/main/game_80010400.c", "a + b * 2; // sum", "left + right * 2; /* the sum */")
    lane.edit("tools/t.py", "def first(a, mode", "def opened(\n        left, mode")
    lane.edit("tools/t.py", "open(a, mode), len(a)   # opens", "open(left, mode), len(left)")
    assert lane.gate() == (0, None)


@pytest.mark.parametrize("rel, old, new, shown", [
    ("src/main/game_80010400.c", "* 2", "* 3", "`2` -> `3`"),
    ("src/main/game_80010400.c", "a + b", "a - b", "`+` -> `-`"),
    ("src/main/game_80010400.c", "a + b", "a + (b)", "`b` -> `(`"),
    ("src/main/game_80010400.c", "(s32 a", "(u32 a", "`s32` -> `u32`"),
    ("src/main/game_80010400.c", "}\n", "}\nint more;\n", "(end of file)"),
    ("src/main/game_80010400.c", "common.h", "other.h", "other.h"),
    ("tools/t.py", 'mode="r"', 'mode="w"', "`\"r\"` -> `\"w\"`"),
    ("tools/t.py", "len(a)", "max(a)", "`len` -> `max`"),
    ("tools/t.py", "    return", "    if a: return", "`return` -> `if`"),
    ("tools/t.py", "return open", "return (open", "not readable as Python"),
    ("tools/pc/list.yaml", ": 3", ": 4", "list.yaml:2"),
    ("tools/pc/list.yaml", "files", "names", "list.yaml:1"),
])
def test_anything_else_is_refused(lane, rel, old, new, shown):
    lane.edit(rel, old, new)
    lane.refused(rel, shown, TASK)


# --- a string changes only by a rename the commit proves (m7-renametool20afix1, review finding 1) ---------------------------------

@pytest.mark.parametrize("old, new, shown", [
    ('"read_only"', '"read_write"', '`"read_only"` -> `"read_write"`'),
    ('"D_80010000"', '"D_80010004"', "D_80010004"),
    ('"r"', '"w"', '`"r"` -> `"w"`'),
])
def test_a_changed_string_value_alone_is_refused(lane, old, new, shown):
    lane.put({"tools/m.py": 'MODE = "read_only"\nADDR = "D_80010000"\nHOW = "r"\n'})
    git(lane.tree, "commit", "-qm", "values")
    lane.edit("tools/m.py", old, new)
    lane.refused("tools/m.py", shown)


def test_strings_and_lists_follow_a_proven_identifier_and_no_other(lane):
    lane.put({"tools/n.py": 'def old_sum(r):\n    return r\n\n\nCALL = {"old_sum": old_sum, "how": "r\\n"}\n',
              "tools/names.txt": "old_sum 1\nother_sum 2\n"})
    git(lane.tree, "commit", "-qm", "names")
    lane.edit("tools/n.py", "old_sum", "new_sum")
    lane.edit("tools/names.txt", "old_sum", "new_sum")
    assert lane.gate() == (0, None)
    lane.edit("tools/names.txt", "other_sum", "third_sum")
    lane.refused("tools/names.txt:2")
    lane.edit("tools/names.txt", "third_sum", "other_sum")
    lane.edit("tools/n.py", "(r):\n    return r\n", "(w):\n    return w\n")
    assert lane.gate() == (0, None)
    lane.edit("tools/n.py", '"r\\n"', '"w\\n"')         # a one-letter name proves nothing about a string
    lane.refused("tools/n.py:5")


@pytest.mark.parametrize("old, new", [
    ("return left + right", "return left + left"),      # two names become one
    ("return left + right", "return right + left"),     # swapped at one place
    ("(s32 left, s32 right) { return left + right; }", "(s32 right, s32 left) { return right + left; }"),   # swapped at every place
    ("return left + right", "return left + other"),     # another name at one place only
])
def test_an_identifier_that_is_not_renamed_one_to_one_is_refused(lane, old, new):
    lane.put({"src/s.c": "s32 sum(s32 left, s32 right) { return left + right; }\n"})
    git(lane.tree, "commit", "-qm", "sum")
    lane.edit("src/s.c", old, new)
    lane.refused("src/s.c:1")


def test_one_name_renamed_two_ways_in_two_files_is_refused(lane):
    lane.put({"src/s.c": "extern s32 func_80010500(s32, s32);\n"})
    git(lane.tree, "commit", "-qm", "caller")
    lane.edit("src/s.c", "func_80010500", "Sum_two")
    lane.edit("src/main/game_80010400.c", "func_80010500", "Sum_pair")
    lane.refused("Sum_two", "Sum_pair")
    lane.edit("src/s.c", "Sum_two", "Sum_pair")
    assert lane.gate() == (0, None)


# --- C preprocessor lines, line by line (review finding 2) ------------------------------------------------------------------------

MACROS = """#include <stdio.h>
#define VALUE 1
int f(void) { return VALUE; }
#define CALL(old_arg) \\
    g(old_arg, 'x') /* two
    lines */ + 1
#pragma pack(1)
#if defined(OLD_FLAG) && VALUE
int g(int n, char c) { return n - -c; }
#endif
"""


@pytest.mark.parametrize("old, new", [
    ("VALUE 1\nint", "VALUE 1 int"),                    # the review's case: f() goes into the macro
    ("VALUE 1\nint", "VALUE 1 \\\nint"),
    ("VALUE 1\nint", "VALUE 1 /*\n*/ int"),
    ("VALUE 1\n", "VALUE\n1\n"),
    ("VALUE 1\n", "VALUE // 1\n"),
    ("CALL(old_arg)", "CALL (old_arg)"),                # now a macro without arguments
    ("(old_arg) \\\n", "(old_arg)\n"),
    ("(old_arg) \\\n", "(old_arg) \\ \n"),
    ("'x'", "'y'"),
    ("pack(1)", "peck(1)"),
    ("#if ", "#elif "),
    ("#endif\n", "/* #endif */\n"),
    ("#endif\n", "#endif\n#\n"),
    ("<stdio.h>", '"stdio.h"'),
    ("<stdio.h>", "<stdlib.h>"),
    ("- -c", "--c"),
    ("return VALUE", "return VALUE '"),
    ("#endif", "%:endif"),
])
def test_a_changed_preprocessor_line_or_character_is_refused(lane, old, new):
    lane.put({"src/m.c": MACROS})
    git(lane.tree, "commit", "-qm", "macros")
    lane.edit("src/m.c", old, new)
    lane.refused("src/m.c")


PLACES = {
    "code": "int v = 1 @;\n",
    "comment": "/* a @ b */\n",
    "line comment": "// a @ b\n",
    "string": 'char *s = "a@b";\n',
    "character": "int c = 'a@b';\n",       # not '@': `??` + `?` would make the quote's trigraph
    "directive": "#define M(x) x @\n",
    "include": "#include <a@b.h>\n",
    "first bytes": "@\n",
    "last bytes": "int v; //@",
}
TRIGRAPHS = ["??=", "??/", "??'", "??(", "??)", "??!", "??<", "??>", "??-"]     # ISO C99 5.2.1.1: these nine and no other


def says_trigraph(text):
    try:
        list(rs.c_tokens(text))
    except rs.Unread as error:
        return "a trigraph" in str(error)
    return False


@pytest.mark.parametrize("place", PLACES)
def test_the_nine_trigraphs_are_unread_wherever_they_stand(place):
    """m7-smalltools20a: `??` before any other character, one `?`, and a `??` broken by a space or a line are no trigraph."""
    assert len(set(TRIGRAPHS)) == 9
    assert [t for t in TRIGRAPHS if not says_trigraph(PLACES[place].replace("@", t))] == []
    others = [chr(c) for c in range(32, 127) if "??" + chr(c) not in TRIGRAPHS] + ["\t", "\n", "é"]
    near = ["??" + c for c in others] + ["?" + t[2] for t in TRIGRAPHS] + ["? " + t[1:] for t in TRIGRAPHS] + ["?\\\n" + t[1:] for t in TRIGRAPHS]
    assert len(others) == 95 - 9 + 3
    assert [t for t in near if says_trigraph(PLACES[place].replace("@", t))] == []


@pytest.mark.parametrize("where", ["old", "new", "both"])
@pytest.mark.parametrize("suffix", [".c", ".h", ".inc"])
def test_a_trigraph_on_either_side_refuses_the_commit(lane, where, suffix):
    for text, refused in [(t, True) for t in TRIGRAPHS] + [("??x", False)]:
        mark = f"/* {text} */\n"
        lane.put({"src/t" + suffix: (mark if where != "new" else "") + "int old_name;\n"})
        git(lane.tree, "commit", "--allow-empty", "-qm", "t")          # the old side may be the last round's
        lane.put({"src/t" + suffix: (mark if where != "old" else "") + "int new_name;\n"})
        if refused:
            lane.refused("src/t" + suffix, "a trigraph")
        else:
            assert lane.gate() == (0, None)


def test_layout_and_names_around_preprocessor_lines_pass(lane):
    lane.put({"src/m.c": MACROS})
    git(lane.tree, "commit", "-qm", "macros")
    lane.edit("src/m.c", "int f(void) { return VALUE; }", "int\nf(void)\n{\n    return VALUE; // one\n}\n")
    lane.edit("src/m.c", "(old_arg) \\\n    g(old_arg, 'x') /* two\n    lines */ + 1", "(value) g(value,   \\\n  'x') + 1   // one line")
    lane.edit("src/m.c", "OLD_FLAG", "NEW_FLAG")
    lane.edit("src/m.c", "#endif", "  #endif /* NEW_FLAG */")
    assert lane.gate() == (0, None)


# --- a real rename: the three commits of merge b656a008ea (its second parent is 3cbf9c8e41) that rename 26 overlay files ----------

RENAMES = ("86bf53490d9bc9bbe3fdfef47bca192c8584ab8c", "2f6198f3cd589fe9132cf7f427dfaf4c05d6b320",
           "818638f0cf832ed34e4815e02a3e3fa70007da4c", "50524224e991e4f8a81b8bea76a937a52c9aeb1b")


@pytest.mark.parametrize("base, tip, count", [*zip(RENAMES, RENAMES[1:], (9, 9, 8)), (RENAMES[0], RENAMES[3], 26)])
def test_the_26_file_renames_of_this_repository_pass(lane, base, tip, count):
    changes = gitrec.changes(ROOT, "-M20%", "-l0", base, tip, "--", *rs.SCOPED)
    assert sum(c.status == "R" for c in changes) == count and {c.status for c in changes} == {"M", "R"}
    lane.put({c.old: gitrec.git(ROOT, "cat-file", "blob", f"{base}:{c.old}") for c in changes})
    git(lane.tree, "commit", "-qm", "before")
    for c in changes:
        (lane.tree / c.old).unlink()
    lane.put({c.new: gitrec.git(ROOT, "cat-file", "blob", f"{tip}:{c.new}") for c in changes})
    assert lane.gate() == (0, None)
    moved = next(c.new for c in changes if c.status == "R")
    lane.put({moved: (lane.tree / moved).read_text() + "#define EXTRA\n"})
    lane.refused(moved, "#define")


def test_new_deleted_mode_and_binary_changes_are_refused(lane):
    lane.put({"tools/new.py": "x = 1\n", "tools/raw.bin": b"\xff\x00"})
    lane.refused("tools/new.py: a new file")
    git(lane.tree, "commit", "-qm", "files")
    git(lane.tree, "rm", "-q", "tools/new.py")
    (lane.tree / "tools/t.py").chmod(0o755)
    lane.put({"tools/raw.bin": b"\xfe\x00"})
    (lane.tree / "tools/pc/list.yaml").unlink()
    (lane.tree / "tools/pc/list.yaml").symlink_to("x")
    git(lane.tree, "add", "-A")
    lane.refused("tools/new.py: a deleted file", "tools/t.py: another file mode", "tools/raw.bin: changed, and no UTF-8",
                 "tools/pc/list.yaml: another file type")


def test_a_submodule_step_is_refused(lane):
    head = git(lane.tree, "rev-parse", "HEAD")
    for step in (head, "1" * 40):
        git(lane.tree, "update-index", "--add", "--cacheinfo", f"160000,{step},tools/sub")
        code, message = lane.gate()
        assert code == 1, message
        git(lane.tree, "commit", "-qm", "sub")


def test_other_paths_are_free_and_ask_nobody(lane):
    lane.put({"docs/claims.md": "b\n", "docs/naming/st05.md": "new\n", "config/c.yaml": "a: 2\n", "tests/test_x.py": "x = 1\n"})
    assert lane.gate() == (0, None) and not (lane.tmp / "calls").exists()


# --- which task, which scope ------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("line", ["Scope: rename-only", "**Scope:** rename-only.", "scope: rename only"])
def test_scope_lines_that_count(lane, line):
    lane.brief.write_text(f"# T\n{line}\n")
    lane.edit("tools/t.py", '": 1', '": 2')
    lane.refused("`1` -> `2`")


def test_another_task_is_not_checked(lane):
    lane.brief.write_text("# T\nA brief line `Scope: rename-only` is enforced.\nScope: tools\n")
    lane.edit("tools/t.py", '": 1', '": 2')
    assert lane.gate() == (0, None)
    lane.brief.write_text("Scope: rename-only\n")
    assert lane.gate()[0] == 1


def not_run(lane, why):
    lane.edit("tools/t.py", '": 1', '": 2')
    code, message = lane.gate()
    assert code == 0 and message.startswith("renamescope: the check did not run (") and why in message, message


@pytest.mark.parametrize("verb, text, code, why", [
    ("current", "", 1, "servbot current exited 1"),
    ("current", "", 0, "no task id"),
    ("current", "two words\n", 0, "no task id"),
    ("show", "", 2, "servbot show exited 2"),
    ("show", "{", 0, "no readable brief"),
    ("show", "[]", 0, "no readable brief"),
    ("show", '{"task": {}}', 0, "no readable brief"),
    ("show", '{"task": {"brief": null}}', 0, "no readable brief"),
])
def test_an_unknown_task_never_blocks(lane, verb, text, code, why):
    lane.answer(verb, text, code)
    not_run(lane, why)


def test_a_missing_brief_never_blocks(lane):
    lane.brief.unlink()
    not_run(lane, "no readable brief")


def test_a_brief_that_is_no_text_never_blocks(lane):
    lane.brief.write_bytes(b"\xff\xfe")
    not_run(lane, "no readable brief")


def test_a_scope_line_with_more_on_it_is_reported(lane):
    lane.brief.write_text("Scope: rename-only, and a tool\n")
    not_run(lane, "not `Scope: rename-only`")


def test_no_servbot_and_a_hanging_servbot_never_block(lane, monkeypatch):
    real = subprocess.run

    def run(error):
        def fake(argv, *a, **k):
            if argv[0] == "servbot":
                raise error
            return real(argv, *a, **k)
        return fake
    lane.edit("tools/t.py", '": 1', '": 2')
    for error, name in ((FileNotFoundError("servbot"), "FileNotFoundError"), (subprocess.TimeoutExpired("servbot", 20), "TimeoutExpired")):
        monkeypatch.setattr(subprocess, "run", run(error))
        code, message = lane.gate()
        assert code == 0 and "did not run" in message and name in message


# --- git ------------------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("child", ["diff", "cat-file"])
def test_a_failing_git_child_refuses_a_rename_only_task_and_no_other(lane, child, monkeypatch):
    real = gitrec.git

    def fake(cwd, *args, **kw):
        if args[0] == child:
            raise gitrec.GitRecordError(f"git {child} exited 128: x")
        return real(cwd, *args, **kw)
    monkeypatch.setattr(gitrec, "git", fake)
    lane.edit("tools/t.py", "first", "second")
    code, message = lane.gate()
    assert code == 1 and "GAP" in message and f"git {child} exited 128" in message
    lane.brief.write_text("another\n")
    assert lane.gate() == (0, None)


def test_a_merge_is_not_checked_and_an_unreadable_merge_state_refuses(lane, tmp_path):
    git(lane.tree, "checkout", "-q", "-b", "other")
    lane.edit("tools/t.py", '": 1', '": 2')
    git(lane.tree, "commit", "-qm", "other")
    git(lane.tree, "checkout", "-q", "lane")
    git(lane.tree, "merge", "-q", "--no-ff", "--no-commit", "other")
    assert lane.gate() == (0, None)
    empty = tmp_path / "norepo"
    empty.mkdir()
    code, message = rs.staged(empty)
    assert code == 1 and "GAP" in message


def test_the_hook_refuses_through_git_commit(lane):
    hooks = lane.tmp / "hooks"
    hooks.mkdir()
    (hooks / "pre-commit").write_text(f"#!/bin/sh\nexec {sys.executable} {ROOT}/tools/renamescope.py --staged\n")
    (hooks / "pre-commit").chmod(0o755)
    git(lane.tree, "config", "core.hooksPath", str(hooks))
    lane.edit("tools/t.py", '": 1', '": 2')
    r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "x"], cwd=lane.tree, capture_output=True, text=True)
    assert r.returncode == 1 and "move to a tools task" in r.stderr
    lane.edit("tools/t.py", '": 2', '": 1')
    lane.edit("tools/t.py", "first", "second")
    git(lane.tree, "commit", "-qm", "names")


def test_the_repository_hook_runs_the_check():
    assert 'tools/renamescope.py" --staged || exit 1' in (ROOT / ".githooks/pre-commit").read_text()
