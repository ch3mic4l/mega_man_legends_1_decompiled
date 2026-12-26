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
                   f"{base[:10]}..{head[:10]} at {head[:10]}; lane refs: master {head[:10]}; output `.team/m7-x-r1-formlint.txt`; NOTE: FAILED (non-zero exit status))"]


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
    assert out[-1] == "checksummary: 7 required check(s): 2 retained, 5 missing; 2 output(s) read; 0 failed (non-zero exit or failed closed), 1 inconclusive"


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
    assert code == 1 and out[-1] == "checksummary: 0 required check(s): 0 retained, 0 missing; 0 output(s) read; 0 failed (non-zero exit or failed closed), 0 inconclusive"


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
    assert cs.covers("pytest test_a", "pytest test_b test_a")
    assert not cs.covers("pytest", "pytest test_a")         # one file is a part of the whole suite (m7-evidnamep3afix1)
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


# --- m7-retrotool4 r1 (retro 2026-11-25 #3): exits on their own, one farm identity, memory cap fail-closed -------------------


def hrec(tree, name, check, body, exit=0, rev="", label="", extra=""):
    """A retained output under the record header `checksummary run` writes."""
    (tree / ".team" / name).write_text(f"{cs.HEADER}\n# check: {check}\n# label: {label}\n# command: x\n# rev: {rev}\n# range: \n"
                                       f"# lane refs: master 1111111111\n# dirty: 0\n# exit: {exit}\n{extra}{cs.HEADER_END}\n{body}\n")


def summary(tree, brief):
    (tree / ".team/m7-x-r1-task.md").write_text(brief)
    return run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])


@pytest.mark.parametrize("exit,failed", [(0, 0), (1, 1)])
def test_retrotool4_item1_a_required_checks_exit_counts_on_its_own(tree, exit, failed):
    """Item 1: `make hygiene` has no count; its recorded exit status alone decides. Passing control: exit 0, the summary exits 0.
    Failing control: exit 1, the line carries `NOTE: FAILED` and the summary counts one failed check and exits 1."""
    head = git(tree, "rev-parse", "HEAD")
    hrec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", exit=exit, rev=head)
    code, out = summary(tree, "Checks: `make hygiene`.\n")
    line = next(x for x in out if x.startswith("- make hygiene:"))
    assert ("NOTE: FAILED (non-zero exit status)" in line) == bool(failed), line
    assert f"; {failed} failed (non-zero exit or failed closed)" in out[-1] and "1 missing" in out[-1]   # reportlint: missing
    hrec(tree, "m7-x-r1-reportlint.txt", "reportlint", "reportlint: 0 findings", rev=head)
    code, out = summary(tree, "Checks: `make hygiene`.\n")
    assert code == failed and out[-1].endswith(f"0 missing; 2 output(s) read; {failed} failed (non-zero exit or failed closed), "
                                               "0 inconclusive"), out[-1]


def test_retrotool4_item1_an_unrecorded_exit_is_no_pass(tree):
    """An older plain output answers the check but records no exit status: counted apart, never as passed."""
    (tree / ".team/m7-x-r1-devicelint.txt").write_text("devicelint --range: 0 finding(s)\n")
    code, out = summary(tree, "Checks: devicelint.\n")
    assert "0 failed (non-zero exit or failed closed), 1 inconclusive" in out[-1], out[-1]


@pytest.mark.parametrize("spelling", ["pc-san-test-farm", "make pc-test-farm", "farm-test", "farmtest", "pc-test-farm"])
def test_retrotool4_item2_every_farm_spelling_is_the_farm_check(tree, spelling):
    """Item 2: a run recorded under any farm spelling (`--check`, a hand-written header) answers the brief's farm check; the
    quick farm run is its own check and does not."""
    head = git(tree, "rev-parse", "HEAD")
    assert cs.check_name(spelling) == "farm"
    line = f"pc-functest FARM: PASS (12 checks, 3 function(s); 1 job(s) in group(s) abc123de, 5 s wall, peak 9 MB, rev {head[:12]})"
    hrec(tree, "m7-x-r1-farm-run.txt", spelling, line, rev=head)
    code, out = summary(tree, "Checks: one `make pc-san-test-farm` on the final tip.\n")
    farm = [x for x in out if x.startswith("- farm:")]
    assert len(farm) == 1 and "MISSING" not in farm[0] and "not a check the brief names" not in farm[0], out
    assert cs.check_name("make pc-test-quick-farm") == cs.check_name("pc-test-quick-farm") == "make pc-test-quick-farm"
    quick = line.replace("FARM:", "FARM QUICK:")
    hrec(tree, "m7-x-r1-farm-run.txt", "pc-test-quick-farm", quick, rev=head)
    code, out = summary(tree, "Checks: one `make pc-san-test-farm` on the final tip.\n")
    assert any(x.startswith("- farm: MISSING") for x in out), out


def test_retrotool4_item2_one_farm_run_kept_twice_is_one_row(tree):
    """The same farm run (tested rev and group) retained under two names is printed once, with a note; two runs (two groups) are
    two rows."""
    head = git(tree, "rev-parse", "HEAD")
    line = "pc-functest FARM: PASS (12 checks, 3 function(s); 1 job(s) in group(s) {g}, 5 s wall, peak 9 MB, rev " + head[:12] + ")"
    hrec(tree, "m7-x-r1-farm.txt", "farm", line.format(g="abc123de"), rev=head)
    hrec(tree, "m7-x-r1-pc-san-test-farm.txt", "pc-san-test-farm", line.format(g="abc123de"), rev=head)
    code, out = summary(tree, "Checks: `make pc-test-farm`.\n")
    farm = [x for x in out if x.startswith("- farm:")]
    assert len(farm) == 1 and "the same farm run is retained as `.team/m7-x-r1-pc-san-test-farm.txt` too" in farm[0], out
    # the m7-stgfamsw1 r1 case: a pasted summary file (no header) quoting the same run is that run, kept under the recorded one
    (tree / ".team/m7-x-r1-checksummary.txt").write_text(f"- farm: `pc-san: {line.format(g='abc123de')}` at tip (exit 0)\n")
    code, out = summary(tree, "Checks: `make pc-test-farm`.\n")
    farm = [x for x in out if x.startswith("- farm:")]
    assert len(farm) == 1 and farm[0].startswith("- farm: `pc-functest FARM") and "m7-x-r1-checksummary.txt` too" in farm[0], out
    (tree / ".team/m7-x-r1-checksummary.txt").unlink()
    hrec(tree, "m7-x-r1-pc-san-test-farm.txt", "pc-san-test-farm", line.format(g="fff999aa"), rev=head)
    code, out = summary(tree, "Checks: `make pc-test-farm`.\n")
    assert len([x for x in out if x.startswith("- farm:")]) == 2, out


def test_retrotool4_item2_the_farm_identity_is_its_tested_rev(tree):
    """The farm line's `rev` is the run's revision (the record's HEAD may differ); `+dirty` is noted."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-parse", "HEAD~1")
    line = f"pc-functest FARM: PASS (1 checks, 1 function(s); 1 job(s) in group(s) g1abcdef, 1 s wall, peak 1 MB, rev {base[:12]}+dirty)"
    o = cs.parse_output("x-farm.txt", f"{cs.HEADER}\n# check: farm\n# rev: {head}\n# exit: 0\n{cs.HEADER_END}\n{line}\n", tree)
    assert o["rev"] == base and o["groups"] == ("g1abcdef",) and o["farm_dirty"], o
    assert any("not the recorded HEAD" in n for n in o["notes"]) and any("+dirty" in n for n in o["notes"])


@pytest.mark.parametrize("brief,farm", [("Checks: one make pc-test-farm on the final tip.\n", True),
                                         ("Checks: `make check`; one farm test on the final tip.\n", True),
                                         ("Checks: `make check`. No farm test unless a game or PC source file changed.\n", False)])
def test_retrotool4_item2_a_farm_check_outside_backticks(brief, farm):
    assert any(k == "farm" for k, _c in cs.brief_required(brief)) == farm


@pytest.mark.parametrize("spelling,kind", [("pc-check", "make pc-check"), ("hygiene", "make hygiene"),
                                           ("tests/test_a.py", "pytest test_a"),
                                           ("diff-check", "git diff --check"), ("mergetests-range", "make mergetests-range")])
def test_retrotool4_item2_hand_written_check_names(tree, spelling, kind):
    """The m7-stgfamsw1 r1 headers (`check: pc-check` beside `check: make pc-check`): one check, not one missing and one extra."""
    head = git(tree, "rev-parse", "HEAD")
    hrec(tree, "m7-x-r1-one.txt", spelling, "x", rev=head)
    brief = {"make mergetests-range": f"Checks: `{kind} BASE`.\n", "pytest test_a": "Checks: `tests/test_a.py`.\n"}
    code, out = summary(tree, brief.get(kind, f"Checks: `{kind}`.\n"))
    assert any(x.startswith(f"- {kind}: ") and "MISSING" not in x for x in out), out


MEMCAP_LINES = [("mergetests: 8 xdist workers (-n 8 --dist loadgroup), memory cap 16384 MiB (systemd user scope, MemoryMax)", None),
                ("mergetests: 8 xdist workers (-n 8 --dist loadgroup), no memory cap (MERGETESTS_MEMMAX=0)", None),
                ("mergetests: 8 xdist workers (-n 8 --dist loadgroup), no memory cap (neither systemd-run --user --scope nor "
                 "prlimit works)", "memory cap not established"),
                ("mergetests: SETUP FAILED: no memory cap of 16384 MiB could be set (prlimit --as: probe exit 1); pytest not started",
                 "memory cap not established")]


@pytest.mark.parametrize("line,closed", MEMCAP_LINES, ids=["capped", "explicit-0", "uncapped", "setup-failed"])
def test_retrotool4_item5_an_unset_memory_cap_fails_closed(tree, line, closed):
    """Item 5 (the m7-parpytest1 case): a mergetests run whose asked-for cap was not set failed closed, exit 0 or not; a capped
    run and the explicit MERGETESTS_MEMMAX=0 opt-out pass."""
    head = git(tree, "rev-parse", "HEAD")
    hrec(tree, "m7-x-r1-mergetests.txt", "make mergetests-range", f"{line}\nmergetests: 3 test files passed (12 s)", rev=head)
    o = cs.parse_output(tree / ".team/m7-x-r1-mergetests.txt", (tree / ".team/m7-x-r1-mergetests.txt").read_text(), tree)
    assert (o["failed_closed"] or "").startswith(closed or "@") if closed else o["failed_closed"] is None, o
    assert cs.passed(o) is (closed is None)
    code, out = summary(tree, "Checks: `make mergetests-range BASE=x`.\n")
    assert ("NOTE: FAILED CLOSED" in next(x for x in out if x.startswith("- make mergetests-range:"))) == bool(closed)


@pytest.mark.parametrize("cap", [None, ([], {}, "memory cap 1 MiB (test)")], ids=["no-mechanism", "capped"])
def test_retrotool4_item5_run_mem_max_fails_closed(tree, monkeypatch, cap):
    """`run --mem-max`: with no cap mechanism the command is not started, the record says `failed closed` and the run exits 2;
    with one it runs and passes."""
    monkeypatch.setattr(cs, "mem_cap", lambda size: cap if cap else (None, {}, "systemd-run: not found; prlimit: not found"))
    marker = tree / "started"
    cmd = [sys.executable, "-c", f"open({str(marker)!r}, 'w'); print('pc-check: 3 files compile clean')"]
    code, out = run(["run", "--task", "mml-m7-x-r1", "--check", "make pc-check", "--mem-max", "1M", "--tree", str(tree), "--", *cmd])
    fields, body = cs.read_header((tree / ".team/m7-x-r1-make-pc-check.txt").read_text())
    if cap:
        assert code == 0 and marker.exists() and fields["memory cap"] == "memory cap 1 MiB (test)" and "failed closed" not in fields
    else:
        assert code == 2 and not marker.exists() and fields["exit"] == "2" and "not started" in fields["failed closed"]
        assert "NOTE: FAILED CLOSED" in out[0], out


def test_retrotool4_run_a_failed_closed_output_exits_nonzero(tree):
    """A command that exits 0 but prints an uncapped worker line is recorded as failed closed: `run` exits 1."""
    cmd = [sys.executable, "-c", f"print({MEMCAP_LINES[2][0]!r}); print('mergetests: 3 test files passed (1 s)')"]
    code, out = run(["run", "--task", "mml-m7-x-r1", "--check", "mergetests", "--tree", str(tree), "--", *cmd])
    assert code == 1 and out[0].startswith("- make mergetests-range: `mergetests: 3 test files passed") and "FAILED CLOSED" in out[0]


@pytest.mark.parametrize("kind,mode,noun", [("fakematch", "check", "finding"),
                                           ("devicelint", "range", "finding"),
                                           ("extentlint", "range", "hit")])
@pytest.mark.parametrize("skipped", [None, 0, 71])
@pytest.mark.parametrize("count", [0, 2])
def test_baseline_suffix_retains_only_actual_count(tree, kind, mode, noun, skipped, count):
    from lint_accepted import skipped_note

    suffix = "" if skipped is None else skipped_note(skipped)
    summary = f"{kind} --{mode}: {count} {noun}(s){suffix}"
    path = tree / f".team/m7-x-r1-{kind}.txt"
    path.write_text(summary + "\n")
    output = cs.parse_output(path, path.read_text(), tree)
    assert output["kind"] == kind
    assert output["count"] == count
    assert output["line"] == summary


# --- m7-checksumjob1 r1 (retrodocs2 review P3 1): `record` retains an MJS job's result, read through a fake `mjs` client --------

FAKE_MJS = ROOT / "tests/fixtures/checksummary/fake_mjs.py"


def fake_job(d, jid, rev=None, state="done", exit=0, log="make check: all 12 files byte-identical\n", argv=None, entry_line=True):
    """Write job JID's `mjs status --json` record and its log into D (what tests/fixtures/checksummary/fake_mjs.py serves)."""
    import json
    argv = argv if argv is not None else (["/opt/mml/entry.sh", rev, "bash", "-ec", "make check"] if rev else ["true"])
    job = {"id": jid, "state": state, "active": state not in ("done", "failed", "cancelled"), "exit": exit, "argv": argv,
           "cmd": " ".join(argv), "cwd": "/w", "key": f"mml-x-{jid}", "started": 100.0, "ended": 130.0 if exit is not None else None}
    (d / f"{jid}.json").write_text(json.dumps(job))
    (d / f"{jid}.log").write_text(log + (f"mjs-entry: exit={exit} wall=30s rev={rev}\n" if rev and entry_line else ""))


@pytest.fixture
def mjs(tmp_path, monkeypatch):
    d = tmp_path / "mjs"
    d.mkdir()
    monkeypatch.setenv("FAKE_MJS_DIR", str(d))
    monkeypatch.setenv("CHECKSUMMARY_MJS", f"{sys.executable} {FAKE_MJS}")
    return d


def record(tree, jid, check="make check", *extra):
    return run(["record", "--task", "mml-m7-x-r1", "--check", check, "--mjs-job", jid, "--tree", str(tree), *extra])


def test_record_retains_a_finished_job_like_a_run(tree, mjs):
    """A done job, exit 0, at HEAD (entry.sh's argument): the record `run` would write, with the job's id, state, command and
    log tail; `summary` prints it as the brief's `make check` and counts it passed."""
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "j1", head)
    code, out = record(tree, "j1")
    assert code == 0, out
    fields, body = cs.read_header((tree / ".team/m7-x-r1-make-check.txt").read_text())
    assert (fields["check"], fields["rev"], fields["exit"], fields["mjs job"], fields["mjs state"], fields["mjs rev from"]) == \
        ("make check", head, "0", "j1", "done", "job"), fields
    assert "make check: all 12 files byte-identical" in body and fields["command"].startswith("/opt/mml/entry.sh ")
    assert "`make check: all 12 files byte-identical`" in out[0] and "MJS job j1 done" in out[0], out
    (tree / ".team/m7-x-r1-task.md").write_text("Checks: `make check`.\n")
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    # reportlint (always required) is the one missing check; the job record answers `make check` and passed
    assert out[-1].endswith("1 retained, 1 missing; 1 output(s) read; 0 failed (non-zero exit or failed closed), "
                            "0 inconclusive"), out
    assert any(x.startswith("- make check: `make check: all 12") and "MJS job j1 done" in x for x in out), out


def test_record_refuses_an_unfinished_job(tree, mjs):
    head = git(tree, "rev-parse", "HEAD")
    for state in ("running", "queued", "lost", "cancelled"):
        fake_job(mjs, "j2", head, state=state, exit=None)
        code, out = record(tree, "j2")
        assert code == 2 and out == [] and not (tree / ".team/m7-x-r1-make-check.txt").exists(), (state, out)
    assert record(tree, "nosuch")[0] == 2


def test_record_keeps_a_failed_job_as_a_failure(tree, mjs):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "j3", head, state="failed", exit=1, log="make: *** [check] Error 1\n")
    code, out = record(tree, "j3")
    # m7-checksumjob1fix1: state `failed` fails closed whatever the exit, so the note is FAILED CLOSED
    assert code == 1 and "NOTE: FAILED CLOSED: MJS job j3 is failed (recorded exit 1)" in out[0], out
    (tree / ".team/m7-x-r1-task.md").write_text("Checks: `make check`.\n")
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert code == 1 and "1 failed" in out[-1], out


def test_checksumjob1fix1_a_failed_job_with_exit_0_is_no_pass(tree, mjs):
    """m7-checksumjob1 r1 review P2 #1: MJS marks a job `failed` when it cannot collect its results, exit code 0 or not. `record`
    keeps it failed closed (exit 1) and `summary` counts it failed; a `done` job with exit 0 still passes."""
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "jf", head, state="failed", exit=0)
    code, out = record(tree, "jf")
    assert code == 1 and "FAILED CLOSED: MJS job jf is failed (recorded exit 0)" in out[0], out
    fields, _ = cs.read_header((tree / ".team/m7-x-r1-make-check.txt").read_text())
    assert (fields["mjs state"], fields["exit"]) == ("failed", "0"), fields
    (tree / ".team/m7-x-r1-task.md").write_text("Checks: `make check`.\n")
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert code == 1 and "1 failed" in out[-1] and "MJS job jf is failed" in "\n".join(out), out
    fake_job(mjs, "jf", head, state="done", exit=0)
    assert record(tree, "jf")[0] == 0
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert "0 failed" in out[-1], out


def test_record_needs_a_revision_the_tip_contains(tree, mjs):
    """A job at a commit HEAD does not contain is refused; so is one that names no revision unless --rev gives it (and --rev
    must agree with the revision the job names). An ancestor of HEAD is accepted."""
    base = git(tree, "rev-parse", "HEAD~1")
    git(tree, "checkout", "-q", "-b", "side", base)
    (tree / "a.txt").write_text("side\n")
    git(tree, "commit", "-qam", "side")
    side = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-q", "master")
    fake_job(mjs, "j4", side)
    assert record(tree, "j4")[0] == 2
    fake_job(mjs, "j5", base)
    assert record(tree, "j5")[0] == 0                                   # an ancestor of HEAD
    fake_job(mjs, "j6", None, log="ok\n")
    assert record(tree, "j6")[0] == 2                                   # names no revision
    code, out = record(tree, "j6", "make check", "--rev", "HEAD")
    assert code == 0, out
    fields, _ = cs.read_header((tree / ".team/m7-x-r1-make-check.txt").read_text())
    assert fields["rev"] == git(tree, "rev-parse", "HEAD") and fields["mjs rev from"].startswith("--rev"), fields
    assert record(tree, "j5", "make check", "--rev", "HEAD")[0] == 2     # the job ran at BASE, not --rev HEAD


def test_record_falls_back_to_the_job_list(tree, mjs, monkeypatch):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "j7", head)
    monkeypatch.setenv("FAKE_MJS_NO_STATUS", "1")
    assert record(tree, "j7")[0] == 0


def test_summary_refuses_a_job_record_that_is_unfinished_or_not_in_the_tip(tree, mjs):
    """A hand-edited record whose `mjs state` is not finished is failed closed; so is a good record once HEAD moves to a branch
    that does not contain its revision."""
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "j8", head)
    assert record(tree, "j8")[0] == 0
    (tree / ".team/m7-x-r1-task.md").write_text("Checks: `make check`.\n")
    p = tree / ".team/m7-x-r1-make-check.txt"
    good = p.read_text()
    p.write_text(good.replace("# mjs state: done", "# mjs state: running"))
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert code == 1 and "FAILED CLOSED: MJS job j8 is running" in "\n".join(out), out
    p.write_text(good)
    git(tree, "checkout", "-q", "-b", "other", "HEAD~1")
    code, out = run(["summary", "--task", "mml-m7-x-r1", "--tree", str(tree)])
    assert code == 1 and "does not contain" in "\n".join(out), out


# --- m7-slmjs2 part 3 (slmjs1 Carried 3): `record` on a multi-check gate log reads only the named check's section -------------------

def gate_log(fail=None):
    """A synthetic tools/mjs/gate.py job log of three checks (no game bytes); FAIL the one named FAIL."""
    parts = [("make check", "make check: all 12 files byte-identical"),
             ("pytest tests/test_x.py", "4 passed in 0.50s"),
             ("make mergetests-range", "2978 passed, 3 skipped in 900.00s\nmergetests: 31 test files passed")]
    out = ["mjs-entry: start"]
    for name, text in parts:
        out += [f"gate: >>> {name}", *text.splitlines(),
                f"gate: {name}: FAIL (exit 3)" if name == fail else f"gate: {name}: PASS"]
    out.append(f"gate: {3 - (fail is not None)}/3 passed")
    return "\n".join(out) + "\n"


@pytest.mark.parametrize("check,line,count", [("make check", "make check: all 12 files byte-identical", 12),
                                              ("pytest tests/test_x.py", "4 passed in 0.50s", 4),
                                              ("make mergetests-range", "mergetests: 31 test files passed", 31)])
def test_record_reads_only_its_gate_section(tree, mjs, check, line, count):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "jg", head, log=gate_log())
    code, out = record(tree, "jg", check)
    assert code == 0, out
    path = next(p for p in (tree / ".team").glob("m7-x-r1-*.txt"))
    fields, body = cs.read_header(path.read_text())
    assert fields["gate section"] == check and fields["exit"] == "0", fields
    assert body.splitlines()[0] == f"gate: >>> {check}" and body.splitlines()[-1] == f"gate: {check}: PASS", body
    assert "gate: >>>" not in "\n".join(body.splitlines()[1:]) and "3/3 passed" not in body   # no other check's lines
    o = cs.parse_output(path, path.read_text(), tree)
    assert (o["line"], o["count"]) == (line, count), o
    assert f"`{line}`" in out[0], out


def test_each_gate_label_gets_its_own_line(tree, mjs, monkeypatch):
    """The slmjs1 gap: recording pytest from a gate log that also ran mergetests showed mergetests' 2978; now each check's own.
    Compare only the backticked result text (the line also carries the commit id and job id, which can hold `2978`)."""
    head = "5129783c" + "a" * 32
    monkeypatch.setattr(cs, "git", lambda _tree, *args: head if args[:2] == ("rev-parse", "HEAD") else "" if args[:1] == ("status",) else None)
    monkeypatch.setattr(cs, "resolve", lambda _tree, ref: head if ref in ("HEAD", head) else None)
    monkeypatch.setattr(cs, "is_ancestor", lambda _tree, rev, tip: rev == head and tip == head)
    fake_job(mjs, "jg-2978", head, log=gate_log())
    lines = {}
    for check in ("make check", "pytest tests/test_x.py", "make mergetests-range"):
        code, out = record(tree, "jg-2978", check)
        assert code == 0, out
        lines[check] = out[0]
    pytest_line = lines["pytest tests/test_x.py"]
    assert "2978" in pytest_line
    result = pytest_line.split("`")[1]
    assert result == "4 passed in 0.50s" and "2978 passed" not in result and "2978 passed" not in pytest_line, lines
    assert "31 test files" in lines["make mergetests-range"] and "byte-identical" in lines["make check"], lines
    assert len(set(lines.values())) == 3


@pytest.mark.parametrize("check,why", [("make pc-check", "no `gate: >>> make pc-check` section"),
                                       ("make hygiene", "no `gate: >>> make hygiene` section")])
def test_a_missing_gate_section_is_refused_never_another_checks_line(tree, mjs, check, why):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "jg", head, log=gate_log())
    code, out = record(tree, "jg", check)
    assert code == 2 and out == [] and not list((tree / ".team").glob("m7-x-r1-*.txt")), out


def test_a_gate_section_without_its_result_line_or_twice_is_refused(tree, mjs):
    head = git(tree, "rev-parse", "HEAD")
    cut = gate_log().split("gate: pytest tests/test_x.py: PASS")[0]      # the job ended inside the pytest section
    fake_job(mjs, "jc", head, log=cut, state="failed", exit=137)
    assert record(tree, "jc", "pytest tests/test_x.py")[0] == 2
    twice = gate_log() + "gate: >>> make check\nmake check: all 12 files byte-identical\ngate: make check: PASS\n"
    fake_job(mjs, "jt", head, log=twice)
    assert record(tree, "jt", "make check")[0] == 2
    assert not list((tree / ".team").glob("m7-x-r1-*.txt"))


def test_a_failed_gate_section_records_its_own_exit(tree, mjs):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "jf", head, log=gate_log(fail="pytest tests/test_x.py"), state="failed", exit=1)
    code, out = record(tree, "jf", "pytest tests/test_x.py")
    fields, _ = cs.read_header(next((tree / ".team").glob("m7-x-r1-*.txt")).read_text())
    assert code == 1 and fields["exit"] == "3" and fields["gate section"] == "pytest tests/test_x.py", (fields, out)


def test_a_log_without_gate_markers_is_recorded_whole_as_before(tree, mjs):
    head = git(tree, "rev-parse", "HEAD")
    fake_job(mjs, "jw", head, log="first\nmake check: all 12 files byte-identical\n")
    code, out = record(tree, "jw")
    fields, body = cs.read_header((tree / ".team/m7-x-r1-make-check.txt").read_text())
    assert code == 0 and "gate section" not in fields and body.splitlines()[0] == "first", (fields, body)


# --- m7-stepnames20a: a gate step under another name of a check is held to gate.py's own command ---------------------------------
# gate_red_steps compared a step with gate.py's command only under the exact spelling `make check` (`make pc-check`, `make
# hygiene`, `make mergetests-range`): a hand-made job whose step `check` ran `true` counted. The oracle side here is written out:
# the four names, every spelling check_name folds into them, and gate.py's commands of the four (test_sn_the_written_commands_are
# _gate_pys compares those with gate.steps).
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gate  # noqa: E402
import gateplan  # noqa: E402
import shlex  # noqa: E402

SN_TASK = "m7-x-r1"
SN_JID = "261224-120000-cccccc"
SN_REV = "3" * 40
SN_BASE = "4" * 40
SN_FOUR = ("make check", "make pc-check", "make hygiene", "make mergetests-range")
# every other spelling of the four: each CHECK_ALIASES key that names one of them (test_sn_the_list_holds_every_alias proves
# none is missing), the same with `make ` in front, case and whitespace, and the command forms check_name reads as the check
SN_SPELLINGS = {
    "make check": ["check", "make-check", "make make-check", "make  check", " check ", "Make Check", "CHECK", "MAKE-CHECK",
                   "make check 2>&1", "make check -j4", "nice make check", "make\tcheck"],
    "make pc-check": ["pc-check", "make-pc-check", "make make-pc-check", "Make PC-Check", "PC-CHECK", "tools/pc_check.py",
                      "make pc-check 2>&1"],
    "make hygiene": ["hygiene", "make-hygiene", "make make-hygiene", "Make Hygiene", "HYGIENE", "make hygiene -k"],
    "make mergetests-range": ["mergetests", "mergetests-range", "make-mergetests-range", "make mergetests",
                              "make make-mergetests-range", "Make Mergetests-Range", "MERGETESTS", "tools/orch/mergetests.py"],
}
SN_KEEP = ('>"${TMPDIR:-/tmp}/gate-mergetests.log" 2>&1; rc=$?; '
           "awk '/^mergetests\\| / {print; next} {tail[n++ % 30]=$0} "
           "END {for(i=(n>30?n-30:0);i<n;i++) print tail[i%30]}' "
           '"${TMPDIR:-/tmp}/gate-mergetests.log" || exit 2; exit $rc')
SN_OLD_KEEP = ('>"${TMPDIR:-/tmp}/gate-mergetests.log" 2>&1; rc=$?; grep -E "^mergetests\\| " "${TMPDIR:-/tmp}/gate-mergetests.log" '
           '| head -n 1200 || true; { grep -v -E "^mergetests\\| " "${TMPDIR:-/tmp}/gate-mergetests.log" || true; } | tail -n 30; '
           'exit $rc')
SN_OWN = {"make check": ('f="${TMPDIR:-/tmp}/gate-make-check.log"; make check >"$f" 2>&1; rc=$?; grep -E "^make check: all [0-9]+ '
                         'files" "$f"; tail -n 30 "$f" | grep -v -E "^make check: all [0-9]+ files"; exit $rc'),
          "make pc-check": "make pc-check 2>&1 | tail -n 30", "make hygiene": "make hygiene 2>&1 | tail -n 30",
          "make mergetests-range": f"MERGETESTS_CAP=2700 make mergetests-range BASE={SN_BASE} {SN_KEEP}"}
# a tip gate's steps in gate.py's order (the forger's best case keeps them all)
SN_STEPS = [("make check", SN_OWN["make check"]), ("make pc-check", SN_OWN["make pc-check"]),
            ("make hygiene", SN_OWN["make hygiene"]), ("git diff --check", f"git diff --check {SN_BASE} {SN_REV}"),
            ("claimslint", "echo claimslint"), ("branchclash", "echo branchclash"), ("pytest", "echo pytest"),
            ("make mergetests-range", SN_OWN["make mergetests-range"])]


def sn_job(checks, red=("branchclash",), kind="tip", rev=SN_REV, legacy=False):
    """(job, log, plan line) of a one-job gate with CHECKS [(name, command)] as gate.py would submit it, its plan id rebuilt
    for exactly these commands (a forger computes it the same way), a whole log, ended failed exit 1 by the RED steps."""
    body = gate.script(checks, legacy=legacy)
    head = gateplan.header(gateplan.plan_id(SN_TASK, kind, rev, [("single", body)]), SN_TASK, kind, rev, "single")
    argv = ["./game/entry.sh", rev, "bash", "-c", "set -o pipefail\n" + gate.script(checks, head, legacy=legacy)]
    job = {"id": SN_JID, "key": "K", "state": "failed", "exit": 1, "active": False, "argv": argv, "cmd": shlex.join(argv),
           "cwd": "/w", "started": 1.0, "ended": 2.0}
    out = [f"mjs-entry: rev={rev} cpus=4 uid=1000", head]
    for name, _c in checks:
        out += [f"gate: >>> {name}", "ok", f"gate: {name}: FAIL (exit 1)" if name in red else f"gate: {name}: PASS"]
    out += [f"gate: {sum(n not in red for n, _c in checks)}/{len(checks)} passed", f"mjs-entry: exit=1 wall=5s rev={rev}"]
    return job, "\n".join(out) + "\n", head


def sn_renamed(old, new, cmd=None):
    """SN_STEPS with step OLD named NEW (and running CMD when given)."""
    return [(new if n == old else n, (cmd if cmd is not None else c) if n == old else c) for n, c in SN_STEPS]


def test_sn_check_name_answers_each_of_the_four_with_itself():
    """Brief item 1: the keys of gate_red_steps' dictionary have to be check_name's answer for them."""
    assert [cs.check_name(n) for n in SN_FOUR] == list(SN_FOUR)


def test_sn_the_list_holds_every_alias_of_the_four():
    """Every CHECK_ALIASES key check_name folds into one of the four is in SN_SPELLINGS (a new alias fails here), and every
    spelling listed is one check_name folds into its row (else the case would test nothing)."""
    for key, value in cs.CHECK_ALIASES.items():
        if value in SN_FOUR:
            assert key in SN_SPELLINGS[value], (key, value)
    for value, spellings in SN_SPELLINGS.items():
        for s in spellings:
            assert cs.check_name(s) == value, (s, value)


def test_sn_the_written_commands_are_gate_pys(monkeypatch):
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: True)
    monkeypatch.setattr(gate, "has_guard", lambda rev: False)
    got = dict(gate.steps("tip", SN_TASK, SN_BASE, SN_REV, ["tests/test_x.py"], [("mml1-2.0", "c" * 40)], []))
    assert {n: got[n] for n in SN_FOUR} == SN_OWN


def test_sn_historical_filter_still_requires_the_make_exit_status():
    name = "make mergetests-range"
    old = SN_OWN[name].replace(SN_KEEP, SN_OLD_KEEP)
    job, log, head = sn_job(sn_renamed(name, name, old))
    assert cs.gate_red_steps(job, log, SN_REV, head) == (["branchclash"], None)
    job, log, head = sn_job(sn_renamed(name, name, old.replace("exit $rc", "exit 0")))
    assert cs.gate_red_steps(job, log, SN_REV, head)[0] is None


def test_sn_the_forged_check_true_job_is_refused():
    """The carried finding: gate.py's script, every step of a tip gate, but `make check` named `check` and running `true`; the
    plan id rebuilt for it, a whole log, failed exit 1 only by branchclash. At 21408e9cde it counted (["branchclash"], None)."""
    job, log, head = sn_job(sn_renamed("make check", "check", "true"))
    assert "run check true" in job["argv"][4]
    got, why = cs.gate_red_steps(job, log, SN_REV, head)
    assert got is None and "its step(s) check do not run gate.py's command of that name" in why, (got, why)
    # the control: the same job with gate.py's name and command counts
    job, log, head = sn_job(SN_STEPS)
    assert cs.gate_red_steps(job, log, SN_REV, head) == (["branchclash"], None)


def test_sn_the_forged_job_end_to_end_through_the_record(tree, monkeypatch):
    """`checksummary.py record --check 'make check' --mjs-job` of the forged job (the record finds the section `check`: one
    name of make check): the record names no counted red step and fails closed with the refusal; gate.py's own job through
    the same path counts."""
    tip = git(tree, "rev-parse", "HEAD")
    for steps, counted in ((sn_renamed("make check", "check", "true"), False), (SN_STEPS, True)):
        job, log, _head = sn_job([(n, c.replace(SN_REV, tip)) for n, c in steps], rev=tip)
        monkeypatch.setattr(cs, "mjs_job", lambda jid, job=job: job)
        monkeypatch.setattr(cs, "mjs_out", lambda *a, log=log: log)
        assert cs.main(["record", "--task", SN_TASK, "--check", "make check", "--mjs-job", SN_JID, "--tree", str(tree)]) == 1
        p = cs.record_path(tree, SN_TASK, "make check")
        o = cs.parse_output(p, p.read_text(), tree, None)
        assert cs.passed(o) is False
        if counted:
            assert o["gate_red"] == ["branchclash"] and "red only by branchclash" in o["failed_closed"]
        else:
            assert o["gate_red"] == [] and "do not run gate.py's command of that name" in o["failed_closed"], o
            assert "red only by" not in o["failed_closed"]


@pytest.mark.parametrize("check,spelling", [(k, s) for k, ss in SN_SPELLINGS.items() for s in ss])
def test_sn_every_alias_forged_refused_end_to_end_through_record_and_reportlint(tree, monkeypatch, check, spelling):
    """Repair 1 end-to-end: every alias of make check, pc-check, hygiene and mergetests-range running `true` is refused
    through `checksummary.py record` and never lifted by a branchclash `Gate ruling:` line in reportlint."""
    import reportlint  # noqa: PLC0415
    tip = git(tree, "rev-parse", "HEAD")
    steps = [(n, c.replace(SN_REV, tip)) for n, c in sn_renamed(check, spelling, "true")]
    job, log, _head = sn_job(steps, rev=tip)
    monkeypatch.setattr(cs, "mjs_job", lambda jid, job=job: job)
    monkeypatch.setattr(cs, "mjs_out", lambda *a, log=log: log)
    rc = cs.main(["record", "--task", SN_TASK, "--check", check, "--mjs-job", SN_JID, "--tree", str(tree)])
    p = cs.record_path(tree, SN_TASK, check)
    if spelling != spelling.rstrip():
        assert rc == 2 and not p.exists()
        return
    assert rc == 1
    o = cs.parse_output(p, p.read_text(), tree, None)
    assert cs.passed(o) is False and o["gate_red"] == []
    assert "do not run gate.py's command of that name" in o["failed_closed"]
    ruling = (f'Gate ruling: MJS {SN_JID} step branchclash: orchestrator 2026-12-23 19:20, '
              f'"a tip gate red only by claimslint, branchclash or surplus mergeloss reasons counts, no repeats"\n')
    runs = reportlint.Runs(tree, SN_TASK, ruling, (tip, tip), tip)
    assert not any(cs.passed(x) for x in runs.outs if x["kind"] == check)


def test_sn_duplicate_alias_refused_end_to_end_through_record(tree, monkeypatch):
    """Repair 1 end-to-end: a gate naming one check twice under two spellings is refused through `checksummary.py record`."""
    tip = git(tree, "rev-parse", "HEAD")
    steps = [(n, c.replace(SN_REV, tip)) for n, c in SN_STEPS] + [("check", SN_OWN["make check"])]
    job, log, _head = sn_job(steps, rev=tip)
    monkeypatch.setattr(cs, "mjs_job", lambda jid, job=job: job)
    monkeypatch.setattr(cs, "mjs_out", lambda *a, log=log: log)
    assert cs.main(["record", "--task", SN_TASK, "--check", "make check", "--mjs-job", SN_JID, "--tree", str(tree)]) == 1
    p = cs.record_path(tree, SN_TASK, "make check")
    o = cs.parse_output(p, p.read_text(), tree, None)
    assert cs.passed(o) is False and o["gate_red"] == [] and "names a check twice" in o["failed_closed"]


@pytest.mark.parametrize("check,spelling", [(k, s) for k, ss in SN_SPELLINGS.items() for s in ss])
def test_sn_every_other_spelling_is_held_to_gate_pys_command(check, spelling):
    """Brief item 3: each spelling of each of the four, running `true`, is refused; running gate.py's command of that check
    it is no forgery of the command (it reaches the script comparison: gate.py's script of these names counts)."""
    job, log, head = sn_job(sn_renamed(check, spelling, "true"))
    got, why = cs.gate_red_steps(job, log, SN_REV, head)
    assert got is None and "do not run gate.py's command of that name" in why and spelling in why, (got, why)
    job, log, head = sn_job(sn_renamed(check, spelling))
    assert cs.gate_red_steps(job, log, SN_REV, head) == (["branchclash"], None)


@pytest.mark.parametrize("check", SN_FOUR)
@pytest.mark.parametrize("how", ["exact and alias", "two aliases", "alias first"])
def test_sn_two_spellings_of_one_check_in_one_job_are_refused(check, how):
    """Brief item 2: two steps whose names mean the same check, both running gate.py's command, are refused as a check named
    twice, as two equal names are."""
    a, b = SN_SPELLINGS[check][0], SN_SPELLINGS[check][1]
    extra = {"exact and alias": (check, a), "two aliases": (a, b), "alias first": (a, check)}[how]
    steps = [(n, c) for n, c in SN_STEPS if n != check]
    steps = [(extra[0], SN_OWN[check]), *steps, (extra[1], SN_OWN[check])]
    job, log, head = sn_job(steps)
    got, why = cs.gate_red_steps(job, log, SN_REV, head)
    assert got is None and "names a check twice" in why and check in why, (got, why)


def test_sn_real_gate_py_jobs_of_each_kind_are_judged_as_before(monkeypatch):
    """Brief item 3, last case: gate.py's own steps for tip and final gates (every step, an `--also` lint and a pytest
    file, legacy script form too) still count; a commit gate is refused for its kind, as before (not as a forgery)."""
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: True)
    monkeypatch.setattr(gate, "has_guard", lambda rev: True)
    monkeypatch.setattr(gate, "is_merge", lambda rev: True)
    files = ["tests/test_x.py", "config/a.yaml", "tools/a.py", "src/pc/functest/a.c"]
    also = ["tools/formlint.py --range A..B", "tools/formlint.py --unit x", ".venv/bin/python -m pytest tests/test_y.py"]
    for kind in ("tip", "final"):
        for legacy in (False, True):
            steps = gate.steps(kind, SN_TASK, SN_BASE, SN_REV, files, [("mml1-2.0", "c" * 40), ("lane1", "d" * 40)],
                               also)
            names = [n for n, _c in steps]
            assert set(SN_FOUR) <= set(names) and "branchclash" in names, names
            job, log, head = sn_job(steps, legacy=legacy, kind=kind)
            assert cs.gate_red_steps(job, log, SN_REV, head) == (["branchclash"], None), (kind, legacy)
    steps = gate.steps("commit", SN_TASK, SN_BASE, SN_REV, files, [], ["tools/formlint.py --range A..B"])
    job, log, head = sn_job(steps, red=("make check",), kind="commit")
    got, why = cs.gate_red_steps(job, log, SN_REV, head)
    assert got is None and "one-job tip or final gate" in why


def test_sn_the_recorded_real_gates_are_judged_as_before():
    """The four recorded MJS gates (tests/data/gatesteps_real.json): the two red only by an accepted step still count."""
    import json  # noqa: PLC0415
    real = json.loads((ROOT / "tests" / "data" / "gatesteps_real.json").read_text())
    want = {"vkread": ["claimslint"], "distvk": ["branchclash"], "mergetests_red": None, "timeout": None}
    for name, red in want.items():
        r = real[name]
        got, why = cs.gate_red_steps(r["job"], "\n".join(r["gate_lines"]) + "\n", r["job"]["argv"][1])
        assert got == red and ("not gate.py's" not in (why or "")) and ("twice" not in (why or "")), (name, got, why)


def test_sn_random_names_agree_with_an_independent_rule():
    """Twin run, fixed seeds: a tip gate whose steps get random names (the four's spellings, other names, odd strings) and,
    sometimes, `true` for a command. The oracle is written here: a job counts exactly when no spelling of one of the four
    (SN_SPELLINGS, the four themselves) runs another command than gate.py's of that check and no two steps spell one check.
    The first differing case is printed."""
    import random  # noqa: PLC0415
    spelled = {s: k for k, ss in SN_SPELLINGS.items() for s in ss} | {k: k for k in SN_FOUR}
    others = ["lint", "formlint", "check-x", "pc check", "makecheck", "make checks", "hygiene2", "make pc-check-help",
              "make 'check", "tools/x/check.py", "pytest (code)", "functest objects", "make expected", "git diff --check"]
    seen = {True: 0, False: 0}
    for seed in range(500):
        rng = random.Random(seed)
        steps, used = [], set()
        for name, cmd in SN_STEPS:
            if name == "branchclash" or rng.random() < 0.5:
                new = name
            else:
                new = rng.choice([*spelled, *others])
            if new in used:
                new = name if name not in used else f"x{seed}-{len(steps)}"
            used.add(new)
            steps.append((new, "true" if rng.random() < 0.15 else (SN_OWN.get(spelled.get(new)) or cmd)))
        if len({n for n, _c in steps}) != len(steps):
            continue
        kinds = [spelled[n] for n, _c in steps if n in spelled]
        want = len(set(kinds)) == len(kinds) and all(c == SN_OWN[spelled[n]] for n, c in steps if n in spelled)
        job, log, head = sn_job(steps)
        got, why = cs.gate_red_steps(job, log, SN_REV, head)
        assert (got == ["branchclash"]) == want, (seed, steps, got, why)
        seen[want] += 1
    assert seen[True] >= 50 and seen[False] >= 50, seen


SN_MT = f"make mergetests-range BASE={SN_BASE}"


@pytest.mark.parametrize("also", [SN_MT, SN_MT[:-30], "make mergetests-range BASE=mml1-2.0", f"MERGETESTS_CAP=2400 {SN_MT}",
                                  f"{SN_MT} 2>&1 | tail -15 | cut -c1-400", "make hygiene 2>&1 | tail -n 5", "make check 2>&1",
                                  "make pc-check | tail -n 3", "tools/pc/pc_check.py",
                                  "./tools/pc/pc_check.py 2>&1 | tail -n 10", ".venv/bin/python tools/pc/pc_check.py",
                                  "nice -n 7 make check", "nice make check", "nice -10 make hygiene",
                                  "nice --adjustment=5 make pc-check", f"tools/orch/mergetests.py --base {SN_BASE}"])
@pytest.mark.parametrize("side", [None, "5" * 40])
@pytest.mark.parametrize("kind", ["tip", "final"])
def test_sn_a_real_gates_also_run_of_a_check_still_counts(monkeypatch, also, side, kind):
    """gate.py's own steps with `--also ALSO` (the forms of real gates, MJS 261217-025303-a803d1, 261223-070918-b7fdd7,
    plus `tools/pc/pc_check.py` with gate.pair's interpreter expansion and status-preserving `nice` wrappers), also in
    a side-merge range (an export line before the command): an extra run beside gate.py's own step, never a second spelling."""
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: True)
    monkeypatch.setattr(gate, "has_guard", lambda rev: False)
    steps = gate.steps(kind, SN_TASK, SN_BASE, SN_REV, ["tests/test_x.py"], [("mml1-2.0", "c" * 40)], [also], side=side)
    assert also in dict(steps) and "make mergetests-range" in dict(steps)
    job, log, head = sn_job(steps, kind=kind)
    assert cs.gate_red_steps(job, log, SN_REV, head) == (["branchclash"], None)
    # that run red: a check's failure is never accepted
    job, log, head = sn_job(steps, red=("branchclash", also), kind=kind)
    got, why = cs.gate_red_steps(job, log, SN_REV, head)
    assert got is None and "are never accepted" in why, (got, why)


def test_sn_a_real_gate_without_its_own_mergetests_step_counts_with_the_also_run_of_a_sha(monkeypatch):
    """A range without config/ or tests/ (MJS 261222-051713-86c8cf): `--also` is the only run; its BASE has to be a sha."""
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: False)
    monkeypatch.setattr(gate, "has_guard", lambda rev: False)
    for also, counts in ((SN_MT, True), (f"MERGETESTS_CAP=2700 {SN_MT}", True), ("make mergetests-range BASE=HEAD", False),
                         (f"tools/orch/mergetests.py --base {SN_BASE}", True), ("tools/orch/mergetests.py --base HEAD", False)):
        steps = gate.steps("tip", SN_TASK, SN_BASE, SN_REV, ["tools/a.py"], [("mml1-2.0", "c" * 40)], [also])
        assert "make mergetests-range" not in dict(steps)
        job, log, head = sn_job(steps)
        got, why = cs.gate_red_steps(job, log, SN_REV, head)
        assert (got == ["branchclash"]) is counts and (counts or "do not run gate.py's command" in why), (also, got, why)


@pytest.mark.parametrize("name,cmd", [
    (SN_MT, "true"), (SN_MT, f"{SN_MT} || true"), (SN_MT, f"true\n{SN_MT}"), (SN_MT, f"{SN_MT}\ntrue"),
    (SN_MT, f"export MML_RANGE_INTEGRATION=x; true\n{SN_MT}"), (SN_MT, f"make mergetests-range BASE={SN_REV}"),
    ("tools/pc/pc_check.py", "true"), ("tools/pc/pc_check.py", "tools/pc/pc_check.py"),
    ("nice -n 7 make check", "true"), ("nice -n 7 make check", "nice -n 7 make check || true"),
    ("tools/pc/pc_check.py --lint-only", ".venv/bin/python tools/pc/pc_check.py --lint-only"),
    ("tools/pc/pc_check.py || true", ".venv/bin/python tools/pc/pc_check.py || true"),
    *[(c, c) for c in ("make check || true", "make check 2>&1 | true", "make check -n", "make check\ntrue",
                       "make hygiene | tail -n 3 || true", "make pc-check -k", f"{SN_MT} -n", f"{SN_MT} || true",
                       "nice -n 7 make check -n", "nice -n 7 make check || true", "nice -n foo make check",
                       "make mergetests-range")]])
def test_sn_the_nearest_steps_that_are_no_also_run_are_refused(name, cmd):
    """The exception's nearest refused cases, beside gate.py's own four steps: a command that is not gate.pair(name), or a
    name that is not a plain run of the target (its failure hidden, nothing run, no BASE, unsupported flags)."""
    job, log, head = sn_job([*SN_STEPS, (name, cmd)])
    assert cs.gate_red_steps(job, log, SN_REV, head)[0] is None
    # and in place of gate.py's own step a plain run of the check (or nice / tool wrapper) is still not gate.py's command
    for check, repl, rcmd in (("make check", "make check 2>&1", "make check 2>&1"),
                              ("make check", "nice -n 7 make check", "nice -n 7 make check"),
                              ("make pc-check", "make pc-check 2>&1", "make pc-check 2>&1"),
                              ("make pc-check", "tools/pc/pc_check.py", ".venv/bin/python tools/pc/pc_check.py"),
                              ("make hygiene", "make hygiene 2>&1", "make hygiene 2>&1")):
        job, log, head = sn_job(sn_renamed(check, repl, rcmd))
        got, why = cs.gate_red_steps(job, log, SN_REV, head)
        assert got is None and "do not run gate.py's command of that name" in why, (check, repl, got, why)
