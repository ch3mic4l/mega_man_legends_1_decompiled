"""tools/checksummary.py: canonical check lines from retained run records (m7-retrotool2 r1, retro 2026-11-24 #2), in a temp git
tree: `run` retains an output under its record header, `summary` prints one line per required check, MISSING when nothing is
retained, and an older output's unrecorded fields as `unrecorded`."""
import contextlib
import io
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import checksummary as cs  # noqa: E402

BRIEF = ("# Task m7-x r1\nChecks: `make check` per commit; formlint / devicelint / `tools/fakematch.py --check --range BASE`; "
         "`tests/test_a.py`; one `make pc-test-farm` (`Tested: <full sha> (group <id>, PASS ...)`).\n")


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    git(tmp_path, "init", "-q", "-b", "master")
    (tmp_path / ".gitignore").write_text(".team/\n")
    (tmp_path / "a.txt").write_text("one\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base")
    (tmp_path / "a.txt").write_text("two\n")
    git(tmp_path, "commit", "-qam", "tip")
    (tmp_path / ".team").mkdir()
    (tmp_path / ".team/m7-x-r1-task.md").write_text(BRIEF)
    return tmp_path


def run(argv):
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        code = cs.main(argv)
    return code, buf.getvalue().splitlines()


def test_required_checks_from_the_brief():
    """Backticked commands, bare lint names, a pytest file and the `Tested:` farm form; reportlint is always required."""
    kinds = [k for k, _ in cs.brief_required(BRIEF)]
    assert kinds == ["make check", "fakematch", "pytest test_a", "farm", "formlint", "devicelint", "reportlint"], kinds


def test_run_retains_a_record_and_prints_its_line(tree):
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-parse", "HEAD~1")
    cmd = [sys.executable, "-c", "import sys; print('noise'); print('formlint: 2 functions in the range: findings'); sys.exit(1)",
           "--range", base]
    code, out = run(["run", "--task", "mml-m7-x-r1", "--check", "formlint", "--tree", str(tree), "--", *cmd])
    assert code == 1
    text = (tree / ".team/m7-x-r1-formlint.txt").read_text()
    fields, body = cs.read_header(text)
    assert fields["exit"] == "1" and fields["rev"] == head and fields["range"] == f"{base}..{head}"
    assert fields["lane refs"] == f"master {head[:10]}" and body.splitlines() == ["noise", "formlint: 2 functions in the range: findings"]
    assert out == [f"- formlint: `formlint: 2 functions in the range: findings` at tip (exit 1; `{cs.shlex.join(cmd)}`; range "
                   f"{base[:10]}..{head[:10]} at {head[:10]}; lane refs: master {head[:10]}; output `.team/m7-x-r1-formlint.txt`)"]


def test_summary_marks_missing_and_reads_older_outputs(tree):
    """formlint is recorded; an older devicelint output named for BASE's sha gives its count and run, the rest `unrecorded`;
    every other required check is MISSING; a check the report pastes with no retained output says so."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-parse", "HEAD~1")
    run(["run", "--task", "m7-x-r1", "--check", "formlint", "--tree", str(tree), "--",
         sys.executable, "-c", "print('formlint: 0 functions in the range: clean')"])
    (tree / f".team/m7-x-r1-devicelint-head-{base[:10]}.txt").write_text("devicelint --range: 3 finding(s)\n")
    (tree / ".team/m7-x-r1-report.md").write_text(f"Review range: `{base[:10]}..{head[:10]}`\n"
                                                  "- make check: `make check: all 251 files byte-identical (EXEs)`\n")
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert code == 1
    by = {x.split(":", 1)[0]: x for x in out if x.startswith("- ")}
    assert "MISSING" in by["- make check"] and "pastes the tool's line at m7-x-r1-report.md:2" in by["- make check"]
    assert by["- formlint"].startswith("- formlint: `formlint: 0 functions in the range: clean` at tip (exit 0;")  # its revision is the range tip
    assert by["- devicelint"] == (f"- devicelint: `devicelint --range: 3 finding(s)` at BASE (exit unrecorded; command unrecorded; "
                                  f"range unrecorded at {base[:10]} (file name); lane refs: unrecorded; output "
                                  f"`.team/m7-x-r1-devicelint-head-{base[:10]}.txt`)")
    assert all("MISSING" in by[k] for k in ("- fakematch", "- pytest test_a", "- farm", "- reportlint"))
    assert out[-1] == "checksummary: 7 required check(s): 2 retained, 5 missing; 2 output(s) read"


def test_two_runs_in_one_file_are_named(tree):
    (tree / ".team/m7-x-r1-extentlint.txt").write_text("extentlint --range: 0 hit(s)\nextentlint --range: 2 hit(s)\n")
    o = cs.parse_output(tree / ".team/m7-x-r1-extentlint.txt", (tree / ".team/m7-x-r1-extentlint.txt").read_text(), tree)
    assert o["count"] == 2 and o["notes"] and "2 different summary lines" in o["notes"][0]


def test_namepreflight_heading_gives_range_and_kind(tree):
    body = ("## namepreflight 1111111111..2222222222 (lane swfix, master master) -- advisory evidence (ruling 22): ...\n\n"
            "No renames in the range.\n\nnamepreflight: OK evidence (0 rename(s) in 0 file(s); no claim rows)\n")
    o = cs.parse_output("x-npf.txt", body, None, ("1111111111", "2222222222"))
    assert (o["kind"], o["range"], o["rev"], o["count"], o["label"]) == (
        "namepreflight --evidence", ("1111111111", "2222222222"), "2222222222", 0, "tip")


def test_usage_errors(tree):
    assert run(["summary"])[0] == 2
    assert run(["summary", "--task", "m7-x-r1", "--tree", str(tree), "--range", "nodots"])[0] == 2
    assert run(["run", "--task", "m7-x-r1", "--tree", str(tree)])[0] == 2


def test_no_brief_and_nothing_retained(tree):
    (tree / ".team/m7-x-r1-task.md").unlink()
    code, out = run(["summary", "--task", "m7-y-r1", "--tree", str(tree)])
    assert code == 1 and out[-1] == "checksummary: 0 required check(s): 0 retained, 0 missing; 0 output(s) read"


def test_git_diff_range_and_an_empty_output(tree):
    """`git diff --check A B` records A..B; a check that prints nothing (git diff --check, claimslint) reads `no output`."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-parse", "HEAD~1")
    code, out = run(["run", "--task", "m7-x-r1", "--tree", str(tree), "--", "git", "diff", "--check", base, "HEAD"])
    assert code == 0 and out[0].startswith(f"- git diff --check: no output at tip (exit 0; `git diff --check {base} HEAD`; range "
                                           f"{base[:10]}..{head[:10]} at {head[:10]};"), out


def test_a_live_namepreflight_line_gives_no_rename_count():
    """`LIVE 1 claim row(s) ...` counts claim rows, not renames: no count, so no stated rename count is compared with it."""
    o = cs.parse_output("x.txt", "namepreflight: LIVE 1 claim row(s) over renamed files (24 file(s); 1 LIVE, 824 historical)\n")
    assert (o["kind"], o["count"]) == ("namepreflight --evidence", None)


def test_mergetests_line_is_its_result():
    """`make mergetests-range` (and tools/orch/mergetests.py, the same check) gives its `mergetests: N test files passed` line."""
    body = "===== 860 passed in 116.85s (0:01:56) =====\nmergetests: 16 test files passed\n"
    o = cs.parse_output("x.txt", "# checksummary: record v1\n# check: make mergetests-range\n# exit: 0\n# ---\n" + body)
    assert (o["kind"], o["line"], o["count"], o["exit"]) == ("make mergetests-range", "mergetests: 16 test files passed", 16, 0)
    assert cs.kind_of_command(".venv/bin/python tools/orch/mergetests.py --base X") == "make mergetests-range"


def test_a_recorded_check_without_a_summary_line_quotes_its_last_line(tree):
    """`make hygiene` prints its steps' lines, none of them its own result: the canonical line quotes the last one as such."""
    code, out = run(["run", "--task", "m7-x-r1", "--check", "make hygiene", "--tree", str(tree), "--",
                     sys.executable, "-c", "print('fakematch --check: 0 finding(s)'); print('chain_table: ok')"])
    assert code == 0 and out[0].startswith("- make hygiene: no summary line; its last line `chain_table: ok` (exit 0;"), out


def test_one_pytest_run_answers_each_test_file_it_ran():
    assert cs.covers("pytest test_a", "pytest test_b test_a") and cs.covers("pytest", "pytest test_a")
    assert not cs.covers("pytest test_c", "pytest test_b test_a") and not cs.covers("formlint", "devicelint")


def test_an_output_without_a_summary_line_or_header_is_no_check(tree):
    """A file that only mentions a tool (here a saved summary) is not classified by a word in it: no kind, never a guess."""
    o = cs.parse_output("x.out", "- namepreflight: MISSING (no retained output ...)\n", tree)
    assert o["kind"] is None


def test_one_pytest_output_answering_two_required_files_prints_once(tree):
    (tree / ".team/m7-x-r1-task.md").write_text("Checks: `tests/test_a.py`, `tests/test_b.py`.\n")
    run(["run", "--task", "m7-x-r1", "--check", "pytest test_a test_b", "--tree", str(tree), "--",
         sys.executable, "-c", "print('3 passed in 0.1s')"])
    code, out = run(["summary", "--task", "m7-x-r1", "--tree", str(tree)])
    assert sum(x.startswith("- pytest test_a test_b:") for x in out) == 1 and code == 1     # reportlint is still missing


@pytest.mark.parametrize("target", ["pc-test-farm", "pc-san-test-farm"])
def test_a_farm_make_target_runs_the_farm_check(tree, target):
    """m7-retrotool2fix r1 (retrotool2 review P2 #2): `checksummary run make <farm target>` with no `--check` records the check
    `farm`, the identity brief discovery gives the same command, so it answers the brief's farm requirement and its FARM line
    gives the count (before the fix: kind `make <target>`, the farm requirement MISSING)."""
    assert cs.kind_of_command(f"make {target}") == "farm" and cs.kind_of_command(f"nice make {target} JOBS=4") == "farm"
    assert [k for k, _c in cs.brief_required(f"Checks: one `make {target}`.\n")] == ["farm", "reportlint"]
    assert cs.kind_of_command("make pc-test") == "make pc-test" and cs.kind_of_command("make check") == "make check"
    (tree / ".team/m7-x-r1-task.md").write_text(f"Checks: one `make {target}`.\n")
    (tree / "Makefile").write_text(f"{target}:\n\t@echo 'pc-functest FARM: PASS (12 checks, 3 function(s); 1 job(s), 5 s wall)'\n")
    code, out = run(["run", "--task", "m7-x-r1", "--tree", str(tree), "--", "make", target])
    assert code == 0 and out[0].startswith("- farm: `pc-functest FARM: PASS (12 checks, 3 function(s)") and \
        "output `.team/m7-x-r1-farm.txt`" in out[0], out
    o = cs.parse_output(tree / ".team/m7-x-r1-farm.txt", (tree / ".team/m7-x-r1-farm.txt").read_text(), tree)
    assert o["kind"] == "farm" and o["count"] == 12 and o["exit"] == 0, o
    code, out = run(["summary", "--task", "m7-x-r1", "--tree", str(tree)])
    by = {x.split(":", 1)[0]: x for x in out if x.startswith("- ")}
    assert "MISSING" not in by["- farm"] and "pc-functest FARM: PASS (12 checks" in by["- farm"], out
    assert "MISSING" in by["- reportlint"] and code == 1, out             # the report's own last check is still missing
