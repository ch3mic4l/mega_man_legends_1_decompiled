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
