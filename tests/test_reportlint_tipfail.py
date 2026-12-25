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
    git(t, "init", "-q", "-b", "main")
    (t / ".gitignore").write_text(".team/\n")
    (t / "a.txt").write_text("one\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "base")
    (t / "src").mkdir()
    (t / "src" / "x.c").write_text("int x = 1;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[main] m7-x r1: change")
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


# ---- [H13] golden rule 3 docs-only exemption (m7-h13docs20a) ----------------------------------------------------------------------

# Real ranges of this repository (ROOT):
REAL_CLAIMS_ONLY = ("7058d34e89", "44fcf51878")       # only docs/claims.md
REAL_ONE_TOOLS = ("c77eec0469", "4e70c7a2b9")         # one covered tools/ file (tools/maspsx-patches/0003-hilo-load-nop.patch)
REAL_RENAME_COVERED = ("b789fb88b4", "98977df511")    # rename non-covered -> covered (tools/q_templates/ -> config/servbot-templates/)
REAL_MERGE_CODE = ("8783382e11", "a3604c26a3")        # merge commit bringing code in (Makefile, src/pc/...)
REAL_REVERTED_CODE = ("13f57229f1", "911400e8b4")     # Makefile changed then reverted (net diff empty)


def _h13_with_infos(tree, text, tip, logs=None, times=None):
    lines = rp.report_lines(text)
    st = rp.STATUS_RE.match(lines[-1])
    infos = []
    found = rp.tip_gate_fails(lines, tree, tip, lambda _i: False, st,
                              fetch=(logs or {}).get, submitted=(TIMES if times is None else times).get, infos=infos)
    return [m for _r, _n, m in found], infos


def test_real_repo_claims_only_range_passes_without_gate_and_notes_rule(tmp_path, capsys):
    """Real claims-only range in ROOT passes [H13] without a tip gate (and even with a failed tip gate cited), emitting a
    [H13-info] note naming CLAUDE.md golden rule 3; tested both via tip_gate_fails and through the real CLI --pre-review entry."""
    base = git(ROOT, "rev-parse", REAL_CLAIMS_ONLY[0])
    tip = git(ROOT, "rev-parse", REAL_CLAIMS_ONLY[1])
    state, detail = rp.h13_docs_only_range(ROOT, f"{base}..{tip}", tip)
    assert state == "exempt" and "golden rule 3" in detail and "RETRO-Q1" in detail

    # 1. No tip gate cited -> clean + [H13-info] note
    text = (f"Worktree: {ROOT}, branch lane4, tip {tip}\n# m7-docs r1 report\n"
            f"Review range: `{base}..{tip}`\n## Checks\n- reportlint: 0 findings\nTested: {tip}\nSTATUS: DONE\n")
    found, infos = _h13_with_infos(ROOT, text, tip)
    assert found == []
    assert any("[H13-info]" in m and "golden rule 3" in m for m in infos), infos

    # 2. Failed tip gate cited on a docs-only range -> still exempt (golden rule 3 needs no gate)
    text_red = text.replace("- reportlint:", f"- Tip gate: MJS {JOB}: 2/3 passed\n- reportlint:")
    found_red, infos_red = _h13_with_infos(ROOT, text_red, tip, logs={JOB: gatelog(tip, RED)})
    assert found_red == []
    assert any("[H13-info]" in m and "golden rule 3" in m for m in infos_red), infos_red

    # 3. Real CLI caller (`tools/reportlint.py REPORT --brief BRIEF --tree ROOT --rev TIP --pre-review`, Servbot pre_review)
    rep = tmp_path / "m7-docs-r1-report.md"
    brief = tmp_path / "m7-docs-r1-task.md"
    brief.write_text("# Task m7-docs (attempt r1)\n")
    rep.write_text(text)
    rc = rp.main([str(rep), "--brief", str(brief), "--tree", str(ROOT), "--rev", tip, "--pre-review"])
    out = capsys.readouterr().out
    assert rc == 0, out
    assert "[H13-info]" in out and "golden rule 3" in out and "[H13]" not in out.replace("[H13-info]", ""), out


@pytest.mark.parametrize("label,pair", [
    ("one_covered_tools", REAL_ONE_TOOLS),
    ("rename_to_covered", REAL_RENAME_COVERED),
    ("merge_bringing_code", REAL_MERGE_CODE),
    ("reverted_code", REAL_REVERTED_CODE),
])
def test_real_repo_covered_ranges_require_tip_gate(label, pair):
    """Real ranges of ROOT touching any reportaudit.covered() path (a single covered tools/ file, a rename into covered, a
    merge bringing code in, or a code change reverted later in the range) still require a tip gate."""
    base = git(ROOT, "rev-parse", pair[0])
    tip = git(ROOT, "rev-parse", pair[1])
    state, detail = rp.h13_docs_only_range(ROOT, f"{base}..{tip}", tip)
    assert state == "covered" and rp.reportaudit.covered(detail), (label, state, detail)

    text = (f"Worktree: {ROOT}, branch lane4, tip {tip}\n# m7-cov r1 report\n"
            f"Review range: `{base}..{tip}`\n## Checks\n- reportlint: 0 findings\nTested: {tip}\nSTATUS: DONE\n")
    found, infos = _h13_with_infos(ROOT, text, tip)
    assert len(found) == 1 and found[0].startswith("GAP: the report cites no tip gate job"), (label, found)
    assert not any("[H13-info]" in m for m in infos), (label, infos)


def _init_repo(tmp_path, name="repo"):
    t = tmp_path / name
    t.mkdir()
    git(t, "init", "-q", "-b", "main")
    (t / ".gitignore").write_text(".team/\n")
    (t / "docs").mkdir()
    (t / "docs" / "note.md").write_text("hello\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "base")
    return t


def test_file_moved_docs_to_covered_tools_and_back_and_docs_to_docs(tmp_path):
    """Moving a file from docs/ to a covered tools/ path (tools/disc/) or out of it requires a tip gate; moving docs/ -> docs/
    stays exempt."""
    t = _init_repo(tmp_path, "move")
    base = git(t, "rev-parse", "HEAD")
    # docs/ -> docs/ (exempt)
    git(t, "mv", "docs/note.md", "docs/other.md")
    git(t, "commit", "-qm", "[docs] rename doc")
    doc_tip = git(t, "rev-parse", "HEAD")
    assert rp.h13_docs_only_range(t, f"{base}..{doc_tip}", doc_tip)[0] == "exempt"

    # docs/ -> tools/disc/ (covered by reportaudit.covered())
    (t / "tools" / "disc").mkdir(parents=True)
    git(t, "mv", "docs/other.md", "tools/disc/note.py")
    git(t, "commit", "-qm", "[tools] move doc into tools/disc")
    cov_tip = git(t, "rev-parse", "HEAD")
    state, detail = rp.h13_docs_only_range(t, f"{doc_tip}..{cov_tip}", cov_tip)
    assert state == "covered" and detail == "tools/disc/note.py"

    # tools/disc/ -> docs/ (old path was covered -> still covered!)
    git(t, "mv", "tools/disc/note.py", "docs/back.md")
    git(t, "commit", "-qm", "[docs] move back out of tools/disc")
    back_tip = git(t, "rev-parse", "HEAD")
    state2, detail2 = rp.h13_docs_only_range(t, f"{cov_tip}..{back_tip}", back_tip)
    assert state2 == "covered" and detail2 == "tools/disc/note.py"


def test_merges_ours_evil_and_docs_only(tmp_path):
    """A docs-only merge is exempt; a `-s ours` merge whose side branch touched covered code and an evil merge that edits a
    covered file during conflict resolution both require a tip gate."""
    t = _init_repo(tmp_path, "merges")
    base = git(t, "rev-parse", "HEAD")

    # Docs-only branch merged in -> exempt
    git(t, "checkout", "-qb", "docs-side")
    (t / "docs" / "side.md").write_text("side\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] side doc")
    git(t, "checkout", "-q", "main")
    (t / "docs" / "main.md").write_text("main\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] main doc")
    git(t, "merge", "--no-ff", "-m", "merge docs", "docs-side")
    docs_merge = git(t, "rev-parse", "HEAD")
    assert rp.h13_docs_only_range(t, f"{base}..{docs_merge}", docs_merge)[0] == "exempt"

    # Side branch touches src/a.c, merged with `-s ours` -> rev-list still sees side commit -> covered!
    git(t, "checkout", "-qb", "code-side", docs_merge)
    (t / "src").mkdir()
    (t / "src" / "a.c").write_text("int a = 1;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[main] add a.c")
    git(t, "checkout", "-q", "-")
    git(t, "merge", "--no-ff", "-s", "ours", "-m", "merge ours", "code-side")
    ours_merge = git(t, "rev-parse", "HEAD")
    state, detail = rp.h13_docs_only_range(t, f"{docs_merge}..{ours_merge}", ours_merge)
    assert state == "covered" and detail == "src/a.c"

    # Evil merge: side branch only touches docs, merge itself modifies src/evil.c -> diff-tree -m --first-parent catches it
    git(t, "checkout", "-qb", "evil-side", ours_merge)
    (t / "docs" / "e.md").write_text("e\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] e")
    git(t, "checkout", "-q", "-")
    git(t, "merge", "--no-ff", "--no-commit", "evil-side")
    (t / "src").mkdir(exist_ok=True)
    (t / "src" / "evil.c").write_text("int evil = 1;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "evil merge")
    evil_merge = git(t, "rev-parse", "HEAD")
    state_e, detail_e = rp.h13_docs_only_range(t, f"{ours_merge}..{evil_merge}", evil_merge)
    assert state_e == "covered" and detail_e == "src/evil.c"

    # Reverse `-s ours` merge: a docs-only branch merges a BASE that had src/evil.c with `-s ours`, dropping src/evil.c.
    # `rev-list BASE..M` holds only the docs-only branch + M (whose diff vs P1 is empty), so the net `git diff BASE M` catches it.
    git(t, "checkout", "-qb", "drop-base", base)
    (t / "docs" / "drop.md").write_text("drop\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] side without evil.c")
    git(t, "merge", "--no-ff", "-s", "ours", "-m", "merge ours dropping base code", evil_merge)
    drop_merge = git(t, "rev-parse", "HEAD")
    state_d, detail_d = rp.h13_docs_only_range(t, f"{evil_merge}..{drop_merge}", drop_merge)
    assert state_d == "covered" and detail_d == "src/evil.c"


def test_non_ascii_covered_filename_is_not_masked_by_git_quoting(tmp_path):
    """git diff-tree -z avoids C-quoting non-ASCII paths (which would start with '\"' and fool path.startswith('src/'))."""
    t = _init_repo(tmp_path, "nonascii")
    base = git(t, "rev-parse", "HEAD")
    (t / "src").mkdir()
    (t / "src" / "caf\u00e9 file.c").write_text("int c = 1;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[main] non-ascii path")
    tip = git(t, "rev-parse", "HEAD")
    state, detail = rp.h13_docs_only_range(t, f"{base}..{tip}", tip)
    assert state == "covered" and detail == "src/caf\u00e9 file.c"


# ---- Contract matrix tests (a)-(f) ------------------------------------------------------------------------------------------------

def test_contract_a_identity_each_input_controls_exemption(tmp_path):
    """Contract (a) Identity: changing tree, BASE, TIP or tested tip individually changes the decision (no cross-reuse)."""
    t = _init_repo(tmp_path, "id")
    b0 = git(t, "rev-parse", "HEAD")
    (t / "src").mkdir()
    (t / "src" / "c.c").write_text("int c;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "code")
    b1 = git(t, "rev-parse", "HEAD")
    (t / "docs" / "d.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "doc")
    b2 = git(t, "rev-parse", "HEAD")

    assert rp.h13_docs_only_range(t, f"{b1}..{b2}", b2)[0] == "exempt"
    assert rp.h13_docs_only_range(t, f"{b0}..{b2}", b2)[0] == "covered"      # BASE changed
    assert rp.h13_docs_only_range(t, f"{b0}..{b1}", b1)[0] == "covered"      # TIP changed
    assert rp.h13_docs_only_range(t, f"{b1}..{b2}", b1)[0] == "unreadable"   # tested tip mismatch
    assert rp.h13_docs_only_range(tmp_path / "other", f"{b1}..{b2}", b2)[0] == "unreadable"  # tree changed


@pytest.mark.parametrize("case,tok_fn,tip_override,tree_override", [
    ("no_tree", lambda b, h: f"{b}..{h}", None, None),
    ("missing_base", lambda b, h: f"0000000000000000000000000000000000000000..{h}", None, "real"),
    ("missing_tip", lambda b, h: f"{b}..0000000000000000000000000000000000000000", None, "real"),
    ("reversed_range", lambda b, h: f"{h}..{b}", None, "real"),
    ("zero_commits", lambda b, h: f"{h}..{h}", None, "real"),
    ("tested_tip_mismatch", lambda b, h: f"{b}..{h}", "HEAD~1", "real"),
])
def test_contract_b_fail_closed_unreadable_ranges_stay_findings(tmp_path, case, tok_fn, tip_override, tree_override):
    """Contract (b) Fail closed: unreadable, missing, reversed, empty or mismatched ranges never pass [H13]."""
    t = _init_repo(tmp_path, case)
    base = git(t, "rev-parse", "HEAD")
    (t / "docs" / "d.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] doc")
    tip = git(t, "rev-parse", "HEAD")
    use_tree = None if tree_override is None else t
    tok = tok_fn(base, tip)
    use_tip = tip_override or tip
    assert rp.h13_docs_only_range(use_tree, tok, use_tip)[0] == "unreadable", case

    text = f"Worktree: {t}, branch lane4, tip {tip}\n# m7-x r1 report\nReview range: `{tok}`\nTested: {use_tip}\nSTATUS: DONE\n"
    found, _infos = _h13_with_infos(use_tree, text, use_tip)
    assert len(found) == 1 and found[0].startswith("GAP:"), (case, found)


def test_contract_b_invalid_range_field_missing_endpoint_stays_finding(tmp_path):
    """Contract (b) + brief #2: a `Review range:` field missing BASE or TIP (`..TIP`, `BASE..`, empty) stays an [H13] GAP."""
    t = _init_repo(tmp_path, "invalidfield")
    tip = git(t, "rev-parse", "HEAD")
    for bad in (f"..{tip}", f"{tip}..", ""):
        text = f"Worktree: {t}, branch lane4, tip {tip}\n# m7-x r1 report\nReview range: `{bad}`\nTested: {tip}\nSTATUS: DONE\n"
        found, _infos = _h13_with_infos(t, text, tip)
        assert len(found) == 1 and "cannot be read" in found[0], (bad, found)


@pytest.mark.parametrize("fail_cmd", ["rev-parse-base", "rev-parse-tip", "rev-parse-tested", "merge-base", "rev-list", "diff-tree", "diff"])
def test_contract_c_every_git_child_nonzero_fails_closed(tmp_path, monkeypatch, fail_cmd):
    """Contract (c) Exit status: making each git child exit non-zero individually fails closed as unreadable / GAP."""
    t = _init_repo(tmp_path, fail_cmd)
    base = git(t, "rev-parse", "HEAD")
    (t / "docs" / "d.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] doc")
    tip = git(t, "rev-parse", "HEAD")

    real_git = rp._h13_git
    calls = {"rev-parse": 0}

    def failing_git(tree_arg, args, stdin=None):
        cmd = args[0]
        if cmd == "rev-parse":
            calls["rev-parse"] += 1
            if ((fail_cmd == "rev-parse-base" and calls["rev-parse"] == 1)
                    or (fail_cmd == "rev-parse-tip" and calls["rev-parse"] == 2)
                    or (fail_cmd == "rev-parse-tested" and calls["rev-parse"] == 3)):
                return 128, b"", "forced git failure"
        elif cmd == fail_cmd:
            return 128, b"", "forced git failure"
        return real_git(tree_arg, args, stdin=stdin)

    monkeypatch.setattr(rp, "_h13_git", failing_git)
    state, _detail = rp.h13_docs_only_range(t, f"{base}..{tip}", tip)
    assert state == "unreadable", fail_cmd

    calls["rev-parse"] = 0
    text = f"Worktree: {t}, branch lane4, tip {tip}\n# m7-x r1 report\nReview range: `{base}..{tip}`\nTested: {tip}\nSTATUS: DONE\n"
    found, _infos = _h13_with_infos(t, text, tip)
    assert len(found) == 1 and found[0].startswith("GAP:"), (fail_cmd, found)


def test_contract_d_oracle_uses_reportaudit_covered_not_report_prose(tmp_path, monkeypatch):
    """Contract (d) Oracle: [H13] decides from git + reportaudit.covered(), never from report prose or a private list."""
    t = _init_repo(tmp_path, "oracle")
    base = git(t, "rev-parse", "HEAD")
    (t / "docs" / "custom.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] custom")
    tip = git(t, "rev-parse", "HEAD")

    assert rp.h13_docs_only_range(t, f"{base}..{tip}", tip)[0] == "exempt"
    # If reportaudit.covered() accepts docs/custom.md, h13_docs_only_range must immediately require a gate.
    orig = rp.reportaudit.covered
    monkeypatch.setattr(rp.reportaudit, "covered", lambda p: p == "docs/custom.md" or orig(p))
    assert rp.h13_docs_only_range(t, f"{base}..{tip}", tip) == ("covered", "docs/custom.md")


@pytest.mark.parametrize("tok,want", [
    ("HEAD~1..HEAD", "exempt"),          # accepted: ref..ref
    ("HEAD~1...HEAD", "unreadable"),     # refused: three-dot syntax
    ("--all..HEAD", "unreadable"),       # refused: option-like BASE
    ("HEAD~1..--all", "unreadable"),     # refused: option-like TIP
    ("..HEAD", "unreadable"),            # refused: missing BASE
    ("HEAD~1..", "unreadable"),          # refused: missing TIP
    ("HEAD", "unreadable"),              # refused: bare ref
])
def test_contract_e_foreign_syntax_range_forms(tmp_path, tok, want):
    """Contract (e) Foreign syntax: accepted two-dot range forms vs refused git revision forms."""
    t = _init_repo(tmp_path, "syntax")
    (t / "docs" / "d.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] doc")
    tip = git(t, "rev-parse", "HEAD")
    state, _detail = rp.h13_docs_only_range(t, tok, tip)
    assert state == want, (tok, state)


def test_contract_f_closed_input_states(tmp_path):
    """Contract (f) Input states: h13_docs_only_range returns only members of H13_DOCS_ONLY_STATES."""
    assert rp.H13_DOCS_ONLY_STATES == frozenset({"exempt", "covered", "unreadable"})
    t = _init_repo(tmp_path, "states")
    base = git(t, "rev-parse", "HEAD")
    (t / "docs" / "d.md").write_text("doc\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[docs] doc")
    doc_tip = git(t, "rev-parse", "HEAD")
    (t / "src").mkdir()
    (t / "src" / "s.c").write_text("int s;\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "[main] src")
    code_tip = git(t, "rev-parse", "HEAD")

    assert rp.h13_docs_only_range(t, f"{base}..{doc_tip}", doc_tip)[0] == "exempt"
    assert rp.h13_docs_only_range(t, f"{doc_tip}..{code_tip}", code_tip)[0] == "covered"
    assert rp.h13_docs_only_range(t, f"{code_tip}..{base}", base)[0] == "unreadable"
