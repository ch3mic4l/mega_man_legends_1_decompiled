"""tools/orch/status.py: the orchestrator's one-call digest, on synthetic fixtures (no live Servbot, Herdr or MJS)."""
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FIX = ROOT / 'tests/fixtures/orch_status'
NOW = '1796745000'


def run(*extra, orch=FIX / 'orch', **sources):
    files = {'tasks': 'tasks.json', 'tips': 'tips.json', 'herdr': 'agents.json', 'mjs': 'mjs.json'}
    files.update(sources)
    args = [sys.executable, str(ROOT / 'tools/orch/status.py'), '--orch', str(orch), '--now', NOW]
    for name, file in files.items():
        args += [f'--{name}-json', str(FIX / file)]
    result = subprocess.run(args + list(extra), capture_output=True, text=True, env={**os.environ, 'TZ': 'UTC'})
    assert result.returncode == 0, result.stderr
    return result.stdout


def test_digest_on_fixtures():
    out = run()
    assert out.splitlines()[0].startswith('status 2026-')
    expected = [
        'gate: last pushed 41 (bbbbbbbbbb, 2026-12-02 11:00); next gate 42',
        '  merged since, not pushed: lane4 as dddddddddd',
        'tips open: 1',
        '  t41 lane3 waiting 15m: test j7 is running [m7-done-r1] 0123456789',
        '  claude-opus-5-5    code   1/1/0/0',
        '  gpt-6.1-sol        code   0/0/1/0',
        '  gpt-6.1-sol        review 0/0/0/1',
        '  parked: m7-beta-r1 10m',
        '  failed in the last 24 h: m7-old-r1',
        'panes busy 1:',
        '  mml-coder2 m7-alpha-r1 (claude-opus-5-5, 60m)',
        'panes idle 2: mml-coder3 (claude), mml-reviewer2 (codex, herdr working)',
        'mjs active jobs of open tasks: 2 (other active jobs: 1)',
        '  J1 running 2m mml-alpha-check -> m7-alpha-r1',
        '  J3 queued 1m nightly -> m7-beta-r1',
    ]
    lines = out.splitlines()
    for line in expected:
        assert line in lines, (line, out)
    # Closed tasks, old failures, other projects' panes, finished jobs and look-alike names stay out.
    for absent in ('m7-older-r1', 'mml-orchestrator', 'other-project', 'J4', 'alphabet'):
        assert absent not in out
    wake = next(line for line in lines if line.startswith('wakes unread:'))
    assert 'wake 3 (FINISHED 2, TIP READY 1)' in wake
    assert 'automerge unparsed' in wake  # a broken queue file is never a count
    assert len(out.encode()) < 2048


def test_digest_never_drains_the_wake_queue():
    before = (FIX / 'orch/wake-unread.json').read_bytes()
    run()
    assert (FIX / 'orch/wake-unread.json').read_bytes() == before


def test_missing_and_unparsable_sources_are_named_not_counted(tmp_path):
    (tmp_path / 'merge.log').write_text('no gate lines here\n')
    out = run(orch=tmp_path, tasks='absent.json', herdr='orch/wake-unread.json', tips='orch/merge.log')
    assert 'gate: unparsed:' in out
    assert 'tasks: unavailable:' in out
    assert 'panes: unparsed:' in out
    assert 'wakes unread: wake 0 (no queue file); automerge 0 (no queue file)' in out
    assert 'tips: unparsed:' in out
    assert 'mjs active jobs of open tasks: 0 (other active jobs: 3)' in out  # no task list: no job is matched


def test_help_runs_without_sources():
    result = subprocess.run([sys.executable, str(ROOT / 'tools/orch/status.py'), '--help'], capture_output=True, text=True)
    assert result.returncode == 0 and 'digest' in result.stdout
