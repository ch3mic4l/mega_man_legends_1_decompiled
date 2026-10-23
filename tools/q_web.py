#!/usr/bin/env python3
"""A read-only, phone-friendly web view of the work queue and the team's panes (Python stdlib only; nothing on the page changes anything).

Usage:
  .venv/bin/python tools/q_web.py --print-url        the URL for your phone, with the token (creates the token file on first use)
  .venv/bin/python tools/q_web.py                    serve (foreground); default bind: the tailscale0 IPv4, port 8787
  setsid nohup .venv/bin/python tools/q_web.py >/dev/null 2>&1 &            serve detached (no sudo)
  .venv/bin/python tools/q_web.py --print-unit       a `systemd --user` unit (save as ~/.config/systemd/user/mml-q-web.service, then
                                                     `systemctl --user daemon-reload && systemctl --user enable --now mml-q-web`)
Options: --db PATH  --config config/q_panes.yaml  --bind ADDR  --port N  --token-file PATH  --i-know  --herdr-session NAME

What it shows (one page, refreshed every 15 s from /api/state): Working now, Waiting on jobs, Pending (queued and ready), Done today, Panes (every pane of
the dispatcher's config and the other herdr agents: status, queue task, the last ~6 lines of the screen of the configured ones, ANSI stripped, held
in memory only and never logged), a Swarm line (daemon log) and a Farm / Runner line. Slow sources are read by background threads (panes every 10 s, the
farm and the runner every 60 s); a request only reads the caches. It reads the queue database read-only and runs nothing that changes state.
Access: binds only to the Tailscale address (100.64.0.0/10) or loopback; 0.0.0.0 and LAN addresses are refused unless --i-know. The tailnet is shared with
other people's machines, so every request needs the token: random, in a 0600 file (~/.config/mml-q/web-token), given once as /?t=TOKEN, then kept in a
HttpOnly SameSite=Strict cookie (compared in constant time); anything else is 403. No environment, key or token is ever shown.
Exit codes: 0 stopped, 2 usage or setup error (bind refused, no address, port in use).
"""
import argparse
import hmac
import http.server
import ipaddress
import json
import os
import re
import secrets
import socketserver
import sqlite3
import subprocess
import sys
import threading
import time
from datetime import datetime
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parent))
import q  # noqa: E402
import q_dispatch as qd  # noqa: E402
import session_cycle as sc  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
DEFAULT_PORT = 8787
TOKEN_FILE = Path.home() / ".config" / "mml-q" / "web-token"
COOKIE = "mmlq"
ANSI = re.compile(r"\x1b(\[[0-9;?:]*[ -/]*[@-~]|\][^\x07\x1b]*(\x07|\x1b\\)|[()][0-9A-B]|[@-Z\\-_])")
CONTROL = re.compile(r"[\x00-\x08\x0b-\x1f\x7f]")
SSH_OPTS = ["-o", "BatchMode=yes", "-o", "ConnectTimeout=10", "-o", "ServerAliveInterval=10", "-o", "ServerAliveCountMax=2"]
TAILNET = ipaddress.ip_network("100.64.0.0/10")


class SetupError(Exception):
    pass


# ---------------------------------------------------------------------------------------------- token and bind

def load_token(path, create=True):
    """The token of `path` (a 0600 file); made on first use. A file with looser permissions or a short token is refused."""
    path = Path(path)
    if not path.exists():
        if not create:
            raise SetupError(f"no token file {path}")
        path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
        fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, "w") as f:
            f.write(secrets.token_urlsafe(32) + "\n")
    if path.stat().st_mode & 0o077:
        raise SetupError(f"{path} is readable by others; chmod 600 it (or delete it to make a new token)")
    tok = path.read_text().strip()
    if len(tok) < 24 or not re.fullmatch(r"[A-Za-z0-9_-]+", tok):
        raise SetupError(f"{path}: not a usable token (24+ URL-safe characters)")
    return tok


def tailscale_ip():
    """The IPv4 of tailscale0, else `tailscale ip -4`; None when neither answers."""
    for cmd, rx in ((["ip", "-4", "-o", "addr", "show", "tailscale0"], r"inet (\d+\.\d+\.\d+\.\d+)"), (["tailscale", "ip", "-4"], r"^(\d+\.\d+\.\d+\.\d+)")):
        try:
            p = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
        except (OSError, subprocess.TimeoutExpired):
            continue
        m = re.search(rx, p.stdout, re.M) if p.returncode == 0 else None
        if m:
            return m.group(1)
    return None


def check_bind(addr, i_know):
    """Refuses what is not the tailnet or loopback (and always 0.0.0.0 / ::) unless --i-know."""
    try:
        ip = ipaddress.ip_address(addr)
    except ValueError:
        raise SetupError(f"--bind {addr!r}: not an IP address")
    if ip.is_unspecified:
        if not i_know:
            raise SetupError(f"--bind {addr} would listen on every interface (the LAN too); give the tailscale address, or --i-know")
    elif not (ip.is_loopback or (ip.version == 4 and ip in TAILNET)) and not i_know:
        raise SetupError(f"--bind {addr} is neither the tailnet (100.64.0.0/10) nor loopback; refused unless --i-know")
    return str(ip)


# ---------------------------------------------------------------------------------------------- sources

def strip_screen(text, n=6, width=110):
    """The last `n` non-empty lines of a screen, without ANSI or control characters, cut to `width`."""
    lines = [CONTROL.sub("", ANSI.sub("", l)).rstrip() for l in text.splitlines()]
    lines = [l for l in lines if l.strip()]
    return [l[:width] for l in lines[-n:]]


class Cached:
    """A value refreshed by `fn` every `ttl` seconds by a background thread (`refresh()` once by hand in tests); readers only see the last result.
    fn raises -> the error text is kept with the old value's age, never the exception to the page."""

    def __init__(self, fn, ttl):
        self.fn, self.ttl = fn, ttl
        self.value, self.error, self.at = None, None, None
        self.lock = threading.Lock()

    def refresh(self):
        try:
            v, err = self.fn(), None
        except Exception as e:  # noqa: BLE001 - a source failing is a status, not a crash
            v, err = None, f"{type(e).__name__}: {str(e)[:100]}"
        with self.lock:
            if err is None:
                self.value, self.error, self.at = v, None, time.time()
            else:
                self.error = err

    def start(self, stop):
        def loop():
            while not stop.is_set():
                self.refresh()
                stop.wait(self.ttl)
        threading.Thread(target=loop, daemon=True).start()

    def get(self):
        with self.lock:
            return self.value, self.error, (time.time() - self.at) if self.at else None


def ssh_text(ssh, target, command, timeout=40):
    p = subprocess.run([ssh] + SSH_OPTS + [target, command], capture_output=True, text=True, timeout=timeout, stdin=subprocess.DEVNULL)
    if p.returncode != 0:
        raise RuntimeError(f"ssh exit {p.returncode}")
    return p.stdout


def farm_source(ssh="ssh", host="chris@chris", cwd="/farm/home/chris/mml"):
    """The farm's active jobs (`farm ls --json` on the host; only listed, never changed)."""
    def fn():
        recs = json.loads(ssh_text(ssh, host, f"cd {cwd} && farm ls --json"))
        if not isinstance(recs, list):
            raise RuntimeError("unexpected farm answer")
        return [{"name": str(r.get("key") or r.get("id"))[:60], "state": str(r.get("state"))}
                for r in recs if isinstance(r, dict) and r.get("active")]
    return fn


def runner_source(ssh="ssh", python=sys.executable):
    """busy/free of the default runner host: a ci_local.sh process there (a read-only `ps`; the host's lock is never taken)."""
    def fn():
        p = subprocess.run([python, str(REPO / "tools/runner_hosts.py")], capture_output=True, text=True, timeout=20, cwd=REPO)
        if p.returncode != 0 or not p.stdout.strip():
            raise RuntimeError("no runner host configured")
        name, address, user = p.stdout.strip().split("\t")[:3]
        ps = ssh_text(ssh, f"{user}@{address}", "ps -eo args=")
        return {"host": name, "busy": any("ci_local.sh" in l for l in ps.splitlines())}
    return fn


def swarm_summary(log):
    """The swarm daemon's log: OKs and rejects since local midnight (the lines carry HH:MM:SS only: going backwards, the clock wrapping ends the day),
    whether the last start/stop line says running, and the last line."""
    log = Path(log)
    try:
        st = log.stat()
        lines = log.read_text(errors="replace").splitlines()
    except OSError:
        return {"present": False}
    ok = rej = 0
    running = None
    last = None
    prev = None
    today = datetime.fromtimestamp(st.st_mtime).date() == datetime.now().date()
    for l in reversed(lines):
        m = re.match(r"^(\d\d):(\d\d):(\d\d) (\S+)", l)
        if not m:
            continue
        t = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + int(m.group(3))
        if last is None:
            last = l[:120]
        if running is None and m.group(4) == "daemon":
            running = "daemon stop" not in l
        if prev is not None and t > prev:
            break  # the previous day
        prev = t
        if today:
            if m.group(4) == "OK":
                ok += 1
            elif m.group(4) == "REJECT":
                rej += 1
    fresh = (time.time() - st.st_mtime) < 3 * 3600
    return {"present": True, "running": bool(running) and fresh, "ok_today": ok, "reject_today": rej, "last": last}


class State:
    """Builds the JSON of /api/state from the queue database (read-only), the caches and the config."""

    def __init__(self, db_path, cfg, herdr, farm, runner, swarm_log):
        self.db_path, self.cfg, self.herdr = Path(db_path), cfg, herdr
        self.farm, self.runner, self.swarm_log = farm, runner, swarm_log
        self.panes = Cached(self.read_panes, 10)
        self.titles = {}
        self.screens = {}

    def start(self, stop):
        for c in (self.panes, self.farm, self.runner):
            c.start(stop)

    # --- panes (background)
    def read_panes(self):
        rc, js, raw = self.herdr.run("agent", "list")
        res = js.get("result") if rc == 0 and isinstance(js, dict) else None
        if not isinstance(res, dict) or not isinstance(res.get("agents"), list):
            raise RuntimeError(f"herdr agent list failed (exit {rc})")
        out = {}
        for rec in res["agents"]:
            try:
                a = sc.parse_agent(rec)
            except sc.Unusable:
                continue
            if not a["name"]:
                continue
            row = {"name": a["name"], "kind": a["agent"], "status": a["status"], "screen": []}
            if a["name"] in self.cfg["panes"]:
                rc2, _, raw2 = self.herdr.run("agent", "read", a["pane_id"], "--source", "visible", "--lines", "30")
                if rc2 == 0:
                    row["screen"] = strip_screen(raw2)
            out[a["name"]] = row
        return out

    # --- queue (per request, read-only)
    def connect(self):
        if not self.db_path.exists():
            return None
        db = sqlite3.connect(f"file:{self.db_path}?mode=ro", uri=True, timeout=10)
        db.row_factory = sqlite3.Row
        return db

    def title(self, task):
        p = task["brief"]
        if p not in self.titles:
            t = ""
            try:
                with open(p, errors="replace") as f:
                    for line in f:
                        if line.startswith("#"):
                            t = line.lstrip("# ").strip()[:120]
                            break
            except OSError:
                pass
            self.titles[p] = t or task["id"]
        return self.titles[p]

    def snapshot(self):
        now = time.time()
        midnight = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0).timestamp()
        st = {"generated": now, "working": [], "waiting": [], "pending": [], "done_today": [], "queue": {"present": False}}
        db = self.connect()
        panes, perr, page = self.panes.get()
        panes = panes or {}
        holds = {}
        if db is not None:
            st["queue"] = {"present": True, "counts": {r["state"]: r["n"] for r in db.execute("SELECT state, count(*) n FROM tasks GROUP BY state")}}
            for t in db.execute("SELECT * FROM tasks WHERE state='running' ORDER BY started"):
                holds[t["pane"]] = t["id"]
                st["working"].append({"id": t["id"], "tier": t["tier"], "kind": t["kind"], "pane": t["pane"], "lane": t["run_lane"], "title": self.title(t),
                                      "started": t["started"], "elapsed_s": int(now - (t["started"] or now))})
            for t in db.execute("SELECT * FROM tasks WHERE state='parked' ORDER BY priority DESC, seq"):
                jobs = [{"id": j["id"], "kind": j["kind"], "state": j["state"], "age_s": int(now - j["created"])}
                        for j in db.execute("SELECT * FROM jobs WHERE task=? ORDER BY created", (t["id"],))]
                st["waiting"].append({"id": t["id"], "tier": t["tier"], "title": self.title(t), "lane": t["lane"], "jobs": jobs})
            held = q.holders(db)
            for t in db.execute("SELECT * FROM tasks WHERE state IN ('ready','queued') ORDER BY (state='ready') DESC, priority DESC, seq"):
                st["pending"].append({"id": t["id"], "tier": t["tier"], "state": t["state"], "priority": t["priority"], "lane": t["lane"],
                                      "title": self.title(t), "blocked_by": q.blockers(db, t, held)[:3]})
            for t in db.execute("SELECT * FROM tasks WHERE state IN ('done','failed') AND finished>=? ORDER BY finished DESC LIMIT 40", (midnight,)):
                st["done_today"].append({"id": t["id"], "state": t["state"], "tier": t["tier"], "title": self.title(t), "note": (t["note"] or "")[:80],
                                         "finished": t["finished"]})
            db.close()
        rows = []
        for name, c in self.cfg["panes"].items():
            p = panes.get(name, {})
            rows.append({"name": name, "kind": c["kind"], "tier": c["tier"], "lane": c["lane"], "status": p.get("status") or "absent",
                         "task": holds.get(name), "screen": p.get("screen", []), "in_config": True})
        for name, p in sorted(panes.items()):
            if name not in self.cfg["panes"]:
                rows.append({"name": name, "kind": p["kind"], "tier": None, "lane": None, "status": p.get("status") or "unknown", "task": None, "screen": [],
                             "in_config": False})
        st["panes"] = rows
        st["panes_error"] = perr
        st["panes_age_s"] = None if page is None else int(page)
        st["swarm"] = swarm_summary(self.swarm_log)
        for key, src in (("farm", self.farm), ("runner", self.runner)):
            v, err, age = src.get()
            st[key] = {"ok": err is None and v is not None, "value": v, "error": err, "age_s": None if age is None else int(age)}
        return st


# ---------------------------------------------------------------------------------------------- http

PAGE = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>MML queue</title>
<style>
:root{--bg:#f6f7f9;--card:#fff;--fg:#1c2128;--mut:#667085;--line:#e3e6ea;--ok:#1a7f37;--warn:#9a6700;--bad:#cf222e;--acc:#0969da}
@media (prefers-color-scheme:dark){:root{--bg:#0d1117;--card:#161b22;--fg:#e6edf3;--mut:#8b949e;--line:#30363d;--ok:#3fb950;--warn:#d29922;--bad:#f85149;--acc:#58a6ff}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;padding:0 16px 32px}
h1{font-size:18px;margin:16px 0 4px}h2{font-size:13px;text-transform:uppercase;letter-spacing:.06em;color:var(--mut);margin:22px 0 6px}
.sub{color:var(--mut);font-size:12px}.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:10px 12px;margin:6px 0}
.row{display:flex;justify-content:space-between;gap:8px;align-items:baseline}.id{font-weight:600;word-break:break-all}.t{color:var(--mut);font-size:13px}
.tag{display:inline-block;font-size:11px;border:1px solid var(--line);border-radius:999px;padding:0 7px;margin-left:4px;color:var(--mut)}
.st-working,.st-ok,.st-done{color:var(--ok)}.st-failed,.st-blocked,.st-absent{color:var(--bad)}.st-idle,.st-unknown{color:var(--mut)}
pre{margin:6px 0 0;padding:6px 8px;background:var(--bg);border-radius:6px;overflow-x:auto;font:12px/1.35 ui-monospace,Menlo,Consolas,monospace;white-space:pre}
.empty{color:var(--mut);font-style:italic}#err{color:var(--bad)}
</style></head><body>
<h1>MML queue <span class="sub" id="gen"></span></h1><div id="err"></div><div id="app"></div>
<script>
const $=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!==undefined)e.textContent=x;return e};
const dur=s=>s==null?'-':s<90?s+'s':s<5400?Math.round(s/60)+'m':(s/3600).toFixed(1)+'h';
function sect(app,title,items,build){app.append($('h2','',title+' ('+items.length+')'));
 if(!items.length){app.append($('div','empty','none'));return}items.forEach(i=>app.append(build(i)))}
function card(id,tier,state,line2,extra){const c=$('div','card'),r=$('div','row');const a=$('span','id',id);if(tier)a.append($('span','tag',tier));
 r.append(a);if(state)r.append($('span','st-'+state,state));c.append(r);if(line2)c.append($('div','t',line2));if(extra)c.append(extra);return c}
function render(s){const app=$('div');
 sect(app,'Working now',s.working,t=>card(t.id,t.tier,'working',(t.title||'')+' · '+t.pane+(t.lane?' · '+t.lane:'')+' · '+dur(t.elapsed_s)));
 sect(app,'Waiting on jobs',s.waiting,t=>card(t.id,t.tier,'parked',t.title+(t.lane?' · '+t.lane:''),
   (()=>{const d=$('div','t');d.textContent=t.jobs.map(j=>j.kind+' '+j.id+' '+j.state+' '+dur(j.age_s)).join(' · ')||'no jobs';return d})()));
 sect(app,'Pending',s.pending,t=>card(t.id,t.tier,t.state,t.title+' · prio '+t.priority+(t.lane?' · '+t.lane:'')+(t.blocked_by.length?' · blocked: '+t.blocked_by.join('; '):'')));
 sect(app,'Done today',s.done_today,t=>card(t.id,t.tier,t.state,t.title+(t.note?' · '+t.note:'')));
 app.append($('h2','','Panes ('+s.panes.length+')'));
 s.panes.forEach(p=>{const ex=p.screen.length?$('pre','',p.screen.join('\n')):null;
  app.append(card(p.name,p.tier||p.kind,p.status,(p.task?'task '+p.task:'no queue task')+(p.lane?' · '+p.lane:'')+(p.in_config?'':' · not in dispatcher config'),ex))});
 if(s.panes_error)app.append($('div','t','pane source: '+s.panes_error));
 app.append($('h2','','Swarm, farm, runner'));const w=s.swarm;
 app.append(card('Swarm',null,w.present?(w.running?'ok':'idle'):'absent',w.present?'OK '+w.ok_today+' · rejected '+w.reject_today+' today'+(w.last?' · '+w.last:''):'no daemon log'));
 const f=s.farm;app.append(card('Farm',null,f.ok?'ok':'unknown',f.ok?(f.value.length+' active job(s)'+(f.value.length?': '+Object.entries(f.value.reduce((m,j)=>{const k=j.name.replace(/-s$/,'')+' '+j.state;m[k]=(m[k]||0)+1;return m},{})).slice(0,5).map(([k,n])=>k+(n>1?' ×'+n:'')).join(', '):'')):(f.error||'not read yet')));
 const r=s.runner;app.append(card('Runner',null,r.ok?(r.value.busy?'working':'ok'):'unknown',r.ok?r.value.host+(r.value.busy?' busy':' free'):(r.error||'not read yet')));
 const c=s.queue.counts||{};app.append($('div','sub','queue: '+(s.queue.present?Object.keys(c).map(k=>k+' '+c[k]).join(' · '):'no database yet')));
 document.getElementById('app').replaceChildren(app);document.getElementById('gen').textContent=new Date(s.generated*1000).toLocaleTimeString();document.getElementById('err').textContent=''}
async function tick(){try{const r=await fetch('/api/state',{credentials:'same-origin',cache:'no-store'});if(!r.ok)throw new Error('HTTP '+r.status);render(await r.json())}
 catch(e){document.getElementById('err').textContent='update failed: '+e.message}}
tick();setInterval(tick,15000);
</script></body></html>
"""


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def make_handler(state, token):
    class Handler(http.server.BaseHTTPRequestHandler):
        server_version = "mml-q-web"
        sys_version = ""

        def log_message(self, fmt, *args):  # never the query string (the token) and never a screen
            sys.stderr.write("%s %s\n" % (self.address_string(), self.requestline.split("?")[0]))

        def send(self, code, body, ctype="text/plain; charset=utf-8", headers=()):
            data = body.encode() if isinstance(body, str) else body
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Referrer-Policy", "no-referrer")
            self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'")
            for k, v in headers:
                self.send_header(k, v)
            self.end_headers()
            self.wfile.write(data)

        def authorised(self, presented):
            return presented is not None and hmac.compare_digest(presented.encode(), token.encode())

        def cookie(self):
            for part in self.headers.get("Cookie", "").split(";"):
                k, _, v = part.strip().partition("=")
                if k == COOKIE:
                    return v
            return None

        def do_GET(self):
            u = urlsplit(self.path)
            given = parse_qs(u.query).get("t", [None])[0]
            if given is not None and self.authorised(given):
                self.send(302, "", headers=[("Location", "/"), ("Set-Cookie", f"{COOKIE}={token}; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000")])
                return
            if not self.authorised(self.cookie()):
                self.send(403, "forbidden\n")
                return
            if u.path == "/":
                self.send(200, PAGE, "text/html; charset=utf-8")
            elif u.path == "/api/state":
                self.send(200, json.dumps(state.snapshot()), "application/json")
            else:
                self.send(404, "not found\n")

        def do_POST(self):  # read-only: nothing to post
            self.send(405, "read-only\n", headers=[("Allow", "GET")])

        do_PUT = do_DELETE = do_PATCH = do_POST

    return Handler


UNIT = """[Unit]
Description=MML work queue web view (read-only)

[Service]
WorkingDirectory={repo}
ExecStart={python} {repo}/tools/q_web.py
Restart=on-failure

[Install]
WantedBy=default.target
"""


def main(argv=None):
    ap = argparse.ArgumentParser(description="Read-only web view of the work queue (see the module docstring).")
    ap.add_argument("--db")
    ap.add_argument("--config", default=str(REPO / "config/q_panes.yaml"))
    ap.add_argument("--bind")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT)
    ap.add_argument("--token-file", default=str(TOKEN_FILE))
    ap.add_argument("--i-know", action="store_true", help="allow a bind address outside the tailnet / loopback")
    ap.add_argument("--herdr-session")
    ap.add_argument("--print-url", action="store_true")
    ap.add_argument("--print-unit", action="store_true")
    a = ap.parse_args(argv)
    try:
        if a.print_unit:
            print(UNIT.format(repo=REPO, python=REPO / ".venv/bin/python"), end="")
            return 0
        token = load_token(a.token_file)
        addr = a.bind or tailscale_ip()
        if not addr:
            raise SetupError("no tailscale0 address found; give --bind ADDR")
        addr = check_bind(addr, a.i_know)
        if a.print_url:
            print(f"http://{addr}:{a.port}/?t={token}")
            return 0
        cfg = qd.load_config(a.config)
        db = Path(a.db) if a.db else q.default_db()
        state = State(db, cfg, sc.Herdr(a.herdr_session), Cached(farm_source(), 60), Cached(runner_source(), 60),
                      q.main_checkout() / ".team" / "swarm" / "daemon.log")
        try:
            httpd = Server((addr, a.port), make_handler(state, token))
        except OSError as e:
            raise SetupError(f"cannot listen on {addr}:{a.port}: {e}")
    except (SetupError, qd.SetupError) as e:
        print(f"q_web: {e}", file=sys.stderr)
        return 2
    stop = threading.Event()
    state.start(stop)
    print(f"q_web: serving on http://{addr}:{a.port}/ (read-only; `--print-url` shows the phone URL with the token)", file=sys.stderr, flush=True)
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        httpd.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
