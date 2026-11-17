"""tools/orch/wakeloop.py: the loop the systemd user units run (task m7-loopfix1), against a fake herdr and fake watcher commands."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]

FAKE_HERDR = r"""#!/bin/bash
# fake herdr: `agent get PANE` prints the next status from $FH_STATES (one per call, the last one repeats), counter 7;
# `agent prompt PANE TEXT` appends TEXT to $FH_PROMPTS and makes the next `get` say working with a new counter.
st=$FH_DIR/state; n=$(cat $FH_DIR/n 2>/dev/null || echo 0)
case "$1 $2" in
  "agent get")
    if [ -e $FH_DIR/prompted ]; then s=working; seq=99; else
      s=$(echo "$FH_STATES" | tr ',' '\n' | sed -n "$((n+1))p"); [ -n "$s" ] || s=$(echo "$FH_STATES" | tr ',' '\n' | tail -n 1); seq=7
      echo $((n+1)) > $FH_DIR/n; fi
    echo "{\"result\":{\"agent\":{\"name\":\"$3\",\"agent_status\":\"$s\",\"state_change_seq\":$seq}}}";;
  "agent prompt") echo "$4" >> $FH_PROMPTS; [ "$FH_NO_TURN" = 1 ] || touch $FH_DIR/prompted;;
  *) exit 2;;
esac
"""


@pytest.fixture
def env(tmp_path):
    root = tmp_path / "repo"
    root.mkdir()
    herdr = tmp_path / "herdr"
    herdr.write_text(FAKE_HERDR)
    herdr.chmod(0o755)

    def cmd(script):
        p = tmp_path / "cmd.sh"
        p.write_text("#!/bin/bash\n" + script)
        p.chmod(0o755)
        return str(p)

    return {"root": root, "cmd": cmd, "tmp": tmp_path}


def run_copy(env, *args, **kw):
    """wakeloop's ROOT is two levels above it: a copy in the temp repo writes there."""
    t = env["root"] / "tools/orch"
    t.mkdir(parents=True, exist_ok=True)
    (t / "wakeloop.py").write_text((ROOT / "tools/orch/wakeloop.py").read_text())
    r = subprocess.run([sys.executable, str(env["root"] / "tools/orch/wakeloop.py"), "--poll", "0", "--pause", "0", "--busy-wait", "0",
                        "--took", "1", *args], cwd=env["root"], capture_output=True, text=True, timeout=60,
                       env={**os.environ, "WAKELOOP_HERDR": str(env["tmp"] / "herdr"), "FH_DIR": str(env["tmp"]),
                            "FH_PROMPTS": str(env["tmp"] / "prompts"), "FH_STATES": "idle", **kw})
    p = env["tmp"] / "prompts"
    return r, (p.read_text().splitlines() if p.exists() else [])


def test_an_event_writes_the_latest_file_and_prompts_the_idle_pane(env):
    c = env["cmd"]('echo "FINISHED 12:00"; echo "  mml-m7-x-r1 (done, lane4)"; exit 0\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "mml-orchestrator", "--runs", "1", "--", c)
    assert r.returncode == 0
    assert (env["root"] / ".team/orch/wake-latest.md").read_text() == "FINISHED 12:00\n  mml-m7-x-r1 (done, lane4)\n"
    assert prompts == ["wakeloop wake: FINISHED 12:00 (full text: .team/orch/wake-latest.md)"]
    assert "event: FINISHED 12:00" in r.stdout and "woke mml-orchestrator (prompt 1)" in r.stdout


def test_a_busy_pane_is_waited_for_and_never_prompted_mid_turn(env):
    c = env["cmd"]('echo "JOB FINISHED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c, FH_STATES="working,working,blocked,idle")
    assert prompts == ["wakeloop wake: JOB FINISHED 12:00 (full text: .team/orch/wake-latest.md)"]
    assert int((env["tmp"] / "n").read_text()) == 4                 # three busy looks before the idle one


def test_a_pane_that_stays_busy_is_logged_undelivered_and_the_loop_goes_on(env):
    c = env["cmd"]('echo "TIMEOUT 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--wake-timeout", "0.5", "--runs", "2", "--", c, FH_STATES="working")
    assert prompts == [] and r.stdout.count("not idle within 0 s (last status working): wake undelivered") == 2
    assert (env["root"] / ".team/orch/wake-latest.md").read_text() == "TIMEOUT 12:00\n"


def test_a_prompt_that_starts_no_turn_is_sent_once_more(env):
    c = env["cmd"]('echo "STALLED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c, FH_NO_TURN="1")
    assert len(prompts) == 2 and "prompt 2 to p started no turn" in r.stdout


def test_no_pane_writes_the_file_only_and_nothing_or_a_lock_or_an_error_is_retried(env):
    c = env["cmd"]('n=$(cat count 2>/dev/null || echo 0); echo $((n+1)) > count\n'
                   'case $n in 0) exit 3;; 1) echo "orch_automerge: another one runs"; exit 4;; 2) echo boom >&2; exit 1;; '
                   '*) echo "AUTOMERGE merged lane4 abc (tip t1) as def"; exit 0;; esac\n')
    r, prompts = run_copy(env, "--name", "automerge", "--runs", "4", "--", c)
    assert prompts == [] and (env["root"] / "count").read_text().strip() == "4"
    assert (env["root"] / ".team/orch/automerge-latest.md").read_text() == "AUTOMERGE merged lane4 abc (tip t1) as def\n"
    out = r.stdout
    assert "exit 4 (another instance holds the lock); retry in 0 s" in out and "exit 1: boom; retry in 0 s" in out
    assert "event: AUTOMERGE merged lane4" in out


def test_the_units_run_the_loop_on_the_two_watchers():
    wake = (ROOT / "tools/orch/systemd/mml-orch-wake.service").read_text()
    am = (ROOT / "tools/orch/systemd/mml-orch-automerge.service").read_text()
    assert "wakeloop.py --name wake --pane mml-orchestrator -- /home/chris/MML1/.venv/bin/python tools/orch_wake.py" in wake
    assert "wakeloop.py --name automerge -- /home/chris/MML1/.venv/bin/python tools/orch_automerge.py" in am
    for u in (wake, am):
        assert "Restart=always" in u and "WantedBy=default.target" in u and "WorkingDirectory=/home/chris/MML1" in u
