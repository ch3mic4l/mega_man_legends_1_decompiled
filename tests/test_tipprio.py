"""Synthetic MJS argv and scheduler time, including t918's long build queue."""
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools/mjs'), str(ROOT / 'tools/pc')]
import suite
import tip_test as tip
import functest_mjs as binary

REV = 'a' * 40
JOB = '261212-123456-abcdef'
GROUP = 'g' + JOB


def priority(argv):
    return argv[argv.index('--priority') + 1] if '--priority' in argv else None


def test_tip_halves_and_host_batches():
    _, halves, _ = tip.plan(REV, ['check', 'pc-check', 'pc-test', 'pc-san-test'], 0,
                            (Path('/invented'), 'b' * 64, 'split'))
    assert {h: priority(args) for h, _, args in halves} == {'home': '50', 'code': '50'}
    calls = []
    def capture(args, **kw):
        calls.append(args)
        return subprocess.CompletedProcess(args, 0, '')
    for target in tip.FUNCTEST:
        tip.host_functest(target, capture)
    assert all(priority(args) == '50' for args in calls)


def test_single_tip(monkeypatch):
    calls = []
    def submit(args, key, **kw):
        calls.append(args)
        return subprocess.CompletedProcess(args, 1, '')
    monkeypatch.setattr(tip.mjs_submit, 'submit', submit)
    with pytest.raises(ValueError, match='submission failed'):
        tip.launch_single(REV, ['check'])
    assert priority(calls[0]) == '50'


@pytest.mark.parametrize('requested', [None, 50])
def test_build_and_both_map_routes(tmp_path, monkeypatch, requested):
    calls = []
    def capture(args, *a, **kw):
        calls.append(args)
        return subprocess.CompletedProcess(args, 0, GROUP + '\n')
    monkeypatch.setattr(binary.mjs_host, 'require_caller', lambda *_: None)
    monkeypatch.setattr(binary, 'RUNS', tmp_path)
    monkeypatch.setattr(binary.codesnap, 'code_only_available', lambda *_: True)
    monkeypatch.setattr(binary.mjs_submit, 'submit', capture)
    monkeypatch.setattr(binary, 'portable_command', lambda *_: ['fake'])
    monkeypatch.setattr(subprocess, 'run', capture)
    opts = {} if requested is None else {'priority': requested}
    with pytest.raises(ValueError, match='unconfirmed'):
        binary.build_binary(REV, san=False, timeout=10, **opts)
    binary.submit_portable(REV, tmp_path / 'plain', ['x'], cpus=1, timeout=10, key='a', **opts)
    suite.submit_map(REV, ['echo', '{}'], ['x'], key='b', **opts)
    # none requested: the run.py build and suite's run.py --map leave it to run.py; the direct `mjs map` of the portable batch
    # takes lane6's default 40 itself (m7-mjsdefprio1: mjs_priority.with_default)
    assert [priority(args) for args in calls] == ([None, '40', None] if requested is None else ['50'] * 3)


@pytest.mark.parametrize('queue,runtime,error', [(90, 2, None), (121, 1, 'queue wait cap exhausted'),
                                                  (0, 40, 'deadline')])
def test_map_clock(monkeypatch, queue, runtime, error):
    now = [1000.]
    cancelled = []
    monkeypatch.setenv('MML_MJS_QUEUE_WAIT_CAP', '120')
    monkeypatch.setattr(time, 'time', lambda: now[0])
    def result(group):
        elapsed = now[0] - 1000
        done = elapsed >= queue + runtime
        state = 'done' if done else 'running' if elapsed >= queue else 'starting'
        jobs = [dict(state=state, started=None if elapsed < queue else 1000 + queue,
                     submitted=1000, ended=now[0] if done else None)]
        if not done:
            jobs.append(dict(state='queued', started=None, submitted=1000))
        return dict(finished=done, jobs=jobs)
    def run(args, **kw):
        if args[1] == 'cancel':
            cancelled.append(args[-1])
        else:
            assert args[1] == 'wait'
            now[0] = min(now[0] + float(args[args.index('--timeout') + 1]), 1000 + queue + runtime)
        return subprocess.CompletedProcess(args, 0 if result(GROUP)['finished'] else 124)
    monkeypatch.setattr(subprocess, 'run', run)
    monkeypatch.setattr(suite, 'group_result', result)
    if error:
        with pytest.raises(ValueError, match=error):
            suite.wait_group(GROUP, 10)
        assert cancelled == [GROUP]
    else:
        assert suite.wait_group(GROUP, 10)['finished']
        assert not cancelled
