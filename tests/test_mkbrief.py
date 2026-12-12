"""tools/orch/mkbrief.py brief text (m7-slmjs1 r1; session review 2026-12-07 item 1 b-d and SESSLOG-Q1 / CLAIMEDIT-Q1): the coder brief
names the two pane exceptions, the gate helper, the keep-working rule for the per-commit check and honest job sizes; the review brief
runs the report lint in the pane or reads the dispatcher's job. Each assertion fails at BASE and passes at the tip."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def briefs(tmp_path, lane=None):
    team = tmp_path / "team"
    obl = tmp_path / "obl.md"
    obl.write_text("Obligations.")
    spec = tmp_path / "spec.py"
    spec.write_text(f"brief('demo', {lane!r}, 'T', 'Do.', 'pytest', 'Look.', False)\n")
    r = subprocess.run([sys.executable, str(ROOT / "tools/orch/mkbrief.py"), str(spec), "--team-dir", str(team), "--obligations", str(obl)],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return (" ".join((team / "m7-demo-r1-task.md").read_text().split()),
            " ".join((team / "m7-demo-r1-review-task.md").read_text().split()))


def test_coder_brief_names_the_pane_exceptions_and_the_gate(tmp_path):
    task, _ = briefs(tmp_path)
    assert "`tools/reportlint.py` and `tools/claimslint.py --add`/`--release`" in task
    assert "tools/mjs/gate.py --task ID --kind commit" in task and "never park on it" in task
    assert "checks `-c 4`, lints `-c 1`/`-c 2`" in task
    assert "-c 8 -m 12G -t 4h" not in task


def test_review_brief_lint_in_the_pane_or_the_dispatchers_job(tmp_path):
    _, review = briefs(tmp_path)
    assert "tools/reportlint.py REPORT --brief BRIEF --tree TREE` in the pane" in review
    assert "read the job your prompt names" in review


def test_lane9_brief_names_the_pane_model_and_worktree(tmp_path):
    task, review = briefs(tmp_path, "lane9")
    assert "**mml-coder9** (Codex GPT-6.3 Astra medium)" in task
    assert "in `~/MML1-lane9` on branch `lane9`" in task
    assert "~/MML1-lane9" in review
