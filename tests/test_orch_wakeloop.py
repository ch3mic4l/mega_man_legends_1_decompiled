"""tools/orch/wakeloop.py: the loop the systemd user units run (task m7-loopfix1), against a fake herdr and fake watcher commands."""
from concurrent.futures import ThreadPoolExecutor
import fcntl
import io
import os
import re
import subprocess
import sys
from threading import Event
from pathlib import Path

import pytest

from tools.orch import wakeread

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
  "agent read")   # m7-sluser1: the first $FH_TYPED reads show $FH_DIR/typed.txt, later ones $FH_DIR/empty.txt; no files: exit 2
    [ -e $FH_DIR/typed.txt ] || exit 2
    r=$(cat $FH_DIR/r 2>/dev/null || echo 0); echo $((r+1)) > $FH_DIR/r
    if [ "$r" -lt "${FH_TYPED:-0}" ]; then cat $FH_DIR/typed.txt; else cat $FH_DIR/empty.txt; fi;;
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
    for name in ("wakeloop.py", "wakeread.py"):
        (t / name).write_text((ROOT / "tools/orch" / name).read_text())
    (t.parent / "session_cycle.py").write_text((ROOT / "tools/session_cycle.py").read_text())  # its input-box parsing
    r = subprocess.run([sys.executable, str(env["root"] / "tools/orch/wakeloop.py"), "--poll", "0", "--pause", "0", "--busy-wait", "0",
                        "--took", "1", *args], cwd=env["root"], capture_output=True, text=True, timeout=300,
                       env={**os.environ, "WAKELOOP_HERDR": str(env["tmp"] / "herdr"), "FH_DIR": str(env["tmp"]),
                            "FH_PROMPTS": str(env["tmp"] / "prompts"), "FH_STATES": "idle", **kw})
    p = env["tmp"] / "prompts"
    return r, (p.read_text().splitlines() if p.exists() else [])


def read_queue(env, *args):
    result = subprocess.run([sys.executable, "tools/orch/wakeread.py", *args], cwd=env["root"],
                            check=True, capture_output=True, text=True, timeout=120)
    return result.stdout


def test_an_event_writes_the_latest_file_and_prompts_the_idle_pane(env):
    c = env["cmd"]('echo "FINISHED 12:00"; echo "  mml-m7-x-r1 (done, lane4)"; exit 0\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "mml-orchestrator", "--runs", "1", "--", c)
    assert r.returncode == 0
    assert (env["root"] / ".team/orch/wake-latest.md").read_text() == "FINISHED 12:00\n  mml-m7-x-r1 (done, lane4)\n"
    assert prompts == ["wakeloop wake: FINISHED 12:00 (1 unread: tools/orch/wakeread.py)"]
    assert "event: FINISHED 12:00" in r.stdout and "woke mml-orchestrator (prompt 1)" in r.stdout


def test_a_busy_pane_is_waited_for_and_never_prompted_mid_turn(env):
    c = env["cmd"]('echo "JOB FINISHED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c, FH_STATES="working,working,blocked,idle")
    assert prompts == ["wakeloop wake: JOB FINISHED 12:00 (1 unread: tools/orch/wakeread.py)"]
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
    assert read_queue(env) == ""
    assert read_queue(env, "--name", "automerge").endswith("\n\nAUTOMERGE merged lane4 abc (tip t1) as def\n\n")
    out = r.stdout
    assert "exit 4 (another instance holds the lock); retry in 0 s" in out and "exit 1: boom; retry in 0 s" in out
    assert "event: AUTOMERGE merged lane4" in out


def test_pending_events_are_reported_and_drained_in_order(env):
    c = env["cmd"]('n=$(cat count 2>/dev/null || echo 0); echo $((n+1)) > count\n'
                   'printf "FINISHED %s\\n\\n## detail for %s" "$n" "$n"\n')
    result, prompts = run_copy(env, "--name", "wake", "--runs", "2", "--", c)
    assert result.returncode == 0 and prompts == []
    result, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c)
    assert result.returncode == 0
    assert prompts == ["wakeloop wake: FINISHED 2 (3 unread: tools/orch/wakeread.py)"]
    assert (env["root"] / ".team/orch/wake-latest.md").read_text() == "FINISHED 2\n\n## detail for 2\n"
    blocks = re.split(r"^## \d{4}-\d\d-\d\dT\S+\n\n", read_queue(env), flags=re.MULTILINE)
    assert blocks == ["", *(f"FINISHED {n}\n\n## detail for {n}\n\n" for n in range(3))]
    assert read_queue(env) == ""


def test_cap_keeps_newest_events_and_reports_dropped_total(env):
    orch = env["root"] / ".team/orch"
    for n in range(wakeread.MAX_UNREAD + 3):
        wakeread.append_event(orch, "wake", f"event {n}\n")
    assert wakeread.unread_count(orch, "wake") == wakeread.MAX_UNREAD
    output = io.StringIO()
    wakeread.drain(orch, "wake", output)
    assert output.getvalue().startswith(f"WARNING: dropped 3 oldest unread event(s) at the {wakeread.MAX_UNREAD}-event cap.\n")
    assert re.findall(r"^event (\d+)$", output.getvalue(), flags=re.MULTILINE) == [
        str(n) for n in range(3, wakeread.MAX_UNREAD + 3)
    ]
    wakeread.append_event(orch, "wake", "fresh\n")
    fresh = io.StringIO()
    wakeread.drain(orch, "wake", fresh)
    assert fresh.getvalue().startswith("## ") and fresh.getvalue().endswith("\n\nfresh\n\n")


def test_writer_cannot_append_between_reader_output_and_clear(tmp_path, monkeypatch):
    orch = tmp_path / "orch"
    wakeread.append_event(orch, "wake", "first\n")
    flushing = Event()
    writer_waiting = Event()
    real_flock = fcntl.flock

    class PausedOutput(io.StringIO):
        def flush(self):
            flushing.set()
            assert writer_waiting.wait(120)
            super().flush()

    def probe_flock(lock, operation):
        if flushing.is_set():
            with pytest.raises(BlockingIOError):
                real_flock(lock, operation | fcntl.LOCK_NB)
            writer_waiting.set()
        return real_flock(lock, operation)

    output = PausedOutput()
    with monkeypatch.context() as mp, ThreadPoolExecutor(max_workers=2) as pool:
        mp.setattr(fcntl, "flock", probe_flock)
        reader = pool.submit(wakeread.drain, orch, "wake", output)
        assert flushing.wait(120)
        writer = pool.submit(wakeread.append_event, orch, "wake", "second\n")
        reader.result(timeout=120)
        writer.result(timeout=120)
    assert output.getvalue().endswith("\n\nfirst\n\n")
    next_output = io.StringIO()
    wakeread.drain(orch, "wake", next_output)
    assert next_output.getvalue().endswith("\n\nsecond\n\n")


def test_failed_output_leaves_events_unread(tmp_path):
    wakeread.append_event(tmp_path, "wake", "retained\n")

    class FailedOutput(io.StringIO):
        def flush(self):
            raise BrokenPipeError

    with pytest.raises(BrokenPipeError):
        wakeread.drain(tmp_path, "wake", FailedOutput())
    output = io.StringIO()
    wakeread.drain(tmp_path, "wake", output)
    assert output.getvalue().endswith("\n\nretained\n\n")


def test_the_units_run_the_loop_on_the_two_watchers():
    wake = (ROOT / "tools/orch/systemd/mml-orch-wake.service").read_text()
    am = (ROOT / "tools/orch/systemd/mml-orch-automerge.service").read_text()
    assert "wakeloop.py --name wake --pane mml-orchestrator -- /home/chris/MML1/.venv/bin/python tools/orch_wake.py" in wake
    assert "wakeloop.py --name automerge -- /home/chris/MML1/.venv/bin/python tools/orch_automerge.py" in am
    for u in (wake, am):
        assert "Restart=always" in u and "WantedBy=default.target" in u and "WorkingDirectory=/home/chris/MML1" in u


# m7-sluser1: Claude Code's input box as `herdr agent read --format ansi` shows it (CRLF line ends, grey rules, NBSP after the prompt).
RULE = "\x1b[0m\x1b[38;2;136;136;136m" + "─" * 60
FOOTER = "  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m"


def box(*lines):
    return "\r\n".join(["● done.", "", RULE, *lines, RULE, FOOTER]) + "\r\n"


EMPTY = box("❯\xa0")
PLACEHOLDER = box('❯\xa0\x1b[2mTry "fix lint errors"\x1b[0m')
TYPED = box("❯\xa0yes to SESSLOG-Q")
TYPED_DIM = box("❯\xa0\x1b[2mdictated draft\x1b[0m")
TWO_LINES = box("❯\xa0first line", "  second line")


def test_input_pending_reads_the_input_box():
    import importlib
    if str(ROOT / "tools/orch") not in sys.path:
        sys.path.insert(0, str(ROOT / "tools/orch"))                # wakeloop's own bare `from wakeread import`
    wakeloop = importlib.import_module("wakeloop")
    assert wakeloop.input_pending(EMPTY) is False
    assert wakeloop.input_pending(PLACEHOLDER) is False
    assert wakeloop.input_pending(TYPED) is True
    assert wakeloop.input_pending(TYPED_DIM) is True                # dim text that is not the placeholder: maybe dictation
    assert wakeloop.input_pending(TWO_LINES) is True
    assert wakeloop.input_pending("") is False                       # no screen, no box: nothing held
    assert wakeloop.input_pending("● done.\r\n" + RULE + "\r\nsome table\r\n" + RULE + "\r\n") is False  # rules without a `❯` line


def test_a_wake_is_held_while_the_input_line_holds_typed_text(env):
    (env["tmp"] / "typed.txt").write_text(TYPED)
    (env["tmp"] / "empty.txt").write_text(EMPTY)
    c = env["cmd"]('echo "FINISHED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c, FH_TYPED="3")
    assert prompts == ["wakeloop wake: FINISHED 12:00 (1 unread: tools/orch/wakeread.py)"]
    assert int((env["tmp"] / "r").read_text()) == 4                 # three reads with typed text, then the empty box
    assert r.stdout.count("p: input line not empty: wake held") == 1


def test_a_line_typed_until_the_timeout_leaves_the_wake_undelivered(env):
    (env["tmp"] / "typed.txt").write_text(TYPED)
    (env["tmp"] / "empty.txt").write_text(TYPED)
    c = env["cmd"]('echo "FINISHED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--wake-timeout", "0.5", "--runs", "1", "--", c)
    assert prompts == []
    assert "not idle within 0 s (last status idle, input line not empty): wake undelivered" in r.stdout
    assert (env["root"] / ".team/orch/wake-latest.md").read_text() == "FINISHED 12:00\n"


def test_an_empty_box_or_its_placeholder_does_not_hold_the_wake(env):
    (env["tmp"] / "typed.txt").write_text(PLACEHOLDER)
    (env["tmp"] / "empty.txt").write_text(EMPTY)
    c = env["cmd"]('echo "FINISHED 12:00"\n')
    r, prompts = run_copy(env, "--name", "wake", "--pane", "p", "--runs", "1", "--", c, FH_TYPED="1")
    assert len(prompts) == 1 and "wake held" not in r.stdout
