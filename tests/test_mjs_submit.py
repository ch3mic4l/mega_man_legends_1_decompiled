"""tools/mjs/submit.py: the shared keyed submit timeout and its one same-key retry. Synthetic only: a fake run.py, no MJS."""
import json
import os
from pathlib import Path
import subprocess
import sys
from unittest.mock import Mock

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import submit  # noqa: E402
import suite  # noqa: E402
import tip_test as tip  # noqa: E402

JOB = '261202-201500-abcdef'


@pytest.fixture
def fake_run(tmp_path, monkeypatch):
    """A fake tools/mjs/run.py under a fake ROOT: it records each call's arguments, sleeps for the first
    $FAKE_SLOW calls (past the tiny test timeout), then prints a job id (or a map group) the way MJS does."""
    calls = tmp_path / 'calls.jsonl'
    helper = tmp_path / 'tools/mjs/run.py'
    helper.parent.mkdir(parents=True)
    helper.write_text(f'''import json, os, pathlib, sys, time
calls = pathlib.Path({str(calls)!r})
with calls.open('a') as f:
    f.write(json.dumps(sys.argv[1:]) + '\\n')
if len(calls.read_text().splitlines()) <= int(os.environ.get('FAKE_SLOW', '0')):
    time.sleep(30)
if sys.argv[1] == '--map':
    print('g{JOB}')
    print('{JOB}', sys.argv[-1])
else:
    print('{JOB}')
''')
    monkeypatch.setenv(submit.TIMEOUT_ENV, '1')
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
