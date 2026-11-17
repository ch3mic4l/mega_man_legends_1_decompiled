"""tools/orch/retro_queue.py: the `servbot add` command it builds, idempotence, the window's list of changes-requested reviews (edges included),
the previous retro, --dry-run, the exit codes (0 added / there / dry run; 2 error, one line, no traceback), and the template's placeholders.
No real command starts: servbot, git and the flow report are faked through `_run`."""
import json
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import retro_queue as rq  # noqa: E402

NOW = 1_800_000_000.0
H = 3600.0


@pytest.fixture(autouse=True)
def no_real_commands(monkeypatch):
    """No test may start a real servbot, git or flowreport: a test that needs a command replaces rq._run itself (see `fake`)."""
    def refuse(cmd, **kw):
        raise AssertionError(f"a test started a real command: {cmd!r}")
    monkeypatch.setattr(rq.subprocess, "run", refuse)


def rev(id, finished, verdict="VERDICT: CHANGES REQUESTED", state="done", role="review", report="auto", of="x"):
    return {"id": id, "role": role, "state": state, "finished": finished, "note": verdict, "of": of,
            "report": f"/r/{id}.md" if report == "auto" else report}


class Fake:
    """Replaces rq._run: answers `servbot ls`, `servbot add`, `git worktree list` and the flow report; records every call."""

    def __init__(self, tasks, repo, fr_rc=0, add_rc=0, ls_out=None):
        self.tasks, self.repo, self.fr_rc, self.add_rc, self.ls_out = tasks, repo, fr_rc, add_rc, ls_out
        self.calls = []

    def __call__(self, cmd, cwd=None):
        self.calls.append(list(cmd))
        if cmd[0] == "git":
            return 0, f"worktree {self.repo}\nHEAD abc\n", ""
        if cmd[0] == "servbot" and cmd[1] == "ls":
            return 0, self.ls_out if self.ls_out is not None else json.dumps(self.tasks), ""
        if cmd[0] == "servbot" and cmd[1] == "add":
            return self.add_rc, "added\n", "refused: nope" if self.add_rc else ""
        if cmd[1].endswith("flowreport.py"):
            return self.fr_rc, "", "flowreport: error: boom" if self.fr_rc not in (0, 1) else ""
        raise AssertionError(f"unexpected command {cmd!r}")

    def of(self, verb):
        return [c for c in self.calls if (c[0] == "servbot" and c[1] == verb) or (verb == "flowreport" and c[0] != "servbot" and c[0] != "git" and c[1].endswith("flowreport.py"))]


@pytest.fixture
def fake(monkeypatch, tmp_path):
    def make(tasks=(), **kw):
        (tmp_path / ".team").mkdir(exist_ok=True)
        f = Fake(list(tasks), str(tmp_path), **kw)
        monkeypatch.setattr(rq, "_run", f)
        return f
    return make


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
    assert add[:11] == ["servbot", "add", "--queue", "mml", "--model", "codex", "--role", "code", "--template", "retro", "--set"]
    assert add[-3:] == ["--report", f"{team}/retro-2026-11-17.md", "retro-2026-11-17"]
    s = sets_of(add)
    assert s["date"] == "2026-11-17"
    assert s["flow_report"] == f"{team}/orch/flow-report.md" and s["flow_json"] == f"{team}/orch/flow-report.json"
    assert s["prev_retro"] == f"{team}/retro-2026-11-16.md"
    # oldest finished review first, one line each, the reviewed task named
    assert s["reviews"].splitlines() == ["   - `/r/b-review.md` (review of mml-b)", "   - `/r/a-review.md` (review of mml-a)"]
    assert "--lane" not in add and "--of" not in add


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
    assert "1 changes-requested review(s)" in out and out.splitlines()[1].startswith("servbot add --queue mml --model codex --role code --template retro")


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
    assert rq.main(["--repo", str(tmp_path), "--now", str(NOW)]) == 2
    err = capsys.readouterr().err
    assert err.startswith("retro_queue: error: cannot run servbot") and "Traceback" not in err and err.count("\n") == 1


@pytest.mark.parametrize("args", [["--date", "2026-13-01"], ["--date", "17-11-2026"], ["--date", "2026-11-17x"], ["--window-hours", "0"],
                                  ["--window-hours", "-1"], ["--window-hours", "nan"], ["--window-hours", "inf"], ["--window-hours", "1e999"],
                                  ["--now", "inf"], ["--now", "nan"], ["--now", "x"], ["--bogus"]])
def test_bad_arguments_are_exit_2_and_run_nothing(fake, args):
    f = fake()
    assert rq.main(args) == 2 and not f.calls


def test_help_is_exit_0(capsys):
    assert rq.main(["--help"]) == 0


# ---- the template and the command agree ------------------------------------------------------------------------------------------

def test_every_placeholder_of_the_template_gets_a_value(fake):
    text = (ROOT / "config" / "servbot-templates" / "retro.md").read_text()
    needed = {m.group(1) for m in re.finditer(r"\{\{([A-Za-z0-9_]+)\}\}", text)}  # no `|default`: must be given
    given = set(sets_of(rq.build_command("mml", "2026-11-17", "/r", "/a", "/b", [], "/p"))) | {"id", "report"}
    assert needed <= given, needed - given
    assert needed & {"date", "flow_report", "flow_json", "reviews", "report"} == {"date", "flow_report", "flow_json", "reviews", "report"}
    assert "{{prev_retro|none}}" in text
