"""tools/orch/registrymerge.py: the functest registry merge of tools/orch/mergetip.sh (m7-harden8 r1). Synthetic registry lists and
symbols files in tmp git repos; nothing of the real tree is touched, no game data."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import registrymerge as rm  # noqa: E402

TOP = ["static const struct {", "    const char *name;", "    void (*fn)(void);", "} tests[] = {"]
END = ["};"]
LAST = '    {"d16grab_restore", functest_d16grab_restore}, /* after every d16grab.h user: runs them all */'


def row(n, note=""):
    return f'    {{"{n}", functest_{n}}},' + (f" /* {note} */" if note else "")


def decl(n):
    return f"void functest_{n}(void);"


def table(*names, last=True):
    return TOP + [row(n) for n in names] + ([LAST] if last else []) + END


def test_adjacent_additions_on_both_sides_are_kept_before_d16grab_restore():
    """t299-t303: both sides add at the end of the list (adjacent lines): both kept, d16grab_restore still last."""
    base = table("st00_func_80100000", "st01_func_80100000")
    ours = table("st00_func_80100000", "st01_func_80100000", "st02_A")
    theirs = table("st00_func_80100000", "st01_func_80100000", "st03_B", "st03_C")
    out = rm.merge(base, ours, theirs)
    assert out == table("st00_func_80100000", "st01_func_80100000", "st03_B", "st03_C", "st02_A")
    hb, ho, ht = [decl("x"), decl("y")], [decl("x"), decl("y"), decl("st02_A")], [decl("x"), decl("y"), decl("st03_B")]
    assert rm.merge(hb, ho, ht) == [decl("x"), decl("y"), decl("st03_B"), decl("st02_A")]


def test_d16grab_restore_is_moved_last():
    """A side's entry placed after d16grab_restore (its base had the list end there) goes before it."""
    base = table("a1")
    ours = table("a1", "o1")
    theirs = TOP + [row("a1"), LAST, row("t1")] + END
    assert rm.merge(base, ours, theirs) == table("a1", "o1", "t1")


@pytest.mark.parametrize("note", ["", "    /* stage 2 */", "    // stage 2"])
def test_d16grab_restore_stays_last_across_blank_and_comment_lines(note):
    """m7-harden8fix r1 (harden8 review P2 #1): THEIRS's entry after d16grab_restore with a blank or comment line between them
    is moved before it too (the list runs to `};`); OURS's addition goes before it as well. The note line stays after it."""
    base = table("a1")
    ours = table("a1", "o1")
    theirs = TOP + [row("a1"), LAST, note, row("t1")] + END
    assert rm.merge(base, ours, theirs) == TOP + [row("a1"), row("o1"), row("t1"), LAST, note] + END
    # control: a note at the end of the list with nothing after it stays where it is
    theirs = TOP + [row("a1"), LAST, note] + END
    assert rm.merge(base, ours, theirs) == TOP + [row("a1"), row("o1"), LAST, note] + END
    # control: an entry after the list's end (another list) is not moved
    assert rm.keep_last([LAST, "};", "", row("x")]) == [LAST, "};", "", row("x")]


def test_d16grab_restore_stays_last_across_a_multiline_block_comment():
    """m7-harden8fix2 r1 (harden8fix review P2 #2): a two-line `/* ... */` between d16grab_restore and THEIRS's entry: the
    entry is moved before it, the comment stays after it; an entry-shaped line inside the comment is never moved."""
    base = table("a1")
    ours = table("a1", "o1")
    block = ["    /* stage 2", "       tests */"]
    theirs = TOP + [row("a1"), LAST, *block, row("t1")] + END
    assert rm.merge(base, ours, theirs) == TOP + [row("a1"), row("o1"), row("t1"), LAST, *block] + END
    inner = ["    /*", row("off"), "    */"]
    assert rm.keep_last([LAST, *inner, row("x"), "};"]) == [row("x"), LAST, *inner, "};"]
    assert rm.keep_last([LAST, *inner, "};"]) == [LAST, *inner, "};"]
    # control: an entry after the list's end, past a block comment (another list), is not moved
    assert rm.keep_last([LAST, "};", *block, row("x")]) == [LAST, "};", *block, row("x")]


@pytest.mark.parametrize("lines, why", [
    ([LAST, "    /* open", row("x")], "never closed"),
    ([LAST, "    /* a", "    */ int y;", row("x")], "code after a block comment"),
    ([LAST, "    int y; /* a", "    */", row("x")], "opens after code"),
])
def test_an_unclear_list_end_after_d16grab_restore_is_refused(lines, why):
    with pytest.raises(rm.Refused, match=why):
        rm.keep_last(lines)


def test_main_c_forward_declarations_and_rows_of_one_name_are_two_entries():
    """m7-harden8fix2 r1: main.c declares `void functest_X(void);` above its table and lists `{"X", functest_X},` in it: the two
    lines are two entries (kinds), never "X on two different lines"; both sides' new declarations and rows are kept."""
    base = [decl("a1"), "", *table("a1")]
    ours = [decl("a1"), decl("o1"), "", *table("a1", "o1")]
    theirs = [decl("a1"), decl("t1"), "", *table("a1", "t1")]
    assert rm.merge(base, ours, theirs) == [decl("a1"), decl("t1"), decl("o1"), "", *table("a1", "t1", "o1")]
    # control: the same NAME on two different rows of one kind is still refused
    with pytest.raises(rm.Refused, match="o1 on two different lines"):
        rm.merge(base, ours, [decl("a1"), "", *TOP, row("a1"), row("o1", "THEIRS"), LAST, *END])


def test_a_rename_on_one_side_reaches_the_other_sides_entries():
    """`st1b_func_80106A54` -> `st1b_Flutter_init_actor_model_b` on OURS (symbols); THEIRS added the old name's entry: it is
    renamed (string and identifier) and kept once; a NAME that only begins with the old one is left alone."""
    old, new = "st1b_func_80106A54", "st1b_Flutter_init_actor_model_b"
    base = table("a1", "z9")
    ours = table("a1", "z9")
    theirs = table("a1", old, f"{old}_b", "z9")
    out = rm.merge(base, ours, theirs, m_ours={old: new})
    assert out == table("a1", new, f"{old}_b", "z9")
    # the rename made on THEIRS's side, OURS adding next to the old entry
    base = table("a1", old)
    ours = table("a1", old, "o1")
    theirs = table("a1", new, "t1")
    assert rm.merge(base, ours, theirs, m_theirs={old: new}) == table("a1", new, "t1", "o1")


def test_entry_removed_on_one_side_stays_removed():
    base = table("a1", "gone", "b1")
    assert rm.merge(base, table("a1", "b1", "o1"), table("a1", "gone", "b1", "t1")) == table("a1", "b1", "t1", "o1")


@pytest.mark.parametrize("swap", [False, True])
def test_a_removal_against_an_edit_of_the_same_entry_is_refused(swap):
    """m7-harden8fix r1 (harden8 review P2 #2): BASE has `alpha`; one side appends a trailing comment to its row, the other
    removes it: refused (either side), never kept as an addition."""
    base = table("a1", "alpha", "b1")
    edited = [*TOP, row("a1"), row("alpha", "kept for st05"), row("b1"), LAST, *END]
    removed = table("a1", "b1")
    ours, theirs = (removed, edited) if swap else (edited, removed)
    with pytest.raises(rm.Refused, match="alpha removed on one side and edited on the other"):
        rm.merge(base, ours, theirs)


@pytest.mark.parametrize("swap", [False, True])
def test_an_edit_on_one_side_only_is_kept(swap):
    """Control for P2 #2: an entry one side edits and the other leaves as BASE has it takes the edit (matched by NAME)."""
    base = table("a1", "alpha", "b1")
    edited = [*TOP, row("a1"), row("alpha", "kept for st05"), row("b1"), LAST, *END]
    ours, theirs = (base, edited) if swap else (edited, base)
    assert rm.merge(base, ours, theirs) == edited


@pytest.mark.parametrize("swap", [False, True])
def test_two_different_edits_of_the_same_entry_are_refused(swap):
    """m7-harden8fix2 r1 (harden8fix review P2 #1): BASE has `alpha`; each side gives its row a different trailing comment:
    refused (either order), never one side's edit kept silently. Control: the same edit on both sides is kept once."""
    base = table("a1", "alpha", "b1")
    e1 = [*TOP, row("a1"), row("alpha", "kept for st05"), row("b1"), LAST, *END]
    e2 = [*TOP, row("a1"), row("alpha", "kept for st08"), row("b1"), LAST, *END]
    ours, theirs = (e2, e1) if swap else (e1, e2)
    with pytest.raises(rm.Refused, match="alpha edited differently on both sides"):
        rm.merge(base, ours, theirs)
    assert rm.merge(base, e1, list(e1)) == e1


def test_different_additions_on_both_sides_are_kept():
    """Control for P2 #1: each side adds its own entry (no BASE entry edited): both kept, d16grab_restore last."""
    base = table("a1", "b1")
    assert rm.merge(base, table("a1", "b1", "o1"), table("a1", "b1", "t1")) == table("a1", "b1", "t1", "o1")


@pytest.mark.parametrize("ours, theirs, maps, why", [
    (table("a1", "o1", "o1"), table("a1", "t1"), ({}, {}), "entry repeated in OURS"),
    (TOP + ["// ours"] + [row("a1"), LAST] + END, TOP + ["// theirs"] + [row("a1"), LAST] + END, ({}, {}),
     "non-entry lines changed differently"),
    (table("a1", "x"), [*TOP, row("a1"), row("x", "THEIRS's note"), LAST, *END], ({}, {}), "x on two different lines"),
    (table("a1"), table("a1"), ({"st1b_func_1": "st1b_A"}, {"st1b_func_1": "st1b_B"}), "renamed to st1b_A on one side"),
    (table("a1"), table("a1"), ({"st1b_func_1": "st1b_A"}, {"st1b_func_2": "st1b_A"}), "both renamed to st1b_A"),
])
def test_anything_else_is_refused(ours, theirs, maps, why):
    base = table("a1")
    with pytest.raises(rm.Refused, match=why):
        rm.merge(base, ours, theirs, *maps)


# --- the CLI and mergetip.sh on a tmp repo -------------------------------------------------------------------------------------
REG_H, REG_C, SYM = "src/pc/functest/functest.h", "src/pc/functest/main.c", "config/symbols.us.ovl.st1b.txt"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def write(r, h, c, sym):
    (r / REG_H).write_text("\n".join(h) + "\n")
    (r / REG_C).write_text("\n".join(c) + "\n")
    (r / SYM).write_text(sym)


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    (r / "src/pc/functest").mkdir(parents=True)
    (r / "config").mkdir()
    (r / "tools/orch").mkdir(parents=True)
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Registrymerge test")
    git(r, "config", "user.email", "registrymerge@example.invalid")
    for f in ("mergetip.sh", "mergetests.py", "symmerge.py", "regmerge.py", "registrymerge.py", "renamemerge.py", "relmerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    write(r, [decl("a1")], table("a1"), "func_80106A54 = 0x80106A54; // type:func\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "base")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def two_sides(r):
    """THEIRS (lane) adds the address-named entry; OURS (master) renames the function in its symbols file and adds a test."""
    old, new = "st1b_func_80106A54", "st1b_Flutter_init_actor_model_b"
    git(r, "checkout", "-q", "-b", "lane")
    write(r, [decl("a1"), decl(old), decl("t1")], table("a1", old, "t1"), "func_80106A54 = 0x80106A54; // type:func\n")
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, [decl("a1"), decl("o1")], table("a1", "o1"), "Flutter_init_actor_model_b = 0x80106A54; // type:func\n")
    git(r, "commit", "-qam", "master")
    return tip, old, new


def test_cli_reads_the_rename_from_the_symbols_files(repo, tmp_path):
    r, _fake = repo
    tip, old, new = two_sides(r)
    base, ours, theirs, out = (tmp_path / n for n in ("b", "o", "t", "out"))
    base.write_text("\n".join(table("a1")) + "\n")
    ours.write_text((r / REG_C).read_text())
    theirs.write_text(git(r, "show", f"{tip}:{REG_C}") + "\n")
    res = subprocess.run([sys.executable, str(ROOT / "tools/orch/registrymerge.py"), "--ours", "HEAD", "--theirs", tip,
                          str(base), str(ours), str(theirs), str(out)], cwd=r, text=True, capture_output=True)
    assert res.returncode == 0, res.stdout + res.stderr
    assert out.read_text().splitlines() == table("a1", new, "t1", "o1")


def test_mergetip_merges_both_registries(repo):
    r, fake = repo
    tip, old, new = two_sides(r)
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    res = subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                         capture_output=True, stdin=subprocess.DEVNULL)
    assert res.returncode == 0, res.stdout + res.stderr + (r / ".team/orch/mergetip.log").read_text()
    assert (r / REG_C).read_text().splitlines() == table("a1", new, "t1", "o1")
    assert (r / REG_H).read_text().splitlines() == [decl("a1"), decl(new), decl("t1"), decl("o1")]
    assert f"{REG_C}: registry merged (registrymerge.py" in git(r, "log", "-1", "--format=%B")
