"""tools/q.py, the work queue, on a temp database (no network, no herdr, no game data): add/next/start rules (tier, lane binding, deps, claims,
ready-first), the atomic reservation under contention (threads and processes), park/ready by a finished job, `done` and its report check,
orchestrator-only verbs, templates, job launch with its exit file, and the events log."""
import contextlib
import io
import json
import subprocess
import sys
import threading
import time
from pathlib import Path

import importlib.util
import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("q", ROOT / "tools/q.py")
q = importlib.util.module_from_spec(spec)
sys.modules["q"] = q
spec.loader.exec_module(q)


@pytest.fixture(autouse=True)
def orchestrator_env(monkeypatch):
    """These tests run as the orchestrator (a worker pane running them has MML_ROLE set: tests/test_q.py has the role tests)."""
    monkeypatch.delenv("MML_ROLE", raising=False)
    monkeypatch.delenv("HERDR_PANE_ID", raising=False)


def io_run(argv):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            rc = q.main(argv)
        except SystemExit as x:
            rc = x.code
    return rc, out.getvalue(), err.getvalue()


class Env:
    def __init__(self, tmp_path):
        self.tmp = tmp_path
        self.db = tmp_path / ".team" / "queue.db"
        self.brief = tmp_path / "brief.md"
        self.brief.write_text("do the thing\n")

    def run(self, *args, rc=0):
        out = io_run(["--db", str(self.db)] + [str(x) for x in args])
        assert out[0] == rc, f"q {args}: exit {out[0]} (wanted {rc}): {out[2]}"
        return out[1].strip()

    def add(self, tid, tier="sonnet", *extra, rc=0):
        if tier == "codex" and "--report" not in extra:
            extra += ("--report", str(self.db.parent / f"{tid}-review.md"))
        return self.run("add", tid, "--tier", tier, "--brief", self.brief, *extra, rc=rc)

    def events(self):
        return (self.db.parent / "queue-events.log").read_text().splitlines()

    def task(self, tid):
        return json.loads(self.run("show", tid, "--json"))["task"]


@pytest.fixture
def env(tmp_path):
    return Env(tmp_path)


def report(path, last):
    Path(path).write_text("what I did\n" + last + "\n")
    return str(path)


# ------------------------------------------------------------------------------------------------ claims

@pytest.mark.parametrize("a,b,overlap", [
    ("main:func_1", "main:func_1", True),
    ("main:func_1", "main:func_2", False),
    ("main:*", "main:func_2", True),
    ("main:func_2", "main:*", True),
    ("main:*", "st05:func_2", False),
    ("src/a/", "src/a/b.c", True),
    ("src/a/b.c", "src/a/", True),
    ("src/a/", "src/ab.c", False),
    ("src/a/b.c", "src/a/b.c", True),
    ("src/a/b.c", "src/a/c.c", False),
    ("src/a/", "main:func", False),
])
def test_claim_overlap(a, b, overlap):
    assert q.claim_overlap(a, b) is overlap


@pytest.mark.parametrize("bad", ["", "a b", "/etc/passwd", "../x", "a/../b"])
def test_bad_claims_are_usage_errors(env, bad):
    env.add("t1", "sonnet", "--claim", bad, rc=2)


# ------------------------------------------------------------------------------------------------ add / next / start

def test_add_validates(env):
    env.run("add", "bad id", "--tier", "sonnet", "--brief", env.brief, rc=2)
    env.run("add", "t1", "--tier", "sonnet", rc=2)  # no brief
    env.run("add", "t1", "--tier", "sonnet", "--brief", env.tmp / "nope.md", rc=2)
    env.run("add", "t1", "--tier", "sonnet", "--brief", env.brief, "--after", "ghost", rc=2)
    env.add("t1")
    env.add("t1", rc=1)  # exists
    assert io_run(["--db", str(env.db), "add", "t2", "--tier", "gpt", "--brief", str(env.brief)])[0] == 2  # argparse's own usage error


def test_next_filters_tier_and_orders_by_priority_then_age(env):
    env.add("a", "sonnet")
    env.add("b", "sonnet", "--priority", "5")
    env.add("c", "sonnet", "--priority", "5")
    env.add("o", "opus", "--priority", "99")
    assert env.run("next", "--tier", "sonnet") == "b"
    assert env.run("next", "--tier", "opus") == "o"
    env.run("next", "--tier", "haiku", rc=1)
    assert env.run("next", "--tier", "sonnet", "--take", "p1") == "b"
    assert env.run("next", "--tier", "sonnet", "--take", "p2") == "c"
    assert env.run("next", "--tier", "sonnet", "--take", "p3") == "a"
    env.run("next", "--tier", "sonnet", "--take", "p4", rc=1)


def test_lane_binding(env):
    env.add("any")
    env.add("bound", "sonnet", "--lane", "lane4", "--priority", "9")
    assert env.run("next", "--tier", "sonnet") == "any"  # no lane named: unbound tasks only
    assert env.run("next", "--tier", "sonnet", "--lane", "lane3") == "any"
    assert env.run("next", "--tier", "sonnet", "--lane", "lane4") == "bound"
    env.run("start", "bound", "--pane", "p", rc=1)  # wrong lane (none given)
    env.run("start", "bound", "--pane", "p", "--lane", "lane3", rc=1)
    env.run("start", "bound", "--pane", "p", "--lane", "lane4")


def test_deps_gate_and_failed_dep_blocks_forever(env, tmp_path):
    env.add("a")
    env.add("b", "sonnet", "--after", "a", "--priority", "9")
    assert env.run("next", "--tier", "sonnet") == "a"
    env.run("start", "b", "--pane", "p", rc=1)
    env.run("start", "a", "--pane", "p")
    env.run("next", "--tier", "sonnet", rc=1)  # b waits for a
    env.run("done", "a", "--report", report(tmp_path / "r.md", "STATUS: DONE"))
    assert env.run("next", "--tier", "sonnet") == "b"
    env.add("c")
    env.add("d", "sonnet", "--after", "c")
    env.run("fail", "c", "--reason", "x")
    assert "dependency c is failed" in env.run("show", "d")
    assert env.run("next", "--tier", "sonnet") == "b"


def test_claims_block_overlapping_tasks_and_a_ready_task_keeps_its_own(env, tmp_path):
    env.add("a", "sonnet", "--claim", "main:func_1", "--claim", "src/x/")
    env.add("b", "sonnet", "--claim", "main:func_1", "--priority", "9")
    env.add("c", "sonnet", "--claim", "src/x/y.c")
    env.add("d", "sonnet", "--claim", "main:func_2")
    env.run("start", "a", "--pane", "p1")
    assert env.run("next", "--tier", "sonnet") == "d"  # b (func_1) and c (under src/x/) are blocked by a
    assert "claim main:func_1 overlaps main:func_1 held by a" in env.run("show", "b")
    env.run("claims", "--check", "src/x/z.c", rc=1)
    env.run("claims", "--check", "main:func_9")
    # a parks: it still holds its claims
    env.run("job", "add", "--kind", "local", "--exit-file", env.tmp / "x", "--id", "j1", "--task", "a")
    env.run("park", "a", "--job", "j1")
    assert env.run("next", "--tier", "sonnet", "--take", "p2") == "d"
    env.run("next", "--tier", "sonnet", rc=1)
    assert env.run("claims").splitlines()[0].startswith("main:func_1\ta")
    # the job ends: a is ready and starts despite b's higher priority; b stays blocked until a is done
    env.run("job", "done", "j1")
    assert env.run("next", "--tier", "sonnet", "--lane", "") in ("a", )
    env.run("start", "a", "--pane", "p1")
    env.run("done", "a", "--report", report(tmp_path / "r.md", "STATUS: DONE"))
    assert env.run("next", "--tier", "sonnet") == "b"


def test_one_task_per_pane(env):
    env.add("a")
    env.add("b")
    env.run("start", "a", "--pane", "p1")
    env.run("start", "b", "--pane", "p1", rc=1)
    env.run("start", "a", "--pane", "p2", rc=1)  # already running


def test_ready_follow_up_goes_first_and_to_its_lane(env):
    env.add("old", "opus", "--priority", "50")
    env.add("fu", "opus", "--priority", "1")
    env.run("start", "fu", "--pane", "p1", "--lane", "lane4")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "jf", "--task", "fu")
    env.run("park", "fu", "--job", "jf")
    assert env.task("fu")["lane"] == "lane4"  # bound to the lane that ran it
    assert env.run("next", "--tier", "opus") == "old"
    env.run("job", "fail", "jf", "--result", "exit code 3")
    t = env.task("fu")
    assert t["state"] == "ready" and t["priority"] == 1 + q.READY_BOOST
    assert env.run("next", "--tier", "opus") == "old"  # a ready task is for its own lane only
    assert env.run("next", "--tier", "opus", "--lane", "lane4") == "fu"  # ready first, whatever the priority of `old`
    assert env.run("next", "--tier", "opus", "--lane", "lane3") == "old"


def test_park_waits_for_every_job(env):
    env.add("a")
    env.run("start", "a", "--pane", "p")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "j1")
    env.run("job", "add", "--kind", "farm", "--group", "G1", "--id", "j2")
    env.run("park", "a", "--job", "j1", "--job", "j2")
    env.run("job", "done", "j1")
    assert env.task("a")["state"] == "parked"
    env.run("job", "done", "j1", rc=1)  # a finished job stays finished
    env.run("job", "fail", "j2")
    assert env.task("a")["state"] == "ready"


def test_park_on_a_job_that_finished_already_is_ready_at_once(env):
    env.add("a")
    env.run("start", "a", "--pane", "p")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J9", "--id", "j3")
    env.run("job", "done", "j3")
    env.run("park", "a", "--job", "j3")
    assert env.task("a")["state"] == "ready"


def test_park_refusals(env):
    env.add("a")
    env.add("b")
    env.run("start", "a", "--pane", "p")
    env.run("start", "b", "--pane", "q")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J9", "--id", "j4")
    env.run("park", "a", "--job", "j4")
    env.run("park", "a", "--job", "j4", rc=1)  # not running now
    env.run("park", "b", "--job", "j4", rc=1)  # j4 parks a
    env.run("park", "b", rc=2)  # no job
    env.run("park", "b", "--job", "ghost", rc=2)


def test_job_for_a_task_that_is_not_running_is_refused(env):
    env.add("a")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--task", "a", rc=1)


def test_done_needs_a_finished_report(env, tmp_path):
    env.add("a", "sonnet", "--report", tmp_path / "rep.md")
    env.run("start", "a", "--pane", "p")
    env.run("done", "a", rc=2)  # the named report does not exist
    (tmp_path / "rep.md").write_text("working...\n")
    env.run("done", "a", rc=2)  # no marker
    (tmp_path / "rep.md").write_text("x\nSTATUS: DONE\nmore\n")
    env.run("done", "a", rc=2)  # marker not last
    report(tmp_path / "rep.md", "STATUS: DONE")
    assert "done" in env.run("done", "a")
    env.run("done", "a", rc=1)
    env.add("b")
    env.run("start", "b", "--pane", "p")
    env.run("done", "b", rc=2)  # names no report


def test_blocked_report_fails_the_task_and_a_review_verdict_is_done(env, tmp_path):
    env.add("a")
    env.add("r", "codex")
    env.run("start", "a", "--pane", "p")
    env.run("start", "r", "--pane", "rv")
    env.run("done", "a", "--report", report(tmp_path / "a.md", "STATUS: BLOCKED"))
    env.run("done", "r", "--report", report(tmp_path / "r.md", "VERDICT: CHANGES REQUESTED"))
    s = {t["id"]: t for t in json.loads(env.run("ls", "--all", "--json"))}
    assert s["a"]["state"] == "failed" and s["a"]["note"] == "STATUS: BLOCKED"
    assert s["r"]["state"] == "done" and s["r"]["note"] == "VERDICT: CHANGES REQUESTED"


def test_cancel_drops_jobs_release_and_retry_are_orchestrator_only(env):
    env.add("a")
    env.run("start", "a", "--pane", "p")
    env.run("release", "a", rc=1)
    env.run("release", "a", "--orchestrator")
    assert env.task("a")["pane"] is None
    env.run("start", "a", "--pane", "p")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "j1", "--task", "a")
    env.run("park", "a", "--job", "j1")
    env.run("cancel", "a")
    assert json.loads(env.run("job", "ls", "--all", "--json"))[0]["state"] == "cancelled"
    env.run("cancel", "a", rc=1)
    env.run("retry", "a", rc=1)
    env.run("retry", "a", "--orchestrator")
    assert env.run("next", "--tier", "sonnet") == "a"


def test_ls_hides_finished_by_default(env, tmp_path):
    env.add("a")
    env.add("b")
    env.run("start", "a", "--pane", "p")
    env.run("done", "a", "--report", report(tmp_path / "r.md", "STATUS: DONE"))
    assert [t["id"] for t in json.loads(env.run("ls", "--json"))] == ["b"]
    assert {t["id"] for t in json.loads(env.run("ls", "--all", "--json"))} == {"a", "b"}
    assert [t["id"] for t in json.loads(env.run("ls", "--state", "queued", "--json"))] == ["b"]
    assert "b " in env.run("ls")


def test_events_log(env, tmp_path):
    env.add("a")
    env.run("start", "a", "--pane", "p")
    env.run("done", "a", "--report", report(tmp_path / "r.md", "STATUS: DONE"))
    ev = env.events()
    assert [e.split()[1] for e in ev] == ["task-add", "task-start", "task-done"]
    assert all(e[:4].isdigit() for e in ev)


# ------------------------------------------------------------------------------------------------ contention

def test_reservation_is_atomic_across_threads(env):
    n = 12
    for i in range(n):
        env.add(f"t{i:02d}")
    got, lock = [], threading.Lock()

    def worker(k):
        mine = 0
        qq = q.Queue(env.db)
        try:
            while True:
                with qq.tx() as db:
                    t = q.pick_next(db, "sonnet", None)
                    if t is None:
                        return
                    mine += 1
                    q.do_start(qq, db, t["id"], f"pane{k}-{mine}", None)  # a pane runs one task: a fresh one per take
                with lock:
                    got.append(t["id"])
        finally:
            qq.close()

    ts = [threading.Thread(target=worker, args=(k,)) for k in range(6)]
    [t.start() for t in ts]
    [t.join() for t in ts]
    assert sorted(got) == [f"t{i:02d}" for i in range(n)]  # every task exactly once


def cli(db, *args):
    return subprocess.Popen([sys.executable, str(ROOT / "tools/q.py"), "--db", str(db)] + list(args), stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, text=True)


def test_next_take_is_atomic_across_processes(env):
    for i in range(8):
        env.add(f"t{i}")
    procs = [cli(env.db, "next", "--tier", "sonnet", "--take", f"p{k}") for k in range(8)]
    outs = [p.communicate()[0].strip() for p in procs]
    assert sorted(outs) == sorted(f"t{i}" for i in range(8))
    env.run("next", "--tier", "sonnet", rc=1)


def test_overlapping_claims_are_never_both_taken_under_contention(env):
    for i in range(6):
        env.add(f"c{i}", "sonnet", "--claim", "main:func_1")
    procs = [cli(env.db, "next", "--tier", "sonnet", "--take", f"p{k}") for k in range(6)]
    outs = [p.communicate()[0].strip() for p in procs]
    assert len([o for o in outs if o]) == 1


# ------------------------------------------------------------------------------------------------ templates

def test_template_renders_with_defaults_includes_and_missing_keys(env, tmp_path, monkeypatch):
    tdir = tmp_path / "tpl"
    tdir.mkdir()
    (tdir / "_common.md").write_text("Rules for {{id}}; report {{report}}.\n")
    (tdir / "demo.md").write_text("{{include _common}}\nDo {{what}} in {{where|the lane}}.\n")
    monkeypatch.setattr(q, "TEMPLATES", tdir)
    env.run("add", "t1", "--tier", "sonnet", "--template", "demo", "--set", "what=work", "--worktree", "/w")
    brief = (env.db.parent / "briefs" / "t1.md").read_text()
    assert brief == f"Rules for t1; report {env.db.parent}/t1-report.md.\nDo work in the lane.\n"
    t = env.task("t1")
    assert t["report"] == f"{env.db.parent}/t1-report.md" and t["brief"].endswith("briefs/t1.md")
    env.run("add", "t2", "--tier", "sonnet", "--template", "demo", rc=2)  # `what` has no value
    assert not (env.db.parent / "briefs" / "t2.md").exists()
    env.run("add", "t3", "--tier", "sonnet", "--template", "ghost", rc=2)
    env.run("add", "t4", "--tier", "sonnet", "--template", "demo", "--brief", env.brief, rc=2)
    env.run("add", "t5", "--tier", "sonnet", "--template", "demo", "--set", "oops", rc=2)


def test_real_templates_render():
    names = sorted(p.stem for p in q.TEMPLATES.glob("*.md") if not p.stem.startswith("_"))
    assert {"sweep-batch", "family-batch", "farm-hit", "review", "fix-round"} <= set(names)
    for n in names:
        keys = [k for k in q.template_keys(n) if k not in ("id", "tier", "report", "team_dir")]
        vals = {k: f"<{k}>" for k in keys}
        text = q.render_template(n, dict(vals, id="x-r1", tier="sonnet", report="/r.md", team_dir="/t"))
        assert "{{" not in text and "x-r1" in text


# ------------------------------------------------------------------------------------------------ jobs

def test_job_launch_local_writes_exit_file(env):
    env.add("a")
    env.run("start", "a", "--pane", "p")
    jid = env.run("job", "launch", "--kind", "local", "--task", "a", "--", "bash", "-c", "echo hi; exit 3")
    h = json.loads(env.run("job", "show", jid, "--json"))["handle"]
    for _ in range(200):
        if Path(h["exit_file"]).exists():
            break
        time.sleep(0.05)
    assert Path(h["exit_file"]).read_text().strip() == "3"
    assert Path(h["out_file"]).read_text() == "hi\n"
    assert h["pid_start"] is not None


def test_job_add_and_launch_validate(env):
    env.run("job", "launch", "--kind", "runner", "--rev", "HEAD", "--", "echo", rc=2)
    env.run("job", "launch", "--kind", "local", rc=2)
    env.run("job", "add", "--kind", "runner", "--rev", "abc", rc=2)  # no exit file
    env.run("job", "add", "--kind", "farm", rc=2)
    env.run("job", "add", "--kind", "farm", "--farm-id", "a;b", rc=2)


def test_default_db_is_the_main_checkouts(monkeypatch):
    monkeypatch.delenv("MML_QUEUE_DB", raising=False)
    p = q.default_db()
    assert p.name == "queue.db" and p.parent.name == ".team" and (p.parent.parent / ".git").exists()
    monkeypatch.setenv("MML_QUEUE_DB", "/x/y.db")
    assert q.default_db() == Path("/x/y.db")


# ------------------------------------------------------------------------------------------------ roles (user 2026-10-23)

def as_worker(monkeypatch, pane=None):
    monkeypatch.setenv("MML_ROLE", "coder")
    if pane:
        monkeypatch.setenv("HERDR_PANE_ID", pane)


def test_workers_never_create_or_change_tasks(env, monkeypatch, tmp_path):
    env.add("a")
    env.add("b")
    env.run("start", "a", "--pane", "p", "--pane-id", "w1:p1")
    as_worker(monkeypatch, "w1:p1")
    env.add("new", rc=1)
    assert "orchestrator's" in io_run(["--db", str(env.db), "add", "new", "--tier", "sonnet", "--brief", str(env.brief)])[2]
    env.run("cancel", "b", rc=1)
    env.run("cancel", "a", rc=1)
    env.run("release", "a", "--orchestrator", rc=1)  # the flag alone is not enough for a worker
    env.run("retry", "a", "--orchestrator", rc=1)
    env.run("priority", "b", 7, rc=1)
    env.run("start", "b", "--pane", "p2", rc=1)
    env.run("next", "--tier", "sonnet", "--take", "p3", rc=1)
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "jy", rc=1)
    assert [t["id"] for t in json.loads(env.run("ls", "--state", "queued", "--json"))] == ["b"]  # reads stay open
    env.run("show", "a")
    env.run("claims")
    env.run("next", "--tier", "sonnet")


def test_workers_may_record_park_and_close_only_their_own_task(env, monkeypatch, tmp_path):
    env.add("a")
    env.add("b")
    env.run("start", "a", "--pane", "pa", "--pane-id", "w1:p1")
    env.run("start", "b", "--pane", "pb", "--pane-id", "w1:p2")
    as_worker(monkeypatch, "w1:p1")
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "j1", "--task", "b", rc=1)  # b is another pane's
    env.run("job", "add", "--kind", "farm", "--farm-id", "J1", "--id", "j1", "--task", "a")
    env.run("job", "done", "j1", rc=1)  # job results are the watcher's
    env.run("job", "fail", "j1", rc=1)
    env.run("job", "cancel", "j1", rc=1)
    env.run("park", "b", "--job", "j1", rc=1)
    env.run("done", "b", "--report", report(tmp_path / "b.md", "STATUS: DONE"), rc=1)
    env.run("fail", "b", rc=1)
    env.run("park", "a", "--job", "j1")
    monkeypatch.delenv("MML_ROLE")
    env.run("job", "done", "j1")
    env.run("start", "a", "--pane", "pa", "--pane-id", "w1:p1")
    as_worker(monkeypatch, "w1:p1")
    env.run("done", "a", "--report", report(tmp_path / "a.md", "STATUS: DONE"))
    env.run("done", "a", "--report", report(tmp_path / "a.md", "STATUS: DONE"), rc=1)  # no longer running
    monkeypatch.setenv("HERDR_PANE_ID", "w1:p2")
    env.run("fail", "b", "--reason", "cannot")
    assert env.task("b")["state"] == "failed"


def test_the_orchestrator_may_do_everything(env, tmp_path):
    env.add("a")
    env.run("priority", "a", 3)
    assert env.task("a")["priority"] == 3
    env.run("start", "a", "--pane", "p")
    env.run("fail", "a")
    env.run("retry", "a", "--orchestrator")
    env.run("cancel", "a")


def test_a_codex_task_needs_a_report_path(env):
    assert "needs --report" in io_run(["--db", str(env.db), "add", "r", "--tier", "codex", "--brief", str(env.brief)])[2]
    env.run("add", "r", "--tier", "codex", "--brief", env.brief, rc=2)
    env.run("add", "r", "--tier", "codex", "--brief", env.brief, "--report", str(env.db.parent / "r-review.md"))


def test_a_database_without_the_pane_id_column_is_upgraded(tmp_path):
    import sqlite3
    path = tmp_path / "old.db"
    db = sqlite3.connect(path)
    db.executescript(q.SCHEMA.replace("  pane_id TEXT,", "  -- no pane_id\n").replace("  pane_id TEXT,         --", "  --"))
    db.commit()
    db.close()
    assert "pane_id" not in [r[1] for r in sqlite3.connect(path).execute("PRAGMA table_info(tasks)")]
    queue = q.Queue(path)
    assert "pane_id" in [r["name"] for r in queue.db.execute("PRAGMA table_info(tasks)")]
