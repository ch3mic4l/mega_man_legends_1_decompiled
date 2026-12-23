"""tools/mergeloss.py: lines a merge dropped, on throwaway repositories whose merge results are written tree by tree."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import mergeloss  # noqa: E402

ENV = {**os.environ, "GIT_CONFIG_GLOBAL": "/dev/null", "GIT_CONFIG_SYSTEM": "/dev/null",
       **{f"GIT_{who}_{k}": v for who in ("AUTHOR", "COMMITTER") for k, v in (("NAME", "t"), ("EMAIL", "t@example.invalid"))}}
BODY = "".join(f"line {i}\n" for i in range(12))
WHY = "the other side's version replaces it"


class Repo:
    def __init__(self, path):
        self.path = path
        self.git("init", "-q", "-b", "main", ".")

    def git(self, *args, data=None, **env):
        r = subprocess.run(["git", *args], cwd=self.path, input=data, capture_output=True, env={**ENV, **env})
        assert r.returncode == 0, r.stderr
        return r.stdout.decode().strip()

    def commit(self, files, *parents, msg="m"):
        """A commit of exactly FILES: {path: text, bytes, (mode, text) or (160000, sha)}."""
        rows = ""
        for path, what in files.items():
            mode, what = what if isinstance(what, tuple) else ("100644", what)
            data = what.encode() if isinstance(what, str) else what
            oid = what if mode == "160000" else self.git("hash-object", "-w", "--stdin", data=data)
            rows += f"{mode} {oid}\t{path}\n"
        index = str(self.path / "index.tmp")
        Path(index).unlink(missing_ok=True)
        self.git("update-index", "--add", "--index-info", data=rows.encode(), GIT_INDEX_FILE=index)
        tree = self.git("write-tree", GIT_INDEX_FILE=index)
        return self.git("commit-tree", tree, *(a for p in parents for a in ("-p", p)), data=msg.encode())


@pytest.fixture
def repo(tmp_path):
    return Repo(tmp_path)


def three(repo, base, one, two, result, msg="Merge"):
    """(base, parent 1, parent 2, merge) of the four file sets."""
    b = repo.commit(base)
    p1, p2 = repo.commit(one, b), repo.commit(two, b, msg="two")
    return b, p1, p2, repo.commit(result, p1, p2, msg=msg)


def run(repo, capsys, *args):
    code = mergeloss.main([*args, "--root", str(repo.path)])
    return code, capsys.readouterr().out


def merged(repo, capsys, base, one, two, result, msg="Merge"):
    b, _p1, _p2, m = three(repo, base, one, two, result, msg)
    return run(repo, capsys, "--range", f"{b}..{m}")


def edit(old, new, text=BODY):
    assert old in text
    return text.replace(old, new)


# --- lines -------------------------------------------------------------------------------------------------------------------

ONE = edit("line 5\n", "line 5\nmine a\nmine b\n")
TWO = edit("line 5\n", "line 5\nyours\n")


def test_one_side_taken_whole_is_a_finding_with_count_and_lines(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})
    assert code == 1 and "a.c: parent 1 added 2 line(s) the result does not have\n    mine a\n    mine b\n" in out
    assert "parent 2" not in out and "1 merge(s) read, 1 finding(s), 0 explained, 0 GAP(s)" in out


def test_the_other_side_is_read_too(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": ONE})
    assert code == 1 and "a.c: parent 2 added 1 line(s)" in out and "parent 1" not in out


def test_both_sides_kept_is_clean(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO},
                       {"a.c": edit("line 5\n", "line 5\nmine a\nmine b\nyours\n")})
    assert code == 0 and "1 merge(s) read, 0 finding(s)" in out


def test_a_loss_without_a_conflict_is_found(repo, capsys):
    one, two = edit("line 1\n", "line 1\nmine\n"), edit("line 10\n", "line 10\nyours\n")
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": one}, {"a.c": two}, {"a.c": two})
    assert code == 1 and "    mine\n" in out


def test_whitespace_and_moved_lines_are_no_loss(repo, capsys):
    result = "mine b\n" + edit("line 5\n", "line 5\n\t mine  a\nyours\n")
    assert merged(repo, capsys, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": result})[0] == 0


def test_a_line_moved_to_another_file_is_a_finding(repo, capsys):
    base = {"a.c": BODY, "b.c": "b\n"}
    code, out = merged(repo, capsys, base, {**base, "a.c": ONE}, {**base, "a.c": TWO}, {"a.c": TWO, "b.c": "b\nmine a\nmine b\n"})
    assert code == 1 and "a.c: parent 1 added 2 line(s)" in out


def test_a_same_line_that_another_file_always_had_hides_nothing(repo, capsys):
    base = {"a.c": BODY, "b.c": "mine a\nmine b\n"}
    code, out = merged(repo, capsys, base, {**base, "a.c": ONE}, {**base, "a.c": TWO}, {**base, "a.c": TWO})
    assert code == 1 and "added 2 line(s)" in out


def both_changed(repo, capsys, old, one, two, result):
    f = lambda new: {"a.c": edit("line 5\n", new)}  # noqa: E731
    return merged(repo, capsys, f(old), f(one), f(two), f(result))


def test_a_line_both_changed_with_one_side_taken_is_listed(repo, capsys):
    code, out = both_changed(repo, capsys, "count == 69\n", "count == 70\n", "count == 71\n", "count == 71\n")
    assert code == 1 and "parent 1 added 1 line(s)" in out and "    count == 70\n" in out and "parent 2" not in out


# the review's three cases first (m7-mergeguard20a r1), then every other form that is not the line itself
@pytest.mark.parametrize("old, one, two, result, lost", [
    ("k\n", "k\nenable_feature();\n", "k\nother();\n", "k\n/* enable_feature(); */\nother();\n", "enable_feature();"),
    ("k\n", "k\nif (a < b) enable_feature();\n", "k\nother();\n", "k\nif (a > b) enable_feature();\nother();\n", "if (a < b) enable_feature();"),
    ("k\n", "k\nset_limit(1);\n", "k\nother();\n", "k\nset_limit(0);\nother();\n", "set_limit(1);"),
    ("k\n", "k\nenable_feature();\n", "k\nother();\n", "k\nif (0) enable_feature();\nother();\n", "enable_feature();"),
    ("k\n", "k\nf(a, b);\n", "k\nother();\n", "k\nf(b, a);\nother();\n", "f(a, b);"),
    ("k\n", "k\nint c;\n", "k\nother();\n", "k\nintc;\nother();\n", "int c;"),
    ("assert n == 25\n", "assert n == 26\n", "assert n == 27\n", "assert n == 28\n", "assert n == 26"),
    ("# 66 = all objects\n", "# 67 = all objects + aim\n", "# 68 = all objects + input\n", "# 69 = all objects + aim + input\n", "# 67 = all objects + aim"),
    ("one two\n", "one two mine three four\n", "one two yours\n", "one two mine\nthree four yours\n", "one two mine three four"),
    ("k\n", "k\n}\n", "k\nyours\n", "k\nyours\n", "}"),
], ids=["into a comment", "sign", "number", "if (0)", "swapped", "blank", "count", "comment", "wrapped", "signs only"])
def test_another_form_of_the_line_is_a_finding(repo, capsys, old, one, two, result, lost):
    code, out = both_changed(repo, capsys, old, one, two, result)
    assert code == 1 and f"    {lost}\n" in out, out


@pytest.mark.parametrize("path, old, one, two, result", [
    ("a.py", '"a.c",\n', '"a.c", "m.c",\n', '"a.c", "y.c",\n', '"a.c", "m.c", "y.c",\n'),
    ("a.py", '"a.c",\n', '"a.c", "m.c",\n', '"a.c", "y.c",\n', '"a.c", "y.c", "m.c",\n'),
    ("a.py", '["a.c"],\n', '["m.c", "a.c"],\n', '["a.c", "y.c"],\n', '["m.c", "a.c", "y.c"],\n'),
    ("Makefile", "tests/a.py \\\n", "tests/a.py tests/m.py \\\n", "tests/a.py y.py \\\n", "tests/a.py tests/m.py  y.py \\\n"),
    ("a.md", "| `a.c` | b.h |\n", "| `a.c` | b.h | m.h |\n", "| `a.c` | b.h | y.h |\n", "| `a.c` | b.h | m.h | y.h |\n"),
    ("a.py", "from x import a, b\n", "from x import a, b, m\n", "from x import a, b, y\n", "from x import a, b, m, y\n"),
    ("a.py", '"a.c",\n', '"a.c", "m.c", "y.c",\n', '"a.c", "y.c",\n', '"a.c", "m.c", "y.c",\n'),       # one side's line has it all
], ids=["strings", "the other order", "brackets", "make", "table row", "import", "one holds the other"])
def test_a_plain_list_with_every_element_of_both_sides_is_kept(repo, capsys, path, old, one, two, result):
    f = lambda new: {path: edit("line 5\n", new)}  # noqa: E731
    b, _p1, _p2, m = three(repo, f(old), f(one), f(two), f(result))
    code, out = run(repo, capsys, "--range", f"{b}..{m}", "--table")
    assert code == 0 and " 1 | kept |" in out, out


ABC = ('"a.c", "b.c",\n', '"a.c", "b.c", "m.c",\n', '"a.c", "b.c", "y.c",\n')
@pytest.mark.parametrize("old, one, two, result", [
    (*ABC, '"a.c", "b.c", "y.c", "z.c",\n'),
    (*ABC, '"a.c", "m.c", "y.c",\n'),
    (*ABC, '"a.c", "b.c", "m.c", "y.c", "z.c",\n'),
    (*ABC, '"b.c", "a.c", "m.c", "y.c",\n'),
    (*ABC, '"a.c", "b.c", "m.c", "y.c", "y.c",\n'),
    (*ABC, '"a.c", "b.c", "m.c", "y.c"\n'),
    (*ABC, '# "a.c", "b.c", "m.c", "y.c",\n'),
    (*ABC, '"a.c", "b.c",\n"m.c", "y.c",\n'),
    (*ABC, '"a.c", "b.c", "m.c", "y.c",\n"a.c", "b.c", "y.c",\n'),
    ('"a.c", "x.c",\n', '"a.c", "m.c",\n', '"a.c", "x.c", "y.c",\n', '"a.c", "m.c", "x.c", "y.c",\n'),
    ('"a.c", "b.c",\n', '"b.c", "a.c",\n', '"a.c", "b.c", "y.c",\n', '"b.c", "a.c", "y.c",\n'),
    ('L = ["a.c"]\n', 'L = ["a.c", "m.c"]\n', 'L = ["a.c", "y.c"]\n', 'L = ["a.c", "m.c", "y.c"]\n'),
    ('f("a.c")\n', 'f("a.c", "m.c")\n', 'f("a.c", "y.c")\n', 'f("a.c", "m.c", "y.c")\n'),
    ("a, b\n", "a, b, m\n", "a, b, y\n", "a, b, m, y\n"),
    ("p.x p.y\n", "p.x p.y p.z\n", "p.x p.y p.w\n", "p.x p.y p.z p.w\n"),
    ("# a.c b.c\n", "# a.c b.c m.c\n", "# a.c b.c y.c\n", "# a.c b.c m.c y.c\n"),
], ids=["one missing", "a shared one missing", "one too many", "order", "twice", "its end", "comment", "wrapped", "a side's line too", "taken out",
        "moved", "assignment", "call", "arguments", "members", "comment line"])
def test_what_is_no_plain_list_or_not_all_of_it_is_a_finding(repo, capsys, old, one, two, result):
    code, out = both_changed(repo, capsys, old, one, two, result)
    assert code == 1 and f"    {one.strip()}\n" in out, out


def test_a_full_list_that_stood_elsewhere_keeps_nothing(repo, capsys):
    f = lambda new, end='"a.c", "m.c", "y.c",\n': {"a.c": edit("line 5\n", new) + end}  # noqa: E731
    code, out = merged(repo, capsys, f('"a.c",\n'), f('"a.c", "m.c",\n'), f('"a.c", "y.c",\n'), f('"a.c", "y.c",\n'))
    assert code == 1 and '    "a.c", "m.c",\n' in out
    # the other side added it elsewhere
    code, out = merged(repo, capsys, f('"a.c",\n', ""), f('"a.c", "m.c",\n', ""), f('"a.c", "y.c",\n'), f('"a.c", "y.c",\n'))
    assert code == 1 and '    "a.c", "m.c",\n' in out


@pytest.mark.parametrize("path, top, end", [("a.c", "/*\n", "*/\n"), ("a.py", '"""\n', '"""\n'), ("a.md", "<!--\n", "-->\n")])
def test_a_list_in_a_block_comment_is_no_list(repo, capsys, path, top, end):
    f = lambda new, a=top, b=end: {path: edit("line 5\n", a + new + b)}  # noqa: E731
    lists = "a.c b.c\n", "a.c b.c m.c\n", "a.c b.c y.c\n", "a.c b.c m.c y.c\n"
    code, out = merged(repo, capsys, *map(f, lists))
    assert code == 1 and "    a.c b.c m.c\n" in out and "    a.c b.c y.c\n" in out
    assert merged(repo, capsys, *(f(x, top + end, "") for x in lists))[0] == 0         # after a closed one it is a list


ROWS = "| a.c |\n", "| a.c | m.h |\n", "| a.c | y.h |\n", "| a.c | m.h | y.h |\n"
BLOCK = {"a.md": "<!--\n{}-->\n", "a.c": "/*\n{}*/\n", "a.py": 'T = """\n{}"""\n'}


def rows(repo, capsys, path, inside, block=None):
    """The visible list rows of the four versions (base, parent 1, parent 2, result), those of INSIDE put in a block."""
    block = block or BLOCK[path]
    return merged(repo, capsys, *({path: edit("line 5\n", block.format(row) if i in inside else row)} for i, row in enumerate(ROWS)))


@pytest.mark.parametrize("path", BLOCK)
@pytest.mark.parametrize("inside", [(0, 1, 2), (0,), (1,), (2,), (3,)], ids=["base and parents", "base", "parent 1", "parent 2", "result"])
def test_a_list_that_was_a_comment_in_any_version_is_no_list(repo, capsys, path, inside):
    code, out = rows(repo, capsys, path, inside)
    assert code == 1 and "    | a.c | m.h |\n" in out and "    | a.c | y.h |\n" in out, out


@pytest.mark.parametrize("path", BLOCK)
def test_the_same_list_visible_in_every_version_is_kept(repo, capsys, path):
    assert rows(repo, capsys, path, ())[0] == 0


@pytest.mark.parametrize("path, block", [
    ("a.py", '# """\nT = """\n{}"""\n'),
    ("a.py", "T = 'x \\\n{}'\n"),
    ("a.py", 'T = f"""\n{}"""\n'),
    ("a.py", "T = (\n{}"),
    ("a.c", "/*/\n{}*/\n"),
    ("a.c", "// x \\\n{}"),
    ("a.cpp", 'T = R"(\n{})";\n'),
    ("Makefile", "# x \\\n{}"),
    ("a.lua", "{}"),
], ids=["quotes in a comment", "a string run on", "f-string", "Python cut off", "a mark that only opens", "line comment run on", "raw string",
        "make comment run on", "a kind not known"])
def test_a_comment_state_that_is_hidden_or_cannot_be_told_counts_as_inside(repo, capsys, path, block):
    code, out = rows(repo, capsys, path, (0, 1, 2), block)
    assert code == 1 and "    | a.c | m.h |\n" in out and "    | a.c | y.h |\n" in out, out


SPLIT_OPENER = "/\\\n*\n{}*/\n"


@pytest.mark.parametrize("inside", [(0, 1, 2), (0,), (1,), (2,), (3,)], ids=["base and parents", "base", "parent 1", "parent 2", "result"])
def test_a_comment_opened_by_a_split_mark_is_no_list(repo, capsys, inside):
    code, out = rows(repo, capsys, "a.c", inside, SPLIT_OPENER)
    assert code == 1 and "    | a.c | m.h |\n" in out and "    | a.c | y.h |\n" in out, out


@pytest.mark.parametrize("path, block", [
    ("a.h", SPLIT_OPENER),
    ("a.cpp", SPLIT_OPENER),
    ("a.inc", SPLIT_OPENER),
    ("a.c", "/\\ \t\n*\n{}*/\n"),
    ("a.c", "/\\\r\n*\n{}*/\n"),
    ("a.c", "/\\\n/ x \\\n{}"),
    ("a.c", "{}/* x *\\\n/\n"),
], ids=[".h", ".cpp", ".inc", "blanks after the backslash", "CRLF", "a split line comment", "a split end, below the list"])
def test_a_split_comment_mark_anywhere_in_a_c_file_refuses_the_list(repo, capsys, path, block):
    code, out = rows(repo, capsys, path, (0, 1, 2, 3), block)
    assert code == 1 and "    | a.c | m.h |\n" in out and "    | a.c | y.h |\n" in out, out


@pytest.mark.parametrize("path, block", [
    ("a.c", "#define M(x) \\\n    f(x); /* y */ \\\n    g(x / 2, \\\n      3 * 4)\n{}"),
    ("a.c", "{}#define M(x) \\\n    f(x)\n"),
    ("a.c", "#define M(x, y) x / \\\n    y * \\\n    2\n{}"),
    ("a.c", "/\n*\n{}"),
    ("a.md", "a/\\\nb\n{}"),
], ids=["macro above", "macro below", "a blank before the backslash", "no backslash", "no C file"])
def test_an_ordinary_macro_keeps_the_list(repo, capsys, path, block):
    code, out = rows(repo, capsys, path, (0, 1, 2, 3), block)
    assert code == 0, out


def test_an_import_list_counts_in_python_only(repo, capsys):
    code, out = both_changed(repo, capsys, "import a\n", "import a, m\n", "import a, y\n", "import a, m, y\n")
    assert code == 1 and "    import a, m\n" in out


def test_a_list_only_one_side_changed_is_no_merged_list(repo, capsys):
    code, out = both_changed(repo, capsys, '"a.c",\n', '"a.c", "m.c",\n', '"a.c",\nyours\n', '"a.c", "m.c", "z.c",\nyours\n')
    assert code == 1 and '    "a.c", "m.c",\n' in out


# --- notes: the line is there, and a reader decides ---------------------------------------------------------------------------

FUNCS = "int one(int a)\n{\nx1;\nx2;\nx3;\n}\nint two(int b)\n{\ny1;\ny2;\ny3;\n}\n"
PYFUNCS = "def one(a):\n    x1\n    x2\n    x3\n\ndef two(b):\n    y1\n    y2\n    y3\n"
HEADS = "# one\nx1\nx2\nx3\n# two\ny1\ny2\ny3\n"


@pytest.mark.parametrize("path, text, end", [("a.c", FUNCS, ";"), ("a.py", PYFUNCS, ""), ("a.md", HEADS, "")])
def test_a_line_kept_in_another_function_is_a_note(repo, capsys, path, text, end):
    put = lambda after, new="enable": text.replace(f"{after}{end}\n", f"{after}{end}\n    {new}{end}\n")  # noqa: E731
    one, two = put("x2"), put("y2", "other")
    args = ({path: text}, {path: one}, {path: two})
    code, out = merged(repo, capsys, *args, {path: two.replace(f"y1{end}\n", f"y1{end}\n    enable{end}\n")})
    assert code == 0 and "parent 1 put 1 line(s) in another place" in out and f"    enable{end}\n" in out
    code, out = merged(repo, capsys, *args, {path: two.replace(f"x1{end}\n", f"x1{end}\n    enable{end}\n")})     # moved inside its function
    assert code == 0 and "another place" not in out


def test_the_lines_the_resolution_wrote_are_a_note(repo, capsys):
    """Rule (a) holds for a line inside a new `if (0)` or comment: what was put around it is shown."""
    for around in ("if (0)\n%s", "#if 0\n%s#endif\n", "/*\n%s*/\n"):
        code, out = both_changed(repo, capsys, "k\n", "k\nenable();\n", "k\nother();\n", "k\n" + around % "enable();\n" + "other();\n")
        first = around.split("\n")[0]
        assert code == 0 and "note: " in out and "line(s) of its own\n" in out and f"    {first}\n" in out, out
    code, out = both_changed(repo, capsys, "k\n", "k\nenable();\n", "k\nother();\n", "k\nenable();\nother();\n")
    assert code == 0 and "note" not in out


def test_a_line_a_parent_took_out_that_is_back_is_a_note(repo, capsys):
    code, out = both_changed(repo, capsys, "k\nold\n", "k\n", "k\nold\nyours\n", "k\nold\nyours\n")
    assert code == 0 and "parent 1 took out 1 line(s) the result has again\n    old\n" in out
    assert "note" not in both_changed(repo, capsys, "k\nold\n", "k\n", "k\nold\nyours\n", "k\nyours\n")[1]


def test_a_line_both_parents_have_that_is_gone_is_a_note(repo, capsys):
    result = edit("line 7\n", "", edit("line 5\n", "line 5\nmine a\nmine b\nyours\n"))
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": result})
    assert code == 0 and "the resolution took out 1 line(s) both parents have\n    line 7\n" in out
    base = {"a.c": BODY, "b.c": "b\n"}                           # and a whole file no parent touched
    code, out = merged(repo, capsys, base, {**base, "a.c": ONE}, base, {"a.c": ONE})
    assert code == 0 and "b.c: both parents have the file, the result does not" in out


def test_order_and_indentation_are_not_judged(repo, capsys):
    """Known limits (the docstring's "Not seen"): rule (a) counts lines and leaves blanks aside."""
    code, out = both_changed(repo, capsys, "init();\nstart();\n", "start();\ninit();\n", "init();\nstart();\nyours\n", "init();\nstart();\nyours\n")
    assert code == 0 and "note" not in out
    f = lambda new: {"a.py": edit("line 5\n", new)}  # noqa: E731
    code, out = merged(repo, capsys, f("k\n"), f("k\nenable()\n"), f("k\nif x:\n    y()\n"), f("k\nif x:\n    y()\n    enable()\n"))
    assert code == 0 and "note" not in out


def test_a_line_both_sides_added(repo, capsys):
    base = {"a.c": BODY}
    top, end = edit("line 1\n", "line 1\nsame\n"), edit("line 10\n", "line 10\nsame\n")
    # at the same place: git's own merge has it once
    assert merged(repo, capsys, base, {"a.c": top}, {"a.c": top.replace("line 9\n", "yours\n")}, {"a.c": edit("line 9\n", "yours\n", top) + "x\n"})[0] == 0
    # at two places: git's own merge has both, and one copy is one too few
    code, out = merged(repo, capsys, base, {"a.c": top}, {"a.c": end}, {"a.c": top})
    assert code == 1 and "a.c: both parents added 1 line(s) the result does not have\n    same\n" in out and "1 finding(s)" in out
    assert merged(repo, capsys, base, {"a.c": top}, {"a.c": end}, {"a.c": edit("line 10\n", "line 10\nsame\n", top)})[0] == 0
    # both copies gone: each is told once
    code, out = merged(repo, capsys, base, {"a.c": top}, {"a.c": end}, base)
    assert code == 1 and "3 finding(s)" in out
    # within one conflict once is enough, and it is said
    code, out = both_changed(repo, capsys, "k\n", "k\nmine\nsame\n", "k\nyours\nsame\n", "k\nmine\nyours\nsame\n")
    assert code == 0 and "note: " in out and "both parents added within one conflict" in out and "    same\n" in out
    assert "note" not in both_changed(repo, capsys, "k\n", "k\nmine\nsame\n", "k\nyours\nsame\n", "k\nmine\nsame\nyours\nsame\n")[1]


@pytest.mark.parametrize("line", ["=======", "||||||| x", "<<<<<<< {one}", ">>>>>>> {two}"])
def test_conflict_marks_that_cannot_be_told_are_a_finding(repo, capsys, line):
    base = repo.commit({"a.c": BODY})
    p1 = repo.commit({"a.c": ONE}, base)
    p2 = repo.commit({"a.c": TWO}, base, msg="two")
    marks = [f"<<<<<<< {p1}", "mine", "||||||| b", "old", "=======", "yours", f">>>>>>> {p2}"]
    good = mergeloss.Conflicts(text_file(marks), p1, p2)
    assert good.parts == [([b"mine"], [b"old"], [b"yours"])] and good.least == {b"mine": 1, b"yours": 1}
    assert mergeloss.Conflicts(text_file(marks[:-1]), p1, p2).least is None                        # no end
    assert mergeloss.Conflicts(text_file(marks[:5] + [line.format(one=p1, two=p2)] + marks[5:]), p1, p2).least is None or line.startswith(">")
    assert mergeloss.Conflicts(text_file(marks[:2] + [line.format(one=p1, two=p2)] + marks[2:]), p1, p2).least is None or line == "======="


def text_file(lines):
    f = mergeloss.File(None, None)
    f.rows = [(x.encode(), x.encode()) for x in lines]
    return f


def test_a_mark_like_line_in_a_real_conflict_is_a_finding_a_reason_closes(repo, capsys):
    f = lambda new: {"a.md": edit("line 5\n", new)}  # noqa: E731
    args = (f("k\n"), f("mine\n"), f("yours\n=======\n"), f("mine\nyours\n=======\n"))
    code, out = merged(repo, capsys, *args)
    assert code == 1 and "conflict marks cannot be told" in out
    assert merged(repo, capsys, *args, msg="Merge\n\nMerge-dropped: a.md: read by hand, nothing lost")[0] == 0


def test_copies_are_counted(repo, capsys):
    base, one, two = BODY + "end x\n", BODY + "end x\nend x\nend x\n", edit("line 11\n", "yours\n") + "end x\n"
    code, out = merged(repo, capsys, {"a.c": base}, {"a.c": one}, {"a.c": two}, {"a.c": two + "end x\n"})
    assert code == 1 and "added 1 line(s)" in out


def test_a_base_copy_the_other_side_took_out_is_not_asked_for(repo, capsys):
    base = {"a.c": "end x\n" + BODY}
    b, _p1, _p2, m = three(repo, base, {"a.c": "end x\n" + BODY + "end x\n"}, {"a.c": edit("line 11\n", "yours\n")},
                           {"a.c": edit("line 11\n", "yours\n") + "end x\n"})
    code, out = run(repo, capsys, "--range", f"{b}..{m}", "--table")
    assert code == 0 and "| a.c | parent 1" not in out


def test_a_line_the_other_side_had_and_replaced_is_a_finding_with_a_hint(repo, capsys):
    b = repo.commit({"a.c": BODY})
    mine = repo.commit({"a.c": ONE}, b)
    first = repo.commit({"a.c": ONE}, b, msg="the same change, landed by another commit")
    later = repo.commit({"a.c": TWO}, first)
    m = repo.commit({"a.c": TWO}, mine, later)
    code, out = run(repo, capsys, "--range", f"{b}..{m}", "--table")
    assert code == 1 and "| a.c | parent 1 | 2 | 0 | 2 | 0 | LOST |" in out
    assert "(2 of its lost lines the other parent's own commits had and took out again)" in out


def test_a_diff_header_supersedes_nothing(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": edit("line 5\n", "-- a/a.c\n")}, {"a.c": edit("line 5\n", "yours\n")},
                       {"a.c": edit("line 5\n", "yours\n")})
    assert code == 1 and "    -- a/a.c\n" in out and "took out again" not in out


def test_the_claims_table_is_left_out(repo, capsys):
    p = "docs/claims.md"
    assert merged(repo, capsys, {p: BODY}, {p: ONE}, {p: TWO}, {p: TWO})[0] == 0


# --- files -------------------------------------------------------------------------------------------------------------------

def test_a_new_file_the_result_lacks(repo, capsys):
    base = {"a.c": BODY}
    code, out = merged(repo, capsys, base, {**base, "new.c": "int x;\n"}, base, base)
    assert code == 1 and "new.c: parent 1 added 1 line(s)" in out


@pytest.mark.parametrize("data", ["", b"\0\1"], ids=["empty", "binary"])
def test_a_new_empty_or_binary_file_the_result_lacks(repo, capsys, data):
    base = {"a.c": BODY}
    code, out = merged(repo, capsys, base, {**base, "new.c": data}, base, base)
    assert code == 1 and "new.c: parent 1 added or changed the file, the result does not have it" in out


def test_a_changed_file_the_other_side_deleted(repo, capsys):
    base, kept = {"a.c": BODY, "k": "k\n"}, {"k": "k\n"}
    code, out = merged(repo, capsys, base, {**base, "a.c": ONE}, kept, kept)
    assert code == 1 and "a.c: parent 1 added 2 line(s)" in out
    # the other way: the deletion did not happen, and git leaves the changed file in its own result, so no tree differs
    code, out = merged(repo, capsys, base, {**base, "a.c": ONE}, kept, {**base, "a.c": ONE})
    assert code == 1 and "a.c: parent 2 deleted the file, the result has it" in out


@pytest.mark.parametrize("mine", [edit("line 3\n", ""), ("100755", BODY)], ids=["a line taken out", "mode"])
def test_a_file_changed_without_a_new_line_the_result_lacks(repo, capsys, mine):
    base = {"a.c": BODY, "k": "k\n"}
    code, out = merged(repo, capsys, base, {**base, "a.c": mine}, {**base, "k": "new\n"}, {"k": "new\n"})
    assert code == 1 and "a.c: parent 1 added or changed the file, the result does not have it" in out


def test_a_deletion_undone_without_a_conflict(repo, capsys):
    base = {"a.c": BODY, "k": "k\n"}
    code, out = merged(repo, capsys, base, {"k": "k\n"}, {**base, "k": "k2\n"}, {**base, "k": "k2\n"})
    assert code == 1 and "a.c: parent 1 deleted the file, the result has it" in out


LONG = "".join(f"a long line number {i}\n" for i in range(60))


def test_renames(repo, capsys):
    more = LONG + "mine 1\n"
    # one side renames, the other adds: the result under the new name must hold the line
    args = ({"old.c": LONG}, {"new.c": LONG}, {"old.c": more})
    assert merged(repo, capsys, *args, {"new.c": more})[0] == 0
    code, out = merged(repo, capsys, *args, {"new.c": LONG})
    assert code == 1 and "new.c: parent 2 added 1 line(s)" in out and "parent 1" not in out
    # the side that renames also adds, and the result keeps the old name without the line
    code, out = merged(repo, capsys, {"old.c": LONG}, {"new.c": more}, {"old.c": LONG}, {"old.c": LONG})
    assert code == 1 and "    mine 1\n" in out


def test_a_lost_rename(repo, capsys):
    base, two = {"old.c": LONG, "k": "k\n"}, {"old.c": LONG, "k": "new\n"}
    want = "old.c: parent 1 renamed the file to new.c, the result has the old name"
    for result in (two, {**two, "new.c": LONG}):                # the old name alone, or both
        code, out = merged(repo, capsys, base, {"new.c": LONG, "k": "k\n"}, two, result)
        assert code == 1 and want in out
    assert merged(repo, capsys, base, {"new.c": LONG, "k": "k\n"}, two, {"new.c": LONG, "k": "new\n"})[0] == 0


def test_a_file_the_resolution_renamed_is_read_under_its_new_name(repo, capsys):
    one, two = LONG + "mine 1\n", "yours 1\n" + LONG
    args = ({"a.c": LONG}, {"a.c": one}, {"a.c": two})
    assert merged(repo, capsys, *args, {"c.c": "yours 1\n" + one})[0] == 0
    code, out = merged(repo, capsys, *args, {"c.c": two})
    assert code == 1 and "    mine 1\n" in out and "yours 1" not in out.split("parent 1 added")[1]


def test_renames_do_not_depend_on_the_configuration(repo, capsys):
    repo.git("config", "merge.renames", "false")
    more = LONG + "mine 1\n"
    args = ({"old.c": LONG}, {"new.c": LONG}, {"old.c": more})
    assert merged(repo, capsys, *args, {"new.c": more})[0] == 0
    code, out = merged(repo, capsys, *args, {"new.c": LONG})
    assert code == 1 and "new.c: parent 2 added 1 line(s)" in out and "1 finding(s)" in out


def test_a_binary_file_both_changed(repo, capsys):
    code, out = merged(repo, capsys, {"p": b"\0a"}, {"p": b"\0b"}, {"p": b"\0c"}, {"p": b"\0b"})
    assert code == 1 and "p: parent 2 changed a binary file, the result has another version" in out and "parent 1" not in out


def test_a_submodule_both_moved(repo, capsys):
    a, b, c = ("160000", "a" * 40), ("160000", "b" * 40), ("160000", "c" * 40)
    code, out = merged(repo, capsys, {"sub": a}, {"sub": b}, {"sub": c}, {"sub": c})
    assert code == 1 and "sub: parent 1 changed the submodule, the result has another version" in out


def test_a_file_mode_dropped(repo, capsys):
    base = {"run.sh": BODY, "k": "k\n"}
    code, out = merged(repo, capsys, base, {**base, "run.sh": ("100755", BODY)}, {**base, "k": "k2\n"}, {**base, "k": "k2\n"})
    assert code == 1 and "run.sh: parent 1 set mode 100755, the result has 100644" in out


def test_the_mode_of_a_new_file_dropped(repo, capsys):
    base = {"k": "k\n"}
    code, out = merged(repo, capsys, base, {**base, "run.sh": ("100755", BODY)}, {"k": "k2\n"}, {"k": "k2\n", "run.sh": BODY})
    assert code == 1 and "run.sh: parent 1 set mode 100755, the result has 100644" in out


def test_paths_with_pattern_signs_and_letters_outside_ascii(repo, capsys):
    p = "docs/[a]* é.md"
    code, out = merged(repo, capsys, {p: BODY}, {p: ONE}, {p: TWO}, {p: TWO})
    assert code == 1 and f"{p}: parent 1 added 2 line(s)" in out


# --- which merges, and the merges that cannot be read ------------------------------------------------------------------------

def test_an_octopus_merge_is_a_gap(repo, capsys):
    b = repo.commit({"a": "a\n"})
    m = repo.commit({"a": "a\n"}, *(repo.commit({"a": "a\n"}, b, msg=str(i)) for i in range(3)))
    code, out = run(repo, capsys, "--range", f"{b}..{m}")
    assert code == 3 and "GAP" in out and "3 parents" in out and "1 GAP(s)" in out


def test_no_common_commit_is_a_gap(repo, capsys):
    b, other = repo.commit({"a": "a\n"}), repo.commit({"b": "b\n"}, msg="another root")
    code, out = run(repo, capsys, "--range", f"{b}..{repo.commit({'a': 'a', 'b': 'b'}, b, other)}")
    assert code == 3 and "no common commit" in out


def criss_cross(repo, result):
    root = repo.commit({"a.c": BODY})
    x, y = repo.commit({"a.c": edit("line 1\n", "ex\n")}, root), repo.commit({"a.c": edit("line 9\n", "why\n")}, root)
    both = edit("line 9\n", "why\n", edit("line 1\n", "ex\n"))
    m1, m2 = repo.commit({"a.c": both}, x, y), repo.commit({"a.c": both}, y, x, msg="the other way round")
    p1 = repo.commit({"a.c": edit("line 5\n", "line 5\nmine\n", both)}, m1)
    p2 = repo.commit({"a.c": edit("line 5\n", "line 5\nyours\n", both)}, m2)
    return root, repo.commit({"a.c": edit("line 5\n", f"line 5\n{result}", both)}, p1, p2)


def test_a_criss_cross_merge_is_read_against_every_base(repo, capsys):
    root, m = criss_cross(repo, "yours\n")
    code, out = run(repo, capsys, "--range", f"{root}..{m}")
    assert code == 1 and "3 merge(s) read, 1 finding(s)" in out and "    mine\n" in out
    # each base lacks a line the other one has: what the base that asks for most says counts, whichever comes last
    p1, p2 = repo.git("rev-parse", f"{m}^1", f"{m}^2").split()
    code, out = run(repo, capsys, "--range", f"{root}..{repo.commit({'a.c': BODY}, p1, p2)}")
    assert code == 1 and "    ex\n" in out and "    why\n" in out
    root, m = criss_cross(repo, "mine\nyours\n")
    assert run(repo, capsys, "--range", f"{root}..{m}")[0] == 0


def test_merges_the_base_holds_are_not_read(repo, capsys):
    _b, _p1, _p2, m = three(repo, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})
    tip = repo.commit({"a.c": TWO, "b": "b\n"}, m)
    code, out = run(repo, capsys, "--range", f"{m}..{tip}")
    assert code == 0 and "0 merge(s) read" in out


def test_merges_of_the_integration_side_are_counted_not_read(repo, capsys):
    b, _p1, _p2, bad = three(repo, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})
    lane = repo.commit({"a.c": BODY, "l": "l\n"}, b)
    tip = repo.commit({"a.c": TWO, "l": "l\n"}, lane, bad)
    assert run(repo, capsys, "--range", f"{b}..{tip}")[0] == 1
    code, out = run(repo, capsys, "--range", f"{b}..{tip}", "--integration", bad)
    assert code == 0 and f"1 merge(s) came in with the integration branch at {bad[:10]}: not read here" in out and "1 merge(s) read" in out
    # a commit the tip does not hold is no integration side
    assert run(repo, capsys, "--range", f"{b}..{lane}", "--integration", bad)[0] == 3


def test_one_commit(repo, capsys):
    _b, p1, _p2, m = three(repo, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})
    assert run(repo, capsys, "--commit", m)[0] == 1
    code, out = run(repo, capsys, "--commit", p1)
    assert code == 0 and "0 merge(s) read" in out


@pytest.mark.parametrize("bad", ["A..", "..B", "A", "A...B", "A..B..C"])
def test_a_range_in_another_form_is_a_usage_error(repo, bad):
    with pytest.raises(SystemExit) as e:
        mergeloss.main(["--range", bad, "--root", str(repo.path)])
    assert e.value.code == 2


def test_ends_that_cannot_be_read_are_gaps(repo, capsys):
    b, p1, p2, m = three(repo, {"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})
    assert run(repo, capsys, "--range", f"{b}..nothere")[0] == 3
    assert run(repo, capsys, "--commit", "f" * 40)[0] == 3
    assert run(repo, capsys, "--range", f"{p1}..{p2}")[0] == 3              # not an ancestor
    assert run(repo, capsys, "--range", f"{b}..{m}", "--integration", "nothere")[0] == 3


# --- reasons -----------------------------------------------------------------------------------------------------------------

LOST = ({"a.c": BODY}, {"a.c": ONE}, {"a.c": TWO}, {"a.c": TWO})


def test_a_reason_in_the_merge_s_own_message(repo, capsys):
    code, out = merged(repo, capsys, *LOST, msg=f"Merge x\n\nMerge-dropped: a.c: {WHY}\n")
    assert code == 0 and "0 finding(s), 1 explained" in out
    assert "a.c closed 2 line(s) or file change(s): " + WHY in out


def test_a_reason_covers_its_own_file_only(repo, capsys):
    base, one, two, result = ({**f, "b.c": f["a.c"]} for f in LOST)
    code, out = merged(repo, capsys, base, one, two, result, msg=f"Merge\n\nMerge-dropped: a.c: {WHY}")
    assert code == 1 and "b.c: parent 1" in out and "a.c: parent 1" not in out


def test_a_reason_in_a_later_commit_names_the_merge(repo, capsys):
    b, _p1, _p2, m = three(repo, *LOST)
    tip = repo.commit({"a.c": TWO}, m, msg=f"why\n\nMerge-dropped: {m[:12]} a.c: {WHY}")
    assert run(repo, capsys, "--range", f"{b}..{tip}")[0] == 0
    # the merge is in the range's base already: the reason is still checked against it
    assert run(repo, capsys, "--range", f"{m}..{tip}")[0] == 0
    wrong = repo.commit({"a.c": TWO}, m, msg=f"why\n\nMerge-dropped: {m[:12]} b.c: {WHY}")
    code, out = run(repo, capsys, "--range", f"{m}..{wrong}")
    assert code == 1 and "reason for b.c" in out and "lost nothing there" in out and "1 finding(s)" in out     # its own losses: the base's


def test_a_reason_for_a_file_without_a_loss_is_a_finding(repo, capsys):
    both = {"a.c": edit("line 5\n", "line 5\nmine a\nmine b\nyours\n")}
    code, out = merged(repo, capsys, *LOST[:3], both, msg=f"Merge\n\nMerge-dropped: a.c: {WHY}")
    assert code == 1 and "lost nothing there" in out


def test_a_reason_with_a_pattern_closes_its_lines_only(repo, capsys):
    code, out = merged(repo, capsys, *LOST, msg=f"Merge\n\nMerge-dropped: a.c /mine a/: {WHY}")
    assert code == 1 and "a.c: parent 1 added 1 line(s) the result does not have\n    mine b\n" in out and "a.c /mine a/ closed 1 line(s)" in out
    code, out = merged(repo, capsys, *LOST, msg=f"Merge\n\nMerge-dropped: a.c: {WHY}\nMerge-dropped: a.c /e a$/: {WHY}")
    assert code == 0 and "a.c /e a$/ closed 1 line(s)" in out and "a.c closed 1 line(s)" in out       # the pattern first
    code, out = merged(repo, capsys, *LOST, msg=f"Merge\n\nMerge-dropped: a.c /mine/: {WHY}\nMerge-dropped: a.c /yours/: {WHY}")
    assert code == 1 and "reason for a.c /yours/: it closes nothing" in out and "1 finding(s)" in out
    code, out = merged(repo, capsys, *LOST, msg=f"Merge\n\nMerge-dropped: a.c /mine/: {WHY}\nMerge-dropped: a.c: {WHY}")
    assert code == 1 and "reason for a.c: it closes nothing" in out


def test_a_pattern_closes_no_file_change(repo, capsys):
    args = ({"p": b"\0a"}, {"p": b"\0b"}, {"p": b"\0c"}, {"p": b"\0b"})
    assert merged(repo, capsys, *args, msg=f"Merge\n\nMerge-dropped: p /./: {WHY}")[0] == 1
    assert merged(repo, capsys, *args, msg=f"Merge\n\nMerge-dropped: p: {WHY}")[0] == 0


def test_the_lines_not_shown_are_counted(repo, capsys):
    b, _p1, _p2, m = three(repo, {"a.c": BODY}, {"a.c": BODY + "".join(f"m{i}\n" for i in range(6))}, {"a.c": TWO}, {"a.c": TWO})
    out = run(repo, capsys, "--range", f"{b}..{m}")[1]
    assert "    m3\n    ... and 2 more (--table prints them)\n" in out and "m4" not in out
    assert "    m5\n" in run(repo, capsys, "--range", f"{b}..{m}", "--table")[1]


@pytest.mark.parametrize("line", ["Merge-dropped: a.c", "Merge-dropped: a.c /(/: " + WHY, "Merge-dropped: a.c:", "Merge-dropped: a.c: ok", "merge-dropped: a.c: " + WHY,
                                  "Merge-dropped a.c: " + WHY, "Merge-dropped:a.c: " + WHY, "Merge-dropped: : " + WHY])
def test_a_reason_in_another_form_is_a_finding(repo, capsys, line):
    code, out = merged(repo, capsys, *LOST, msg=f"Merge\n\n{line}")
    assert code == 1 and "unreadable reason" in out and "a.c: parent 1 added" in out


def test_a_reason_that_names_no_earlier_merge_is_a_finding(repo, capsys):
    b, p1, _p2, m = three(repo, *LOST)
    for name, text in ((None, "this commit is no merge"), ("abcdef1234", "is no commit before it"), (p1, "lost nothing there")):
        tip = repo.commit({"a.c": TWO}, m, msg=f"why\n\nMerge-dropped: {name + ' ' if name else ''}a.c: {WHY}")
        code, out = run(repo, capsys, "--range", f"{b}..{tip}")
        assert code == 1 and text in out, out
    # a merge that exists but not before the commit that names it
    early = repo.commit({"a.c": BODY}, b, msg=f"why\n\nMerge-dropped: {m} a.c: {WHY}")
    code, out = run(repo, capsys, "--range", f"{b}..{early}")
    assert code == 1 and "is no commit before it" in out


# --- git children that fail ---------------------------------------------------------------------------------------------------

CHILDREN = ["rev-parse", "log", "merge-base", "merge-tree", "diff-tree", "ls-tree", "cat-file"]


@pytest.mark.parametrize("how", ["status", "signal", "timeout", "missing"])
@pytest.mark.parametrize("child", CHILDREN)
def test_a_failed_git_child_is_a_gap(repo, capsys, monkeypatch, child, how):
    b, _p1, _p2, m = three(repo, *LOST)
    real = subprocess.run

    def broken(cmd, *a, **k):
        if cmd[0] == "git" and child in cmd:
            if how == "timeout":
                raise subprocess.TimeoutExpired(cmd, 1)
            if how == "missing":
                raise FileNotFoundError("git")
            return subprocess.CompletedProcess(cmd, 128 if how == "status" else -9, b"", b"fatal: x")
        return real(cmd, *a, **k)
    monkeypatch.setattr(subprocess, "run", broken)
    code, out = run(repo, capsys, "--range", f"{b}..{m}")
    assert code == 3 and "GAP" in out


def test_the_history_read_for_superseded_lines_failing_is_a_gap(repo, capsys, monkeypatch):
    b, _p1, _p2, m = three(repo, *LOST)
    real = subprocess.run
    monkeypatch.setattr(subprocess, "run", lambda cmd, *a, **k: subprocess.CompletedProcess(cmd, 128, b"", b"") if "-U0" in cmd
                        else real(cmd, *a, **k))
    assert run(repo, capsys, "--range", f"{b}..{m}")[0] == 3


@pytest.mark.parametrize("child, text", [("merge-tree", b"tree"), ("merge-tree", b"no id\0"), ("merge-tree", b""), ("diff-tree", b"M\0a.c"),
                                         ("ls-tree", b"100644 blob"), ("log", b"x\0y\0z\0"), ("rev-parse", b"abc\n")])
def test_output_in_another_form_is_a_gap(repo, capsys, monkeypatch, child, text):
    b, _p1, _p2, m = three(repo, *LOST)
    real = subprocess.run
    monkeypatch.setattr(subprocess, "run", lambda cmd, *a, **k: subprocess.CompletedProcess(cmd, 0, text, b"") if child in cmd
                        else real(cmd, *a, **k))
    assert run(repo, capsys, "--range", f"{b}..{m}")[0] == 3


@pytest.mark.parametrize("cut", [lambda out: out[:-1], lambda out: out[:12] + out[out.index(b"\0"):]], ids=["no end", "short id"])
def test_a_tree_id_or_an_ending_in_another_form_is_a_gap(repo, capsys, monkeypatch, cut):
    b, _p1, _p2, m = three(repo, *LOST)
    real = subprocess.run

    def changed(cmd, *a, **k):
        r = real(cmd, *a, **k)
        return subprocess.CompletedProcess(cmd, r.returncode, cut(r.stdout), r.stderr) if "merge-tree" in cmd else r
    monkeypatch.setattr(subprocess, "run", changed)
    assert run(repo, capsys, "--range", f"{b}..{m}")[0] == 3
