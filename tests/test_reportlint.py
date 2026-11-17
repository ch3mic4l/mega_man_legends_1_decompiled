"""tools/reportlint.py: a report's status line, tested revision, release evidence, the brief's checks and DONE against undone items, in a temp
git tree; and tools/pc/release_check.py's `dirty` list, which the evidence rule reads."""
import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import reportlint as rp  # noqa: E402

BRIEF = """# Task m7-x
**Time box:** 4 h. Keep going.
Checks: `make check`, `make pc-check`, `git diff --check`, `.venv/bin/python tools/routelint.py --range BASE HEAD` (no finding left), `tools/branchclash.py` (CONFLICT -> revert).
Also: `.venv/bin/python -m pytest -q tests/test_release_check.py tests/test_pc_frame.py` on the final tree.
"""


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True, capture_output=True, text=True).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    git(tmp_path, "init", "-q")
    (tmp_path / ".gitignore").write_text(".team/\nbuild/\n")
    (tmp_path / "a.txt").write_text("one\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base")
    (tmp_path / "a.txt").write_text("two\n")
    git(tmp_path, "commit", "-qam", "[tools] the route")
    (tmp_path / ".team").mkdir()
    (tmp_path / "brief.md").write_text(BRIEF)
    return tmp_path


def evidence(tree, run, rev, n=3, dirty=()):
    d = tree / "build/pc/release-check" / run
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps({"results": [{"id": str(i), "pass": True} for i in range(n)], "revision": rev, "dirty": list(dirty)}))


def report(tree, head, status="DONE", summary="- street 3 cleared by inputs, carded", checks=None, tested=True, times="Start 09:00, end 12:50."):
    checks = checks if checks is not None else ("- make check: OK\n- make pc-check: OK\n- git diff --check: clean\n- routelint.py --range: 0 findings\n"
                                                "- branchclash.py: no conflict\n- pytest trio: 12 passed\n- release check 3/3 at the tip: "
                                                "build/pc/release-check/run-abc/results.json\n")
    text = f"# m7-x r1 report\n## Summary\n{summary}\n## Times\n{times}\n## Checks\n{checks}\n" + (f"Tested: {head} (make check)\n" if tested else "") \
        + (f"STATUS: {status}\n" if status else "")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(text)
    return p


def rules(found):
    return [f[0] for f in found]


def test_a_clean_report(tree, capsys):
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    p = report(tree, head)
    assert rp.lint(p, tree / "brief.md", tree) == []
    assert rp.main([str(p), "--brief", str(tree / "brief.md")]) == 0 and capsys.readouterr().out == "reportlint: 0 findings\n"   # the tree is found from the report
    assert rp.lint(report(tree, head[:9]), tree / "brief.md", tree) == []          # a short sha that is HEAD


def test_status_and_tested_revision(tree):
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", head)
    assert rules(rp.lint(report(tree, head, status=None), None, tree)) == ["S1"]
    assert rules(rp.lint(report(tree, head, tested=False), None, tree)) == ["T1"]
    f = rp.lint(report(tree, "1234567"), None, tree)
    assert rules(f) == ["T1"] and "names no commit" in f[0][2]
    f = rp.lint(report(tree, base, checks="- make check: OK\n"), None, tree)
    assert rules(f) == ["T1"] and "is not the tree's HEAD" in f[0][2] and "1 commit(s) follow it" in f[0][2] and "[tools] the route" in f[0][2]


def test_release_evidence_must_be_of_the_tested_revision_clean_and_counted(tree):
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", base)                                               # run before the last commit
    f = rp.lint(report(tree, head), None, tree)
    assert rules(f) == ["R1"] and f"records revision {base[:9]}, not the tested {head[:9]} (1 file(s) differ: a.txt)" in f[0][2]
    evidence(tree, "run-dirty", head, dirty=["config/release_milestones.yaml"])
    f = rp.lint(report(tree, head, checks="- release check 3/3: build/pc/release-check/run-dirty/results.json\n"), None, tree)
    assert rules(f) == ["R1"] and "uncommitted changes (config/release_milestones.yaml)" in f[0][2]
    evidence(tree, "run-count", head, n=212)
    f = rp.lint(report(tree, head, checks="- release check 213/213 PASS at the tip (build/pc/release-check/run-count)\n"), None, tree)
    assert rules(f) == ["R1"] and "says 213/213" in f[0][2] and "holds 212 results" in f[0][2]
    f = rp.lint(report(tree, head, checks="- release check 3/3 PASS\n"), None, tree)
    assert rules(f) == ["R1"] and "no `.../release-check/<run>/results.json` is cited" in f[0][2]
    f = rp.lint(report(tree, head, checks="- release check 3/3: build/pc/release-check/run-gone/results.json\n"), None, tree)
    assert rules(f) == ["R1"] and "is not there" in f[0][2]


def test_checks_the_brief_names(tree):
    head = git(tree, "rev-parse", "HEAD")
    assert [c for c, _ in rp.brief_checks(BRIEF)] == ["make check", "make pc-check", "git diff --check", ".venv/bin/python tools/routelint.py --range BASE HEAD",
                                                      "tools/branchclash.py", ".venv/bin/python -m pytest -q tests/test_release_check.py tests/test_pc_frame.py"]
    f = rp.lint(report(tree, head, checks="- make check: OK\n- git diff --check: clean\n- pytest: 12 passed\n"), tree / "brief.md", tree)
    assert rules(f) == ["C1", "C1", "C1"] and [x[2].split("`")[1] for x in f] == ["make pc-check", ".venv/bin/python tools/routelint.py --range BASE HEAD",
                                                                                 "tools/branchclash.py"]


def test_done_with_an_undone_item_and_the_time_box(tree):
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    f = rp.lint(report(tree, head, summary="- both cars destroyed\n- **Street 3 not cleared** (flag 0x68 unset)", times="11:38 to 13:57"), tree / "brief.md", tree)
    assert rules(f) == ["D1"] and f[0][1] == 4 and "Street 3 not cleared" in f[0][2] and "2.3 h of the brief's 4 h time box were used" in f[0][2]
    f = rp.lint(report(tree, head, summary="- item 2: no attempt was made"), None, tree)
    assert rules(f) == ["D1"] and "time box" not in f[0][2]
    assert rp.lint(report(tree, head, status="BLOCKED", summary="- street 3 not cleared"), tree / "brief.md", tree) == []      # said honestly
    assert rp.lint(report(tree, head, summary="- cleared; nothing was forged", times="09:00-12:55"), tree / "brief.md", tree) == []


def test_usage(tree, tmp_path, capsys):
    assert rp.main([str(tree / "nope.md")]) == 2
    lone = tmp_path.parent / "lone-report.md"
    lone.write_text("STATUS: DONE\n")
    assert rp.main([str(lone)]) in (1, 2)                                         # no tree of its own: an error unless a parent is a repository
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, status=None)
    assert rp.main([str(p), "--tree", str(tree)]) == 1 and "[S1]" in capsys.readouterr().out


def test_release_check_lists_uncommitted_tracked_files(tree, monkeypatch):
    import release_check as rc
    monkeypatch.setattr(rc, "ROOT", tree)
    monkeypatch.delenv("MML_RELEASE_REVISION", raising=False)
    assert rc.dirty() == []
    (tree / "a.txt").write_text("three\n")
    (tree / "new.txt").write_text("untracked files do not count\n")
    assert rc.dirty() == ["a.txt"]
    monkeypatch.setenv("MML_RELEASE_REVISION", "a" * 40)
    assert rc.dirty() is None                                                     # a packed run: this tree cannot say
