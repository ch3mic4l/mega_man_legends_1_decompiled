"""MML1's side of Servbot (the standalone queue tool in ~/servbot, or $SERVBOT_SRC): config/servbot.yaml loads and names only worker panes, the
templates render, the runner check command (tools/servbot_ci_remote_check.sh) reads exit files and the PASS line, and tools/servbot_status.py
summarises the swarm log. The config tests are skipped when Servbot's source is not there; no network, no herdr, no game data."""
import os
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


@pytest.fixture(scope="module")
def sb():
    if not (SERVBOT_SRC / "servbot" / "core.py").is_file():
        pytest.skip(f"no Servbot source at {SERVBOT_SRC} (set SERVBOT_SRC)")
    sys.path.insert(0, str(SERVBOT_SRC))
    from servbot import core, dispatch
    return core, dispatch


def test_the_config_loads_and_names_only_workers(sb):
    core, dispatch = sb
    cfg = core.load_config("mml", ROOT / "config" / "servbot.yaml")
    assert cfg["root"] == ROOT and cfg["worker_env"] == ["MML_ROLE"] and cfg["docs"] == str(ROOT / "docs/team.md")
    panes = dispatch.load_panes(cfg)
    assert {"mml-coder4", "mml-coder6", "mml-reviewer6"} <= set(panes)
    assert not any("orchestrator" in n for n in panes)
    assert {c["tier"] for c in panes.values()} <= set(core.TIERS)
    assert cfg["templates"].is_dir() and cfg["jobs"]["runner"]["check"][0] == "tools/servbot_ci_remote_check.sh"
    assert (ROOT / cfg["jobs"]["runner"]["launch"][0]).is_file() and (ROOT / cfg["jobs"]["runner"]["check"][0]).is_file()
    for sec in {s for c in panes.values() for s in c["sections"]}:
        assert f"## {sec}" in (ROOT / "docs/team.md").read_text() or f"### {sec}" in (ROOT / "docs/team.md").read_text(), sec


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
    (0, "ci_remote: 0123abcd on h: exit 0\n", 1, "no 'ci_local"),
    (0, "ci_local: 0123abcd: FAIL (make check)\n", 1, "no 'ci_local"),
    (1, "ci_local: 0123abcd: FAIL (make check)\n", 1, "a check failed"),
    (2, "", 1, "busy"),
    (3, "", 1, "no verdict"),
    (9, "", 1, "a check failed"),
])
def test_runner_check_needs_the_pass_line(tmp_path, rc, out, verdict, word):
    code, line = run_check(tmp_path, rc, out)
    assert code == verdict and word in line and "build/ci_remote/" in line


def test_runner_check_is_still_running_without_an_exit_file_or_with_a_garbled_one(tmp_path):
    assert run_check(tmp_path)[0] == 2
    ef = tmp_path / "exit"
    ef.write_text("garbage")
    p = subprocess.run([str(CHECK), "HEAD", str(ef), str(tmp_path / "out.log")], capture_output=True, text=True, cwd=ROOT)
    assert p.returncode == 2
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
    old = time.time() - 6 * 3600
    os.utime(log, (old, old))
    assert st.swarm_summary(log)["running"] is False  # no news for hours


def test_status_script_usage_error():
    assert st.main(["servbot_status.py"]) == 1 and st.main(["servbot_status.py", "ghost"]) == 1
