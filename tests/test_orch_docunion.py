"""tools/orch/docunion.py and its two calls in tools/orch/mergetip.sh (m7-uniondup1): a merge of docs/naming.md or docs/naming-log.md
may hold no heading or line more often than OURS and THEIRS allow. t353 (2026-11-24, merged as 42fe69e015) put `### m7-stgapply38 r1`
into docs/naming.md twice through `git merge-file --union`; clean three-way merges copied naming-log.md sections. Unit cases on texts,
the t353 case from its real stage blobs (read from this repo's objects), and tmp repos with fake build tools (configure.py, ninja and
make are no-ops) for mergetip. Nothing here needs game data."""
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
    assert "docunion: heading 2 times in the union, at most 1 allowed: ### m7-x r1" in res.stdout
    assert "docunion: line 2 times in the union, at most 1 allowed: | `x1` | `Name_x1` | func | m7-x r1 |" in res.stdout
    assert res.stdout.rstrip().endswith("line(s) copied by the union")


def test_a_union_that_copies_a_row_is_refused(tmp_path):
    """One duplicated row, no heading: ours adds r1 then x, theirs y then r1."""
    base = HEAD + "| `a` | A |\n"
    ours, theirs = base + "| `r1` | R1 |\n| `x` | X |\n", base + "| `y` | Y |\n| `r1` | R1 |\n"
    union = union_of(tmp_path, base, ours, theirs)
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1
    assert res.stdout.splitlines() == ["docunion: line 2 times in the union, at most 1 allowed: | `r1` | R1 |",
                                       "docunion: REFUSED: 1 line(s) copied by the union"]


def test_a_repeated_line_is_held_to_the_three_way_bound():
    """A line held more than once on a side (a table header) may grow by what each side added, not more."""
    hdr = "| Address | Name | Kind | Source |\n"
    base, ours, theirs = hdr * 2, hdr * 3, hdr * 3
    assert docunion.excess(base, ours, theirs, hdr * 4) == []
    assert docunion.excess(base, ours, theirs, hdr * 5) == [(hdr.strip(), 5, 4)]


def test_blank_and_separator_lines_are_not_counted():
    assert docunion.excess("", "x\n", "x\n", "x\n\n\n|---|---|\n| --- | :---: |\n|---|---|\n") == []


def test_a_copy_already_on_a_side_is_not_counted():
    """A section THEIRS already holds twice (carried from a lane's merge) is the cleanup's business, not this merge's."""
    x = section("m7-x r1", "x1")
    assert docunion.excess(HEAD, HEAD + x, HEAD + x + x, HEAD + x + x) == []


def test_the_smallest_base_count_is_used():
    """Criss-cross: with two merge bases, a line's base count is the smaller one (the lenient bound)."""
    hdr = "| Address | Name | Kind | Source |\n"
    assert docunion.excess(hdr * 2, hdr * 3, hdr * 3, hdr * 5) == [(hdr.strip(), 5, 4)]
    assert docunion.excess(hdr * 2, hdr * 3, hdr * 3, hdr * 5, hdr * 1) == []


def test_usage_and_unreadable_input(tmp_path):
    res = subprocess.run([sys.executable, str(TOOL), "a", "b"], text=True, capture_output=True)
    assert res.returncode == 2 and "usage: docunion.py BASE OURS THEIRS UNION" in res.stderr
    res = subprocess.run([sys.executable, str(TOOL), *(str(tmp_path / n) for n in "abcd")], text=True, capture_output=True)
    assert res.returncode == 2 and "docunion: cannot read" in res.stderr


# --- t353 from its real blobs ---------------------------------------------------------------------------------------------------

T353 = {"base": "3c5b5a53b549bd1b982bf492f55665360a89abc4", "ours": "2eaf1837dfdbc6125ab9adb8588cfbbfd6023462",
        "theirs": "86d85d4dae0303012b0161cbea79175855be3a4e"}
T353_MERGE = "42fe69e015"


def blob(sha):
    res = subprocess.run(["git", "-C", str(ROOT), "cat-file", "blob", sha], capture_output=True, text=True)
    if res.returncode:
        pytest.skip(f"object {sha} not in this clone")
    return res.stdout


def test_t353_reconstructed_is_refused(tmp_path):
    """The stages `git merge-tree` gives for 42fe69e015's docs/naming.md (master df531658be, lane4 d942d41820); their union is the
    committed file byte for byte, and docunion refuses it."""
    base, ours, theirs = (blob(T353[k]) for k in ("base", "ours", "theirs"))
    union = union_of(tmp_path, base, ours, theirs)
    committed = subprocess.run(["git", "-C", str(ROOT), "show", f"{T353_MERGE}:docs/naming.md"], capture_output=True, text=True)
    if committed.returncode:
        pytest.skip(f"{T353_MERGE} not in this clone")
    assert union == committed.stdout
    res = run_tool(tmp_path, base, ours, theirs, union)
    assert res.returncode == 1
    assert ("docunion: heading 2 times in the union, at most 1 allowed: ### m7-stgapply38 r1: new names for 2- and 3-copy stage "
            "families (ruling 23, live claims only)") in res.stdout
    assert res.stdout.rstrip().endswith("docunion: REFUSED: 8 line(s) copied by the union")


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
    assert "docunion: heading 2 times in the union, at most 1 allowed: ### m7-x r1" in (r / ".team/orch/mergetip.log").read_text()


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
