"""tools/mjs/revlint_job.py: the reviewer range-lint batch, one MJS job per review, collected into a file (m7-revlintbatch1).

Fake git trees in tmp dirs and a fake `run_cmd` (no MJS, no run.py): every contract item of the task's brief has a test here (MML side)
or in Servbot's tests/test_prereview.py (dispatch side)."""
import json
import re
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/mjs")]

import revlint_job as rj  # noqa: E402

JOB = "261216-101010-abc123"


def git(tree, *args):
    return subprocess.check_output(["git", *args], cwd=tree, text=True).strip()


@pytest.fixture
def tree(tmp_path):
    t = tmp_path / "lane"
    t.mkdir()
    git(t, "init", "-q", "-b", "lane")
    git(t, "config", "user.email", "t@t")
    git(t, "config", "user.name", "t")
    (t / "docs").mkdir()
    (t / "docs/a.md").write_text("a\n")
    git(t, "add", ".")
    git(t, "commit", "-qm", "base")
    base = git(t, "rev-parse", "HEAD")
    (t / "docs/a.md").write_text("b\n")
    git(t, "commit", "-qam", "tip")
    tip = git(t, "rev-parse", "HEAD")
    (t / "src").mkdir()
    (t / "src/x.c").write_text("int x;\n")
    git(t, "add", ".")
    git(t, "commit", "-qm", "fix round")
    fix = git(t, "rev-parse", "HEAD")
    return t, base, tip, fix


def log_for(sections, end=True, build="no"):
    out = ["mjs header noise"] + ([f"revlint: plan base=b head=h build={build}"] if build else [])
    for name, rc, lines in sections:
        out += [f"revlint: >>> {name}", *lines, f"revlint: <<< {name} exit={rc}"]
    return "\n".join(out + (["revlint: end"] if end else [])) + "\n"


ALL_CLEAN = [(n, 0, [f"{n}: 0 findings"]) for n, _ in rj.LINTS]


def plan_of(argv):
    """(base, head) of the job script a run.py argv submits (its `revlint: plan` line)."""
    return re.search(r"revlint: plan base=(\S+) head=(\S+)", argv[-1]).groups()


class FakeMJS:
    """run_cmd stand-in: records every argv; run.py prints a job id; mjs wait/status/logs answer as set. The log's placeholder plan
    (`base=b head=h`, log_for) becomes the submitted job's own plan, as a real job's log would print it."""

    def __init__(self, wait_rc=0, state="done", log=None, submit=None):
        self.calls, self.wait_rc, self.state, self.log = [], wait_rc, state, log if log is not None else log_for(ALL_CLEAN)
        self.submit = submit or (lambda argv: (0, f"mjs-submit: rev=x\n{JOB}\n", ""))
        self.out_at_wait = None

    def __call__(self, argv, timeout=None):
        self.calls.append(list(argv))
        if argv[1:2] and argv[1].endswith("run.py"):
            b, h = plan_of(argv)
            self.log = self.log.replace("revlint: plan base=b head=h ", f"revlint: plan base={b} head={h} ")
            return self.submit(argv)
        if argv[:2] == ["mjs", "wait"]:
            self.out_at_wait = self.out.read_text() if self.out else None
            return self.wait_rc, "", ""
        if argv[:2] == ["mjs", "status"]:
            return 0, json.dumps({"state": self.state, "reason": None if self.state == "done" else "exit code 137"}), ""
        if argv[:2] == ["mjs", "logs"]:
            return 0, self.log, ""
        raise AssertionError(argv)

    def submits(self):
        return [c for c in self.calls if c[1:2] and c[1].endswith("run.py")]


def run(monkeypatch, tmp_path, fake, *args):
    out = tmp_path / "reviewlint" / "mml-m7-x-r1-review.rangelint.txt"
    fake.out = out
    monkeypatch.setattr(rj, "run_cmd", fake)
    rc = rj.main([*args, "--out", str(out), "--review", "mml-m7-x-r1-review"])
    return rc, out


def report(tmp_path, text):
    p = tmp_path / "m7-x-r1-report.md"
    p.write_text(text)
    return p


# --- item 1: the range the review brief names (the report's review range); HEAD the coder's tip at dispatch; a fix round its own range -----

def test_item1_range_is_the_reports_review_range_resolved_to_full_shas(tree, tmp_path):
    t, base, tip, _fix = tree
    r = report(tmp_path, f"Worktree: {t}, branch lane, tip {tip[:10]}\n\nReview range: `{base[:10]}..{tip[:10]}`\n")
    assert rj.review_range(t, r) == (base, tip)


def test_item1_a_prose_review_range_line_is_read_like_reportlint_reads_it(tree, tmp_path):
    t, base, tip, _fix = tree
    r = report(tmp_path, f"summary\nThe review range is {base[:10]}..{tip[:10]}.\n")
    assert rj.review_range(t, r) == (base, tip)


def test_item1_a_fix_round_lints_the_fix_rounds_range_only(tree, tmp_path):
    t, _base, tip, fix = tree
    r = report(tmp_path, f"Review range: {tip[:10]}..{fix[:10]}\n")
    assert rj.review_range(t, r) == (tip, fix)


def test_item1_head_written_as_a_name_is_the_tip_at_dispatch(tree, tmp_path):
    t, base, _tip, fix = tree
    r = report(tmp_path, f"Review range: {base[:10]}..HEAD\n")
    assert rj.review_range(t, r) == (base, fix)


def test_item1_explicit_ends_win_over_the_report(tree, tmp_path):
    t, base, tip, fix = tree
    r = report(tmp_path, f"Review range: {base}..{fix}\n")
    assert rj.review_range(t, r, base=tip, head=fix) == (tip, fix)


# --- item 2: one keyed job per review + HEAD; farm-first route --------------------------------------------------------------------------

def test_item2_one_submit_keyed_by_review_and_head_on_the_code_portable_route(tree, tmp_path, monkeypatch):
    t, base, tip, _fix = tree
    fake = FakeMJS()
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", tip)
    assert rc == 0
    [argv] = fake.submits()
    assert argv[2] == tip and "--code-portable" in argv and "--home-only" not in argv and "--portable" not in argv
    assert argv[argv.index("--key") + 1] == f"mml-revlint-mml-m7-x-r1-review-{base}-{tip}"
    assert argv[argv.index("-c") + 1] == "2" and argv[argv.index("-t") + 1] == "30m"     # docs-only range: lints only, no build
    assert argv[argv.index("--priority") + 1] == "60"
    assert f"route code-portable" in out.read_text()


def test_item2_a_re_dispatch_with_the_same_head_reuses_the_key(tree, tmp_path, monkeypatch):
    t, base, tip, fix = tree
    keys = []
    for head in (tip, tip, fix):
        fake = FakeMJS()
        run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", head)
        argv = fake.submits()[0]
        keys.append(argv[argv.index("--key") + 1])
    assert keys[0] == keys[1] and keys[2] != keys[0]


def test_item2_no_snapshot_falls_back_to_the_plain_route_with_the_same_key(tree, tmp_path, monkeypatch):
    t, base, tip, _fix = tree

    def submit(argv):
        if "--code-portable" in argv:
            return 1, "", "run.py: code-only snapshot missing for abc (no revision or split snapshot); produce one"
        return 0, JOB + "\n", ""
    fake = FakeMJS(submit=submit)
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", tip)
    a, b = fake.submits()
    assert rc == 0 and "--code-portable" in a and "--code-portable" not in b
    assert a[a.index("--key") + 1] == b[b.index("--key") + 1]
    assert "route plain (--game-data) after: no code-only snapshot" in out.read_text()


def test_inline_snapshot_fallback_reports_actual_route_once(tree, tmp_path, monkeypatch):
    t, base, tip, _fix = tree
    fake = FakeMJS(submit=lambda argv: (0, JOB + "\n", f"mjs-submit: no code-only snapshot for {tip}"))
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", tip)
    assert rc == 0 and len(fake.submits()) == 1
    assert "route plain after: no code-only snapshot" in out.read_text()


def test_item2_the_job_builds_only_when_the_range_changes_code(tree, tmp_path, monkeypatch):
    t, base, tip, fix = tree
    fake = FakeMJS()
    run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", tip, "--head", fix)
    argv = fake.submits()[0]
    assert argv[argv.index("-c") + 1] == "4" and argv[argv.index("-m") + 1] == "8G"     # a code range: sized for the build
    assert not rj.needs_build(t, base, tip) and rj.needs_build(t, tip, fix)
    assert "revlint: >>> code build" not in rj.job_body(base, tip, False)
    body = rj.job_body(tip, fix, True)
    assert "ninja" in body and body.index("code build") < body.index("tablecheck")
    # the plain route has no build.ninja: configure.py writes it first (live proof 261216-091105-875766)
    assert "[ -f build.ninja ] || .venv/bin/python configure.py --version us" in body and body.index("configure.py") < body.index("ninja -j")


def test_item2_the_job_script_runs_exactly_the_lean_review_lints_and_every_one_runs(tree):
    _t, base, tip, _fix = tree
    body = rj.job_body(base, tip, False)
    for frag in (f"tools/extentlint.py --range {base} {tip}", f"tools/xdeclcheck.py --base {base} --head {tip}",
                 f"tools/devicelint.py --range {base} {tip}", f"tools/tablecheck.py --range {base} {tip}",
                 f"tools/routelint.py --range {base} {tip}", f"git diff --check {base} {tip}",
                 f"tools/mergeloss.py --range {base}..{tip} 2>&1;"):
        assert frag in body
    assert "set -e" not in body and body.rstrip().endswith("exit 0")
    # the script really runs: each lint between its markers, a failing one does not stop the next (stand-in commands)
    fake = body.replace(".venv/bin/python tools/extentlint.py", "sh -c 'echo hit; exit 1' x").replace(
        ".venv/bin/python tools/", "echo ")
    done = subprocess.run(["bash", "-c", fake], cwd=_t, capture_output=True, text=True)
    found, end = rj.parse(done.stdout)
    assert end and done.returncode == 0 and set(found) == {n for n, _ in rj.LINTS}
    assert found["extentlint"] == (1, ["hit"]) and found["git diff --check"][0] == 0


def test_mergeloss_leaves_out_the_integration_side(tree, monkeypatch):
    t, base, tip, _fix = tree
    assert rj.integration_side(t, base, tip) == ""                                      # the range merged nothing in
    monkeypatch.setattr(rj.rangebase, "integration_parent", lambda *a: "c" * 40 if a == (t, base, tip) else None)
    body = rj.job_body(base, tip, False, rj.integration_side(t, base, tip))
    assert f"tools/mergeloss.py --range {base}..{tip} --integration {'c' * 40} 2>&1;" in body
    for error in (OSError("x"), subprocess.CalledProcessError(128, "git"), RuntimeError("x")):
        def fail(*_a, e=error):
            raise e
        monkeypatch.setattr(rj.rangebase, "integration_parent", fail)
        assert rj.integration_side(t, base, tip) == ""                                  # unknown: every merge is read


@pytest.mark.parametrize("rc, lines, want", [(0, ["mergeloss: 1 merge(s) read"], "clean"), (1, ["mergeloss: x"], "findings"),
                                             (3, ["mergeloss: GAP: x"], None), (2, ["usage"], None),
                                             (1, ["Traceback (most recent call last):"], None)])
def test_mergeloss_exits_read_as_verdicts(rc, lines, want):
    assert rj.verdict("mergeloss", rc, lines) == want


# --- item 3: collected per-lint exit + lines, tail-bounded; PENDING with the job id while it runs ----------------------------------------

def test_item3_pending_with_the_job_id_while_the_job_runs_then_collected(tree, tmp_path, monkeypatch):
    t, base, tip, _fix = tree
    long = [f"src/x.c:{i}: LINT thing" for i in range(100)]
    log = log_for([("extentlint", 1, long)] + ALL_CLEAN[1:])
    fake = FakeMJS(log=log)
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", tip)
    assert rc == 0
    assert f"state: PENDING: MJS job {JOB}" in fake.out_at_wait and "\nexit: " not in fake.out_at_wait and "\njob: " not in fake.out_at_wait
    text = out.read_text()
    assert "state: COLLECTED" in text and f"MJS job: {JOB}" in text and f"range: {base}..{tip}" in text
    assert "extentlint: exit 1 (findings)" in text and "xdeclcheck: exit 0 (clean)" in text and "git diff --check: exit 0 (clean)" in text
    assert f"[{100 - rj.TAIL} lines cut; the first {100 - rj.TAIL} of 100" in text
    assert "src/x.c:99: LINT thing" in text and "src/x.c:39: LINT thing" not in text and "MJS GAP" not in text


def test_item3_servbot_reads_the_job_id_from_stdout(tree, tmp_path, monkeypatch, capsys):
    t, base, tip, _fix = tree
    rc, _out = run(monkeypatch, tmp_path, FakeMJS(), "--tree", str(t), "--base", base, "--head", tip)
    import re
    assert rc == 0 and re.search(r"revlint-job: MJS job (\S+)", capsys.readouterr().out).group(1) == JOB   # config/servbot.yaml's `job`


def test_item3_git_diff_check_output_is_findings(tree):
    text, gaps = rj.collect(log_for([("git diff --check", 2, ["docs/a.md:1: trailing whitespace."])] +
                                    [x for x in ALL_CLEAN if x[0] != "git diff --check"]))
    assert "git diff --check: exit 2 (findings)" in text and not gaps


# --- fix1 (m7-revlintbatch1fix1, review P2 2): only a lint's own findings exit is findings; fatal/usage/signal/crash exits are gaps -------

def others(name):
    return [x for x in ALL_CLEAN if x[0] != name]


def test_fix1_git_diff_check_exit_128_fatal_is_an_mjs_gap_not_findings():
    text, gaps = rj.collect(log_for([("git diff --check", 128, ["fatal: bad object 0123456789abcdef0123456789abcdef01234567"])]
                                    + others("git diff --check")))
    assert "git diff --check: exit 128 (findings)" not in text
    assert gaps == ["MJS GAP: git diff --check: exit 128, no verdict (a fatal, usage, signal or setup error in the job): run it yourself"]


@pytest.mark.parametrize("rc", [1, 129, -9, 137])
def test_fix1_git_diff_check_only_exit_2_is_findings(rc):
    text, gaps = rj.collect(log_for([("git diff --check", rc, ["docs/a.md:1: trailing whitespace."])] + others("git diff --check")))
    assert "(findings)" not in text and len(gaps) == 1 and gaps[0].startswith(f"MJS GAP: git diff --check: exit {rc}, no verdict")


@pytest.mark.parametrize("name,lines", [
    ("routelint", ["routelint: git log --format=%H a..b: fatal: bad revision 'a..b'"]),     # its SystemExit: exit 1 like its findings
    ("devicelint", ["Traceback (most recent call last):", '  File "tools/devicelint.py", line 1', "KeyError: 'x'"]),
    ("extentlint", ["fatal: bad object deadbeef"]),
])
def test_fix1_a_python_lint_exit_1_that_is_a_crash_is_a_gap_not_findings(name, lines):
    text, gaps = rj.collect(log_for([(name, 1, lines)] + others(name)))
    assert f"{name}: exit 1 (findings)" not in text and len(gaps) == 1 and gaps[0].startswith(f"MJS GAP: {name}: exit 1, no verdict")


def test_fix1_a_python_lint_exit_1_with_findings_is_still_findings():
    text, gaps = rj.collect(log_for([("routelint", 1, ["docs/route.md:3: ROUTE-R2 stale entry"])] + others("routelint")))
    assert "routelint: exit 1 (findings)" in text and not gaps


# --- fix2 (review P2 3): a failed or missing prerequisite build makes the build-dependent lints (tablecheck) gaps; the rest still count ---

def test_fix2_failed_build_then_tablecheck_exit_0_is_an_mjs_gap():
    log = log_for([("code build", 1, ["ninja: build stopped: subcommand failed."])] + ALL_CLEAN, build="yes")
    text, gaps = rj.collect(log)
    assert "tablecheck: exit 0 (clean)" not in text
    assert gaps == ["MJS GAP: tablecheck: prerequisite build failed (code build: exit 1; exit 0 not trusted): run it yourself"]
    for n in ("extentlint", "xdeclcheck", "devicelint", "routelint", "git diff --check"):   # independent lints keep their verdicts
        assert f"{n}: exit 0 (clean)" in text
    assert "code build: exit 1 (the build-dependent lints tablecheck are gaps)" in text


def test_fix2_a_planned_build_without_a_result_is_a_gap_too():
    text, gaps = rj.collect(log_for(ALL_CLEAN, build="yes"))
    assert gaps == ["MJS GAP: tablecheck: prerequisite build failed (code build: no result in the job log; exit 0 not trusted): run it yourself"]


def test_fix2_a_log_without_its_plan_line_cannot_vouch_for_the_build():
    text, gaps = rj.collect(log_for(ALL_CLEAN, build=None))
    assert len(gaps) == 1 and gaps[0].startswith("MJS GAP: tablecheck: prerequisite build failed (code build: the job log has no plan line")


def test_fix2_a_good_build_or_no_planned_build_leaves_tablecheck_clean():
    good = log_for([("code build", 0, ["ninja: no work to do."])] + ALL_CLEAN, build="yes")
    for log in (good, log_for(ALL_CLEAN, build="no")):
        text, gaps = rj.collect(log)
        assert "tablecheck: exit 0 (clean)" in text and not gaps


def test_fix2_the_job_script_still_runs_every_lint_after_a_failed_build(tree, monkeypatch):
    t, base, _tip, fix = tree
    monkeypatch.setattr(rj, "BUILD", "echo 'ninja: build stopped'; exit 1")
    body = rj.job_body(base, fix, True).replace(".venv/bin/python tools/", "echo ")
    done = subprocess.run(["bash", "-c", body], cwd=t, capture_output=True, text=True)
    found, end = rj.parse(done.stdout)
    assert end and done.returncode == 0 and rj.planned_build(done.stdout) is True
    assert found["code build"][0] == 1 and set(found) == {"code build"} | {n for n, _ in rj.LINTS}
    _text, gaps = rj.collect(done.stdout)
    assert [g.split(":")[1].strip() for g in gaps] == ["tablecheck"]


# --- item 4: failure paths are MJS GAP lines, never silent --------------------------------------------------------------------------------

def gap_case(tree, tmp_path, monkeypatch, fake, *extra):
    t, base, tip, _fix = tree
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", tip, *extra)
    return rc, out.read_text()


def test_item4_submit_failure_is_an_mjs_gap(tree, tmp_path, monkeypatch):
    rc, text = gap_case(tree, tmp_path, monkeypatch, FakeMJS(submit=lambda argv: (2, "", "mjs: cannot reach the coordinator")))
    assert rc == 3 and "MJS GAP: the range-lint batch: the submit failed (run.py exit 2): mjs: cannot reach the coordinator" in text
    assert "NOT COLLECTED" in text


def test_item4_submit_without_a_job_id_is_an_mjs_gap(tree, tmp_path, monkeypatch):
    rc, text = gap_case(tree, tmp_path, monkeypatch, FakeMJS(submit=lambda argv: (0, "mjs-submit: something\n", "")))
    assert rc == 3 and "no job id printed" in text


@pytest.mark.parametrize("state", ["failed", "lost", "cancelled"])
def test_item4_a_job_that_did_not_end_done_is_an_mjs_gap(tree, tmp_path, monkeypatch, state):
    rc, text = gap_case(tree, tmp_path, monkeypatch, FakeMJS(wait_rc=1, state=state))
    assert rc == 3 and f"MJS GAP: the range-lint batch: MJS job {JOB} ended {state} (exit code 137) (mjs wait exit 1)" in text


def test_item4_a_wait_timeout_is_an_mjs_gap_naming_the_job(tree, tmp_path, monkeypatch):
    rc, text = gap_case(tree, tmp_path, monkeypatch, FakeMJS(wait_rc=124), "--wait", "5")
    assert rc == 3 and f"MJS job {JOB} still running after the 5 s wait" in text


def test_item4_a_lint_missing_from_the_log_or_without_a_verdict_is_its_own_gap(tree, tmp_path, monkeypatch):
    log = log_for([("extentlint", 0, []), ("xdeclcheck", 2, ["Traceback: boom"])], end=False)
    rc, text = gap_case(tree, tmp_path, monkeypatch, FakeMJS(log=log))
    assert rc == 0                                   # collected: what the job gave is in the file, each missing lint named
    assert "MJS GAP: xdeclcheck: exit 2, no verdict" in text and "MJS GAP: devicelint: no result in the job log" in text
    assert "MJS GAP: git diff --check: no result" in text and "extentlint: exit 0 (clean)" in text and "(6 lint gap(s))" in text


def test_item4_a_report_without_a_range_is_an_mjs_gap(tree, tmp_path, monkeypatch):
    t, *_ = tree
    r = report(tmp_path, "no range here\n")
    fake = FakeMJS()
    rc, out = run(monkeypatch, tmp_path, fake, str(r), "--tree", str(t))
    assert rc == 3 and "names no review range" in out.read_text() and fake.submits() == []


def test_item4_an_unresolvable_end_is_an_mjs_gap(tree, tmp_path, monkeypatch):
    t, base, *_ = tree
    fake = FakeMJS()
    rc, out = run(monkeypatch, tmp_path, fake, "--tree", str(t), "--base", base, "--head", "deadbeef00")
    assert rc == 3 and "git cannot resolve deadbeef00" in out.read_text() and fake.submits() == []


# --- items 5-7: the Servbot entry, the reviewer docs and the review brief -----------------------------------------------------------------

def test_item5_servbot_config_runs_the_batch_detached_beside_the_report_lint():
    import yaml
    cfg = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())
    rl = cfg["review_rangelint"]
    assert rl["command"][6].endswith("tools/mjs/revlint_job.py") and "{out}" in rl["command"] and "{review}" in rl["command"]
    assert "{report}" in rl["command"] and "{worktree}" in rl["command"]
    assert rl["timeout"] > rj.WAIT + 600              # Servbot's kill comes after the script's own wait gap
    assert rl["job"] == r"revlint-job: MJS job (\S+)"
    assert cfg["review_lint"]["command"][6].endswith("tools/mjs/reportlint_job.py")   # the report lint stays as it is


def test_item6_lean_reviews_says_read_the_collected_file():
    text = (ROOT / "docs/lane-rules.md").read_text()
    lean = text[text.index("**Lean reviews.**"):text.index("**Lean reviews.**") + 3000]
    assert ".rangelint.txt" in lean and "MJS GAP" in lean


def test_item6_the_review_brief_names_the_collected_file(tmp_path):
    import runpy
    mk = runpy.run_path(str(ROOT / "tools/orch/mkbrief.py"))
    spec = tmp_path / "spec.py"
    spec.write_text("brief('demo1', None, 'T', 'body', 'checks', 'focus', True)\n")
    team = tmp_path / "team"
    obl = tmp_path / "obl.md"
    obl.write_text("obligations\n")
    subprocess.run([sys.executable, str(ROOT / "tools/orch/mkbrief.py"), str(spec), "--team-dir", str(team), "--obligations", str(obl)],
                   check=True)
    r = (team / "m7-demo1-r1-review-task.md").read_text()
    assert "reviewlint/mml-m7-demo1-r1-review.rangelint.txt" in r and "MJS GAP" in r
    assert "rangelint" not in (team / "m7-demo1-r1-task.md").read_text()      # item 7: the coder's brief is unchanged
    assert mk["brief"]


def test_item7_the_batch_is_a_review_entry_only():
    import yaml
    cfg = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())
    assert "revlint_job" not in json.dumps(cfg.get("pre_review"))      # the coder-side gate does not run it


# --- fix2 (m7-revlintbatch1fix2, review P2): `--resolve` gives Servbot's reuse identity: both range ends resolved now ---------------------

def resolve(tree, *args):
    p = subprocess.run([sys.executable, str(ROOT / "tools/mjs/revlint_job.py"), *map(str, args), "--tree", str(tree), "--resolve"],
                       capture_output=True, text=True, cwd=tree)
    return p.returncode, p.stdout.strip()


def test_fix3_resolve_prints_both_ends_as_full_shas_and_needs_no_out(tree, tmp_path):
    t, base, tip, _fix = tree
    r = report(tmp_path, f"Review range: `{base[:10]}..{tip[:10]}`\n")
    assert resolve(t, r) == (0, f"revlint-range: {base} {tip}")


def test_fix3_resolve_follows_a_moved_head_ref_with_the_same_report_and_checkout(tree, tmp_path):
    t, base, tip, fix = tree
    git(t, "branch", "candidate", tip)
    r = report(tmp_path, f"Review range: {base[:10]}..candidate\n")
    before = git(t, "rev-parse", "HEAD")
    assert resolve(t, r) == (0, f"revlint-range: {base} {tip}")
    git(t, "branch", "-f", "candidate", fix)              # H1 -> H2: report bytes and the checkout's HEAD unchanged
    assert git(t, "rev-parse", "HEAD") == before
    assert resolve(t, r) == (0, f"revlint-range: {base} {fix}")


def test_fix3_resolve_follows_a_moved_symbolic_base(tree, tmp_path):
    t, base, tip, fix = tree
    git(t, "branch", "integ", base)
    r = report(tmp_path, f"Review range: integ..{fix[:10]}\n")
    assert resolve(t, r) == (0, f"revlint-range: {base} {fix}")
    git(t, "branch", "-f", "integ", tip)
    assert resolve(t, r) == (0, f"revlint-range: {tip} {fix}")


def test_fix3_resolve_fails_loud_when_an_end_cannot_be_resolved(tree, tmp_path):
    t, base, _tip, _fix = tree
    rc, out = resolve(t, report(tmp_path, f"Review range: {base[:10]}..gone\n"))
    assert rc == 3 and out.startswith("MJS GAP:") and "gone" in out
    rc, out = resolve(t, report(tmp_path, "no range here\n"))
    assert rc == 3 and out.startswith("MJS GAP:")


def test_fix3_servbot_identity_is_the_resolve_mode_of_the_same_script():
    import yaml
    rl = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())["review_rangelint"]
    ident = rl["identity"]
    assert ident[:7] == rl["command"][:7] and "--resolve" in ident      # the same resolver (review_range), not a third one
    assert "{report}" in ident and "{worktree}" in ident and "{out}" not in ident


# --- fix 4 (m7-revlintbatch1fix3, review P2): the MJS key holds BOTH resolved ends; collect() refuses a log of another range ----------

class KeyedMJS(FakeMJS):
    """FakeMJS with MJS's keyed reuse across invocations: a submit whose --key is already known returns that key's job (and that job's
    log, printing the range it ran with), never a new one. Each job's lint lines name the range it linted."""

    def __init__(self):
        super().__init__()
        self.jobs, self.by_key, self.cur = {}, {}, None

    def __call__(self, argv, timeout=None):
        if argv[1:2] and argv[1].endswith("run.py"):
            self.calls.append(list(argv))
            key = argv[argv.index("--key") + 1]
            if key not in self.by_key:
                b, h = plan_of(argv)
                job = f"261216-0000{len(self.jobs):02d}-fa{len(self.jobs):04x}"   # matches rj.ID_RE
                self.jobs[job] = log_for([(n, 0, [f"{n}: 0 findings in {b}..{h}"]) for n, _ in rj.LINTS]).replace(
                    "revlint: plan base=b head=h ", f"revlint: plan base={b} head={h} ")
                self.by_key[key] = job
            self.cur = self.by_key[key]
            return 0, f"mjs-submit: rev=x\n{self.cur}\n", ""
        if argv[:2] == ["mjs", "logs"]:
            self.calls.append(list(argv))
            assert argv[2] == self.cur
            return 0, self.jobs[self.cur], ""
        return super().__call__(argv, timeout)


def test_fix4_moving_only_base_is_a_new_keyed_job_and_the_second_collection_is_the_new_range(tree, tmp_path, monkeypatch):
    t, base, tip, fix = tree
    git(t, "branch", "integ", base)                                 # B1
    r = report(tmp_path, f"Review range: integ..{fix[:10]}\n")
    mjs = KeyedMJS()
    rc, out = run(monkeypatch, tmp_path, mjs, str(r), "--tree", str(t))
    first = out.read_text()
    assert rc == 0 and f"range: {base}..{fix}" in first and f"0 findings in {base}..{fix}" in first
    git(t, "branch", "-f", "integ", tip)                            # B1 -> B2: same HEAD, same report bytes
    rc, out = run(monkeypatch, tmp_path, mjs, str(r), "--tree", str(t))
    second = out.read_text()
    k1, k2 = (a[a.index("--key") + 1] for a in mjs.submits())
    assert k1 == f"mml-revlint-mml-m7-x-r1-review-{base}-{fix}" and k2 == f"mml-revlint-mml-m7-x-r1-review-{tip}-{fix}"
    assert len(mjs.jobs) == 2                                       # MJS computed B2..H, not the B1..H job again
    assert rc == 0 and "state: COLLECTED" in second and f"range: {tip}..{fix}" in second and "MJS GAP" not in second
    assert f"0 findings in {tip}..{fix}" in second and f"0 findings in {base}..{fix}" not in second
    rc, out = run(monkeypatch, tmp_path, mjs, str(r), "--tree", str(t))   # the same resolved range again: the same keyed job
    assert rc == 0 and len(mjs.jobs) == 2 and f"0 findings in {tip}..{fix}" in out.read_text()


def test_fix4_a_reused_job_of_another_range_is_an_mjs_gap_not_this_ranges_results(tree, tmp_path, monkeypatch):
    t, base, tip, fix = tree
    mjs = KeyedMJS()
    run(monkeypatch, tmp_path, mjs, "--tree", str(t), "--base", base, "--head", fix)
    monkeypatch.setattr(rj, "key_for", lambda review, b, h: f"mml-revlint-{review}-{h}")   # the pre-fix key: BASE left out
    mjs.by_key[f"mml-revlint-mml-m7-x-r1-review-{fix}"] = next(iter(mjs.jobs))          # MJS hands back the B1..H job
    rc, out = run(monkeypatch, tmp_path, mjs, "--tree", str(t), "--base", tip, "--head", fix)
    text = out.read_text()
    assert rc == 3 and "state: NOT COLLECTED" in text and "MJS GAP" in text
    assert f"the job log is for {base}..{fix}, not the requested {tip}..{fix}" in text and "0 findings in" not in text


def test_fix4_collect_checks_the_plan_line_against_the_requested_range():
    log = log_for(ALL_CLEAN).replace("base=b head=h ", "base=B1 head=H ")
    assert rj.collect(log, base="B1", head="H")[1] == []
    for b, h in (("B2", "H"), ("B1", "H2")):
        with pytest.raises(rj.Gap, match=f"not the requested {b}..{h}"):
            rj.collect(log, base=b, head=h)
    with pytest.raises(rj.Gap, match="no plan line"):
        rj.collect(log_for(ALL_CLEAN, build=None), base="B1", head="H")


# --- m7-revlintcollect1: a collector a dispatcher stop or a reboot killed is re-adopted (Servbot runs this command again): the job the PENDING
# file names is collected, never submitted a second time, and the wait counts from its first submit.

class Killed(Exception):
    """The collector dies while it waits (a systemd unit stop)."""


def killed_first_run(tree, tmp_path, monkeypatch):
    t, base, tip, _fix = tree
    first = FakeMJS()

    def dies(argv, timeout=None):
        if argv[:2] == ["mjs", "wait"]:
            raise Killed()
        return FakeMJS.__call__(first, argv, timeout)
    with pytest.raises(Killed):
        run(monkeypatch, tmp_path, dies, "--tree", str(t), "--base", base, "--head", tip)
    out = tmp_path / "reviewlint" / "mml-m7-x-r1-review.rangelint.txt"
    assert f"state: PENDING: MJS job {JOB} submitted" in out.read_text() and len(first.submits()) == 1
    second = FakeMJS(submit=lambda argv: (_ for _ in ()).throw(AssertionError("a second submit")))
    second.log = second.log.replace("revlint: plan base=b head=h ", f"revlint: plan base={base} head={tip} ")
    return t, base, tip, out, second


def test_readopt_collects_the_job_the_pending_file_names_without_a_second_submit(tree, tmp_path, monkeypatch, capsys):
    t, base, tip, out, second = killed_first_run(tree, tmp_path, monkeypatch)
    capsys.readouterr()
    rc, _ = run(monkeypatch, tmp_path, second, "--tree", str(t), "--base", base, "--head", tip)
    assert rc == 0 and second.submits() == []
    assert "re-adopted" in second.out_at_wait and f"PENDING: MJS job {JOB}" in second.out_at_wait
    assert f"revlint-job: MJS job {JOB} key=" in capsys.readouterr().out          # Servbot's `job` regex finds the same id
    text = out.read_text()
    assert "state: COLLECTED" in text and f"MJS job: {JOB}" in text and "MJS GAP" not in text


def test_readopt_waits_only_what_is_left_since_the_first_submit(tree, tmp_path, monkeypatch):
    import datetime
    t, base, tip, out, second = killed_first_run(tree, tmp_path, monkeypatch)
    earlier = (datetime.datetime.now().astimezone() - datetime.timedelta(seconds=1000)).strftime(rj.TIME_FMT)
    out.write_text(re.sub(r"submitted \S+ \S+ [+-]\d{4}", f"submitted {earlier}", out.read_text()))
    run(monkeypatch, tmp_path, second, "--tree", str(t), "--base", base, "--head", tip)
    waits = [c for c in second.calls if c[:2] == ["mjs", "wait"]]
    assert len(waits) == 1 and rj.WAIT - 1010 <= int(waits[0][-1]) <= rj.WAIT - 1000
    assert f"submitted {earlier}; re-adopted" in second.out_at_wait                 # a second re-adoption still counts from the first submit


def test_readopt_a_pending_file_of_another_key_or_without_a_job_submits_as_usual(tree, tmp_path, monkeypatch):
    t, base, tip, out, _second = killed_first_run(tree, tmp_path, monkeypatch)
    out.write_text(out.read_text().replace("(key mml-revlint-", "(key mml-revlint-moved-"))
    fresh = FakeMJS()
    assert run(monkeypatch, tmp_path, fresh, "--tree", str(t), "--base", base, "--head", tip)[0] == 0 and len(fresh.submits()) == 1
    out.write_text("reviewer range-lint batch\nstate: PENDING: submitting the MJS job (key k) since now\n")
    fresh = FakeMJS()
    assert run(monkeypatch, tmp_path, fresh, "--tree", str(t), "--base", base, "--head", tip)[0] == 0 and len(fresh.submits()) == 1
