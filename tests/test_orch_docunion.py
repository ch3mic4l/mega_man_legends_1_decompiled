"""tools/orch/docunion.py and its two calls in tools/orch/mergetip.sh (m7-uniondup1): a merge of docs/naming.md or docs/naming-log.md
may hold no section more often than OURS and THEIRS allow (by section since m7-uniondup1fix r1). t353 (2026-11-24, merged as
42fe69e015) put `### m7-stgapply38 r1` into docs/naming.md a second time through `git merge-file --union`; clean three-way merges
copied naming-log.md sections. Unit cases on texts (the m7-uniondup1 r1 review's two probes among them), today's real copies and
the two historical false refusals from their real blobs (read from this repo's objects), and tmp repos with fake build tools
(configure.py, ninja and make are no-ops) for mergetip. Nothing here needs game data."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import docunion  # noqa: E402

TOOL = ROOT / "tools/orch/docunion.py"
HEAD = "# Naming\n\n## Names\n\n"


def section(name, *rows):
    """A naming section: heading, a line of prose, a table with the usual header and NAMES' rows."""
    return (f"### {name}\n\nNamed by {name}.\n\n| Address | Name | Kind | Source |\n|---|---|---|---|\n"
            + "".join(f"| `{r}` | `Name_{r}` | func | {name} |\n" for r in rows) + "\n")


def run_tool(tmp_path, base, ours, theirs, union, *more):
    paths = []
    for i, text in enumerate((base, ours, theirs, union, *more)):
        p = tmp_path / f"t{i}"
        p.write_text(text)
        paths.append(str(p))
    return subprocess.run([sys.executable, str(TOOL), *paths[:4], *paths[4:]], text=True, capture_output=True)


def union_of(tmp_path, base, ours, theirs):
    (tmp_path / "b").write_text(base)
    (tmp_path / "o").write_text(ours)
    (tmp_path / "t").write_text(theirs)
    subprocess.run(["git", "merge-file", "--union", str(tmp_path / "o"), str(tmp_path / "b"), str(tmp_path / "t")], check=True)
    return (tmp_path / "o").read_text()


# --- the rule, on texts -------------------------------------------------------------------------------------------------------

def test_two_sides_appending_different_sections_pass(tmp_path):
    """Passing control: each side appends its own section at the same place (same table header, same prose shape)."""
    base = HEAD + section("m7-a r1", "a1")
    ours, theirs = base + section("m7-b r1", "b1", "b2"), base + section("m7-c r1", "c1")
    union = union_of(tmp_path, base, ours, theirs)
    assert [union.count(f"### m7-{n} r1") for n in "abc"] == [1, 1, 1] and "| `b2` |" in union and "| `c1` |" in union
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert "docunion: ok" in res.stdout


def test_a_union_that_copies_a_section_is_refused(tmp_path):
    """t353's shape: both sides hold the section; ours adds a section after it, theirs one before it; the union keeps it twice."""
    base = HEAD + section("m7-a r1", "a1")
    x = section("m7-x r1", "x1", "x2")
    ours, theirs = base + x + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x
    union = union_of(tmp_path, base, ours, theirs)
    assert union.count("### m7-x r1") == 2
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1, res.stdout + res.stderr
    assert res.stdout.splitlines() == ["docunion: section 2 times in the union, at most 1 allowed: ### m7-x r1",
                                       "docunion: REFUSED: 1 section(s) copied by the union"]


# The review's two probes (m7-uniondup1 r1 review, finding 1), verbatim: BASE `# Names`, X one table section.
PROBE_BASE = "# Names\n\n"
PROBE_HDR = "| Address | Name | Kind | Source |\n|---|---|---|---|\n"


def probe_section(name, *rows):
    return f"### {name}\n\n{PROBE_HDR}" + "".join(f"| `{r}` | `Name_{r}` | func | {name} |\n" for r in rows) + "\n"


def test_review_probe_a_a_union_that_raises_a_repeated_section_is_refused(tmp_path):
    """OURS = BASE + X + X + A, THEIRS = BASE + B + X + X: the union holds X three times, two on either side; refused."""
    x = probe_section("m7-x r1", "x1", "x2")
    ours = PROBE_BASE + x + x + probe_section("m7-a r1", "a1")
    theirs = PROBE_BASE + probe_section("m7-b r1", "b1") + x + x
    union = union_of(tmp_path, PROBE_BASE, ours, theirs)
    assert union.count("### m7-x r1") == 3
    assert docunion.excess(PROBE_BASE, ours, theirs, union) == [("section", "### m7-x r1", 3, 2)]
    res = run_tool(tmp_path, PROBE_BASE, ours, theirs, union)
    assert res.returncode == 1
    assert "docunion: section 3 times in the union, at most 2 allowed: ### m7-x r1" in res.stdout


def test_review_probe_b_distinct_first_time_table_appends_pass(tmp_path):
    """BASE holds only `# Names`; each side appends a different section with its first table header: one copy of each, accepted
    (the line rule refused the header, 2 copies with 1 allowed)."""
    ours = PROBE_BASE + probe_section("m7-a r1", "a1")
    theirs = PROBE_BASE + probe_section("m7-b r1", "b1")
    union = union_of(tmp_path, PROBE_BASE, ours, theirs)
    assert union.count("| Address | Name | Kind | Source |") == 2 and union.count("### m7-a r1") == union.count("### m7-b r1") == 1
    res = run_tool(tmp_path, PROBE_BASE, ours, theirs, union)
    assert res.returncode == 0, res.stdout
    assert res.stdout.strip() == "docunion: ok (no section copied by the union)"


def test_the_same_boilerplate_heading_in_two_sections_passes(tmp_path):
    """2d55c726b0's shape: both sides add a `### Fix round 1` under different tasks, with different bodies."""
    base = HEAD + section("m7-a r1", "a1")
    ours = base + "## m7-b r1\n\nB.\n\n### Fix round 1\n\nFixed b.\n\n"
    theirs = base + "## m7-c r1\n\nC.\n\n### Fix round 1\n\nFixed c.\n\n"
    union = union_of(tmp_path, base, ours, theirs)
    assert union.count("### Fix round 1") == 2
    assert docunion.excess(base, ours, theirs, union) == []


def test_a_lone_row_copy_is_not_counted(tmp_path):
    """Lines are not counted on their own: one row both sides add to different tables (15cbdee8b8's shape) passes."""
    base = HEAD + "### m7-a r1\n\n| `a` | A |\n\n### m7-b r1\n\n| `b` | B |\n"
    ours = base.replace("| `a` | A |\n", "| `a` | A |\n| `r1` | R1 |\n")
    theirs = base + "| `r1` | R1 |\n"
    assert docunion.excess(base, ours, theirs, ours + "| `r1` | R1 |\n") == []


def test_a_stray_heading_is_refused(tmp_path):
    """Two versions, one a prefix of the other: the section once in full and once as its heading alone (t353 at 42fe69e015)."""
    x = section("m7-x r1", "x1", "x2")
    base, ours, theirs = HEAD, HEAD + x, HEAD + x
    union = HEAD + x + section("m7-y r1", "y1") + "### m7-x r1\n\n"
    assert docunion.excess(base, ours, theirs, union) == [("versions", "### m7-x r1", 2, 1)]
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1
    assert ("docunion: versions of one section (members of its cluster) 2 times in the union, at most 1 allowed: ### m7-x r1"
            in res.stdout)


def test_two_versions_of_a_section_from_the_two_sides_are_refused():
    """t360's shape (e0af70ba6b): each side holds the section once, in different places, one longer; the union keeps both. Each copy
    is a side's own unit, so only the heading count shows it."""
    short = section("m7-x r1", "x1", "x2")
    long_ = short.rstrip("\n") + "\n| `x3` | `Name_x3` | func | m7-x r1 |\n\n"
    a, b = section("m7-a r1", "a1"), section("m7-b r1", "b1")
    ours, theirs = HEAD + a + b + long_, HEAD + short + a + b
    union = HEAD + short + a + b + long_
    assert docunion.excess(HEAD + a + b, ours, theirs, union) == [("versions", "### m7-x r1", 2, 1)]


def test_two_versions_differing_in_rows_are_refused():
    """14c79c4711's shape: the union keeps a section twice, the copies differing in a row in the middle (neither a prefix)."""
    x1 = section("m7-x r1", "x1", "x2", "x3", "x4")
    x2 = section("m7-x r1", "x1", "y2", "x3", "x4")
    a, b = section("m7-a r1", "a1"), section("m7-b r1", "b1")
    assert docunion.excess(HEAD + a + b, HEAD + a + b + x1, HEAD + x2 + a + b, HEAD + x2 + a + b + x1) == [
        ("versions", "### m7-x r1", 2, 1)]


# The m7-uniondup1fix r1 review's probe, verbatim: an inherited similar pair (old-a, old-b) and two unrelated appends.
def fix_section(task, body):
    return f"## {task}\n\n### Fix round 1\n\n{body}\n\n"


FIX_BASE = "# Names\n\n" + fix_section("old-a", "Shared old text.\nOld A.") + fix_section("old-b", "Shared old text.\nOld B.")


def test_review_probe_an_inherited_similar_pair_with_two_new_sections_passes(tmp_path):
    """OURS appends new-x, THEIRS new-y: the union holds each task section and fix body once. The old pair is on both sides
    unchanged, so it is never a copy the merge made (the heading count rule refused it: ('versions', '### Fix round 1', 4, 3))."""
    ours = FIX_BASE + fix_section("new-x", "Entirely unique X.")
    theirs = FIX_BASE + fix_section("new-y", "Entirely unique Y.")
    union = union_of(tmp_path, FIX_BASE, ours, theirs)
    assert [union.count(f"## {t}\n") for t in ("old-a", "old-b", "new-x", "new-y")] == [1, 1, 1, 1]
    assert union.count("### Fix round 1") == 4
    assert docunion.excess(FIX_BASE, ours, theirs, union) == []
    res = run_tool(tmp_path, FIX_BASE, ours, theirs, union)
    assert res.returncode == 0, res.stdout
    assert res.stdout.strip() == "docunion: ok (no section copied by the union)"


def test_review_probe_one_more_version_of_the_inherited_pair_is_refused(tmp_path):
    """The same probe, and each side also adds its own version of old-b (a line added), OURS after new-x and THEIRS before new-y
    (t353's placement): each side holds two versions of `## old-b`, the union three, so the merge made a copy; refused at the task
    section and at its fix round."""
    ours = FIX_BASE + fix_section("new-x", "Entirely unique X.") + fix_section("old-b", "Shared old text.\nOld B.\nOurs.")
    theirs = FIX_BASE + fix_section("old-b", "Shared old text.\nOld B.\nTheirs.") + fix_section("new-y", "Entirely unique Y.")
    union = union_of(tmp_path, FIX_BASE, ours, theirs)
    assert union.count("## old-b\n") == 3 and union.count("## old-a\n") == 1
    assert sorted(docunion.excess(FIX_BASE, ours, theirs, union)) == [("versions", "## old-b", 3, 2),
                                                                       ("versions", "### Fix round 1", 3, 2)]
    res = run_tool(tmp_path, FIX_BASE, ours, theirs, union)
    assert res.returncode == 1
    assert ("docunion: versions of one section (members of its cluster) 3 times in the union, at most 2 allowed: ## old-b"
            in res.stdout)


def test_a_similar_fix_round_under_another_task_is_not_a_version():
    """Task identity: two `### Fix round 1` bodies alike enough to be versions, under different tasks, are two sections."""
    a, b = fix_section("m7-a r1", "Same text.\nA."), fix_section("m7-b r1", "Same text.\nB.")
    assert docunion.excess("# Names\n\n", "# Names\n\n" + a, "# Names\n\n" + b, "# Names\n\n" + a + b) == []


def test_a_body_moved_under_another_heading_is_refused():
    """344f697a76's shape: the merge leaves a section's heading alone and puts another section's heading over its body."""
    a = "## m7-a r1\n\nAlpha one.\nAlpha two.\nAlpha three.\n\n"
    b = "## m7-b r1\n\nBeta one.\nBeta two.\nBeta three.\n\n"
    c = "## m7-c r1\n\nGamma one.\n\n"
    merged = HEAD + a + "## m7-b r1\n\n" + c + "## m7-a r1\n\nBeta one.\nBeta two.\nBeta three.\n\n"
    assert docunion.excess(HEAD + a, HEAD + a + b, HEAD + a + c, merged) == [("moved", "## m7-a r1", "## m7-b r1")]
    assert docunion.excess(HEAD + a, HEAD + a + b, HEAD + a + c, HEAD + a + b + c) == []


def test_one_boilerplate_heading_with_different_bodies_passes():
    """Two `### Fix round 1` sections that share less than half their body lines are two sections, not two versions."""
    fix = "### Fix round 1\n\n| Address | Name |\n|---|---|\n| `{0}1` | A |\n| `{0}2` | B |\n| `x` | C |\n\n"
    a, b = fix.format("a"), fix.format("b")
    ua, ub = (docunion.units(x)[0].split("\n") for x in (a, b))
    assert docunion.versions(ua, ub) is False
    assert docunion.excess(HEAD, HEAD + a, HEAD + b, HEAD + a + b) == []


def test_a_nested_copy_names_the_section_and_its_children():
    """A unit runs to the next heading of the same or a higher level, so a copied `##` with a `###` child is two copied units."""
    x = "## m7-x r1\n\nX.\n\n### Fix round 1\n\nFixed x.\n\n"
    a = "## m7-a r1\n\nA.\n\n"
    assert sorted(docunion.excess(HEAD, HEAD + x, HEAD + x + a, HEAD + x + a + x)) == [
        ("section", "## m7-x r1", 2, 1), ("section", "### Fix round 1", 2, 1)]


def test_blank_lines_and_trailing_spaces_do_not_split_a_unit():
    x = section("m7-x r1", "x1")
    spaced = x.replace("\n", "  \n\n")
    assert docunion.excess(HEAD, HEAD + x, HEAD + x, HEAD + x + spaced) == [("section", "### m7-x r1", 2, 1)]


def test_the_text_before_the_first_heading_is_one_unit():
    """It is one unit, like a section without a heading: its lines are not counted on their own, and it is never a cut copy."""
    pre = "Intro line.\n\n"
    assert docunion.units(pre + HEAD) == ["Intro line.", "# Naming\n## Names", "## Names"]
    assert docunion.excess("", pre, pre, pre + pre) == []
    assert docunion.excess("", pre + "B.\n", pre + "C.\n", pre + "B.\nC.\n") == []


def test_a_copy_already_on_a_side_is_not_counted():
    """A section THEIRS already holds twice (carried from a lane's merge) is the cleanup's business, not this merge's."""
    x = section("m7-x r1", "x1")
    assert docunion.excess(HEAD, HEAD + x, HEAD + x + x, HEAD + x + x) == []
    assert docunion.excess(HEAD, HEAD + x, HEAD + x + x, HEAD + x + x + x) == [("section", "### m7-x r1", 3, 2)]


def test_the_merge_bases_are_not_used():
    """The bound is the larger side alone: any BASE, and any further merge base, gives the same verdict."""
    x = section("m7-x r1", "x1")
    for bases in ((HEAD,), (HEAD + x + x + x,), (HEAD, HEAD + x)):
        assert docunion.excess(*bases[:1], HEAD + x, HEAD + x, HEAD + x + x, *bases[1:]) == [("section", "### m7-x r1", 2, 1)]


def test_usage_and_unreadable_input(tmp_path):
    res = subprocess.run([sys.executable, str(TOOL), "a", "b"], text=True, capture_output=True)
    assert res.returncode == 2 and "usage: docunion.py BASE OURS THEIRS UNION" in res.stderr
    res = subprocess.run([sys.executable, str(TOOL), *(str(tmp_path / n) for n in "abcd")], text=True, capture_output=True)
    assert res.returncode == 2 and "docunion: cannot read" in res.stderr


# --- real merges from their blobs (read from this repo's objects) --------------------------------------------------------------

def blob(sha):
    res = subprocess.run(["git", "-C", str(ROOT), "cat-file", "blob", sha], capture_output=True, text=True)
    if res.returncode:
        pytest.skip(f"object {sha} not in this clone")
    return res.stdout


def committed(rev, path):
    res = subprocess.run(["git", "-C", str(ROOT), "show", f"{rev}:{path}"], capture_output=True, text=True)
    if res.returncode:
        pytest.skip(f"{rev} not in this clone")
    return res.stdout


# The stages `git merge-tree --write-tree FIRST-PARENT SECOND-PARENT` gives for docs/naming.md (base, ours, theirs).
UNION_MERGES = {
    "42fe69e015": ("3c5b5a53b549bd1b982bf492f55665360a89abc4", "2eaf1837dfdbc6125ab9adb8588cfbbfd6023462",
                   "86d85d4dae0303012b0161cbea79175855be3a4e"),
    "8aaec1e227": ("4c4100b87b2701f38d627875b2304fb8124ee957", "f46306a9a97df470cd257b16648b19fedd56ecc8",
                   "dd9a12501e50fce5b4125041fed8bd6569281414"),
    "e0af70ba6b": ("3cf24cbce6c3fde0cb35dc150312fe5de13536c2", "6055bb9d72fb57372169319d3367dc879c105faa",
                   "b49fefb7c9f93916baac21dca207b0acf76e97cb"),
}


def test_t353_reconstructed_is_refused(tmp_path):
    """42fe69e015 (t353, master df531658be + lane4 d942d41820): the union is the committed file byte for byte; it kept
    `### m7-stgapply38 r1` once in full and once as its heading alone."""
    union = union_of(tmp_path, *(blob(s) for s in UNION_MERGES["42fe69e015"]))
    assert union == committed("42fe69e015", "docs/naming.md")
    res = run_tool(tmp_path, *(blob(s) for s in UNION_MERGES["42fe69e015"]), union)
    assert res.returncode == 1
    assert res.stdout.splitlines() == [
        "docunion: versions of one section (members of its cluster) 2 times in the union, at most 1 allowed: "
        "### m7-stgapply38 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)",
        "docunion: REFUSED: 1 section(s) copied by the union"]


def test_todays_other_union_copies_are_refused(tmp_path):
    """8aaec1e227 (lane3 stgapply43: the stgapply38 copy 2 -> 3) and e0af70ba6b (t360: stgapply43 kept from both sides)."""
    head38 = "### m7-stgapply38 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)"
    stages = [blob(s) for s in UNION_MERGES["8aaec1e227"]]
    assert sorted(docunion.excess(*stages, union_of(tmp_path, *stages))) == [("section", head38, 2, 1), ("versions", head38, 3, 2)]
    stages = [blob(s) for s in UNION_MERGES["e0af70ba6b"]]
    union = union_of(tmp_path, *stages)
    assert union == committed("e0af70ba6b", "docs/naming.md")
    assert docunion.excess(*stages, union) == [("versions", "### m7-stgapply43 r1: new 2-copy family names", 2, 1)]


def test_the_two_historical_false_refusals_now_pass(tmp_path):
    """m7-uniondup1 r1 named two merges the line rule refused with no section copied: 2d55c726b0 (`### Fix round 1` new on both
    sides) and 15cbdee8b8 (one `arg0` -> `rec` row in two tasks' tables), both clean naming-log.md merges with one merge base: the
    blobs are the base, both parents and `git merge-tree --write-tree`'s result (2d55c726b0's committed file differs: hand edits)."""
    stages = [blob(s) for s in ("aecbfcf4c7cbed17ef5c555929c7848f798171d7", "4da65dea4f73a0fbfbb4c81d00fa1b71cbbcc841",
                                "08941160481fc97ac791a5d0493ec069a37e2a82", "70c4afeab5cdf80d47ceb793f615e1573b97a982")]
    assert stages[3].count("### Fix round 1") > max(stages[1].count("### Fix round 1"), stages[2].count("### Fix round 1"))
    assert docunion.excess(*stages) == []
    base, ours, theirs, merged = (blob(s) for s in ("49f5f34b4d639bc51bbf7757df3677e68db96ce1",
                                                     "eb41ea84b7b3000f3efc0fdcd96be4e5c3b64923",
                                                     "94eb851c11a1c3a35a13b2a2e22b8db246f7a49d",
                                                     "a1012b65eb97f078fd36db927a4868d2976145db"))
    assert merged == committed("15cbdee8b8", "docs/naming-log.md")
    assert docunion.excess(base, ours, theirs, merged) == []


def test_a_section_under_another_parent_is_not_moved(tmp_path):
    """f75b2088b2's shape: OURS appends `## m7-y r1`, THEIRS a `### m7-x` under its last `## m7-a r1`; the merge puts `### m7-x`
    after `## m7-y r1`, so its parent changes but nothing is copied or lost: passes."""
    a = "## m7-a r1\n\nAlpha.\n\n"
    x = "### m7-x\n\nX one.\nX two.\nX three.\n\n"
    y = "## m7-y r1\n\nWhy.\n\n"
    assert docunion.excess(HEAD + a, HEAD + a + y, HEAD + a + x, HEAD + a + y + x) == []


def test_344f697a76_reconstructed_is_refused(tmp_path):
    """344f697a76 (lane4 stgapply11, a clean naming-log.md merge with two merge bases; the merge-tree result is the committed file):
    `## m7-mainname14 r1` kept as its heading alone, a stray `## m7-fnname10 r1` over its body. The heading-count rule refused it
    only through fnname10's two versions already on OURS; the cluster count alone passes it, the moved-body check refuses it."""
    stages = [blob(s) for s in ("dfdc9c5a9343cc5288aee2f7fbccf59c6134fde7", "5a57bc6490b788333cf554224de7be8cb6684b0a",
                                "015a5239ac57f5004b84fa7c9bf007fa2690d1ce", "f89307eb04f785ba56eefb7e49a0d11113ba44b2",
                                "1ec9d97621579156d822f291eae24b0f4e17985c")]
    assert stages[3] == committed("344f697a76", "docs/naming-log.md")
    assert docunion.excess(*stages) == [("moved", "## m7-fnname10 r1", "## m7-mainname14 r1")]


# --- mergetip.sh ----------------------------------------------------------------------------------------------------------------

def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Docunion test")
    git(r, "config", "user.email", "docunion@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py"):
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "docs").mkdir()
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def merge(r, fake, path, base, ours, theirs):
    doc = r / path
    doc.write_text(base)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    doc.write_text(theirs)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    doc.write_text(ours)
    git(r, "commit", "-qam", "master")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


@pytest.mark.parametrize("path", ["docs/naming.md", "docs/naming-log.md"])
def test_mergetip_merges_a_clean_union(repo, path):
    r, fake = repo
    base = HEAD + section("m7-a r1", "a1")
    res = merge(r, fake, path, base, base + section("m7-b r1", "b1"), base + section("m7-c r1", "c1"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")
    text = (r / path).read_text()
    assert [text.count(f"### m7-{n} r1") for n in "abc"] == [1, 1, 1] and "| `b1` |" in text and "| `c1` |" in text
    assert "both sides' rows kept (union)" in git(r, "log", "-1", "--format=%b")


@pytest.mark.parametrize("path", ["docs/naming.md", "docs/naming-log.md"])
def test_mergetip_refuses_a_union_that_copies_a_section(repo, path):
    r, fake = repo
    base = HEAD + section("m7-a r1", "a1")
    x = section("m7-x r1", "x1")
    res = merge(r, fake, path, base, base + x + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x)
    assert res.returncode == 1, res.stdout + res.stderr
    assert (f"MERGE CONFLICT in lane: {path} (the union merge copies a section or a row: tools/orch/docunion.py; see "
            in res.stdout and "merge left open for the orchestrator)" in res.stdout)
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", path)
    assert "<<<<<<<" in (r / path).read_text()
    assert git(r, "log", "-1", "--format=%s") == "master"
    assert "docunion: section 2 times in the union, at most 1 allowed: ### m7-x r1" in (r / ".team/orch/mergetip.log").read_text()


def test_mergetip_refuses_a_clean_merge_that_copies_a_section(repo):
    """No conflict: both sides add the same section, ours after the first section, theirs after the second; Git keeps both."""
    r, fake = repo
    path = "docs/naming-log.md"
    a, b, x = section("m7-a r1", "a1"), section("m7-b r1", "b1", "b2", "b3"), section("m7-x r1", "x1")
    res = merge(r, fake, path, HEAD + a + b, HEAD + a + x + b, HEAD + a + b + x)
    assert res.returncode == 1, res.stdout + res.stderr
    assert (f"MERGE CONFLICT in lane: {path} (the merge copies a section or a row: tools/orch/docunion.py; see " in res.stdout
            and "merge left staged for the orchestrator)" in res.stdout)
    assert (r / ".git/MERGE_HEAD").exists() and not git(r, "ls-files", "-u", path)
    assert (r / path).read_text().count("### m7-x r1") == 2
    assert git(r, "log", "-1", "--format=%s") == "master"


def test_mergetip_merges_a_clean_merge_of_different_sections(repo):
    """Passing control of the post-merge check: each side adds its own section at a different place, no conflict."""
    r, fake = repo
    path = "docs/naming-log.md"
    a, b = section("m7-a r1", "a1"), section("m7-b r1", "b1", "b2", "b3")
    x, y = section("m7-x r1", "x1"), section("m7-y r1", "y1")
    res = merge(r, fake, path, HEAD + a + b, HEAD + a + x + b, HEAD + a + b + y)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / path).read_text() == HEAD + a + x + b + y
