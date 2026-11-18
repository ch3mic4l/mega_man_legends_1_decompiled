"""tools/mergepreflight.py: the route lint over the whole merge range and the release evidence of the tested tip, on a temp git tree."""
import json
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mergepreflight as mp  # noqa: E402

ENTRIES = [
    {"id": "card-a", "frames": 100, "card": {"generate": True, "at": "pass:90", "files": ["a"]}},
    {"id": "leg", "start": "card-a", "frames": 300, "press_file": "config/leg.press", "checks": [{"pass": 300, "facts": {}}]},
    {"id": "other", "frames": 300, "press_file": "config/other.press", "checks": [{"pass": 300, "facts": {}}]},
]
CLEAN = "# m7-x: a leg\n# Inherited forges: none\npass:10 UP,6\npass:250 DOWN,6\n"
STALE = "# m7-x: a leg\n# Inherited forges: none\n# Inherited Woods 0x604 forge via card-a; no new forge.\npass:10 UP,6\npass:250 DOWN,6\n"
OLD_LINT = '"""Route lint (old).\n\n  [F1] inherited forges   ...\n  [E1] end checked        ...\n"""\n'
BRIEF = "# Task m7-xmerge (attempt r1): merge master\n\nChecks: `make check`, the release check (all entries, cited by its results.json revision).\n"


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


def commit(tree, msg, files):
    for name, text in files.items():
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_text(text)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", msg)
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def lane(tmp_path):
    """master: the manifest and an old routelint without [F2]; lane: an earlier task's stale prose, then this task's own commit."""
    tree = tmp_path / "tree"
    tree.mkdir()
    git(tree, "init", "-q", "-b", "master")
    commit(tree, "master", {"config/release_milestones.yaml": yaml.safe_dump({"version": 1, "milestones": ENTRIES}, sort_keys=False),
                            "config/leg.press": CLEAN, "config/other.press": CLEAN, "tools/routelint.py": OLD_LINT})
    git(tree, "checkout", "-qb", "lane")
    earlier = commit(tree, "earlier task: stale forge prose", {"config/leg.press": STALE})        # in the merge range only
    tip = commit(tree, "this task", {"docs/x.md": "a doc\n"})
    return tree, earlier, tip


def report(tmp_path, base, tip, extra=""):
    p = tmp_path / "report.md"
    p.write_text(f"# report\n\n## Summary\nmerged.\n\nReview range `{base}..{tip}`.\n{extra}Tested: {tip} (make check)\nSTATUS: DONE\n")
    return p


def results(tree, run, rev):
    d = tree / "build/pc/release-check" / run
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps({"results": [{"id": "leg", "pass": True}], "revision": rev, "dirty": []}))
    return f"build/pc/release-check/{run}/results.json"


def test_f2_in_the_merge_range_outside_the_tasks_own_range(lane, tmp_path):
    # segroute96merge review: the tip's routelint had no F2, and the task's own range did not pick the stale entries
    tree, earlier, tip = lane
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-ok', tip)}\n")
    found, notes = mp.preflight(rep, None, tree)
    assert any(n.startswith("[M1]") and "lacks rule(s) B1, F2, R1, R2, V1" in n for n in notes)
    f2 = [t for r, t in found if r == "M2"]
    assert len(f2) == 1 and f2[0].startswith("routelint [F2] config/leg.press:3:") and "no forging ancestor" in f2[0]
    assert any("merge range" in n and "1 finding in 1 entry" in n for n in notes)
    assert any("review range" in n and "0 findings in 0 entries" in n for n in notes)             # the task's own range alone sees nothing


def test_clean_merge_and_its_exit_code(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-ok', tip)}\n")
    brief = tmp_path / "brief.md"
    brief.write_text(BRIEF)
    assert mp.main([str(rep), "--brief", str(brief), "--tree", str(tree)]) == 0
    assert capsys.readouterr().out.rstrip().endswith("mergepreflight: 0 findings")


def test_release_evidence_of_another_revision_and_none_cited(lane, tmp_path):
    # pcplay68merge review: the cited results.json records an earlier revision than the tested tip
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    brief = tmp_path / "brief.md"
    brief.write_text(BRIEF)
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-old', earlier)}\n")
    found, _ = mp.preflight(rep, brief, tree)
    assert [r for r, _ in found] == ["M3"] and found[0][1].startswith("reportlint [R1]") and f"records revision {earlier[:9]}" in found[0][1]
    rep = report(tmp_path, earlier, tip)                                                  # the brief asks for one, none cited
    found, _ = mp.preflight(rep, brief, tree)
    assert [r for r, _ in found] == ["M3"] and "cites no `release-check/<run>/results.json`" in found[0][1]
    brief.write_text("Checks: `make check`.\n")                                         # no release check asked: no M3
    assert mp.preflight(rep, brief, tree)[0] == []


def test_tested_and_range_tip_must_be_head(lane, tmp_path):
    tree, earlier, tip = lane
    tip2 = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-tip', tip2)}\n")      # names the old tip
    rules = sorted(t.split("]")[0] for r, t in mp.preflight(rep, None, tree)[0] if r == "M3")
    assert rules == ["reportlint [R1", "reportlint [T1", "reportlint [T2"]


def test_no_merge_base_and_no_review_range(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    rep = tmp_path / "bare.md"
    rep.write_text(f"Tested: {tip}\nSTATUS: DONE\n")
    found, _ = mp.preflight(rep, None, tree, into="no-such-branch")
    assert [r for r, _ in found] == ["M2", "M2"]
    assert "no merge base of no-such-branch" in found[0][1] and "names no review range" in found[1][1]
    assert mp.main([str(tmp_path / "gone.md")]) == 2
    assert mp.main([str(rep), "--tree", str(tmp_path)]) == 2                           # not a git tree
