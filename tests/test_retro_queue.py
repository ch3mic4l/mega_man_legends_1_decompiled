"""tools/orch/retro_queue.py: the `servbot add` command it builds, idempotence, the window's list of changes-requested reviews (edges included),
the previous retro, --dry-run, the exit codes (0 added / there / dry run; 2 error, one line, no traceback), and the template's placeholders.
No real command starts: Servbot, git, Herdr and the flow report are faked through `_run`."""
import json
import re
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import retro_queue as rq  # noqa: E402
sys.path.insert(0, str(ROOT / "tools"))
import flowreport  # noqa: E402
import flowstore as fs  # noqa: E402

REAL_RUN = rq._run
NOW = 1_800_000_000.0
H = 3600.0
BASE_MODEL = "fixture-coder"


@pytest.fixture(autouse=True)
def no_real_commands(monkeypatch):
    """Tests that need to run a command use the fakes below."""
    def refuse(cmd, **kw):
        raise AssertionError(f"a test started a real command: {cmd!r}")
    monkeypatch.setattr(rq.subprocess, "run", refuse)


def rev(id, finished, verdict="VERDICT: CHANGES REQUESTED", state="done", role="review", report="auto", of="x"):
    return {"id": id, "role": role, "state": state, "finished": finished, "note": verdict, "of": of,
            "report": f"/r/{id}.md" if report == "auto" else report}


def make_db(orch):
    """ORCH/flow.db with the current schema when it is not there yet (what a real flow report run leaves)."""
    orch.mkdir(parents=True, exist_ok=True)
    if (orch / "flow.db").exists():
        return
    st = fs.FlowStore.open_rw(orch / "flow.db")
    try:
        with st.transaction():
            st.ensure_schema()
    finally:
        st.close()


class Fake:
    """Answers the retro's subprocess calls, including the shared flowreport Herdr reader."""

    def __init__(self, tasks, repo, fr_rc=0, add_rc=0, ls_out=None, *, live=("coder",), herdr_result=None):
        self.tasks, self.repo, self.fr_rc, self.add_rc, self.ls_out = tasks, repo, fr_rc, add_rc, ls_out
        self.live, self.herdr_result = live, herdr_result
        self.git_log = {}
        self.calls = []

    def __call__(self, cmd, cwd=None, *, timeout=None):
        self.calls.append(list(cmd))
        if cmd == ["herdr", "agent", "list"]:
            assert timeout == 5
            if self.herdr_result is not None:
                rc, out = self.herdr_result
                return rc, out, ""
            agents = [
                {"pane_id": f"pane_{i}", "terminal_id": f"term_{i}", "agent": "codex", "name": name,
                 "terminal_title_stripped": name, "cwd": self.repo, "agent_status": "working"}
                for i, name in enumerate(self.live, 1)
            ]
            return 0, json.dumps({"result": {"agents": agents}}), ""
        if cmd[0] == "git" and "log" in cmd:
            rng = cmd[-1]
            if rng not in self.git_log:
                return 128, "", "fatal: bad revision"
            return 0, self.git_log[rng], ""
        if cmd[0] == "git":
            return 0, f"worktree {self.repo}\nHEAD abc\n", ""
        if cmd[0] == "servbot" and cmd[1] == "ls":
            return 0, self.ls_out if self.ls_out is not None else json.dumps(self.tasks), ""
        if cmd[0] == "servbot" and cmd[1] == "add":
            return self.add_rc, "added\n", "refused: nope" if self.add_rc else ""
        if cmd[1].endswith("flowreport.py"):
            if self.fr_rc in (0, 1) and "--dry-run" not in cmd:  # a real run of the flow report makes the database (version 2)
                make_db(Path(self.repo) / ".team" / "orch")
            return self.fr_rc, "", "flowreport: error: boom" if self.fr_rc not in (0, 1) else ""
        raise AssertionError(f"unexpected command {cmd!r}")

    def of(self, verb):
        return [c for c in self.calls if (c[0] == "servbot" and c[1] == verb) or (verb == "flowreport" and c[0] != "servbot" and c[0] != "git" and c[1].endswith("flowreport.py"))]


@pytest.fixture
def fake(monkeypatch, tmp_path):
    write_config(tmp_path, {"coder": {"model": BASE_MODEL, "roles": ["code"]}})

    def make(tasks=(), **kw):
        (tmp_path / ".team").mkdir(exist_ok=True)
        f = Fake(list(tasks), str(tmp_path), **kw)
        monkeypatch.setattr(rq, "_run", f)
        monkeypatch.setattr(flowreport, "_run", f)
        return f
    return make


def write_config(repo, panes, overlay=None):
    config = repo / "config"
    config.mkdir(exist_ok=True)
    (config / "servbot.yaml").write_text(yaml.safe_dump({
        "overlay": "local/servbot.local.yaml",
        "models": {
            BASE_MODEL: {"agent": "codex"},
            "gpt-6.1-sol": {"agent": "codex"},
            "gpt-6.2-sol": {"agent": "codex"},
            "gpt-6.2-sol-high": {"model": "gpt-6.2-sol"},
            "codex": {"model": "gpt-6.1-sol"},
        },
        "panes": panes,
    }, sort_keys=False))
    if overlay is not None:
        (config / "local").mkdir(exist_ok=True)
        (config / "local" / "servbot.local.yaml").write_text(yaml.safe_dump({"panes": overlay}))


def go(*args):
    return rq.main(["--now", str(NOW), "--date", "2026-11-17", *args])


def sets_of(cmd):
    return {c.split("=", 1)[0]: c.split("=", 1)[1] for i, c in enumerate(cmd) if i and cmd[i - 1] == "--set"}


# ---- the command ----------------------------------------------------------------------------------------------------------------

def test_adds_one_task_with_the_exact_command(fake, tmp_path):
    f = fake([rev("a-review", NOW - H, of="mml-a"), rev("b-review", NOW - 2 * H, of="mml-b")])
    (tmp_path / ".team" / "retro-2026-11-16.md").write_text("x")
    assert go() == 0
    (add,) = f.of("add")
    team = str(tmp_path / ".team")
    assert add[:11] == ["servbot", "add", "--queue", "mml", "--model", BASE_MODEL, "--role", "code", "--template", "retro", "--set"]
    assert add[-3:] == ["--report", f"{team}/retro-2026-11-17.md", "retro-2026-11-17"]
    s = sets_of(add)
    assert s["date"] == "2026-11-17"
    assert s["flow_report"] == f"{team}/orch/flow-report.md" and "flow_json" not in s
    assert s["prev_retro"] == f"{team}/retro-2026-11-16.md"
    # oldest finished review first, one line each, the reviewed task named
    assert s["reviews"].splitlines() == ["   - `/r/b-review.md` (review of mml-b)", "   - `/r/a-review.md` (review of mml-a)"]
    assert "--lane" not in add and "--of" not in add


def test_model_follows_coders_switched_to_62_in_overlay(fake, tmp_path):
    f = fake(live=("first", "second"))
    write_config(tmp_path, {name: {"model": "gpt-6.1-sol", "roles": ["code"]} for name in ("first", "second")},
                 {"first": {"model": "gpt-6.2-sol"}, "second": {"model": "gpt-6.2-sol"}})
    assert go() == 0
    assert f.of("add")[0][5] == "gpt-6.2-sol"


@pytest.mark.parametrize("tie, expected", [(False, "gpt-6.2-sol"), (True, BASE_MODEL)])
def test_mixed_models_use_most_panes_then_first_pane_name(fake, tmp_path, tie, expected):
    f = fake(live=("z-coder", "m-coder", "a-coder"))
    write_config(tmp_path, {
        "z-coder": {"model": "gpt-6.2-sol", "roles": ["code"]},
        "m-coder": {"model": "gpt-6.2-sol-high", "roles": ["code", "review"]},
        "a-coder": {"model": BASE_MODEL, "roles": ["code"]},
    }, {"m-coder": {"enabled": False}} if tie else None)
    assert go() == 0
    assert f.of("add")[0][5] == expected


def test_reviewer_and_disabled_code_panes_do_not_vote(fake, tmp_path):
    f = fake(live=("a-disabled", "b-reviewer", "c-legacy-reviewer", "z-coder"))
    write_config(tmp_path, {
        "a-disabled": {"model": "gpt-6.1-sol", "roles": ["code"]},
        "b-reviewer": {"model": "gpt-6.1-sol", "roles": ["review"], "sections": ["Coder rules"], "lane": "review"},
        "c-legacy-reviewer": {"model": "codex"},
        "z-coder": {"model": "gpt-6.2-sol", "roles": ["code"]},
    }, {"a-disabled": {"enabled": False}})
    assert go() == 0
    assert f.of("add")[0][5] == "gpt-6.2-sol"


def test_coder_with_codex_alias_votes(fake, tmp_path):
    f = fake(live=("coder",))
    write_config(tmp_path, {"coder": {"model": "codex", "roles": ["code"]}})
    assert go() == 0
    assert f.of("add")[0][5] == "gpt-6.1-sol"


def test_config_only_coder_does_not_vote(fake, tmp_path):
    f = fake(live=("z-coder",))
    write_config(tmp_path, {
        "a-absent": {"model": "gpt-6.1-sol", "roles": ["code"]},
        "z-coder": {"model": "gpt-6.1-sol", "roles": ["code"]},
    }, {"z-coder": {"model": "gpt-6.2-sol"}})
    assert go() == 0
    assert f.of("add")[0][5] == "gpt-6.2-sol"


@pytest.mark.parametrize("herdr_result", [(1, ""), (0, "not JSON")], ids=["unavailable", "malformed-json"])
def test_unreadable_herdr_is_exit_2_before_flowreport(fake, capsys, herdr_result):
    f = fake(herdr_result=herdr_result)
    assert go() == 2
    assert capsys.readouterr().err == "retro_queue: error: cannot read the live Herdr pane layout\n"
    assert not f.of("flowreport") and not f.of("add")


@pytest.mark.parametrize("live", [(), ("reviewer",)], ids=["empty", "review-only"])
def test_no_enabled_live_code_pane_is_exit_2_before_flowreport(fake, tmp_path, capsys, live):
    f = fake(live=live)
    write_config(tmp_path, {
        "coder": {"model": BASE_MODEL, "roles": ["code"]},
        "reviewer": {"model": BASE_MODEL, "roles": ["review"]},
    })
    assert go() == 2
    assert capsys.readouterr().err == "retro_queue: error: no enabled live Servbot pane takes code tasks\n"
    assert not f.of("flowreport") and not f.of("add")


def test_explicit_model_bypasses_auto_selection(fake, tmp_path):
    f = fake(herdr_result=(1, ""))
    write_config(tmp_path, {"coder": {"model": "gpt-6.2-sol", "roles": ["code"]}})
    assert go("--model", BASE_MODEL) == 0
    assert f.of("add")[0][5] == BASE_MODEL
    assert ["herdr", "agent", "list"] not in f.calls


def test_flowreport_runs_with_the_notify_agent_unless_dry_run(fake):
    f = fake()
    assert go() == 0
    (fr,) = f.of("flowreport")
    assert fr[fr.index("--notify-agent") + 1] == "mml-orchestrator" and "--dry-run" not in fr
    assert fr[fr.index("--now") + 1] == repr(NOW) and fr[fr.index("--window-hours") + 1] == "24"
    f2 = fake()
    assert go("--notify-agent", "") == 0
    assert "--notify-agent" not in f2.of("flowreport")[0]


def test_no_reviews_and_no_previous_retro(fake):
    f = fake([rev("ok", NOW - H, verdict="VERDICT: APPROVE")])
    assert go() == 0
    s = sets_of(f.of("add")[0])
    assert "prev_retro" not in s and s["reviews"].startswith("   (none")


def test_default_date_is_the_local_day_of_now(fake):
    import time
    f = fake()
    assert rq.main(["--now", str(NOW)]) == 0
    assert f.of("add")[0][-1] == "retro-" + time.strftime("%Y-%m-%d", time.localtime(NOW))


# ---- idempotence ----------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("state", ["queued", "running", "done", "failed", "cancelled"])
def test_existing_task_in_any_state_adds_nothing(fake, capsys, state):
    f = fake([{"id": "mml-retro-2026-11-17", "state": state, "role": "code"}])
    assert go() == 0
    assert f.calls.count(["herdr", "agent", "list"]) == 1
    assert not f.of("add") and not f.of("flowreport")
    assert "mml-retro-2026-11-17 exists already" in capsys.readouterr().out


def test_another_days_retro_does_not_block(fake):
    f = fake([{"id": "mml-retro-2026-11-16", "state": "done", "role": "code"}])
    assert go() == 0 and len(f.of("add")) == 1


# ---- the window's reviews -------------------------------------------------------------------------------------------------------

def test_window_edges_are_included_and_outside_is_not():
    tasks = [rev("start", NOW - 24 * H), rev("end", NOW), rev("too-old", NOW - 24 * H - 1), rev("future", NOW + 1)]
    assert [r for r, _ in rq.changes_reviews(tasks, NOW, 24)] == ["/r/start.md", "/r/end.md"]


def test_only_finished_review_tasks_with_changes_and_a_report():
    tasks = [rev("chg", NOW - H), rev("lower", NOW - H, verdict="verdict: changes requested"), rev("appr", NOW - H, verdict="VERDICT: APPROVE"),
             rev("running", NOW - H, state="running"), rev("coder", NOW - H, role="code"), rev("noreport", NOW - H, report=None),
             rev("nofinish", None), rev("nonote", NOW - H, verdict=None)]
    assert sorted(r for r, _ in rq.changes_reviews(tasks, NOW, 24)) == ["/r/chg.md", "/r/lower.md"]


def test_window_hours_is_used(fake):
    f = fake([rev("six", NOW - 6 * H), rev("five", NOW - 5 * H)])
    assert go("--window-hours", "5.5") == 0
    assert "five" in sets_of(f.of("add")[0])["reviews"] and "six" not in sets_of(f.of("add")[0])["reviews"]
    assert f.of("flowreport")[0][f.of("flowreport")[0].index("--window-hours") + 1] == "5.5"


# ---- the previous retro ---------------------------------------------------------------------------------------------------------

def test_previous_retro_is_the_newest_strictly_before_the_date(tmp_path):
    for n in ["retro-2026-11-10.md", "retro-2026-11-16.md", "retro-2026-11-17.md", "retro-2026-11-18.md", "retro-2026-11-16.md.bak",
              "retro-notes.md", "retro-2026-11-1.md"]:
        (tmp_path / n).write_text("x")
    assert rq.previous_retro(tmp_path, "2026-11-17") == str(tmp_path / "retro-2026-11-16.md")
    assert rq.previous_retro(tmp_path, "2026-11-10") is None
    assert rq.previous_retro(tmp_path / "missing", "2026-11-17") is None


# ---- --dry-run ------------------------------------------------------------------------------------------------------------------

def test_dry_run_prints_the_command_and_adds_nothing(fake, capsys):
    f = fake([rev("r", NOW - H)])
    assert go("--dry-run") == 0
    assert not f.of("add")
    (fr,) = f.of("flowreport")
    assert "--dry-run" in fr and "--notify-agent" not in fr  # nothing written, nobody pinged
    out = capsys.readouterr().out
    assert "1 changes-requested review(s)" in out and out.splitlines()[1].startswith(f"servbot add --queue mml --model {BASE_MODEL} --role code --template retro")


def test_dry_run_still_stops_for_an_existing_task(fake, capsys):
    f = fake([{"id": "mml-retro-2026-11-17", "state": "queued", "role": "code"}])
    assert go("--dry-run") == 0 and not f.of("flowreport") and "exists already" in capsys.readouterr().out


# ---- errors: exit 2, one line, nothing added ------------------------------------------------------------------------------------

def test_flowreport_exit_1_is_not_an_error_but_2_is(fake, capsys):
    f = fake(fr_rc=1)
    assert go() == 0 and len(f.of("add")) == 1
    f = fake(fr_rc=2)
    assert go() == 2 and not f.of("add")
    err = capsys.readouterr().err
    assert err.count("\n") == 1 and err.startswith("retro_queue: error: flowreport failed (2)")


def test_servbot_add_failure_is_exit_2(fake, capsys):
    fake(add_rc=1)
    assert go() == 2
    assert "servbot add failed (1): refused: nope" in capsys.readouterr().err


@pytest.mark.parametrize("out", ["not json", "{}", "[1]"])
def test_bad_servbot_ls_is_exit_2(fake, capsys, out):
    f = fake(ls_out=out)
    assert go() == 2 and not f.of("add")
    assert capsys.readouterr().err.startswith("retro_queue: error: servbot ls")


def test_missing_executable_is_exit_2_without_a_traceback(monkeypatch, capsys, tmp_path):
    def boom(cmd, **kw):
        raise FileNotFoundError(2, "No such file or directory")
    monkeypatch.setattr(rq.subprocess, "run", boom)
    assert rq.main(["--repo", str(tmp_path), "--now", str(NOW), "--model", BASE_MODEL]) == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: cannot run servbot") and "Traceback" not in err and err.count("\n") == 1


def test_a_nul_in_a_report_path_is_exit_2_without_a_traceback(fake, monkeypatch, capsys):
    """A `report` with a NUL in servbot's JSON reaches `servbot add` as an argument, and subprocess.run raises ValueError for it."""
    f = fake([rev("r1", NOW - H, report="/r/a\x00b.md")])
    answer = f.__call__  # git, servbot ls and the flow report are answered by the fake; `servbot add` goes through the real _run
    real_run = REAL_RUN

    def nul_refusing(cmd, **kw):
        if any("\0" in c for c in cmd):
            raise ValueError("embedded null byte")
        raise AssertionError(f"unexpected real command {cmd!r}")
    monkeypatch.setattr(rq.subprocess, "run", nul_refusing)
    monkeypatch.setattr(rq, "_run", lambda cmd, cwd=None: real_run(cmd, cwd) if cmd[:2] == ["servbot", "add"] else answer(cmd, cwd))
    assert go() == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: cannot run servbot") and "embedded null byte" in err
    assert "Traceback" not in err and err.count("\n") == 1


def test_an_unexpected_exception_is_one_internal_error_line_and_exit_2(fake, monkeypatch, capsys):
    fake()

    def boom(*a, **kw):
        raise RuntimeError("two\nlines")
    monkeypatch.setattr(rq, "classes_7d", boom)
    assert go() == 2
    err = capsys.readouterr().err
    assert err == "retro_queue: internal error: RuntimeError: two lines\n" and "Traceback" not in err


def test_keyboard_interrupt_is_not_swallowed(fake, monkeypatch):
    fake()

    def stop(*a, **kw):
        raise KeyboardInterrupt
    monkeypatch.setattr(rq, "classes_7d", stop)
    with pytest.raises(KeyboardInterrupt):
        go()


@pytest.mark.parametrize("args", [["--date", "2026-13-01"], ["--date", "17-11-2026"], ["--date", "2026-11-17x"], ["--window-hours", "0"],
                                  ["--window-hours", "-1"], ["--window-hours", "nan"], ["--window-hours", "inf"], ["--window-hours", "1e999"],
                                  ["--now", "inf"], ["--now", "nan"], ["--now", "1e300", "--date", "x"], ["--now", "x"], ["--bogus"]])
def test_bad_arguments_are_exit_2_and_run_nothing(fake, args):
    f = fake()
    assert rq.main(args) == 2 and not f.calls


def test_help_is_exit_0(capsys):
    assert rq.main(["--help"]) == 0


# ---- the template and the command agree ------------------------------------------------------------------------------------------

def test_every_placeholder_of_the_template_gets_a_value(fake):
    text = (ROOT / "config" / "servbot-templates" / "retro.md").read_text()
    needed = {m.group(1) for m in re.finditer(r"\{\{([A-Za-z0-9_]+)\}\}", text)}  # no `|default`: must be given
    given = set(sets_of(rq.build_command("mml", "2026-11-17", "/r", "/a", [], "/p", model=BASE_MODEL))) | {"id", "report"}
    assert needed <= given, needed - given
    assert needed & {"date", "flow_report", "reviews", "report"} == {"date", "flow_report", "reviews", "report"}
    assert "{{prev_retro|none}}" in text


# ---- a finite number that is not a date -------------------------------------------------------------------------------------------

@pytest.mark.parametrize("now", ["1e300", "-1e300", "1e18", "-1e18"])
def test_huge_finite_now_is_exit_2_one_line_no_traceback(fake, capsys, now):
    f = fake()
    assert rq.main(["--now", now]) == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: --now") and "Traceback" not in err and err.count("\n") == 1
    assert not f.of("add") and not f.of("flowreport")


def test_huge_now_with_a_date_and_a_huge_window_are_no_crash(fake):
    f = fake([rev("r", 1.0)])
    assert rq.main(["--now", "1e300", "--date", "2026-11-17"]) == 0 and len(f.of("add")) == 1
    f = fake()
    assert rq.main(["--now", str(NOW), "--date", "2026-11-17", "--window-hours", "1e308"]) == 0 and len(f.of("add")) == 1


def test_earliest_usable_date_has_six_days_before_it(fake):
    f = fake()
    assert rq.main(["--now", str(NOW), "--date", "0001-01-07"]) == 0
    assert sets_of(f.of("add")[0])["classes_7d"].count("no retro") == 6


@pytest.mark.parametrize("args", [["--now", "1e12"], ["--now", "-1e12"], ["--now", "3e11"], ["--date", "0001-01-03"],
                                  ["--date", "0001-01-06"], ["--date", "0000-01-07"], ["--date", "2026-13-01"], ["--date", "2026-02-30"],
                                  ["--date", "2026-00-10"], ["--date", "2026-11-00"], ["--date", "12345-01-01"], ["--date", "2026-11-17 x"],
                                  ["--date", "2026-11-17x"], ["--date", "2026-1-7"], ["--date", "\u0662026-11-17"], ["--date", ""]])
def test_a_date_that_does_not_exist_is_exit_2_one_line_before_any_command(fake, capsys, args):
    f = fake()
    assert rq.main(["--now", str(NOW), *args] if args[0] == "--date" else args) == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: --") and "Traceback" not in err and err.count("\n") == 1
    assert not f.calls  # not even git: nothing ran before the exit


def test_an_epoch_in_a_supported_early_year_gives_that_date_zero_padded(fake):
    f = fake()
    epoch = -61_000_000_000.0  # local year 36
    assert rq.main(["--now", repr(epoch)]) == 0
    day = rq.resolve_date(None, epoch)
    assert day.year < 1000 and f.of("add")[0][-1] == f"retro-{day.isoformat()}"
    assert re.fullmatch(r"[0-9]{4}-[0-9]{2}-[0-9]{2}", day.isoformat())


def test_a_normal_date_is_unchanged(fake):
    f = fake()
    assert rq.main(["--now", str(NOW), "--date", "2026-11-17"]) == 0
    assert f.of("add")[0][-1] == "retro-2026-11-17" and sets_of(f.of("add")[0])["date"] == "2026-11-17"
    assert str(rq.resolve_date(None, NOW)) == rq.time.strftime("%Y-%m-%d", rq.time.localtime(NOW))


def test_reviews_with_non_text_fields_are_skipped_not_a_crash():
    bad = [dict(rev("a", NOW), note=5), dict(rev("b", NOW), report=7), dict(rev("c", NOW), of=9), dict(rev("d", NOW), of=None, report="/r/d.md")]
    got = rq.changes_reviews(bad, NOW, 24)
    assert got == [("/r/c.md", "9"), ("/r/d.md", "?")]


# ---- the seven-day class table ----------------------------------------------------------------------------------------------------

LINE = "CLASSES: docs={} lint={} rule={} code={} process={}"


def retro_file(tmp_path, day, *lines):
    (tmp_path / ".team").mkdir(exist_ok=True)
    (tmp_path / ".team" / f"retro-{day}.md").write_text("\n".join(["## Bottleneck", "x", *lines, "STATUS: DONE"]) + "\n")


def table(f):
    """{day: row cells after the day} of the classes_7d value of the one task added."""
    rows = {}
    for ln in sets_of(f.of("add")[0])["classes_7d"].splitlines():
        cells = [c.strip() for c in ln.strip().strip("|").split("|")]
        if re.fullmatch(r"\d{4}-\d{2}-\d{2}", cells[0]):
            assert cells[0] not in rows  # a date is never twice in the table
            rows[cells[0]] = cells[1:]
    return rows


def test_a_class_seen_once_on_each_of_three_days_reaches_three(fake, tmp_path):
    f = fake()
    for day in ("2026-11-16", "2026-11-13", "2026-11-11"):
        retro_file(tmp_path, day, LINE.format(0, 0, 1, 0, 0))
    assert go() == 0
    t = table(f)
    assert sorted(t) == ["2026-11-11", "2026-11-12", "2026-11-13", "2026-11-14", "2026-11-15", "2026-11-16"]
    assert sum(int(t[d][2]) for d in t if t[d][0].isdigit()) == 3  # the rule column, over three separate days
    assert t["2026-11-16"][:5] == ["0", "0", "1", "0", "0"] and t["2026-11-16"][5] == f"`{tmp_path}/.team/retro-2026-11-16.md`"


def test_a_missing_day_and_a_file_without_the_line(fake, tmp_path):
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 2, 3, 4, 5))
    retro_file(tmp_path, "2026-11-15", "no tally here", "CLASSES:")
    assert go() == 0
    t = table(f)
    assert t["2026-11-16"][:5] == ["1", "2", "3", "4", "5"]
    assert t["2026-11-15"][0] == "no CLASSES line" and t["2026-11-15"][5].endswith("retro-2026-11-15.md`")
    assert t["2026-11-14"][0] == "no retro" and t["2026-11-11"][0] == "no retro"


@pytest.mark.parametrize("bad", ["CLASSES: docs=1 lint=0 rule=0 code=0", "CLASSES: docs=1 lint=0 rule=0 code=0 process=x",
                                 "CLASSES: lint=0 docs=1 rule=0 code=0 process=0", "CLASSES: docs=-1 lint=0 rule=0 code=0 process=0",
                                 "CLASSES: docs=1 lint=0 rule=0 code=0 process=0 extra=1", "classes: docs=1 lint=0 rule=0 code=0 process=0",
                                 "CLASSES: docs=1 lint=0 rule=0 code=0 process=99999999", "CLASSES: docs=١ lint=0 rule=0 code=0 process=0"])
def test_a_malformed_line_is_a_row_not_an_error(fake, tmp_path, bad):
    f = fake()
    retro_file(tmp_path, "2026-11-16", bad)
    assert go() == 0
    assert table(f)["2026-11-16"][0] == "no CLASSES line"


def test_the_last_valid_line_counts_and_an_unreadable_file_is_a_row(fake, tmp_path):
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(9, 9, 9, 9, 9), "CLASSES: broken", LINE.format(1, 0, 0, 0, 0))
    (tmp_path / ".team" / "retro-2026-11-15.md").write_bytes(b"\xff\xfe CLASSES: docs=1\n" + LINE.format(0, 1, 0, 0, 0).encode() + b"\n")
    (tmp_path / ".team" / "retro-2026-11-14.md").mkdir()  # not a file: no retro
    assert go() == 0
    t = table(f)
    assert t["2026-11-16"][:5] == ["1", "0", "0", "0", "0"] and t["2026-11-15"][:5] == ["0", "1", "0", "0", "0"]
    assert t["2026-11-14"][0] == "no retro"


def test_the_date_itself_and_later_or_older_days_are_not_read(fake, tmp_path):
    f = fake()
    for day in ("2026-11-17", "2026-11-18", "2026-11-10"):  # today, tomorrow, seven days back
        retro_file(tmp_path, day, LINE.format(7, 7, 7, 7, 7))
    assert go() == 0
    t = table(f)
    assert "2026-11-17" not in t and "2026-11-18" not in t and "2026-11-10" not in t and len(t) == 6
    assert all(v[0] == "no retro" for v in t.values())


def test_the_same_date_is_never_counted_twice_across_months(fake, tmp_path):
    f = fake()
    retro_file(tmp_path, "2026-11-01", LINE.format(1, 0, 0, 0, 0))
    retro_file(tmp_path, "2026-10-31", LINE.format(0, 1, 0, 0, 0))
    retro_file(tmp_path, "2026-10-26", LINE.format(5, 5, 5, 5, 5))  # six days before 11-01 is 10-26: in; 10-25 is out
    assert rq.main(["--now", str(NOW), "--date", "2026-11-02"]) == 0
    t = table(f)
    assert list(t) == ["2026-11-01", "2026-10-31", "2026-10-30", "2026-10-29", "2026-10-28", "2026-10-27"] and "2026-10-26" not in t
    assert t["2026-11-01"][:5] == ["1", "0", "0", "0", "0"] and t["2026-10-31"][:5] == ["0", "1", "0", "0", "0"]


def test_the_table_is_in_the_dry_run_command(fake, capsys, tmp_path):
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    assert go("--dry-run") == 0
    out = capsys.readouterr().out
    assert "classes_7d=" in out and "2026-11-16" in out
    assert rq.CLASSES_RE.match(LINE.format(1, 2, 3, 4, 5)) and rq.CLASS_NAMES == ("docs", "lint", "rule", "code", "process")


def test_every_class_rule_text_is_the_same_in_the_four_places():
    key = "One class per finding. `lint`: the finding is a line that one of the required lints printed, reported as it stands; it takes precedence over every other class."
    rest = "Otherwise the first of these that fits: `rule` (work committed against a brief rule or a ruling of the user), `code` (a defect in the change, tools and tests included), `docs` (a doc, comment or report says something wrong), `process` (queueing, dispatch, waiting, handoff)."
    for rel in ("docs/lane-rules.md", "config/servbot-templates/retro.md", "config/servbot-templates/review.md", "config/servbot-templates/route-review.md"):
        text = " ".join((ROOT / rel).read_text().split())
        assert key in text and rest in text, rel


def test_the_template_asks_for_the_line_the_table_reader_accepts_and_uses_the_table():
    text = (ROOT / "config" / "servbot-templates" / "retro.md").read_text()
    assert "{{classes_7d}}" in text and "CLASSES: docs=N lint=N rule=N code=N process=N" in text
    assert "directly above the last line" in " ".join(text.split())


# ---- the class tally and the applied block live in the database (task flowdb2) -----------------------------------------------------------

def orch_db(tmp_path):
    return tmp_path / ".team" / "orch" / "flow.db"


def stored(tmp_path):
    import sqlite3
    con = sqlite3.connect(str(orch_db(tmp_path)))
    try:
        return con.execute("SELECT day, docs, lint, rule, code, process FROM retro_classes ORDER BY day").fetchall()
    finally:
        con.close()


def test_the_run_stores_each_valid_line_and_the_table_comes_from_the_files(fake, tmp_path):
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 2))
    retro_file(tmp_path, "2026-11-15", "CLASSES: docs=1")  # malformed: stores nothing
    retro_file(tmp_path, "2026-11-14", "nothing here")
    retro_file(tmp_path, "2026-11-13", LINE.format(0, 0, 1, 0, 0), LINE.format(0, 0, 3, 0, 0))  # the last valid line counts
    assert go() == 0
    assert stored(tmp_path) == [("2026-11-13", 0, 0, 3, 0, 0), ("2026-11-16", 1, 0, 0, 0, 2)]
    t = table(f)
    assert t["2026-11-16"][:5] == ["1", "0", "0", "0", "2"] and t["2026-11-15"][0] == "no CLASSES line" and t["2026-11-14"][0] == "no CLASSES line"
    assert t["2026-11-12"][0] == "no retro" and t["2026-11-13"][:5] == ["0", "0", "3", "0", "0"]


def test_the_rows_are_the_same_text_as_the_files_gave_before(fake, tmp_path, capsys):
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 2))
    retro_file(tmp_path, "2026-11-14", "nothing here")
    assert go() == 0
    real = sets_of(f.of("add")[0])["classes_7d"]
    assert go("--dry-run") == 0  # the dry run reads the files and says the same
    import shlex
    assert sets_of(shlex.split(capsys.readouterr().out.split("\n", 1)[1]))["classes_7d"] == real


def test_a_second_run_replaces_the_day_and_a_bad_rewrite_keeps_the_stored_row(fake, tmp_path):
    fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    go()
    retro_file(tmp_path, "2026-11-16", LINE.format(0, 5, 0, 0, 0))
    go()
    assert stored(tmp_path) == [("2026-11-16", 0, 5, 0, 0, 0)]
    retro_file(tmp_path, "2026-11-16", "CLASSES: docs=x")
    go()
    assert stored(tmp_path) == [("2026-11-16", 0, 5, 0, 0, 0)]  # "a report whose line is malformed stores nothing"


def _real_and_dry_tables(fake, tmp_path, capsys):
    """(the real run's classes_7d value, the dry run's) for the files as they are now; the real run is the one that adds a task."""
    import shlex
    f = fake()
    assert go() == 0
    real = sets_of(f.of("add")[0])["classes_7d"]
    capsys.readouterr()
    assert go("--dry-run") == 0
    return real, sets_of(shlex.split(capsys.readouterr().out.split("\n", 1)[1]))["classes_7d"]


def test_a_stored_day_whose_file_is_gone_is_no_retro_and_its_row_stays(fake, tmp_path, capsys):
    fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    go()
    (tmp_path / ".team" / "retro-2026-11-16.md").unlink()
    real, dry = _real_and_dry_tables(fake, tmp_path, capsys)
    assert real == dry and "| 2026-11-16 | no retro |" in real
    assert stored(tmp_path) == [("2026-11-16", 1, 0, 0, 0, 0)]


def test_a_stored_day_rewritten_malformed_is_no_classes_line_and_its_row_stays(fake, tmp_path, capsys):
    fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    go()
    retro_file(tmp_path, "2026-11-16", "CLASSES: docs=x")
    real, dry = _real_and_dry_tables(fake, tmp_path, capsys)
    assert real == dry and "| 2026-11-16 | no CLASSES line |" in real
    assert stored(tmp_path) == [("2026-11-16", 1, 0, 0, 0, 0)]


def test_a_stored_day_whose_line_was_removed_is_no_classes_line_and_its_row_stays(fake, tmp_path, capsys):
    fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    go()
    retro_file(tmp_path, "2026-11-16", "the line is gone")
    real, dry = _real_and_dry_tables(fake, tmp_path, capsys)
    assert real == dry and "| 2026-11-16 | no CLASSES line |" in real
    assert stored(tmp_path) == [("2026-11-16", 1, 0, 0, 0, 0)]


def test_a_dry_run_stores_nothing_and_creates_no_database(fake, tmp_path):
    fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    assert go("--dry-run") == 0
    assert not orch_db(tmp_path).exists()
    make_db(orch_db(tmp_path).parent)
    before = orch_db(tmp_path).read_bytes()
    assert go("--dry-run") == 0
    assert orch_db(tmp_path).read_bytes() == before and stored(tmp_path) == []


def test_a_version_1_database_is_upgraded_by_the_real_run_and_only_read_by_the_dry_run(fake, tmp_path, capsys):
    import sqlite3
    orch = tmp_path / ".team" / "orch"
    orch.mkdir(parents=True)
    con = sqlite3.connect(str(orch / "flow.db"))
    for stmt in fs.SCHEMA_V1:
        con.execute(stmt)
    con.execute("PRAGMA user_version = 1")
    con.commit()
    con.close()
    f = fake()
    retro_file(tmp_path, "2026-11-16", LINE.format(1, 0, 0, 0, 0))
    before = (orch / "flow.db").read_bytes()
    assert go("--dry-run") == 0
    out = capsys.readouterr().out
    assert (orch / "flow.db").read_bytes() == before and "applied=   (nothing was applied in the last 14 days)" in out.replace("'", "")
    assert go() == 0
    assert sqlite3.connect(str(orch / "flow.db")).execute("PRAGMA user_version").fetchone() == (2,) and stored(tmp_path) == [("2026-11-16", 1, 0, 0, 0, 0)]
    assert sets_of(f.of("add")[0])["applied"] == "   (nothing was applied in the last 14 days)"


def test_no_database_after_the_flow_report_is_exit_2_one_line(fake, tmp_path, capsys, monkeypatch):
    fake()
    monkeypatch.setattr(sys.modules[__name__], "make_db", lambda orch: None)
    assert go() == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: ") and "does not exist or is empty" in err and len(err.splitlines()) == 1


def test_a_database_that_is_a_directory_or_newer_is_exit_2_one_line(fake, tmp_path, capsys):
    import sqlite3
    f = fake()
    orch_db(tmp_path).parent.mkdir(parents=True)
    orch_db(tmp_path).mkdir()
    assert go() == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: database ") and len(err.splitlines()) == 1 and not f.of("add")
    orch_db(tmp_path).rmdir()
    make_db(orch_db(tmp_path).parent)
    con = sqlite3.connect(str(orch_db(tmp_path)))
    con.execute("PRAGMA user_version = 5")
    con.close()
    assert go() == 2 and "schema version 5" in capsys.readouterr().err and not f.of("add")


def test_the_add_command_carries_the_applied_block_with_its_lines_in_one_set(fake, tmp_path):
    f = fake()
    make_db(orch_db(tmp_path).parent)
    st = fs.FlowStore.open_rw(orch_db(tmp_path))
    with st.transaction():
        st.con.execute("INSERT INTO runs (id, time, window_hours, figures) VALUES (1, ?, 24, '{}'), (2, ?, 24, '{}')", (NOW - 3 * 86400, NOW - 3600))
        st.con.executemany("INSERT INTO metrics (run_id, time, key, value) VALUES (?, ?, 'reviews.last10.rate', ?)", [(1, NOW - 3 * 86400, 0.6), (2, NOW - 3600, 0.25)])
        st.add_retro_row(NOW - 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t", "a\nb")
        st.add_retro_row(NOW - 86400, "2026-11-16", "applied", 2, "", "", "", "second")
        st.add_retro_row(NOW - 86400, "2026-11-16", "declined", 3, "B", "", "", "not this")
    st.close()
    assert go() == 0
    cmd = f.of("add")[0]
    assert sets_of(cmd)["applied"].splitlines() == [
        "   - 2026-11-16 #1: a\\nb | metric reviews.last10.rate: before 0.6, now 0.25",
        "   - 2026-11-16 #2: second | no metric"]
    assert sum(1 for i, c in enumerate(cmd) if i and cmd[i - 1] == "--set" and c.startswith("applied=")) == 1


def test_the_applied_value_survives_servbot_set_with_a_newline(tmp_path):
    cmd = rq.build_command("mml", "2026-11-17", "/r", "/a", [], None, "   (c)", "   - x\n   - y", model=BASE_MODEL)
    assert "applied=   - x\n   - y" in cmd


def test_applied_is_also_a_placeholder_the_command_always_fills():
    assert "applied" in sets_of(rq.build_command("mml", "2026-11-17", "/r", "/a", [], "/p", model=BASE_MODEL))


# ---- the figures the CHANGES list misses and the stale-proposal flag (m7-slretro1; sesslog 2026-12-07 item 9) ----------------------

def code_task(id, finished, report):
    return {"id": id, "role": "code", "state": "done", "finished": finished, "note": "STATUS: DONE", "of": None, "report": report}


def figure_rows(cmd):
    rows = [r for r in sets_of(cmd)["figures_7d"].splitlines() if re.match(r"\s*\| \d{4}-", r)]
    return [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows]


def test_the_figures_count_no_code_fix_rounds_approve_findings_evidence_only_and_retro_tool_reviews(fake, tmp_path):
    team = tmp_path / ".team"
    team.mkdir()
    (team / "a-fix1-r1-report.md").write_text("Worktree: x\nReview range: `aaaaaaa..bbbbbbb`\n")       # documents only
    (team / "b-fix1-r1-report.md").write_text("Review range: `ccccccc..ddddddd`\n")                    # a tool change
    (team / "c-fix-r1-report.md").write_text("Review range: none (evidence only at abc)\n")            # empty range
    (team / "d-fix1-r1-report.md").write_text("no range field here\n")                                 # unparsed
    (team / "ok-review.md").write_text(
        "## Findings\n1. **[P3] class=docs** the report says x at `.team/m7-ok-r1-report.md:4`.\n"
        "2. **[P3] class=lint** formlint line at `src/main/a.c:10`.\nVERDICT: APPROVE\n")
    (team / "retrotool9-review.md").write_text(
        "1. **[P2] class=rule** the check record is late: `.team/m7-retrotool9-r1-report.md:7`.\nVERDICT: CHANGES REQUESTED\n")
    tasks = [
        code_task("mml-m7-afix1-r1", NOW - H, str(team / "a-fix1-r1-report.md")),
        code_task("mml-m7-bfix1-r1", NOW - 2 * H, str(team / "b-fix1-r1-report.md")),
        code_task("mml-m7-cfix-r1", NOW - 3 * H, str(team / "c-fix-r1-report.md")),
        code_task("mml-m7-dfix1-r1", NOW - 4 * H, str(team / "d-fix1-r1-report.md")),
        code_task("mml-m7-plain-r1", NOW - 5 * H, str(team / "a-fix1-r1-report.md")),               # not a fix round
        rev("mml-m7-ok-r1-review", NOW - H, "VERDICT: APPROVE", report=str(team / "ok-review.md")),
        rev("mml-m7-retrotool9-r1-review", NOW - 2 * H, report=str(team / "retrotool9-review.md")),
        rev("mml-m7-gone-r1-review", NOW - 3 * H, "VERDICT: APPROVE", report=str(team / "missing.md")),
        rev("mml-m7-old-r1-review", NOW - 30 * H, "VERDICT: APPROVE", report=str(team / "ok-review.md")),  # yesterday's row
    ]
    f = fake(tasks)
    f.git_log = {"aaaaaaa..bbbbbbb": "docs/claims.md\ndocs/naming/st06.md\n\n", "ccccccc..ddddddd": "docs/claims.md\ntools/x.py\n"}
    assert go() == 0
    rows = figure_rows(f.of("add")[0])
    assert [r[0] for r in rows] == ["2026-11-17", "2026-11-16", "2026-11-15", "2026-11-14", "2026-11-13", "2026-11-12", "2026-11-11"]
    #            fix, no-code, APPROVE, in APPROVE, evidence-only, retro-tool reviews, retro-tool CHANGES, unparsed
    assert rows[0][1:] == ["4", "2", "1", "2", "2", "1", "1", "2"]
    assert rows[1][1:] == ["0", "0", "1", "2", "1", "0", "0", "0"]
    assert all(r[1:] == ["0"] * 8 for r in rows[2:])


def test_a_task_the_retro_log_names_counts_as_a_retro_tool(fake, tmp_path):
    f = fake([rev("mml-m7-hookcheck1fix1-r2-review", NOW - H, "VERDICT: APPROVE", report="/nonexistent.md")])
    make_db(orch_db(tmp_path).parent)
    st = fs.FlowStore.open_rw(orch_db(tmp_path))
    with st.transaction():
        st.add_retro_row(NOW - 86400, "2026-11-16", "applied", 1, "A", "", "mml-m7-hookcheck1-r1", "auto-submit hook")
    st.close()
    assert go() == 0
    assert figure_rows(f.of("add")[0])[0][1:] == ["0", "0", "0", "0", "0", "1", "0", "1"]


def test_family_strips_queue_milestone_round_review_and_fix():
    assert rq.family("mml-m7-retrotool16fix1-r2-review") == "retrotool16"
    assert rq.family("mml-m7-segroute114fix-r1") == "segroute114"
    assert rq.family("m7-hookcheck1-r1") == "hookcheck1"


def put_applied(tmp_path, runs, rows):
    make_db(orch_db(tmp_path).parent)
    st = fs.FlowStore.open_rw(orch_db(tmp_path))
    with st.transaction():
        for i, (t, v) in enumerate(runs, 1):
            st.con.execute("INSERT INTO runs (id, time, window_hours, figures) VALUES (?, ?, 24, '{}')", (i, t))
            st.con.execute("INSERT INTO metrics (run_id, time, key, value) VALUES (?, ?, 'reviews.last10.rate', ?)", (i, t, v))
        for r in rows:
            st.add_retro_row(*r)
    st.close()


def test_an_applied_proposal_three_days_old_whose_figure_has_not_moved_is_flagged(fake, tmp_path):
    f = fake()
    put_applied(tmp_path, [(NOW - 5 * 86400, 0.5), (NOW - H, 0.5)], [
        (NOW - 4 * 86400, "2026-11-14", "applied", 1, "A", "reviews.last10.rate", "", "same value, 3 days"),
        (NOW - 4 * 86400, "2026-11-14", "applied", 2, "A", "", "", "no metric, 3 days"),
        (NOW - 86400, "2026-11-15", "applied", 3, "A", "reviews.last10.rate", "", "same value, 2 days"),
        (NOW - 86400, "2026-11-15", "applied", 4, "A", "", "", "no metric, 2 days"),
    ])
    assert go() == 0
    lines = sets_of(f.of("add")[0])["applied"].splitlines()
    assert [ln.endswith("| REWORK OR DROP") for ln in lines] == [True, True, False, False], lines


def test_a_moved_figure_is_not_flagged_and_a_missing_value_is(fake, tmp_path):
    f = fake()
    put_applied(tmp_path, [(NOW - 5 * 86400, 0.5), (NOW - H, 0.25)], [
        (NOW - 4 * 86400, "2026-11-10", "applied", 1, "A", "reviews.last10.rate", "", "moved"),
        (NOW - 6 * 86400, "2026-11-10", "applied", 2, "A", "reviews.last10.rate", "", "no run before it"),
    ])
    assert go() == 0
    lines = sets_of(f.of("add")[0])["applied"].splitlines()
    assert lines[0].endswith("before 0.5, now 0.25") and lines[1].endswith("before n/a, now 0.25 | REWORK OR DROP"), lines


def test_the_template_shows_the_figures_and_the_stale_rule():
    text = " ".join((ROOT / "config" / "servbot-templates" / "retro.md").read_text().split())
    assert "{{figures_7d}}" in text and "`REWORK OR DROP`" in text and "never keep or too early" in text
    assert "Prefer prevention at the moment of the act" in text and "## Figures" in text
    assert "figures_7d" in sets_of(rq.build_command("mml", "2026-11-17", "/r", "/a", [], "/p", model=BASE_MODEL))


# m7-slretro1fix1 (review slretro1 r1 #1): the figures count the findings the flow report counts (bullets, untagged) and an empty,
# truncated or unknown-format review is `unparsed`, never a clean zero.
APPROVE_END = "\nVERDICT: APPROVE\nREVIEW: DONE\n"
BULLET = "- **[P3] class=lint** Missing check at .team/m7-example-r1-report.md:7; run make check."


@pytest.mark.parametrize("text, expected", [
    ("## Findings\n" + BULLET + APPROVE_END, [("P3", "lint", True)]),                                   # the reviewer's example
    ("## Findings\n1. **[P3] class=lint** Missing check at .team/m7-example-r1-report.md:7." + APPROVE_END,
     [("P3", "lint", True)]),                                                                          # numbered, tagged (BASE form)
    ("1. **[P2]** The loop reads past the end at `tools/x.py:12`." + APPROVE_END, [("P2", "untagged", False)]),  # untagged
    ("1. **[P2] class=code** The loop reads past the end at `tools/x.py:12`." + APPROVE_END, [("P2", "code", False)]),
    ("1. **[P2] class=code** Off by one at `tools/x.py:12`.\n\n   The fix: see `tools/y.py:3`.\n" + BULLET + "\n"
     "2. **[P3]** Wording at `docs/a.md:4`.\n- E1's retained log is fine.\n- **P2 fixed:** the earlier finding.\n"
     "   [P1] asks for a tag; this is rule text, no finding." + APPROVE_END,
     [("P2", "code", False), ("P3", "lint", True), ("P3", "untagged", False)]),                         # mixed formats
    ("## Findings\nNone." + APPROVE_END, []),                                                          # clean control
    ("No findings.\nVERDICT: APPROVE\n", []),                                                          # older footer, no REVIEW: DONE
])
def test_parse_review_counts_the_flow_report_forms_with_evidence_only(text, expected):
    assert rq.parse_review(text) == expected


@pytest.mark.parametrize("text", [
    "",                                                                                                # empty
    "\n  \n",                                                                                          # blank
    "## Findings\n" + BULLET + "\n2. **[P2] class=code** The loop re",                                 # truncated, no footer
    "## Findings\n" + BULLET + "\nVERDICT: APPRO",                                                     # truncated in the footer
    "### [P2] class=rule — Required reporting is absent\nDetail." + APPROVE_END,                       # unknown format (heading)
    "[P3] class=docs `.team/m7-x-r1-report.md:6`: correct the summary." + APPROVE_END,                 # unknown format (bare)
    "**P3-1, `tools/fetch.py:100`.** The skip condition." + APPROVE_END,                               # unknown format (bold)
    "Looks fine overall.\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n",                                 # CHANGES with no finding
])
def test_parse_review_is_none_for_empty_truncated_or_unknown_reviews(text):
    assert rq.parse_review(text) is None


# m7-slretro1fix2 (review slretro1fix1 r1 #1): a combined heading + list prefix and a status word later in a heading title are
# unknown formats (unparsed), never a clean zero; the supported numbered form and a status right after the severity stay as they were.
FULL_END = "\n\nVERDICT: APPROVE\nREVIEW: DONE\n"
NUMBERED_HEADING = "## Findings\n\n### 1. **[P2] class=code** Buffer overrun at tools/x.py:12.\n\nDetail." + FULL_END
FIXED_TITLE = "## Findings\n\n### [P2] class=code Fixed-size buffer overruns at tools/x.py:12.\n\nDetail." + FULL_END


@pytest.mark.parametrize("text, expected", [
    (NUMBERED_HEADING, None),                                                                          # reviewer's example (a)
    (FIXED_TITLE, None),                                                                               # reviewer's example (b)
    ("## Findings\n\n1. **[P2] class=code** Buffer overrun at tools/x.py:12.\n\nDetail." + FULL_END,
     [("P2", "code", False)]),                                                                         # control: numbered form
    ("## Findings\n\n### [P2] fixed: the overrun at tools/x.py:12 is gone." + FULL_END, []),         # control: heading status
    ("## Findings\n\n### 1. **P2 resolved.** The earlier overrun." + FULL_END, []),                  # control: numbered heading status
    ("## Findings\n\n- **[P2] closed:** the earlier finding." + FULL_END, []),                       # control: flow report status
])
def test_parse_review_heading_forms_and_status_right_after_the_severity(text, expected):
    assert rq.parse_review(text) == expected


def test_review_findings_counts_heading_forms_as_unparsed(tmp_path):
    a, b = tmp_path / "a-review.md", tmp_path / "b-review.md"
    a.write_text(NUMBERED_HEADING)
    b.write_text(FIXED_TITLE)
    assert rq.review_findings(a) is None and rq.review_findings(b) is None


def test_review_findings_returns_the_counts_or_none(tmp_path):
    ok, cut = tmp_path / "ok-review.md", tmp_path / "cut-review.md"
    ok.write_text("## Findings\n" + BULLET + APPROVE_END)
    cut.write_text("## Findings\n" + BULLET + "\n")
    assert rq.review_findings(ok) == (1, 1)
    assert rq.review_findings(cut) is None
    assert rq.review_findings(tmp_path / "missing.md") is None


def test_the_figures_count_bullet_and_untagged_findings_and_unparsed_reviews(fake, tmp_path):
    team = tmp_path / ".team"
    team.mkdir()
    (team / "bullet-review.md").write_text("## Findings\n" + BULLET + APPROVE_END)
    (team / "untagged-review.md").write_text("1. **[P2]** The loop reads past the end at `tools/x.py:12`." + APPROVE_END)
    (team / "numbered-review.md").write_text("1. **[P3] class=docs** the report says x at `.team/m7-n-r1-report.md:4`."
                                            + APPROVE_END)
    (team / "zero-review.md").write_text("No findings." + APPROVE_END)
    (team / "cut-review.md").write_text("## Findings\n" + BULLET + "\n")
    (team / "empty-review.md").write_text("")
    tasks = [rev(f"mml-m7-{n}-r1-review", NOW - (i + 1) * H, "VERDICT: APPROVE", report=str(team / f"{n}-review.md"))
             for i, n in enumerate(["bullet", "untagged", "numbered", "zero", "cut", "empty"])]
    f = fake(tasks)
    assert go() == 0
    #                         fix, no-code, APPROVE, in APPROVE, evidence-only, retro-tool reviews, retro-tool CHANGES, unparsed
    assert figure_rows(f.of("add")[0])[0][1:] == ["0", "0", "4", "3", "2", "0", "0", "2"]


# ---- the flow report's thresholds file (m7-retrotool32, retro 2026-12-15 #3) -------------------------------------------------------

def test_flowreport_gets_the_tracked_config_when_there_is_no_local_one(fake, tmp_path):
    f = fake()
    assert go() == 0
    (fr,) = f.of("flowreport")
    assert fr[fr.index("--config") + 1] == str(tmp_path / "config" / "flowreport.yaml")


def test_flowreport_gets_the_local_config_the_service_uses_when_it_exists(fake, tmp_path):
    (tmp_path / "config" / "local").mkdir(parents=True, exist_ok=True)
    local = tmp_path / "config" / "local" / "flowreport.local.yaml"
    local.write_text("thresholds: {}\n")
    f = fake()
    assert go("--dry-run") == 0
    (fr,) = f.of("flowreport")
    assert fr[fr.index("--config") + 1] == str(local)


def test_an_explicit_config_is_passed_as_given(fake, tmp_path):
    (tmp_path / "config" / "local").mkdir(parents=True, exist_ok=True)
    (tmp_path / "config" / "local" / "flowreport.local.yaml").write_text("thresholds: {}\n")
    f = fake()
    assert go("--config", "/some/where/flow.yaml") == 0
    (fr,) = f.of("flowreport")
    assert fr[fr.index("--config") + 1] == "/some/where/flow.yaml"
    assert fr.count("--config") == 1


# ---- reverted proposals are left out of the applied block (m7-retrorevert20a, retro 2026-12-24) -----------------------------------

def _applied_block(tmp_path, rows, runs=((NOW - 3 * 86400, 0.5), (NOW - H, 0.25)), day="2026-11-17"):
    put_applied(tmp_path, runs, rows)
    st = fs.FlowStore.open_ro(orch_db(tmp_path))
    try:
        return rq.applied_block(st, rq.resolve_date(day, NOW))
    finally:
        st.close()


def test_reverted_later_is_left_out_with_closing_count(tmp_path):
    block = _applied_block(tmp_path, [
        (NOW - 2 * 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t1", "taken back"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t2", "still active"),
        (NOW - 86400, "2026-11-16", "reverted", 1, "", "", "t1", "reverted"),
    ])
    assert block.splitlines() == [
        "   - 2026-11-16 #2: still active | metric reviews.last10.rate: before 0.5, now 0.25",
        "   (1 taken back, not listed)",
    ]


def test_reverted_then_applied_again_is_listed_again(tmp_path):
    block = _applied_block(tmp_path, [
        (NOW - 3 * 86400 + 10, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t1", "first try"),
        (NOW - 2 * 86400, "2026-11-16", "reverted", 1, "", "", "t1", "backed out"),
        (NOW - 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t2", "applied again"),
    ])
    assert block.splitlines() == [
        "   - 2026-11-16 #1: applied again | metric reviews.last10.rate: before 0.5, now 0.25",
        "   (1 taken back, not listed)",
    ]


def test_reverted_of_other_date_or_number_changes_nothing(tmp_path):
    block = _applied_block(tmp_path, [
        (NOW - 2 * 86400, "2026-11-15", "applied", 1, "A", "reviews.last10.rate", "t1", "other date stays"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t2", "other number stays"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t3", "matching revert goes"),
        (NOW - 86400, "2026-11-14", "reverted", 1, "", "", "", "different date"),
        (NOW - 86400, "2026-11-16", "reverted", 3, "", "", "", "different number"),
        (NOW - 86400, "2026-11-16", "reverted", 2, "", "", "", "matches #2"),
    ])
    assert block.splitlines() == [
        "   - 2026-11-15 #1: other date stays | metric reviews.last10.rate: before 0.5, now 0.25",
        "   - 2026-11-16 #1: other number stays | metric reviews.last10.rate: before 0.5, now 0.25",
        "   (1 taken back, not listed)",
    ]


def test_same_second_decided_by_log_row_order(tmp_path):
    t = NOW - 86400
    block = _applied_block(tmp_path, [
        (t, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t1", "applied then reverted"),
        (t, "2026-11-16", "reverted", 1, "", "", "t1", "reverted same second"),
        (t, "2026-11-16", "reverted", 2, "", "", "t2", "reverted before applied"),
        (t, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t2", "applied after revert"),
        (t, "2026-11-16", "applied", 3, "A", "reviews.last10.rate", "t3", "first #3"),
        (t, "2026-11-16", "reverted", 3, "", "", "t3", "reverted #3"),
        (t, "2026-11-16", "applied", 3, "A", "reviews.last10.rate", "t3", "reapplied #3"),
    ])
    assert block.splitlines() == [
        "   - 2026-11-16 #2: applied after revert | metric reviews.last10.rate: before 0.5, now 0.25",
        "   - 2026-11-16 #3: reapplied #3 | metric reviews.last10.rate: before 0.5, now 0.25",
        "   (2 taken back, not listed)",
    ]


def test_all_rows_taken_back_says_so_not_nothing_applied(tmp_path):
    block = _applied_block(tmp_path, [
        (NOW - 2 * 86400, "2026-11-15", "applied", 1, "A", "reviews.last10.rate", "t1", "first"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t2", "second"),
        (NOW - 86400, "2026-11-15", "reverted", 1, "", "", "t1", "undo first"),
        (NOW - 43200, "2026-11-15", "reverted", 1, "", "", "t1", "duplicate revert counts once"),
        (NOW - 86400, "2026-11-16", "reverted", 2, "", "", "t2", "undo second"),
    ])
    assert block == "   (2 taken back, not listed)"
    assert block != rq.NOTHING_APPLIED


def test_reverted_before_applied_or_declined_stays_listed_and_zero_taken_back_has_no_closing_line(tmp_path):
    # Sub-case 1: no row taken back (earlier revert, later declined) -> no closing line.
    d1 = tmp_path / "none_taken_back"
    block1 = _applied_block(d1, [
        (NOW - 2 * 86400, "2026-11-16", "reverted", 1, "", "", "t1", "prior revert"),
        (NOW - 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t1", "applied later"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t2", "applied then declined"),
        (NOW - 86400, "2026-11-16", "declined", 2, "", "", "t2", "not a revert"),
    ])
    assert block1.splitlines() == [
        "   - 2026-11-16 #1: applied later | metric reviews.last10.rate: before 0.5, now 0.25",
        "   - 2026-11-16 #2: applied then declined | metric reviews.last10.rate: before 0.5, now 0.25",
    ]
    assert "taken back" not in block1
    # Sub-case 2: one of them later reverted -> only that one is left out (fails on BASE).
    d2 = tmp_path / "one_taken_back"
    block2 = _applied_block(d2, [
        (NOW - 2 * 86400, "2026-11-16", "reverted", 1, "", "", "t1", "prior revert"),
        (NOW - 86400, "2026-11-16", "applied", 1, "A", "reviews.last10.rate", "t1", "applied later"),
        (NOW - 2 * 86400, "2026-11-16", "applied", 2, "A", "reviews.last10.rate", "t2", "later reverted"),
        (NOW - 86400, "2026-11-16", "reverted", 2, "", "", "t2", "reverted"),
    ])
    assert block2.splitlines() == [
        "   - 2026-11-16 #1: applied later | metric reviews.last10.rate: before 0.5, now 0.25",
        "   (1 taken back, not listed)",
    ]
