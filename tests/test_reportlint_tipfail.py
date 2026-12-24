"""tools/reportlint.py [H13] (m7-retrotool34 r1, retro 2026-12-18 #2): in --pre-review, a FAIL step in the tip gate the report cites
for the tip is a finding unless a line naming the step cites a ruling ([H12] form); a log that cannot be read or parsed is a GAP,
never clean. The review cases: snapchain2fix1-r1-review.md:5 (a red mergetests-range step), fieldname3-r1-review.md:4 (a red
branchclash step), each handed in as the tip."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import reportlint as rp  # noqa: E402

JOB = "261218-100000-aaaaaa"
JOB2 = "261218-110000-bbbbbb"
OLD = "261218-090000-cccccc"


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    t = tmp_path / "tree"
    t.mkdir()
    git(t, "init", "-q")
    (t / ".gitignore").write_text(".team/\n")
    (t / "a.txt").write_text("one\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "base")
    (t / "tools").mkdir()
    (t / "tools" / "x.py").write_text("x = 1\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[tools] m7-x r1: change")
    (t / ".team").mkdir()
    return t


def revs(tree):
    return git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")


def gatelog(rev, steps, total=True, plan=True, entry=False):
    out = [f"gate: plan 0123456789ab task mml-m7-x-r1 kind tip rev {rev} half home"] if plan else []
    out += [f"mjs-entry: rev={rev}"] if entry else []
    for name, word in steps:
        out += [f"gate: >>> {name}", "...", f"gate: {name}: {word}" + (" (exit 1)" if word == "FAIL" else "")]
    if total:
        out.append(f"gate: {sum(w == 'PASS' for _n, w in steps)}/{len(steps)} passed")
    return "\n".join(out) + "\n"


GREEN = [("make check", "PASS"), ("git diff --check", "PASS"), ("make mergetests-range", "PASS")]
RED = [("make check", "PASS"), ("git diff --check", "PASS"), ("make mergetests-range", "FAIL")]


def report(tree, body, status="DONE", field=True):
    base, tip = revs(tree)
    return (f"Worktree: {tree}, branch lane4, tip {tip}\n# m7-x r1 report\n" + (f"Review range: `{base}..{tip}`\n" if field else "")
            + f"## Checks\n{body}\nTested: {tip}\nSTATUS: {status}\n")


# MJS `submitted` times by job: the real submission order (m7-retrotool34fix1), deliberately unlike the ids' order for OLD
TIMES = {OLD: 1797600000.0, JOB: 1797603600.5, JOB2: 1797607200.25}


def h13(tree, body, logs, status="DONE", field=True, times=None):
    """[H13] findings of tip_gate_fails with LOGS {job id: log text or None} as the `mjs logs` oracle and TIMES {job id:
    submitted time or None} as the job-record oracle."""
    lines = rp.report_lines(report(tree, body, status, field))
    st = rp.STATUS_RE.match(lines[-1])
    times = TIMES if times is None else times
    return [m for _r, _n, m in rp.tip_gate_fails(lines, tree, revs(tree)[1], lambda _i: False, st, fetch=logs.get,
                                                   submitted=times.get)]


# ---- findings ---------------------------------------------------------------------------------------------------------------------

def test_a_fail_step_in_the_tip_gate_is_a_finding(tree):
    found = h13(tree, f"- Tip gate at the tip: MJS {JOB}: 2/3 passed", {JOB: gatelog(revs(tree)[1], RED)})
    assert len(found) == 1 and "step `make mergetests-range` FAILED (exit 1)" in found[0] and JOB in found[0]


def test_each_fail_step_is_its_own_finding(tree):
    steps = [("make check", "PASS"), ("branchclash", "FAIL"), ("make mergetests-range", "FAIL")]
    found = h13(tree, f"- tip gate (`--kind tip`): MJS {JOB}", {JOB: gatelog(revs(tree)[1], steps)})
    assert [("branchclash" in m, "mergetests" in m) for m in found] == [(True, False), (False, True)]


def test_a_fail_with_a_ruling_on_a_line_naming_the_step_is_waived(tree):
    body = (f"- Tip gate: MJS {JOB}: 2/3 passed\n"
            "- make mergetests-range: the failures are other lanes' tests, waived by the orchestrator 2026-12-18 (MT-Q1)")
    assert h13(tree, body, {JOB: gatelog(revs(tree)[1], RED)}) == []


def test_a_ruling_on_a_line_that_does_not_name_the_step_waives_nothing(tree):
    body = f"- Tip gate: MJS {JOB}: 2/3 passed (orchestrator 2026-12-18)\n- branchclash: waived (BC-Q1)"
    assert len(h13(tree, body, {JOB: gatelog(revs(tree)[1], RED)})) == 1


def test_a_step_named_without_a_ruling_is_still_a_finding(tree):
    body = f"- Tip gate: MJS {JOB}: 2/3 passed\n- make mergetests-range failed: other lanes' tests, NOT THIS TASK"
    assert len(h13(tree, body, {JOB: gatelog(revs(tree)[1], RED)})) == 1


def test_all_pass_is_clean(tree):
    assert h13(tree, f"- Tip gate: MJS {JOB}: 3/3 passed", {JOB: gatelog(revs(tree)[1], GREEN)}) == []


def test_final_gate_and_kind_final_lines_count_as_tip_gates(tree):
    assert len(h13(tree, f"- final gate: MJS {JOB}", {JOB: gatelog(revs(tree)[1], RED)})) == 1
    assert len(h13(tree, f"- `gate.py --kind final`: MJS {JOB}", {JOB: gatelog(revs(tree)[1], RED)})) == 1


def test_a_later_rerun_of_the_same_step_passing_at_the_tip_clears_the_fail(tree):
    tip = revs(tree)[1]
    body = f"- Tip gate: MJS {JOB} (mergetests-range timed out: MJS GAP), rerun `--rerun-failed` tip gate MJS {JOB2}: 3/3 passed"
    assert h13(tree, body, {JOB: gatelog(tip, RED), JOB2: gatelog(tip, GREEN)}) == []


def test_an_earlier_pass_does_not_clear_a_later_fail(tree):
    tip = revs(tree)[1]
    body = f"- Tip gate: MJS {JOB} 3/3, then tip gate MJS {JOB2}"
    found = h13(tree, body, {JOB: gatelog(tip, GREEN), JOB2: gatelog(tip, RED)})
    assert len(found) == 1 and JOB2 in found[0]


# ---- supersede by real submission order, never by id (m7-retrotool34fix1, review of m7-retrotool34 r1 :5) -------------------------

SAME_LO = "261218-100000-000001"   # two jobs of one second: the 6-hex suffix is random, so the ids carry no order
SAME_HI = "261218-100000-ffffff"


def test_same_second_earlier_pass_with_the_higher_suffix_does_not_clear_a_later_fail(tree):
    tip = revs(tree)[1]
    body = f"- Tip gate: MJS {SAME_HI} 3/3, then tip gate MJS {SAME_LO}"
    found = h13(tree, body, {SAME_HI: gatelog(tip, GREEN), SAME_LO: gatelog(tip, RED)},
                times={SAME_HI: 1797606000.1, SAME_LO: 1797606000.7})
    assert len(found) == 1 and SAME_LO in found[0] and "mergetests-range" in found[0]


def test_same_second_later_pass_with_the_lower_suffix_clears_the_fail(tree):
    tip = revs(tree)[1]
    body = f"- Tip gate: MJS {SAME_HI} (MJS GAP: timed out), rerun `--rerun-failed` tip gate MJS {SAME_LO}: 3/3 passed"
    assert h13(tree, body, {SAME_HI: gatelog(tip, RED), SAME_LO: gatelog(tip, GREEN)},
               times={SAME_HI: 1797606000.1, SAME_LO: 1797606000.7}) == []


@pytest.mark.parametrize("case,times", [
    ("pass_time_missing", {SAME_HI: 1797606000.1}),
    ("fail_time_missing", {SAME_LO: 1797606000.7}),
    ("no_records", {}),
    ("equal_times", {SAME_HI: 1797606000.5, SAME_LO: 1797606000.5}),
    ("unparsed_time", {SAME_HI: 1797606000.1, SAME_LO: "later"}),
])
def test_an_order_that_cannot_be_told_keeps_the_fail(tree, case, times):
    tip = revs(tree)[1]
    body = f"- Tip gate: MJS {SAME_HI}, rerun tip gate MJS {SAME_LO}: 3/3 passed"
    found = h13(tree, body, {SAME_HI: gatelog(tip, RED), SAME_LO: gatelog(tip, GREEN)}, times=times)
    assert len(found) == 1 and SAME_HI in found[0] and "cannot be ordered" in found[0] and SAME_LO in found[0], (case, found)


def test_a_pass_submitted_before_the_fail_is_no_rerun_whatever_the_ids_say(tree):
    tip = revs(tree)[1]   # JOB2's id sorts after JOB's, but JOB2 was submitted first
    found = h13(tree, f"- Tip gate: MJS {JOB}, tip gate MJS {JOB2}", {JOB: gatelog(tip, RED), JOB2: gatelog(tip, GREEN)},
                times={JOB: 1797607200.0, JOB2: 1797603600.0})
    assert len(found) == 1 and JOB in found[0] and "cannot be ordered" not in found[0]


def test_the_default_order_oracle_reads_the_job_record(tree, monkeypatch):
    tip = revs(tree)[1]
    recs = {SAME_HI: {"id": SAME_HI, "submitted": 1797606000.1}, SAME_LO: {"id": SAME_LO, "submitted": 1797606000.7}}
    monkeypatch.setattr(rp.checksummary, "mjs_job", recs.get)
    lines = rp.report_lines(report(tree, f"- Tip gate: MJS {SAME_HI}, rerun tip gate MJS {SAME_LO}: 3/3 passed"))
    logs = {SAME_HI: gatelog(tip, RED), SAME_LO: gatelog(tip, GREEN)}
    assert rp.tip_gate_fails(lines, tree, tip, lambda _i: False, rp.STATUS_RE.match(lines[-1]), fetch=logs.get) == []
    monkeypatch.setattr(rp.checksummary, "mjs_job", lambda _j: None)   # the client gives no record: the FAIL stands
    assert len(rp.tip_gate_fails(lines, tree, tip, lambda _i: False, rp.STATUS_RE.match(lines[-1]), fetch=logs.get)) == 1


def test_a_gate_of_another_revision_is_skipped(tree):
    base, tip = revs(tree)
    body = f"- earlier tip gate MJS {OLD} at the base (red)\n- Tip gate: MJS {JOB}: 3/3 passed"
    assert h13(tree, body, {OLD: gatelog(base, RED), JOB: gatelog(tip, GREEN)}) == []


def test_the_entry_rev_line_names_the_revision_when_there_is_no_plan_line(tree):
    tip = revs(tree)[1]
    assert len(h13(tree, f"- Tip gate: MJS {JOB}", {JOB: gatelog(tip, RED, plan=False, entry=True)})) == 1
    assert h13(tree, f"- Tip gate: MJS {JOB}", {JOB: gatelog(revs(tree)[0], RED, plan=False, entry=True)}) != []  # base only: GAP


# ---- GAPs (fail closed) -----------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("case,log,why", [
    ("missing", None, "gave no log"),
    ("empty", "", "gave no log"),
    ("no_revision", "gate: make check: FAIL (exit 1)\ngate: 0/1 passed\n", "names no revision"),
    ("no_steps", "gate: plan 0123456789ab task t kind tip rev {tip} half home\nkilled\n", "no `gate: CHECK: PASS|WARN|FAIL` line"),
    ("no_total", "gate: plan 0123456789ab task t kind tip rev {tip} half home\ngate: make check: PASS\n", "no `gate: N/M passed`"),
    ("bad_total", "gate: plan 0123456789ab task t kind tip rev {tip} half home\ngate: make check: PASS\ngate: 2/2 passed\n",
     "disagrees with its 1 step"),
])
def test_an_unreadable_or_unparsed_log_is_a_gap(tree, case, log, why):
    tip = revs(tree)[1]
    found = h13(tree, f"- Tip gate: MJS {JOB}", {JOB: None if log is None else log.format(tip=tip)})
    assert found and all(m.startswith("GAP: ") for m in found) and why in found[0], (case, found)


def test_two_revisions_in_one_log_is_a_gap(tree):
    base, tip = revs(tree)
    log = gatelog(tip, GREEN) + f"code-entry: rev={base}\n"
    found = h13(tree, f"- Tip gate: MJS {JOB}", {JOB: log})
    assert len(found) == 1 and "names 2 revisions" in found[0]


def test_a_fail_step_in_a_log_without_its_total_line_still_counts(tree):
    tip = revs(tree)[1]
    found = h13(tree, f"- Tip gate: MJS {JOB}", {JOB: gatelog(tip, RED, total=False)})
    assert any(m.startswith("GAP: ") for m in found) and any("FAILED" in m for m in found)


def test_no_tip_gate_cited_is_a_gap_when_the_report_has_a_range(tree):
    found = h13(tree, f"- make check: PASS (MJS {JOB})", {})
    assert len(found) == 1 and found[0].startswith("GAP: the report cites no tip gate job")
    assert h13(tree, f"- make check: PASS (MJS {JOB})", {}, field=False) == []


def test_cited_tip_gates_none_at_the_tip_is_a_gap(tree):
    found = h13(tree, f"- Tip gate: MJS {OLD}", {OLD: gatelog(revs(tree)[0], GREEN)})
    assert len(found) == 1 and "ran at the tip" in found[0]


def test_blocked_report_is_not_judged(tree):
    assert h13(tree, f"- Tip gate: MJS {JOB}", {JOB: gatelog(revs(tree)[1], RED)}, status="BLOCKED") == []


def test_a_line_inside_a_fence_cites_no_gate(tree):
    lines = rp.report_lines(report(tree, f"- Tip gate: MJS {JOB}"))
    in_fence = lambda i: lines[i - 1].startswith("- Tip gate")  # noqa: E731  (the caller's fence map says this line is fenced)
    found = [m for _r, _n, m in rp.tip_gate_fails(lines, tree, revs(tree)[1], in_fence, rp.STATUS_RE.match(lines[-1]),
                                                   fetch={JOB: gatelog(revs(tree)[1], RED)}.get)]
    assert len(found) == 1 and found[0].startswith("GAP: the report cites no tip gate job")


def test_h13_takes_no_ack_and_has_a_how_to_clear_line():
    assert "H13" in rp.NO_ACK_RULES and len(rp.HOW_TO_CLEAR["H13"].split()) >= 8


# ---- through lint_text and the mjs client (contract row (c): the client's exit status is collected) -----------------------------

@pytest.fixture
def fake_mjs(tmp_path, monkeypatch):
    logs = tmp_path / "logs"
    logs.mkdir()
    client = tmp_path / "fake_mjs.py"
    client.write_text("import sys, pathlib\n"
                      f"d = pathlib.Path({str(logs)!r})\n"
                      "if sys.argv[1:2] == ['logs'] and (d / (sys.argv[2] + '.log')).exists():\n"
                      "    sys.stdout.write((d / (sys.argv[2] + '.log')).read_text()); sys.exit(0)\n"
                      "sys.stdout.write('partial output of a failed client\\n'); sys.exit(3)\n")
    monkeypatch.setenv("CHECKSUMMARY_MJS", f"{sys.executable} {client}")
    return logs


def run_lint(tree, body, pre_review):
    text = report(tree, body)
    rep = tree / ".team" / "m7-x-r1-report.md"
    rep.write_text(text)
    return [(r, m) for r, _n, m in rp.lint_text(text, "# Task m7-x (attempt r1)\n\n## Do\n1. Fix `tools/x.py`.\n", tree,
                                                 report_path=str(rep), pre_review=pre_review) if r == "H13"]


def test_pre_review_reads_the_gate_log_through_the_mjs_client(tree, fake_mjs):
    (fake_mjs / f"{JOB}.log").write_text(gatelog(revs(tree)[1], RED))
    found = run_lint(tree, f"- Tip gate: MJS {JOB}: 2/3 passed", pre_review=True)
    assert len(found) == 1 and "make mergetests-range" in found[0][1]
    assert run_lint(tree, f"- Tip gate: MJS {JOB}: 2/3 passed", pre_review=False) == []


def test_a_failing_mjs_client_is_a_gap_not_its_partial_output(tree, fake_mjs):
    found = run_lint(tree, f"- Tip gate: MJS {JOB}: 3/3 passed", pre_review=True)
    assert len(found) == 1 and found[0][1].startswith(f"GAP: tip gate job {JOB}: `mjs logs` gave no log")


def test_a_green_gate_through_the_client_is_clean(tree, fake_mjs):
    (fake_mjs / f"{JOB}.log").write_text(gatelog(revs(tree)[1], GREEN))
    assert run_lint(tree, f"- Tip gate: MJS {JOB}: 3/3 passed", pre_review=True) == []
