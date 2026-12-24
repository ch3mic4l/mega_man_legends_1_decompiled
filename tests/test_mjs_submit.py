"""Keyed submission, mirror publication and concurrent helpers on a temporary share."""
from contextlib import contextmanager, ExitStack
import fcntl
import json
import os
from pathlib import Path
import queue
import shutil
import signal
import subprocess
import sys
import threading
import time
from types import SimpleNamespace
from unittest.mock import Mock

import pytest

import ready_clock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import run as mjs_run  # noqa: E402
import submit  # noqa: E402
import suite  # noqa: E402
import tip_test as tip  # noqa: E402

JOB = '261202-201500-abcdef'


@pytest.fixture
def fake_run(tmp_path, monkeypatch):
    """A fake tools/mjs/run.py under a fake ROOT: it records each call's arguments, sleeps for the first
    $FAKE_SLOW calls (past the tiny test timeout, which begins when it says so: ready_clock.run), then prints a job id (or a map group) the way MJS does."""
    calls = tmp_path / 'calls.jsonl'
    helper = tmp_path / 'tools/mjs/run.py'
    helper.parent.mkdir(parents=True)
    helper.write_text(f'''import json, os, pathlib, sys, time
calls = pathlib.Path({str(calls)!r})
with calls.open('a') as f:
    f.write(json.dumps(sys.argv[1:]) + '\\n')
if len(calls.read_text().splitlines()) <= int(os.environ.get('FAKE_SLOW', '0')):
    calls.with_name('slow').touch()
    time.sleep(600)
if sys.argv[1] == '--map':
    print('g{JOB}')
    print('{JOB}', sys.argv[-1])
else:
    print('{JOB}')
''')
    monkeypatch.setenv(submit.TIMEOUT_ENV, '1')
    shim = SimpleNamespace(**vars(subprocess))
    shim.run = lambda args, **kw: ready_clock.run(args, mark=calls.with_name('slow'), **kw)
    monkeypatch.setattr(submit, 'subprocess', shim)
    monkeypatch.setattr(suite, 'ROOT', tmp_path)
    monkeypatch.setattr(tip, 'ROOT', tmp_path)

    def recorded():
        return [json.loads(line) for line in calls.read_text().splitlines()] if calls.exists() else []
    return helper, recorded


def args_for(helper, key):
    return [sys.executable, str(helper), 'a' * 40, '-d', '--key', key, '--', 'true']


def test_one_timeout_retries_with_the_same_key(fake_run, monkeypatch, capsys):
    helper, recorded = fake_run
    monkeypatch.setenv('FAKE_SLOW', '1')
    p = submit.submit(args_for(helper, 'k-retry'), 'k-retry')
    assert p.returncode == 0 and p.stdout.strip() == JOB
    calls = recorded()
    assert len(calls) == 2 and calls[0] == calls[1] and calls[0][calls[0].index('--key') + 1] == 'k-retry'
    assert 'retrying once with the same key k-retry' in capsys.readouterr().err


def test_each_submit_attempt_uses_devnull_for_stdin(monkeypatch):
    args = ['run.py', '--key', 'k-stdin', '--', 'true']
    finished = subprocess.CompletedProcess(args, 0, JOB + '\n')
    run = Mock(side_effect=[subprocess.TimeoutExpired(args, 1), finished])
    monkeypatch.setattr(submit.subprocess, 'run', run)

    assert submit.submit(args, 'k-stdin', timeout=1) is finished
    assert [call.kwargs.get('stdin') for call in run.call_args_list] == [subprocess.DEVNULL] * 2


def test_two_timeouts_are_an_error_naming_the_key(fake_run, monkeypatch):
    helper, recorded = fake_run
    monkeypatch.setenv('FAKE_SLOW', '2')
    with pytest.raises(submit.SubmitTimeout, match='retain key k-twice') as error:
        submit.submit(args_for(helper, 'k-twice'), 'k-twice')
    assert isinstance(error.value, ValueError)  # every call site's existing error path catches it
    assert len(recorded()) == 2


def test_no_retry_without_a_timeout(fake_run):
    helper, recorded = fake_run
    assert submit.submit(args_for(helper, 'k-once'), 'k-once').stdout.strip() == JOB
    assert len(recorded()) == 1


def test_env_override_and_default(monkeypatch):
    monkeypatch.delenv(submit.TIMEOUT_ENV, raising=False)
    assert submit.submit_timeout() == submit.DEFAULT_TIMEOUT == 1200
    assert submit.submit_timeout({submit.TIMEOUT_ENV: '45'}) == 45
    for bad in ('0', '-3', 'soon'):
        with pytest.raises(ValueError, match=submit.TIMEOUT_ENV):
            submit.submit_timeout({submit.TIMEOUT_ENV: bad})


def test_env_override_is_the_timeout_passed(monkeypatch):
    seen = []
    monkeypatch.setenv(submit.TIMEOUT_ENV, '7.5')
    monkeypatch.setattr(submit.subprocess, 'run',
                        lambda *a, **k: seen.append(k['timeout']) or subprocess.CompletedProcess(a, 0, JOB + '\n'))
    submit.submit(['run.py', '--key', 'k-env', '--', 'true'], 'k-env')
    assert seen == [7.5]


def test_refuses_args_without_the_key():
    with pytest.raises(ValueError, match='--key'):
        submit.submit(['run.py', '--', 'true'], 'k-missing')
    with pytest.raises(ValueError, match='--key'):
        submit.submit(['run.py', '--key', 'other', '--', 'true'], 'k-missing')


def test_map_site_retries_with_the_same_key(fake_run, monkeypatch):
    _, recorded = fake_run
    monkeypatch.setenv('FAKE_SLOW', '1')
    assert suite.submit_map('a' * 40, ['echo', '{}'], ['synthetic'], timeout=60, key='k-map') == 'g' + JOB
    calls = recorded()
    assert len(calls) == 2 and calls[0] == calls[1] and calls[0][0] == '--map'


def test_map_site_second_timeout_names_the_key(fake_run, monkeypatch):
    monkeypatch.setenv('FAKE_SLOW', '2')
    with pytest.raises(ValueError, match='retain key k-map2'):
        suite.submit_map('a' * 40, ['echo', '{}'], ['synthetic'], timeout=60, key='k-map2')


def test_tip_site_retries_with_the_same_key(fake_run, monkeypatch, capsys):
    _, recorded = fake_run
    monkeypatch.setenv('FAKE_SLOW', '1')
    # The fake run.py answers; wait/status/logs are synthetic too.
    monkeypatch.setattr(tip, 'status', lambda job: {'id': job, 'state': 'done', 'exit': 0})
    monkeypatch.setattr(tip, 'logs', lambda job: 'synthetic log')
    real_run = subprocess.run
    monkeypatch.setattr(tip.subprocess, 'run',
                        lambda a, *r, **k: subprocess.CompletedProcess(a, 0) if a[:2] == ['mjs', 'wait'] else real_run(a, *r, **k))
    assert tip.launch('a' * 40, ['check'], wait=1) == 0
    calls = recorded()
    assert len(calls) == 2 and calls[0] == calls[1]
    assert calls[0][calls[0].index('--key') + 1] == tip.key('a' * 40, ['check'], 0)
    assert f'mjstest: {"a" * 40} job {JOB}' in capsys.readouterr().out


def test_permuter_site_submits_through_the_helper_with_its_key(tmp_path, monkeypatch, capsys):
    sys.path.insert(0, str(ROOT / 'tools'))
    import permute_farm as pf
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'runs')
    (tmp_path / 'runs').mkdir()
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    seen = []

    def timed_out(args, key, **kw):
        seen.append((args[args.index('--key') + 1], key))
        raise submit.SubmitTimeout('MJS submission timed out twice (1 s each, MML_MJS_SUBMIT_TIMEOUT); retain key ' + key)
    monkeypatch.setattr(pf.mjs_submit, 'submit', timed_out)
    assert pf.main(['Synthetic', '--retries', '0', '--time', '60'], root=tmp_path) == 2
    assert len(seen) == 1 and seen[0][0] == seen[0][1] and seen[0][1].startswith('mml-pm-' + 'a' * 40 + '-')
    assert 'retain key ' + seen[0][1] in capsys.readouterr().err


# How long a lock helper may take to print its next line. A handoff (the previous owner exits, the
# next helper wakes, reaps the ticket, takes the mirror lock and prints) took more than the old fixed
# 3 s on loaded farm hosts under xdist (m7-submitflake1). The waits below are event-driven (a reader
# thread hands each line over as it arrives), so a generous budget costs nothing when the helper is quick.
HELPER_WAIT = float(os.environ.get('MML_TEST_HELPER_WAIT', '60'))


def _drain(proc):
    for line in proc.stdout:
        proc.lines.put(line.strip())
    proc.lines.put(None)  # end of output


@contextmanager
def lock_helper(share):
    script = """from pathlib import Path
import sys
from submit_lock import submit_lock
with submit_lock(Path(sys.argv[1])):
    print('entered', flush=True)
    sys.stdin.readline()
"""
    proc = subprocess.Popen([sys.executable, '-c', script, str(share)], cwd=ROOT / 'tools/mjs',
                            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    proc.share, proc.lines, proc.seen = share, queue.Queue(), []
    reader = threading.Thread(target=_drain, args=(proc,), daemon=True)
    reader.start()
    try:
        yield proc
    finally:
        proc.kill()
        proc.wait(timeout=HELPER_WAIT)
        ready_clock.join(reader, "the reader of a killed helper's output", HELPER_WAIT)
        proc.stdin.close()
        proc.stdout.close()


def _helper_state(proc):
    """What a silent helper was doing: process state, kernel wait channel, lines so far, queue tickets."""
    def proc_file(name):
        try:
            return Path(f'/proc/{proc.pid}/{name}').read_text()
        except OSError as error:
            return f'unreadable ({error.__class__.__name__})'
    status = proc_file('status')
    state = next((line.split(':', 1)[1].strip() for line in status.splitlines() if line.startswith('State:')), status)
    tickets = sorted(path.name for path in (proc.share / '.mml-submit-queue').glob('*.ticket'))
    return (f'helper pid {proc.pid}: returncode {proc.poll()}, state {state}, wchan {proc_file("wchan").strip()!r}, '
            f'lines so far {proc.seen}, queue tickets {tickets}')


def next_line(proc):
    started = time.monotonic()
    try:
        line = proc.lines.get(timeout=HELPER_WAIT)
    except queue.Empty:
        pytest.fail(f'timed out after {time.monotonic() - started:.1f} s (MML_TEST_HELPER_WAIT={HELPER_WAIT:g}) '
                    f'waiting for the helper\'s next line; {_helper_state(proc)}')
    if line is None:
        pytest.fail(f'the helper ended without its next line; {_helper_state(proc)}')
    proc.seen.append(line)
    return line


def silent(procs, seconds):
    """No helper of `procs` prints anything within `seconds`."""
    time.sleep(seconds)
    return all(proc.lines.empty() for proc in procs)


def release(proc):
    proc.stdin.write('\n')
    proc.stdin.flush()
    assert proc.wait(timeout=HELPER_WAIT) == 0, _helper_state(proc)


def test_helpers_enter_in_arrival_order(tmp_path):
    with ExitStack() as helpers:
        holder = helpers.enter_context(lock_helper(tmp_path))
        assert next_line(holder) == 'entered'
        waiters = []
        for i in range(1, 5):
            proc = helpers.enter_context(lock_helper(tmp_path))
            assert next_line(proc) == f'mjs-submit: waiting for the submit lock: {i} ahead'
            waiters.append(proc)

        # An earlier waiter that is descheduled still owns its place.
        waiters[0].send_signal(signal.SIGSTOP)
        os.waitpid(waiters[0].pid, os.WUNTRACED)
        release(holder)
        assert silent(waiters[1:], 0.15)
        waiters[0].send_signal(signal.SIGCONT)
        for proc in waiters:
            assert next_line(proc) == 'entered'
            release(proc)
    assert not list((tmp_path / '.mml-submit-queue').glob('*.ticket'))


def test_dead_waiter_and_dead_holder_release_their_places(tmp_path):
    with ExitStack() as helpers:
        holder = helpers.enter_context(lock_helper(tmp_path))
        assert next_line(holder) == 'entered'
        abandoned = helpers.enter_context(lock_helper(tmp_path))
        assert next_line(abandoned).endswith('1 ahead')
        abandoned.kill()
        abandoned.wait(timeout=HELPER_WAIT)
        next_up = helpers.enter_context(lock_helper(tmp_path))
        assert next_line(next_up).endswith('1 ahead')
        last = helpers.enter_context(lock_helper(tmp_path))
        assert next_line(last).endswith('2 ahead')
        holder.kill()
        holder.wait(timeout=HELPER_WAIT)
        for proc in (next_up, last):
            assert next_line(proc) == 'entered'
            release(proc)
    assert not list((tmp_path / '.mml-submit-queue').glob('*.ticket'))


def test_helper_waits_for_original_mirror_lock(tmp_path):
    with lock_helper(tmp_path) as proc:
        assert next_line(proc) == 'entered'
        with (tmp_path / '.mml-submit.lock').open('a') as old_lock:
            with pytest.raises(BlockingIOError):
                fcntl.flock(old_lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        release(proc)
    with (tmp_path / '.mml-submit.lock').open('a') as old_lock:
        fcntl.flock(old_lock, fcntl.LOCK_EX)
        with lock_helper(tmp_path) as proc:
            assert next_line(proc) == 'mjs-submit: waiting for the submit lock: 1 ahead'
            fcntl.flock(old_lock, fcntl.LOCK_UN)
            assert next_line(proc) == 'entered'
            release(proc)


@pytest.fixture
def mirror(tmp_path, monkeypatch):
    source = tmp_path / 'source'
    target = tmp_path / 'share/mml.git'
    subprocess.run(['git', 'init', '-q', source], check=True)
    mjs_run.git('config', 'user.name', 'Mirror Test', cwd=source)
    mjs_run.git('config', 'user.email', 'test@example.invalid', cwd=source)
    hooks = source / '.git/hooks'
    mjs_run.git('config', 'core.hooksPath', hooks, cwd=source)
    (source / 'tools').mkdir()
    shutil.copyfile(ROOT / 'tools/check_hygiene.py', source / 'tools/check_hygiene.py')
    hook = hooks / 'pre-push'
    hook.write_text('#!/bin/sh\necho push >> .git/pushes\nexec python3 tools/check_hygiene.py --pre-push\n')
    hook.chmod(0o755)
    monkeypatch.setattr(mjs_run, 'ROOT', source)
    return source, target


def commit(source, name):
    mjs_run.git('commit', '--allow-empty', '-qm', name, cwd=source)
    return mjs_run.git('rev-parse', 'HEAD', cwd=source)


def test_mirrored_commit_gets_a_fresh_ref_without_a_push(mirror):
    source, target = mirror
    sha = commit(source, 'first')
    for name in ('one', 'two'):
        ref = 'refs/mjs/' + name
        mjs_run.publish(source, target, sha, ref)
        assert mjs_run.git('rev-parse', '--verify', ref, cwd=target) == sha
    assert (source / '.git/pushes').read_text().splitlines() == ['push']
    assert mjs_run.git('config', 'receive.shallowUpdate', cwd=target) == 'true'


@pytest.mark.parametrize('advertised', [False, True], ids=['dangling', 'advertised'])
def test_publication_repairs_a_mirror_missing_a_blob(mirror, advertised):
    source, target = mirror
    (source / 'nested').mkdir()
    (source / 'nested/value.txt').write_text('synthetic mirror data\n')
    mjs_run.git('add', 'nested/value.txt', cwd=source)
    sha = commit(source, 'nested blob')
    blob = mjs_run.git('rev-parse', f'{sha}:nested/value.txt', cwd=source)

    mjs_run.git('init', '--bare', target, cwd=source)
    shutil.copytree(source / '.git/objects', target / 'objects', dirs_exist_ok=True)
    (target / 'objects' / blob[:2] / blob[2:]).unlink()
    assert mjs_run.git('cat-file', '-t', sha, cwd=target) == 'commit'
    if advertised:
        mjs_run.git('update-ref', 'refs/mjs/older', sha, cwd=target)

    ref = 'refs/mjs/repaired'
    mjs_run.publish(source, target, sha, ref)
    assert (source / '.git/pushes').read_text().splitlines() == ['push']
    assert mjs_run.git('rev-parse', ref, cwd=target) == sha
    assert mjs_run.git('show', f'{ref}:nested/value.txt', cwd=target) == 'synthetic mirror data'


def test_new_commit_with_forbidden_history_is_refused(mirror):
    source, target = mirror
    (source / 'invented.bin').write_text('synthetic fixture')
    mjs_run.git('add', 'invented.bin', cwd=source)
    commit(source, 'forbidden extension')
    mjs_run.git('rm', 'invented.bin', cwd=source)
    sha = commit(source, 'clean tip')
    with pytest.raises(subprocess.CalledProcessError):
        mjs_run.publish(source, target, sha, 'refs/mjs/refused')
    assert subprocess.run(['git', '-C', target, 'cat-file', '-e', sha]).returncode != 0
    assert (source / '.git/pushes').read_text().splitlines() == ['push']


def test_mirrored_ancestor_still_has_to_pass_the_tip_layout_rule(mirror):
    source, target = mirror
    (source / '.team').mkdir()
    (source / '.team/invented.md').write_text('synthetic fixture')
    mjs_run.git('add', '-f', '.team/invented.md', cwd=source)
    ancestor = commit(source, 'historical layout')
    mjs_run.git('rm', '.team/invented.md', cwd=source)
    tip = commit(source, 'accepted layout')
    mjs_run.publish(source, target, tip, 'refs/mjs/accepted')
    assert mjs_run.git('cat-file', '-t', ancestor, cwd=target) == 'commit'
    with pytest.raises(subprocess.CalledProcessError):
        mjs_run.publish(source, target, ancestor, 'refs/mjs/refused')
    assert mjs_run.git('for-each-ref', '--format=%(refname)', cwd=target) == 'refs/mjs/accepted'


# --- m7-gatefarm2fix2: the portable code half's preparation submit runs no hygiene on the host ----------------------------
PREP_JOB = '261210-000000-prep00'
PREP_KEY = 'mml-codeprep-' + 'a' * 12 + '-' + 'b' * 20     # a format-2 key (portable_code.KEY)
PREP_KEY2 = 'mml-codeprep-' + 'a' * 12 + '-' + 'c' * 20


def prep_host(source, target, tmp_path, monkeypatch):
    """run.prep_submit on the REAL publication path (publish_all, published, publish, git push and its hook) with only MJS
    faked: `mjs run` returns one job per --key, as MJS does. Every other subprocess runs for real; a direct host-side
    `check_hygiene.py` call (one not made by git's pre-push hook) and every mjs call are recorded. Returns (submit, hygiene,
    mjs calls)."""
    monkeypatch.setattr(mjs_run.game_data, "STORE", tmp_path / "cold")
    (source / 'requirements.txt').write_bytes((ROOT / 'requirements.txt').read_bytes())
    monkeypatch.setattr(mjs_run, 'SHARE', target.parent)
    monkeypatch.setattr(mjs_run, 'image_tag', lambda: 'localhost/mml-job:test')
    monkeypatch.setenv('MML_CODEPREP_DIR', str(tmp_path / 'prep-base'))   # never the real /mjs/runs/mml-codeprep
    hygiene, mjs, keys, real = [], [], {}, subprocess.run

    def run(args, *a, **kw):
        argv = [str(x) for x in args]
        if argv[0] == 'mjs':
            mjs.append(argv)
            key = argv[argv.index('--key') + 1]
            assert (tmp_path / 'prep-base' / key).is_dir()                  # the output folder exists before `mjs run`
            keys.setdefault(key, PREP_JOB[:-2] + f'{len(keys):02d}')
            return subprocess.CompletedProcess(args, 0, stdout=keys[key] + '\n')
        if any(x.endswith('check_hygiene.py') for x in argv):
            hygiene.append((argv[1:], kw.get('input')))
        return real(args, *a, **kw)
    monkeypatch.setattr(mjs_run.subprocess, 'run', run)
    found = (tmp_path / 'snapshots' / ('split-' + 'c' * 64), 'd' * 64, 'split')
    return (lambda sha, key=PREP_KEY: mjs_run.prep_submit(sha, (), ['bash', '-c', 'ninja'], found, key)), hygiene, mjs


def refs_at(target, sha):
    return [line.split()[1] for line in mjs_run.git('for-each-ref', '--format=%(objectname) %(refname)', cwd=target).splitlines()
            if line.split()[0] == sha]


def test_prep_submit_on_a_warm_mirror_and_warm_key_runs_no_host_hygiene(mirror, tmp_path, monkeypatch, capsys):
    """The review's example (gatefarm2fix1 review, finding 1). Fails at 9b2e061040: published() ran
    `check_hygiene.py --pre-push` on the host for a revision the mirror already held, on every submit."""
    source, target = mirror
    (source / 'requirements.txt').write_bytes((ROOT / 'requirements.txt').read_bytes())
    mjs_run.git('add', 'requirements.txt', cwd=source)
    sha = commit(source, 'tip')
    mjs_run.publish(source, target, sha, 'refs/mjs/warm')       # warm mirror: an earlier submission pushed it
    submit_prep, hygiene, mjs = prep_host(source, target, tmp_path, monkeypatch)
    assert [submit_prep(sha), submit_prep(sha)] == [PREP_JOB, PREP_JOB]   # warm key: MJS returns the same job
    assert hygiene == []
    assert (source / '.git/pushes').read_text().splitlines() == ['push']  # the setup's one push; none by the submits
    assert len(refs_at(target, sha)) == 3                                # warm ref + one private ref per submit
    assert [m[m.index('--key') + 1] for m in mjs] == [PREP_KEY, PREP_KEY]
    assert all(m[:3] == ['mjs', 'run', '--image'] and '--portable' not in m for m in mjs)
    assert capsys.readouterr().err.splitlines()[-1] == 'mjs-submit: preparation job ' + PREP_JOB


def test_other_run_py_jobs_still_audit_a_warm_mirror_on_the_host(mirror, tmp_path, monkeypatch):
    """Neighbouring supported form: every other run.py submission (publish_all's default) keeps the host-side tip-layout
    check for a mirrored revision: exactly one call, on exactly that SHA and ref, before the ref is written."""
    source, target = mirror
    (source / 'requirements.txt').write_bytes((ROOT / 'requirements.txt').read_bytes())
    mjs_run.git('add', 'requirements.txt', cwd=source)
    sha = commit(source, 'tip')
    mjs_run.publish(source, target, sha, 'refs/mjs/warm')
    _submit, hygiene, mjs = prep_host(source, target, tmp_path, monkeypatch)
    assert mjs_run.publish_all([(source, target, sha)], 'refs/mjs/other') == 0
    assert hygiene == [([str(source / 'tools/check_hygiene.py'), '--pre-push'], f'{sha} {sha} refs/mjs/other {sha}\n')]
    assert mjs == [] and 'refs/mjs/other' in refs_at(target, sha)


def test_forbidden_layout_on_a_warm_mirror_is_left_to_the_preparation_job(mirror, tmp_path, monkeypatch):
    """A mirrored ancestor with a forbidden tip layout: the default path still refuses it on the host (no ref); the prep
    submit publishes and submits, and the preparation job's own rule (portable_code.check_layout, run by stage() before
    anything is staged) refuses it there, so nothing leaves home."""
    import portable_code
    source, target = mirror
    (source / 'requirements.txt').write_bytes((ROOT / 'requirements.txt').read_bytes())
    (source / '.team').mkdir()
    (source / '.team/invented.md').write_text('synthetic fixture')
    mjs_run.git('add', 'requirements.txt', cwd=source)
    mjs_run.git('add', '-f', '.team/invented.md', cwd=source)
    ancestor = commit(source, 'historical layout')
    mjs_run.git('rm', '-q', '.team/invented.md', cwd=source)
    tip = commit(source, 'accepted layout')
    mjs_run.publish(source, target, tip, 'refs/mjs/accepted')
    submit_prep, hygiene, mjs = prep_host(source, target, tmp_path, monkeypatch)
    with pytest.raises(subprocess.CalledProcessError):
        mjs_run.publish_all([(source, target, ancestor)], 'refs/mjs/refused')
    assert len(hygiene) == 1 and refs_at(target, ancestor) == []
    assert submit_prep(ancestor) == PREP_JOB and len(hygiene) == 1 and len(mjs) == 1
    with pytest.raises(subprocess.CalledProcessError):
        portable_code.check_layout([ancestor], source)                    # what the preparation job runs first


def test_prep_submit_on_a_cold_mirror_still_runs_the_git_pre_push_hook(mirror, tmp_path, monkeypatch):
    """The hook path: a revision missing from the mirror is a real `git push`, so git runs the pre-push hook (which runs the
    hygiene guard), never a direct host call; a forbidden history is refused by that hook and nothing is submitted."""
    source, target = mirror
    (source / 'requirements.txt').write_bytes((ROOT / 'requirements.txt').read_bytes())
    mjs_run.git('add', 'requirements.txt', cwd=source)
    sha = commit(source, 'tip')
    submit_prep, hygiene, mjs = prep_host(source, target, tmp_path, monkeypatch)
    assert submit_prep(sha) == PREP_JOB
    assert (source / '.git/pushes').read_text().splitlines() == ['push'] and hygiene == []
    assert len(refs_at(target, sha)) == 1 and len(mjs) == 1
    (source / 'invented.bin').write_text('synthetic fixture')
    mjs_run.git('add', 'invented.bin', cwd=source)
    commit(source, 'forbidden extension')
    mjs_run.git('rm', '-q', 'invented.bin', cwd=source)
    bad = commit(source, 'clean tip')
    with pytest.raises(subprocess.CalledProcessError):
        submit_prep(bad, PREP_KEY2)
    assert (source / '.git/pushes').read_text().splitlines() == ['push', 'push'] and hygiene == []
    assert subprocess.run(['git', '-C', target, 'cat-file', '-e', bad]).returncode != 0 and len(mjs) == 1


# --- m7-slmjs2 part 2: the mirror test runs outside the submit lock; the lock is only for a real push ---------------------------------
@contextmanager
def recorded_lock(log):
    log.append('lock')
    yield
    log.append('unlock')


def test_an_already_mirrored_commit_takes_no_lock(mirror, monkeypatch):
    source, target = mirror
    sha = commit(source, 'first')
    mjs_run.publish(source, target, sha, 'refs/mjs/first')
    monkeypatch.setattr(mjs_run, 'submit_lock', lambda share: pytest.fail('took the submit lock for a commit the mirror has'))
    assert mjs_run.publish_all([(source, target, sha)], 'refs/mjs/again') == 0
    assert mjs_run.git('rev-parse', 'refs/mjs/again', cwd=target) == sha
    assert (source / '.git/pushes').read_text().splitlines() == ['push']


def test_a_missing_commit_is_pushed_under_the_lock(mirror, monkeypatch):
    source, target = mirror
    old = commit(source, 'old')
    mjs_run.publish(source, target, old, 'refs/mjs/old')
    sha = commit(source, 'new')
    log = []
    monkeypatch.setattr(mjs_run, 'submit_lock', lambda share: recorded_lock(log))
    real = mjs_run.publish
    monkeypatch.setattr(mjs_run, 'publish', lambda *a: (log.append('push ' + a[2][:7]), real(*a))[1])
    # the mirrored item stays outside the lock; only the missing one is published inside it
    assert mjs_run.publish_all([(source, target, old), (source, target, sha)], 'refs/mjs/new') == 1
    assert log == ['lock', 'push ' + sha[:7], 'unlock']
    assert mjs_run.git('rev-parse', 'refs/mjs/new', cwd=target) == sha
    assert (source / '.git/pushes').read_text().splitlines() == ['push', 'push']


def test_two_racing_submitters_push_once_and_both_get_their_ref(mirror, monkeypatch):
    """Both test the mirror outside the lock before either pushes (a barrier holds them there); the first under the lock pushes,
    the second's re-test inside the lock finds the objects and only writes its ref."""
    import threading
    source, target = mirror
    commit(source, 'base')
    mjs_run.publish(source, target, mjs_run.git('rev-parse', 'HEAD', cwd=source), 'refs/mjs/base')
    sha = commit(source, 'raced')
    monkeypatch.setattr(mjs_run, 'SHARE', target.parent)
    barrier, local, real = threading.Barrier(2, timeout=30), threading.local(), mjs_run.published

    def published(*a):
        result = real(*a)
        if not getattr(local, 'seen', False):
            local.seen = True
            barrier.wait()
        return result

    monkeypatch.setattr(mjs_run, 'published', published)
    pushed, errors = [], []

    def submitter(ref):
        try:
            pushed.append(mjs_run.publish_all([(source, target, sha)], ref))
        except BaseException as error:  # noqa: BLE001 - reported below
            errors.append(error)

    threads = [threading.Thread(target=submitter, args=(f'refs/mjs/racer{i}',), daemon=True) for i in (1, 2)]
    for t in threads:
        t.start()
    for t in threads:
        ready_clock.join(t, "a racing submitter")
    assert not errors and pushed == [1, 1]          # both found it missing outside the lock
    assert (source / '.git/pushes').read_text().splitlines() == ['push', 'push']   # base + one push of the raced commit
    for i in (1, 2):
        assert mjs_run.git('rev-parse', f'refs/mjs/racer{i}', cwd=target) == sha


def test_submit_pins_submodule_and_releases_lock_before_mjs(mirror, monkeypatch):
    source, target = mirror
    (source / 'requirements.txt').write_text('')
    mjs_run.git('add', 'requirements.txt', cwd=source)
    pin = commit(source, 'dependency')
    mjs_run.git('clone', '-q', source, source / 'pinned', cwd=source)
    mjs_run.git('update-index', '--add', '--cacheinfo', f'160000,{pin},pinned', cwd=source)
    sha = commit(source, 'pin a submodule')
    git = mjs_run.git
    monkeypatch.setattr(mjs_run, 'git', lambda *args, cwd=source: git(*args, cwd=cwd))
    monkeypatch.setattr(mjs_run, 'SHARE', target.parent)
    monkeypatch.setattr(mjs_run, 'image_tag', lambda: 'synthetic')
    monkeypatch.setattr(mjs_run, 'game_options', lambda sha: ['--game-data'])
    monkeypatch.setattr(mjs_run.verdicts, 'publish_rev', lambda *_: (None, []))
    real_run = subprocess.run

    def fake_mjs(args, **kwargs):
        if args[:2] != ['mjs', 'run']:
            return real_run(args, **kwargs)
        with (target.parent / '.mml-submit.lock').open('a') as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        assert args[-2:] == [sha, 'true']
        return subprocess.CompletedProcess(args, 0)

    monkeypatch.setattr(subprocess, 'run', fake_mjs)
    assert mjs_run.main([sha, '-d', '-c', '1', '-m', '1G', '-t', '1m', '--key', 'synthetic', '--', 'true']) == 0
    ref = git('for-each-ref', '--format=%(refname)', cwd=target)
    assert ref.startswith('refs/mjs/')
    assert git('rev-parse', ref, cwd=target) == sha
    assert git('for-each-ref', '--format=%(refname) %(objectname)', cwd=target.parent / 'mml-submodules/pinned.git') == (
        f'refs/tags/pin-{pin} {pin}')


# --- m7-evidsnap1: `--servbot-snapshot` (Servbot tasks + tips for namepreflight in an MJS job) ------------------------------------
TASKS_JSON = '[{"id": "mml-m7-x-r1", "state": "running"}]'
TIPS_JSON = '[{"id": "t1", "state": "merged", "rev": "abc", "tasks": [], "fixes": []}]'


def snapshot_submit(mirror, monkeypatch, tmp_path, servbot_out):
    """Submit with --servbot-snapshot against a fake Servbot (SERVBOT_OUT: argv tuple -> (rc, stdout)) and a fake mjs;
    returns (exit, the Servbot commands run, the mjs argv or None, the verdict store)."""
    source, target = mirror
    (source / 'requirements.txt').write_text('')
    mjs_run.git('add', 'requirements.txt', cwd=source)
    sha = commit(source, 'snapshot')
    git = mjs_run.git
    monkeypatch.setattr(mjs_run, 'git', lambda *args, cwd=source: git(*args, cwd=cwd))
    store = tmp_path / 'verdicts'
    monkeypatch.setattr(mjs_run.verdicts, 'STORE', store)
    monkeypatch.setattr(mjs_run, 'SHARE', target.parent)
    monkeypatch.setattr(mjs_run, 'image_tag', lambda: 'synthetic')
    monkeypatch.setattr(mjs_run, 'game_options', lambda sha: ['--game-data'])
    monkeypatch.setattr(mjs_run.verdicts, 'publish_rev', lambda *_: (None, []))
    real_run = subprocess.run
    seen = {'servbot': [], 'mjs': None}

    def fake(args, **kwargs):
        if args[:1] == ['servbot']:
            seen['servbot'].append(tuple(args))
            rc, out = servbot_out[tuple(args)]
            return subprocess.CompletedProcess(args, rc, out, 'boom' if rc else '')
        if args[:1] == ['mjs']:
            seen['mjs'] = args
            return subprocess.CompletedProcess(args, 0)
        return real_run(args, **kwargs)

    monkeypatch.setattr(subprocess, 'run', fake)
    code = mjs_run.main([sha, '--servbot-snapshot', '-d', '-c', '1', '-m', '1G', '-t', '1m', '--key', 'k', '--', 'true'])
    return code, seen['servbot'], seen['mjs'], store


LS = ('servbot', 'ls', '--all', '--json')
TIP_LS = ('servbot', 'tip', 'ls', '--all', '--json')


def test_servbot_snapshot_captures_publishes_and_names_both_lists(mirror, monkeypatch, tmp_path):
    import hashlib
    code, cmds, mjs, store = snapshot_submit(mirror, monkeypatch, tmp_path, {LS: (0, TASKS_JSON), TIP_LS: (0, TIPS_JSON)})
    assert code == 0 and cmds == [LS, TIP_LS]
    env = dict(mjs[i + 1].split('=', 1) for i, v in enumerate(mjs) if v == '-e')
    assert '--servbot-snapshot' not in mjs and set(env) == {'MML_SERVBOT_TASKS', 'MML_SERVBOT_TIPS', 'MML_SERVBOT_CAPTURED'}
    for name, text in (('MML_SERVBOT_TASKS', TASKS_JSON), ('MML_SERVBOT_TIPS', TIPS_JSON)):
        path = Path(env[name])
        assert path.parent == store / 'servbot' and path.read_text() == text          # bytes unchanged
        assert path.name == hashlib.sha256(text.encode()).hexdigest() + '.json'      # content-addressed
        assert not os.access(path, os.W_OK) or os.geteuid() == 0                      # write-once (read-only)
    assert env['MML_SERVBOT_CAPTURED'].endswith('Z')
    # a second submit of the same data reuses the same objects
    code, _cmds, mjs2, _store = snapshot_submit(mirror, monkeypatch, tmp_path, {LS: (0, TASKS_JSON), TIP_LS: (0, TIPS_JSON)})
    assert code == 0 and [v for v in mjs2 if 'TASKS=' in v] == [v for v in mjs if 'TASKS=' in v]


@pytest.mark.parametrize('outs', [
    {LS: (1, ''), TIP_LS: (0, TIPS_JSON)},
    {LS: (0, TASKS_JSON), TIP_LS: (3, '')},
    {LS: (0, 'not json'), TIP_LS: (0, TIPS_JSON)},
    {LS: (0, TASKS_JSON), TIP_LS: (0, '{"id": "t1"}')},
], ids=['tasks-exit', 'tips-exit', 'tasks-not-json', 'tips-not-list'])
def test_servbot_snapshot_failure_is_exit_2_and_nothing_submitted(mirror, monkeypatch, tmp_path, outs, capsys):
    code, _cmds, mjs, _store = snapshot_submit(mirror, monkeypatch, tmp_path, outs)
    assert code == 2 and mjs is None
    assert '--servbot-snapshot failed' in capsys.readouterr().err


def test_without_the_option_no_servbot_and_no_snapshot_env(mirror, monkeypatch):
    source, target = mirror
    (source / 'requirements.txt').write_text('')
    mjs_run.git('add', 'requirements.txt', cwd=source)
    sha = commit(source, 'plain')
    git = mjs_run.git
    monkeypatch.setattr(mjs_run, 'git', lambda *args, cwd=source: git(*args, cwd=cwd))
    monkeypatch.setattr(mjs_run, 'SHARE', target.parent)
    monkeypatch.setattr(mjs_run, 'image_tag', lambda: 'synthetic')
    monkeypatch.setattr(mjs_run, 'game_options', lambda sha: ['--game-data'])
    monkeypatch.setattr(mjs_run.verdicts, 'publish_rev', lambda *_: (None, []))
    real_run = subprocess.run
    seen = []

    def fake(args, **kwargs):
        if args[:1] == ['servbot']:
            pytest.fail('servbot called without --servbot-snapshot')
        if args[:1] == ['mjs']:
            seen.append(args)
            return subprocess.CompletedProcess(args, 0)
        return real_run(args, **kwargs)

    monkeypatch.setattr(subprocess, 'run', fake)
    assert mjs_run.main([sha, '-d', '-c', '1', '-m', '1G', '-t', '1m', '--key', 'k', '--', 'true']) == 0
    assert not any('MML_SERVBOT' in v for v in seen[0])


def test_servbot_snapshot_refused_on_portable_kinds():
    with pytest.raises(ValueError, match='nonportable route only'):
        mjs_run.main(['HEAD', '--servbot-snapshot', '--kind', 'pytest', '--portable', '--', 'x'])


# --- m7-smalltools20a: a test job carries MJS's mjswake.py ------------------------------------------------------------------------

def wait_repo(tmp_path, monkeypatch, body):
    """(a revision whose WAIT_LOOKUP is BODY (None: it has none), mjswake.py) with run.py reading that repository."""
    import gate
    repo, script = tmp_path / 'repo', tmp_path / 'mjswake.py'
    repo.mkdir()
    script.write_text('# the other project\n')
    mjs_run.git('init', '-q', cwd=repo)
    if body is not None:
        (repo / 'tests').mkdir()
        (repo / mjs_run.WAIT_LOOKUP).write_text(body)
        mjs_run.git('add', '-A', cwd=repo)
    monkeypatch.setattr(mjs_run, 'ROOT', repo)
    real = mjs_run.git                      # its default folder was bound to this checkout
    monkeypatch.setattr(mjs_run, 'git', lambda *a, cwd=repo: real(*a, cwd=cwd))
    monkeypatch.setattr(gate, 'WAKE', str(script))
    return commit(repo, 'x'), script


@pytest.mark.parametrize('command, sent', [
    (['bash', '-c', '.venv/bin/python -m pytest -q tests/test_a.py'], True),
    (['bash', '-c', 'MERGETESTS_CAP=1 make mergetests-range BASE=x'], True),
    (['bash', 'tools/orch/mjs_checks.sh', 'merge', 'x'], True),
    (['make', 'check'], False)])
def test_a_test_job_gets_the_wait_script(tmp_path, monkeypatch, command, sent):
    sha, script = wait_repo(tmp_path, monkeypatch, 'MJSWAKE_SCRIPT')
    assert mjs_run.wait_script_input(sha, command) == (['--input', str(script)] if sent else [])


def test_an_older_revision_submits_as_before(tmp_path, monkeypatch, capsys):
    sha, _script = wait_repo(tmp_path, monkeypatch, 'MJS_INPUTS')
    assert mjs_run.wait_script_input(sha, ['pytest']) == [] and capsys.readouterr().err == ''


@pytest.mark.parametrize('body, rev', [(None, None), ('MJSWAKE_SCRIPT', '1' * 40)])
def test_a_conftest_git_cannot_read_is_said(tmp_path, monkeypatch, capsys, body, rev):
    sha, _script = wait_repo(tmp_path, monkeypatch, body)
    assert mjs_run.wait_script_input(rev or sha, ['pytest']) == []
    assert f'tests/conftest.py not read at {rev or sha} (git exit 128' in capsys.readouterr().err


def test_a_host_without_the_wait_script_says_so(tmp_path, monkeypatch, capsys):
    sha, script = wait_repo(tmp_path, monkeypatch, 'MJSWAKE_SCRIPT')
    script.unlink()
    assert mjs_run.wait_script_input(sha, ['pytest']) == []
    assert str(script) in capsys.readouterr().err


def test_the_submit_passes_the_wait_script_and_the_test_looks_for_it(tmp_path, monkeypatch):
    """The gate's own job line at this checkout's conftest."""
    import gate
    sha, script = wait_repo(tmp_path, monkeypatch, (Path(__file__).parent / 'conftest.py').read_text())
    (tmp_path / 'repo/requirements.txt').write_text('')
    mjs_run.git('add', '-A', cwd=tmp_path / 'repo')
    sha = commit(tmp_path / 'repo', 'pins')
    monkeypatch.setattr(mjs_run, 'image_tag', lambda: 'synthetic')
    monkeypatch.setattr(mjs_run, 'game_options', lambda _sha: ['--portable', '--game-data'])
    monkeypatch.setattr(mjs_run, 'publish_all', lambda *_a, **_k: 0)
    monkeypatch.setattr(mjs_run.verdicts, 'publish_rev', lambda *_: (None, []))
    seen = []
    monkeypatch.setattr(mjs_run, 'timed_submit', lambda args, *_a, **_k: seen.append(args) or (1, '', False))
    for checks in ([('pytest', gate.pytest_cmd([mjs_run.WAIT_TEST]))], [('make check', gate.MAKE_CHECK)]):
        argv = gate.run_argv('tip', 'm7-x-r1', sha, gate.script(checks))
        assert mjs_run.main(argv[2:]) == 1
    with_tests, without = (a[:a.index('--')] for a in seen)
    assert with_tests[with_tests.index('--input') + 1] == str(script) and script.name == 'mjswake.py'
    assert '--input' not in without
