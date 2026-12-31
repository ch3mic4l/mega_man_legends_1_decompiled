"""Synthetic scheduler controls for gate preparation retries and resumable submissions."""
import fcntl
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
# gate.py adds its own ROOT's folders; a test that points ROOT at a made-up repository needs the real ones here, whatever ran before it
sys.path.insert(0, str(ROOT / 'tools' / 'pc' / 'win'))
sys.path.insert(0, str(ROOT / 'tools' / 'pc'))
sys.path.insert(0, str(ROOT / 'tools' / 'mjs'))
import gate
import gateplan
import run as runner
from test_gate_portable import fake_host, R


@pytest.mark.parametrize('state', ['failed', 'cancelled', 'lost', 'done', 'running'])
def test_keyed_preparation_requeues_only_failed_states(tmp_path, monkeypatch, state):
    calls, snap = fake_host(tmp_path, monkeypatch)
    old_run = runner.subprocess.run
    seen = {}

    def scheduler(args, **kw):
        if args[:2] != ['mjs', 'run']:
            return old_run(args, **kw)
        calls.append(list(args))
        key = args[args.index('--key') + 1]
        if key not in seen:
            seen[key] = 'prep-old'
        elif '--rerun-failed' in args and state in ('failed', 'cancelled', 'lost'):
            seen[key] = 'prep-retry'
        return subprocess.CompletedProcess(args, 0, stdout=seen[key] + '\n')

    monkeypatch.setattr(runner.subprocess, 'run', scheduler)
    found = snap, 'd' * 64, 'split'
    key = runner.portable_code.prep_key(R, [], ['true'], snap, found[1], runner.image_tag())
    assert runner.prep_submit(R, [], ['true'], found, key) == 'prep-old'
    second = runner.prep_submit(R, [], ['true'], found, key)
    assert second == ('prep-retry' if state in ('failed', 'cancelled', 'lost') else 'prep-old')


def fake_gate(tmp_path, monkeypatch, kind='tip'):
    monkeypatch.setattr(gate, 'ROOT', tmp_path)
    monkeypatch.setattr(gate, 'git', lambda *a, **k: R if a[0] == 'rev-parse' else '')
    monkeypatch.setattr(gate, 'changed', lambda *a: [])
    monkeypatch.setattr(gate, 'deleted', lambda *a: [])
    monkeypatch.setattr(gate, 'other_tips', lambda *a: [])
    monkeypatch.setattr(gate, 'publish_tips', lambda tips: tips)
    monkeypatch.setattr(gate, 'plan', lambda *a: (
        [('home', [('make check', 'true')]), ('code', [('make pc-check', 'true')])], 'split'))
    calls, prepared = [], []
    ready = [False]

    def prepare(sha, opts, cmd, refs):
        prepared.append((sha, opts, cmd, refs))
        return dict(job='prep-job', sha=sha)

    def finish(pending):
        assert ready[0], '--no-wait waited on unfinished prep'
        calls.append(pending['job'])
        print('code-job')
        return 0

    monkeypatch.setattr(runner, 'code_portable_prepare', prepare)
    monkeypatch.setattr(runner, 'code_portable_finish', finish)

    def run(args, **kw):
        if args[:2] == ['git', 'merge-base']:
            return subprocess.CompletedProcess(args, 0)
        assert '--game-data' in args and '--home-only' not in args
        calls.append('home')
        return subprocess.CompletedProcess(args, 0, stdout='home-job\n')

    monkeypatch.setattr(gate.subprocess, 'run', run)
    args = ['--task', 'mml-m7-synthetic-r1', '--kind', kind, '--base', R, '--priority', '50', '--no-wait']
    return args, calls, prepared, ready


def test_snapshot_disappears_after_planning(tmp_path, monkeypatch):
    prepare, finish = runner.code_portable_prepare, runner.code_portable_finish
    args, calls, _, _ = fake_gate(tmp_path, monkeypatch)
    monkeypatch.setattr(runner, 'code_portable_prepare', prepare)
    monkeypatch.setattr(runner, 'code_portable_finish', finish)
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *_: None)

    def submit(sha, opts, command, **kw):
        assert sha == R and kw['fallback'] and '-d' in opts
        calls.append('plain')
        print('plain-job')
        return 0

    monkeypatch.setattr(runner, 'submit_image', submit)
    assert gate.main(args) == 0
    path, = (tmp_path / '.team/gate-plans').glob('*.json')
    plan = gateplan.load(path)
    assert plan['complete'] and plan['halves'][1]['job'] == 'plain-job'
    assert gate.main(['--finish', str(path)]) == 0
    assert calls == ['home', 'plain']


@pytest.mark.parametrize('kind', ['tip', 'final'])
def test_no_wait_returns_before_prep_and_finish_is_idempotent(tmp_path, monkeypatch, capsys, kind):
    args, calls, prepared, ready = fake_gate(tmp_path, monkeypatch, kind)
    assert gate.main(args) == 0
    assert calls == ['home'] and len(prepared) == 1
    assert '--priority' in prepared[0][1]
    path, = (tmp_path / '.team/gate-plans').glob('*.json')
    before = gateplan.load(path)
    assert not before['complete'] and before['halves'][1]['preparation']['job'] == 'prep-job'
    assert gate.verdict(path, lambda job: (None, '')) == 2
    assert f'{tmp_path}/.venv/bin/python {tmp_path}/tools/mjs/gate.py --finish {path}' in capsys.readouterr().out
    ready[0] = True
    assert gate.main(['--finish', str(path)]) == 0
    finished = gateplan.load(path)
    assert finished['complete'] and [h['job'] for h in finished['halves']] == ['home-job', 'code-job']
    assert gate.main(['--finish', str(path)]) == 0
    assert gate.main(args) == 0
    assert calls == ['home', 'prep-job'] and len(prepared) == 1
    assert gateplan.load(path) == finished

    def fetch(job):
        h = next(h for h in finished['halves'] if h['job'] == job)
        log = gateplan.header(finished['plan'], finished['task'], kind, R, h['half']) + '\n'
        log += ''.join(f'gate: {name}: PASS\n' for name in h['checks']) + 'gate: 1/1 passed\n'
        return dict(id=job, key=h['key'], state='done', exit=0), log

    assert gate.verdict(path, fetch) == 0
    h = finished['halves'][1]
    h['job'] = 'home-job'
    gateplan.save(finished, path)
    assert gate.verdict(path, fetch) != 0


def test_failed_finish_preserves_plan_and_can_resume(tmp_path, monkeypatch, capsys):
    args, calls, prepared, ready = fake_gate(tmp_path, monkeypatch)
    assert gate.main(args) == 0
    path, = (tmp_path / '.team/gate-plans').glob('*.json')
    finish = runner.code_portable_finish
    monkeypatch.setattr(runner, 'code_portable_finish', lambda pending: 2)
    assert gate.main(['--finish', str(path)]) == 2
    assert 'MJS GAP:' in capsys.readouterr().err
    assert not gateplan.load(path)['complete']
    assert gate.main(args) == 0  # refresh keyed prep; retain the home half
    assert len(prepared) == 2 and calls == ['home']
    ready[0] = True
    monkeypatch.setattr(runner, 'code_portable_finish', finish)
    assert gate.main(['--finish', str(path)]) == 0
    assert calls == ['home', 'prep-job']


def test_no_wait_does_not_wait_on_another_finisher(tmp_path, monkeypatch):
    args, calls, prepared, _ready = fake_gate(tmp_path, monkeypatch)
    assert gate.main(args) == 0
    path, = (tmp_path / '.team/gate-plans').glob('*.json')
    with path.with_suffix('.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        assert gate.main(args) == 0
        assert gate.submit_saved(path, defer=True) == 0
    assert calls == ['home'] and len(prepared) == 1
