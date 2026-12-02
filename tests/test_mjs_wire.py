"""MJS command adapter protocol, synthetic inputs only; no scheduler or game data."""
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import tip_test as tip
import suite


@pytest.fixture
def fake(tmp_path, monkeypatch):
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    cli = bin_dir / 'mjs'
    cli.write_text('''#!/usr/bin/env python3
import json, os, pathlib, sys
args=sys.argv[1:]
p=pathlib.Path(os.environ['FAKE_RECORD'])
r=json.loads(p.read_text()) if p.exists() else {}
if args[0]=='run':
    key=args[args.index('--key')+1]
    if r and r['key'] != key: sys.exit(9)
    r=dict(id='261201-123456-abcdef',key=key,state=os.environ.get('FAKE_STATE','done'),exit=int(os.environ.get('FAKE_EXIT','0')),reason=os.environ.get('FAKE_REASON',''))
    p.write_text(json.dumps(r))
    print(r['id'])
elif args[0]=='status': print(json.dumps(r))
elif args[0]=='wait': sys.exit(int(os.environ.get('FAKE_WAIT','0')))
elif args[0]=='logs': print('synthetic retained log')
else: sys.exit(8)
''')
    cli.chmod(0o755)
    helper = tmp_path / 'tools/mjs/run.py'
    helper.parent.mkdir(parents=True)
    helper.write_text("import subprocess,sys\na=sys.argv[1:];sys.exit(subprocess.call(['mjs','run',*a[1:]]))\n")
    monkeypatch.setenv('PATH', str(bin_dir) + os.pathsep + os.environ['PATH'])
    monkeypatch.setenv('FAKE_RECORD', str(tmp_path / 'record'))
    monkeypatch.setattr(tip, 'ROOT', tmp_path)
    return tmp_path


@pytest.mark.parametrize('state,exit_code,reason,expected', [
    ('done',0,'',0), ('failed',1,'exit code 1',1), ('failed',124,'timeout',1),
    ('cancelled',0,'cancelled',1), ('lost',0,'lost',1), ('running',0,'',2),
    ('done',1,'contradiction',1),
])
def test_launch_and_check_fake_mjs(fake, monkeypatch, capsys, state, exit_code, reason, expected):
    monkeypatch.setenv('FAKE_STATE', state)
    monkeypatch.setenv('FAKE_EXIT', str(exit_code))
    monkeypatch.setenv('FAKE_REASON', reason)
    monkeypatch.setenv('FAKE_WAIT', '124' if state == 'running' else '0')
    assert tip.launch('a'*40, ['check','pc-test'], wait=1) == expected
    out = fake / 'out'
    out.write_text(capsys.readouterr().out)
    # No waiter exit file exists: scheduler record supplies the verdict.
    assert tip.check('a'*40, ['check','pc-test'], out) == expected
    # Repeated checks have no side effects (no notifications are installed).
    assert tip.check('a'*40, ['check','pc-test'], out) == expected


def test_relaunch_reattaches_after_dead_waiter(fake, capsys):
    targets = ['check', 'pc-check', 'pc-test']
    assert tip.launch('b'*40, targets, wait=1) == 0
    record = (fake / 'record').read_text()
    capsys.readouterr()
    assert tip.launch('b'*40, targets, wait=1) == 0
    assert (fake / 'record').read_text() == record
    assert '261201-123456-abcdef' in capsys.readouterr().out


def test_checker_rejects_wrong_revision_or_steps(fake, capsys):
    tip.launch('c'*40, ['check'], wait=1)
    out = fake / 'out'
    out.write_text(capsys.readouterr().out)
    with pytest.raises(ValueError, match='key'):
        tip.check('c'*40, ['pc-test'], out)
    with pytest.raises(ValueError, match='no retained'):
        tip.check('d'*40, ['check'], out)


def test_no_submission_for_unknown_steps():
    for value in ['', 'pc-test;touch /bad', 'pc-test-farm']:
        with pytest.raises(ValueError):
            tip.steps(value)


def test_suite_refuses_dirty_tree(tmp_path, monkeypatch):
    subprocess.run(['git','init',str(tmp_path)],check=True,capture_output=True)
    (tmp_path/'uncommitted').write_text('synthetic')
    monkeypatch.setattr(suite,'ROOT',tmp_path)
    monkeypatch.setattr(suite,'launch',lambda *a: pytest.fail('submitted dirty work'))
    assert suite.main(['pc-test']) == 2
