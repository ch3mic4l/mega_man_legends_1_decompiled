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


def test_a_line_moved_to_another_file_by_the_resolution_is_no_loss(repo, capsys):
    base = {"a.c": BODY, "b.c": "b\n"}
    args = (base, {**base, "a.c": ONE}, {**base, "a.c": TWO})
    assert merged(repo, capsys, *args, {"a.c": TWO, "b.c": "b\nmine a\nmine b\n"})[0] == 0
    code, out = merged(repo, capsys, *args, {"a.c": TWO, "b.c": "b\nmine a\n"})
    assert code == 1 and "added 1 line(s)" in out and "    mine b\n" in out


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
    # also when the other side's own line happens to hold every word of it
    code, out = both_changed(repo, capsys, "L = [a, b]\n", "L = [a, b, c]\n", "L = [a, b, d, c]\n", "L = [a, b, d, c]\n")
    assert code == 1 and "    L = [a, b, c]\n" in out


@pytest.mark.parametrize("old, one, two, result", [
    ("L = [a, b]\n", "L = [a, b, c]\n", "L = [a, b, d]\n", "L = [a, b, c, d]\n"),
    ("L = [a, b, x]\n", "L = [a, b]\n", "L = [a, b, x, d]\n", "L = [a, b, d]\n"),                     # one side took a word out
    ("one two three four\n", "one two mine three four\n", "one two three four yours\n", "one two mine\nthree four yours\n"),  # wrapped anew
    ("assert n == 25  # x\n", "assert n == 26  # x\n", "assert n == 27  # x\n", "assert n == 28  # x\n"),       # a count made again
    ('"id.c",\n', '"id.c", "a/draw.c", "b/over.c",\n"b/font.c",\n', '"id.c", "f/scale.c",\n', '"id.c", "f/scale.c",\n"a/draw.c", "b/over.c", "b/font.c",\n'),
    ("int a;\n", "int a;\ndraw(v, r, o);\n", "int a;\nyours\n", "int a;\nif (k == 0) draw(v, r, o);  /* the other presenter has no such layer yet */\nyours\n"),
    ("# 66 = all the objects of the plan\n", "# 67 = all the objects of the plan + aim\n", "# 68 = all the objects of the plan + input\n",
     "# 69 = all the objects of the plan + aim + input\n"),
    ("* 1. a slot of the table sets the features up\n", "* 1. a slot of the option table sets the features up first\n", "yours\n",
     "* 1. a slot of the option table sets the features up\nyours\n"),    # a word less: the comment rule alone accepts it
], ids=["list", "taken out", "wrapped", "count", "list wrapped anew", "in a longer line", "comment and count", "comment"])
def test_a_line_the_resolution_combined_is_only_counted(repo, capsys, old, one, two, result):
    code, out = both_changed(repo, capsys, old, one, two, result)
    assert code == 0 and "0 finding(s)" in out, out


@pytest.mark.parametrize("old, one, two, result, lost", [
    ("L = [a, b]\n", "L = [a, b, c]\n", "L = [a, b, d]\n", "L = [a, b, d, e]\n", "L = [a, b, c]"),        # a new line without the word
    ("L = [a, b, x]\n", "L = [a, b]\n", "L = [a, b, x, d]\n", "L = [a, b, x, d, e]\n", "L = [a, b]"),     # the word one side took out is back
    ("if (a < b)\n", "if (a > b)\n", "if (a < b + 1)\n", "if (a < b + 2)\n", "if (a > b)"),              # a sign
    ("f(a, b)\n", "f(b, a)\n", "f(a, b, c)\n", "f(a, b, c, d)\n", "f(b, a)"),                            # the order alone
    ("k = 0x80\n", "k = 0x81\n", "k = 0x82\n", "k = 0x83\n", "k = 0x81"),                                # an address is no count
    ("line 5\n", "line 5\nint c;\n", "line 5\nint d;\n", "line 5\nint e; /* a long comment that has c in it */\n", "int c;"),
    ("line 5\n", "line 5\nset(c);\n", "line 5\nyours\n", "line 5\nyours\nset(\n" + "".join(f"d{i},\n" for i in range(12)) + "c);\n", "set(c);"),    # its words far apart
    ("line 5\n", "line 5\nset(c);\nset(c, c);\n", "line 5\nyours\n", "line 5\nset(c, d);\nyours\n", "set(c, c);"),    # one copy for two lines
    ("line 5\n", "line 5\nset(c);\n", "line 5\nset(d);\n", "line 5\nset(d, 5);\nuse(c, 6, 7, 8);\n", "set(c);"),    # the other side's own word
    ("set(a, x);\n", "set(a, c);\n", "set(a, x);\nyours\n", "set(a,\nc, x);\nyours\n", "set(a, c);"),    # wrapped anew, the word taken out is back
    ("use(c);\nset(a);\n", "use(a);\nset(c);\n", "use(c);\nset(a);\nyours\n", "use(c);\nset(a);\nyours\n", "set(c);"),    # words changed places
    ("# a b c d e f\n", "# a b c d e f mine\n", "# a b c d e f yours\n", "# x y\n", "# a b c d e f mine"),    # a new comment, not alike
    ("# a b c d e f\n", "# a b c d e f mine\n", "# a b c d e f yours\n", "# a b c d e f yours\n", "# a b c d e f mine"),    # alike, the other side's
    ("# a b c d e f\n", "# a b c d e f mine\n", "# a b c d e f yours\n", "a b c d e f g\n", "# a b c d e f mine"),    # alike, but no comment
    ("f(a b c d e f)\n", "f(a b c d e f mine)\n", "f(a b c d e f yours)\n", "# f(a b c d e f x)\n", "f(a b c d e f mine)"),    # code made a comment
], ids=["word", "taken out", "sign", "order", "address", "another line", "far apart", "copies", "other's word", "wrapped, taken out",
        "places", "comment not alike", "comment, other side", "comment to code", "code to comment"])
def test_a_new_line_without_this_side_s_change_is_a_loss(repo, capsys, old, one, two, result, lost):
    code, out = both_changed(repo, capsys, old, one, two, result)
    assert code == 1 and f"    {lost}\n" in out, out


def test_a_heading_is_no_comment(repo, capsys):
    f = lambda end: {"a.md": f"# a b c d e f {end}\n"}  # noqa: E731
    code, out = merged(repo, capsys, f(""), f("mine"), f("yours"), f("x"))
    assert code == 1 and "    # a b c d e f mine\n" in out and "    # a b c d e f yours\n" in out


def test_copies_are_counted(repo, capsys):
    base, one, two = BODY + "end x\n", BODY + "end x\nend x\nend x\n", edit("line 11\n", "yours\n") + "end x\n"
    code, out = merged(repo, capsys, {"a.c": base}, {"a.c": one}, {"a.c": two}, {"a.c": two + "end x\n"})
    assert code == 1 and "added 1 line(s)" in out


def test_a_base_copy_the_other_side_took_out_is_not_asked_for(repo, capsys):
    base = {"a.c": "end x\n" + BODY}
    b, _p1, _p2, m = three(repo, base, {"a.c": "end x\n" + BODY + "end x\n"}, {"a.c": edit("line 11\n", "yours\n")},
                           {"a.c": edit("line 11\n", "yours\n") + "end x\n"})
    code, out = run(repo, capsys, "--range", f"{b}..{m}", "--table")
    assert code == 0 and "| a.c |" not in out                       # not even as superseded


def test_a_line_the_other_side_had_and_replaced_is_superseded(repo, capsys):
    b = repo.commit({"a.c": BODY})
    mine = repo.commit({"a.c": ONE}, b)
    first = repo.commit({"a.c": ONE}, b, msg="the same change, landed by another commit")
    later = repo.commit({"a.c": TWO}, first)
    m = repo.commit({"a.c": TWO}, mine, later)
    code, out = run(repo, capsys, "--range", f"{b}..{m}", "--table")
    assert code == 0 and "| a.c | 1 | 0 | 2 | 0 | 0 | counted |" in out


def test_a_diff_header_supersedes_nothing(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": edit("line 5\n", "-- a/a.c\n")}, {"a.c": edit("line 5\n", "yours\n")},
                       {"a.c": edit("line 5\n", "yours\n")})
    assert code == 1 and "    -- a/a.c\n" in out


def test_lines_of_signs_alone_are_only_counted(repo, capsys):
    code, out = merged(repo, capsys, {"a.c": BODY}, {"a.c": edit("line 5\n", "line 5\n}\n")}, {"a.c": TWO}, {"a.c": TWO})
    assert code == 0 and "0 finding(s)" in out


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


@pytest.mark.parametrize("line", ["Merge-dropped: a.c", "Merge-dropped: a.c:", "Merge-dropped: a.c: ok", "merge-dropped: a.c: " + WHY,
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
