"""mergetip.sh resolves a conflicted config/symbols.us.*.txt through tools/orch/symmerge.py (m7-symunion1): tmp git repos,
fake build tools (configure.py, ninja and make are no-ops), nothing of the real tree touched."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SYM = "config/symbols.us.st05.txt"
HEAD = "// Game symbols for ST05 (overlay).\n// CD loader, by address\n"
BASE = HEAD + "func_80120000 = 0x80120000; // type:func\nfunc_80120100 = 0x80120100; // type:func\n"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Symmerge test")
    git(r, "config", "user.email", "symmerge@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("mergetip.sh", "mergetests.py", "symmerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "config").mkdir()
    (r / SYM).write_text(BASE)
    git(r, "add", ".")
    git(r, "commit", "-qm", "base")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def sides(r, ours, theirs):
    """Commit THEIRS on branch lane and OURS on master; return the lane tip."""
    git(r, "checkout", "-q", "-b", "lane")
    (r / SYM).write_text(theirs)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    (r / SYM).write_text(ours)
    git(r, "commit", "-qam", "master")
    return tip


def mergetip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                          capture_output=True, stdin=subprocess.DEVNULL)


def test_both_appended_is_resolved(repo):
    r, fake = repo
    tip = sides(r, BASE + "Ours_new = 0x80120200; // type:func\n", BASE + "Theirs_new = 0x80120300; // type:func\n")
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / SYM).read_text() == BASE + "Ours_new = 0x80120200; // type:func\nTheirs_new = 0x80120300; // type:func\n"
    msg = git(r, "log", "-1", "--format=%B")
    assert f"{SYM}: symbols merged (symmerge.py" in msg
    assert not (r / ".git/MERGE_HEAD").exists()


def test_rename_and_append_is_resolved(repo):
    r, fake = repo
    renamed = BASE.replace("func_80120100 = 0x80120100", "Shop_draw = 0x80120100")
    ours = BASE.replace("func_80120000 = 0x80120000", "Shop_init = 0x80120000")
    tip = sides(r, ours + "Ours_new = 0x80120200; // type:func\n", renamed)
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    out = (r / SYM).read_text()
    assert out == HEAD + ("Shop_init = 0x80120000; // type:func\nShop_draw = 0x80120100; // type:func\n"
                          "Ours_new = 0x80120200; // type:func\n")
    assert "func_80120100" not in out


def test_one_address_named_differently_is_refused(repo):
    r, fake = repo
    tip = sides(r, BASE.replace("func_80120100 =", "Shop_draw ="), BASE.replace("func_80120100 =", "Shop_paint ="))
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {SYM} (symmerge refused" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", SYM)
    assert "removed on both sides" in (r / ".team/orch/mergetip.log").read_text()  # m7-symunion1fix3: new reason


def test_duplicate_name_is_refused(repo):
    r, fake = repo
    tip = sides(r, BASE + "Shop_draw = 0x80120200; // type:func\n", BASE + "Shop_draw = 0x80120300; // type:func\n")
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {SYM} (symmerge refused" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists()
    assert "name Shop_draw on two lines" in (r / ".team/orch/mergetip.log").read_text()


def test_neighbouring_renames_keep_address_order():
    sys.path.insert(0, str(ROOT / "tools/orch"))
    from symmerge import merge
    h, a, b, c = "// h", "func_A = 0x10;", "func_B = 0x20;", "func_C = 0x30;"
    result, why = merge([h, a, b, c], [h, "Name_a = 0x10;", b, c], [h, a, "Name_b = 0x20;", c])
    assert why is None and result == [h, "Name_a = 0x10;", "Name_b = 0x20;", c]
    result, why = merge([h, a], [h, a, a], [h, a])
    assert result is None and "entry repeated in OURS" in why


def _merge():
    sys.path.insert(0, str(ROOT / "tools/orch"))
    from symmerge import merge
    return merge


def test_one_line_replaced_differently_is_refused():
    """m7-symunion1fix #1: a base line both sides replaced differently, name and address both changed."""
    merge = _merge()
    h, a, b = "// h", "A = 0x10;", "B = 0x20;"
    result, why = merge([h, a, b], [h, "C = 0x30;", b], [h, "D = 0x40;", b])
    assert result is None and "'A = 0x10;' removed on both sides" in why  # m7-symunion1fix3: new reason
    result, why = merge([h, a, b], [h, "C = 0x30;", b], [h, b])  # replaced on one side, removed on the other
    assert result is None and "removed on both sides" in why
    # The same replacement at another address beside an addition: refused since m7-symunion1fix3 (only the same line at
    # the removed entry's own address counts as the same rename; was merged as C, B, E).
    result, why = merge([h, a, b], [h, "C = 0x30;", b], [h, "C = 0x30;", b, "E = 0x50;"])
    assert result is None and "'A = 0x10;' removed on both sides" in why
    # the same replacement alone: refused since m7-orchharden1 (A removed on both sides, entries added: no exemption; was kept once)
    result, why = merge([h, a, b], [h, "C = 0x30;", b], [h, "C = 0x30;", b])
    assert result is None and "'A = 0x10;' removed on both sides" in why


def test_every_clash_in_the_result_is_refused():
    """m7-symunion1fix #2: a clash is refused even when one side brought both lines."""
    merge = _merge()
    h, a = "// h", "A = 0x10;"
    result, why = merge([h, a], [h, a, "X = 0x18;"], [h, a, "Dup = 0x20;", "Dup = 0x30;"])
    assert result is None and "name Dup on two lines" in why
    result, why = merge([h, a], [h, a, "One = 0x20;", "Two = 0x20;"], [h, a, "Y = 0x40;"])
    assert result is None and "address 0x00000020 on two lines" in why


@pytest.mark.parametrize("deleter", ["lane", "master"])
def test_delete_modify_stays_unmerged(repo, deleter):
    """m7-symunion1fix #3: a side that deleted the symbols file has no index stage; the path stays unmerged, never a truncated file."""
    r, fake = repo
    git(r, "checkout", "-q", "-b", "lane")
    if deleter == "lane":
        git(r, "rm", "-q", SYM)
    else:
        (r / SYM).write_text(BASE + "Theirs_new = 0x80120300; // type:func\n")
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    if deleter == "master":
        git(r, "rm", "-q", SYM)
    else:
        (r / SYM).write_text(BASE + "Ours_new = 0x80120200; // type:func\n")
    git(r, "commit", "-qam", "master")
    res = mergetip(r, fake, tip)
    assert res.returncode == 1, res.stdout + res.stderr
    assert f"MERGE CONFLICT in lane: {SYM} (a merge stage is missing" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", SYM)
    assert git(r, "log", "-1", "--format=%s") == "master"


def test_both_removed_with_additions_is_refused():
    """m7-symunion1fix2 #1: both sides replace A past the unchanged B, keeping address order; refused, never C and D both."""
    merge = _merge()
    a, b = "A = 0x10;", "B = 0x20;"
    result, why = merge([a, b], [b, "C = 0x30;"], [b, "D = 0x40;"])
    assert result is None and "'A = 0x10;' removed on both sides" in why
    result, why = merge([a, b], [b], [b, "D = 0x40;"])  # one side's addition is enough
    assert result is None and "removed on both sides" in why
    result, why = merge([a, b], [b], [b])  # both removed, nothing added: merged
    assert why is None and result == [b]


def test_identical_rename_beside_an_addition_is_refused():
    """m7-symunion1fix2 #2: the same rename at A's address on both sides, an independent addition beside it on one. Refused since
    m7-orchharden1 (symunion1fix3 review #1, the brief's step 3: a BASE entry removed on both sides with any addition; was merged
    as C, D, B)."""
    merge = _merge()
    a, b, c, d = "A = 0x10;", "B = 0x20;", "C = 0x10;", "D = 0x18;"
    for ours, theirs in (([c, b], [c, d, b]), ([c, d, b], [c, b]), (["E = 0x10;", b], [c, d, b])):
        result, why = merge([a, b], ours, theirs)
        assert result is None and "'A = 0x10;' removed on both sides" in why


def test_the_shared_removal_probes_are_refused():
    """m7-orchharden1: symunion1fix3 review #1's two probes. The same rename with two unmatched additions (was merged with both
    additions) and the same addition after different removals (was merged as E alone, unlike either side)."""
    merge = _merge()
    a, b, c, d, e = "A = 0x10;", "B = 0x20;", "C = 0x10;", "D = 0x30;", "E = 0x40;"
    result, why = merge([a, b], [c, b, d], [c, b, e])
    assert result is None and "'A = 0x10;' removed on both sides" in why
    result, why = merge([a, b, d], [d, e], [b, e])
    assert result is None and "'A = 0x10;' removed on both sides" in why


def test_comment_moves_are_compared_against_the_common_entries():
    """m7-orchharden1: symunion1fix3 review #2's probes. A comment moved on one side is taken from that side (was lost: BASE's
    place kept); moved differently on both sides, OURS's place (m7-automerge2; was refused)."""
    merge = _merge()
    a, b, c, d, s = "A = 0x10;", "B = 0x20;", "C = 0x30;", "D = 0x40;", "// section"
    result, why = merge([a, s, b, c], [a, s, b, c, d], [a, b, s, c])
    assert why is None and result == [a, b, s, c, d]
    result, why = merge([a, s, b, c], [a, b, s, c], [a, s, b, c, d])   # the move on OURS's side, the addition on THEIRS's
    assert why is None and result == [a, b, s, c, d]
    result, why = merge([a, s, b, c], [s, a, b, c, d], [a, b, s, c])   # moved differently on both (m7-automerge2): OURS's place
    assert why is None and result == [s, a, b, c, d]
    result, why = merge([a, s, b, c], [a, b, s, c], [a, b, s, c])        # the same move on both sides: merged
    assert why is None and result == [a, b, s, c]


def test_an_addition_without_a_preceding_anchor_goes_at_the_end():
    """m7-orchharden1: symunion1fix3 review #3's probe: X is ahead of every THEIRS line in the result, so it is appended at the end
    (was put first by address); the same with no common anchor at all."""
    merge = _merge()
    a, b, d, x, y = "A = 0x10;", "B = 0x20;", "D = 0x30;", "X = 0x05;", "Y = 0x50;"
    result, why = merge([a, b, d], [a, b, d, y], [x, a, b, d])    # a following anchor (A), no preceding one
    assert why is None and result == [a, b, d, y, x]
    result, why = merge([], [y], [x])                             # no common anchors at all
    assert why is None and result == [y, x]
    result, why = merge([a, d], [a, d, y], [a, b, d])             # an anchored gap still orders by address
    assert why is None and result == [a, b, d, y]


def test_comment_edits_do_not_hide_two_replacements():
    """m7-symunion1fix2 review #1: a comment next to the edit never pairs with a removed entry (m7-symunion1fix3)."""
    merge = _merge()
    a, b, c, d = "A = 0x10;", "B = 0x20;", "C = 0x30;", "D = 0x40;"
    result, why = merge([a, b], ["// note", b, c], ["// note", b, d])
    assert result is None and "'A = 0x10;' removed on both sides" in why
    result, why = merge([a, b, "// old"], [b, "// updated", c], [b, "// updated", d])
    assert result is None and "'A = 0x10;' removed on both sides" in why


def test_comment_changes_come_from_the_side_that_made_them():
    """m7-symunion1fix3: comments changed on one side are taken from it; changed differently on both, both sides' comment lines
    kept (m7-automerge2; was refused)."""
    merge = _merge()
    h, a, b = "// h", "A = 0x10;", "B = 0x20;"
    # m7-orchharden1: OURS's Name_a has no preceding anchor in THEIRS's skeleton (`// h` is gone): appended (was before B)
    result, why = merge([h, a, b], [h, "Name_a = 0x10;", b], ["// new h", a, b, "C = 0x30;"])
    assert why is None and result == ["// new h", b, "C = 0x30;", "Name_a = 0x10;"]
    # m7-orchharden1: THEIRS's Name_a has no preceding anchor in the result (its `// h` is gone), so it is appended at the end,
    # never ordered by address (was placed before B)
    result, why = merge([h, a, b], ["// new h", a, b, "C = 0x30;"], [h, "Name_a = 0x10;", b])
    assert why is None and result == ["// new h", b, "C = 0x30;", "Name_a = 0x10;"]
    result, why = merge([h, a, b], ["// new h", a, b], ["// new h", a, "B2 = 0x20;"])  # the same comment change
    assert why is None and result == ["// new h", a, "B2 = 0x20;"]
    result, why = merge([h, a, b], ["// ours", a, b], ["// theirs", a, b])   # m7-automerge2: both kept, OURS's first
    assert why is None and result == ["// ours", "// theirs", a, b]
