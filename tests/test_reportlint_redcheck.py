"""tools/reportlint.py [H11] [H12] (m7-retrotool32 r1, retro 2026-12-15 #3): a required check whose cited MJS job ended FAIL,
INCONCLUSIVE / timed out or has not finished is an error, not a carried row; a brief step marked carried / NOT THIS TASK needs a
cited orchestrator ruling. The cases are the reviews' own (m7-subrec240-r1-review.md:5, m7-promo1hits1fix1-r1-review.md:18,20,
m7-farmtail1-r1-review.md:5); at BASE none of them is a finding (fail-before), at the tip each is (pass-after)."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import checksummary  # noqa: E402
import reportlint as rp  # noqa: E402

BRIEF = """# Task m7-x (attempt r1)

## Do
1. Fix the thing in `tools/x.py`.
2. Apply the same fix to the other entries.
3. Document it.

Checks: `make mergetests-range BASE=<BASE>`, `git diff --check`, `make hygiene`, `tools/reportlint.py` on this report.
"""
JOB = "261214-160456-16a18d"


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


def lint(tree, body, brief=BRIEF, status="DONE", path="tests/test_x.py"):
    base = git(tree, "rev-parse", "HEAD")
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(p.read_text() + "x\n" if p.exists() else "x\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-x r1: change")
    tip = git(tree, "rev-parse", "HEAD")
    text = (f"Worktree: {tree}, branch lane6, tip {tip}\n# m7-x r1 report\nReview range: `{base}..{tip}`\n## Checks\n{body}\n"
            f"Tested: {tip}\nSTATUS: {status}\n")
    rep = tree / ".team" / "m7-x-r1-report.md"
    rep.write_text(text)
    return [(r, m) for r, _n, m in rp.lint_text(text, brief, tree, report_path=str(rep)) if r in ("H11", "H12")]


# ---- [H11] -----------------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("line", [
    f"- make mergetests-range: FAIL (exit 2), MJS {JOB}: 25 failures from other tasks, NOT THIS TASK (carried)",
    f"- `make mergetests-range BASE=abc1234`: MJS {JOB} ended `mergetests: INCONCLUSIVE timeout after 1200.0 s` (exit 0)",
    f"- mergetests-range: MJS {JOB} timed out after 1200 s with tests unfinished",
    f"- mergetests-range at the tip: MJS {JOB} still queued when this report was written",
])
def test_red_or_unfinished_required_check_is_h11(tree, line):
    found = lint(tree, line)
    assert [r for r, _m in found if r == "H11"], found
    assert "no ack accepted" in next(m for r, m in found if r == "H11")


@pytest.mark.parametrize("line", [
    f"- make mergetests-range: MJS {JOB} PASS (1290 passed)",                                     # green
    f"- make mergetests-range: first job {JOB} timed out (MJS GAP: stuck job); rerun 261214-170000-aaaaaa PASS",
    f"- make mergetests-range: 0 failed, 1290 passed (MJS {JOB})",
    f"- pytest tests/test_x.py at BASE: FAIL (MJS {JOB}), fail-before as asked; make mergetests-range PASS (MJS 261214-170000-aaaaaa)",
    f"- make mergetests-range: FAIL (MJS {JOB}); waived by the orchestrator 2026-12-15 (TC6-Q1 (a))",   # a cited ruling
    "- make mergetests-range: FAIL, no MJS id cited",                                               # no job cited: [U1]/[H7]'s
    f"- make pc-check: FAIL (MJS {JOB})",                                                           # not a required check
])
def test_green_ruled_or_unrequired_is_no_h11(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H11"] == []


def test_blocked_report_and_no_brief_are_not_judged(tree):
    line = f"- make mergetests-range: FAIL (exit 2), MJS {JOB}"
    assert lint(tree, line, status="BLOCKED") == []
    assert lint(tree, line, brief=None) == []


def test_documents_only_range_keeps_retro_q1(tree):
    # RETRO-Q1 / [C7]: a range that changes nothing under config/ or tests/ is not asked for mergetests-range
    found = lint(tree, f"- make mergetests-range: FAIL (MJS {JOB})", path="docs/notes.md")
    assert [r for r, _m in found if r == "H11"] == []


def test_h11_accepts_no_ack(tree):
    assert "H11" in rp.NO_ACK_RULES


def test_retained_red_record_of_the_tip_is_h11(tree, capsys):
    found = lint(tree, "- make mergetests-range: see the record")
    assert not [r for r, _m in found if r == "H11"]
    tip = git(tree, "rev-parse", "HEAD")
    job = {"id": JOB, "state": "failed", "exit": 2, "cmd": "make mergetests-range BASE=x", "started": 1.0, "ended": 2.0}
    checksummary.write_record(tree, "m7-x-r1", "make mergetests-range", job, "mergetests: FAIL 25 failed\n", tip, "test")
    rep = tree / ".team" / "m7-x-r1-report.md"
    text = rep.read_text()
    found = [(r, m) for r, _n, m in rp.lint_text(text, BRIEF, tree, report_path=str(rep)) if r == "H11"]
    assert found and "has a retained run of the tip" in found[0][1], found


# m7-retrotool32fix1 (review m7-retrotool32 #1): a backticked one-word result is the job's result, not a quotation
@pytest.mark.parametrize("line", [
    f"- make mergetests-range: MJS {JOB} ended `FAIL` (exit 2)",
    f"- make mergetests-range: MJS {JOB} ended `INCONCLUSIVE`",
    f"- make mergetests-range (MJS {JOB}): `timeout` after 1200 s",
    f"- make mergetests-range: MJS {JOB} result `FAIL`",
    f"- make mergetests-range: MJS {JOB} `INCONCLUSIVE` (exit 0)",
])
def test_backticked_one_word_result_is_h11(tree, line):
    found = lint(tree, line)
    assert [r for r, _m in found if r == "H11"], (line, found)


@pytest.mark.parametrize("line", [
    # terminology: the word is mentioned, not stated as the job's result
    f"- make mergetests-range: MJS {JOB} PASS (1290 passed); the lint now treats `FAIL` / `timeout` rows as red",
    f"- make mergetests-range PASS (MJS {JOB}); a result word like `INCONCLUSIVE` is red",
    f"- make mergetests-range: MJS {JOB} PASS; reportlint says `FAIL` rows need a rerun",
    f"- make mergetests-range: the `FAIL` word is quoted only (MJS {JOB} PASS)",
])
def test_backticked_mention_is_no_h11(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H11"] == [], line


# m7-retrotool32fix2 (review m7-retrotool32fix1 #1): a backticked result after a dash, with the cited job after it
@pytest.mark.parametrize("line", [
    f"- make mergetests-range \u2014 `FAIL` (MJS {JOB})",
    f"- make mergetests-range \u2014 `INCONCLUSIVE` (MJS {JOB})",
    f"- make mergetests-range \u2014 `timeout` (MJS {JOB})",
    f"- make mergetests-range \u2013 `FAIL` (MJS {JOB})",
    f"- make mergetests-range - `FAIL` (MJS {JOB})",
    f"- make mergetests-range -- `INCONCLUSIVE` (MJS {JOB})",
    f"- make mergetests-range `timeout` (MJS {JOB})",
    f"- make mergetests-range \u2014 `FAIL`, MJS job {JOB}",
])
def test_backticked_result_after_a_dash_is_h11(tree, line):
    found = lint(tree, line)
    assert [r for r, _m in found if r == "H11"], (line, found)


@pytest.mark.parametrize("line", [
    # a backticked PASS stated as the rerun's result clears the first job's red one
    f"- make mergetests-range: first job {JOB} timed out (MJS GAP: stuck job); rerun 261214-170000-aaaaaa \u2014 `PASS`",
    f"- make mergetests-range: first job {JOB} timed out (MJS GAP: stuck job); rerun \u2014 `PASS` (MJS 261214-170000-aaaaaa)",
    # terminology after a dash stays a mention
    f"- make mergetests-range PASS (MJS {JOB}) \u2014 `FAIL` / `timeout` rows are red",
    f"- make mergetests-range PASS (MJS {JOB}) - a result word like `FAIL` is red",
])
def test_backticked_pass_or_mention_after_a_dash_is_no_h11(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H11"] == [], line


def test_blank_quotes_keeps_a_dashed_result():
    assert "FAIL" in rp._blank_quotes(f"- make mergetests-range \u2014 `FAIL` (MJS {JOB})")
    assert "PASS" in rp._blank_quotes(f"- make mergetests-range \u2014 `PASS` (MJS {JOB})")
    assert "FAIL" not in rp._blank_quotes("- `FAIL` / `timeout` rows are red")     # a leading bullet dash is no result dash


def test_blank_quotes_keeps_a_stated_result_only():
    assert "FAIL" in rp._blank_quotes(f"MJS {JOB} ended `FAIL` (exit 2)")
    assert "FAIL" not in rp._blank_quotes("the lint treats `FAIL` / `timeout` rows as red")
    assert "carried" not in rp._blank_quotes("ended `carried`")                       # not a red word: blanked as before


# ---- [H12] -----------------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("line", [
    "- Do 2 (the same fix for the other entries): carried to a later task",
    "- Step 2: NOT THIS TASK",
    "- item 2 is out of scope; deferred to the next brief",
    "- `git diff --check`: carried",
])
def test_step_or_check_carried_without_ruling_is_h12(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H12"], line


# m7-retrotool32fix1 (review m7-retrotool32 #2): unfinished work carried INTO a later task is a carry; inherited work carried in is not
@pytest.mark.parametrize("line", [
    "- Do 2: carried into the next task",
    "- Do 2 (the other entries): carried in to a later brief",
    "- item 2: carried into a follow-up task",
    "- `git diff --check`: carried into the next round",
    f"- make mergetests-range: carried into the lane's next task (MJS {JOB} not run)",
    "- Step 2: carried over to the next task",
])
def test_carried_into_a_later_task_is_h12(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H12"], line


@pytest.mark.parametrize("line", [
    "- Do 2: carried on the orchestrator's ruling (orchestrator 2026-12-15 09:1x, farmtail1 scope)",
    "- Do 2: NOT THIS TASK per SR7-Q1 (b)",
    "- Do 2: done in `tools/x.py`; nothing carried",
    "- Do 2: the lint now says `carried` / `NOT THIS TASK` rows need a ruling",            # quoted words
    "- pytest failures carried from BASE: 2 at BASE, 2 at the tip",                      # [X2]'s
    "- Do 9: carried (no such Do item in the brief)",
    "- the inherited devicelint finding: carried to the next brief",                      # neither a step nor a required check
    "- Do 2 fixes the finding carried in from BASE",                                       # inherited, not deferred
    "- Do 2: the review finding carried into this task (Also first) is done",
    "- Do 2: done; the BASE failures carried into this round are listed under Carried from BASE",
    "- the devicelint line carried into the next task is neither a step nor a check",       # no step, no required check
])
def test_ruled_quoted_or_unrelated_is_no_h12(tree, line):
    assert [r for r, _m in lint(tree, line) if r == "H12"] == [], line


def test_how_to_clear_lines_exist():
    assert all(len(rp.HOW_TO_CLEAR[c].split()) >= 8 for c in ("H11", "H12"))
