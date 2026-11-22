"""m7-automerge2: the merge kinds the orchestrator resolved by hand on 2026-11-21 (t220, t223, t225), each rule with its refusal
twin. tools/orch/symmerge.py (comment lines on both sides, an entry repeated in BASE), tools/orch/regmerge.py (a row that differs
only in leading or trailing whitespace) and tools/orch/tokenmerge.py (default names against real names checked at their
addresses), plus the mergetip.sh step and note of the token merge. Synthetic fixtures in tmp dirs and tmp git repos only."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import regmerge  # noqa: E402
import symmerge  # noqa: E402
import tokenmerge as tm  # noqa: E402

A, B, C, D = "Stg_anim_run = 0x80102080; // type:func", "B_fn = 0x80102100; // type:func", "C_fn = 0x80102200;", "D_fn = 0x80102300;"


# 1a: comment and blank lines changed or moved differently on both sides

def test_symmerge_keeps_both_sides_comment_lines():
    base = ["// header", A, B, "", C]
    ours = ["// header", "// ours note", A, B, "", C, D]          # a comment added, an entry added
    theirs = ["// header", A, "// theirs note", "", B, C]        # a comment added, the blank line moved
    result, why = symmerge.merge(base, ours, theirs)
    assert why is None
    assert result == ["// header", "// ours note", A, "// theirs note", B, "", C, D]
    # the same comment line added on both sides is kept once
    # (THEIRS's new `// t` follows its nearest preceding line found in the result, `// same`)
    result, why = symmerge.merge(["// h", A, B], ["// h", "// same", A, B], [A, "// same", "// t", B])
    assert why is None and result == ["// h", "// same", "// t", A, B]


def test_symmerge_comment_conflict_still_refuses_a_name_on_two_addresses():
    base = ["// header", A, B]
    ours = ["// ours", A, B, "Shop_draw = 0x80120200;"]
    theirs = ["// theirs", A, B, "Shop_draw = 0x80120300;"]
    result, why = symmerge.merge(base, ours, theirs)
    assert result is None and "name Shop_draw on two lines" in why


# 1b: an exact entry line repeated in BASE

def test_symmerge_treats_an_entry_repeated_in_base_as_one():
    base = ["// h", A, B, A, C]                       # one row at two places (a union left both copies)
    ours = ["// h", A, B, C, "Ours_fn = 0x80102400;"]  # OURS dropped the second copy
    theirs = ["// h", A, B, A, "Theirs_c = 0x80102200;"]  # THEIRS inherited both copies and renamed C_fn
    result, why = symmerge.merge(base, ours, theirs)
    assert why is None
    assert result == ["// h", A, B, "Theirs_c = 0x80102200;", "Ours_fn = 0x80102400;"]
    assert result.count(A) == 1


def test_symmerge_base_repeat_refuses_one_address_with_two_names_after_the_merge():
    base = ["// h", A, B, A]
    ours = ["// h", A, B, "Ours_name = 0x80102080; // type:func"]   # a second name for Stg_anim_run's address
    theirs = ["// h", A, B, A, C]
    result, why = symmerge.merge(base, ours, theirs)
    assert result is None and "address 0x80102080 on two lines" in why
    # a side that repeats an entry BASE does not repeat is still refused
    result, why = symmerge.merge(["// h", A], ["// h", A, B, B], ["// h", A, C])
    assert result is None and "entry repeated in OURS" in why


# 2: regmerge, a whitespace-only row difference

ROW = '    {"st17_St17_group_06_step", functest_st17_St17_group_06_step},'
ROW_ODD = '   {"st17_St17_group_06_step", functest_st17_St17_group_06_step},  '


def test_regmerge_whitespace_only_rows_are_one_row_keeping_ours():
    base = ["static const T tab[] = {", '    {"a", fa},', ROW, '    {"z", fz},', "};"]
    ours = ["static const T tab[] = {", '    {"a", fa},', '    {"b", fb},', ROW, '    {"z", fz},', "};"]
    theirs = ["static const T tab[] = {", '    {"a", fa},', ROW_ODD, '    {"y", fy},', '    {"z", fz},', "};"]
    result, why = regmerge.merge(base, ours, theirs)
    assert why is None
    assert result == ["static const T tab[] = {", '    {"a", fa},', '    {"b", fb},', ROW, '    {"y", fy},', '    {"z", fz},', "};"]
    assert ROW_ODD not in result


def test_regmerge_a_real_row_difference_is_still_a_change():
    base = ["{", '    {"a", fa},', ROW, "};"]
    ours = ["{", '    {"a", fa},', ROW, '    {"b", fb},', "};"]
    changed = '    {"st17_St17_group_06_step", functest_st17_other},'     # another row, not a re-indent
    theirs = ["{", '    {"a", fa},', changed, "};"]
    result, why = regmerge.merge(base, ours, theirs)
    assert why is None and ROW not in result and changed in result
    # a re-indented copy next to the row in one side is a repeated entry, refused
    result, why = regmerge.merge(base, ["{", '    {"a", fa},', ROW, ROW_ODD, "};"], theirs)
    assert result is None and "entry repeated in OURS" in why


# 3: tokenmerge

SYMS = {
    "config/symbols.us.ovl.st05.txt": "// st05\nStg_step_companion_throw = 0x80112444; // type:func\n",
    "config/symbols.us.ovl.st03.txt": "// st03\nStg_follow_waypoint_route = 0x801107FC; // type:func\n",
    "config/symbols.us.ovl.st17.txt": "St17_init_flyby_actor = 0x80101534; // type:func\n",
}


@pytest.fixture
def root(tmp_path):
    for p, s in SYMS.items():
        (tmp_path / p).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / p).write_text(s)
    return tmp_path


def doc(*rows):
    return "# Table\n\n| a | b |\n" + "".join(r + "\n" for r in rows) + "| end | x |\n"


ST05_DOC = "docs/hard-st05.md"   # a file of one unit: its bare names are st05's (m7-automerge2fix)


def test_tokenmerge_takes_real_names_at_their_addresses(root):
    base = doc("| st05 `func_80112444`, st03 `st03_func_801107FC` | x |", '("st17", ["st17_func_80101534"]),')
    ours = doc("| st05 `Stg_step_companion_throw`, st03 `st03_func_801107FC` | x |", '("st17", ["st17_func_80101534"]),')
    theirs = doc("| st05 `func_80112444`, st03 `st03_Stg_follow_waypoint_route` | x |", '("st17", ["st17_St17_init_flyby_actor"]),')
    text, n = tm.merge(base, ours, theirs, tm.symbols(root), ST05_DOC)
    assert n == 1
    assert "| st05 `Stg_step_companion_throw`, st03 `st03_Stg_follow_waypoint_route` | x |" in text
    assert '("st17", ["st17_St17_init_flyby_actor"]),' in text


def test_tokenmerge_refuses_the_wrong_address_two_real_names_and_other_differences(root):
    syms = tm.symbols(root)
    base = doc("| st05 `func_80112444`, st03 `st03_func_801107FC` |")
    theirs = doc("| st05 `func_80112444`, st03 `st03_Stg_follow_waypoint_route` |")
    # a real name defined at another address (0x801107FC, not 0x80112444)
    with pytest.raises(tm.Refused, match="not defined at 0x80112444"):
        tm.merge(base, doc("| st05 `Stg_follow_waypoint_route`, st03 `st03_func_801107FC` |"), theirs, syms, ST05_DOC)
    # a real name defined nowhere
    with pytest.raises(tm.Refused, match="not defined at 0x80112444"):
        tm.merge(base, doc("| st05 `Stg_no_such_name`, st03 `st03_func_801107FC` |"), theirs, syms, ST05_DOC)
    # two real names
    with pytest.raises(tm.Refused, match="neither is a default name"):
        tm.merge(base, doc("| st05 `Stg_step_companion_throw`, st03 `st03_Stg_other_route` |"), theirs, syms, ST05_DOC)
    # a prefix's unit decides: st17_ names a unit whose file lacks the name at that address (st05's file has it)
    with pytest.raises(tm.Refused, match="not defined at 0x80112444"):
        tm.merge(doc('["st17_x", "st17_func_80112444"]'), doc('["st17_y", "st17_func_80112444"]'),
                 doc('["st17_x", "st17_Stg_step_companion_throw"]').replace("st17_x", "st17_y"), syms)
    # unequal lines, and any other difference in a qualifying hunk
    with pytest.raises(tm.Refused, match="lines against"):
        tm.merge(base, doc("| st05 `Stg_step_companion_throw`, st03 `st03_func_801107FC` |", "| extra |"), theirs, syms, ST05_DOC)
    with pytest.raises(tm.Refused, match="neither is a default name"):
        tm.merge(base, doc("| st05 `Stg_step_companion_throw`, st04 `st03_func_801107FC` |"), theirs, syms, ST05_DOC)   # st04 vs st03


# 4: the mergetip.sh step and its note

def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Automerge2 test")
    git(r, "config", "user.email", "automerge2@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("mergetip.sh", "mergetests.py", "symmerge.py", "renamemerge.py", "tokenmerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    for p, s in SYMS.items():
        (r / p).parent.mkdir(parents=True, exist_ok=True)
        (r / p).write_text(s)
    # overlay addresses overlap: another unit names 0x80112444 too, so renamemerge's bare lookup refuses the prose pair
    with open(r / "config/symbols.us.ovl.st03.txt", "a") as f:
        f.write("St03_other_fn = 0x80112444; // type:func\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def history(r, path, base, ours, theirs):
    (r / path).parent.mkdir(parents=True, exist_ok=True)
    (r / path).write_text(base)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    (r / path).write_text(theirs)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    (r / path).write_text(ours)
    git(r, "commit", "-qam", "master")
    return tip


def mergetip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                          capture_output=True, stdin=subprocess.DEVNULL)


DOC = "docs/playthrough/9-test.md"


def test_mergetip_token_merges_a_prose_conflict_and_notes_it(repo):
    r, fake = repo
    # bare names in a file of one unit (st05): renamemerge's bare lookup refuses (no rename map on either side, and st03 names
    # 0x80112444 too), the token merge checks them in st05's file only and takes the real names
    tip = history(r, ST05_DOC, doc("| st05 `func_80112444`, st03 `st03_func_801107FC` |"),
                  doc("| st05 `Stg_step_companion_throw`, st03 `st03_func_801107FC` |"),
                  doc("| st05 `func_80112444`, st03 `st03_Stg_follow_waypoint_route` |"))
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + (r / ".team/orch/mergetip.log").read_text()
    assert "| st05 `Stg_step_companion_throw`, st03 `st03_Stg_follow_waypoint_route` |" in (r / ST05_DOC).read_text()
    body = git(r, "log", "-1", "--format=%B")
    assert f"{ST05_DOC}: token merge, real names over default names (checked at their addresses)." in body


def test_mergetip_leaves_a_bare_prose_name_of_overlapping_overlays_open(repo):
    r, fake = repo
    # m7-automerge2fix: prose with no unit; 0x80112444 is st05's Stg_step_companion_throw and st03's St03_other_fn, so the
    # bare name is never checked against every symbols file: refused, merge left open
    tip = history(r, DOC, doc("| st05 `func_80112444`, st03 `func_801107FC` |"),
                  doc("| st05 `Stg_step_companion_throw`, st03 `func_801107FC` |"),
                  doc("| st05 `func_80112444`, st03 `Stg_follow_waypoint_route` |"))
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {DOC} (merge left open for the orchestrator)" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists()
    assert "tokenmerge: refused: file 'docs/playthrough/9-test.md' names no known unit" in (r / ".team/orch/mergetip.log").read_text()


def test_mergetip_leaves_a_wrong_address_token_conflict_open(repo):
    r, fake = repo
    tip = history(r, ST05_DOC, doc("| st05 `func_80112444`, st03 `st03_func_801107FC` |"),
                  doc("| st05 `Stg_follow_waypoint_route`, st03 `st03_func_801107FC` |"),   # a real name of another address
                  doc("| st05 `func_80112444`, st03 `st03_Stg_follow_waypoint_route` |"))
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {ST05_DOC} (merge left open for the orchestrator)" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists()
    assert "tokenmerge: refused: 'Stg_follow_waypoint_route' is not defined at 0x80112444 in st05's" in (r / ".team/orch/mergetip.log").read_text()
