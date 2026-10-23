"""tools/q_dispatch.py against a fake herdr (an object with the few `herdr agent ...` calls; no panes, no network, no game data): the dry run changes nothing and
sends nothing, the free-pane rule (the queue decides, herdr must also be ready), tier and lane matching, the fresh session (`/clear`, `/new` with its
chooser and cwd check), the prompt and its verification, a prompt that does not land, a failed prep, never touching the orchestrator or an unlisted pane,
the STOP file and the lock, reaping finished reports, resumed tasks, and the real config."""
import json
import os
import subprocess
import sys
import time
from pathlib import Path

import importlib.util
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import q  # noqa: E402
import session_cycle as sc  # noqa: E402

spec = importlib.util.spec_from_file_location("q_dispatch", ROOT / "tools/q_dispatch.py")
qd = importlib.util.module_from_spec(spec)
sys.modules["q_dispatch"] = qd
spec.loader.exec_module(qd)


@pytest.fixture(autouse=True)
def orchestrator_env(monkeypatch):
    """These tests run as the orchestrator (a worker pane running them has MML_ROLE set: tests/test_q.py has the role tests)."""
    monkeypatch.delenv("MML_ROLE", raising=False)
    monkeypatch.delenv("HERDR_PANE_ID", raising=False)

CHOOSER_SCREEN = "New session\n  ›  Use current Git worktree\n     New worktree\n"


class FakeHerdr(sc.Herdr):
    """Agents by name: {name: dict(kind, cwd, status, session, seq, screen)}. Records every call that changes something in `sent`."""

    def __init__(self, tmp):
        super().__init__()
        self.tmp = tmp
        self.agents = {}
        self.sent = []
        self.swallow = set()      # panes whose normal prompt never lands
        self.chooser_marker = True
        self.stray = set()        # panes whose /new ends in another cwd
        self.n = 0

    def add(self, name, kind="claude", cwd=None, status="idle", title=None):
        self.n += 1
        self.agents[name] = {"name": name, "kind": kind, "cwd": cwd or str(self.tmp / name), "status": status, "session": f"s{self.n}", "seq": 1,
                             "pane": f"w1:p{self.n}", "screen": "> \n", "title": title or name, "pending_chooser": False}
        Path(self.agents[name]["cwd"]).mkdir(parents=True, exist_ok=True)
        return self.agents[name]

    def rec(self, a):
        r = {"agent": a["kind"], "agent_status": a["status"], "cwd": a["cwd"], "pane_id": a["pane"], "terminal_id": "t" + a["pane"], "name": a["name"],
             "terminal_title_stripped": a["title"], "state_change_seq": a["seq"], "interactive_ready": True,
             "agent_session": {"agent": a["kind"], "kind": "id", "value": a["session"]}}
        return r

    def find(self, target):
        for a in self.agents.values():
            if target in (a["pane"], a["name"]):
                return a
        return None

    def run(self, *args):
        cmd = args[:2]
        if cmd == ("agent", "list"):
            return 0, {"result": {"agents": [self.rec(a) for a in self.agents.values()]}}, ""
        a = self.find(args[2]) if len(args) > 2 else None
        if a is None:
            return 1, {"error": {"code": "agent_not_found"}}, "not found"
        if cmd == ("agent", "get"):
            return 0, {"result": {"agent": self.rec(a)}}, ""
        if cmd == ("agent", "read"):
            return 0, None, a["screen"]
        if cmd == ("agent", "prompt"):
            self.sent.append((a["name"], "prompt", args[3]))
            text = args[3]
            if text == "/clear":
                a.update(session=a["session"] + "c", seq=a["seq"] + 2, status="idle")
            elif text == "/new":
                a["screen"] = CHOOSER_SCREEN if self.chooser_marker else "Use current Git worktree\nNew worktree\n"
                a["pending_chooser"] = True
            elif a["name"] not in self.swallow:
                a.update(status="working", seq=a["seq"] + 1, screen=a["screen"] + text + "\n")
            return 0, {"result": {"agent": self.rec(a)}}, ""
        if cmd == ("agent", "send-keys"):
            self.sent.append((a["name"], "keys", args[3:]))
            if a["pending_chooser"] and args[3] == "enter":
                a.update(session=a["session"] + "n", seq=a["seq"] + 2, status="idle", screen="> \n", pending_chooser=False)
                if a["name"] in self.stray:
                    a["cwd"] = str(self.tmp / "stray")
            return 0, {"result": {}}, ""
        return 1, None, "unsupported"


CFG = {"docs": "docs/team.md", "panes": {}}


def config(tmp, **panes):
    """panes: name -> (tier, kind, lane)."""
    return {"docs": "docs/team.md", "panes": {n: {"tier": t, "kind": k, "lane": lane, "worktree": str((tmp / n).resolve()), "sections": ["Coder brief"]
                                                  if k == "claude" else ["Reviewer brief"], "enabled": True} for n, (t, k, lane) in panes.items()}}


class Env:
    def __init__(self, tmp):
        self.tmp = tmp
        self.q = q.Queue(tmp / "team" / "queue.db")
        self.brief = tmp / "brief.md"
        self.brief.write_text("x\n")
        self.h = FakeHerdr(tmp)
        self.out = []

    def add(self, tid, tier="sonnet", **kw):
        args = ["add", tid, "--tier", tier, "--brief", str(self.brief)]
        if tier == "codex" and "report" not in kw:
            kw["report"] = str(self.tmp / f"{tid}-review.md")
        for k, v in kw.items():
            for x in (v if isinstance(v, list) else [v]):
                args += [f"--{k.replace('_', '-')}", str(x)]
        a = q.build_parser().parse_args(args)
        a.fn(self.q, a)

    def disp(self, cfg, live=True, only=()):
        self.q.dry = not live
        return qd.Dispatcher(self.q, self.h, cfg, str(self.tmp), live, only, sleep=lambda s: None, out=self.out.append, step_timeout=0.6)

    def state(self, tid):
        return self.q.task(tid)["state"]

    def prompts(self, name):
        return [x[2] for x in self.h.sent if x[0] == name and x[1] == "prompt"]


@pytest.fixture
def env(tmp_path):
    # real wall-clock waits would be slow: the fake answers at once, so the loops end on their first poll
    return Env(tmp_path)


def test_claude_pane_gets_clear_then_the_prompt_and_the_task_is_running(env):
    env.h.add("c1")
    env.add("t1", lane="lane9", report=str(env.tmp / "t1-report.md"))
    cfg = config(env.tmp, c1=("sonnet", "claude", "lane9"))
    r = env.disp(cfg).run_pass()
    assert r["dispatched"] == ["t1"] and env.state("t1") == "running"
    assert env.q.task("t1")["pane"] == "c1" and env.q.task("t1")["run_lane"] == "lane9"
    assert [x[2] for x in env.h.sent] == ["/clear", env.prompts("c1")[1]]
    p = env.prompts("c1")[1]
    assert str(env.brief) in p and "queue task t1" in p and "tools/q.py done t1 --report" in p and "'Coder brief'" in p and "\n" not in p
    assert "Never add, cancel, start or reprioritise tasks" in p and "park t1 --job JOBID" in p and "fail t1 --reason" in p
    assert env.q.task("t1")["pane_id"] == env.h.agents["c1"]["pane"]
    assert any("dispatch-sent id=t1 pane=c1" in l for l in (env.q.path.parent / "queue-events.log").read_text().splitlines())


def test_dry_run_sends_nothing_changes_nothing_and_does_not_offer_one_task_twice(env):
    env.h.add("c1")
    env.h.add("c2")
    env.add("t1")
    env.add("t2")
    cfg = config(env.tmp, c1=("sonnet", "claude", None), c2=("sonnet", "claude", None))
    log = env.q.path.parent / "queue-events.log"
    events_before = log.read_text()
    r = env.disp(cfg, live=False).run_pass()
    assert r["dispatched"] == ["t1", "t2"]
    assert env.h.sent == []
    assert env.state("t1") == "queued" and env.state("t2") == "queued"
    assert log.read_text() == events_before
    text = "\n".join(env.out)
    assert "DRY RUN: would give t1" in text and "to c1" in text and "to c2" in text and "send /clear" in text


def test_the_queue_decides_a_pane_is_busy_not_herdr(env):
    env.h.add("c1", status="done")  # herdr shows `done`: a Claude pane waiting on a background shell looks like this
    env.add("t1")
    env.add("t2")
    cfg = config(env.tmp, c1=("sonnet", "claude", None))
    assert env.disp(cfg).run_pass()["dispatched"] == ["t1"]
    env.h.agents["c1"]["status"] = "done"
    assert env.disp(cfg).run_pass()["dispatched"] == []  # the queue still has t1 running there
    assert env.state("t2") == "queued"


def test_a_working_or_blocked_pane_is_not_free_even_if_the_queue_says_so(env):
    env.h.add("c1", status="working")
    env.h.add("c2", status="blocked")
    env.add("t1")
    cfg = config(env.tmp, c1=("sonnet", "claude", None), c2=("sonnet", "claude", None))
    assert env.disp(cfg).run_pass()["dispatched"] == []
    assert env.h.sent == []


def test_tier_and_lane_matching(env):
    env.h.add("c1")
    env.h.add("o1")
    env.add("sonnet-any")
    env.add("opus-lane", "opus", lane="lane6")
    cfg = config(env.tmp, c1=("sonnet", "claude", "lane4"), o1=("opus", "claude", "lane3"))
    r = env.disp(cfg).run_pass()
    assert r["dispatched"] == ["sonnet-any"]  # o1 is lane3: the opus task is bound to lane6
    assert env.state("opus-lane") == "queued"


def test_resumed_task_goes_to_its_lane_with_the_job_results_in_the_prompt(env):
    env.h.add("c1")
    env.add("t1", lane="lane4")
    env.add("other")
    cfg = config(env.tmp, c1=("sonnet", "claude", "lane4"))
    env.disp(cfg).run_pass()
    env.q.db.execute("UPDATE tasks SET state='running' WHERE id='t1'")
    q.add_job(env.q, "farm", {"ids": ["J1"], "host": "chris@chris", "cwd": "/farm/home/chris"}, "t1", "j1")
    a = q.build_parser().parse_args(["park", "t1", "--job", "j1"])
    a.fn(env.q, a)
    a = q.build_parser().parse_args(["job", "done", "j1", "--result", "farm: 3 job(s) done", "--path", "/farm/x"])
    a.fn(env.q, a)
    assert env.state("t1") == "ready"
    env.h.agents["c1"]["status"] = "idle"
    r = env.disp(cfg).run_pass()
    assert r["dispatched"] == ["t1"]  # ready first, and `other` waits
    p = env.prompts("c1")[-1]
    assert "RESUMED" in p and "job j1 (farm) done: farm: 3 job(s) done" in p and "/farm/x" in p


def test_codex_pane_new_chooser_enter_once_cwd_checked_and_no_q_done_in_the_prompt(env):
    env.h.add("r1", kind="codex")
    env.add("rev", "codex", report=str(env.tmp / "rev-review.md"))
    cfg = config(env.tmp, r1=("codex", "codex", None))
    r = env.disp(cfg).run_pass()
    assert r["dispatched"] == ["rev"]
    kinds = [(x[1], x[2] if x[1] == "keys" else x[2][:5]) for x in env.h.sent]
    assert kinds[0] == ("prompt", "/new") and kinds[1] == ("keys", ("enter",)) and kinds[2][0] == "prompt"
    assert len([k for k in env.h.sent if k[1] == "keys"]) == 1
    p = env.prompts("r1")[-1]
    assert "Do not run tools/q.py" in p and "VERDICT" in p and "section 'Reviewer brief'" in p


def test_codex_stray_worktree_after_new_fails_the_task_and_sends_no_prompt(env):
    env.h.add("r1", kind="codex")
    env.h.stray.add("r1")
    env.add("rev", "codex")
    cfg = config(env.tmp, r1=("codex", "codex", None))
    r = env.disp(cfg).run_pass()
    assert r["failed"] == ["rev"] and env.state("rev") == "failed"
    assert "stray" in env.q.task("rev")["note"]
    assert [x[2] for x in env.h.sent if x[1] == "prompt"] == ["/new"]


def test_chooser_that_highlights_the_other_option_is_not_answered(env):
    env.h.add("r1", kind="codex")
    env.add("rev", "codex")
    cfg = config(env.tmp, r1=("codex", "codex", None))
    orig = env.h.run

    def run(*args):
        rc, js, raw = orig(*args)
        if args[:2] == ("agent", "prompt") and args[3] == "/new":
            env.h.agents["r1"]["screen"] = "  Use current Git worktree\n  › New worktree\n"
        return rc, js, raw

    env.h.run = run
    r = env.disp(cfg).run_pass()
    assert r["failed"] == ["rev"] and "highlights another option" in env.q.task("rev")["note"]
    assert [x for x in env.h.sent if x[1] == "keys"] == []


def test_chooser_without_markers_gets_enter(env):
    env.h.add("r1", kind="codex")
    env.h.chooser_marker = False
    env.add("rev", "codex")
    assert env.disp(config(env.tmp, r1=("codex", "codex", None))).run_pass()["dispatched"] == ["rev"]


def test_prompt_that_does_not_land_fails_the_task_loudly_and_is_not_retried(env):
    env.h.add("c1")
    env.h.swallow.add("c1")
    env.add("t1")
    cfg = config(env.tmp, c1=("sonnet", "claude", None))
    r = env.disp(cfg).run_pass()
    assert r["failed"] == ["t1"] and env.state("t1") == "failed"
    assert any("dispatch-failed id=t1" in l for l in (env.q.path.parent / "queue-events.log").read_text().splitlines())
    assert env.disp(cfg).run_pass()["dispatched"] == []  # failed is final until the orchestrator retries it


def test_prep_runs_first_and_its_failure_fails_the_task_once(env):
    env.h.add("c1")
    mark = env.tmp / "prepped"
    env.add("ok", prep=f"touch {mark}")
    env.add("bad", prep="echo broken >&2; exit 3", priority=5)
    cfg = config(env.tmp, c1=("sonnet", "claude", None))
    r = env.disp(cfg).run_pass()
    assert r["failed"] == ["bad"] and env.state("bad") == "failed" and "prep failed (exit 3)" in env.q.task("bad")["note"]
    assert env.h.sent == []  # nothing was sent to the pane for the failed prep
    r = env.disp(cfg).run_pass()
    assert r["dispatched"] == ["ok"] and mark.exists()


def test_never_touches_the_orchestrator_an_unlisted_pane_or_a_wrong_cwd(env):
    env.h.add("mml-orchestrator", title="MML Orchestrator")
    env.h.add("stranger")
    env.h.add("c1", cwd=str(env.tmp / "elsewhere"))
    env.add("t1")
    cfg = config(env.tmp, c1=("sonnet", "claude", None))
    assert env.disp(cfg).run_pass()["dispatched"] == []
    assert env.h.sent == []
    assert any("cwd" in o for o in env.out)
    with pytest.raises(qd.SetupError):
        d = {"panes": {"mml-orchestrator": {"tier": "sonnet", "kind": "claude", "worktree": "/x"}}}
        (env.tmp / "bad.yaml").write_text(json.dumps(d))
        qd.load_config(env.tmp / "bad.yaml")


def test_a_pane_of_the_wrong_kind_is_skipped(env):
    env.h.add("c1", kind="codex")
    env.add("t1")
    assert env.disp(config(env.tmp, c1=("sonnet", "claude", None))).run_pass()["dispatched"] == []
    assert env.h.sent == []


def test_only_option_selects_panes(env):
    env.h.add("c1")
    env.h.add("c2")
    env.add("t1")
    cfg = config(env.tmp, c1=("sonnet", "claude", None), c2=("sonnet", "claude", None))
    assert env.disp(cfg, only=["c2"]).run_pass()["dispatched"] == ["t1"]
    assert env.q.task("t1")["pane"] == "c2"


def test_claims_are_respected_across_panes_in_one_pass(env):
    env.h.add("c1")
    env.h.add("c2")
    env.add("a", claim="main:func_1")
    env.add("b", claim="main:func_1")
    cfg = config(env.tmp, c1=("sonnet", "claude", None), c2=("sonnet", "claude", None))
    assert env.disp(cfg).run_pass()["dispatched"] == ["a"]


def test_stop_file_stops_the_pass(env):
    env.h.add("c1")
    env.add("t1")
    (env.q.path.parent / "STOP").write_text("")
    assert env.disp(config(env.tmp, c1=("sonnet", "claude", None))).run_pass()["dispatched"] == []


def test_reap_finishes_a_task_whose_report_is_done_and_pane_idle(env):
    env.h.add("r1", kind="codex")
    rep = env.tmp / "rev-review.md"
    env.add("rev", "codex", report=str(rep))
    cfg = config(env.tmp, r1=("codex", "codex", None))
    env.disp(cfg).run_pass()
    assert env.state("rev") == "running"
    rep.write_text("findings\nVERDICT: APPROVE\n")
    env.h.agents["r1"]["status"] = "working"
    assert env.disp(cfg).run_pass()["reaped"] == []  # still working: the reviewer may be editing
    env.h.agents["r1"]["status"] = "idle"
    assert env.disp(cfg).run_pass()["reaped"] == ["rev"]
    assert env.state("rev") == "done" and env.q.task("rev")["note"] == "VERDICT: APPROVE"


def test_a_stale_report_is_not_reaped_and_dry_run_only_says_so(env):
    env.h.add("r1", kind="codex")
    rep = env.tmp / "old-review.md"
    rep.write_text("VERDICT: APPROVE\n")
    os.utime(rep, (time.time() - 3600, time.time() - 3600))
    env.add("rev", "codex", report=str(rep))
    cfg = config(env.tmp, r1=("codex", "codex", None))
    env.disp(cfg).run_pass()
    assert env.disp(cfg).run_pass()["reaped"] == []
    rep.write_text("VERDICT: APPROVE\n")
    env.h.agents["r1"]["status"] = "idle"
    r = env.disp(cfg, live=False).run_pass()
    assert r["reaped"] == ["rev"] and env.state("rev") == "running"
    assert any("would finish rev" in o for o in env.out)


def test_the_real_config_loads_and_names_only_workers():
    cfg = qd.load_config(ROOT / "config/q_panes.yaml")
    assert {"mml-coder4", "mml-coder6", "mml-reviewer6"} <= set(cfg["panes"])
    assert not any("orchestrator" in n for n in cfg["panes"])
    assert {c["tier"] for c in cfg["panes"].values()} <= set(q.TIERS)


def test_cli_dry_run_with_a_fake_herdr_binary(tmp_path):
    fake = tmp_path / "bin"
    fake.mkdir()
    agents = {"result": {"agents": [{"agent": "claude", "agent_status": "idle", "cwd": str(Path("~/MML1-lane4").expanduser()), "pane_id": "w1:p9",
                                     "terminal_id": "t9", "name": "mml-coder4", "terminal_title_stripped": "MML Coder 4", "state_change_seq": 4,
                                     "interactive_ready": True, "agent_session": {"agent": "claude", "kind": "id", "value": "s"}}]}}
    (tmp_path / "agents.json").write_text(json.dumps(agents))
    (fake / "herdr").write_text(f"#!/bin/sh\nif [ \"$1 $2\" = 'agent list' ]; then cat {tmp_path}/agents.json; else echo \"$@\" >> {tmp_path}/other.log; exit 1; fi\n")
    (fake / "herdr").chmod(0o755)
    db = tmp_path / "team" / "queue.db"
    brief = tmp_path / "b.md"
    brief.write_text("x\n")
    run = lambda *a: subprocess.run([sys.executable, str(ROOT / "tools" / a[0]), "--db", str(db)] + list(a[1:]), capture_output=True, text=True,
                                    env=dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}"))
    assert run("q.py", "add", "t1", "--tier", "sonnet", "--brief", str(brief)).returncode == 0
    p = run("q_dispatch.py", "--pane", "mml-coder4")
    assert p.returncode == 0, p.stderr
    assert "DRY RUN: would give t1" in p.stdout and "mml-coder4" in p.stdout
    assert not (tmp_path / "other.log").exists()  # only `agent list` was called
    assert run("q.py", "ls", "--json").stdout.count('"state": "queued"') == 1
    (tmp_path / "team" / "STOP").write_text("")
    assert "STOP file present" in run("q_dispatch.py").stdout


def test_second_live_dispatcher_is_refused(tmp_path):
    db = tmp_path / "team" / "queue.db"
    q.Queue(db).close()
    import fcntl
    holder = open(db.parent / "q_dispatch.lock", "w")
    fcntl.flock(holder, fcntl.LOCK_EX)
    p = subprocess.run([sys.executable, str(ROOT / "tools/q_dispatch.py"), "--db", str(db), "--live"], capture_output=True, text=True)
    assert p.returncode == 2 and "another dispatcher" in p.stderr


def test_dry_run_flag_is_accepted_and_excludes_live(tmp_path, capsys):
    cfgp = tmp_path / "p.yaml"
    cfgp.write_text(f"panes:\n  c1: {{tier: sonnet, kind: claude, worktree: {tmp_path}}}\n")
    with pytest.raises(SystemExit) as e:
        qd.main(["--config", str(cfgp), "--db", str(tmp_path / "q.db"), "--live", "--dry-run"])
    assert e.value.code == 2 and "exclude each other" in capsys.readouterr().err


def test_a_dry_run_loops_with_the_loop_flag_until_stop_and_changes_nothing(tmp_path):
    fake = tmp_path / "bin"
    fake.mkdir()
    (fake / "herdr").write_text(f"#!/bin/sh\nif [ \"$1 $2\" = 'agent list' ]; then echo '{{\"result\": {{\"agents\": []}}}}'; else echo \"$@\" >> {tmp_path}/other.log; exit 1; fi\n")
    (fake / "herdr").chmod(0o755)
    db = tmp_path / "team" / "queue.db"
    q.Queue(db).close()
    p = subprocess.Popen([sys.executable, str(ROOT / "tools/q_dispatch.py"), "--db", str(db), "--dry-run", "--loop", "--interval", "0.2"],
                         stdout=subprocess.PIPE, text=True, env=dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}"))
    seen = 0
    while seen < 3:
        if "pass:" in p.stdout.readline():
            seen += 1
    (tmp_path / "team" / "STOP").write_text("")
    out, _ = p.communicate(timeout=20)
    assert p.returncode == 0 and "a live run would exit now" in out and not (tmp_path / "other.log").exists()
