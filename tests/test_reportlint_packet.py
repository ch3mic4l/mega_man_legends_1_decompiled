"""Exercise review-packet preflight and structured retry evidence through reportlint."""

import json
import subprocess
import sys

import pytest

from test_reportlint import ROOT, git, tree  # noqa: F401


def lint(*args):
    result = subprocess.run(
        [sys.executable, str(ROOT / "tools/reportlint.py"), *map(str, args)],
        text=True, capture_output=True, check=False,
    )
    return result.returncode, result.stdout + result.stderr


def assert_result(result, code, message):
    assert result[0] == code, result[1]
    assert message in result[1]


@pytest.fixture
def packet(tree):
    brief = tree / "brief.md"
    brief.write_text("# Task m7-packet (attempt r1)\n")
    report = tree / ".team/m7-packet-r1-report.md"
    rev = git(tree, "rev-parse", "HEAD")
    report.write_text(f"# m7-packet r1\n\nTested: {rev}\nSTATUS: DONE\n")
    return brief, report, rev


def test_review_packet_pins_lint_to_the_ancestor(tree, packet):
    brief, report, rev = packet
    base = git(tree, "rev-parse", "HEAD^")
    report.write_text(report.read_text().replace("Tested:", f"Review range `{base}..{rev}`\nTested:"))
    git(tree, "commit", "--allow-empty", "-qm", "lane advanced")
    assert_result(lint(report, "--brief", brief), 1, "[T1]")
    assert_result(lint(report, "--brief", brief, "--rev", "HEAD"), 1, "[T1]")
    assert_result(lint("--review-packet", brief, report, "--review-rev", rev), 0, "0 findings")
    assert_result(lint("--review-packet", brief, report, "--review-rev", "HEAD"), 1, "[Q4]")


@pytest.mark.parametrize(("name", "heading"), [
    ("m7-settingprobe1", "# m7-settingprobe1 r1 report (lane3, mml-coder3)"),
    ("m7-retrolint7", "# m7-retrolint7 r1"),
    ("m7-ftnode1", "# m7-ftnode1-r1"),
    ("m7-ftcov1e", "# m7-ftcov1e-r1 report (mml-coder2, branch decomp)"),
    ("m7-lastasm1", "# m7-lastasm1-r1fix report (mml-coder2, branch decomp)"),
    ("m7-lastasm1", "# m7-lastasm1-r1fix2 report"),
    ("m7-segroute56", "# m7-segroute56-r1 — final report"),
    ("m7-segroute115fix2", "# Report m7-segroute115fix2 r1"),
    ("m7-maintwentyfirst1", "# Report m7-maintwentyfirst1-r1 (mml-coder3, lane3)"),
    ("m7-stageasm19", "# Report: m7-stageasm19 r1 (coder mml-coder2, branch decomp, 2026-10-29)"),
    ("m7-scalez1", "# m7-scalez1 (r1) report: STG_SET_SCALEZ_COLOUR, the D14 group to MATCHING (swfix)"),
    ("m7-sw29int1", "# Report m7-sw29int1 (r1): sw29 integrated with master as branch sw29int (~/MML1-sw29int)"),
    ("m7-ftcov1a", "# m7-ftcov1a r2: st17 FUNCTIONAL fixture batch"),
    ("m7-libspu1", "# mml-m7-libspu1-r1 report (D9 S8: libspu drives the software SPU)"),
    ("m7-cut80062CF0", "# m7-cut80062CF0-r1: -G0 cut of Dbg_menu_step_special_weapon (measure first)"),
])
def test_review_packet_accepts_real_heading_forms(packet, name, heading):
    brief, report, rev = packet
    brief.write_text(f"# Task {name} (attempt r1)\n")
    report.write_text(f"{heading}\n\nTested: {rev}\nSTATUS: DONE\n")
    assert_result(lint("--review-packet", brief, report), 0, "0 findings")


def test_review_packet_normalizes_the_brief_heading_too(packet):
    brief, report, _ = packet
    brief.write_text("# Task m7-packet-r1fix2 (attempt r1)\n")
    assert_result(lint("--review-packet", brief, report), 0, "0 findings")


def test_review_packet_rejects_missing_inputs_wrong_task_and_unresolved_sha(tree, packet):
    brief, report, rev = packet
    assert_result(lint("--review-packet", brief.with_name("missing"), report), 2, "cannot read brief")
    assert_result(lint("--review-packet", brief, report.with_name("missing")), 2, "cannot read report")
    text = report.read_text()
    report.write_text(text.replace("# m7-packet r1", "# m7-other-r1fix2 report"))
    assert_result(lint("--review-packet", brief, report), 1,
                  "report task m7-other does not match brief task m7-packet")
    report.write_text(text.replace(rev, "deadbeefdeadbeefdeadbeefdeadbeefdeadbeef"))
    assert_result(lint("--review-packet", brief, report), 1, "does not exist")
    report.write_text(text + f"Tested: {rev}\n")
    assert_result(lint("--review-packet", brief, report), 1, "exactly one Tested commit")
    report.write_text(text.replace(rev, git(tree, "commit-tree", "HEAD^{tree}", "-m", "unrelated")))
    assert_result(lint("--review-packet", brief, report), 1, "outside lane HEAD")


def test_review_packet_forwards_reportlint_findings(tree, packet):
    brief, report, rev = packet
    brief.write_text(brief.read_text() + "Checks: `make check`\n")
    assert_result(lint("--review-packet", brief, report), 1, "[C1]")
    report.write_text(report.read_text().replace("Tested:", "make check: passed\nTested:"))
    assert_result(lint("--review-packet", brief, report), 0, "0 findings")


def test_review_packet_uses_canonical_filename_for_a_headerless_report(packet):
    brief, report, _ = packet
    report.write_text(report.read_text().replace("# m7-packet r1", "Summary of a fix"))
    assert_result(lint("--review-packet", brief, report), 0, "0 findings")
    wrong = report.rename(report.with_name("m7-other-r1-report.md"))
    assert_result(lint("--review-packet", brief, wrong), 1, "[Q2]")


POOL = """## Retry pool
Retry evidence: required
- main:Clip
- main:Draw
- main:Step
- main:Wait
Allowed exclusions: section-conflict
"""

ROWS = """## Summary
MATCHING: 1 function, 4 B
FAKEMATCH: 0 functions, 0 B
FUNCTIONAL: 1 function, 6 B
PENDING: 1 function, 3 B
EXCLUDED: 1 function, 2 B

## Retry dispositions
| Function | Disposition | Exclusion | Evidence |
|---|---|---|---|
| main:Clip | matching | | fold compare => MATCH |
| main:Draw | functional | | [store order](../docs/hard/hard-m7-packet.md#L1) |
| main:Step | pending | | held seed => 7 differing lines<br>Pending: needs a farm trial from the typed seed |
| main:Wait | excluded | section-conflict | |
"""


@pytest.fixture
def measured_packet(tree, packet):
    brief, report, _ = packet
    obj = tree / "expected.o"
    assembly = "".join(f".type {name}, @function\n{name}: .zero {size}\n.size {name}, .-{name}\n"
                       for name, size in (("Clip", 4), ("Draw", 6), ("Step", 3), ("Wait", 2)))
    subprocess.run(["gcc", "-c", "-x", "assembler", "-o", obj, "-"], input=assembly, text=True, check=True)
    (tree / "objdiff.json").write_text(json.dumps({"units": [{
        "name": "main/test", "target_path": obj.name,
        "metadata": {"progress_categories": ["main"], "source_path": "test.c"},
    }]}))
    doc = tree / "docs/hard/hard-m7-packet.md"
    doc.parent.mkdir(parents=True)
    doc.write_text("| main:Draw | store order | 7 differing lines |\n")
    git(tree, "add", str(doc))
    git(tree, "commit", "-qm", "measured form")
    tested = git(tree, "rev-parse", "HEAD")
    brief.write_text(brief.read_text() + POOL)
    report.write_text(f"# m7-packet r1\n\n{ROWS}\nTested: {tested}\nSTATUS: DONE\n")
    return brief, report, doc


def test_review_packet_resolves_hard_log_at_tested_revision(tree, measured_packet):
    brief, report, hard_log = measured_packet
    assert_result(lint("--brief", brief), 0, "0 findings")
    hard_log.unlink()
    git(tree, "commit", "-qam", "remove the evidence from live tree")
    assert_result(lint("--review-packet", brief, report), 0, "0 findings")
    assert_result(lint(report, "--brief", brief), 1, "cite a measured form")
    assert_result(lint(report, "--brief", brief, "--rev", "HEAD"), 1, "cite a measured form")


@pytest.mark.parametrize("old,new,rule", [
    ("fold compare => MATCH", "stock ran", "[P2]"),
    ("fold compare => MATCH", "fold compare => no MATCH", "[P2]"),
    ("fold compare => MATCH", "farm job pending", "[P2]"),
    ("docs/hard/hard-m7-packet.md#L1", "docs/hard/hard-m7-packet.md#L2", "[P2]"),
    ("held seed => 7 differing lines", "", "[P2]"),
    ("needs a farm trial from the typed seed", "", "[P3]"),
    ("excluded | section-conflict", "excluded | different-device", "[P1]"),
    ("FUNCTIONAL: 1 function, 6 B", "FUNCTIONAL: 2 functions, 6 B", "[P4]"),
    ("FUNCTIONAL: 1 function, 6 B", "FUNCTIONAL: 1 function, 9 B", "[P4]"),
    ("FUNCTIONAL: 1 function, 6 B", "", "[P4]"),
    ("FUNCTIONAL: 1 function, 6 B", "FUNCTIONAL: 1 function, 6 B\nFUNCTIONAL: 1 function, 6 B", "[P4]"),
])
def test_retry_row_contract(measured_packet, old, new, rule):
    brief, report, _ = measured_packet
    report.write_text(report.read_text().replace(old, new))
    assert_result(lint(report, "--brief", brief), 1, rule)


def test_retry_pool_tier_totals_require_build_sizes(tree, measured_packet):
    brief, report, _ = measured_packet
    expected = tree / "expected.o"
    expected.write_bytes(b"not an ELF object")
    assert_result(lint(report, "--brief", brief), 1, "invalid expected object")
    expected.unlink()
    assert_result(lint(report, "--brief", brief), 1, "[P5]")


def test_retry_pool_uses_expected_size_after_symbol_rename(tree, measured_packet):
    brief, report, _ = measured_packet
    symbols = tree / "config/symbols.us.main.txt"
    symbols.parent.mkdir(exist_ok=True)
    symbols.write_text("Clip = 0x80012340; // type:func\n")
    git(tree, "add", str(symbols))
    git(tree, "commit", "-qm", "rename the reviewed function")
    tested = git(tree, "rev-parse", "HEAD")
    brief.write_text(brief.read_text().replace("main:Clip", "main:func_80012340"))
    report.write_text(report.read_text().replace("main:Clip", "main:func_80012340").split("Tested: ")[0]
                      + f"Tested: {tested}\nSTATUS: DONE\n")
    assert_result(lint(report, "--brief", brief), 0, "0 findings")


def test_retry_row_can_cite_a_farm_job(measured_packet):
    brief, report, _ = measured_packet
    text = report.read_text().replace("fold compare => MATCH", "farm job j1488 => done, score 0")
    report.write_text(text.replace("Tested:", "## Farm jobs\n| Job | State | Outcome | Deadline |\n"
                                   "|---|---|---|---|\n| j1488 | done | score 0 | 1800 s |\n\nTested:"))
    assert_result(lint(report, "--brief", brief), 0, "0 findings")


@pytest.mark.parametrize(("evidence", "valid"), [
    ("fold compare => linked MATCH", True),
    ("diff: Clip (main/test) (NON_MATCHING): MATCH", True),
    ("diff: Clip (main/test) (nonmatching): 7 differing lines, size 8 vs 4 bytes (score 55)", True),
    ("diff: Clip (main/test) (NON_MATCHING) (by name): MATCH", False),
    ("diff: Draw (main/test): MATCH", False),
    ("diff: Clip (st03/test): MATCH", False),
    ("fold --by-name --nonmatching => MATCH", False),
    ("fold => 6 / 30", False),
    ("fold => unlinked MATCH", False),
])
def test_linked_requirement_checks_the_measured_figure(tree, measured_packet, evidence, valid):
    brief, report, doc = measured_packet
    brief.write_text(brief.read_text() + "\n## Method\nGive the best linked lines for each retry.\n")
    doc.write_text("| Function | Form | Linked score |\n|---|---|---|\n| main:Draw | store order | 7 / 55 |\n")
    git(tree, "commit", "-qam", "document linked row")
    tested = git(tree, "rev-parse", "HEAD")
    text = ROWS.replace("fold compare => MATCH", evidence).replace("#L1", "#L3").replace(
        "held seed => 7 differing lines", "held seed => linked 7 differing lines")
    report.write_text(f"# m7-packet r1\n\n{text}\nTested: {tested}\nSTATUS: DONE\n")
    assert_result(lint(report, "--brief", brief), 0 if valid else 1,
                  "0 findings" if valid else "[P6]")


def test_promotion_only_linked_instruction_does_not_apply_to_other_rows(measured_packet):
    brief, report, _ = measured_packet
    brief.write_text(brief.read_text() + "\n## Method\nAn edited body may go FAKEMATCH when a linked comparison proves byte identity.\n")
    assert_result(lint(report, "--brief", brief), 0, "0 findings")


@pytest.mark.parametrize(("bound", "claim", "outcome", "deadline", "message"), [
    ("farm jobs must use ≤1800 s", "done, score 30", "done, score 30", "1800 s", "0 findings"),
    ("farm jobs must use ≤1800 s", "done, score 30", "done, score 30", "7200 s", "exceeds brief limit 1800 s"),
    ("45-minute queue limit", "done, score 30", "done, score 30", "45m", "0 findings"),
    ("45-minute queue limit", "done, score 30", "done, score 30", "46m", "exceeds brief limit 2700 s"),
    ("45-minute queue limit", "done, score 30", "done, score 30", "", "missing or invalid deadline"),
    ("farm jobs must use ≤1800 s", "running, score 30", "done, score 30", "1800 s", "differs from"),
    ("farm jobs must use ≤1800 s", "done, score 25", "done, score 30", "1800 s", "differs from"),
    ("farm jobs must use ≤1800 s", "", "done, score 30", "1800 s", "cite its outcome"),
    ("farm jobs must use ≤1800 s", "done, score 30", "", "1800 s", "no job record"),
])
def test_farm_citation_checks_pinned_hard_log(tree, measured_packet, bound, claim, outcome, deadline, message):
    brief, report, doc = measured_packet
    brief.write_text(brief.read_text() + f"\n## Method\nOne hand pass (≤20 min), then {bound}.\n")
    doc.write_text(doc.read_text() + "\n| Job ID | State/Outcome | Deadline |\n|---|---|---|\n"
                   f"| oignccha | {outcome} | {deadline} |\n")
    git(tree, "commit", "-qam", "retain job record")
    tested = git(tree, "rev-parse", "HEAD")
    text = ROWS.replace("fold compare => MATCH", "farm job oignccha" + (f" => {claim}" if claim else ""))
    report.write_text(f"# m7-packet r1\n\n{text}\nTested: {tested}\nSTATUS: DONE\n")
    assert_result(lint(report, "--brief", brief), int(message != "0 findings"), message)


@pytest.mark.parametrize(("count", "size", "message"), [
    (1, 6, "0 findings"),
    (2, 6, "FUNCTIONAL subtotal says 2 functions, 6 B; rows sum to 1 functions, 6 B"),
    (1, 7, "FUNCTIONAL subtotal says 1 functions, 7 B; rows sum to 1 functions, 6 B"),
])
def test_hard_log_uses_verified_retry_totals(tree, measured_packet, count, size, message):
    brief, report, doc = measured_packet
    base = git(tree, "rev-parse", "HEAD")
    doc.write_text(doc.read_text() + f"\n## Summary\nFUNCTIONAL: {count} functions, {size} B\n")
    git(tree, "commit", "-qam", "record hard-log subtotal")
    tip = git(tree, "rev-parse", "HEAD")
    report.write_text(f"# m7-packet r1\n\n{ROWS}\nReview range: {base}..{tip}\nTested: {tip}\nSTATUS: DONE\n")
    assert_result(lint(report, "--brief", brief), int(message != "0 findings"), message)


@pytest.mark.parametrize("old,new,rule", [
    ("- main:Draw", "- main:Draw (from retry41m)", "[B1]"),
    ("section-conflict", "invented-code", "[B1]"),
    ("Retry evidence: required", "", "[B2]"),
])
def test_brief_mode_checks_new_retry_pool_syntax(tree, old, new, rule):
    brief = tree / "brief.md"
    brief.write_text(POOL.replace(old, new))
    assert_result(lint("--brief", brief), 1, rule)


def test_new_revisions_require_the_retry_evidence_directive(tree, packet):
    brief, report, _ = packet
    brief.write_text(brief.read_text() + POOL.replace("Retry evidence: required\n", ""))
    tools = tree / "tools"
    tools.mkdir()
    (tools / "retrypool.py").write_text('EVIDENCE_REQUIRED = "Retry evidence: required"\n')
    git(tree, "add", "tools/retrypool.py")
    git(tree, "commit", "-qm", "introduce retry evidence")
    assert_result(lint(report, "--brief", brief, "--rev", "HEAD"), 1, "this revision requires")
    assert_result(lint("--review-packet", brief, report), 1, "missing Retry dispositions table")


def test_mkreview_stops_before_running_generator_on_bad_packet(tree, packet):
    brief, report, rev = packet
    team = tree / ".team"
    brief.rename(team / "m7-packet-r1-task.md")
    generator = team / "orch/mkreview.sh"
    generator.parent.mkdir()
    generator.write_text("#!/bin/sh\nprintf 'generated %s\\n' \"$1\"\n")
    generator.chmod(0o755)
    (tree / "tools").mkdir()
    (tree / ".venv/bin").mkdir(parents=True)
    python = tree / ".venv/bin/python"
    python.write_text(f'#!/bin/sh\nexec "{sys.executable}" "$@"\n')
    python.chmod(0o755)
    for name in ("reportlint.py", "filenames.py"):
        (tree / "tools" / name).symlink_to(ROOT / "tools" / name)
    wrapper = tree / "tools/mkreview.sh"
    wrapper.write_bytes((ROOT / "tools/mkreview.sh").read_bytes())

    def invoke():
        return subprocess.run(["bash", wrapper, "packet", tree, rev], capture_output=True, text=True)

    good = invoke()
    assert (good.returncode, good.stdout) == (0, "generated packet\n"), good.stderr
    report.write_text(report.read_text().replace("m7-packet", "m7-mismatch"))
    bad = invoke()
    assert (bad.returncode, bad.stdout) == (1, "")
    assert "[Q2]" in bad.stderr


def test_explicit_rev_pins_t1_t2_u1_f1_on_moving_lane(tree, tmp_path, monkeypatch):
    from test_reportlint import rec, farm_line
    base = git(tree, "rev-parse", "HEAD^")
    submitted = git(tree, "rev-parse", "HEAD")
    report = tree / ".team/m7-x-r1-report.md"
    brief = tree / "brief.md"
    brief.write_text("Checks: `make check`, `make pc-test-farm`.\n")
    rec(tree, "m7-x-r1-check.txt", "make check", "make check: all 251 files byte-identical", rev=submitted)
    rec(tree, "m7-x-r1-farm.txt", "farm", farm_line(submitted), rev=submitted)
    report.write_text(f"# m7-x r1\nReview range: `{base}..{submitted}`\n"
                      "- make check: PASS\n- make pc-test-farm: see Tested\n"
                      f"Tested: {submitted} ({farm_line(submitted)})\nSTATUS: DONE\n")
    assert_result(lint(report, "--brief", brief), 0, "0 findings")
    (tree / "a.txt").write_text("later task\n")
    git(tree, "commit", "-qam", "lane advanced")
    assert_result(lint(report, "--brief", brief), 1, "[T1]")
    for args in ((), ("--rev", "HEAD")):
        result = lint(report, "--brief", brief, *args)
        for rule in ("T1", "T2", "U1", "F1"):
            assert f"[{rule}]" in result[1], result
    assert_result(lint(report, "--brief", brief, "--rev", submitted[:12]), 0, "0 findings")
    # --pre-review adds [H13] (m7-retrotool34 r1): a report with a `Review range:` must cite its tip gate, whose log is read
    # through the mjs client ($CHECKSUMMARY_MJS here: a fake that prints one green gate log at the submitted revision).
    job = "261218-100000-aaaaaa"
    client = tmp_path / "fake_mjs.py"
    log = (f"gate: plan 0123456789ab task mml-m7-x-r1 kind tip rev {submitted} half home\n"
           "gate: make check: PASS\ngate: 1/1 passed\n")
    client.write_text(f"import sys\nif sys.argv[1:] == ['logs', {job!r}]:\n"
                      f"    sys.stdout.write({log!r}); sys.exit(0)\nsys.exit(3)\n")
    monkeypatch.setenv("CHECKSUMMARY_MJS", f"{sys.executable} {client}")
    report.write_text(report.read_text().replace("Tested:", f"- Tip gate: MJS {job}: 1/1 passed\nTested:"))
    assert_result(lint(report, "--brief", brief, "--pre-review", "--rev", submitted), 0, "0 not accounted")


def test_explicit_rev_rejects_invalid_commit_and_incompatible_modes(tree, packet):
    brief, report, _ = packet
    assert_result(lint(report, "--rev", "missing-revision"), 2, "does not name a commit")
    assert_result(lint(report, "--rev", "HEAD:a.txt"), 2, "does not name a commit")
    assert_result(lint("--brief", brief, "--rev", "HEAD"), 2, "use REPORT")
    assert_result(lint("--review-packet", brief, report, "--rev", "HEAD"), 2, "use REPORT")
