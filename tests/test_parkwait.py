"""Tests for tools/mjs/parkwait.py (first-failure MJS waiter for parked tasks).

Uses a stand-in `mjs` executable on PATH so tests run through the real CLI entry
(`python3 tools/mjs/parkwait.py MJS_ID...`) with recorded MJS job records and log
lines from motionvec20a's play3 (261225-104850-97255f) and boss3 (261225-104853-371fd0).
"""

import json
import os
import stat
import subprocess
import sys
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
PARKWAIT = REPO / "tools" / "mjs" / "parkwait.py"

sys.path.insert(0, str(REPO / "tools" / "mjs"))
import parkwait  # noqa: E402

# Recorded from `mjs status 261225-104850-97255f --json` (motionvec20a play3, 2026-12-25).
PLAY3_ID = "261225-104850-97255f"
PLAY3_FAILED = {
    "id": PLAY3_ID,
    "group": None,
    "name": "mml-motionvec20a-play3",
    "cancel_requested": False,
    "state": "failed",
    "active": False,
    "node": "farm",
    "ran_on": "newfarm",
    "key": "mml-motionvec20a-play3-d18678ccdef817da25da8656690601f910f75622",
    "exit": 1,
    "reason": "exit code 1 on newfarm; a --portable job's own result: not run again at home",
    "cmd": "./game/entry.sh d18678ccdef817da25da8656690601f910f75622 bash -ec 'velocity_play.sh death shop'",
    "argv": ["./game/entry.sh", "d18678ccdef817da25da8656690601f910f75622", "bash", "-ec", "velocity_play.sh death shop"],
    "cwd": "/home/chris/.cache/mml-tmp/motionvec/wt",
    "cpus": 8,
    "mem": "16G",
    "mem_mb": 16384,
    "gpu": False,
    "timeout": 10800.0,
    "time_s": 10800.0,
    "priority": 40,
    "submitted": 1798224530.761743,
    "started": 1798224609.7961185,
    "ended": 1798226569.0093622,  # 2026-12-25 11:22:49
}

# Recorded from `mjs status 261225-104853-371fd0 --json` (motionvec20a boss3, 2026-12-25).
BOSS3_ID = "261225-104853-371fd0"
BOSS3_DONE = {
    "id": BOSS3_ID,
    "group": None,
    "name": "mml-motionvec20a-boss3",
    "cancel_requested": False,
    "state": "done",
    "active": False,
    "node": "farm",
    "ran_on": "newfarm",
    "key": "mml-motionvec20a-boss3-d18678ccdef817da25da8656690601f910f75622",
    "exit": 0,
    "reason": None,
    "cmd": "./game/entry.sh d18678ccdef817da25da8656690601f910f75622 bash -ec 'velocity_play.sh boss matrix'",
    "argv": ["./game/entry.sh", "d18678ccdef817da25da8656690601f910f75622", "bash", "-ec", "velocity_play.sh boss matrix"],
    "cwd": "/home/chris/.cache/mml-tmp/motionvec/wt",
    "cpus": 8,
    "mem": "16G",
    "mem_mb": 16384,
    "gpu": False,
    "timeout": 14400.0,
    "time_s": 14400.0,
    "priority": 40,
    "submitted": 1798224533.36439,
    "started": 1798224609.8005497,
    "ended": 1798232588.802299,  # 2026-12-25 13:03:08
}

# Recorded tail of `mjs logs 261225-104850-97255f` (20 lines; parkwait prints last 15).
PLAY3_LOG_LINES = [
    "line-01-setup",
    "line-02-setup",
    "line-03-setup",
    "line-04-setup",
    "line-05-setup",
    '  File "/var/tmp/mml-entry.X1YQtX/repo/tools/pc/velocity_play.py", line 253, in main',
    '    play(label, configs, first and "card" not in args)',
    "    ~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
    '  File "/var/tmp/mml-entry.X1YQtX/repo/tools/pc/velocity_play.py", line 157, in play',
    "    ms, presses, opts = setup(label)",
    "                        ~~~~~^^^^^^^",
    '  File "/var/tmp/mml-entry.X1YQtX/repo/tools/pc/velocity_play.py", line 138, in setup',
    "    path, _, _ = frame_card.ensure(card, spec, TIP, A.cue)",
    "                 ~~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^",
    '  File "/var/tmp/mml-entry.X1YQtX/repo/tools/pc/frame_card.py", line 220, in ensure',
    '    return ensure_release(spec["release_card"], program, cue, Path(root), timeout, spec.get("save_at"))',
    '  File "/var/tmp/mml-entry.X1YQtX/repo/tools/pc/frame_card.py", line 168, in replay_release',
    '    raise CardError(f"release card {name}: {result[\'detail\']} (log {saved_log})")',
    "frame_card.CardError: release card card-attack: replay timed out",
    "mjs-entry: exit=1 wall=1907s rev=d18678ccdef817da25da8656690601f910f75622",
]


def _job(base, **overrides):
    rec = dict(base)
    rec.update(overrides)
    return rec


FAKE_MJS_SCRIPT = """#!{python}
import json
import os
import sys
from pathlib import Path

state_file = Path(os.environ["FAKE_MJS_STATE"])
log_file = Path(os.environ["FAKE_MJS_CALLS"])

data = json.loads(state_file.read_text())
argv = sys.argv[1:]

with log_file.open("a") as f:
    f.write(json.dumps(argv) + "\\n")

def save():
    state_file.write_text(json.dumps(data))

cmd = argv[0] if argv else ""

if cmd == "ls":
    idx = data.get("ls_idx", 0)
    steps = data["ls_steps"]
    step = steps[min(idx, len(steps) - 1)]
    data["ls_idx"] = idx + 1
    save()
    if "stdout" in step:
        sys.stdout.write(step["stdout"])
    elif "records" in step:
        sys.stdout.write(json.dumps(step["records"]))
    if step.get("stderr"):
        sys.stderr.write(step["stderr"])
    sys.exit(step.get("rc", 0))

if cmd == "wait":
    idx = data.get("wait_idx", 0)
    steps = data.get("wait_steps", [{{"rc": 124, "stdout": json.dumps({{"timeout": True}})}}])
    step = steps[min(idx, len(steps) - 1)]
    data["wait_idx"] = idx + 1
    save()
    if "stdout" in step:
        sys.stdout.write(step["stdout"])
    elif "doc" in step:
        sys.stdout.write(json.dumps(step["doc"]))
    if step.get("stderr"):
        sys.stderr.write(step["stderr"])
    sys.exit(step.get("rc", 124))

if cmd == "logs":
    jid = argv[1] if len(argv) > 1 else ""
    spec = data.get("logs", {{}}).get(jid, {{"rc": 0, "stdout": ""}})
    if spec.get("stdout"):
        sys.stdout.write(spec["stdout"])
    if spec.get("stderr"):
        sys.stderr.write(spec["stderr"])
    sys.exit(spec.get("rc", 0))

sys.stderr.write(f"unexpected mjs subcommand: {{argv!r}}\\n")
sys.exit(99)
"""


def make_fake_mjs(tmp_path, scenario):
    """Create a stand-in `mjs` executable on a temp PATH dir and return (env, calls_file)."""
    bindir = tmp_path / "bin"
    bindir.mkdir(parents=True, exist_ok=True)
    mjs_path = bindir / "mjs"
    mjs_path.write_text(FAKE_MJS_SCRIPT.format(python=sys.executable))
    mjs_path.chmod(mjs_path.stat().st_mode | stat.S_IXUSR)

    state_file = tmp_path / "state.json"
    calls_file = tmp_path / "calls.jsonl"
    state_file.write_text(json.dumps(scenario))
    calls_file.write_text("")

    env = dict(os.environ)
    env["PATH"] = f"{bindir}{os.pathsep}{env.get('PATH', '')}"
    env["FAKE_MJS_STATE"] = str(state_file)
    env["FAKE_MJS_CALLS"] = str(calls_file)
    return env, calls_file


def run_parkwait(env, args):
    """Invoke tools/mjs/parkwait.py through the real CLI entry point."""
    return subprocess.run(
        [sys.executable, str(PARKWAIT), *args],
        env=env,
        capture_output=True,
        text=True,
        timeout=30,
    )


def read_calls(calls_file):
    return [json.loads(line) for line in calls_file.read_text().splitlines() if line.strip()]


# ---------------------------------------------------------------------------
# 1. Core brief scenarios (recorded motionvec20a fixtures, real CLI entry)
# ---------------------------------------------------------------------------


def test_motionvec_replay_wakes_at_1122_not_1302(tmp_path):
    """Replay motionvec20a (play3 + boss3): wakes at 11:22 when play3 fails, not 13:02."""
    # Timeline from 10:50 to 13:04 in 60s ticks:
    # t=1798224600 (10:50:00) .. 1798226569 (11:22:49): play3 running, boss3 running (33 ticks)
    # tick 33 (11:23:00): play3 failed (exit 1), boss3 still running until tick 133 (13:03:08)
    start_t = 1798224600.0
    ls_steps = []
    for tick in range(136):
        sim_t = start_t + tick * 60.0
        p3 = _job(PLAY3_FAILED) if sim_t >= PLAY3_FAILED["ended"] else _job(
            PLAY3_FAILED, state="running", active=True, exit=None, reason=None, ended=None
        )
        b3 = _job(BOSS3_DONE) if sim_t >= BOSS3_DONE["ended"] else _job(
            BOSS3_DONE, state="running", active=True, exit=None, reason=None, ended=None
        )
        ls_steps.append({"records": [p3, b3]})

    scenario = {
        "ls_steps": ls_steps,
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
        "logs": {PLAY3_ID: {"rc": 0, "stdout": "\n".join(PLAY3_LOG_LINES) + "\n"}},
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "0.005", "--retry-secs", "0.005", PLAY3_ID, BOSS3_ID])
    assert res.returncode == 1
    out = res.stdout

    # Names failed job, exit status, reason, last 15 lines of log, and still-active boss3.
    assert PLAY3_ID in out
    assert "state=failed" in out
    assert "exit=1" in out
    assert "exit code 1 on newfarm" in out
    assert "frame_card.CardError: release card card-attack: replay timed out" in out
    assert "line-01-setup" not in out  # only last 15 lines, not earlier lines
    assert "still active (left running, not cancelled): 261225-104853-371fd0 (running)" in out

    calls = read_calls(calls_file)
    ls_calls = [c for c in calls if c[0] == "ls"]
    wait_calls = [c for c in calls if c[0] == "wait"]
    log_calls = [c for c in calls if c[0] == "logs"]

    # Woke at tick 33 (simulated 11:23, i.e., 34th ls call), far before boss3's tick 133 (13:03).
    assert len(ls_calls) == 34
    assert len(wait_calls) == 33
    assert log_calls == [["logs", PLAY3_ID]]
    # Never per-job status queries and never cancel.
    assert not any(c[0] in ("status", "show", "cancel") for c in calls)


def test_first_job_red_while_second_runs_immediate(tmp_path):
    """If one job is already failed when parkwait starts, it exits 1 immediately without waiting."""
    boss_running = _job(BOSS3_DONE, state="running", active=True, exit=None, reason=None, ended=None)
    scenario = {
        "ls_steps": [{"records": [PLAY3_FAILED, boss_running]}],
        "logs": {PLAY3_ID: {"rc": 0, "stdout": "\n".join(PLAY3_LOG_LINES) + "\n"}},
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "60", PLAY3_ID, BOSS3_ID])
    assert res.returncode == 1
    assert PLAY3_ID in res.stdout
    assert f"{BOSS3_ID} (running)" in res.stdout

    calls = read_calls(calls_file)
    assert [c[0] for c in calls] == ["ls", "logs"]


def test_all_green_waits_to_end(tmp_path):
    """Green set waits until the last job finishes with exit 0, then exits 0."""
    p3_run = _job(PLAY3_FAILED, state="running", active=True, exit=None, reason=None, ended=None)
    p3_done = _job(PLAY3_FAILED, state="done", active=False, exit=0, reason=None)
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, reason=None, ended=None)
    scenario = {
        "ls_steps": [
            {"records": [p3_run, b3_run]},
            {"records": [p3_done, b3_run]},  # play3 done, boss3 still running
            {"records": [p3_done, BOSS3_DONE]},
        ],
        "wait_steps": [
            {"rc": 124, "doc": {"timeout": True}},
            {"rc": 124, "doc": {"timeout": True}},
        ],
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "0.005", PLAY3_ID, BOSS3_ID])
    assert res.returncode == 0
    assert "DONE: all 2 job(s) done with exit 0" in res.stdout
    calls = read_calls(calls_file)
    assert len([c for c in calls if c[0] == "ls"]) == 3
    assert not any(c[0] == "logs" for c in calls)


def test_all_green_ends_via_mjs_wait_fast_path(tmp_path):
    """When all jobs finish during `mjs wait`, parkwait returns 0 immediately without another poll."""
    p3_run = _job(PLAY3_FAILED, state="running", active=True, exit=None, reason=None, ended=None)
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, reason=None, ended=None)
    scenario = {
        "ls_steps": [{"records": [p3_run, b3_run]}],
        "wait_steps": [{
            "rc": 0,
            "doc": {
                "timeout": False,
                "jobs": [
                    {"id": PLAY3_ID, "state": "done", "reason": None, "exit": 0},
                    {"id": BOSS3_ID, "state": "done", "reason": None, "exit": 0},
                ],
            },
        }],
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "60", PLAY3_ID, BOSS3_ID])
    assert res.returncode == 0
    assert "DONE: all 2 job(s) done with exit 0" in res.stdout
    assert [c[0] for c in read_calls(calls_file)] == ["ls", "wait"]


def test_unknown_job_id_fails_closed(tmp_path):
    """A job unknown to MJS fails closed immediately with exit 1 and a GAP line."""
    scenario = {
        "ls_steps": [{"records": [BOSS3_DONE]}],
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "60", "261225-999999-missing", BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: unknown job or group id(s): 261225-999999-missing" in res.stdout
    assert [c[0] for c in read_calls(calls_file)] == ["ls"]


def test_query_fails_twice_then_answers(tmp_path):
    """Two consecutive query failures (MJS restart) do not end the waiter; it logs and continues."""
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, reason=None, ended=None)
    scenario = {
        "ls_steps": [
            {"rc": 1, "stderr": "sqlite3.OperationalError: database is locked\n", "stdout": ""},
            {"rc": 0, "stdout": "{truncated json"},
            {"records": [b3_run]},
            {"records": [BOSS3_DONE]},
        ],
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "0.005", "--retry-secs", "0.005", BOSS3_ID])
    assert res.returncode == 0
    assert "query failed (1/10)" in res.stdout
    assert "query failed (2/10)" in res.stdout
    assert "continuing" in res.stdout
    assert "DONE: all 1 job(s) done with exit 0" in res.stdout


def test_farm_requeue_and_restart_not_a_failure(tmp_path):
    """A job taken back from the farm and restarted (running -> queued -> starting -> running -> done) is not a failure."""
    farm_run = _job(BOSS3_DONE, state="running", active=True, node="farm", exit=None, reason=None, ended=None)
    requeued = _job(BOSS3_DONE, state="queued", active=True, node=None, exit=None, reason="taken back from farm", ended=None)
    starting = _job(BOSS3_DONE, state="starting", active=True, node="house1", exit=None, reason=None, ended=None)
    house_run = _job(BOSS3_DONE, state="running", active=True, node="house1", exit=None, reason=None, ended=None)
    scenario = {
        "ls_steps": [
            {"records": [farm_run]},
            {"records": [requeued]},
            {"records": [starting]},
            {"records": [house_run]},
            {"records": [BOSS3_DONE]},
        ],
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    }
    env, calls_file = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "0.005", BOSS3_ID])
    assert res.returncode == 0
    assert "FAILED" not in res.stdout
    assert "DONE: all 1 job(s) done with exit 0" in res.stdout
    assert len([c for c in read_calls(calls_file) if c[0] == "ls"]) == 5


def test_map_group_wakes_on_first_failed_member(tmp_path):
    """Watching a map group ID wakes immediately when one member fails while another runs."""
    grp = "261225-110000-grp001"
    m1_fail = _job(PLAY3_FAILED, id="261225-110000-m00001", group=grp)
    m2_run = _job(BOSS3_DONE, id="261225-110000-m00002", group=grp, state="running", active=True, exit=None, ended=None)
    scenario = {
        "ls_steps": [{"records": [m1_fail, m2_run]}],
        "logs": {"261225-110000-m00001": {"rc": 0, "stdout": "member 1 failed\n"}},
    }
    env, _ = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "60", grp])
    assert res.returncode == 1
    assert "FAILED 261225-110000-m00001" in res.stdout
    assert "261225-110000-m00002 (running)" in res.stdout


# ---------------------------------------------------------------------------
# 2. Contract matrix tests: (a) Identity, (b) Fail closed, (c) Exit status,
#    (d) Oracle, (e) Foreign syntax, (f) Input states, plus rate-limit check
# ---------------------------------------------------------------------------


def test_identity_exact_id_and_group_selection(tmp_path):
    """Contract (a): selection uses exact full id or group match; prefix/unrelated failing jobs never wake."""
    unrelated_fail = _job(PLAY3_FAILED, id=BOSS3_ID + "x")  # prefix collision
    other_group_fail = _job(PLAY3_FAILED, id="261225-110000-other1", group=BOSS3_ID + "-grp")
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, ended=None)
    scenario = {
        "ls_steps": [
            {"records": [unrelated_fail, other_group_fail, b3_run]},
            {"records": [unrelated_fail, other_group_fail, BOSS3_DONE]},
        ],
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    }
    env, _ = make_fake_mjs(tmp_path, scenario)

    res = run_parkwait(env, ["--interval", "0.005", BOSS3_ID])
    assert res.returncode == 0
    assert "FAILED" not in res.stdout


def test_fail_closed_states_and_errors(tmp_path):
    """Contract (b): unknown state, done+nonzero exit, duplicate id, max fails, deadline, bad wait exit."""
    # Unknown state
    env, _ = make_fake_mjs(tmp_path / "unk_state", {
        "ls_steps": [{"records": [_job(BOSS3_DONE, state="paused")]}],
    })
    res = run_parkwait(env, [BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: unknown MJS job state(s)" in res.stdout

    # state=done with exit=1
    env, _ = make_fake_mjs(tmp_path / "done_nz", {
        "ls_steps": [{"records": [_job(BOSS3_DONE, state="done", exit=1)]}],
        "logs": {BOSS3_ID: {"rc": 0, "stdout": "bad exit\n"}},
    })
    res = run_parkwait(env, [BOSS3_ID])
    assert res.returncode == 1
    assert f"FAILED {BOSS3_ID} state=done exit=1" in res.stdout

    # Duplicate job ID in ls output
    env, _ = make_fake_mjs(tmp_path / "dup_id", {
        "ls_steps": [{"records": [BOSS3_DONE, BOSS3_DONE]}],
    })
    res = run_parkwait(env, [BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: duplicate job id" in res.stdout

    # Exceeding --max-fails consecutive query errors
    env, _ = make_fake_mjs(tmp_path / "max_fails", {
        "ls_steps": [{"rc": 1, "stderr": "daemon down\n"}],
    })
    res = run_parkwait(env, ["--interval", "0.005", "--retry-secs", "0.005", "--max-fails", "3", BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: mjs not working after 3 consecutive query failure(s)" in res.stdout

    # Overall deadline exceeded
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, ended=None)
    env, _ = make_fake_mjs(tmp_path / "deadline", {
        "ls_steps": [{"records": [b3_run]}],
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    })
    res = run_parkwait(env, ["--interval", "0.02", "--timeout", "0.00001", BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: deadline passed" in res.stdout

    # mjs wait exits 0 but omits a watched job
    p3_run = _job(PLAY3_FAILED, state="running", active=True, exit=None, ended=None)
    env, _ = make_fake_mjs(tmp_path / "wait0_missing", {
        "ls_steps": [{"records": [p3_run, b3_run]}],
        "wait_steps": [{"rc": 0, "doc": {"timeout": False, "jobs": [{"id": BOSS3_ID, "state": "done", "exit": 0, "reason": None}]}}],
    })
    res = run_parkwait(env, ["--interval", "0.01", PLAY3_ID, BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: mjs wait exited 0 without all watched jobs done" in res.stdout

    # mjs wait exits 1 without any failed job in JSON
    env, _ = make_fake_mjs(tmp_path / "wait1_nofail", {
        "ls_steps": [{"records": [b3_run]}],
        "wait_steps": [{"rc": 1, "doc": {"timeout": False, "jobs": [{"id": BOSS3_ID, "state": "done", "exit": 0, "reason": None}]}}],
    })
    res = run_parkwait(env, ["--interval", "0.01", BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: mjs wait exited 1 without a failed job in JSON" in res.stdout

    # mjs wait exits 2 (unknown id)
    env, _ = make_fake_mjs(tmp_path / "wait2_unk", {
        "ls_steps": [{"records": [b3_run]}],
        "wait_steps": [{"rc": 2, "stderr": "no job\n"}],
    })
    res = run_parkwait(env, ["--interval", "0.01", BOSS3_ID])
    assert res.returncode == 1
    assert "GAP: mjs wait exited 2" in res.stdout


def test_child_exit_status_checked_for_every_subprocess(tmp_path):
    """Contract (c): non-zero exit of every child (mjs ls, mjs wait, mjs logs) is collected and reported."""
    # Child 1: mjs ls exits non-zero
    env, _ = make_fake_mjs(tmp_path / "child_ls", {
        "ls_steps": [{"rc": 17, "stderr": "ls boom\n"}],
    })
    res = run_parkwait(env, ["--interval", "0.005", "--retry-secs", "0.005", "--max-fails", "1", BOSS3_ID])
    assert res.returncode == 1
    assert "mjs ls -a --json exited 17" in res.stdout

    # Child 2: mjs wait exits non-zero (3)
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, ended=None)
    env, _ = make_fake_mjs(tmp_path / "child_wait", {
        "ls_steps": [{"records": [b3_run]}],
        "wait_steps": [{"rc": 3, "stdout": "{}", "stderr": "wait boom\n"}],
    })
    res = run_parkwait(env, ["--interval", "0.005", "--retry-secs", "0.005", "--max-fails", "1", BOSS3_ID])
    assert res.returncode == 1
    assert "mjs wait exited 3" in res.stdout

    # Child 3: mjs logs exits non-zero
    env, _ = make_fake_mjs(tmp_path / "child_logs", {
        "ls_steps": [{"records": [PLAY3_FAILED]}],
        "logs": {PLAY3_ID: {"rc": 1, "stderr": "permission denied\n"}},
    })
    res = run_parkwait(env, [PLAY3_ID])
    assert res.returncode == 1
    assert f"GAP: mjs logs {PLAY3_ID} exited 1: permission denied" in res.stdout


def test_oracle_corrupted_state_and_log_changes_verdict(tmp_path):
    """Contract (d): mutating recorded fixture state or log changes verdict/output against the oracle."""
    # Baseline: BOSS3_DONE passes (0)
    env, _ = make_fake_mjs(tmp_path / "base", {"ls_steps": [{"records": [BOSS3_DONE]}]})
    assert run_parkwait(env, [BOSS3_ID]).returncode == 0

    # Planted fault: corrupt state to cancelled or lost -> must fail (1)
    for bad_state in ("failed", "cancelled", "lost"):
        env, _ = make_fake_mjs(tmp_path / f"corrupt_{bad_state}", {
            "ls_steps": [{"records": [_job(BOSS3_DONE, state=bad_state, exit=None, reason=f"planted {bad_state}")]}],
            "logs": {BOSS3_ID: {"rc": 0, "stdout": f"marker-{bad_state}\n"}},
        })
        res = run_parkwait(env, [BOSS3_ID])
        assert res.returncode == 1
        assert f"state={bad_state}" in res.stdout
        assert f"marker-{bad_state}" in res.stdout


def test_foreign_syntax_cli_ids_and_json(tmp_path):
    """Contract (e): accepted and refused CLI IDs and JSON shapes from mjs ls / mjs wait."""
    env, _ = make_fake_mjs(tmp_path / "cli", {"ls_steps": [{"records": [BOSS3_DONE]}]})

    # Refused CLI IDs -> exit 2
    for bad_id in ("ab", "bad id", "bad;id", "../etc"):
        res = run_parkwait(env, [bad_id])
        assert res.returncode == 2
        assert "invalid MJS id" in res.stderr
    # Leading dash: argparse rejects bare `-bad` (exit 2), and `-- -bad` hits ID_RE ("invalid MJS id")
    assert run_parkwait(env, ["-bad"]).returncode == 2
    res_dash = run_parkwait(env, ["--", "-bad"])
    assert res_dash.returncode == 2
    assert "invalid MJS id" in res_dash.stderr

    # Refused numeric options -> exit 2
    assert run_parkwait(env, ["--interval", "0", BOSS3_ID]).returncode == 2
    assert run_parkwait(env, ["--timeout", "-1", BOSS3_ID]).returncode == 2
    assert run_parkwait(env, ["--max-fails", "0", BOSS3_ID]).returncode == 2

    # Refused JSON shapes from mjs ls
    for name, bad_stdout in (
        ("not_list", json.dumps({"jobs": [BOSS3_DONE]})),
        ("non_dict_entry", json.dumps(["not-a-dict"])),
        ("missing_id", json.dumps([{"state": "done"}])),
        ("missing_state", json.dumps([{"id": BOSS3_ID}])),
        ("truncated", "[{\"id\": "),
    ):
        env_b, _ = make_fake_mjs(tmp_path / f"ls_{name}", {
            "ls_steps": [{"rc": 0, "stdout": bad_stdout}],
        })
        res = run_parkwait(env_b, ["--interval", "0.005", "--retry-secs", "0.005", "--max-fails", "1", BOSS3_ID])
        assert res.returncode == 1
        assert "GAP: mjs not working" in res.stdout

    # Refused JSON shapes from mjs wait
    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, ended=None)
    for name, wait_step in (
        ("wait_non_dict", {"rc": 0, "stdout": "[]"}),
        ("wait_124_false", {"rc": 124, "doc": {"timeout": False}}),
        ("wait_0_empty_jobs", {"rc": 0, "doc": {"timeout": False, "jobs": []}}),
    ):
        env_w, _ = make_fake_mjs(tmp_path / f"w_{name}", {
            "ls_steps": [{"records": [b3_run]}],
            "wait_steps": [wait_step],
        })
        res = run_parkwait(env_w, ["--interval", "0.005", "--retry-secs", "0.005", "--max-fails", "1", BOSS3_ID])
        assert res.returncode == 1
        assert "GAP: mjs not working" in res.stdout


def test_input_states_closed_set_and_ordering(tmp_path):
    """Contract (f): every state in KNOWN_STATES, unknown state, missing ID, and out-of-order records."""
    # Active states: queued, starting, running -> then done (exit 0)
    steps = [
        {"records": [_job(BOSS3_DONE, state=st, active=True, exit=None, ended=None)]}
        for st in ("queued", "starting", "running")
    ]
    steps.append({"records": [BOSS3_DONE]})
    env, _ = make_fake_mjs(tmp_path / "active_all", {
        "ls_steps": steps,
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    })
    assert run_parkwait(env, ["--interval", "0.005", BOSS3_ID]).returncode == 0

    # Terminal failure states: failed, cancelled, lost (including timeout as failed+exit=124)
    for st, code, reason in (
        ("failed", 124, "timeout after 10800s"),
        ("cancelled", None, "cancelled by user"),
        ("lost", None, "host unreachable"),
    ):
        env, _ = make_fake_mjs(tmp_path / f"term_{st}", {
            "ls_steps": [{"records": [_job(PLAY3_FAILED, state=st, exit=code, reason=reason)]}],
            "logs": {PLAY3_ID: {"rc": 0, "stdout": f"log for {st}\n"}},
        })
        res = run_parkwait(env, [PLAY3_ID])
        assert res.returncode == 1
        assert f"state={st}" in res.stdout

    # Out-of-order records in mjs ls output (reversed relative to CLI args)
    env, _ = make_fake_mjs(tmp_path / "reordered", {
        "ls_steps": [{"records": [BOSS3_DONE, _job(PLAY3_FAILED, state="done", exit=0, reason=None)]}],
    })
    res = run_parkwait(env, [PLAY3_ID, BOSS3_ID])
    assert res.returncode == 0

    # cancel_requested=True while still running does NOT wake prematurely
    env, _ = make_fake_mjs(tmp_path / "cancel_req", {
        "ls_steps": [
            {"records": [_job(BOSS3_DONE, state="running", active=True, cancel_requested=True, exit=None, ended=None)]},
            {"records": [BOSS3_DONE]},
        ],
        "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
    })
    assert run_parkwait(env, ["--interval", "0.005", BOSS3_ID]).returncode == 0


def test_poll_rate_at_most_once_per_interval(tmp_path):
    """Verify `mjs ls -a --json` is queried at most once per 60s interval even if wait returns early."""
    clock = [1000.0]
    ls_times = []

    def fake_monotonic():
        return clock[0]

    def fake_sleep(secs):
        clock[0] += secs

    b3_run = _job(BOSS3_DONE, state="running", active=True, exit=None, ended=None)
    env, calls_file = make_fake_mjs(tmp_path, {
        "ls_steps": [
            {"records": [b3_run]},
            {"records": [b3_run]},
            {"records": [BOSS3_DONE]},
        ],
        "wait_steps": [
            {"rc": 124, "doc": {"timeout": True}},
            {"rc": 124, "doc": {"timeout": True}},
        ],
    })

    orig_query = parkwait.query_all_jobs

    def timed_query(mjs_bin, cmd_timeout):
        ls_times.append(clock[0])
        return orig_query(mjs_bin, cmd_timeout)

    old_path = os.environ.get("PATH")
    old_state = os.environ.get("FAKE_MJS_STATE")
    old_calls = os.environ.get("FAKE_MJS_CALLS")
    try:
        os.environ["PATH"] = env["PATH"]
        os.environ["FAKE_MJS_STATE"] = env["FAKE_MJS_STATE"]
        os.environ["FAKE_MJS_CALLS"] = env["FAKE_MJS_CALLS"]
        parkwait.query_all_jobs = timed_query
        rc = parkwait.watch(
            [BOSS3_ID],
            mjs_bin="mjs",
            interval=60.0,
            timeout_hours=1.0,
            retry_secs=30.0,
            monotonic=fake_monotonic,
            sleep=fake_sleep,
        )
    finally:
        parkwait.query_all_jobs = orig_query
        if old_path is None:
            os.environ.pop("PATH", None)
        else:
            os.environ["PATH"] = old_path
        if old_state is None:
            os.environ.pop("FAKE_MJS_STATE", None)
        else:
            os.environ["FAKE_MJS_STATE"] = old_state
        if old_calls is None:
            os.environ.pop("FAKE_MJS_CALLS", None)
        else:
            os.environ["FAKE_MJS_CALLS"] = old_calls

    assert rc == 0
    assert ls_times == [1000.0, 1060.0, 1120.0]
    calls = read_calls(calls_file)
    wait_calls = [c for c in calls if c[0] == "wait"]
    assert all(c[-2:] == ["--timeout", "60"] for c in wait_calls)


def test_adversarial_random_schedules_never_false_wake_or_sleep_on(tmp_path):
    """Adversarial randomized check (50 schedules, fixed seed): never false-wakes on
    pull-backs/requeues/cancel_requested/transient errors/unrelated failures, and never
    sleeps past the first terminal failure of any watched job in any position/order.
    """
    import random

    rng = random.Random(20261225)
    for trial in range(50):
        n_jobs = rng.randint(2, 6)
        ids = [f"261225-12{trial:02d}00-job{i:03d}" for i in range(n_jobs)]
        has_failure = trial % 2 == 1
        fail_idx = rng.randrange(n_jobs) if has_failure else None
        fail_tick = rng.randint(0, 6) if has_failure else None
        fail_mode = rng.choice(["failed", "cancelled", "lost", "done_nz"]) if has_failure else None
        # Ensure at least one other job finishes strictly after fail_tick
        end_ticks = [
            (fail_tick if i == fail_idx else rng.randint((fail_tick or 0) + 2, (fail_tick or 0) + 8))
            for i in range(n_jobs)
        ]
        max_tick = max(end_ticks) + 1
        # Optional transient ls error at a random tick (never >= max_fails)
        err_tick = rng.randint(0, max(0, (fail_tick or 1))) if rng.random() < 0.5 else -1

        ls_steps = []
        expected_ls_until_wake = 0
        for tick in range(max_tick):
            if tick == err_tick:
                ls_steps.append({"rc": 1, "stderr": "transient restart\n"})
                if not has_failure or tick <= fail_tick:
                    expected_ls_until_wake += 1
            recs = [
                # Always include an unrelated failing job to try to cause a false wake
                _job(PLAY3_FAILED, id=f"261225-99{trial:02d}99-unrel0"),
            ]
            for i, jid in enumerate(ids):
                if tick < end_ticks[i]:
                    # Randomly simulate farm pull-back (queued with reason), starting, or cancel_requested
                    st = rng.choice(["queued", "starting", "running"])
                    recs.append(_job(
                        BOSS3_DONE,
                        id=jid,
                        state=st,
                        active=True,
                        exit=None,
                        reason="pulled back from farm" if st == "queued" else None,
                        cancel_requested=(st == "running" and rng.random() < 0.3),
                        ended=None,
                    ))
                elif i == fail_idx:
                    if fail_mode == "done_nz":
                        recs.append(_job(PLAY3_FAILED, id=jid, state="done", exit=2, reason="bad exit"))
                    else:
                        recs.append(_job(PLAY3_FAILED, id=jid, state=fail_mode, exit=1 if fail_mode == "failed" else None))
                else:
                    recs.append(_job(BOSS3_DONE, id=jid, state="done", exit=0, reason=None))
            rng.shuffle(recs)
            ls_steps.append({"records": recs})
            if has_failure and tick <= fail_tick:
                expected_ls_until_wake += 1

        logs = {ids[fail_idx]: {"rc": 0, "stdout": f"trial-{trial}-fail\n"}} if has_failure else {}
        env, calls_file = make_fake_mjs(tmp_path / f"trial_{trial}", {
            "ls_steps": ls_steps,
            "wait_steps": [{"rc": 124, "doc": {"timeout": True}}],
            "logs": logs,
        })
        res = run_parkwait(env, ["--interval", "0.001", "--retry-secs", "0.001", *ids])
        calls = read_calls(calls_file)
        ls_count = len([c for c in calls if c[0] == "ls"])
        assert not any(c[0] in ("cancel", "status", "show") for c in calls)

        if has_failure:
            assert res.returncode == 1, f"trial {trial}: slept past failure"
            assert ids[fail_idx] in res.stdout
            assert f"trial-{trial}-fail" in res.stdout
            # Woke at fail_tick, never slept until the slower job's end_tick
            assert ls_count == expected_ls_until_wake, f"trial {trial}: ls_count={ls_count} != {expected_ls_until_wake}"
        else:
            assert res.returncode == 0, f"trial {trial}: false wake on green set: {res.stdout}"
            assert "FAILED" not in res.stdout
