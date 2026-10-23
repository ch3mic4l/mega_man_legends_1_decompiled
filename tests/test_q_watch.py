"""tools/q_watch.py against a fake `ssh` (it prints a canned `farm ls --json`; no network, no farm, no game data): a finished farm job wakes its parked
task, an active or unlisted one does not, a lost connection or garbage answer is no result (one watch-error line), exit files of runner and local
jobs (a runner pass needs the PASS line), a dead pid without an exit file, a second watcher, and the ssh command line it builds."""
import json
import os
import stat
import subprocess
import sys
import time
from pathlib import Path

import importlib.util
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import q  # noqa: E402

spec = importlib.util.spec_from_file_location("q_watch", ROOT / "tools/q_watch.py")
qw = importlib.util.module_from_spec(spec)
sys.modules["q_watch"] = qw
spec.loader.exec_module(qw)


@pytest.fixture(autouse=True)
def orchestrator_env(monkeypatch):
    """These tests run as the orchestrator (a worker pane running them has MML_ROLE set: tests/test_q.py has the role tests)."""
    monkeypatch.delenv("MML_ROLE", raising=False)
    monkeypatch.delenv("HERDR_PANE_ID", raising=False)

FAKE_SSH = """#!{python}
import os, sys
d = os.environ["FAKE_SSH_DIR"]
open(os.path.join(d, "calls"), "a").write(" ".join(sys.argv[1:]) + "\\n")
mode = open(os.path.join(d, "mode")).read().strip()
if mode == "down":
    sys.stderr.write("ssh: connect to host chris port 22: Connection refused\\n")
    sys.exit(255)
sys.stdout.write(open(os.path.join(d, "farm.json")).read())
"""


@pytest.fixture
def env(tmp_path, monkeypatch):
    fake = tmp_path / "fake"
    fake.mkdir()
    ssh = fake / "ssh"
    ssh.write_text(FAKE_SSH.format(python=sys.executable))
    ssh.chmod(ssh.stat().st_mode | stat.S_IXUSR)
    (fake / "mode").write_text("up")
    (fake / "farm.json").write_text("[]")
    monkeypatch.setenv("FAKE_SSH_DIR", str(fake))
    queue = q.Queue(tmp_path / ".team" / "queue.db")
    brief = tmp_path / "b.md"
    brief.write_text("x\n")

    class E:
        pass

    e = E()
    e.q, e.fake, e.tmp = queue, fake, tmp_path
    e.w = qw.Watcher(queue, str(ssh))
    e.farm = lambda recs: (fake / "farm.json").write_text(json.dumps(recs))
    e.calls = lambda: (fake / "calls").read_text().splitlines() if (fake / "calls").exists() else []
    e.events = lambda: (queue.path.parent / "queue-events.log").read_text().splitlines()

    def parked(tid, kind, handle, jid="j1"):
        a = q.build_parser().parse_args(["add", tid, "--tier", "sonnet", "--brief", str(brief)])
        a.fn(queue, a)
        with queue.tx() as db:
            q.do_start(queue, db, tid, "p", "lane4")
        q.add_job(queue, kind, handle, tid, jid)
        a = q.build_parser().parse_args(["park", tid, "--job", jid])
        a.fn(queue, a)

    e.parked = parked
    e.state = lambda tid: queue.task(tid)["state"]
    e.jstate = lambda jid: queue.job(jid)["state"]
    return e


def rec(i, state, **kw):
    return dict({"id": i, "group": "g1", "state": state, "active": state in ("queued", "running"), "exit": None, "reason": None}, **kw)


FARM = {"host": "chris@chris", "cwd": "/farm/home/chris/mml", "ids": ["j0000002"], "group": None}


def test_farm_job_done_wakes_the_task(env):
    env.parked("t", "farm", FARM)
    env.farm([rec("j0000001", "done"), rec("j0000002", "running")])  # another project's job is done; ours runs
    assert env.w.run_once() == 0 and env.state("t") == "parked"
    env.farm([rec("j0000001", "done"), rec("j0000002", "done", exit=0)])
    assert env.w.run_once() == 1
    assert env.state("t") == "ready" and env.jstate("j1") == "done"
    assert env.q.task("t")["priority"] == q.READY_BOOST
    assert any(e.split()[1] == "task-ready" for e in env.events())
    assert "cd /farm/home/chris/mml && farm ls --json" in env.calls()[0]
    assert "BatchMode=yes" in env.calls()[0] and "chris@chris" in env.calls()[0]


def test_farm_failed_lost_cancelled_are_failed_jobs_with_the_reason(env):
    for state, reason in (("failed", "out of memory (limit 2G)"), ("lost", "node went offline"), ("cancelled", None)):
        env.q.db.execute("DELETE FROM jobs"), env.q.db.execute("DELETE FROM tasks")
        env.parked("t", "farm", FARM)
        env.farm([rec("j0000002", state, reason=reason, exit=137 if state == "failed" else None)])
        assert env.w.run_once() == 1
        j = env.q.job("j1")
        assert j["state"] == "failed" and state in j["result"] and (reason or "") in j["result"]
        assert env.state("t") == "ready"


def test_farm_group_waits_for_every_member(env):
    env.parked("t", "farm", dict(FARM, ids=[], group="g7"))
    env.farm([rec("a", "done", group="g7"), rec("b", "running", group="g7"), rec("c", "failed", group="g8")])
    assert env.w.run_once() == 0
    env.farm([rec("a", "done", group="g7"), rec("b", "done", group="g7"), rec("c", "failed", group="g8")])
    assert env.w.run_once() == 1 and env.jstate("j1") == "done"


def test_unlisted_job_stays_open_with_one_warning(env):
    env.parked("t", "farm", FARM)
    env.farm([rec("j0000009", "done")])
    for _ in range(3):
        assert env.w.run_once() == 0
    assert env.jstate("j1") == "open"
    assert len([e for e in env.events() if "watch-error" in e]) == 1


def test_lost_connection_is_no_result(env):
    env.parked("t", "farm", FARM)
    (env.fake / "mode").write_text("down")
    for _ in range(3):
        assert env.w.run_once() == 0
    assert env.jstate("j1") == "open" and env.state("t") == "parked"
    errs = [e for e in env.events() if "watch-error" in e]
    assert len(errs) == 1 and "exit 255" in errs[0]
    (env.fake / "mode").write_text("up")
    env.farm([rec("j0000002", "done")])
    assert env.w.run_once() == 1


def test_garbage_answers_are_no_result(env):
    env.parked("t", "farm", FARM)
    for text in ("not json", '{"a": 1}', "[1, 2]", ""):
        (env.fake / "farm.json").write_text(text)
        assert env.w.run_once() == 0
    assert env.jstate("j1") == "open"


def test_unusable_host_or_cwd_is_never_sent_to_ssh(env):
    env.parked("t", "farm", dict(FARM, host="x; rm -rf /"))
    env.parked("u", "farm", dict(FARM, cwd="/farm/$(id)"), jid="j2")
    assert env.w.run_once() == 0
    assert env.calls() == []


def test_one_ssh_call_per_host_and_pass(env):
    env.parked("t", "farm", FARM)
    env.parked("u", "farm", dict(FARM, ids=["j0000003"]), jid="j2")
    env.farm([rec("j0000002", "done"), rec("j0000003", "done")])
    assert env.w.run_once() == 2 and len(env.calls()) == 1


def test_local_job_by_exit_file_and_by_a_dead_pid(env):
    ef = env.tmp / "exit"
    env.parked("t", "local", {"pid": None, "exit_file": str(ef)})
    assert env.w.run_once() == 0  # no pid, no exit file: only the file can tell
    ef.write_text("4\n")
    assert env.w.run_once() == 1
    assert env.q.job("j1")["state"] == "failed" and env.q.job("j1")["result"] == "exit 4"
    p = subprocess.Popen(["true"])
    p.wait()
    env.parked("u", "local", {"pid": p.pid, "pid_start": None, "exit_file": str(env.tmp / "never")}, jid="j2")
    assert env.w.run_once() == 1
    assert "left no exit status" in env.q.job("j2")["result"]


def test_running_local_job_stays_open_and_a_reused_pid_is_not_it(env):
    sleeper = subprocess.Popen(["sleep", "30"])
    try:
        start = q.proc_start(sleeper.pid)
        env.parked("t", "local", {"pid": sleeper.pid, "pid_start": start, "exit_file": str(env.tmp / "e1")})
        assert env.w.run_once() == 0
        env.parked("u", "local", {"pid": sleeper.pid, "pid_start": start + 1, "exit_file": str(env.tmp / "e2")}, jid="j2")
        assert env.w.run_once() == 1 and env.jstate("j2") == "failed"
    finally:
        sleeper.kill()
        sleeper.wait()


def test_exit_file_that_is_not_a_number_is_no_result(env):
    ef = env.tmp / "exit"
    ef.write_text("garbage")
    env.parked("t", "local", {"pid": None, "exit_file": str(ef)})
    assert env.w.run_once() == 0 and env.jstate("j1") == "open"
    ef.write_text("0\n")
    assert env.w.run_once() == 1 and env.jstate("j1") == "done"


@pytest.mark.parametrize("rc,out,state,word", [
    (0, "x\nci_local: 0123abcd: PASS (base) in 5s\n", "done", "PASS"),
    (0, "ci_remote: 0123abcd on h: exit 0\n", "failed", "no `ci_local"),
    (0, "ci_local: 0123abcd: FAIL (make check)\n", "failed", "no `ci_local"),
    (1, "ci_local: 0123abcd: FAIL (make check)\n", "failed", "a check failed"),
    (2, "", "failed", "busy"),
    (3, "", "failed", "no verdict"),
])
def test_runner_job_needs_the_pass_line(env, rc, out, state, word):
    ef, of = env.tmp / "exit", env.tmp / "out.log"
    of.write_text(out)
    ef.write_text(f"{rc}\n")
    env.parked("t", "runner", {"rev": "0123abcd", "steps": "base", "pid": None, "exit_file": str(ef), "out_file": str(of), "logs": "/l"})
    assert env.w.run_once() == 1
    j = env.q.job("j1")
    assert j["state"] == state and word in j["result"] and j["result_path"] == "/l"


def test_finished_and_cancelled_jobs_are_left_alone(env):
    env.parked("t", "farm", FARM)
    with env.q.tx() as db:
        db.execute("UPDATE jobs SET state='cancelled'")
    env.farm([rec("j0000002", "done")])
    assert env.w.run_once() == 0 and env.calls() == []


def test_stale_job_is_reported_once(env):
    env.parked("t", "local", {"pid": None, "exit_file": str(env.tmp / "e")})
    env.q.db.execute("UPDATE jobs SET created=?", (time.time() - 13 * 3600,))
    env.w.run_once()
    env.w.run_once()
    assert len([e for e in env.events() if "open 13.0 h" in e]) == 1


def test_cli_once_and_second_watcher(env):
    ef = env.tmp / "exit"
    env.parked("t", "local", {"pid": None, "exit_file": str(ef)})
    ef.write_text("0\n")
    env.q.close()
    cmd = [sys.executable, str(ROOT / "tools/q_watch.py"), "--db", str(env.q.path), "--once"]
    p = subprocess.run(cmd, capture_output=True, text=True)
    assert p.returncode == 0 and "1 job(s) finished" in p.stdout
    holder = open(env.q.path.parent / "q_watch.lock", "w")
    import fcntl
    fcntl.flock(holder, fcntl.LOCK_EX)
    p = subprocess.run(cmd, capture_output=True, text=True)
    assert p.returncode == 2 and "another watcher" in p.stderr
