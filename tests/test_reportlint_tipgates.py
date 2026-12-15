"""tools/reportlint.py [H7]-[H10] (m7-retrotool22 r1): retro 2026-12-06 #1 (a range touching config/ or tests/ needs a
`make mergetests-range` run at the tip, docs/lane-rules.md [C7]) and #2 (a range touching make-check inputs needs a `make check`
of the tip, not of an earlier SHA), retro 2026-12-05 #2 (b) (c) (a gap note on a make-check row, a piped `make check` without
`pipefail`; no ack accepted) and #3 (a check run "in the pane", "locally" or "direct" with no `MJS GAP` line). Each rule has a
finding case, a clean case and its exemption, in a temp git tree."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import reportlint as rp  # noqa: E402

H = ("H7", "H8", "H9", "H10")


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


def commit(tree, path, text="x\n"):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    git(tree, "add", path)
    git(tree, "commit", "-qm", f"[tools] {path}")
    return git(tree, "rev-parse", "HEAD")


def record(tree, check, rev, exit=0, line=None, name=None, extra=""):
    """A retained run under tools/checksummary.py's record header, as `checksummary run` writes it."""
    line = line or {"make check": "make check: all 12 files byte-identical",
                    "make mergetests-range": "mergetests: 5 test files passed"}.get(check, f"{check}: 0 findings")
    name = name or f"m7-x-r1-{check.replace(' ', '-')}-{rev[:7]}.txt"
    (tree / ".team" / name).write_text(f"# checksummary: record v1\n# check: {check}\n# label: \n# command: {check}\n"
                                       f"# rev: {rev}\n# range: \n# lane refs: \n# dirty: 0\n# exit: {exit}\n{extra}# ---\n{line}\n")


def lint(tree, base, tip, body=""):
    text = f"# m7-x r1 report\nReview range: `{base}..{tip}`\n## Checks\n{body}\nTested: {tip}\nSTATUS: DONE\n"
    p = tree / ".team" / "m7-x-r1-report.md"
    p.write_text(text)
    return [(r, n, m) for r, n, m in rp.lint_text(text, None, tree, report_path=str(p)) if r in H]


def rules(found):
    return sorted(r for r, _n, _m in found)


# --- [H7] retro 2026-12-06 #1 ------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("path", ["tests/test_x.py", "config/a.yaml"])
def test_h7_range_touching_tests_or_config_needs_mergetests_at_tip(tree, path):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, path)
    found = lint(tree, base, tip)
    assert "H7" in rules(found) and path in next(m for r, _n, m in found if r == "H7")


def test_h7_retained_mergetests_at_tip_is_clean(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "tests/test_x.py")
    record(tree, "make mergetests-range", tip)
    assert "H7" not in rules(lint(tree, base, tip))


def test_h7_single_pytest_never_stands_in(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "tests/test_x.py")
    record(tree, "pytest test_x", tip, line="===== 3 passed in 0.1s =====")
    assert "H7" in rules(lint(tree, base, tip, "- pytest tests/test_x.py: 3 passed\n"))


def test_h7_mergetests_of_an_earlier_sha_or_failed_is_a_finding(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = commit(tree, "tests/test_x.py")
    tip = commit(tree, "tests/test_y.py")
    record(tree, "make mergetests-range", first)
    found = lint(tree, base, tip)
    assert "H7" in rules(found) and first[:10] in next(m for r, _n, m in found if r == "H7")
    # a failed-closed run (no memory cap) is no run of the tip
    record(tree, "make mergetests-range", tip, exit=2, line="mergetests: SETUP FAILED: no memory cap could be set")
    assert "H7" in rules(lint(tree, base, tip))


def test_h7_failing_run_of_the_tip_counts_as_run(tree):
    """A finished run with failures is a run: whether its failures are carried from BASE is [X2]'s check, not [H7]'s."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "tests/test_x.py")
    record(tree, "make mergetests-range", tip, exit=1, line="tests/test_x.py::test_a")
    assert "H7" not in rules(lint(tree, base, tip))
    line = f"- make mergetests-range at {tip[:10]}: 2 failed, 40 passed (carried, see X2)\n"
    (tree / ".team" / f"m7-x-r1-make-mergetests-range-{tip[:7]}.txt").unlink()
    assert "H7" not in rules(lint(tree, base, tip, line))


def test_h7_not_run_mergetests_with_a_pytest_count_is_a_finding(tree):
    """m7-retrotool22 r1 review P2 #2 (the reviewer's MJS probe row): a mergetests clause that says it did not run, beside a
    pytest count on the same line, is no mergetests evidence."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "tests/test_x.py")
    for line in (f"- make mergetests-range at {tip}: not run; pytest tests/test_x.py: 3 passed\n",
                 f"- make mergetests-range at {tip[:10]}: skipped (MJS GAP), pytest tests/test_x.py: 3 passed\n",
                 f"- mergetests at {tip[:10]} and pytest tests/test_x.py: 3 passed\n",
                 f"- no make mergetests-range at {tip[:10]}: 40 passed in the earlier round\n"):
        assert "H7" in rules(lint(tree, base, tip, line)), line


def test_h7_report_line_bound_to_mergetests_counts(tree):
    """The controls: a mergetests clause with its own result counts, failing or passing, with pytest's skipped count, and
    beside another check's clause on the same line."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "tests/test_x.py")
    for line in (f"- make mergetests-range at {tip[:10]}: 2 failed, 40 passed (carried, see X2)\n",
                 f"- `make mergetests-range BASE={base[:10]}` at {tip[:10]}: 40 passed, 3 skipped\n",
                 f"- pytest tests/test_x.py: 3 passed; make mergetests-range at {tip[:10]}: PASS\n"):
        assert "H7" not in rules(lint(tree, base, tip, line)), line


def test_h7_failing_mjs_job_record_counts_as_run(tree):
    """Dry run (f191watch1): MJS marks a job that exits 1 `failed`, so checksummary fails its record closed; for [H7] it is still
    a finished run of the tip (its failures are [X2]'s). A job with no exit code is none."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "config/a.yaml")
    record(tree, "make mergetests-range", tip, exit=1, line="mergetests: 1 failed",
           extra="# mjs job: 261207-000000-aaaaaa\n# mjs state: failed\n")
    assert "H7" not in rules(lint(tree, base, tip))
    record(tree, "make mergetests-range", tip, exit="", line="(no result)",
           extra="# mjs job: 261207-000000-aaaaaa\n# mjs state: lost\n")
    assert "H7" in rules(lint(tree, base, tip))


def test_h7_h8_document_only_range_is_exempt(tree):
    base = git(tree, "rev-parse", "HEAD")
    commit(tree, "docs/notes.md")
    tip = commit(tree, "tools/helper.py")
    assert lint(tree, base, tip) == []


# --- [H8] retro 2026-12-06 #2 ------------------------------------------------------------------------------------------------

def test_h8_code_range_without_tip_make_check(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "src/a.c")
    assert rules(lint(tree, base, tip)) == ["H8"]


def test_h8_make_check_of_an_earlier_sha_is_a_finding(tree):
    """The censusjob2fix1 / decompsync1 case: the cited job ran at an earlier commit than the tip handed in."""
    base = git(tree, "rev-parse", "HEAD")
    first = commit(tree, "src/a.c")
    tip = commit(tree, "include/a.h")
    record(tree, "make check", first)
    found = lint(tree, base, tip, f"- make check: exit 0 at {first[:10]} (MJS job j1)\n")
    assert rules(found) == ["H8"] and first[:10] in found[0][2] and tip[:10] in found[0][2]


def test_h8_make_check_at_tip_is_clean(tree):
    base = git(tree, "rev-parse", "HEAD")
    commit(tree, "src/a.c")
    tip = commit(tree, "docs/claims.md")
    record(tree, "make check", tip)
    assert lint(tree, base, tip) == []


def test_h8_claims_only_tip_after_the_checked_commit_is_a_finding(tree):
    """Orchestrator ruling 2026-12-07 03:3x (STRICT; m7-retrotool22 r1 review P2 #1): the claim release after the last checked
    code commit is no exception: RETRO-Q1 exempts the documents-only commit, never the tip, so the tip needs its own `make
    check` (its SHA or a commit with its tree)."""
    base = git(tree, "rev-parse", "HEAD")
    code = commit(tree, "src/a.c")
    record(tree, "make check", code)
    tip = commit(tree, "docs/claims.md")
    found = lint(tree, base, tip)
    assert rules(found) == ["H8"] and code[:10] in found[0][2] and tip[:10] in found[0][2]
    record(tree, "make check", tip)
    assert lint(tree, base, tip) == []


def test_h7_claims_only_tip_after_the_mergetests_run_is_a_finding(tree):
    """The same strict tip for [H7]: a mergetests run of the commit before the claim release is no run of the tip."""
    base = git(tree, "rev-parse", "HEAD")
    code = commit(tree, "tests/test_x.py")
    record(tree, "make mergetests-range", code)
    tip = commit(tree, "docs/claims.md")
    assert "H7" in rules(lint(tree, base, tip))


def test_h8_a_commit_with_the_tips_tree_counts(tree):
    """A revert pair leaves the tip's tree: a run of a commit with the same tree is a run of the tip."""
    base = git(tree, "rev-parse", "HEAD")
    code = commit(tree, "src/a.c")
    record(tree, "make check", code)
    commit(tree, "docs/claims.md", "y\n")
    git(tree, "rm", "-q", "docs/claims.md")
    git(tree, "commit", "-qm", "drop")
    tip = git(tree, "rev-parse", "HEAD")
    assert lint(tree, base, tip) == []


def test_h8_judges_the_report_tip_not_a_moved_head(tree):
    """Dry run (subrec16): HEAD moved past the report's tip (later tasks); the tip run of the review range's tip counts."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "src/a.c")
    record(tree, "make check", tip)
    commit(tree, "src/b.c")
    assert "H8" not in rules(lint(tree, base, tip))


def test_h8_report_line_at_tip_is_accepted_as_for_h1(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "src/a.c")
    assert lint(tree, base, tip, f"- make check at {tip[:10]}: exit 0, byte-identical\n") == []


def test_h8_failed_tip_run_is_no_pass(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "src/a.c")
    record(tree, "make check", tip, exit=2, line="make: *** [check] Error 1")
    assert "H8" in rules(lint(tree, base, tip))


# --- [H9] retro 2026-12-05 #2 (b) (c) ----------------------------------------------------------------------------------------

@pytest.mark.parametrize("line", [
    "- make check: Gap: no per-commit job for the two st00 commits\n",
    "- make check per commit: green, no per-commit job for c2\n",
    "- make check: `make check 2>&1 | tail -3` exit 0\n",
])
def test_h9_gap_note_or_unpiped_make_check_is_a_finding(tree, line):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert rules(lint(tree, base, tip, line)) == ["H9"]


@pytest.mark.parametrize("line", [
    "- make check: `bash -o pipefail -ec 'make check | tail -3'` exit 0\n",
    "- make check: `make check || exit 1` exit 0\n",
    "- MJS GAP: make check: the image lacks cpp-12\n",
    "- make hygiene: Gap: none\n",
])
def test_h9_pipefail_or_no_gap_is_clean(tree, line):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert lint(tree, base, tip, line) == []


def test_h9_fenced_script_reads_as_one(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    piped = "```\nmake check 2>&1 | tail -5\n```\n"
    assert rules(lint(tree, base, tip, piped)) == ["H9"]
    assert lint(tree, base, tip, "```\nset -o pipefail\nmake check 2>&1 | tail -5\n```\n") == []


@pytest.mark.parametrize("body", [
    "```\nmake check 2>&1 | tail -5\nset -o pipefail\n```\n",                         # late: set after the pipeline
    "- make check: `set +o pipefail; make check | tail -5` exit 0\n",                   # disabled
    "- make check: `set -o pipefail; set +o pipefail; make check | tail -5` exit 0\n",  # enabled, then cleared
    "```\nset -euo pipefail\nset +o pipefail\nmake check | tail -5\n```\n",
    "- make check: `make check | tail -5; echo ${PIPESTATUS[0]}` exit 0\n",            # read, not passed on
    "- make check: `make check | tail -5; exit ${PIPESTATUS[1]}` exit 0\n",            # the tail's status
    "- make check: `make check | tail -5 # pipefail` exit 0\n",                        # the word alone
])
def test_h9_late_or_disabled_pipefail_is_a_finding(tree, body):
    """m7-retrotool22 r1 review P2 #3 (the reviewer's MJS probes): pipefail must be set before the pipeline and not cleared
    again; a PIPESTATUS read counts only when it passes the check's status on."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert rules(lint(tree, base, tip, body)) == ["H9"]


@pytest.mark.parametrize("body", [
    "- make check: `bash -eo pipefail -c 'make check | tail -3'` exit 0\n",
    "- make check: `set -euo pipefail; make check 2>&1 | tail -3` exit 0\n",
    "- make check: `set +o pipefail; set -o pipefail; make check | tail -3` exit 0\n",
    "- make check: `make check 2>&1 | tail -3; exit ${PIPESTATUS[0]}` exit 0\n",
    "```\nset -o pipefail\nmake check 2>&1 | tail -5\nset +o pipefail\n```\n",
])
def test_h9_pipefail_before_the_pipeline_is_clean(tree, body):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert lint(tree, base, tip, body) == []


@pytest.mark.parametrize("body", [
    "- make check: `make check | tail -5; (( PIPESTATUS[0] != 0 ))` exit 0\n",          # succeeds when the check failed
    "- make check: `make check | tail -5; [ \"${PIPESTATUS[0]}\" -ne 0 ]` exit 0\n",
    "- make check: `make check | tail -5; ! (( PIPESTATUS[0] == 0 ))` exit 0\n",        # negated
    "- make check: `make check | tail -5; (( PIPESTATUS[0] == 0 )) || true` exit 0\n",  # rescued
    "- make check: `make check | tail -5; [[ ${PIPESTATUS[0]} != 0 ]]` exit 0\n",
])
def test_h9_inverted_pipestatus_is_a_finding(tree, body):
    """m7-retrotool22fix1 r1 review P2 #1 (reviewer MJS probe 261207-072636-80663d): a PIPESTATUS form that succeeds when the
    check failed is no evidence."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert rules(lint(tree, base, tip, body)) == ["H9"]


@pytest.mark.parametrize("body", [
    "- make check: `make check | tail -5; exit ${PIPESTATUS[0]}` exit 0\n",             # the probe's direct-exit control
    "- make check: `make check | tail -5; (( PIPESTATUS[0] == 0 ))` exit 0\n",
    "- make check: `make check | tail -5; [ \"${PIPESTATUS[0]}\" -eq 0 ]` exit 0\n",
    "- make check: `bash -c 'make check | tail -5; exit ${PIPESTATUS[0]}'` exit 0\n",
])
def test_h9_propagating_pipestatus_is_clean(tree, body):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert lint(tree, base, tip, body) == []


@pytest.mark.parametrize("body", [
    "- make check: `bash -o pipefail -c true; make check | tail -5` exit 0\n",          # the probe's row
    "- make check: `bash -c 'set -o pipefail; true'; make check | tail -5` exit 0\n",   # the child's set stays there
    "- make check: `set -o pipefail; bash -c 'make check | tail -5'` exit 0\n",         # the parent's set is not the child's
    "- make check: `bash -o pipefail -c \"make check\" | tail -5` exit 0\n",            # the pipe is the parent's
    "```\nbash -eo pipefail -c 'echo hi'\nmake check | tail -5\n```\n",
])
def test_h9_child_shell_pipefail_stays_in_the_child(tree, body):
    """m7-retrotool22fix1 r1 review P3 #2 (reviewer MJS probe 261207-072636-80663d): a child shell's option does not reach a
    later pipeline of the parent shell, nor a parent's `set` a `bash -c` script."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert rules(lint(tree, base, tip, body)) == ["H9"]


@pytest.mark.parametrize("body", [
    "- make check: `set -o pipefail; make check | tail -5` exit 0\n",                  # the probe's control
    "- make check: `bash -o pipefail -ec \"make check | tail -5\"` exit 0\n",
    "- make check: `tools/mjs/run.py REV -- bash -ec 'set -o pipefail; make check | tail -5'` exit 0\n",
    "```\n# don't pipe without it\nset -o pipefail\nmake check | tail -5\n```\n",     # an apostrophe in a comment
])
def test_h9_pipefail_in_the_same_shell_is_clean(tree, body):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert lint(tree, base, tip, body) == []


def test_h8_h9_accept_no_ack(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "src/a.c")
    found = lint(tree, base, tip)
    report = "- reportlint ack [H8] \"no passing\": the orchestrator tests the tip anyway\n"
    left, done, _bad, notes = rp.account(found, report)
    assert left == found and done == 0 and any("accepts no ack" in t for _n, t in notes)


# --- [H10] retro 2026-12-05 #3 -----------------------------------------------------------------------------------------------

@pytest.mark.parametrize("line", [
    "- branchclash: no conflict (run in the pane: needs local refs)\n",
    "- `tools/formlint.py --range BASE..TIP`: 0 findings, run locally\n",
    "- namepreflight: 0 findings (ran direct on the host)\n",   # was reportlint: a pane exception since SESSLOG-Q1
    "- pytest: 3 passed (run locally)\n",                         # m7-retrotool22 r1 review P2 #4 (the reviewer's probe)
    "- `pytest -q -k h9`: 12 passed, run in the pane\n",
    "- make pc-test-quick: 812 passed (ran locally)\n",
    "- pc-san-test: PASS, run directly on the host\n",
])
def test_h10_check_run_in_the_pane_without_mjs_gap(tree, line):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert rules(lint(tree, base, tip, line)) == ["H10"]


def test_h10_mjs_gap_line_covers_the_check(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    body = ("- branchclash: no conflict (run in the pane: needs local refs)\n"
            "- MJS GAP: branchclash: a job has no lane refs; MJS would need a pinned-refs snapshot\n")
    assert lint(tree, base, tip, body) == []


def test_h10_mjs_gap_line_covers_a_bare_pytest_row(tree):
    """The control of the reviewer's probe: an `MJS GAP` line naming pytest covers `- pytest: 3 passed (run locally)`; one
    naming another check does not."""
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    row = "- pytest: 3 passed (run locally)\n"
    assert lint(tree, base, tip, row + "- MJS GAP: pytest: the job image lacks the fixture's tool\n") == []
    assert rules(lint(tree, base, tip, row + "- MJS GAP: branchclash: no lane refs in a job\n")) == ["H10"]


@pytest.mark.parametrize("line", [
    "- make check: green in MJS, never locally (MJS job j1)\n",
    "- pytest: 3 passed in MJS, never locally (MJS job j2)\n",
    "- pytest: `pytest -q` via the MJS client, collected locally with `--collect-only`\n",
    "- formlint: 0 findings (the direct casts kept)\n",
    "- the walkthrough was read locally, no check named here\n",
    "| every check through MJS | nothing computed in the pane | `commitgate.py --collect-only` (MJS client calls) | PASS |\n",
    "- reportlint: the exact pre-review command, run last: exit 0 (see the reply in the pane)\n",
    "- commitgate: `tools/commitgate.py --range B..T --task x --collect-only` in the pane\n",
    "- git diff --check 9427c6b1b3 HEAD: also run as git in the pane, empty.\n",
])
def test_h10_negated_or_no_check_is_clean(tree, line):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    assert lint(tree, base, tip, line) == []


@pytest.mark.parametrize("cmd", [
    "make hygiene", "make mergetests-range BASE=abc", "make pc-check", "git diff --check",
    ".venv/bin/python -m pytest -q", "tools/formlint.py --range a..b", "devicelint", "tools/subreclint.py",
    "tools/mjs/run.py REV -- bash -ec 'make hygiene | tail'",
])
def test_pipefail_evidence(tree, cmd):
    base = git(tree, "rev-parse", "HEAD")
    tip = commit(tree, "docs/notes.md")
    pipeline = cmd if "|" in cmd else cmd + " | tail"
    safe = pipeline.replace("make hygiene", "set -o pipefail; make hygiene") if "|" in cmd else "set -o pipefail; " + pipeline
    for wrapper in ("`{}`", "```sh\n{}\n```"):
        assert rules(lint(tree, base, tip, wrapper.format(pipeline))) == ["H9"]
        assert lint(tree, base, tip, wrapper.format(safe)) == []


def test_pipefail_check_boundaries():
    assert not rp._unsafe_pipes("make hygiene && echo ok | tail")
    assert not rp._unsafe_pipes("pytest -k 'a|b'")
    assert rp._unsafe_pipes("pytest -k 'a|b' | tail")
    assert rp._unsafe_pipes("make hygiene | tail")[0][1] == "make hygiene"
    assert not rp._unsafe_pipes("make hygiene | tail; exit ${PIPESTATUS[0]}")
