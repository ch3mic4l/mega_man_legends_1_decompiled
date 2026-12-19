"""tools/reportfill.py (m7-reportfill1, user 2026-11-26 item 9.5): a report's mechanical parts from git and the retained runs, in a
temp git tree. The commit list (first parent, oldest first, merges marked), the review range and Tested lines reportlint reads, the
Checks section as tools/checksummary.py prints it, and the Tiers section on mocked tier moves (tools/demotecheck.py and
tools/progress.py need the game's config and expected objects; their own tests cover them). Nothing here needs game data."""
import contextlib
import io
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import reportfill as rf  # noqa: E402
import reportlint  # noqa: E402

TASK = "mml-m7-x-r1"
BRIEF = "# Task m7-x r1\nChecks: `make check`, `git diff --check`.\n"


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    """master: base; branch lane: claim row, a merge of master's next commit (Step 0), one tool commit."""
    git(tmp_path, "init", "-q", "-b", "master")
    (tmp_path / ".gitignore").write_text(".team/\n")
    (tmp_path / "a.txt").write_text("one\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base")
    git(tmp_path, "checkout", "-qb", "lane")
    (tmp_path / "claims.md").write_text("row\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "[docs] claim row")
    git(tmp_path, "checkout", "-q", "master")
    (tmp_path / "m.txt").write_text("master\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "master work")
    git(tmp_path, "checkout", "-q", "lane")
    git(tmp_path, "merge", "-q", "--no-ff", "--no-edit", "master")
    (tmp_path / "a.txt").write_text("two\n")
    git(tmp_path, "commit", "-qam", "[tools] the change")
    (tmp_path / ".team").mkdir()
    (tmp_path / ".team/m7-x-r1-task.md").write_text(BRIEF)
    return tmp_path


def fill(tree, *extra):
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        code = rf.main([*extra, "--tree", str(tree)])
    return code, buf.getvalue().splitlines()


def test_commits_review_range_and_tested_line(tree):
    base, tip = git(tree, "rev-parse", "master~1"), git(tree, "rev-parse", "HEAD")
    code, out = fill(tree, base, "--no-tiers")
    assert code == 0
    assert out[0] == f"Review range: `{base}..{tip}`"
    commits = [l for l in out if l.startswith("- `")]
    assert [c.split(" ", 2)[2] for c in commits] == [
        "[docs] claim row", f"Merge branch 'master' into lane (merge of `{git(tree, 'rev-parse', 'master')[:10]}` (on master))",
        "[tools] the change"]
    assert any(l.startswith(f"Diff {base[:10]}..{tip[:10]}: 3 files changed") for l in out), out
    assert out[-1] == f"Tested: {tip} (make check, make pc-check; local test: lane tip, orchestrator)"


def test_a_merge_of_another_branch_is_marked_not_on_master(tree):
    base = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-qb", "other", "master~1")
    (tree / "o.txt").write_text("o\n")
    git(tree, "add", "o.txt")
    git(tree, "commit", "-qm", "other work")
    git(tree, "checkout", "-q", "lane")
    git(tree, "merge", "-q", "--no-ff", "--no-edit", "other")
    _, out = fill(tree, base, "--no-tiers")
    assert any("(merge of `" in l and "(not on master)" in l for l in out), out


def test_farm_line_is_quoted_whole_on_tested(tree):
    farm = "pc-functest FARM: PASS (1234 checks, group g1, rev abc)"
    _, out = fill(tree, "master~1", "--no-tiers", "--farm-line", farm)
    assert out[-1].endswith(f"({farm})")


def test_bad_revision_is_exit_2(tree, capsys):
    assert rf.main(["deadbeef", "--tree", str(tree)]) == 2
    assert "not a commit" in capsys.readouterr().err


def test_checks_section_is_checksummary_summary_as_printed(tree):
    tip = git(tree, "rev-parse", "HEAD")
    subprocess.run([sys.executable, str(ROOT / "tools/checksummary.py"), "run", "--task", TASK, "--check", "git diff --check",
                    "--tree", str(tree), "--", "git", "diff", "--check"], check=True, capture_output=True)
    _, out = fill(tree, "master~1", "--no-tiers", "--task", TASK, "--brief", str(tree / ".team/m7-x-r1-task.md"))
    sec = out[out.index("## Checks"):]
    assert any(l.startswith("- git diff --check: ") and "exit 0" in l for l in sec), sec
    assert any(l.startswith("- make check: MISSING") for l in sec), sec
    assert any(l.startswith("checksummary: 3 required check(s): 1 retained, 2 missing") for l in sec), sec
    assert tip[:10] in sec[2]


def test_without_task_the_checks_section_says_how(tree):
    _, out = fill(tree, "master~1", "--no-tiers")
    sec = out[out.index("## Checks"):]
    assert sec[2].startswith("reportfill: no `--task`: run each check through `tools/checksummary.py run")


def test_an_empty_range_prints_the_report_only_field_filled(tree):
    """m7-retrotool35 (retro 2026-12-19 #2): BASE is TIP (a report-only or research task): the field is the base twice, marked; a range
    with commits keeps the plain field (control)."""
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "master~1")
    code, out = fill(tree, head, "--no-tiers")
    assert code == 0 and out[0] == f"Review range: `{head}..{head}` (empty: report only)"
    assert "- none (the range holds no commit)" in out
    assert fill(tree, "HEAD", "HEAD", "--no-tiers")[1][0] == f"Review range: `{head}..{head}` (empty: report only)"   # names resolve first
    assert fill(tree, base, "--no-tiers")[1][0] == f"Review range: `{base}..{head}`"


def test_the_filled_report_only_parts_pass_reportlint_pre_review_range_rules(tree, capsys):
    """The filled empty range clears [Y1] and [M1] under --pre-review; the same report without the field gets [Y1] (control)."""
    head = git(tree, "rev-parse", "HEAD")
    _, out = fill(tree, head, "--no-tiers")
    report = tree / ".team/m7-x-r1-report.md"
    report.write_text("# Report m7-x r1\n\n- Landed: a survey, no commit.\n\n" + "\n".join(out) + "\n\nSTATUS: DONE\n")
    reportlint.main([str(report), "--pre-review", "--tree", str(tree)])
    text = capsys.readouterr().out
    assert "[Y1]" not in text and "[M1]" not in text, text
    report.write_text("# Report m7-x r1\n\n- Landed: a survey, no commit.\n\n" + "\n".join(out[1:]) + "\n\nSTATUS: DONE\n")
    reportlint.main([str(report), "--pre-review", "--tree", str(tree)])
    assert "[Y1]" in capsys.readouterr().out


def test_the_filled_parts_pass_reportlints_range_and_tested_rules(tree):
    """A report made of the filled parts, a summary and the status line: no [T1] [T2] [M1] [S1] finding."""
    base = git(tree, "rev-parse", "master~1")
    _, out = fill(tree, base, "--no-tiers")
    report = tree / ".team/m7-x-r1-report.md"
    report.write_text("# Report m7-x r1\n\n- Landed: the change.\n\n" + "\n".join(out) + "\n\nSTATUS: DONE\n")
    found = reportlint.lint(str(report), None, str(tree))
    assert not [f for f in found if f[0] in ("T1", "T2", "M1", "S1")], found
    report.write_text("# Report m7-x r1\n\n" + "\n".join(out[:-1]) + "\n\nSTATUS: DONE\n")      # control: no Tested line
    assert "T1" in [f[0] for f in reportlint.lint(str(report), None, str(tree))]


def test_tiers_section_counts_moves_by_category(tree, monkeypatch):
    moves = [("main", "func_80010000", "Game_init", "functional", "matching"),
             ("main", "func_80010100", "func_80010100", "functional", "matching"),
             ("st05", "Stg_a", "Stg_a", "functional", "fakematch"),
             ("st05", "Stg_b", "Stg_b", "matching", "functional")]
    monkeypatch.setattr(rf, "tier_moves", lambda t, b, tip: (moves, 2))
    monkeypatch.setattr(rf, "unit_maps", lambda t: ({"main": {"Game_init": 100, "func_80010100": 20}, "st05": {"Stg_a": 8}},
                                                    {"main": "main", "st05": "ovl-stage"}, 0))
    _, out = fill(tree, "master~1", "--no-progress")
    sec = out[out.index("## Tiers"):out.index("## Checks")]
    assert "| main | FUNCTIONAL | MATCHING | 2 | 120 |" in sec
    assert "| ovl-stage | FUNCTIONAL | FAKEMATCH | 1 | 8 |" in sec
    assert "| ovl-stage | MATCHING | FUNCTIONAL | 1 | 0 |" in sec
    assert any(l.startswith("3 function(s) moved up a tier, 1 down or missing (2 unit file(s) read") and
               "1 function(s) have no size" in l for l in sec), sec
    assert "- main:func_80010000 (now Game_init) FUNCTIONAL -> MATCHING, 100 B" in sec
    assert "- st05:Stg_b MATCHING -> FUNCTIONAL" in sec


def test_progress_lines_undo_the_moves_for_base(tree, monkeypatch):
    import progress
    t_tip = {c: {k: [0, 0] for k in progress.TIERS} for c in (*progress.CATEGORIES, "total")}
    for cat in ("main", "total"):
        t_tip[cat]["functional"] = [1, 10]
        t_tip[cat]["matching"] = [3, 90]
    monkeypatch.setattr(rf, "tip_progress", lambda t, tip: (t_tip, None))
    lines = rf.progress_lines(str(tree), "x", [("main", "f", "f", "functional", "matching")], {"main": {"f": 40}}, {"main": "main"})
    assert "| main | 2 -> 1 | 2 -> 3 | 0 -> 0 | 50.00 -> 75.00 | 50.00 -> 90.00 |" in lines
    assert lines[-2].startswith("| total | 2 -> 1 |") and not any(l.startswith("| logo") for l in lines)


def test_progress_is_skipped_on_a_tree_that_is_not_the_tip(tree):
    t, why = rf.tip_progress(str(tree), git(tree, "rev-parse", "master"))
    assert t is None and "is not the tip" in why
    (tree / "src").mkdir()
    (tree / "src/x.c").write_text("int x;\n")
    t, why = rf.tip_progress(str(tree), git(tree, "rev-parse", "HEAD"))
    assert t is None and "uncommitted" in why


def test_a_range_with_no_tier_move_says_so(tree, monkeypatch):
    monkeypatch.setattr(rf, "tier_moves", lambda t, b, tip: ([], 0))
    _, out = fill(tree, "master~1")
    assert "No function changed tier in the range (0 unit file(s) read; tools/demotecheck.py)." in out


def test_a_tier_measure_error_is_said_and_the_rest_printed(tree, monkeypatch):
    def boom(t, b, tip):
        raise RuntimeError("config/units.us.yaml is missing at this revision")
    monkeypatch.setattr(rf, "tier_moves", boom)
    _, out = fill(tree, "master~1")
    assert any(l.startswith("reportfill: tier moves not measured (config/units.us.yaml") for l in out)
    assert "## Checks" in out and out[-1].startswith("Tested: ")


# --- m7-slpre1 (sesslog 2026-12-07 item 3): per-commit make check rows and the Tested job from the recorded runs -----------------

def code_range(tree):
    """Two code commits (src/) after the fixture's tip; returns (base, first code sha, tip)."""
    base = git(tree, "rev-parse", "HEAD")
    (tree / "src").mkdir()
    (tree / "src/a.c").write_text("int a;\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[main] a")
    first = git(tree, "rev-parse", "HEAD")
    (tree / "src/a.c").write_text("int a, b;\n")
    git(tree, "commit", "-qam", "[main] b")
    return base, first, git(tree, "rev-parse", "HEAD")


def snapshot(tree, base, tip, jobs):
    import json
    import time
    recs = [{"id": jid, "state": "done", "exit": code, "cmd": f"/opt/mml/entry.sh {sha} bash -ec 'make check'", "submitted": time.time()}
            for jid, sha, code in jobs]
    path = tree / ".team/commitgate-m7-x-r1.txt"
    path.write_text(json.dumps({"version": 2, "range": f"{base}..{tip}", "collected": time.time(), "jobs": recs,
                                "logs": {j["id"]: "" for j in recs}, "records": {}}))
    return path


def test_per_commit_rows_and_tested_job_come_from_the_snapshot(tree):
    base, first, tip = code_range(tree)
    snapshot(tree, base, tip, [("261207-000000-aaaaaa", first, 0), ("261207-000001-bbbbbb", tip, 0)])
    _, out = fill(tree, base, "--no-tiers", "--task", TASK)
    sec = out[out.index("## Per-commit make check"):]
    assert any(l.startswith(f"- make check at `{first}`: exit 0 (MJS 261207-000000-aaaaaa") for l in sec), sec
    assert any(l.startswith(f"- make check at `{tip}` (the tip): exit 0 (MJS 261207-000001-bbbbbb") for l in sec), sec
    assert out[-1] == f"Tested: {tip} (make check (MJS 261207-000001-bbbbbb, exit 0), make pc-check; local test: lane tip, orchestrator)"


def test_red_and_missing_runs_are_said_never_a_pass(tree):
    base, first, tip = code_range(tree)
    snapshot(tree, base, tip, [("261207-000002-cccccc", first, 2)])
    _, out = fill(tree, base, "--no-tiers", "--task", TASK)
    assert any(l.startswith(f"- make check at `{first}`: red, exit 2") for l in out), out
    assert any(l.startswith(f"- make check at `{tip}` (the tip): no recorded run") for l in out), out
    assert out[-1] == f"Tested: {tip} (make check, make pc-check; local test: lane tip, orchestrator)"


def test_no_snapshot_says_how_to_collect_it(tree):
    base, _first, tip = code_range(tree)
    _, out = fill(tree, base, "--no-tiers", "--task", TASK)
    assert any(l.startswith("reportfill: no snapshot ") and "commitgate.py --range" in l for l in out), out


def test_the_filled_rows_clear_reportlint_h1(tree):
    """The rows bind each code commit to its green run, as [H1] reads them; without them [H1] fires (the BASE behaviour)."""
    import reportaudit
    base, first, tip = code_range(tree)
    snapshot(tree, base, tip, [("261207-000000-aaaaaa", first, 0), ("261207-000001-bbbbbb", tip, 0)])
    _, out = fill(tree, base, "--no-tiers", "--task", TASK)
    brief = "Checks: per-commit `make check`.\n"
    assert reportaudit.per_commit(str(tree), base, tip, out, brief) == []
    rest = [l for l in out if not l.startswith("- make check at") and not l.startswith("Tested:")]
    assert [f[0] for f in reportaudit.per_commit(str(tree), base, tip, rest, brief)] == ["H1", "H1"]


def test_a_documents_only_range_needs_no_per_commit_run(tree):
    _, out = fill(tree, "master~1", "--no-tiers")
    assert any("documents only, RETRO-Q1" in l for l in out), out
