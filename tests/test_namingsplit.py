"""tools/namingsplit.py (m7-namesplit1): docs/naming.md and docs/naming-log.md split per unit, the proof of the split, and the
merge of a lane branch that still has the old single files (directly and through tools/orch/mergetip.sh)."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import install

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import namingsplit as ns  # noqa: E402

HDR = "| Address | Name | Kind | Source |\n|---|---|---|---|\n"


def row(cell, name, src="behaviour: x"):
    return f"| `{cell}` | `{name}` | func | {src} |\n"


NAMES_OLD = (
    "# Naming\n\nIntro.\n\n## Rules\n- a rule\n\n"
    "## The naming pass: every finished function (user decision 2026-10-12)\n- pass rule\n\n"
    "### The map view (m7-userpath31, 2026-10-13)\nMap prose.\n\n" + HDR
    + row("main 0x80020000", "Map_a") + row("st05 0x80110000", "St05_a") + "\n"
    "## File names (user decision 2026-10-12)\n| Old | New | Why |\n|---|---|---|\n| `a.c` | `b.c` | why |\n\n"
    "## Names\n\n" + HDR
    + row("main 0x80050000", "Hi_main") + row("0x80012345", "Lo_main") + row("st05 0x80120000", "St05_b")
    + row("0x80123456 / st1a", "St1a_a") + row("ovl/stganim.h +4", "field") + row("LOGO 0x80011000", "Logo_a")
    + "\nProse after the table.\n\n"
    "## m7-x r1: group 1\nGroup prose.\n\n" + HDR + row("st05 0x80130000", "St05_c") + row("st09 0x80100000", "St09_a")
)

LOG_OLD = (
    "# Naming log\n\nHead text.\n\n"
    "## m7-a r1\nNamed st05 `func_80110000` and st05 `func_80110004`; main 0x80020000 once.\n\n"
    "## m7-b r1\nMain only: main 0x80050000, `func_80051000`.\n\n"
    "### sub\n| a | b |\n|---|---|\n| `main 0x80050000` | x |\n\n"
    "## m7-c r1\nNo unit here.\n\n"
    "## m7-d r1\nmain 0x80020000 and `func_80021000`.\n"
)


def test_split_names_rows_go_to_their_unit_under_their_heading():
    hub, parts = ns.split_names(NAMES_OLD)
    assert set(parts) == {"logo", "main-80010000", "main-80040000", "notes", "other", "st05", "st1a", "st09"}
    st05 = parts["st05"]
    # each row under its own section heading and its table's header, in the old order
    assert st05.index("### The map view") < st05.index("St05_a") < st05.index("## Names\n") < st05.index("St05_b") \
        < st05.index("## m7-x r1: group 1") < st05.index("St05_c")
    assert st05.count(HDR) == 3
    assert "Hi_main" in parts["main-80040000"] and "Lo_main" in parts["main-80010000"] and "Map_a" in parts["main-80010000"]
    assert "St1a_a" in parts["st1a"] and "Logo_a" in parts["logo"] and "field" in parts["other"]
    # the hub keeps the rule sections (with the File names table), not their ### records; the prose goes to notes
    assert "- pass rule" in hub and "| `a.c` | `b.c` | why |" in hub and "Map prose." not in hub and ns.MARKER in hub
    assert "Map prose." in parts["notes"] and "Prose after the table." in parts["notes"] and "Group prose." in parts["notes"]
    assert "|" not in parts["notes"].split("\n", 3)[3]
    with pytest.raises(ValueError):
        ns.split_names(hub)


def test_split_log_by_the_unit_a_section_names_most():
    hub, parts = ns.split_log(LOG_OLD)
    assert "## m7-a r1" in parts["st05"]                   # st05 twice, main once
    assert "## m7-b r1" in parts["main-80040000"] and "### sub" in parts["main-80040000"]
    assert "## m7-c r1" in parts["general"]
    assert "## m7-d r1" in parts["main-80010000"]
    assert hub.startswith("# Naming log\n\nHead text.\n\n" + ns.LOG_MARKER)
    with pytest.raises(ValueError):
        ns.split_log(hub)


def test_split_is_local():
    """One changed row changes one part, at one line: what makes the old-format merge work."""
    _, a = ns.split_names(NAMES_OLD)
    _, b = ns.split_names(NAMES_OLD.replace("`St05_b`", "`St05_b2`"))
    assert [p for p in a if a[p] != b[p]] == ["st05"]
    assert sum(x != y for x, y in zip(a["st05"].split("\n"), b["st05"].split("\n"))) == 1


# --- repos ------------------------------------------------------------------------------------------------------------------

def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def tool(repo, *args):
    return subprocess.run([sys.executable, str(ROOT / "tools/namingsplit.py"), *args], cwd=repo, text=True, capture_output=True)


@pytest.fixture
def old_repo(tmp_path):
    r = tmp_path / "repo"
    (r / "docs").mkdir(parents=True)
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "t")
    git(r, "config", "user.email", "t@example.invalid")
    (r / "docs/naming.md").write_text(NAMES_OLD)
    (r / "docs/naming-log.md").write_text(LOG_OLD)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "old")
    return r


def test_verify_proves_the_split_and_finds_a_lost_row(old_repo):
    r = old_repo
    assert tool(r, "split").returncode == 0
    res = tool(r, "verify", "HEAD")
    assert res.returncode == 0 and "verify HEAD: OK" in res.stdout, res.stdout + res.stderr
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    assert tool(r, "verify", "HEAD~1", "HEAD").returncode == 0
    p = r / "docs/naming/st05.md"
    p.write_text(p.read_text().replace(row("st05 0x80120000", "St05_b"), ""))
    res = tool(r, "verify", "HEAD~1")
    assert res.returncode == 1 and "1 missing" in res.stdout and "FAIL docs/naming/st05.md: differs" in res.stdout
    p = r / "docs/naming-log/general.md"
    p.write_text(p.read_text() + "\n## m7-extra r1\n")
    assert "sections before" in tool(r, "verify", "HEAD~1").stdout


def old_format_branches(r):
    """master: split, then a row of its own; lane: the old single files, a changed row, a new row, a new log section."""
    git(r, "checkout", "-q", "-b", "lane")
    names = (r / "docs/naming.md").read_text()
    names = names.replace("`St05_b` | func | behaviour: x", "`St05_b` | func | behaviour: y (lane)")
    names = names.replace(row("st09 0x80100000", "St09_a"), row("st09 0x80100000", "St09_a") + row("st09 0x80100010", "St09_new"))
    (r / "docs/naming.md").write_text(names)
    (r / "docs/naming-log.md").write_text(LOG_OLD + "\n## m7-lane r1\nst09 `func_80100010` named.\n")
    git(r, "commit", "-qam", "lane old-format edits")
    git(r, "checkout", "-q", "master")
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    p = r / "docs/naming/st05.md"
    p.write_text(p.read_text() + row("st05 0x80130010", "St05_master"))
    git(r, "commit", "-qam", "master row")


def test_merge_routes_an_old_format_branch_into_the_parts(old_repo):
    r = old_repo
    old_format_branches(r)
    base = git(r, "merge-base", "HEAD", "lane")
    hub = (r / "docs/naming.md").read_text()
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", "lane"], cwd=r, capture_output=True)
    res = tool(r, "merge", base, "lane")
    assert res.returncode == 0, res.stdout + res.stderr
    assert "docs/naming/st05.md: merged" in res.stdout and "docs/naming/st09.md: merged" in res.stdout
    st05 = (r / "docs/naming/st05.md").read_text()
    assert "behaviour: y (lane)" in st05 and "behaviour: x |\n| `st05 0x80130000`" not in st05 and "St05_master" in st05
    assert "St09_new" in (r / "docs/naming/st09.md").read_text()
    assert "## m7-lane r1" in (r / "docs/naming-log/st09.md").read_text()
    assert (r / "docs/naming.md").read_text() == hub and ns.LOG_MARKER in (r / "docs/naming-log.md").read_text()
    assert git(r, "diff", "--name-only", "--diff-filter=U") == "" and git(r, "diff", "--name-only") == ""
    assert "docs/naming/st05.md" in git(r, "diff", "--cached", "--name-only")


def test_merge_leaves_markers_when_both_sides_changed_one_row(old_repo):
    r = old_repo
    old_format_branches(r)
    p = r / "docs/naming/st05.md"
    p.write_text(p.read_text().replace("`St05_b` | func | behaviour: x", "`St05_b` | func | behaviour: z (master)"))
    git(r, "commit", "-qam", "master edits the lane's row")
    base = git(r, "merge-base", "HEAD", "lane")
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", "lane"], cwd=r, capture_output=True)
    res = tool(r, "merge", base, "lane")
    assert res.returncode == ns.MERGE_CONFLICT and "docs/naming/st05.md: 1 conflict(s)" in res.stdout
    assert "<<<<<<< split" in p.read_text()
    assert "docs/naming/st05.md" in git(r, "diff", "--name-only", "--diff-filter=U").split("\n")


def test_a_lanes_step0_merge_of_the_split_master(old_repo):
    """The other direction: the old-format lane merges the split master (its Step 0); its changes go into master's parts."""
    r = old_repo
    old_format_branches(r)
    git(r, "checkout", "-q", "lane")
    base = git(r, "merge-base", "HEAD", "master")
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", "master"], cwd=r, capture_output=True)
    res = tool(r, "merge", base, "master")
    assert res.returncode == 0, res.stdout + res.stderr
    st05 = (r / "docs/naming/st05.md").read_text()
    assert "behaviour: y (lane)" in st05 and "St05_master" in st05
    assert "## m7-lane r1" in (r / "docs/naming-log/st09.md").read_text()
    assert (r / "docs/naming.md").read_text() == git(r, "show", "master:docs/naming.md") + "\n"
    assert git(r, "diff", "--name-only", "--diff-filter=U") == ""
    git(r, "commit", "-qm", "step 0")
    assert ns.MARKER in git(r, "show", "HEAD:docs/naming.md")


def old_format_hub_edits(r, master_edit=None):
    """lane: the old single files with edits to the hub's retained text only (a File names row's reason, a new File names
    row, a rule line, the log's head); master: split, then MASTER_EDIT(r) on its split files, if given."""
    git(r, "checkout", "-q", "-b", "lane")
    names = (r / "docs/naming.md").read_text()
    names = names.replace("| `a.c` | `b.c` | why |", "| `a.c` | `b.c` | why (lane) |\n| `c.c` | `d.c` | new (lane) |")
    names = names.replace("- a rule\n", "- a rule\n- a lane rule\n")
    (r / "docs/naming.md").write_text(names)
    (r / "docs/naming-log.md").write_text(LOG_OLD.replace("Head text.", "Head text, changed by the lane."))
    git(r, "commit", "-qam", "lane old-format hub edits")
    git(r, "checkout", "-q", "master")
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    if master_edit:
        master_edit(r)
        git(r, "commit", "-qam", "master hub edit")


def assert_hub_edits_routed(r, master_hub, master_log):
    hub, log = (r / "docs/naming.md").read_text(), (r / "docs/naming-log.md").read_text()
    assert "| `a.c` | `b.c` | why (lane) |\n| `c.c` | `d.c` | new (lane) |" in hub and "- a lane rule" in hub
    assert "Head text, changed by the lane." in log and "Head text.\n" not in log
    # the index is the split side's, unchanged
    assert ns.hub_halves(ns.NAMES, hub)[1] == ns.hub_halves(ns.NAMES, master_hub)[1]
    assert ns.hub_halves(ns.LOG, log)[1] == ns.hub_halves(ns.LOG, master_log)[1]
    assert git(r, "diff", "--name-only", "--diff-filter=U") == "" and git(r, "diff", "--name-only") == ""


def test_merge_keeps_an_old_format_branchs_hub_edits(old_repo):
    """m7-namesplit1 r1 review P2 #1: the old side's edits to the retained hub text are merged, not dropped (master merges
    the old-format lane)."""
    r = old_repo
    old_format_hub_edits(r, lambda r: (r / "docs/naming.md").write_text(
        (r / "docs/naming.md").read_text().replace("- pass rule\n", "- pass rule\n- a master rule\n")))
    master_hub, master_log = (r / "docs/naming.md").read_text(), (r / "docs/naming-log.md").read_text()
    base = git(r, "merge-base", "HEAD", "lane")
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", "lane"], cwd=r, capture_output=True)
    res = tool(r, "merge", base, "lane")
    assert res.returncode == 0, res.stdout + res.stderr
    assert "docs/naming.md: merged in the hub's retained text" in res.stdout
    assert "docs/naming-log.md: merged in the hub's retained text" in res.stdout and "nothing to route" not in res.stdout
    assert_hub_edits_routed(r, master_hub, master_log)
    assert "- a master rule" in (r / "docs/naming.md").read_text()


def test_a_lanes_step0_merge_keeps_its_hub_edits(old_repo):
    """The same in the other direction: the old-format lane's Step 0 merge of the split master."""
    r = old_repo
    old_format_hub_edits(r)
    master_hub, master_log = (r / "docs/naming.md").read_text(), (r / "docs/naming-log.md").read_text()
    git(r, "checkout", "-q", "lane")
    base = git(r, "merge-base", "HEAD", "master")
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", "master"], cwd=r, capture_output=True)
    res = tool(r, "merge", base, "master")
    assert res.returncode == 0, res.stdout + res.stderr
    assert "docs/naming.md: merged in the hub's retained text" in res.stdout
    assert_hub_edits_routed(r, master_hub, master_log)
    assert ns.MARKER in (r / "docs/naming.md").read_text()


@pytest.mark.parametrize("direction", ["master-merges-lane", "lane-merges-master"])
def test_merge_refuses_a_conflicting_hub_edit(old_repo, direction):
    """Both sides changed the same File names row: exit 10, the hub named, markers left, not staged."""
    r = old_repo
    old_format_hub_edits(r, lambda r: (r / "docs/naming.md").write_text(
        (r / "docs/naming.md").read_text().replace("| `a.c` | `b.c` | why |", "| `a.c` | `b.c` | why (master) |")))
    other = "lane"
    if direction == "lane-merges-master":
        git(r, "checkout", "-q", "lane")
        other = "master"
    base = git(r, "merge-base", "HEAD", other)
    subprocess.run(["git", "merge", "--no-ff", "--no-commit", other], cwd=r, capture_output=True)
    res = tool(r, "merge", base, other)
    assert res.returncode == ns.MERGE_CONFLICT, res.stdout + res.stderr
    assert "docs/naming.md: 1 conflict(s) in the hub's retained text" in res.stdout
    hub = (r / "docs/naming.md").read_text()
    assert "<<<<<<< split" in hub and "why (master)" in hub and "why (lane)" in hub
    # unmerged in the index: a plain `git commit` is refused until the hub is resolved
    assert "docs/naming.md" in git(r, "diff", "--name-only", "--diff-filter=U").split("\n")
    assert subprocess.run(["git", "commit", "-qm", "x"], cwd=r, capture_output=True).returncode != 0
    # the log head did not conflict: merged and staged
    assert "Head text, changed by the lane." in (r / "docs/naming-log.md").read_text()


def test_step0_sequence_routes_a_clean_old_format_log_append(old_repo):
    """m7-namesplit1 r1 review P2 #2, the documented Step 0 exactly: `git merge --no-ff --no-commit master`, the resolver,
    then the commit. The log append merges cleanly (merge=union), so a committed merge would route nothing."""
    r = old_repo
    shutil.copyfile(ROOT / ".gitattributes", r / ".gitattributes")
    git(r, "add", "-A")
    git(r, "commit", "-qm", "attributes")
    git(r, "checkout", "-q", "-b", "lane")
    (r / "docs/naming-log.md").write_text(LOG_OLD + "\n## m7-lane r1\nst09 `func_80100010` named.\n")
    git(r, "commit", "-qam", "lane log append")
    git(r, "checkout", "-q", "master")
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    git(r, "checkout", "-q", "lane")
    git(r, "branch", "lane-committed")
    # the sequence
    git(r, "merge", "--no-ff", "--no-commit", "master")
    res = tool(r, "merge", git(r, "merge-base", "HEAD", "master"), "master")
    assert res.returncode == 0, res.stdout + res.stderr
    git(r, "commit", "-qm", "step 0")
    assert "## m7-lane r1" in git(r, "show", "HEAD:docs/naming-log/st09.md")
    assert "## m7-lane r1" not in git(r, "show", "HEAD:docs/naming-log.md")
    hub = git(r, "show", "HEAD:docs/naming-log.md")
    assert ns.hub_halves(ns.LOG, hub)[0] == ns.hub_halves(ns.LOG, git(r, "show", "master:docs/naming-log.md"))[0]
    assert "[st09](naming-log/st09.md)" in hub      # the new part is in the index
    assert git(r, "status", "--porcelain") == ""
    # the old sequence (merge committed first) leaves the section in the hub and routes nothing
    git(r, "checkout", "-q", "lane-committed")
    git(r, "merge", "--no-ff", "--no-edit", "master")
    assert "## m7-lane r1" in git(r, "show", "HEAD:docs/naming-log.md")
    assert "nothing to route" in tool(r, "merge", git(r, "merge-base", "HEAD", "master"), "master").stdout


def test_merge_does_nothing_for_a_split_branch(old_repo):
    r = old_repo
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    git(r, "checkout", "-q", "-b", "lane")
    res = tool(r, "merge", "HEAD", "lane")
    assert res.returncode == 0 and "nothing to route" in res.stdout


# --- tools/orch/mergetip.sh -------------------------------------------------------------------------------------------------

@pytest.fixture
def tip_repo(old_repo, tmp_path):
    r = old_repo
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py", "namingsplit.py"):
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    shutil.copyfile(ROOT / ".gitattributes", r / ".gitattributes")
    git(r, "add", "-A")
    git(r, "commit", "-qm", "tools")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for t in ("ninja", "make"):
        (fake / t).write_text("#!/bin/sh\nexit 0\n")
        (fake / t).chmod(0o755)
    return r, fake


def mergetip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def test_mergetip_routes_an_old_format_tip(tip_repo):
    r, fake = tip_repo
    old_format_branches(r)
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert "routed into docs/naming/ and docs/naming-log/" in git(r, "log", "-1", "--format=%b")
    assert "behaviour: y (lane)" in (r / "docs/naming/st05.md").read_text()
    assert "St09_new" in (r / "docs/naming/st09.md").read_text()
    assert "## m7-lane r1" in (r / "docs/naming-log/st09.md").read_text()
    assert ns.MARKER in (r / "docs/naming.md").read_text() and len((r / "docs/naming.md").read_text()) < len(NAMES_OLD)
    assert tool(r, "verify", "HEAD~3", "HEAD~2").returncode == 0     # master's split commit itself


def test_mergetip_brings_the_split_in_after_an_old_format_tip(tip_repo):
    """master still old-format (an old-format lane landed first) merges the split tip: master's changes go into the tip's parts."""
    r, fake = tip_repo
    git(r, "checkout", "-q", "-b", "lane")
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    git(r, "checkout", "-q", "master")
    names = (r / "docs/naming.md").read_text().replace("`St05_b` | func | behaviour: x", "`St05_b` | func | behaviour: m (master)")
    (r / "docs/naming.md").write_text(names)
    (r / "docs/naming-log.md").write_text(LOG_OLD + "\n## m7-master r1\nst09 `func_80100040` named.\n")
    git(r, "commit", "-qam", "master old-format edits")
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert "behaviour: m (master)" in (r / "docs/naming/st05.md").read_text()
    assert "## m7-master r1" in (r / "docs/naming-log/st09.md").read_text()
    assert ns.MARKER in (r / "docs/naming.md").read_text() and ns.LOG_MARKER in (r / "docs/naming-log.md").read_text()
    assert "routed into docs/naming/ and docs/naming-log/" in git(r, "log", "-1", "--format=%b")


def test_mergetip_refuses_a_routed_conflict(tip_repo):
    r, fake = tip_repo
    old_format_branches(r)
    p = r / "docs/naming/st05.md"
    p.write_text(p.read_text().replace("`St05_b` | func | behaviour: x", "`St05_b` | func | behaviour: z (master)"))
    git(r, "commit", "-qam", "master edits the lane's row")
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 1 and "MERGE CONFLICT in lane: docs/naming/st05.md (tools/namingsplit.py merge" in res.stdout


def test_mergetip_refuses_a_conflicting_hub_edit(tip_repo):
    r, fake = tip_repo
    old_format_hub_edits(r, lambda r: (r / "docs/naming.md").write_text(
        (r / "docs/naming.md").read_text().replace("| `a.c` | `b.c` | why |", "| `a.c` | `b.c` | why (master) |")))
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 1 and "MERGE CONFLICT in lane: docs/naming.md (tools/namingsplit.py merge" in res.stdout


def test_mergetip_routes_an_old_format_tips_hub_edits(tip_repo):
    r, fake = tip_repo
    old_format_hub_edits(r)
    master_hub, master_log = (r / "docs/naming.md").read_text(), (r / "docs/naming-log.md").read_text()
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert_hub_edits_routed(r, master_hub, master_log)


def test_mergetip_unions_a_split_part_conflict(tip_repo):
    """Both sides split: a conflict in a part is merged like the old single file was (union, then docunion)."""
    r, fake = tip_repo
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    p = r / "docs/naming/st09.md"
    git(r, "checkout", "-q", "-b", "lane")
    p.write_text(p.read_text() + row("st09 0x80100020", "St09_lane"))
    git(r, "commit", "-qam", "lane row")
    git(r, "checkout", "-q", "master")
    p.write_text(p.read_text() + row("st09 0x80100030", "St09_master"))
    git(r, "commit", "-qam", "master row")
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 0, res.stdout + res.stderr
    text = p.read_text()
    assert "St09_lane" in text and "St09_master" in text and "<<<<<<<" not in text
    assert "docs/naming/st09.md: both sides' rows kept (union)" in git(r, "log", "-1", "--format=%b")


def test_split_log_parts_merge_as_a_union(tip_repo):
    """.gitattributes: a log part is `merge=union`, so two lanes' appended sections merge cleanly."""
    r, fake = tip_repo
    assert tool(r, "split").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "split")
    p = r / "docs/naming-log/general.md"
    git(r, "checkout", "-q", "-b", "lane")
    p.write_text(p.read_text() + "\n## m7-l r1\nlane\n")
    git(r, "commit", "-qam", "lane section")
    git(r, "checkout", "-q", "master")
    p.write_text(p.read_text() + "\n## m7-m r1\nmaster\n")
    git(r, "commit", "-qam", "master section")
    res = mergetip(r, fake, git(r, "rev-parse", "lane"))
    assert res.returncode == 0, res.stdout + res.stderr
    text = p.read_text()
    assert text.count("## m7-l r1") == 1 and text.count("## m7-m r1") == 1


def test_the_repo_is_split():
    """The repository's own files: split, and every part under check_hygiene's 512 KiB limit."""
    hub = (ROOT / "docs/naming.md").read_text()
    assert ns.MARKER in hub and ns.LOG_MARKER in (ROOT / "docs/naming-log.md").read_text()
    for d in ("docs/naming", "docs/naming-log"):
        for f in (ROOT / d).glob("*.md"):
            assert f.stat().st_size < 512 * 1024, f


# --- m7-namesplit2: main's third part (resplit) -------------------------------------------------------------------------------

TWO = (0x80010000, 0x80040000)   # the m7-namesplit1 layout


def test_main_part_cuts():
    assert ns.MAIN_CUTS == (0x80010000, 0x80040000, 0x80080000)
    for cell, part in (("main 0x8003FFFC", "main-80010000"), ("main 0x80040000", "main-80040000"),
                       ("`func_8007FFFC`", "main-80040000"), ("D_80080000", "main-80080000"), ("main 0x801F8300", "main-80080000"),
                       ("main PlTail +0x4FC", "main-80010000"), ("main 0x80050000 / 0x80090000", "main-80040000")):
        assert ns.main_part(cell) == part, cell
    assert ns.main_part("D_80090000", TWO) == "main-80040000"
    assert ns.part_cut("main-80080000") == 0x80080000 and ns.part_cut("st05") is None
    with pytest.raises(ValueError):
        ns.part_cut("main-hi")


def test_split_names_and_log_at_three_cuts():
    _, parts = ns.split_names(NAMES_OLD + row("main 0x80090000", "Data_hi"))
    assert "Data_hi" in parts["main-80080000"] and "Hi_main" in parts["main-80040000"]
    _, two = ns.split_names(NAMES_OLD + row("main 0x80090000", "Data_hi"), TWO)
    assert "main-80080000" not in two and "Data_hi" in two["main-80040000"]
    assert ns.log_section_unit("## x\nmain `func_80050000`, `D_80090000`, `D_80090004`.") == "main-80080000"
    assert ns.log_section_unit("## x\nmain `func_80050000` and `D_80090000`.") == "main-80040000"   # a tie: the lower part


NAMES_TWO = (NAMES_OLD.replace(row("main 0x80050000", "Hi_main"),
                               row("main 0x80050000", "Hi_main") + row("main 0x80090000", "Data_hi")
                               + row("main 0x80050000 / 0x80090000", "First_addr"))
             + "\n### m7-data r1\n\n" + HDR + row("0x800B0000", "Grp_hi") + row("0x800B0004", "Grp_hi2"))
LOG_TWO = LOG_OLD + ("\n## m7-e r1\nmain 0x80090000, `D_80091000`, `func_80050000`.\n"
                     "\n## m7-f r1\nmain `func_80050000` and `D_80090000`.\n"
                     "\n## m7-g r1\nmain `func_80020000`, `func_80020004`, `func_80050000`, `D_80090000`, "
                     "`D_80090004`.\n")
HAND = row("main PlTail +0x4FC", "Hand_field")      # no address: placed by hand in main-80040000
LOW = row("main 0x80020010", "Hand_low")              # below its part's range: placed by hand in main-80040000
OUTSIDE = row("main 0x80098000", "Hand_hi_in_lo")     # above main-80010000's range, placed there by hand


@pytest.fixture
def two_repo(tmp_path):
    """The m7-namesplit1 layout (main in two parts) with hand-placed rows, committed."""
    r = tmp_path / "repo2"
    (r / "docs").mkdir(parents=True)
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "t")
    git(r, "config", "user.email", "t@example.invalid")
    files = ns.split_all(NAMES_TWO, LOG_TWO, TWO)
    files["docs/naming/main-80040000.md"] = files["docs/naming/main-80040000.md"].replace(
        row("main 0x80090000", "Data_hi"), row("main 0x80090000", "Data_hi") + HAND + LOW)
    files["docs/naming/main-80010000.md"] += OUTSIDE
    for rel, t in files.items():
        (r / rel).parent.mkdir(parents=True, exist_ok=True)
        (r / rel).write_text(t)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "two parts")
    return r


def files_of(r):
    return ns.split_files(str(r))


def test_resplit_carves_main_80080000_and_verify_proves_it(two_repo):
    r = two_repo
    before = files_of(r)
    res = tool(r, "check")
    assert res.returncode == 0 and "docs/naming/main-80080000.md:" in res.stdout and "(new)" in res.stdout, res.stdout + res.stderr
    assert files_of(r) == before                                       # check changes nothing
    res = tool(r, "resplit")
    assert res.returncode == 0 and "2 main row(s) in a part their first address does not give" in res.stdout, res.stdout + res.stderr
    hi, mid, lo = (files_of(r)[f"docs/naming/main-800{c}0000.md"] for c in "841")
    assert "Data_hi" in hi and "Grp_hi" in hi and "Grp_hi2" in hi and "### m7-data r1" in hi and hi.count(HDR) == 2
    assert "Hi_main" in mid and "Hand_field" in mid and "Hand_low" in mid and "First_addr" in mid and "Data_hi" not in mid
    assert "### m7-data r1" not in mid                                  # a heading left empty goes with its rows
    assert "Hand_hi_in_lo" in lo and lo == before["docs/naming/main-80010000.md"]   # untouched: nothing carved from it
    log_hi, log_mid = (files_of(r)[f"docs/naming-log/main-800{c}0000.md"] for c in "84")
    assert "## m7-e r1" in log_hi and "## m7-g r1" in log_hi           # m7-g: its 0x8002 addresses are outside the part's range
    assert "## m7-f r1" in log_mid and "## m7-b r1" in log_mid          # a tie stays
    assert "[main-80080000](naming/main-80080000.md)" in files_of(r)["docs/naming.md"]
    assert "`main-80040000.md` and `main-80080000.md`" in files_of(r)["docs/naming-log.md"]
    res = tool(r, "verify", "HEAD")
    assert res.returncode == 0 and "verify HEAD: OK" in res.stdout, res.stdout + res.stderr
    after = files_of(r)
    assert tool(r, "resplit").stdout.count("0 file(s) changed") == 1 and files_of(r) == after   # idempotent
    git(r, "add", "-A")
    git(r, "commit", "-qm", "resplit")
    assert tool(r, "verify", "HEAD~1", "HEAD").returncode == 0
    res = tool(r, "verify", "HEAD~1", "HEAD~1")                         # (a) NEW decides what is checked
    assert res.returncode == 1 and "main-80040000.md: differs from `resplit`" in res.stdout


# (a) identity: each input that decides where a row or section goes, changed alone

def two_files():
    files = ns.split_all(NAMES_TWO, LOG_TWO, TWO)
    files["docs/naming/main-80040000.md"] = files["docs/naming/main-80040000.md"].replace(
        row("main 0x80090000", "Data_hi"), row("main 0x80090000", "Data_hi") + HAND + LOW)
    return files


def test_identity_the_cut_table():
    files = two_files()
    assert ns.resplit_texts(files, TWO) == files                         # no new cut: nothing moves, the hubs as they were
    assert "docs/naming/main-80080000.md" in ns.resplit_texts(files)


def test_identity_the_first_address():
    files = two_files()
    moved = ns.resplit_texts(files)
    assert "Data_hi" in moved["docs/naming/main-80080000.md"]
    files["docs/naming/main-80040000.md"] = files["docs/naming/main-80040000.md"].replace("main 0x80090000", "main 0x80050004")
    assert "Data_hi" in ns.resplit_texts(files)["docs/naming/main-80040000.md"]
    assert "First_addr" not in moved["docs/naming/main-80080000.md"]      # its second address decides nothing


def test_identity_the_part_a_row_is_in():
    files = two_files()
    files["docs/naming/main-80010000.md"] += OUTSIDE
    out = ns.resplit_texts(files)
    assert "Hand_hi_in_lo" in out["docs/naming/main-80010000.md"] and "Hand_hi_in_lo" not in out["docs/naming/main-80080000.md"]
    files["docs/naming/main-80040000.md"] += OUTSIDE
    assert "Hand_hi_in_lo" in ns.resplit_texts(files)["docs/naming/main-80080000.md"]


def test_identity_a_log_sections_addresses():
    files = two_files()
    out = ns.resplit_texts(files)
    assert "## m7-f r1" in out["docs/naming-log/main-80040000.md"]
    p = "docs/naming-log/main-80040000.md"
    files[p] = files[p].replace("main `func_80050000` and `D_80090000`.", "main `func_80050000` and `D_80090000`, `D_80090004`.")
    assert "## m7-f r1" in ns.resplit_texts(files)["docs/naming-log/main-80080000.md"]


# (b) fail closed: each error, unknown or partial state exits 2 or fails verify, never clean

@pytest.mark.parametrize("state", ["old-format", "not-a-cut", "bad-name", "no-main", "missing-hub", "unreadable", "table-first",
                                   "unknown-rev"])
def test_resplit_fails_closed(two_repo, old_repo, state):
    r = two_repo
    args = ["resplit"]
    if state == "old-format":
        r = old_repo
    elif state == "not-a-cut":
        (r / "docs/naming/main-80040000.md").rename(r / "docs/naming/main-80050000.md")
    elif state == "bad-name":
        (r / "docs/naming/main-hi.md").write_text("# Names: main-hi\n")
    elif state == "no-main":
        for d in ("naming", "naming-log"):
            for f in (r / "docs" / d).glob("main-*.md"):
                f.unlink()
    elif state == "missing-hub":
        (r / "docs/naming-log.md").unlink()
    elif state == "unreadable":
        (r / "docs/naming/main-80040000.md").unlink()
        (r / "docs/naming/main-80040000.md").mkdir()
    elif state == "table-first":
        p = r / "docs/naming/main-80040000.md"
        p.write_text("# Names\n\n" + HDR + p.read_text())
    elif state == "unknown-rev":
        args = ["verify", "no-such-rev"]
    before = {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()}
    res = tool(r, *args)
    assert res.returncode == 2, (state, res.stdout, res.stderr)
    assert {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()} == before   # nothing written


@pytest.mark.parametrize("state", ["half-written", "lost-row", "wrong-part", "stale-index", "lost-section"])
def test_verify_resplit_finds_a_partial_or_wrong_result(two_repo, state):
    r = two_repo
    old_mid = (r / "docs/naming/main-80040000.md").read_text()
    assert tool(r, "resplit").returncode == 0
    hi, mid = r / "docs/naming/main-80080000.md", r / "docs/naming/main-80040000.md"
    if state == "half-written":                    # the new part written, its source not yet trimmed
        mid.write_text(old_mid)
    elif state == "lost-row":
        hi.write_text(hi.read_text().replace(row("main 0x80090000", "Data_hi"), ""))
    elif state == "wrong-part":
        hi.write_text(hi.read_text().replace(row("main 0x80090000", "Data_hi"), ""))
        mid.write_text(mid.read_text() + row("main 0x80090000", "Data_hi"))
    elif state == "stale-index":
        p = r / "docs/naming.md"
        p.write_text(p.read_text().replace(", [main-80080000](naming/main-80080000.md)", ""))
    elif state == "lost-section":
        p = r / "docs/naming-log/main-80080000.md"
        p.write_text(p.read_text().split("\n## m7-g r1")[0] + "\n")
    res = tool(r, "verify", "HEAD")
    assert res.returncode == 1 and "verify HEAD: FAIL" in res.stdout, (state, res.stdout)
    want = {"half-written": "extra", "lost-row": "1 missing", "wrong-part": "differs from `resplit`",
            "stale-index": "its index does not list the parts", "lost-section": "the sections differ (1 missing"}[state]
    assert want in res.stdout, (state, res.stdout)


def test_the_repo_has_mains_three_parts():
    for d in ("docs/naming", "docs/naming-log"):
        assert {f.name for f in (ROOT / d).glob("main-*.md")} == {f"main-{c:08x}.md" for c in ns.MAIN_CUTS}


# --- m7-namesplit2fix1: a missing indexed part; cuts outside the declared table -------------------------------------------------

@pytest.fixture
def three_repo(two_repo):
    """two_repo resplit at MAIN_CUTS and committed: main in three parts."""
    r = two_repo
    assert tool(r, "resplit").returncode == 0
    git(r, "add", "-A")
    git(r, "commit", "-qm", "three parts")
    return r


@pytest.mark.parametrize("mode", ["check", "resplit"])
@pytest.mark.parametrize("part", ["docs/naming/main-80010000.md", "docs/naming/main-80080000.md",
                                  "docs/naming-log/main-80040000.md", "docs/naming/st05.md"])
def test_resplit_fails_on_one_missing_indexed_part(three_repo, mode, part):
    r = three_repo
    assert part.rsplit("/", 1)[1][:-3] in (r / ("docs/naming.md" if part.startswith("docs/naming/") else
                                                "docs/naming-log.md")).read_text()
    (r / part).unlink()
    before = {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()}
    res = tool(r, mode)
    assert res.returncode == 2 and part in res.stderr and "do not exist" in res.stderr, (res.stdout, res.stderr)
    assert {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()} == before   # nothing written


@pytest.mark.parametrize("mode", ["check", "resplit"])
@pytest.mark.parametrize("part", ["docs/naming/main-80080000.md", "docs/naming-log/main-80080000.md", "docs/naming/st99.md"])
def test_resplit_fails_on_a_part_no_index_lists(two_repo, mode, part):
    """A part file present but not in its hub's index (a leftover of an earlier resplit, a half-done one) is unknown
    state: its rows would be read twice. check and resplit fail and write nothing."""
    r = two_repo
    src = "docs/naming/main-80040000.md" if part.startswith("docs/naming/") else "docs/naming-log/main-80040000.md"
    (r / part).write_text((r / src).read_text())
    before = {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()}
    res = tool(r, mode)
    assert res.returncode == 2 and part in res.stderr and "its index does not list" in res.stderr, (res.stdout, res.stderr)
    assert {p: p.read_text() for p in (r / "docs").rglob("*.md") if p.is_file()} == before   # nothing written


def test_resplit_texts_names_every_missing_part():
    files = ns.resplit_texts(two_files())
    del files["docs/naming/main-80010000.md"], files["docs/naming-log/main-80080000.md"]
    with pytest.raises(ValueError, match="main-80010000.md"):
        ns.resplit_texts(files)
    files = ns.resplit_texts(two_files())
    del files["docs/naming-log/main-80080000.md"]
    with pytest.raises(ValueError, match="naming-log/main-80080000.md"):
        ns.resplit_texts(files)


def test_verify_rejects_a_cut_outside_main_cuts(two_repo):
    """A consistent layout with an extra, undeclared cut (0x80060000): the rows conserved, the indexes right, yet not the
    declared table's layout. verify must fail; the checked layout never decides which cuts are valid."""
    r = two_repo
    mid = r / "docs/naming/main-80040000.md"
    mid.write_text(mid.read_text() + row("main 0x80060010", "Mid_hi"))
    git(r, "commit", "-qam", "a row above 0x80060000")
    extra = ns.resplit_texts(files_of(r), ns.MAIN_CUTS + (0x80060000,))
    assert "Mid_hi" in extra["docs/naming/main-80060000.md"]
    for rel, t in extra.items():
        (r / rel).write_text(t)
    res = tool(r, "verify", "HEAD")
    assert res.returncode == 1 and "verify HEAD: FAIL" in res.stdout, res.stdout + res.stderr
    assert "docs/naming/main-80060000.md: a main part at 0x80060000, a cut not in MAIN_CUTS" in res.stdout, res.stdout
    git(r, "checkout", "-q", "--", ".")                                 # control: the declared table verifies
    res = tool(r, "resplit")                         # the extra layout's new parts are left behind, unindexed: refused
    assert res.returncode == 2 and "its index does not list" in res.stderr, res.stdout + res.stderr
    git(r, "clean", "-fdq", "--", "docs")
    assert tool(r, "resplit").returncode == 0
    assert tool(r, "verify", "HEAD").returncode == 0
