"""m7-entryhang1: the game entry returns right after its `mjs-entry: exit=` line, whatever the command left behind.

The t1051 gate (MJS 261215-012533-bef532) printed its exit line and never returned. `entry.sh --selftest-run WORK CMD...` runs
CMD with the real path's session, EXIT-trap reap and bounded cleanup, without the inputs, clone and build set-up.
"""
import os
import signal
import subprocess
import time
from pathlib import Path

import pytest

import ready_clock

ROOT = Path(__file__).resolve().parents[1]
ENTRY = ROOT / 'tools/mjs/game/entry.sh'
LIMIT = int(ready_clock.GUARD)   # seconds; a leftover below sleeps 300 s, so a hang cannot pass


def alive(pid):
    try:
        state = Path(f'/proc/{pid}/stat').read_text().rsplit(')', 1)[1].split()[0]
    except (OSError, IndexError):
        return False
    return state not in ('Z', 'X')


def run(tmp_path, script, env=None, timeout=LIMIT):
    """Run SCRIPT (bash) under the entry, stdout and stderr captured through pipes, as MJS's wrapper reads them."""
    work = tmp_path / 'work'
    work.mkdir()
    t0 = time.monotonic()
    res = subprocess.run(['bash', str(ENTRY), '--selftest-run', str(work), 'bash', '-c', script, 'job', str(tmp_path)],
                         stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=timeout,
                         env=dict(os.environ, **(env or {})))
    return res, time.monotonic() - t0, work


def pids(tmp_path, name='pid'):
    return [int(x) for x in (tmp_path / name).read_text().split()]


def kill_all(ps):
    for p in ps:
        try:
            os.kill(p, signal.SIGKILL)
        except OSError:
            pass


@pytest.mark.parametrize('spawn', [
    'setsid sleep 300 & echo $! >> "$1/pid"',                                  # own session, holds stdout and stderr
    'setsid sh -c \'sleep 300 & echo $! >> "$0/pid"\' "$1"',                  # own session, then orphaned (daemon-like)
    'env -i sleep 300 & echo $! >> "$1/pid"',                                  # environment cleared, still in the session
    'sleep 300 > /dev/null 2>&1 & echo $! >> "$1/pid"',                       # plain background child, output elsewhere
    # m7-entryhang1fix1 (review finding 2, exact): no token and a new session, still holds stdout and stderr
    'env -i setsid /bin/sleep 300 & echo $! >> "$1/pid"',
    # the same, the pipe kept only on another descriptor (fd 7), fds 1 and 2 elsewhere
    'env -i setsid /bin/sh -c \'exec 7>&2 >/dev/null 2>&1; exec /bin/sleep 300\' & echo $! >> "$1/pid"',
])
def test_a_child_left_behind_does_not_keep_the_entry_alive(tmp_path, spawn):
    try:
        res, wall, _ = run(tmp_path, f'{spawn}; until [ -s "$1/pid" ]; do sleep 0.05; done; echo command-done; exit 3')
        left = pids(tmp_path)
        assert res.returncode == 3, res.stderr
        assert wall < LIMIT
        assert 'command-done' in res.stdout and 'mjs-entry: exit=3' in res.stdout
        assert 'mjs-entry: left behind: pid=' in res.stderr, res.stderr
        assert 'mjs-entry: left-behind processes killed' in res.stderr, res.stderr
        deadline = time.monotonic() + ready_clock.GUARD
        while any(alive(p) for p in left) and time.monotonic() < deadline:
            time.sleep(0.1)
        assert not any(alive(p) for p in left), left
    finally:
        if (tmp_path / 'pid').exists():
            kill_all(pids(tmp_path))


def test_the_report_marks_the_job_stdout_holder(tmp_path):
    try:
        res, _, _ = run(tmp_path, 'setsid sleep 300 & echo $! >> "$1/pid"; exit 0')
        assert res.returncode == 0
        line = next(x for x in res.stderr.splitlines() if x.startswith('mjs-entry: left behind:'))
        assert '(job-stdout)' in line and 'sleep 300' in line, line
    finally:
        if (tmp_path / 'pid').exists():
            kill_all(pids(tmp_path))


@pytest.mark.parametrize('script,rc', [('exit 0', 0), ('exit 1', 1), ('exit 7', 7), ('kill -TERM $$', 143),
                                       ('kill -KILL $$', 137)])
def test_rc_is_the_commands(tmp_path, script, rc):
    res, _, _ = run(tmp_path, script)
    assert res.returncode == rc, res.stderr
    assert f'mjs-entry: exit={rc}' in res.stdout
    assert 'left behind' not in res.stderr and 'MJS GAP' not in res.stderr, res.stderr


def test_the_command_reads_the_entrys_stdin(tmp_path):
    work = tmp_path / 'work'
    work.mkdir()
    res = subprocess.run(['bash', str(ENTRY), '--selftest-run', str(work), 'cat'], input='from-stdin\n',
                         capture_output=True, text=True, timeout=LIMIT)
    assert res.returncode == 0 and 'from-stdin' in res.stdout, res.stderr


def test_a_blocked_rm_is_bounded_and_keeps_the_rc(tmp_path):
    fake = tmp_path / 'fakebin'
    fake.mkdir()
    (fake / 'rm').write_text(f'#!/bin/sh\necho $$ >> {tmp_path}/rmpid\nexec sleep 300\n')
    (fake / 'rm').chmod(0o755)
    try:
        res, wall, _ = run(tmp_path, 'exit 5', env={'PATH': f'{fake}:{os.environ["PATH"]}', 'MML_ENTRY_CLEANUP_SECS': '2'})
        assert res.returncode == 5, res.stderr
        assert wall < LIMIT
        assert "MJS GAP: cleanup: removing the work tree did not finish within 2s; exiting with the command's rc" in res.stderr
        assert 'mjs-entry-phase: cleaned' in res.stderr
    finally:
        if (tmp_path / 'rmpid').exists():
            kill_all(pids(tmp_path, 'rmpid'))


def test_cleanup_removes_the_work_tree_and_its_own_log(tmp_path):
    res, _, work = run(tmp_path, 'for d in repo extract cache; do mkdir -p "$1/work/$d/a"; '
                                 'touch "$1/work/$d/a/f"; done; exit 0', env={'MML_ENTRY_CLEANUP_SECS': '30'})
    assert res.returncode == 0, res.stderr
    assert sorted(p.name for p in work.iterdir()) == [], list(work.iterdir())
    assert 'MJS GAP' not in res.stderr, res.stderr


def test_the_real_path_uses_the_same_session_reap_and_cleanup():
    text = ENTRY.read_text()
    assert subprocess.run(['bash', '-n', str(ENTRY)]).returncode == 0
    assert "trap 'on_exit \"$?\"' EXIT" in text
    main = text[text.index('echo "mjs-entry: rev=$rev'):]
    assert 'run_command "$work/t/cmd.pid" "$@" || rc=$?' in main
    assert 'nice -n 19 "$@" || rc=$?' not in main


def test_the_environ_scan_is_silent_on_unreadable_files():
    # Redirections apply left to right: `< environ 2>/dev/null` printed "Permission denied" for root's processes.
    text = ENTRY.read_text()
    assert 'done 2>/dev/null < "$d/environ"' in text
    assert 'done < "$d/environ" 2>/dev/null' not in text


def fake_rm(tmp_path, body):
    fake = tmp_path / 'fakebin'
    fake.mkdir()
    (fake / 'rm').write_text('#!/bin/sh\n' + body)
    (fake / 'rm').chmod(0o755)
    return {'PATH': f'{fake}:{os.environ["PATH"]}'}


def test_cleanup_does_no_blocking_file_step_after_the_rm(tmp_path):
    # Review finding 1: an rm that finishes `-rf` but blocks on anything else (r1 removed its log with `rm -f`) must not hold
    # the entry; the cleanup's own output no longer goes through a file on scratch.
    env = fake_rm(tmp_path, f'case $1 in -rf) exec /bin/rm "$@";; esac\necho $$ >> {tmp_path}/rmpid\nexec sleep 300\n')
    try:
        res, _, work = run(tmp_path, 'exit 4', env=dict(env, MML_ENTRY_CLEANUP_SECS='600'))      # run()'s own limit is far below the 600 s
        assert res.returncode == 4, res.stderr
        assert 'MJS GAP' not in res.stderr, res.stderr
        assert not (tmp_path / 'rmpid').exists()
        assert list(work.iterdir()) == []
    finally:
        if (tmp_path / 'rmpid').exists():
            kill_all(pids(tmp_path, 'rmpid'))


# bounded_rm forgets the start of a line whose end does not come within its 0.2 s read (the text is lost, or the tag of rm's status, which it then calls
# unknown). That is a fault of the entry (m7-flaketest1fix3's report), not what the test below is about: here a read lasts until the line or the end.
WHOLE_LINES = """read() {
    [[ -n ${end:-} ]] && set -- "${@/#0.2/%d}"
    builtin read "$@"
}
""" % LIMIT


@pytest.mark.parametrize('late', [0, 1])        # 1: rm ends that long after its unfinished line
def test_the_rm_output_reaches_the_job_log_and_the_rc_is_kept(tmp_path, late):
    env = fake_rm(tmp_path, f'echo rm-said-this >&2\necho no-newline-at-end | tr -d "\\n"\nsleep {late}\nexit 1\n')
    (tmp_path / 'read.sh').write_text(WHOLE_LINES)
    res, _, _ = run(tmp_path, 'exit 6', env=dict(env, BASH_ENV=str(tmp_path / 'read.sh')))
    assert res.returncode == 6, res.stderr
    assert 'rm-said-this' in res.stderr and 'no-newline-at-end' in res.stderr, res.stderr
    # m7-landfarm1fix1 (review finding 1): a failed removal is a GAP, never clean; the unterminated line hides no status.
    assert "MJS GAP: cleanup: removing the work tree failed (rm exit 1)" in res.stderr, res.stderr


def test_a_silent_failing_rm_is_a_gap_and_keeps_the_work_tree(tmp_path):
    # m7-landfarm1fix1 (review finding 1, exact): an rm that exits 1 with no output after a successful command.
    env = fake_rm(tmp_path, 'exit 1\n')
    res, _, work = run(tmp_path, 'mkdir -p "$1/work/repo"; touch "$1/work/repo/f"; exit 0', env=env)
    assert res.returncode == 0, res.stderr
    assert "MJS GAP: cleanup: removing the work tree failed (rm exit 1); the work tree may remain; exiting with the command's rc" \
        in res.stderr, res.stderr
    assert (work / 'repo/f').exists()
    assert 'mjs-entry-phase: cleaned' in res.stderr


def test_a_removal_with_no_exit_status_is_a_gap(tmp_path):
    # The pipe closes with no status line (its writer killed before rm's status was known): unknown, never clean, no wait.
    env = fake_rm(tmp_path, 'kill -KILL $PPID\nexit 0\n')
    res, _, work = run(tmp_path, 'mkdir -p "$1/work/repo"; exit 0', env=dict(env, MML_ENTRY_CLEANUP_SECS='600'))      # as above
    assert res.returncode == 0, res.stderr
    assert "MJS GAP: cleanup: removing the work tree ended with no exit status (unknown result)" in res.stderr, res.stderr
    assert (work / 'repo').exists()


def test_a_blocked_rm_holding_the_scratch_is_bounded(tmp_path):
    # A stopped rm (as a hung NFS call looks to the entry) that also never closes its output: bounded, rc kept.
    env = fake_rm(tmp_path, f'echo $$ >> {tmp_path}/rmpid\nkill -STOP $$\n')
    try:
        res, _, _ = run(tmp_path, 'exit 2', env=dict(env, MML_ENTRY_CLEANUP_SECS='2'))
        assert res.returncode == 2, res.stderr
        assert "MJS GAP: cleanup: removing the work tree did not finish within 2s" in res.stderr
    finally:
        if (tmp_path / 'rmpid').exists():
            kill_all(pids(tmp_path, 'rmpid'))


# Bash reads $BASH_ENV first. `end` is bounded_rm's own deadline and `secs` its length (a caller's locals are visible here); its loop looks at
# $SECONDS after each read, so the count goes back to the deadline's start AFTER the read, however long the read and all before it took.
# The entry runs under `set -u`: the count is set here.
ENTRY_CLOCK = """reads_=0
read() {{
    local rc_=0
    if [[ -n ${{end:-}} && $reads_ == 0 ]]; then sleep {look}; fi
    builtin read "$@" || rc_=$?
    if [[ -n ${{end:-}} && ! -e {up} ]]; then
        if ((++reads_ < {reads})); then SECONDS=$((end - secs)); else echo "{never}" >&2; fi
    fi
    return $rc_
}}
"""


# late 4: the rm's first word comes after the whole deadline; look 3: so does the entry's own first look at the rm
@pytest.mark.parametrize('late, look', [(0, 0), (4, 0), (4, 3)])
def test_continuous_rm_output_cannot_extend_the_cleanup_deadline(tmp_path, late, look):
    # Keep each line inside the 0.2 s read timeout. Bound the buggy path too.
    # The deadline is the entry's own $SECONDS: until the fake rm has written its third line the clock below stands still, then it runs.
    up = tmp_path / 'rm-up'
    env = fake_rm(tmp_path, f'sleep {late}; for i in 1 2 3; do echo rm-error >&2; done; : > {up}\n'
                            'while :; do echo rm-error >&2; sleep 0.05; done\n')
    clock = tmp_path / 'clock.sh'
    clock.write_text(ENTRY_CLOCK.format(up=up, look=look, reads=int(ready_clock.GUARD / 0.05), never=ready_clock.NEVER))
    res, _, _ = run(tmp_path, 'exit 5', env=dict(env, MML_ENTRY_CLEANUP_SECS='2', BASH_ENV=str(clock)),
                    timeout=2 * ready_clock.GUARD)
    assert ready_clock.NEVER not in res.stderr, res.stderr[-2000:]
    assert up.exists(), res.stderr[-2000:]
    assert time.time() - up.stat().st_mtime < ready_clock.GUARD
    assert res.returncode == 5, res.stderr
    assert res.stderr.count('rm-error') > 1
    assert "MJS GAP: cleanup: removing the work tree did not finish within 2s; exiting with the command's rc" in res.stderr
    assert 'mjs-entry-phase: cleaned' in res.stderr


def test_the_cleanup_touches_no_scratch_file():
    text = ENTRY.read_text()
    body = text[text.index('bounded_rm() {'):text.index('on_exit() {')]
    assert 'mktemp' not in body and 'cat ' not in body and 'rm -f ' not in body, body
    on_exit = text[text.index('on_exit() {'):text.index('run_command() {')]
    assert '< "$cmd_pidfile"' not in on_exit
