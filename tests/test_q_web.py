"""tools/q_web.py: the JSON of /api/state on a temp queue database with a fake herdr, a fake farm and a swarm log; the token (403 without, cookie after
/?t=), the read-only methods, the bind refusals, the token file's permissions and the ANSI stripping. No network beyond loopback, no game data."""
import http.client
import json
import os
import stat
import sys
import threading
import time
from datetime import datetime
from pathlib import Path

import importlib.util
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import q  # noqa: E402

spec = importlib.util.spec_from_file_location("q_web", ROOT / "tools/q_web.py")
qw = importlib.util.module_from_spec(spec)
sys.modules["q_web"] = qw
spec.loader.exec_module(qw)

TOKEN = "t" * 40


@pytest.fixture(autouse=True)
def orchestrator_env(monkeypatch):
    monkeypatch.delenv("MML_ROLE", raising=False)
    monkeypatch.delenv("HERDR_PANE_ID", raising=False)


class FakeHerdr:
    def __init__(self):
        self.calls = []
        self.fail = False
        self.agents = [
            {"pane_id": "w1:p1", "terminal_id": "t1", "agent": "claude", "name": "mml-coder4", "terminal_title_stripped": "c4", "cwd": "/home/chris/MML1-lane4",
             "agent_status": "working", "interactive_ready": True},
            {"pane_id": "w1:p2", "terminal_id": "t2", "agent": "codex", "name": "mml-reviewer", "terminal_title_stripped": "r", "cwd": "/home/chris/MML1",
             "agent_status": "idle", "interactive_ready": True},
            {"pane_id": "w1:p9", "terminal_id": "t9", "agent": "claude", "name": "someone-else", "terminal_title_stripped": "x", "cwd": "/home/chris/MML1",
             "agent_status": "idle", "interactive_ready": True},
        ]
        self.screen = "\x1b[31mred line\x1b[0m\n\n" + "\n".join(f"line {i}" for i in range(20)) + "\x1b]0;title\x07\n"

    def run(self, *args):
        self.calls.append(args)
        if self.fail:
            return 1, None, "boom"
        if args[:2] == ("agent", "list"):
            return 0, {"result": {"agents": self.agents}}, ""
        if args[:2] == ("agent", "read"):
            return 0, None, self.screen
        return 1, None, "unexpected"


class Src:
    def __init__(self, v, err=None):
        self.v, self.err = v, err

    def get(self):
        return self.v, self.err, 5.0


@pytest.fixture
def env(tmp_path):
    cfgp = tmp_path / "panes.yaml"
    cfgp.write_text(f"""panes:
  mml-coder4: {{tier: sonnet, kind: claude, lane: lane4, worktree: {tmp_path}}}
  mml-reviewer: {{tier: codex, kind: codex, worktree: {tmp_path}}}
  mml-coder6: {{tier: opus, kind: claude, lane: lane6, worktree: {tmp_path}}}
""")
    import q_dispatch as qd
    cfg = qd.load_config(cfgp)
    brief = tmp_path / "brief.md"
    brief.write_text("# Convert the sweep batch\nbody\n")
    queue = q.Queue(tmp_path / "queue.db")
    swarm = tmp_path / "daemon.log"
    swarm.write_text("10:00:00 daemon start at abc\n10:01:00 OK aaa st01: f1\n10:02:00 REJECT bbb st01: f2\n10:03:00 OK ccc st01: f3\n")

    class E:
        pass

    e = E()
    e.tmp, e.q, e.brief, e.swarm, e.cfg = tmp_path, queue, brief, swarm, cfg
    e.herdr = FakeHerdr()
    e.farm = Src([{"name": "permute f", "state": "running"}])
    e.runner = Src({"host": "chris-compiler", "busy": False})
    e.state = qw.State(queue.path, cfg, e.herdr, e.farm, e.runner, swarm)

    def add(tid, tier="sonnet", *extra):
        a = q.build_parser().parse_args(["add", tid, "--tier", tier, "--brief", str(brief), *extra])
        a.fn(queue, a)

    e.add = add
    return e


def test_snapshot_sections(env):
    for t in ("run1", "park1", "q1", "q2", "d1"):
        env.add(t)
    with env.q.tx() as db:
        q.do_start(env.q, db, "run1", "mml-coder4", "lane4", "w1:p1")
    with env.q.tx() as db:
        q.do_start(env.q, db, "park1", "pk", "lane4")
    q.add_job(env.q, "farm", {"host": "chris@chris", "cwd": "/c", "ids": ["j1"], "group": None}, "park1", "jobA")
    a = q.build_parser().parse_args(["park", "park1", "--job", "jobA"])
    a.fn(env.q, a)
    env.q.db.execute("UPDATE tasks SET priority=5 WHERE id='q2'")
    with env.q.tx() as db:
        q.do_start(env.q, db, "d1", "dd", "lane4")
    env.q.db.execute("UPDATE tasks SET state='done', finished=?, pane=NULL WHERE id='d1'", (time.time(),))
    env.state.panes.refresh()
    s = env.state.snapshot()
    assert [t["id"] for t in s["working"]] == ["run1"] and s["working"][0]["title"] == "Convert the sweep batch"
    assert s["working"][0]["pane"] == "mml-coder4" and s["working"][0]["elapsed_s"] >= 0
    assert [t["id"] for t in s["waiting"]] == ["park1"] and s["waiting"][0]["jobs"][0]["id"] == "jobA"
    assert [t["id"] for t in s["pending"]] == ["q2", "q1"]
    assert [t["id"] for t in s["done_today"]] == ["d1"]
    panes = {p["name"]: p for p in s["panes"]}
    assert panes["mml-coder4"]["task"] == "run1" and panes["mml-coder4"]["status"] == "working"
    assert panes["mml-reviewer"]["task"] is None and panes["mml-coder6"]["status"] == "absent"
    assert panes["someone-else"]["in_config"] is False and panes["someone-else"]["screen"] == []
    assert s["swarm"]["ok_today"] == 2 and s["swarm"]["reject_today"] == 1
    assert s["farm"]["ok"] and s["runner"]["value"]["busy"] is False
    json.dumps(s)


def test_screen_is_ansi_stripped_cut_and_limited(env):
    env.state.panes.refresh()
    scr = {p["name"]: p for p in env.state.snapshot()["panes"]}["mml-coder4"]["screen"]
    assert len(scr) == 6 and scr[-1] == "line 19" and all("\x1b" not in l and "\x07" not in l for l in scr)
    assert qw.strip_screen("\x1b[31mred\x1b[0m\nx\x00y\n\n" + "z" * 300)[-1] == "z" * 110
    assert qw.strip_screen("\x1b[31mred\x1b[0m\n\n")[0] == "red"


def test_a_failing_herdr_is_a_status_not_a_crash(env):
    env.herdr.fail = True
    env.state.panes.refresh()
    s = env.state.snapshot()
    assert "herdr agent list failed" in s["panes_error"] and all(p["status"] == "absent" for p in s["panes"] if p["in_config"])
    env.herdr.fail = False
    env.state.panes.refresh()
    assert env.state.snapshot()["panes_error"] is None


def test_no_database_yet(env):
    env.state.db_path = env.tmp / "none.db"
    s = env.state.snapshot()
    assert s["queue"]["present"] is False and s["working"] == [] and len(s["panes"]) == 3


def test_queue_is_opened_read_only(env):
    env.add("a")
    db = env.state.connect()
    import sqlite3
    with pytest.raises(sqlite3.OperationalError):
        db.execute("UPDATE tasks SET priority=9")
    db.close()


def test_swarm_summary(env, tmp_path):
    assert qw.swarm_summary(tmp_path / "missing")["present"] is False
    s = qw.swarm_summary(env.swarm)
    assert s["running"] is True and s["ok_today"] == 2
    env.swarm.write_text("10:00:00 daemon start\n10:01:00 OK a x\n11:00:00 daemon stop\n")
    assert qw.swarm_summary(env.swarm)["running"] is False
    env.swarm.write_text("23:00:00 OK old x\n23:30:00 OK old2 x\n00:10:00 daemon start\n00:20:00 OK new x\n")  # the clock wrapped: yesterday's lines are not today's
    assert qw.swarm_summary(env.swarm)["ok_today"] == 1
    old = time.time() - 6 * 3600
    os.utime(env.swarm, (old, old))
    assert qw.swarm_summary(env.swarm)["running"] is False  # no news for hours


def test_cached_keeps_the_old_value_on_error():
    n = {"i": 0}

    def fn():
        n["i"] += 1
        if n["i"] == 2:
            raise RuntimeError("down")
        return n["i"]

    c = qw.Cached(fn, 60)
    c.refresh()
    c.refresh()
    v, err, age = c.get()
    assert v == 1 and "down" in err and age is not None
    c.refresh()
    assert c.get()[:2] == (3, None)


# ---------------------------------------------------------------------------------------------- the server

@pytest.fixture
def server(env):
    env.add("a")
    env.state.panes.refresh()
    httpd = qw.Server(("127.0.0.1", 0), qw.make_handler(env.state, TOKEN))
    th = threading.Thread(target=httpd.serve_forever, daemon=True)
    th.start()
    env.port = httpd.server_address[1]

    def req(method, path, headers=None):
        c = http.client.HTTPConnection("127.0.0.1", env.port, timeout=10)
        c.request(method, path, headers=headers or {})
        r = c.getresponse()
        body = r.read().decode()
        out = (r.status, dict(r.getheaders()), body)
        c.close()
        return out

    env.req = req
    yield env
    httpd.shutdown()
    httpd.server_close()


def test_token_is_required_everywhere(server):
    for path in ("/", "/api/state", "/anything", "/?t=wrong", "/?t="):
        st, _, body = server.req("GET", path)
        assert st == 403 and "forbidden" in body and "Convert" not in body
    assert server.req("GET", "/api/state", {"Cookie": "mmlq=nope"})[0] == 403
    assert server.req("GET", "/api/state", {"Cookie": f"mmlq={TOKEN[:-1]}"})[0] == 403
    assert server.req("GET", f"/api/state?t={TOKEN}x")[0] == 403


def test_token_then_cookie(server):
    st, hd, _ = server.req("GET", f"/?t={TOKEN}")
    assert st == 302 and hd["Location"] == "/"
    cookie = hd["Set-Cookie"]
    assert "HttpOnly" in cookie and "SameSite=Strict" in cookie and cookie.startswith(f"mmlq={TOKEN}")
    st, hd, body = server.req("GET", "/", {"Cookie": "mmlq=" + TOKEN})
    assert st == 200 and "text/html" in hd["Content-Type"] and "MML queue" in body and "Cache-Control" in hd and "no-store" in hd["Cache-Control"]
    st, hd, body = server.req("GET", "/api/state", {"Cookie": "other=1; mmlq=" + TOKEN})
    data = json.loads(body)
    assert st == 200 and data["pending"][0]["id"] == "a" and TOKEN not in body
    assert server.req("GET", "/nothing", {"Cookie": "mmlq=" + TOKEN})[0] == 404


def test_only_get_is_served(server):
    for m in ("POST", "PUT", "DELETE", "PATCH"):
        assert server.req(m, f"/api/state?t={TOKEN}", {"Cookie": "mmlq=" + TOKEN})[0] == 405
    st, hd, _ = server.req("POST", "/", {"Cookie": "mmlq=" + TOKEN})
    assert st == 405 and hd["Allow"] == "GET"
    assert [t["state"] for t in json.loads(server.req("GET", "/api/state", {"Cookie": "mmlq=" + TOKEN})[2])["pending"]] == ["queued"]


def test_the_log_line_has_no_query_string(server, capsys):
    server.req("GET", f"/?t={TOKEN}")
    err = capsys.readouterr().err
    assert TOKEN not in err and "GET /" in err


# ---------------------------------------------------------------------------------------------- bind and token file

@pytest.mark.parametrize("addr,i_know,ok", [
    ("100.95.120.112", False, True), ("127.0.0.1", False, True), ("100.64.0.1", False, True), ("100.127.255.254", False, True),
    ("0.0.0.0", False, False), ("::", False, False), ("192.168.0.20", False, False), ("10.0.0.5", False, False), ("100.128.0.1", False, False),
    ("example.com", False, False), ("0.0.0.0", True, True), ("192.168.0.20", True, True),
])
def test_bind_rules(addr, i_know, ok):
    if ok:
        assert qw.check_bind(addr, i_know)
    else:
        with pytest.raises(qw.SetupError):
            qw.check_bind(addr, i_know)


def test_token_file_is_made_0600_and_loose_or_short_ones_are_refused(tmp_path):
    p = tmp_path / "sub" / "tok"
    t = qw.load_token(p)
    assert len(t) >= 40 and stat.S_IMODE(p.stat().st_mode) == 0o600 and qw.load_token(p) == t
    p.chmod(0o644)
    with pytest.raises(qw.SetupError, match="readable by others"):
        qw.load_token(p)
    p.chmod(0o600)
    p.write_text("short\n")
    with pytest.raises(qw.SetupError, match="not a usable token"):
        qw.load_token(p)
    with pytest.raises(qw.SetupError, match="no token file"):
        qw.load_token(tmp_path / "nope", create=False)


def test_cli_refuses_lan_bind_and_prints_the_url(tmp_path, capsys):
    tok = tmp_path / "tok"
    assert qw.main(["--bind", "0.0.0.0", "--token-file", str(tok), "--print-url"]) == 2
    assert "every interface" in capsys.readouterr().err
    assert qw.main(["--bind", "192.168.1.9", "--token-file", str(tok), "--print-url"]) == 2
    capsys.readouterr()
    assert qw.main(["--bind", "100.100.1.2", "--port", "9999", "--token-file", str(tok), "--print-url"]) == 0
    out = capsys.readouterr().out.strip()
    assert out == f"http://100.100.1.2:9999/?t={tok.read_text().strip()}"
    assert qw.main(["--print-unit"]) == 0
    assert "ExecStart=" in capsys.readouterr().out


def test_port_in_use_is_a_setup_error(tmp_path, capsys):
    import socket
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    s.listen(1)
    try:
        rc = qw.main(["--bind", "127.0.0.1", "--port", str(s.getsockname()[1]), "--token-file", str(tmp_path / "tok"), "--db", str(tmp_path / "q.db")])
    finally:
        s.close()
    assert rc == 2 and "cannot listen" in capsys.readouterr().err
