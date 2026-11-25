"""tools/orch/docunion.py and its two calls in tools/orch/mergetip.sh (m7-uniondup1): a merge of docs/naming.md or docs/naming-log.md
may hold no section more often than OURS and THEIRS allow (by section since m7-uniondup1fix r1). t353 (2026-11-24, merged as
42fe69e015) put `### m7-stgapply38 r1` into docs/naming.md a second time through `git merge-file --union`; clean three-way merges
copied naming-log.md sections. Unit cases on texts (the m7-uniondup1 r1 review's two probes among them), today's real copies and
the two historical false refusals from their real blobs (read from this repo's objects), and tmp repos with fake build tools
(configure.py, ninja and make are no-ops) for mergetip. m7-uniondup3: `--resolve` keeps OURS' copy of a moved section (t393, t400,
t402, finished by hand: their real stages resolve to the committed file, or to master's layout), and mergetip resolves every other
conflicted file before it stops, listing the refused ones in one line. m7-uniondup4: a heading path held more often than either side,
over text that is no side's unit at that path, is refused (bbc2c7eafe, a clean `merge=union` naming-log.md merge, synthetic and from
its real blobs), and mergetip checks clean claims.md merges with docunion too. Nothing here needs game data."""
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


def union_of(tmp_path, base, ours, theirs, algorithm=None):
    (tmp_path / "b").write_text(base)
    (tmp_path / "o").write_text(ours)
    (tmp_path / "t").write_text(theirs)
    how = [f"--diff-algorithm={algorithm}"] if algorithm else []
    subprocess.run(["git", "merge-file", "--union", *how, str(tmp_path / "o"), str(tmp_path / "b"), str(tmp_path / "t")], check=True)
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
    assert res.returncode == 2 and "usage: docunion.py [--resolve OUT] BASE OURS THEIRS UNION" in res.stderr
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


def test_the_earlier_union_copies_under_resolve(tmp_path):
    """m7-uniondup3 on the m7-uniondup1 cases: t353 (42fe69e015, the stray heading) and t360 (e0af70ba6b, the lane's 12-line
    version inside master's 18 lines) resolve to one copy; 8aaec1e227 (OURS already held the section twice) is not resolved."""
    for rev, head in (("42fe69e015", "### m7-stgapply38 r1"), ("e0af70ba6b", "### m7-stgapply43 r1")):
        stages = [blob(s) for s in UNION_MERGES[rev]]
        text, notes, refusals = docunion.resolve(*stages[1:], union_of(tmp_path, *stages))
        assert refusals == [] and text is not None and docunion.excess(*stages, text) == []
        assert text.count(head) == 1 and notes[0].startswith(f"docunion: moved section {head}")
    stages = [blob(s) for s in UNION_MERGES["8aaec1e227"]]
    assert docunion.resolve(*stages[1:], union_of(tmp_path, *stages)) == (None, [], [])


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



# --- a stray heading over no side's text (m7-uniondup4) ------------------------------------------------------------------------

def stray_heading_stages(head=HEAD):
    """bbc2c7eafe's shape, synthetic (shrunk from its real stages with every line renamed, then given readable names): BASE has
    `## m7-s r1` and `## m7-x r1` with a block W after x's line; OURS (master) moved x above s and gave W a heading of its own,
    `## m7-y r1` (a double blank line under it, as the real file had); THEIRS (the lane) still has W under x, with a stray heading
    `## m7-z r1` alone above x (an earlier merge's leftover, like stgapply68's). Git's union (histogram diff, as merge-ort uses)
    keeps x at OURS' place, leaves y and z as headings alone and puts W under a second `## m7-x r1`: a version of THEIRS' x, so
    neither the cluster count nor the moved-body check sees it."""
    s = "## m7-s r1\nS line 1.\nS line 2.\nS line 3.\n\n"
    x = "## m7-x r1\n\nX line 1.\n\n"
    return (head + s + x + "W line 1.\n", head + x + s + "## m7-y r1\n\n\nW line 1.\n",
            head + s + "## m7-z r1\n" + x + "W line 1.\n")


def test_a_stray_heading_over_no_sides_text_is_refused(tmp_path):
    base, ours, theirs = stray_heading_stages()
    union = union_of(tmp_path, base, ours, theirs, "histogram")
    assert union == HEAD + "## m7-x r1\n\nX line 1.\n\n## m7-s r1\nS line 1.\nS line 2.\nS line 3.\n\n" \
        "## m7-y r1\n## m7-z r1\n## m7-x r1\n\n\nW line 1.\n"
    assert docunion.excess(base, ours, theirs, union) == [("heading", "## m7-x r1", 2, 1)]
    text, notes, refusals = docunion.resolve(ours, theirs, union)
    assert text is None and refusals == [
        "docunion: cannot resolve the moved section ## m7-x r1: 1 THEIRS line(s) not in OURS' copy, first: W line 1."]
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1 and res.stdout.splitlines()[0] == (
        "docunion: heading (its path) 2 times in the union, at most 1 allowed: ## m7-x r1")


def test_one_boilerplate_heading_from_both_sides_under_one_parent_passes():
    """The heading-path count's passing control: each side adds its own `### Notes` under one task; each merged unit is a side's."""
    task = "## m7-a r1\n\nAlpha.\n\n"
    a, b = "### Notes\n\nOne note.\n\n", "### Notes\n\nAnother note.\n\n"
    assert docunion.excess(HEAD + task, HEAD + task + a, HEAD + task + b, HEAD + task + a + b) == []


def test_bbc2c7eafe_reconstructed_is_refused():
    """bbc2c7eafe (decomp mainname29, 2026-11-25; one merge base 8aa9f0d982): Git's clean `merge=union` merge of naming-log.md,
    the committed file byte for byte, kept a stray second `## m7-stgapply65 r1` over stgapply68's body; docunion passed it until
    m7-uniondup4. --resolve refuses it (stgapply68's lines are not in OURS' stgapply65)."""
    base, ours, theirs, merged = (committed(r, "docs/naming-log.md") for r in ("8aa9f0d982", "bbc2c7eafe^1", "bbc2c7eafe^2",
                                                                                 "bbc2c7eafe"))
    assert docunion.excess(base, ours, theirs, merged) == [("heading", "## m7-stgapply65 r1", 2, 1)]
    text, _, refusals = docunion.resolve(ours, theirs, merged)
    assert text is None and len(refusals) == 1 and refusals[0].startswith(
        "docunion: cannot resolve the moved section ## m7-stgapply65 r1: 45 THEIRS line(s) not in OURS' copy")

# --- --resolve: a moved section (m7-uniondup3) ----------------------------------------------------------------------------------

def run_resolve(tmp_path, base, ours, theirs, union):
    out = tmp_path / "resolved"
    if out.exists():
        out.unlink()
    paths = []
    for i, text in enumerate((base, ours, theirs, union)):
        p = tmp_path / f"r{i}"
        p.write_text(text)
        paths.append(str(p))
    res = subprocess.run([sys.executable, str(TOOL), "--resolve", str(out), *paths], text=True, capture_output=True)
    return res, (out.read_text() if out.exists() else None)


def test_resolve_an_identical_moved_section(tmp_path):
    """The section identical on both sides at different places (t393's and t400's shape): OURS' copy stays at OURS' place,
    THEIRS' copy goes, THEIRS' new section stays."""
    base = HEAD + section("m7-a r1", "a1")
    x, b, c = section("m7-x r1", "x1", "x2"), section("m7-b r1", "b1"), section("m7-c r1", "c1")
    ours, theirs = base + x + b, base + c + x
    union = union_of(tmp_path, base, ours, theirs)
    assert union.count("### m7-x r1") == 2
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert text == base + x + b[:-1] + c  # the union's own text, less THEIRS' copy (the union drops the blank line before c)
    assert res.stdout.splitlines() == [
        "docunion: moved section ### m7-x r1: kept OURS' copy at OURS' place, dropped 1 other copy(ies) (every THEIRS line in "
        "OURS' copy)", f"docunion: ok after resolving the moved section(s) (written to {tmp_path / 'resolved'})"]
    assert docunion.excess(base, ours, theirs, text) == []


def test_resolve_drops_a_superseded_row(tmp_path):
    """THEIRS' copy still has the old proposal row for addresses OURS' copy has an applied row for (t400/t402: family 426): the
    row is dropped and printed; OURS' row stays."""
    base = HEAD + section("m7-a r1", "a1")
    old = "| `st13 0x801011FC` | `Stg_old` (proposal, not renamed) | func | m7-x r1, proposed |\n"
    new = "| `st13 0x801011FC` | `Stg_new` | func | m7-x r1, applied |\n"
    x_ours, x_theirs = section("m7-x r1", "x1") + new, section("m7-x r1", "x1") + old
    ours, theirs = base + x_ours + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x_theirs
    union = union_of(tmp_path, base, ours, theirs)
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert "Stg_new" in text and "Stg_old" not in text and text.count("### m7-x r1") == 1 and "| `c1` |" in text
    assert text.index("### m7-x r1") < text.index("### m7-b r1")
    assert f"docunion: dropped superseded row (OURS has a row for `st13 0x801011FC`): {old.strip()}" in res.stdout.splitlines()


def test_resolve_refuses_a_theirs_only_row(tmp_path):
    """THEIRS' copy holds a row for addresses OURS' copy lacks: refused as before, nothing written, the line named."""
    base = HEAD + section("m7-a r1", "a1")
    ours = base + section("m7-x r1", "x1") + section("m7-b r1", "b1")
    theirs = base + section("m7-c r1", "c1") + section("m7-x r1", "x1", "x9")
    union = union_of(tmp_path, base, ours, theirs)
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1 and text is None
    assert res.stdout.splitlines() == [
        "docunion: versions of one section (members of its cluster) 2 times in the union, at most 1 allowed: ### m7-x r1",
        "docunion: cannot resolve the moved section ### m7-x r1: 1 THEIRS line(s) not in OURS' copy, first: "
        "| `x9` | `Name_x9` | func | m7-x r1 |",
        "docunion: REFUSED: 1 section(s) copied by the union"]


def test_resolve_refuses_a_theirs_only_prose_line(tmp_path):
    """A THEIRS-only line that is no table row (prose) refuses too; so does a row whose first cell OURS lacks in that section."""
    base = HEAD + section("m7-a r1", "a1")
    x = section("m7-x r1", "x1")
    ours, theirs = base + x + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x + "A note only the lane wrote.\n\n"
    res, text = run_resolve(tmp_path, base, ours, theirs, union_of(tmp_path, base, ours, theirs))
    assert res.returncode == 1 and text is None
    assert "first: A note only the lane wrote." in res.stdout


def escaped_pipe_sides(ours_cell, theirs_cell):
    """The review's probe (m7-uniondup3 r1, P2), synthetic: OURS has sections A, X, B and THEIRS A, C, X; both X copies share
    their prose; OURS' X row and THEIRS' X row have first cells holding an escaped pipe. The merged file holds A, X, B, C, X
    (each side's X at its own place), as the review built it."""
    base = "# Names\n\n"
    a, b, c = (f"## {n}\n\nText {n}.\n\n" for n in "ABC")
    x = "## X\n\nShared explanation.\n\n| Address | Name |\n|---|---|\n"
    xo, xt = x + f"| {ours_cell} | Ours |\n\n", x + f"| {theirs_cell} | Theirs only |\n\n"
    return base, base + a + xo + b, base + a + c + xt, base + a + xo + b + c + xt


def test_resolve_refuses_distinct_first_cells_after_an_escaped_pipe(tmp_path):
    """`a` \\| `b` and `a` \\| `c` are different first cells (the pipe is escaped, no delimiter): THEIRS' row is no superseded
    row, so the moved section is refused and nothing is written (it was dropped as superseded before the fix)."""
    base, ours, theirs, union = escaped_pipe_sides(r"`addr_a` \| `addr_b`", r"`addr_a` \| `addr_c`")
    assert ("versions", "## X", 2, 1) in docunion.excess(base, ours, theirs, union)
    assert docunion.resolve(ours, theirs, union)[0] is None
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1 and text is None
    assert "docunion: cannot resolve the moved section ## X: 1 THEIRS line(s) not in OURS' copy, first: " \
        r"| `addr_a` \| `addr_c` | Theirs only |" in res.stdout.splitlines()
    assert "superseded" not in res.stdout


def test_resolve_drops_a_superseded_row_with_the_same_escaped_first_cell(tmp_path):
    """The same first cell with an escaped pipe on both sides: THEIRS' row is superseded by OURS' and dropped, as before."""
    cell = r"`addr_a` \| `addr_b`"
    base, ours, theirs, union = escaped_pipe_sides(cell, cell)
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert text.count("## X") == 1 and "| Ours |" in text and "Theirs only" not in text and "## C" in text
    assert text.index("## X") < text.index("## B")
    assert f"docunion: dropped superseded row (OURS has a row for {cell}): | {cell} | Theirs only |" in res.stdout.splitlines()
    assert docunion.excess(base, ours, theirs, text) == []


def test_resolve_the_stray_heading(tmp_path):
    """t353's shape (42fe69e015): the section once in full at OURS' place and once as its heading alone: the heading goes."""
    x = section("m7-x r1", "x1", "x2")
    y = section("m7-y r1", "y1")
    base, ours, theirs = HEAD, HEAD + x, HEAD + x + y
    union = HEAD + x + y + "### m7-x r1\n\n"
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert text == HEAD + x + y


def test_resolve_the_stray_heading_at_ours_place(tmp_path):
    """t393's shape (71c6d7b878, a clean merge): the section in full at THEIRS' place and as its heading alone at OURS' place:
    OURS' text goes in at OURS' place (the heading's), the full copy at THEIRS' place goes."""
    a, b, x, y = (section(f"m7-{n} r1", f"{n}1") for n in "abxy")
    base = HEAD + a + b
    ours, theirs = HEAD + a + b + x, HEAD + a + x + b + y
    union = HEAD + a + x + b + "### m7-x r1\n\n" + y
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0, res.stdout + res.stderr
    assert text == HEAD + a + b + x + y


def test_resolve_writes_an_ok_union_unchanged_and_leaves_other_copies(tmp_path):
    """An ok union is written as it is; a copy that is not one per side (OURS already holds the section twice: 8aaec1e227's shape)
    is not resolved."""
    base = HEAD + section("m7-a r1", "a1")
    ours, theirs = base + section("m7-b r1", "b1"), base + section("m7-c r1", "c1")
    union = union_of(tmp_path, base, ours, theirs)
    res, text = run_resolve(tmp_path, base, ours, theirs, union)
    assert res.returncode == 0 and text == union and res.stdout.strip() == "docunion: ok (no section copied by the union)"
    x = section("m7-x r1", "x1")
    ours, theirs = base + x + x + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x + x
    res, text = run_resolve(tmp_path, base, ours, theirs, union_of(tmp_path, base, ours, theirs))
    assert res.returncode == 1 and text is None
    assert "docunion: nothing to resolve (no heading held once by each side and more often by the merge)" in res.stdout


# The three merges the orchestrator finished by hand (m7-uniondup3), from their blobs: (stage 1 or the merge bases, ours, theirs,
# what Git made of the file, the committed file). 05c7247f86 and 267a75d445 conflicted (Git's stage 1; the file is the union);
# 71c6d7b878 merged clean (two merge bases; the file is `git merge-tree --write-tree`'s).
HAND_MERGES = {
    "05c7247f86": (("95d44ff31cbbfe3b933449b16d9e5305047d55a2",), "d885fab6ae2e4b1d2b3c5f7d106b394a2691de87",
                   "36e0fe9443fd10bf5ddcf2cfd6aa12f06330c4c3", None, "b6025bf3630b6ca6240c07accd47cd1348b96a7b"),
    "267a75d445": (("2c8e365b346d971800aecaa0d41a7e6016373bf1",), "b6025bf3630b6ca6240c07accd47cd1348b96a7b",
                   "48159212ab204174369da1a08b28eb8daea296d2", None, "4ff1064e256dad6528c16e3634f80cf93196878f"),
    "71c6d7b878": (("fffbbca2e094877a5518ce94134e175cbedf948d", "82a8db4e8fd686a1c65786034142476a23c0437e"),
                   "fc10df3b0bc4d3c28a8957a0aef72bc0317af75e", "215b81df590c6315ecb3d096be4eb358415fe1c0",
                   "03bc7166577cf26bb981b33c02c88ca294fa2a22", "941dafba552ce390a831d6453236459498f83b63"),
}


def hand_merge(tmp_path, rev):
    bases, o, t, merged, done = HAND_MERGES[rev]
    bases, ours, theirs, done = [blob(b) for b in bases], blob(o), blob(t), blob(done)
    merged = blob(merged) if merged else union_of(tmp_path, bases[0], ours, theirs)
    return bases, ours, theirs, merged, done


@pytest.mark.parametrize("rev", ["05c7247f86", "267a75d445"])
def test_the_hand_finished_unions_resolve_to_the_committed_file(tmp_path, rev):
    """t400 (05c7247f86, `### m7-promo2 r1`) and t402 (267a75d445, `### m7-stgfamsw2 r1` with family 426's superseded proposal
    row): the resolution is the committed file byte for byte."""
    bases, ours, theirs, union, done = hand_merge(tmp_path, rev)
    assert docunion.excess(*bases, ours, theirs, union)
    text, notes, refusals = docunion.resolve(ours, theirs, union)
    assert refusals == [] and text == done
    assert docunion.excess(bases[0], ours, theirs, text, *bases[1:]) == []
    rows = [n for n in notes if n.startswith("docunion: dropped superseded row")]
    if rev == "267a75d445":
        assert len(rows) == 1 and "`Stg_actor_anim_then_return_to_chase`; `Stg_actor_anim_then_return_to_chase_b` (the suffix rule) " \
            "(proposal, not renamed)" in rows[0]
    else:
        assert rows == []


def test_the_hand_finished_clean_merge_resolves_to_masters_layout(tmp_path):
    """t393 (71c6d7b878): the clean merge kept `## m7-mainname27 r1` in full at the lane's place and its heading alone at master's.
    The resolution keeps master's place, so it is master's file plus the lane's new `## m7-mainname28 r1` and nothing else; the
    orchestrator had kept the lane's place instead (the one difference: the same 28 lines sit 155 lines apart)."""
    bases, ours, theirs, merged, done = hand_merge(tmp_path, "71c6d7b878")
    text, notes, refusals = docunion.resolve(ours, theirs, merged)
    assert refusals == [] and text is not None and docunion.excess(bases[0], ours, theirs, text, bases[1]) == []
    assert text.startswith(ours) and text[len(ours):].lstrip("\n").startswith("## m7-mainname28 r1\n")
    assert text[len(ours):].count("\n## ") + text[len(ours):].startswith("## ") <= 1
    assert sorted(x for x in text.split("\n") if x) == sorted(x for x in done.split("\n") if x)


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
def test_mergetip_resolves_a_union_that_copies_a_moved_section(repo, path):
    """m7-uniondup3: the identical section at different places on the two sides; the union keeps it twice, mergetip keeps OURS'
    copy at OURS' place and commits (before, the orchestrator finished t400 and t402 this way by hand)."""
    r, fake = repo
    base = HEAD + section("m7-a r1", "a1")
    x = section("m7-x r1", "x1")
    ours, theirs = base + x + section("m7-b r1", "b1"), base + section("m7-c r1", "c1") + x
    res = merge(r, fake, path, base, ours, theirs)
    assert res.returncode == 0, res.stdout + res.stderr
    text = (r / path).read_text()
    assert text == ours[:-1] + section("m7-c r1", "c1")  # the union itself drops the blank line between b and c
    body = git(r, "log", "-1", "--format=%b")
    assert "both sides' rows kept (union). Moved section(s) resolved to master's copy at master's place" in body
    assert "  moved section ### m7-x r1: kept OURS' copy at OURS' place" in body


@pytest.mark.parametrize("path", ["docs/naming.md", "docs/naming-log.md"])
def test_mergetip_refuses_a_union_that_copies_a_section(repo, path):
    """THEIRS' moved copy holds a row OURS' copy lacks (another address): still refused, Git's conflict left open."""
    r, fake = repo
    base = HEAD + section("m7-a r1", "a1")
    res = merge(r, fake, path, base, base + section("m7-x r1", "x1") + section("m7-b r1", "b1"),
                base + section("m7-c r1", "c1") + section("m7-x r1", "x1", "x9"))
    assert res.returncode == 1, res.stdout + res.stderr
    assert (f"MERGE CONFLICT in lane: {path} (the union merge copies a section or a row: tools/orch/docunion.py; see "
            in res.stdout and "merge left open for the orchestrator)" in res.stdout)
    assert res.stdout.splitlines()[-1].startswith(f"MERGE CONFLICT in lane: 1 file(s) left for the orchestrator: {path} (")
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", path)
    assert "<<<<<<<" in (r / path).read_text()
    assert git(r, "log", "-1", "--format=%s") == "master"
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "docunion: versions of one section (members of its cluster) 2 times in the union, at most 1 allowed: ### m7-x r1" in log
    assert "docunion: cannot resolve the moved section ### m7-x r1: 1 THEIRS line(s) not in OURS' copy, first: | `x9` |" in log


def test_mergetip_resolves_a_clean_merge_that_copies_a_moved_section(repo):
    """No conflict: both sides add the same section, ours after the first section, theirs after the second; Git keeps both.
    Resolved to OURS' copy at OURS' place and committed."""
    r, fake = repo
    path = "docs/naming-log.md"
    a, b, x = section("m7-a r1", "a1"), section("m7-b r1", "b1", "b2", "b3"), section("m7-x r1", "x1")
    res = merge(r, fake, path, HEAD + a + b, HEAD + a + x + b, HEAD + a + b + x)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / path).read_text() == HEAD + a + x + b
    assert f"{path}: moved section(s) resolved to master's copy at master's place" in git(r, "log", "-1", "--format=%b")


def test_mergetip_refuses_a_clean_merge_that_copies_a_section(repo):
    """The clean-merge shape with a THEIRS-only line in its copy: refused, the merge left staged."""
    r, fake = repo
    path = "docs/naming-log.md"
    a, b = section("m7-a r1", "a1"), section("m7-b r1", "b1", "b2", "b3")
    res = merge(r, fake, path, HEAD + a + b, HEAD + a + section("m7-x r1", "x1") + b, HEAD + a + b + section("m7-x r1", "x1", "x9"))
    assert res.returncode == 1, res.stdout + res.stderr
    assert (f"MERGE CONFLICT in lane: {path} (the merge copies a section or a row: tools/orch/docunion.py; see " in res.stdout
            and "merge left staged for the orchestrator)" in res.stdout)
    assert (r / ".git/MERGE_HEAD").exists() and not git(r, "ls-files", "-u", path)
    assert (r / path).read_text().count("### m7-x r1") == 2
    assert git(r, "log", "-1", "--format=%s") == "master"


def test_mergetip_keeps_going_and_lists_every_refused_file(repo):
    """m7-uniondup3 (t402 left functest.h unmerged behind a refused naming.md): three conflicted files, one refused by docunion,
    one with no resolver here, one docs/claims.md union that passes. The claims union is staged; one last line names both refused
    files."""
    r, fake = repo
    claims = "| lane | scope | state |\n|---|---|---|\n| decomp | a | done |\n"
    for name, text in (("docs/claims.md", claims), ("docs/other.md", "one\n")):
        (r / name).write_text(text)
    base = HEAD + section("m7-a r1", "a1")
    (r / "docs/naming.md").write_text(base)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    (r / "docs/claims.md").write_text(claims + "| lane | c | open |\n")
    (r / "docs/other.md").write_text("theirs\n")
    (r / "docs/naming.md").write_text(base + section("m7-c r1", "c1") + section("m7-x r1", "x1", "x9"))
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    (r / "docs/claims.md").write_text(claims + "| decomp | b | open |\n")
    (r / "docs/other.md").write_text("ours\n")
    (r / "docs/naming.md").write_text(base + section("m7-x r1", "x1") + section("m7-b r1", "b1"))
    git(r, "commit", "-qam", "master")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    res = subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                         stdin=subprocess.DEVNULL)
    assert res.returncode == 1, res.stdout + res.stderr
    lines = res.stdout.splitlines()
    assert lines[-1].startswith("MERGE CONFLICT in lane: 2 file(s) left for the orchestrator: ")
    assert sorted(lines[-1].split(": ", 2)[2].split(" (")[0].split()) == ["docs/naming.md", "docs/other.md"]
    assert sum(x.startswith("MERGE CONFLICT in lane: docs/") for x in lines) == 2
    assert sorted(git(r, "diff", "--name-only", "--diff-filter=U").split()) == ["docs/naming.md", "docs/other.md"]
    assert (r / "docs/claims.md").read_text() == claims + "| decomp | b | open |\n| lane | c | open |\n"
    assert git(r, "diff", "--cached", "--name-only", "--", "docs/claims.md") == "docs/claims.md"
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


# --- mergetip.sh: clean `merge=union` merges (m7-uniondup4) --------------------------------------------------------------------

CLAIMS_HEAD = "# Claims\n\nWho works on what.\n\n| lane | scope | state |\n|---|---|---|\n| decomp | a | done |\n\n"


def union_attributes(r):
    """The repo's own .gitattributes lines: Git merges naming-log.md and claims.md as a union, so their clean merges copy too."""
    (r / ".gitattributes").write_text("docs/claims.md merge=union\ndocs/naming-log.md merge=union\n")
    git(r, "add", ".gitattributes")
    git(r, "commit", "-qm", "attributes")


@pytest.mark.parametrize("path,head", [("docs/naming-log.md", HEAD), ("docs/claims.md", CLAIMS_HEAD)])
def test_mergetip_refuses_a_clean_union_merge_with_a_stray_heading(repo, path, head):
    """bbc2c7eafe's shape through Git's own clean merge: no conflict, the stray `## m7-x r1` refused and the merge left staged."""
    r, fake = repo
    union_attributes(r)
    res = merge(r, fake, path, *stray_heading_stages(head))
    assert res.returncode == 1, res.stdout + res.stderr
    assert (f"MERGE CONFLICT in lane: {path} (the merge copies a section or a row: tools/orch/docunion.py; see " in res.stdout
            and "merge left staged for the orchestrator)" in res.stdout)
    assert (r / ".git/MERGE_HEAD").exists() and not git(r, "ls-files", "-u", path)
    assert (r / path).read_text().count("## m7-x r1") == 2
    assert git(r, "log", "-1", "--format=%s") == "master"
    assert "docunion: heading (its path) 2 times in the union, at most 1 allowed: ## m7-x r1" in (
        r / ".team/orch/mergetip.log").read_text()


def test_mergetip_resolves_a_clean_claims_merge_that_copies_a_moved_section(repo):
    """claims.md gets docunion on a clean merge too: the same text section at two places is resolved to OURS' copy at OURS' place,
    the resolved table passes claimslint, and the merge commits."""
    r, fake = repo
    union_attributes(r)
    path = "docs/claims.md"
    a, b = "## Notes a\n\nAlpha.\n\n", "## Notes b\n\nB one.\nB two.\nB three.\n\n"
    x = "## Notes x\n\nX one.\n\n"
    res = merge(r, fake, path, CLAIMS_HEAD + a + b, CLAIMS_HEAD + a + x + b, CLAIMS_HEAD + a + b + x)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / path).read_text() == CLAIMS_HEAD + a + x + b
    assert f"{path}: moved section(s) resolved to master's copy at master's place" in git(r, "log", "-1", "--format=%b")


def test_mergetip_merges_a_clean_claims_merge_of_new_rows(repo):
    """Passing control: each side adds its own row (the union keeps both, no section copied)."""
    r, fake = repo
    union_attributes(r)
    path = "docs/claims.md"
    tail = "\nNotes after the table.\n"
    base = CLAIMS_HEAD.rstrip("\n") + "\n"
    res = merge(r, fake, path, base + tail, base + "| lane4 | b | open |\n" + tail, base + "| lane6 | c | open |\n" + tail)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / path).read_text() == base + "| lane4 | b | open |\n| lane6 | c | open |\n" + tail
