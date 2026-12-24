"""MML1's side of Servbot (the standalone queue tool in ~/servbot, or $SERVBOT_SRC): config/servbot.yaml loads and names only worker panes, the
templates render, the runner check command (tools/servbot_ci_remote_check.sh) reads exit files and the PASS line, and tools/servbot_status.py
summarises the swarm log. The config tests are skipped when Servbot's source is not there; no network, no herdr, no game data."""
import os
import re
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SERVBOT_SRC = Path(os.environ.get("SERVBOT_SRC") or Path.home() / "servbot")
CHECK = ROOT / "tools" / "servbot_ci_remote_check.sh"
sys.path.insert(0, str(ROOT / "tools"))
import servbot_status as st  # noqa: E402
import cfgoverlay  # noqa: E402


@pytest.fixture(scope="module")
def sb():
    if not (SERVBOT_SRC / "servbot" / "core.py").is_file():
        pytest.skip(f"no Servbot source at {SERVBOT_SRC} (set SERVBOT_SRC)")
    sys.path.insert(0, str(SERVBOT_SRC))
    from servbot import core, dispatch
    return core, dispatch


def committed_config(core, tmp_path):
    """The queue config as staged in the index (`git show :config/servbot.yaml`), `root` pinned to this tree. Not the working file: the
    orchestrator's main checkout may hold uncommitted live edits there. Not `HEAD:` either: mergetip runs these tests on the staged,
    uncommitted merge, where HEAD is still master and only the index holds the merged config (m7-cfgsplit1fix r2). On a clean tree the
    index equals HEAD."""
    r = subprocess.run(["git", "show", ":config/servbot.yaml"], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        pytest.skip(f"config/servbot.yaml is not readable from git: {r.stderr.strip()}")
    assert "\nroot: ..\n" in r.stdout
    copy = tmp_path / "servbot.yaml"
    copy.write_text(r.stdout.replace("\nroot: ..\n", f"\nroot: {ROOT}\n", 1))
    return core.load_config("mml", copy)


def test_the_config_loads_and_names_only_workers(sb, tmp_path):
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    assert cfg["root"] == ROOT and cfg["worker_env"] == ["MML_ROLE"] and cfg["docs"] == str(ROOT / "docs/lane-rules.md")    # since c116b0703
    panes = dispatch.load_panes(cfg)
    assert {"mml-coder4", "mml-coder6", "mml-reviewer6"} <= set(panes)
    assert not any("orchestrator" in n for n in panes)
    assert {c["model"] for c in panes.values()} <= set(cfg.get("models") or core.DEFAULT_MODELS)   # `tier` became `model` in Servbot ff7d332
    assert cfg["templates"].is_dir() and cfg["jobs"]["runner"]["check"][0] == "tools/servbot_ci_remote_check.sh"
    assert (ROOT / cfg["jobs"]["runner"]["launch"][0]).is_file() and (ROOT / cfg["jobs"]["runner"]["check"][0]).is_file()
    for sec in {s for c in panes.values() for s in c["sections"]}:
        assert f"## {sec}" in Path(cfg["docs"]).read_text() or f"### {sec}" in Path(cfg["docs"]).read_text(), sec


REVIEW_LINT = {"command": ["/home/chris/MML1/.venv/bin/python", "/home/chris/MML1/tools/orch/report_tree.py", "{report}", "{worktree}", "--",
                           "/home/chris/MML1/.venv/bin/python", "/home/chris/MML1/tools/mjs/reportlint_job.py", "{report}", "--brief", "{brief}",
                           "--tree", "{report-tree}"], "timeout": 600, "job": r"reportlint-job: MJS job (\S+)"}


def test_the_tracked_review_lint_names_this_trees_tool_and_finds_its_job_line():
    """m7-slmjs2 part 1a: the tracked `review_lint` block (the slmjs1 report's entry 3) runs master's tools/mjs/reportlint_job.py, which exists
    here, and its `job` regex finds the job id on the line that tool prints after a submit. No Servbot needed."""
    import re
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    assert raw["review_lint"] == REVIEW_LINT
    tool = ROOT / Path(REVIEW_LINT["command"][6]).relative_to("/home/chris/MML1")
    assert tool.is_file(), tool
    printed = re.search(r'print\(f"(reportlint-job: MJS job \{job_id\}[^"]*)"', tool.read_text())
    assert printed, "reportlint_job.py no longer prints `reportlint-job: MJS job {job_id} ...`"
    line = re.sub(r"\{[^{}]*\}", "x", printed.group(1).replace("{job_id}", "261208-190000-abc123"))
    found = [m.group(1) for m in re.finditer(REVIEW_LINT["job"], "noise\n" + line + "\n", re.M)]
    assert found == ["261208-190000-abc123"], (line, found)


def test_servbot_parses_the_tracked_review_lint(sb, tmp_path):
    """The tracked config loads with the block and Servbot's own parser (servbot/core.py parse_review_lint, Servbot 3cccf08) keeps it as given."""
    core, _ = sb
    assert hasattr(core, "parse_review_lint"), f"Servbot at {SERVBOT_SRC} has no review_lint: merge its branch m7-slmjs1 (b386a8d) first"
    cfg = committed_config(core, tmp_path)
    # m7-retrotool35: Servbot since m7-revlintbatch1/retrotool34 adds identity, wait and pending_job to the parsed block, and the tracked
    # review_lint_wait sets wait: the given keys stay as given; the rest is the parse of the block with its sibling merged
    assert {k: cfg["review_lint"][k] for k in REVIEW_LINT} == {**REVIEW_LINT, "timeout": 600.0}
    merged = {**REVIEW_LINT, **({"wait": cfg["review_lint"]["wait"]} if cfg["review_lint"].get("wait") else {})}
    assert core.parse_review_lint("mml", merged) == cfg["review_lint"]


def test_the_tracked_rangelint_wait_finds_the_job_in_the_pending_note_revlint_job_writes():
    """m7-retrotool34 (retro 2026-12-18 #3): the sibling `review_rangelint_wait` block names ONE waiter with `{job}` and a `pending_job` regex
    that finds the job id in the PENDING note tools/mjs/revlint_job.py itself writes while its job runs (the oracle is that tool's source, not
    this config), and finds none in the note it writes while it is still submitting. No Servbot needed."""
    import re
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    side = raw["review_rangelint_wait"]
    assert set(side) == {"wait", "pending_job"} and "review_rangelint" in raw
    assert side["wait"] == ["python3", "/home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py", "--out", "/dev/null", "{job}"]
    assert not set(side) & set(raw["review_rangelint"])                     # never both: Servbot refuses an option set twice
    src = (ROOT / "tools" / "mjs" / "revlint_job.py").read_text()
    notes = re.findall(r'f"(state: PENDING: [^"]*)"', src)
    running = [n for n in notes if "MJS job {job}" in n]
    submitting = [n for n in notes if "submitting" in n]
    assert running and submitting, notes
    fill = lambda n: re.sub(r"\{[^{}]*\}", "x", n.replace("{job}", "261218-090000-abc123"))  # noqa: E731
    for note in running:
        assert [m.group(1) for m in re.finditer(side["pending_job"], "head\n" + fill(note) + "\n", re.M)] == ["261218-090000-abc123"], note
    for note in submitting:
        assert re.search(side["pending_job"], fill(note), re.M) is None, note


def test_servbot_merges_the_tracked_rangelint_wait(sb, tmp_path):
    """With a Servbot that has the options (branch m7-retrotool34: core.with_wait) the tracked sibling block lands in review_rangelint; an older
    Servbot keeps it as an unknown top-level key and still loads the config (the order-safe rollout)."""
    core, _ = sb
    cfg = committed_config(core, tmp_path)
    if not hasattr(core, "with_wait"):
        assert "review_rangelint_wait" in cfg and "wait" not in (cfg.get("review_rangelint") or {})
        return
    assert cfg["review_rangelint"]["wait"][-1] == "{job}" and cfg["review_rangelint"]["pending_job"].startswith("^state: PENDING: MJS job (")


def test_the_tracked_review_lint_wait_names_one_mjswake_waiter():
    """m7-retrotool35: the sibling `review_lint_wait` block names ONE mjswake waiter on `{job}` and no `pending_job` of its own, so Servbot's
    default (review_lint's `job` regex) finds the id in the line tools/mjs/reportlint_job.py prints after a submit. No Servbot needed."""
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    side = raw["review_lint_wait"]
    assert set(side) == {"wait"} and "review_lint" in raw and not set(side) & set(raw["review_lint"])
    assert side["wait"] == ["python3", "/home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py", "--out", "/dev/null", "{job}"]
    assert side["wait"] == raw["review_rangelint_wait"]["wait"]              # the one waiter both lints use


def _mjswake_script(configured):
    """mjswake.py: the configured path, else MJSWAKE_SCRIPT (in a job: the copy tools/mjs/run.py sent, tests/conftest.py). Without one
    the wait commands are unchecked, which is a failure and never a skip (m7-smalltools20a)."""
    places = [Path(configured)]
    if os.environ.get("MJSWAKE_SCRIPT"):
        places.append(Path(os.environ["MJSWAKE_SCRIPT"]))
    for p in places:
        if p.is_file():
            return p
    pytest.fail(f"the reviewers' wait commands were not checked: no mjswake.py at {', '.join(map(str, places))} "
                "(tools/mjs/run.py sends it as an --input; MJSWAKE_SCRIPT names another copy)")


def _make_stub_mjs(tmp_path):
    stub = tmp_path / "stub_mjs.py"
    stub.write_text(
        "#!/usr/bin/env python3\n"
        "import json, os, sys\n"
        "args = sys.argv[1:]\n"
        "if len(args) < 2 or args[0] != 'wait':\n"
        "    sys.stderr.write(f'unexpected args: {args}\\n')\n"
        "    sys.exit(9)\n"
        "job = args[1]\n"
        "mode = os.environ['STUB_MJS_MODE']\n"
        "if mode == 'done':\n"
        "    print(json.dumps({'jobs': [{'id': job, 'state': 'done', 'reason': ''}]}))\n"
        "    sys.exit(0)\n"
        "if mode == 'failed':\n"
        "    print(json.dumps({'jobs': [{'id': job, 'state': 'failed', 'reason': 'exit code 1'}]}))\n"
        "    sys.exit(1)\n"
        "if mode == 'unknown':\n"
        "    sys.stderr.write(f'mjs: unknown job {job}\\n')\n"
        "    sys.exit(2)\n"
        "sys.stderr.write(f'bad mode: {mode}\\n')\n"
        "sys.exit(9)\n"
    )
    stub.chmod(0o755)
    return stub


def _run_wait_cmd(cmd_template, tmp_path, mode, job="261222-120000-abcdef", create_mjswake_dir=True):
    if os.geteuid() == 0:
        pytest.fail("the reviewers' wait commands were not checked: root writes into the read-only cache folder; run the tests as another user")
    script = _mjswake_script(cmd_template[1])
    cmd = [cmd_template[0], str(script)] + [job if w == "{job}" else w for w in cmd_template[2:]]
    home = tmp_path / "home"
    cache = home / ".cache"
    mjswake_dir = cache / "mjswake"
    run_dir = tmp_path / "run"
    cache.mkdir(parents=True, exist_ok=True)
    if create_mjswake_dir:
        mjswake_dir.mkdir(exist_ok=True)
    run_dir.mkdir(exist_ok=True)
    stub = _make_stub_mjs(tmp_path)
    env = {k: v for k, v in os.environ.items() if k != "XDG_CACHE_HOME"}
    env.update({
        "HOME": str(home),
        "MJSWAKE_MJS": str(stub),
        "MJSWAKE_RETRY_SECS": "0.01",
        "STUB_MJS_MODE": mode,
    })
    if create_mjswake_dir:
        mjswake_dir.chmod(0o555)
    cache.chmod(0o555)
    try:
        p = subprocess.run(cmd, cwd=run_dir, env=env, capture_output=True, text=True, timeout=30)
        leftover_run = list(run_dir.iterdir())
        leftover_cache = list(mjswake_dir.iterdir()) if create_mjswake_dir else list(cache.iterdir())
        leftover_home = sorted(x.name for x in home.iterdir())
        return p, leftover_run, leftover_cache, leftover_home
    finally:
        cache.chmod(0o755)
        if create_mjswake_dir and mjswake_dir.exists():
            mjswake_dir.chmod(0o755)


@pytest.mark.parametrize("key", ["review_rangelint_wait", "review_lint_wait"])
@pytest.mark.parametrize("mode,expected_rc,expected_text", [
    ("done", 0, "jobs: done; summary /dev/null"),
    ("failed", 1, "jobs: failed; summary /dev/null"),
    ("unknown", 1, "FAILED: mjs does not know"),
])
def test_tracked_review_waiters_succeed_with_readonly_cache_and_leave_no_files(tmp_path, key, mode, expected_rc, expected_text):
    """m7-waitout20a: both reviewer wait commands from config/servbot.yaml run with HOME/.cache read-only, preserve mjswake's own exit status
    for done (0), failed (1) and unknown (1), produce no traceback, and leave no files behind."""
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    p, leftover_run, leftover_cache, leftover_home = _run_wait_cmd(raw[key]["wait"], tmp_path, mode)
    combined = p.stdout + p.stderr
    assert p.returncode == expected_rc, combined
    assert "Traceback" not in combined, combined
    assert expected_text in p.stdout, combined
    assert leftover_run == [], leftover_run
    assert leftover_cache == [], leftover_cache
    assert leftover_home == [".cache"], leftover_home


@pytest.mark.parametrize("key", ["review_rangelint_wait", "review_lint_wait"])
def test_planted_old_wait_command_without_out_fails_on_readonly_cache(tmp_path, key):
    """Planted fault (m7-waitout20a): removing `--out /dev/null` from the configured waiter reproduces the Codex reviewer failure on a done job
    when HOME/.cache/mjswake is read-only (non-zero exit + PermissionError)."""
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    wait = list(raw[key]["wait"])
    idx = wait.index("--out")
    old_cmd = wait[:idx] + wait[idx + 2:]
    p, _, _, _ = _run_wait_cmd(old_cmd, tmp_path, "done")
    assert p.returncode != 0, p.stdout + p.stderr
    assert "PermissionError" in p.stderr, p.stdout + p.stderr


def test_wait_command_fails_closed_when_cache_subdir_missing_and_cache_readonly(tmp_path):
    """Documented mjswake.py boundary: if HOME/.cache is read-only and HOME/.cache/mjswake does not exist, mjswake.py fails closed at
    os.makedirs(LOG_DIR, exist_ok=True) rather than silently exiting 0."""
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    p, _, _, _ = _run_wait_cmd(raw["review_rangelint_wait"]["wait"], tmp_path, "done", create_mjswake_dir=False)
    assert p.returncode != 0, p.stdout + p.stderr
    assert "PermissionError" in p.stderr, p.stdout + p.stderr


def _outcome(tmp_path):
    """How the wait check ends: a skip must not pass for a failure (a skip inside `pytest.raises(fail)` would only skip its test)."""
    with pytest.raises(BaseException) as e:
        _run_wait_cmd(["python3", str(tmp_path / "configured.py"), "{job}"], tmp_path, "done")
    return e.type is pytest.fail.Exception, str(e.value)


@pytest.mark.parametrize("named", [None, "gone.py"])
def test_a_missing_wait_script_fails(tmp_path, monkeypatch, named):
    monkeypatch.setattr(os, "geteuid", lambda: 1000)
    monkeypatch.delenv("MJSWAKE_SCRIPT", raising=False)
    if named:
        monkeypatch.setenv("MJSWAKE_SCRIPT", str(tmp_path / named))
    failed, words = _outcome(tmp_path)
    assert failed and "not checked: no mjswake.py at" in words and (named or "configured.py") in words


@pytest.mark.parametrize("own", [None, "/own.py"])
def test_a_jobs_input_reaches_the_test(tmp_path, own):
    """tests/conftest.py drops every MJS_* variable, so it names the job's mjswake.py first; a name already given stays."""
    (tmp_path / "test_probe.py").write_text(
        "import os\ndef test_x():\n    assert 'MJS_INPUTS' not in os.environ\n    print('SEES', os.environ.get('MJSWAKE_SCRIPT'))\n")
    env = {k: v for k, v in os.environ.items() if k != "MJSWAKE_SCRIPT"}
    env |= {"MJS_INPUTS": "/job/work", "PYTHONPATH": str(ROOT / "tests"), **({"MJSWAKE_SCRIPT": own} if own else {})}
    r = subprocess.run([sys.executable, "-m", "pytest", "-q", "-s", "-p", "conftest", "-p", "no:cacheprovider", "test_probe.py"],
                       cwd=tmp_path, env=env, capture_output=True, text=True)
    assert r.returncode == 0 and f"SEES {own or '/job/work/mjswake.py'}\n" in r.stdout, r.stdout + r.stderr


def test_the_wait_script_is_found_in_each_place(tmp_path, monkeypatch):
    configured, named = tmp_path / "c.py", tmp_path / "n.py"
    monkeypatch.setenv("MJSWAKE_SCRIPT", str(named))
    for p in (named, configured):             # the last one written is the first one looked for
        p.write_text("")
        assert _mjswake_script(str(configured)) == p


def test_root_fails_the_wait_checks(tmp_path, monkeypatch):
    monkeypatch.setattr(os, "geteuid", lambda: 0)
    failed, words = _outcome(tmp_path)
    assert failed and "not checked: root" in words


def test_servbot_merges_the_tracked_review_lint_wait(sb, tmp_path):
    core, _ = sb
    cfg = committed_config(core, tmp_path)
    if not hasattr(core, "with_wait"):
        assert "review_lint_wait" in cfg and "wait" not in (cfg.get("review_lint") or {})
        return
    assert cfg["review_lint"]["wait"][-1] == "{job}" and cfg["review_lint"]["pending_job"] == REVIEW_LINT["job"]


JOB_VERDICT = {"match": r"^(\d{6}-\d{6}-[0-9a-f]{6}) (?:done|failed|cancelled|lost)\b", "command": ["/home/chris/.local/bin/mjs", "logs", "{id}"],
               "verdict": r"^gate: \d+/\d+ passed.*$", "timeout": 60}


def test_the_tracked_job_verdict_reads_a_waiters_summary_and_a_gate_log():
    """m7-slmjs2 part 1b: the tracked `job_verdict` block finds the MJS id on mjswake.py's summary lines (`ID STATE REASON`, after its own
    timestamped log lines, which it must not match) and the `gate: N/M passed` line tools/mjs/gate.py's job script prints last."""
    import re
    import yaml
    raw = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())
    assert raw["job_verdict"] == JOB_VERDICT
    waiter = ("2026-12-08 05:21:40 watching 261208-052121-380440; will wake nobody\n"
              "2026-12-08 05:25:40 jobs: failed; summary /home/u/.cache/mjswake/261208-052121-380440-20261208-052140.summary.txt\n"
              "mjswake: 261208-052121-380440: failed\n261208-052121-380440 failed exit code 1\n261208-052300-0a1b2c done \n")
    assert [m.group(1) for m in re.finditer(JOB_VERDICT["match"], waiter, re.M)] == ["261208-052121-380440", "261208-052300-0a1b2c"]
    gate_src = (ROOT / "tools" / "mjs" / "gate.py").read_text()
    assert 'echo "gate: $((n-fail))/$n passed"' in gate_src, "gate.py no longer prints `gate: N/M passed` last"
    log = "gate: >>> make check\ngate: make check: PASS (exit 0)\ngate: 2/3 passed\n"
    assert [m.group(0) for m in re.finditer(JOB_VERDICT["verdict"], log, re.M)] == ["gate: 2/3 passed"]


def test_servbot_parses_the_tracked_job_verdict(sb, tmp_path):
    """Servbot's own parser (servbot/core.py parse_job_verdict, Servbot branch m7-slmjs2) keeps the tracked block as given."""
    core, _ = sb
    if not hasattr(core, "parse_job_verdict"):
        pytest.skip(f"Servbot at {SERVBOT_SRC} has no job_verdict yet (branch m7-slmjs2): the tracked block is inert until it does")
    cfg = committed_config(core, tmp_path)
    assert cfg["job_verdict"] == {**JOB_VERDICT, "timeout": 60.0}


def test_the_templates_render(sb):
    core, _ = sb
    tdir = ROOT / "config" / "servbot-templates"
    names = sorted(p.stem for p in tdir.glob("*.md") if not p.stem.startswith("_"))
    assert {"sweep-batch", "family-batch", "farm-hit", "review", "fix-round"} <= set(names)
    for n in names:
        keys = [k for k in core.template_keys(tdir, n) if k not in ("id", "tier", "report", "report_dir", "queue")]
        vals = {k: f"<{k}>" for k in keys}
        text = core.render_template(tdir, n, dict(vals, id="mml-x-r1", tier="sonnet", report="/r.md", report_dir="/t", queue="mml"))
        assert "{{" not in text and "mml-x-r1" in text
        assert "tools/q.py" not in text


def run_check(tmp, rc=None, out="", rev="HEAD"):
    ef, of = tmp / "exit", tmp / "out.log"
    ef.unlink(missing_ok=True)
    if rc is not None:
        ef.write_text(f"{rc}\n")
    of.write_text(out)
    p = subprocess.run([str(CHECK), rev, str(ef), str(of)], capture_output=True, text=True, cwd=ROOT)
    return p.returncode, p.stdout.strip()


@pytest.mark.parametrize("rc,out,verdict,word", [
    (0, "x\nci_local: 0123abcd: PASS (base) in 5s\n", 0, "PASS"),
    (0, "ci_local: 0123abcd: FAIL (make check)\n", 1, "a check failed"),               # an established failure, whatever the exit says
    (1, "ci_local: 0123abcd: FAIL (make check)\n", 1, "a check failed"),
    (9, "step 1\nci_local: 0123abcd: FAIL (make check)\n", 1, "a check failed"),
    (1, "ci_local: 0123abcd: PASS (base)\nci_local: 0123abcd: FAIL (all)\n", 1, "a check failed"),  # the last verdict line counts, as in ci_remote.sh
    (0, "ci_local: 0123abcd: FAIL (base)\nci_local: 0123abcd: PASS (all)\n", 0, "PASS"),
    # m7-runnercheck1: once the exit file exists ci_remote.sh has ended and nothing writes a verdict later, so every other state closes the job (1)
    (0, "ci_remote: 0123abcd on h: exit 0\n", 1, "NO VERDICT: exit 0 and no 'ci_local"),   # exit 0 without a verdict line
    (1, "no verdict line here\n", 1, "NO VERDICT: exit 1 and no 'ci_local"),            # a non-zero exit without a verdict line
    (2, "", 1, "NO VERDICT: exit 2 and no 'ci_local"),                                   # setup error / runner busy, nothing said
    (9, "step 1\n", 1, "NO VERDICT: exit 9 and no 'ci_local"),
    (3, "", 1, "NO VERDICT: ci_remote.sh exit 3"),                                       # ci_remote.sh's exit 3: it accepted no verdict
    # overlap: exit 3 wins over a verdict line, since ci_remote.sh itself refused it (ssh and the run disagree); NO VERDICT lets the tip retest
    (3, "ci_local: 0123abcd: FAIL (make check)\n", 1, "NO VERDICT: ci_remote.sh exit 3"),
    (3, "ci_local: 0123abcd: PASS (base)\n", 1, "NO VERDICT: ci_remote.sh exit 3"),
    (1, "ci_local: 0123abcd: PASS (base)\n", 1, "contradictory, counted as a failure"),
    (2, "ci_local: 0123abcd: PASS (base)\n", 1, "contradictory, counted as a failure"),
])
def test_runner_check_closes_a_job_on_every_state_after_the_exit_file(tmp_path, rc, out, verdict, word):
    code, line = run_check(tmp_path, rc, out)
    assert code == verdict and word in line and "build/ci_remote/" in line
    if "NO VERDICT" in word:
        assert line.startswith("runner HEAD: NO VERDICT: ")   # the farmtest form, so a tip's `why` shows it


def test_runner_check_lifecycle(tmp_path):
    """Before the exit file the job stays open (2); the same output closes it once the exit file appears (0 or 1)."""
    pass_out, fail_out = "ci_local: 0123abcd: PASS (base)\n", "ci_local: 0123abcd: FAIL (make check)\n"
    for out, rc, after in ((pass_out, 0, 0), (fail_out, 1, 1), ("", 3, 1), ("step 1\n", 0, 1), (pass_out, 1, 1)):
        assert run_check(tmp_path, None, out)[0] == 2
        assert run_check(tmp_path, rc, out)[0] == after


def test_runner_check_closes_the_job_without_a_readable_output(tmp_path):
    ef = tmp_path / "exit"
    for rc in (0, 1, 2, 9):
        ef.write_text(f"{rc}\n")
        p = subprocess.run([str(CHECK), "HEAD", str(ef), str(tmp_path / "missing.log")], capture_output=True, text=True, cwd=ROOT)
        assert p.returncode == 1 and "no readable output" in p.stdout and "build/ci_remote/" in p.stdout
    out = tmp_path / "unreadable.log"
    out.write_text("ci_local: 0123abcd: PASS (base)\n")
    out.chmod(0)
    ef.write_text("0\n")
    p = subprocess.run([str(CHECK), "HEAD", str(ef), str(out)], capture_output=True, text=True, cwd=ROOT)
    out.chmod(0o600)
    if os.access(out, os.R_OK) and not os.geteuid():  # root reads it anyway: nothing to prove
        return
    assert p.returncode == 1 and "no readable output" in p.stdout


def test_runner_check_is_running_without_an_exit_file_and_closed_with_a_garbled_one(tmp_path):
    assert run_check(tmp_path)[0] == 2
    ef = tmp_path / "exit"
    # Servbot writes the exit file atomically (`$EXIT.tmp`, then `mv`): a garbled one is never half-written, the writer has ended
    for garbled in ("garbage", "", "1x\n"):
        ef.write_text(garbled)
        p = subprocess.run([str(CHECK), "HEAD", str(ef), str(tmp_path / "out.log")], capture_output=True, text=True, cwd=ROOT)
        assert p.returncode == 1 and "exit file is not a number" in p.stdout and "build/ci_remote/" in p.stdout
    assert subprocess.run([str(CHECK)], capture_output=True, text=True).returncode == 64


def test_swarm_summary(tmp_path):
    log = tmp_path / "daemon.log"
    assert st.swarm_summary(tmp_path / "missing") is None and st.swarm_line(tmp_path / "missing") == "no daemon log"
    log.write_text("10:00:00 daemon start at abc\n10:01:00 OK aaa st01: f1\n10:02:00 REJECT bbb st01: f2\n10:03:00 OK ccc st01: f3\n")
    s = st.swarm_summary(log)
    assert s["running"] is True and s["ok_today"] == 2 and s["reject_today"] == 1
    assert st.swarm_line(log).startswith("running: OK 2, rejected 1 today")
    log.write_text("10:00:00 daemon start\n10:01:00 OK a x\n11:00:00 daemon stop\n")
    assert st.swarm_summary(log)["running"] is False
    log.write_text("23:00:00 OK old x\n23:30:00 OK old2 x\n00:10:00 daemon start\n00:20:00 OK new x\n")  # the clock wrapped: yesterday's lines are not today's
    assert st.swarm_summary(log)["ok_today"] == 1


def test_swarm_summary_overnight_a_daemon_started_yesterday_is_still_running(tmp_path):
    log = tmp_path / "daemon.log"
    log.write_text("23:00:00 daemon start at abc\n23:59:00 OK aaa st01: f1\n00:10:00 OK bbb st01: f2\n00:11:00 REJECT ccc st01: f3\n")
    s = st.swarm_summary(log)
    assert s["running"] is True and s["ok_today"] == 1 and s["reject_today"] == 1   # only after midnight counts, the start line is found beyond it
    # a stop yesterday evening, then lines after midnight without a new start: the latest marker found going back is the stop
    log.write_text("22:00:00 daemon start\n23:00:00 daemon stop\n00:10:00 OK bbb st01: f2\n")
    assert st.swarm_summary(log)["running"] is False and st.swarm_summary(log)["ok_today"] == 1
    # the marker found beyond the boundary does not add yesterday's OKs
    log.write_text("21:00:00 daemon start\n22:00:00 OK a x\n23:00:00 OK b x\n00:05:00 OK c x\n")
    assert st.swarm_summary(log)["ok_today"] == 1 and st.swarm_summary(log)["running"] is True
    old = time.time() - 6 * 3600
    os.utime(log, (old, old))
    assert st.swarm_summary(log)["running"] is False  # no news for hours


def test_status_script_usage_error():
    assert st.main(["servbot_status.py"]) == 1 and st.main(["servbot_status.py", "ghost"]) == 1


# ---------------------------------------------------------------------------- completion rules, required lanes, the lane's binding in the briefs

def test_the_configured_rules_reap_a_rendered_review_and_not_a_half_written_one(sb, tmp_path):
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    tdir = ROOT / "config" / "servbot-templates"
    keys = [k for k in core.template_keys(tdir, "review") if k not in ("id", "report")]
    brief = core.render_template(tdir, "review", dict({k: f"<{k}>" for k in keys}, id="mml-r1", report=str(tmp_path / "r.md")))
    assert "`VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`" in brief
    panes = dispatch.load_panes(cfg)
    prompt = dispatch.build_prompt(cfg, panes["mml-reviewer"], {"id": "mml-r1", "role": "review", "report": str(tmp_path / "r.md"), "brief": "/b.md"}, [], False)
    assert "ending with a line `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then a last line `REVIEW: DONE`." in prompt
    rep = tmp_path / "r.md"
    for text, want in [("Findings.\n", None),
                       ("Findings.\n\nVERDICT: APPROVE\n", None),                              # half written: the closing line is missing
                       ("Findings.\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n", "VERDICT: CHANGES REQUESTED"),
                       ("Findings.\n\nVERDICT: APPROVE\nREVIEW: DONE\n", "VERDICT: APPROVE"),
                       ("Report.\nSTATUS: DONE\n", "STATUS: DONE"),
                       ("Report.\nSTATUS: BLOCKED\n", "STATUS: BLOCKED"),
                       ("Report.\nSTATUS: DONE\nREVIEW: DONE\n", None)]:
        rep.write_text(text)
        assert core.read_marker(rep, cfg["done_markers"]) == want, text


def run_servbot(core_cli, db, *argv):
    import contextlib
    import io
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            rc = core_cli.main(["--db", str(db)] + [str(a) for a in argv])
        except SystemExit as x:
            rc = x.code
    return rc, out.getvalue().strip(), err.getvalue()


LIVE_CONFIG = Path.home() / "MML1" / "config" / "servbot.yaml"   # the orchestrator's working copy (live edits stay uncommitted there)


@pytest.mark.parametrize("source", ["branch", "live"])
def test_the_shared_queue_takes_unbound_coder_tasks_and_a_lane_still_binds_its_pane_worktree_and_branch(sb, tmp_path, monkeypatch, source):
    """One shared queue (user 2026-11-26 20:40): a coder task names its model and, as a rule, no lane; any free pane of that model takes it.
    `--lane` (a technical reason only) still binds the task to that lane's pane and its brief names the lane's worktree and branch. Reviewers
    have no lane. Run against this tree's config and the orchestrator's live one: a model the config still lists in `require_lane` needs a lane;
    the live config lists no coder model (gate 190 failed on the old form of this test, which demanded a lane for every coder model)."""
    import sqlite3
    import yaml
    core, dispatch = sb
    from servbot import cli
    for v in ("MML_ROLE", "SERVBOT_ROLE", "HERDR_PANE_ID", "SERVBOT_QUEUE", "SERVBOT_DB"):
        monkeypatch.delenv(v, raising=False)
    path = ROOT / "config" / "servbot.yaml" if source == "branch" else LIVE_CONFIG
    if not path.is_file():
        pytest.skip(f"no {source} config at {path}")
    raw = cfgoverlay.effective(path)   # with its overlay of per-day choices (m7-cfgsplit1); briefs and reports under tmp_path; templates from this tree
    raw.update(root=str(ROOT), brief_dir=str(tmp_path / "briefs"), report_dir=str(tmp_path / "reports"))
    conf = tmp_path / "servbot.yaml"
    conf.write_text(yaml.safe_dump(raw))
    db = tmp_path / "data" / "servbot.db"
    assert run_servbot(cli, db, "queue", "add", "mml", "--config", conf)[0] == 0
    brief = tmp_path / "b.md"
    brief.write_text("x\n")
    rl = raw.get("require_lane") or {}
    need = set(rl.get("models") or rl.get("tiers") or [])                         # `tiers` is the old name of `models`
    coders = {n: c for n, c in raw["panes"].items() if "Coder rules" in (c.get("sections") or [])}
    models = sorted({c.get("model", c.get("tier")) for c in coders.values()})
    assert models
    if source == "live":
        assert not need & set(models), f"the live config still binds coder models to a lane: {sorted(need & set(models))}"
    for m in models:
        rc, tid, err = run_servbot(cli, db, "add", f"u-{m}", "--model", m, "--brief", brief, "--report", tmp_path / f"u-{m}.md")
        if m in need:
            assert rc == 2 and "--lane" in err, m
        else:
            assert rc == 0, (m, err)
            row = sqlite3.connect(str(db)).execute("SELECT lane, role FROM tasks WHERE id=?", (tid,)).fetchone()
            assert row == (None, "code"), (m, row)
    assert run_servbot(cli, db, "add", "r1", "--model", "codex", "--brief", brief, "--report", tmp_path / "r.md")[0] == 0  # reviewers have no lane
    for name, c in raw["panes"].items():
        if "Reviewer rules" in (c.get("sections") or []):
            assert not c.get("lane"), name

    # --lane binds: the task goes only to that lane's pane (Servbot's pick_next for the pane's model and lane), and its brief names the
    # lane's worktree and branch
    lane4 = raw["panes"]["mml-coder4"]
    model4 = lane4.get("model", lane4.get("tier"))
    assert lane4["lane"] == "lane4" and lane4["branch"] == "lane4"
    tdir = ROOT / "config" / "servbot-templates"
    sets = []
    for k in core.template_keys(tdir, "farm-hit"):
        if k not in ("id", "tier", "model", "report", "report_dir", "queue", "lane", "worktree", "branch"):
            sets += ["--set", f"{k}=<{k}>"]
    rc, tid, err = run_servbot(cli, db, "add", "fh4", "--model", model4, "--template", "farm-hit", "--lane", "lane4", "--priority", "50", *sets)
    assert rc == 0, err
    body = (tmp_path / "briefs" / f"{tid}.md").read_text()
    assert f"**`{Path.home()}/MML1-lane4`**" in body and "**`lane4`**" in body and "lane lane4" in body
    con = sqlite3.connect(str(db))
    con.row_factory = sqlite3.Row
    assert con.execute("SELECT lane FROM tasks WHERE id=?", (tid,)).fetchone()["lane"] == "lane4"
    # picked the way the dispatcher picks: the pane's labels (dispatch.load_panes: an alias such as the overlay's `opus` expanded to its model) and the
    # queue config, so a task stored under the label matches; the plain-name form (no cfg) compared the model column to the alias (m7-sblabels1fix2)
    qcfg = core.load_config("mml", conf)
    pane4 = dispatch.load_panes(qcfg)["mml-coder4"]
    assert core.pick_next(con, "mml", pane4, "lane4", cfg=qcfg)["id"] == tid           # its own lane's pane takes it first (priority)
    for other in [None] + sorted({c.get("lane") for c in coders.values() if c.get("lane") not in (None, "lane4")}):
        picked = core.pick_next(con, "mml", pane4, other, cfg=qcfg)
        assert picked is None or picked["id"] != tid, other                             # no other lane's pane, nor a pane without one
    con.close()

    # a pane whose worktree is per task (mml-coder until 2026-11-26 20:50): a task bound to its lane must say where and on which branch
    task_panes = [c for c in coders.values() if c.get("worktree") == "task" and c.get("lane")]
    for c in task_panes:
        lane = c["lane"]
        m = c.get("model", c.get("tier"))
        rc, _, err = run_servbot(cli, db, "add", f"fh-{lane}", "--model", m, "--template", "farm-hit", "--lane", lane, *sets)
        assert rc == 2 and "worktree" in err
        rc, _, err = run_servbot(cli, db, "add", f"fh-{lane}", "--model", m, "--template", "farm-hit", "--lane", lane, "--worktree", "~/MML1-farmhits", *sets)
        assert rc == 2 and "branch" in err
        rc, tid1, err = run_servbot(cli, db, "add", f"fh-{lane}", "--model", m, "--template", "farm-hit", "--lane", lane, "--worktree", "~/MML1-farmhits",
                                    "--set", "branch=farmhits", *sets)
        assert rc == 0, err
        body = (tmp_path / "briefs" / f"{tid1}.md").read_text()
        assert f"**`{Path.home()}/MML1-farmhits`**" in body and "**`farmhits`**" in body


def test_the_panes_take_their_worktree_from_the_config_or_the_task(sb, tmp_path):
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    panes = dispatch.load_panes(cfg)
    assert panes["mml-coder"]["worktrees"] == [str((Path.home() / "MML1-farmhits").resolve())]   # fixed since 2026-11-26 20:50 (was per task)
    for name, lane in (("mml-coder4", "lane4"), ("mml-coder6", "lane6")):
        assert panes[name]["worktrees"] == [str((Path.home() / f"MML1-{lane}").resolve())] and cfg["panes"][name]["branch"] == lane
    assert cfg["require_lane"]["models"] == []                                       # one shared queue (user 2026-11-26): no model needs a lane
    for n, c in cfg["panes"].items():
        if "Coder rules" in c["sections"]:
            assert c.get("lane") and c.get("branch") and c["worktree"] != "task" and c["roles"] == ["code"], n
        else:
            assert not c.get("lane") and c["roles"] == ["review"], n


# The per-day choices (m7-cfgsplit1, speedup 2026-11-26 item 4.3): the tracked config names an untracked overlay (config/local/servbot.local.yaml)
# that Servbot lays on top (mappings merge key by key, other values replace). Checked with the synthetic fixture overlay and with the overlay this
# checkout has installed (or the main checkout's live one); top-level keys are panes, prompt_extra, tips, pre_review.
# The pane keys are `model`, `effort`, `enabled` and `agent`.
FIXTURE_OVERLAY = ROOT / "tests" / "fixtures" / "servbot.local.yaml"
INSTALLED_OVERLAY = ROOT / "config" / "local" / "servbot.local.yaml"


def config_with_overlay(core, tmp_path, overlay):
    """This tree's config/servbot.yaml (root pinned to this tree) with `overlay` copied to where it names, loaded by Servbot."""
    text = (ROOT / "config" / "servbot.yaml").read_text()
    assert "\nroot: ..\n" in text and "\noverlay: local/servbot.local.yaml\n" in text
    (tmp_path / "local").mkdir(parents=True, exist_ok=True)
    conf = tmp_path / "servbot.yaml"
    conf.write_text(text.replace("\nroot: ..\n", f"\nroot: {ROOT}\n", 1))
    if overlay is not None:
        (tmp_path / "local" / "servbot.local.yaml").write_text(overlay.read_text())
    return core.load_config("mml", conf)


def test_servbot_lays_the_overlay_on_the_tracked_config(sb, tmp_path):
    core, dispatch = sb
    assert hasattr(core, "merge_overlay"), f"Servbot at {SERVBOT_SRC} has no config overlay: merge its branch cfgsplit1 (m7-cfgsplit1) first"
    base = dispatch.load_panes(config_with_overlay(core, tmp_path / "a", None))      # no overlay: the tracked defaults, no error
    cfg = config_with_overlay(core, tmp_path / "b", FIXTURE_OVERLAY)
    assert cfg["overlay_loaded"] is True
    panes = dispatch.load_panes(cfg)
    assert set(panes) == set(base) and base["mml-coder"]["enabled"] and not panes["mml-coder"]["enabled"]
    assert panes["mml-coder4"]["model"] == "gemini-4-neon" and panes["mml-coder4"]["kind"] == "agy" and base["mml-coder4"]["model"] == "claude-opus-5-6"
    assert panes["mml-coder4"]["effort"] == base["mml-coder4"]["effort"] == "medium"
    assert panes["mml-coder4"]["lane"] == "lane4" and panes["mml-coder4"]["worktrees"] == base["mml-coder4"]["worktrees"]   # the binding stays
    assert not panes["mml-reviewer3"]["enabled"] and panes["mml-neon"]["enabled"] and not base["mml-neon"]["enabled"]
    for n in set(panes) - {"mml-coder", "mml-coder4", "mml-reviewer3", "mml-neon"}:
        assert panes[n] == base[n], n


def assert_overlay_pane_choices(raw):
    import yaml
    assert set(raw) <= {"panes", "prompt_extra", "tips", "pre_review"}, sorted(raw)
    tracked = yaml.safe_load((ROOT / "config" / "servbot.yaml").read_text())["panes"]
    for n, c in (raw.get("panes") or {}).items():
        assert isinstance(c, dict) and set(c) <= {"model", "effort", "enabled", "agent"}, (n, c)
        assert n in tracked, f"{n}: a pane the tracked config does not bind (lane, worktree, sections)"


def own_overlay():
    """This checkout's own installed overlay, or None. A lane never reads the main checkout's untracked live overlay: that file
    follows master's pane list, not the lane's tracked config (toolcarry1 review #3, m7-toolcarry2)."""
    return INSTALLED_OVERLAY if INSTALLED_OVERLAY.is_file() else None


@pytest.mark.parametrize("which", ["fixture", "installed"])
def test_the_overlay_holds_only_per_day_pane_choices_and_loads(sb, tmp_path, which):
    core, dispatch = sb
    overlay = FIXTURE_OVERLAY if which == "fixture" else own_overlay()
    if overlay is None:
        pytest.skip(f"no overlay installed in this checkout at {INSTALLED_OVERLAY} (the tracked defaults apply)")
    import yaml
    assert_overlay_pane_choices(yaml.safe_load(overlay.read_text()) or {})
    cfg = config_with_overlay(core, tmp_path, overlay)
    panes = dispatch.load_panes(cfg)
    assert {p["model"] for p in panes.values()} <= set(cfg["models"])


def test_the_overlay_accepts_orchestrator_keys_and_loads(sb, tmp_path):
    core, _ = sb
    overlay = tmp_path / "orchestrator.yaml"
    overlay.write_text("prompt_extra: task context\ntips: {enabled: true}\npre_review: {command: [check]}\n")
    import yaml
    raw = yaml.safe_load(overlay.read_text())
    assert_overlay_pane_choices(raw)
    cfg = config_with_overlay(core, tmp_path / "config", overlay)
    for key, value in raw.items():
        if isinstance(value, dict):
            assert all(cfg[key][k] == v for k, v in value.items())
        else:
            assert cfg[key] == value


def test_the_overlay_rejects_unknown_top_level_keys():
    with pytest.raises(AssertionError):
        assert_overlay_pane_choices({"unknown_key": True})


def test_the_overlay_rejects_unknown_pane_keys():
    with pytest.raises(AssertionError, match="unknown_key"):
        assert_overlay_pane_choices({"panes": {"mml-reviewer2": {"unknown_key": True}}})


def test_servbot_rejects_an_invalid_overlay_agent(sb, tmp_path):
    core, _ = sb
    overlay = tmp_path / "invalid-agent.yaml"
    overlay.write_text("panes:\n  mml-reviewer2: {agent: unknown}\n")
    with pytest.raises(core.Usage, match="agent 'unknown' must be one of"):
        config_with_overlay(core, tmp_path, overlay)


# Labels against the running panes (m7-sblabels1 r1; user 2026-11-27 ~14:05: tasks and panes carry model + effort labels). Every enabled pane's
# Servbot model + effort must equal the model + effort its active team profile starts it with (tools/team_profile.py resolves the profile the way
# tools/team.sh does), so a label can no longer drift from the running pane (mml-reviewer/mml-reviewer2 were registered `opus-5.5-high` for weeks
# while running Opus medium). HAND_STARTED lists the exact agent, model and effort used for each hand-started pane. Every other
# enabled pane is compared with its profile whatever agent its label claims, so a wrong label cannot exempt itself (m7-sblabels1 r1 review P2: a
# Sol coder or reviewer labelled gemini-4-neon was skipped); a pane with neither a profile nor its pair is drift. Checked for the tracked
# defaults, synthetic overlays with drifted labels (the controls), and, where they exist, the installed overlays of this checkout (config/local/:
# the orchestrator's main checkout).
HAND_STARTED = {
    "mml-neon": ("agy", "gemini-4-neon", "medium"),    # started by hand in the "MML Lane 6" tab (config/servbot.yaml)
    "mml-coder4": ("agy", "gemini-4-neon", "medium"),  # lane4-switch.sh neon: agy --model gemini-4-neon-medium
    # User 2026-11-28 01:1x: herdr agent start mml-reviewer2 --kind agy ... -- --model claude-opus-5-5-medium ...
    "mml-reviewer2": ("agy", "claude-opus-5-5", "medium"),
}
PROFILES = ROOT / "config" / "team-profiles.yaml"
INSTALLED_PROFILES_OVERLAY = ROOT / "config" / "local" / "team-profiles.local.yaml"


def label_drift(core, dispatch, cfg, profiles_file):
    """(drift, by_hand): `drift` lists each enabled pane whose Servbot agent/model/effort differs from its active team profile's (or, for a pane
    with no profile, from its HAND_STARTED pair); `by_hand` the enabled panes at exactly their HAND_STARTED pair. The pane's own label never
    decides whether it is compared."""
    import team_profile as tp
    data = tp.load(str(profiles_file))
    active = data["active"]
    drift, by_hand = [], []
    for name, p in sorted(dispatch.load_panes(cfg).items()):
        if not p["enabled"]:
            continue
        got = (p["agent"], p["model"], p["effort"])
        if HAND_STARTED.get(name) == got:
            by_hand.append(name)
            continue
        key = name[len("mml-"):] if name.startswith("mml-") else None
        if key not in tp.KEYS:
            hand = HAND_STARTED.get(name)
            drift.append(f"{name}: Servbot {got[0]} {got[1]} {got[2] or '(no effort)'}, but "
                         + (f"{name} is started by hand only as {' '.join(hand)}" if hand else "no team profile or hand-started pair names it"))
            continue
        spec = tp.resolve(data["profiles"], active, tp.group_of(key), key)
        want = (str(spec["model"]), str(spec["effort"]) if spec.get("effort") else None)
        if (p["model"], p["effort"]) != want or p["agent"] != spec["agent"]:
            drift.append(f"{name}: Servbot {p['agent']} {p['model']} {p['effort'] or '(no effort)'}, profile {active} starts {spec['agent']} {want[0]} {want[1] or '(no effort)'}")
    return drift, by_hand


def profiles_copy(tmp_path, overlay=None):
    """config/team-profiles.yaml copied alone (its overlay left out), or with `overlay` (a path or text) where it names one."""
    d = tmp_path / "profiles"
    (d / "local").mkdir(parents=True, exist_ok=True)
    f = d / "team-profiles.yaml"
    f.write_text(PROFILES.read_text())
    if overlay is not None:
        (d / "local" / "team-profiles.local.yaml").write_text(overlay.read_text() if isinstance(overlay, Path) else overlay)
    return f


def test_each_enabled_panes_labels_are_what_its_team_profile_starts(sb, tmp_path):
    core, dispatch = sb
    assert hasattr(core, "pane_labels"), f"Servbot at {SERVBOT_SRC} has no labels: merge its branch sblabels1 (m7-sblabels1) first"
    drift, by_hand = label_drift(core, dispatch, committed_config(core, tmp_path), profiles_copy(tmp_path / "a"))
    assert drift == [] and by_hand == []           # the tracked defaults: profile lean's defaults, mml-neon disabled
    # the synthetic overlay: mml-coder4 on Neon (by hand), mml-neon on; the rest unchanged
    drift, by_hand = label_drift(core, dispatch, config_with_overlay(core, tmp_path / "b", FIXTURE_OVERLAY), profiles_copy(tmp_path / "b"))
    assert drift == [] and by_hand == ["mml-coder4", "mml-neon"]


def test_opus_is_5_6_and_the_agy_lane_keeps_5_5(sb, tmp_path):
    """User 2026-12-21: `--model opus` reaches the 5.6 panes; mml-coder3 under agy keeps claude-opus-5-5, through lean.opus55_medium."""
    import team_profile as tp
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    assert cfg["models"]["opus"]["alias_of"] == "claude-opus-5-6"
    opus = {n for n, p in dispatch.load_panes(cfg).items() if p["model"].startswith("claude-opus")}
    assert opus and {dispatch.load_panes(cfg)[n]["model"] for n in opus} == {"claude-opus-5-6"}
    overlay = "profiles:\n  lean:\n    coders:\n      per_pane:\n        mml-coder3: lean.opus55_medium\n"
    data = tp.load(str(profiles_copy(tmp_path, overlay)))
    assert tp.resolve(data["profiles"], "lean", "coders", "coder3")["model"] == "claude-opus-5-5"
    assert tp.resolve(data["profiles"], "lean", "coders", "coder2")["model"] == "claude-opus-5-6"


# m7-opuscfg20a: the models of the orchestrator's overlay of 2026-12-21 (`models:` block and the lean profiles) are tracked, so a missing
# overlay already gives them. Expected values are this fixed table (the user's rulings), never read back from the files under test.
NO_OVERLAY_MODELS = {"mml-coder2": "claude-opus-5-6", "mml-coder4": "claude-opus-5-6", "mml-reviewer": "claude-opus-5-6",
                     "mml-reviewer2": "claude-opus-5-6", "mml-reviewer3": "claude-opus-5-6", "mml-reviewer4": "claude-opus-5-6",
                     "mml-coder7": "gpt-6.3-astra", "mml-coder8": "gpt-6.3-astra"}


def test_without_an_overlay_the_opus_panes_run_5_6_and_the_astra_lanes_6_3(sb, tmp_path):
    import team_profile as tp
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    for name in ("claude-opus-5-6", "claude-opus-5-5", "gpt-6.3-astra"):
        assert name in cfg["models"] and "alias_of" not in cfg["models"][name], name
    assert cfg["models"]["opus"]["alias_of"] == "claude-opus-5-6"
    panes = dispatch.load_panes(cfg)
    assert {n: panes[n]["model"] for n in NO_OVERLAY_MODELS} == NO_OVERLAY_MODELS
    data = tp.load(str(profiles_copy(tmp_path)))          # no overlay
    assert data["active"] == "lean"
    for pane, model in NO_OVERLAY_MODELS.items():
        group = "reviewers" if "reviewer" in pane else "coders"
        got = tp.resolve(data["profiles"], "lean", group, pane.removeprefix("mml-"))
        assert got["model"] == model, pane
    assert tp.resolve(data["profiles"], "lean", "coders", "coder7")["effort"] == "medium"
    # a corrupted input fails: the Astra lane put back on Sol in the profile is seen
    bad = profiles_copy(tmp_path / "bad", "profiles:\n  lean:\n    coders:\n      per_pane:\n        mml-coder7: lean.sol_medium\n")
    assert tp.resolve(tp.load(str(bad))["profiles"], "lean", "coders", "coder7")["model"] != NO_OVERLAY_MODELS["mml-coder7"]


def test_the_hand_started_reviewer2_override_matches(sb, tmp_path):
    core, dispatch = sb
    overlay = tmp_path / "reviewer2.yaml"
    overlay.write_text("panes:\n  mml-reviewer2: {agent: agy, model: claude-opus-5-5, effort: medium}\n")
    cfg = config_with_overlay(core, tmp_path, overlay)
    assert label_drift(core, dispatch, cfg, profiles_copy(tmp_path)) == ([], ["mml-reviewer2"])


def test_a_drifted_label_is_found(sb, tmp_path):
    """The control: a reviewer whose Servbot effort says high while its profile starts it at medium, and a coder whose model is another."""
    core, dispatch = sb
    assert hasattr(core, "pane_labels"), f"Servbot at {SERVBOT_SRC} has no labels: merge its branch sblabels1 (m7-sblabels1) first"
    ov = tmp_path / "drift.yaml"
    ov.write_text("panes:\n  mml-reviewer: {effort: high}\n  mml-coder3: {model: opus-5.5-high}\n")   # an alias keeps the pane's own effort
    drift, _ = label_drift(core, dispatch, config_with_overlay(core, tmp_path, ov), profiles_copy(tmp_path))
    assert drift == ["mml-coder3: Servbot claude claude-opus-5-5 medium, profile lean starts codex gpt-6.1-sol medium",
                     "mml-reviewer: Servbot claude claude-opus-5-6 high, profile lean starts claude claude-opus-5-6 medium"]


@pytest.mark.parametrize("overlay, found", [
    # the review's probe (m7-sblabels1 r1 review, P2): a team coder or reviewer labelled Neon is not started by hand, so it is drift
    ("mml-coder3: {model: gemini-4-neon}", ["mml-coder3: Servbot agy gemini-4-neon medium, profile lean starts codex gpt-6.1-sol medium"]),
    ("mml-reviewer5: {model: gemini-4-neon}", ["mml-reviewer5: Servbot agy gemini-4-neon medium, profile lean starts codex gpt-6.1-sol medium"]),
    # the hand-started panes only at the model + effort they are started with; anything else is compared with the profile, or has none
    ("mml-coder4: {model: gemini-4-neon, effort: high}", ["mml-coder4: Servbot agy gemini-4-neon high, profile lean starts claude claude-opus-5-6 medium"]),
    ("mml-reviewer2: {agent: agy, effort: high}", ["mml-reviewer2: Servbot agy claude-opus-5-6 high, profile lean starts claude claude-opus-5-6 medium"]),
    ("mml-neon: {model: claude-opus-5-5, effort: medium, enabled: true}",
     ["mml-neon: Servbot claude claude-opus-5-5 medium, but mml-neon is started by hand only as agy gemini-4-neon medium"]),
])
def test_a_pane_labelled_as_started_by_hand_does_not_exempt_itself(sb, tmp_path, overlay, found):
    """The control for the exception: only the known hand-started pane/model pairs (HAND_STARTED) skip the profile comparison."""
    core, dispatch = sb
    assert hasattr(core, "pane_labels"), f"Servbot at {SERVBOT_SRC} has no labels: merge its branch sblabels1 (m7-sblabels1) first"
    ov = tmp_path / "hand.yaml"
    ov.write_text(f"panes:\n  {overlay}\n")
    drift, by_hand = label_drift(core, dispatch, config_with_overlay(core, tmp_path, ov), profiles_copy(tmp_path))
    assert (drift, by_hand) == (found, [])


def test_the_installed_overlays_label_the_panes_as_their_profile_starts_them(sb, tmp_path):
    """This checkout's own overlays (config/local/), as the dispatcher reads them: in a lane worktree there are none (skipped)."""
    core, dispatch = sb
    if not INSTALLED_OVERLAY.is_file():
        pytest.skip(f"no overlay installed at {INSTALLED_OVERLAY} (the tracked defaults apply: checked above)")
    assert hasattr(core, "pane_labels"), f"Servbot at {SERVBOT_SRC} has no labels: merge its branch sblabels1 (m7-sblabels1) first"
    prof = profiles_copy(tmp_path, INSTALLED_PROFILES_OVERLAY if INSTALLED_PROFILES_OVERLAY.is_file() else None)
    drift, by_hand = label_drift(core, dispatch, config_with_overlay(core, tmp_path, INSTALLED_OVERLAY), prof)
    assert drift == [], "\n".join(drift + ["fix config/local/servbot.local.yaml: tools/cfgoverlay.py set-pane config/servbot.yaml PANE model=M effort=E"])


# The codex.fresh_screen pattern against real Codex screens (m7-sbnew1 r1, 2026-11-26; tests/fixtures/servbot-codex/, paths redacted to ~/MML1): read
# whole, a fresh screen after /new matches at its very end at 69 rows (a scratch pane and the team pane mml-reviewer5) and at 34 rows. The last 60
# rows of a 69-row screen (what Servbot's `--lines 60` read gave before ~/servbot e7e621c) lose the banner on row 2 and are refused: that was the
# cause of the refused /new resets, fixed in Servbot's read, not in the pattern. Refused too: the transcript of a turn and a typed prompt. The
# startup screen before ready matches the pattern: Servbot refuses it on herdr's `ready` flag (its test_a_codex_pane_that_is_busy_after_the_reset_...).
CODEX_SCREENS = ROOT / "tests" / "fixtures" / "servbot-codex"


def codex_fresh(core, dispatch, tmp_path, name):
    """Servbot's rule (Dispatcher._screen_fresh): the cleaned screen matches the committed codex.fresh_screen and the last match ends the text."""
    rx = core.fresh_screen(committed_config(core, tmp_path), "codex")
    assert rx, "config/servbot.yaml has no codex.fresh_screen"
    text = dispatch.Dispatcher._clean_screen((CODEX_SCREENS / name).read_text(encoding="utf-8"))
    ends = [m.end() for m in re.finditer(rx, text)]
    return bool(ends) and ends[-1] == len(text)


@pytest.mark.parametrize("name, rows, fresh", [
    ("new-69rows.txt", 69, True),                  # after /new, scratch pane, read whole
    ("new-69rows-team-pane.txt", 69, True),        # mml-reviewer5 after a refused /new, read whole (read-only capture)
    ("new-34rows.txt", 34, True),                  # after /new on a 34-row pane
    ("start-ready-33rows.txt", 33, True),          # a newly started Codex, ready: a fresh session too
    ("boot-before-ready-33rows.txt", 33, True),    # before ready: refused by the ready flag, not by the pattern
    ("new-69rows-last60.txt", 60, False),          # the last 60 rows of new-69rows.txt: no banner
    ("turn-69rows.txt", 69, False),                # a `!echo` turn's transcript above the prompt
    ("typed-69rows.txt", 68, False),               # text typed in the prompt
])
def test_the_codex_fresh_screen_on_real_screens(sb, tmp_path, name, rows, fresh):
    core, dispatch = sb
    assert len((CODEX_SCREENS / name).read_text(encoding="utf-8").splitlines()) == rows
    assert codex_fresh(core, dispatch, tmp_path, name) is fresh


def test_the_60_row_fixture_is_the_bottom_of_the_69_row_one():
    full = (CODEX_SCREENS / "new-69rows.txt").read_text(encoding="utf-8").splitlines()
    assert (CODEX_SCREENS / "new-69rows-last60.txt").read_text(encoding="utf-8").splitlines() == full[-60:]
    assert any(">_ OpenAI Codex (v" in line for line in full[:9]) and not any("OpenAI Codex" in line for line in full[-60:])


@pytest.mark.parametrize("footer", ["enter to confirm · esc to cancel", "Enter to confirm · Esc to cancel"])
def test_claude_exit_dialog(footer):
    import yaml
    config = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())
    dialog = re.compile(config["claude"]["exit_dialog"])
    screen = f"""  Background work is running
  The following will stop when you exit:

  shell · Wait until all seven job IDs are printed

  ❯ 1. Exit and stop tasks
    2. Move to background and exit
    3. Stay

  {footer}
"""
    assert dialog.search(screen)
    assert not dialog.search("Earlier dialog:\n" + screen + "\n❯ Next prompt")
    second = screen.replace("❯ 1.", "  1.").replace("    2.", "  ❯ 2.")
    assert not dialog.search(second)


# The Claude relaunch's start line (Servbot claudefresh1, m7-claudefresh1 r1): config/servbot.yaml's `claude.start` is a command whose output, one
# argument per line, must be exactly what team.sh starts the pane with (tools/team_profile.py's record, the stopgap .team/orch/claude-refresh.sh's line),
# for every pane the active profile runs as Claude; a pane it runs as another agent exits 4 (Servbot then skips it, never starting it as Claude).
def test_the_claude_start_command_gives_each_claude_panes_team_profile_line(sb, tmp_path):
    core, dispatch = sb
    cfg = committed_config(core, tmp_path)
    spec = (cfg.get("claude") or {}).get("start")
    assert isinstance(spec, dict) and spec["command"][-2:] == ["--start-args", "{name}"]
    rec = subprocess.run([sys.executable, "tools/team_profile.py", "--file", "config/team-profiles.yaml"], cwd=ROOT, capture_output=True, text=True, check=True)
    lines = {f[0]: f[1:] for f in (l.split("\x1f") for l in rec.stdout.splitlines()[1:])}
    seen = set()
    for key, (agent, *want) in lines.items():
        name = f"mml-{key}"
        argv = [sys.executable if w == ".venv/bin/python" else w.replace("{name}", name) for w in spec["command"]]
        r = subprocess.run(argv, cwd=ROOT, capture_output=True, text=True)
        if agent == "claude":
            assert r.returncode == 0 and r.stdout.split("\n")[:-1] == want, (name, r.stdout, r.stderr)
            seen.add(agent)
        else:
            assert r.returncode == 4 and f"runs {agent}" in r.stderr, (name, r.returncode, r.stderr)
    assert "claude" in seen   # at least one Claude pane in the profile this checkout runs
    try:
        from servbot import relaunch
    except ImportError:
        return   # an installed Servbot before claudefresh1: the command itself was checked above
    claude_key = next(k for k, (agent, *_) in lines.items() if agent == "claude")
    assert relaunch.start_args(relaunch.start_spec(cfg, {}), cfg, f"mml-{claude_key}", "w1:p1") == lines[claude_key][1:]
    assert dispatch.load_panes(cfg)   # the block passes Servbot's own check of it


def test_installed_case_never_reads_a_foreign_overlay(sb, tmp_path, monkeypatch):
    """A lane (no overlay of its own) skips `[installed]`, even when the main checkout's overlay is broken: it is never read."""
    foreign = tmp_path / "main"
    overlay = foreign / "config/local/servbot.local.yaml"
    overlay.parent.mkdir(parents=True)
    overlay.write_text("unknown_key: true\npanes: {mml-not-a-pane: {model: future-model}}\n")
    monkeypatch.setattr(sys.modules[__name__], "INSTALLED_OVERLAY", tmp_path / "lane/config/local/servbot.local.yaml")
    monkeypatch.setattr(subprocess, "check_output", lambda *a, **kw: str(foreign / ".git"))
    with pytest.raises(pytest.skip.Exception):
        test_the_overlay_holds_only_per_day_pane_choices_and_loads(sb, tmp_path, "installed")


def test_the_dispatch_text_forbids_the_dialog_tools_and_names_the_one_question_channel():
    """m7-slcodex1 (sesslog 2026-12-07 item 7): 24 `request_user_input_async` questions, 3 answered. The tracked dispatch text forbids both Codex
    dialog tools and names the one channel, a `QUESTION:` line in the report or review, which [C22] names too."""
    import yaml
    extra = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())["prompt_extra"]
    for tool in ("request_user_input_async", "send_message_to_user_async"):
        assert f"never `{tool}`" in extra or f"`{tool}`" in extra.split("never", 1)[-1]
    assert "`QUESTION:` line" in extra and "[C22]" in extra
    rules = (ROOT / "docs/lane-rules.md").read_text()
    c22 = rules[rules.index("[C22]"):rules.index("- [C30]")]
    assert "one question channel" in c22 and "request_user_input_async" in c22
