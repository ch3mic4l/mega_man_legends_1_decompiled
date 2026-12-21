"""tools/reportlint.py [H10] pane exceptions (m7-slmjs1 r1; SESSLOG-Q1, user 2026-12-07 22:0x, and CLAIMEDIT-Q1, 12-08 00:0x):
a pane run of the report lint or of the claim-row edit `claimslint --add` / `--release` is no finding; every other check run
in the pane, every other claimslint mode included, still is one without an `MJS GAP` line. The exception cases fail at BASE
(H10 found) and pass at the tip."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import reportlint as rp  # noqa: E402


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    git(tmp_path, "init", "-q")
    (tmp_path / ".gitignore").write_text(".team/\n")
    (tmp_path / "a.txt").write_text("one\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base")
    (tmp_path / ".team").mkdir()
    return tmp_path


def h10(tree, body):
    base = git(tree, "rev-parse", "HEAD")
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "docs" / "notes.md").write_text("x\n")
    git(tree, "add", "docs/notes.md")
    git(tree, "commit", "-qm", "[docs] notes")
    tip = git(tree, "rev-parse", "HEAD")
    text = f"# m7-x r1 report\nReview range: `{base}..{tip}`\n## Checks\n{body}\nTested: {tip}\nSTATUS: DONE\n"
    p = tree / ".team" / "m7-x-r1-report.md"
    p.write_text(text)
    return [r for r, _n, _m in rp.lint_text(text, None, tree, report_path=str(p)) if r == "H10"]


@pytest.mark.parametrize("line", [
    "- reportlint: 0 findings (ran direct on the host)\n",
    "- `tools/reportlint.py .team/m7-x-r1-report.md`: 0 findings, run in the pane (SESSLOG-Q1)\n",
    "- reportlint: 0 findings, run locally\n",
    "- `python3 tools/claimslint.py --add 'docs/x.md' --task m7-x-r1`: row added, run in the pane\n",
    "- `tools/claimslint.py --release decomp/m7-x-r1`: released, run locally\n",
])
def test_pane_exception_is_no_finding(tree, line):
    assert h10(tree, line) == []


@pytest.mark.parametrize("line", [
    "- claimslint: pass (run in the pane)\n",                                   # the plain check: an MJS job
    "- `tools/claimslint.py --range B..T --task m7-x-r1`: 0 findings, run in the pane\n",
    "- `tools/claimslint.py --stale`: none, run locally\n",
    "- `tools/claimslint.py --add X --range B..T`: run in the pane\n",          # a range mode on the same row
    "- namepreflight: 0 findings (ran direct on the host)\n",
    "- branchclash: no conflict, run in the pane\n",
    "- pytest: 3 passed (run locally)\n",
])
def test_other_pane_runs_still_find(tree, line):
    assert h10(tree, line) == ["H10"]


def test_finding_text_names_the_exceptions(tree):
    p = tree / ".team" / "x.md"
    msgs = [m for r, _n, m in rp.lint_text("# r\n## Checks\n- branchclash: ok, run in the pane\nSTATUS: DONE\n", None, tree,
                                            report_path=str(p)) if r == "H10"]
    assert msgs and "pane exceptions" in msgs[0] and "claimslint --add/--release" in msgs[0]
