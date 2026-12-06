"""Exercise the splitter's merge CLI with synthetic revisions and working trees."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import conflict, install

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools/playthrough_split.py"
HUB = Path("docs/pc-playthrough.md")
PART = Path("docs/playthrough/1-forest-cardon.md")
INTRO = """# Playthrough

Original progress note.

## Story order

The first stop is the forest.

The second stop is the lake.

"""
NEW_SECTION = """### New hub subsection

<!-- coverage: start -->
| Location | Replays |
| --- | --- |
| Forest | 4 |
<!-- coverage: end -->

"""
MONOLITHIC = "## Segments\n\n## Forest chapter 2\n\nOriginal route.\n"
SPLIT = """## Segments

<!-- playthrough-split: segment sections live in docs/playthrough/ (tools/playthrough_split.py) -->

See the segment files.
"""


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    git(tmp_path, "init", "-q")
    git(tmp_path, "config", "user.name", "Playthrough test")
    git(tmp_path, "config", "user.email", "playthrough@example.invalid")
    (tmp_path / PART.parent).mkdir(parents=True)
    return tmp_path


def commit_hub(repo, text, message):
    (repo / HUB).write_text(text)
    git(repo, "add", str(HUB))
    git(repo, "commit", "-qm", message)
    return git(repo, "rev-parse", "HEAD")


def split_cli(repo, *args):
    return subprocess.run([sys.executable, str(TOOL), *args], cwd=repo, text=True, capture_output=True)


@pytest.mark.parametrize("split_history", [False, True], ids=["monolithic-lane", "split-lane"])
@pytest.mark.parametrize("conflict", [False, True], ids=["clean", "conflict"])
def test_merge_keeps_new_hub_section(repo, split_history, conflict):
    tail = SPLIT if split_history else MONOLITHIC
    base = commit_hub(repo, INTRO + tail, "base")
    theirs_tail = tail.replace("Original route.", "Lane route edit.")
    theirs_intro = INTRO.replace("Original progress note.", "Lane progress note.") if conflict else INTRO
    theirs_intro = theirs_intro.replace("## Story order\n", NEW_SECTION + "## Story order\n")
    theirs = commit_hub(repo, theirs_intro + theirs_tail, "lane")
    ours_intro = INTRO.replace("Original progress note.", "Master progress note.")
    (repo / HUB).write_text(ours_intro + tail)
    if not split_history:
        split_cli(repo, "split").check_returncode()
    else:
        (repo / PART).write_text("Tracked segment result from Git.\n")

    result = split_cli(repo, "merge", base, theirs)

    assert result.returncode == (10 if conflict else 0), result.stdout + result.stderr
    hub = (repo / HUB).read_text()
    # A trailing blank line may be shared with the base outside the conflict markers.
    section = NEW_SECTION.rstrip() + "\n"
    assert section in hub
    assert hub.index(section) < hub.index("## Segments\n")
    assert "Master progress note." in hub
    if conflict:
        assert "<<<<<<< ours\nMaster progress note." in hub
        assert "=======\nLane progress note." in hub
        assert ">>>>>>> theirs" in hub
    else:
        assert "<<<<<<<" not in hub
    part = (repo / PART).read_text()
    if split_history:
        assert part == "Tracked segment result from Git.\n"
    else:
        assert "Lane route edit." in part
        assert "Original route." not in part
        assert NEW_SECTION not in part


@pytest.mark.parametrize("outcome", ["conflict", "tool-error", "crash"])
def test_mergetip_leaves_hub_conflict_in_working_tree(repo, outcome):
    base = commit_hub(repo, INTRO + SPLIT, "base")
    theirs_intro = INTRO.replace("Original progress note.", "Lane progress note.")
    theirs = commit_hub(repo, theirs_intro + NEW_SECTION + ("" if outcome == "tool-error" else SPLIT), "lane")
    git(repo, "checkout", "-q", "--detach", base)
    ours_intro = INTRO.replace("Original progress note.", "Master progress note.")
    commit_hub(repo, ours_intro + SPLIT, "master side")

    (repo / "tools/orch").mkdir(parents=True)
    install(repo)
    shutil.copyfile(ROOT / "tools/branches.py", repo / "tools/branches.py")
    (repo / "config").mkdir(exist_ok=True)
    (repo / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    (repo / ".venv/bin").mkdir(parents=True)
    (repo / ".venv/bin/python").symlink_to(sys.executable)
    splitter = repo / "tools/playthrough_split.py"
    shutil.copyfile(TOOL, splitter)
    if outcome == "crash":
        # Crash after the splitter has run merge-file and changed the hub.
        splitter.write_text(splitter.read_text().replace(
            "    return MERGE_CONFLICT if conflicted else 0",
            "    raise RuntimeError('injected splitter crash')",
        ))
    script = Path("tools/orch/mergetip.sh")
    shutil.copyfile(ROOT / script, repo / script)

    git(repo, "add", "tools", "config")
    git(repo, "commit", "-qm", "install synthetic merger")
    git(repo, "checkout", "-q", "-B", "master")

    result = subprocess.run(["bash", str(script), "test-lane", theirs, "test"], cwd=repo,
                            text=True, capture_output=True)

    assert result.returncode == 1, result.stdout + result.stderr
    scratch = conflict(repo)
    hub = (scratch / HUB).read_text()
    assert NEW_SECTION in hub
    assert "Master progress note." in hub
    assert "Lane progress note." in hub
    assert git(scratch, "ls-files", "-u", str(HUB))
    if outcome != "conflict":
        assert "restored Git's original hub conflict" in result.stdout
        assert "<<<<<<< HEAD\n" in hub
    else:
        assert "plain three-way result is in the working tree" in result.stdout
        assert "<<<<<<< ours\n" in hub
        assert ">>>>>>> theirs\n" in hub
