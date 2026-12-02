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
elif args[0]=='map':
    r=dict(group='g261201-123456-abcdef',finished=True,jobs=[dict(id='261201-123456-abcdef',state='done',exit=0,item=args[-1])])
    p.write_text(json.dumps(r))
    print(r['group'])
    print('261201-123456-abcdef', args[-1])
elif args[0]=='result': print(json.dumps(r))
elif args[0]=='status': print(json.dumps(r))
elif args[0]=='wait': sys.exit(int(os.environ.get('FAKE_WAIT','0')))
elif args[0]=='logs': print('synthetic retained log')
else: sys.exit(8)
''')
    cli.chmod(0o755)
    helper = tmp_path / 'tools/mjs/run.py'
    helper.parent.mkdir(parents=True)
    helper.write_text("import subprocess,sys\na=sys.argv[1:];mode=a.pop(0) if a[0]=='--map' else 'run';sys.exit(subprocess.call(['mjs',mode.lstrip('-'),*a[1:]]))\n")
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


@pytest.mark.parametrize('record,expected', [
    ({'reason':'timeout','exit':124}, True), ({'exit':137},True),
    ({'state':'lost'},True), ({'reason':'exit code 1','exit':1},False),
])
def test_batch_retry_policy(record, expected):
    assert suite.retryable(record) == expected


def test_reachability_uses_online_container_hosts(monkeypatch):
    monkeypatch.setattr(suite.subprocess, 'run', lambda *a, **k: subprocess.CompletedProcess(a,0,'HOST STATE RUNTIME\nbox online podman 0/8\n'))
    assert suite.reachable()
    monkeypatch.setattr(suite.subprocess, 'run', lambda *a, **k: subprocess.CompletedProcess(a,0,'box offline docker 0/8\nwin online native 0/8\n'))
    assert not suite.reachable()


@pytest.mark.parametrize('interruption', [KeyboardInterrupt, subprocess.TimeoutExpired])
def test_group_wait_interruption_cancels_only_its_group(monkeypatch, interruption):
    calls = []
    group = 'g261201-123456-abcdef'
    def run(args, **kwargs):
        calls.append(args)
        if args[1] == 'wait':
            if interruption is KeyboardInterrupt:
                raise KeyboardInterrupt
            raise subprocess.TimeoutExpired(args, 1)
        return subprocess.CompletedProcess(args, 0)
    monkeypatch.setattr(suite.subprocess, 'run', run)
    with pytest.raises(interruption):
        suite.wait_group(group, 1)
    assert calls[-1] == ['mjs', 'cancel', '--wait', '--timeout', '60', group]
    assert len(calls) == 2


@pytest.fixture
def ff(monkeypatch, tmp_path):
    sys.path.insert(0, str(ROOT / 'tools/pc'))
    import functest_farm
    monkeypatch.setattr(functest_farm.fp, 'discover', lambda *a, **k: (['Alpha','Beta'],None))
    monkeypatch.setattr(functest_farm.fp, 'confine_times', lambda *a: tmp_path / 'times')
    monkeypatch.setattr(functest_farm.fp, 'load_times', lambda *a: {})
    monkeypatch.setattr(suite, 'committed', lambda *a: 'a'*40)
    monkeypatch.setattr(suite, 'reachable', lambda: True)
    monkeypatch.delenv('MJS_NODE', raising=False)
    return functest_farm


def test_mjs_unreachable_and_dirty_use_local(ff, monkeypatch):
    ran = []
    monkeypatch.setattr(ff.fp, 'run', lambda *a, **k: (ran.append(a[1]) or 0, 'synthetic local PASS'))
    monkeypatch.setattr(suite, 'reachable', lambda: False)
    assert ff.main([]) == 0 and ran == [['Alpha','Beta']]
    monkeypatch.setattr(suite, 'committed', lambda *a: (_ for _ in ()).throw(ValueError('dirty')))
    assert ff.main([]) == 0 and len(ran) == 2


@pytest.mark.parametrize('fault', ['none','missing','duplicate','failed','wrong_names'])
def test_batch_group_requires_exact_coverage_and_scheduler_success(ff, monkeypatch, fault):
    import base64
    items = []
    group = 'g261201-123456-abcdef'
    monkeypatch.setattr(suite, 'submit_map', lambda rev,cmd,values,**kw: (items.extend(values) or group))
    def result(*a):
        return dict(finished=True, jobs=[dict(id=f'261201-123456-abcde{i}',item=x,state='failed' if fault=='failed' else 'done',exit=1 if fault=='failed' else 0) for i,x in enumerate(items)])
    monkeypatch.setattr(suite,'wait_group',result)
    def log(args, **kw):
        i = int(args[-1][-1])
        names = json.loads(base64.urlsafe_b64decode(items[i]))['names']
        r = json.dumps(dict(names=['Wrong'] if fault=='wrong_names' else names, code=0, summary=f'pc-functest: PASS (3 checks, {len(names)} function(s))'))
        return '' if fault=='missing' else ('mjs-ft-batch: '+r+'\n') * (2 if fault=='duplicate' else 1)
    monkeypatch.setattr(ff.subprocess,'check_output',log)
    assert ff.main(['--max-jobs','2']) == (0 if fault=='none' else 2)


def test_batch_retry_once_then_exact_coverage(ff, monkeypatch):
    import base64
    submissions = []
    def submit(rev, cmd, items, **kw):
        submissions.append(items)
        return 'g261201-123456-abcde' + str(len(submissions))
    monkeypatch.setattr(suite,'submit_map',submit)
    def wait(*a):
        return dict(finished=True,jobs=[dict(id='261201-123456-abcdef',item=submissions[-1][0],state='failed' if len(submissions)==1 else 'done',exit=137 if len(submissions)==1 else 0)])
    monkeypatch.setattr(suite,'wait_group',wait)
    def log(*a,**k):
        names=json.loads(base64.urlsafe_b64decode(submissions[-1][0]))['names']
        return 'mjs-ft-batch: '+json.dumps(dict(names=names,code=0,summary='pc-functest: PASS (3 checks, 2 function(s))'))
    monkeypatch.setattr(ff.subprocess,'check_output',log)
    assert ff.main(['--max-jobs','1']) == 0
    assert len(submissions)==2 and submissions[0]==submissions[1]


def test_map_submission_and_retained_group_result(fake, monkeypatch):
    monkeypatch.setattr(suite, 'ROOT', fake)
    group = suite.submit_map('a'*40, ['echo','{}'], ['synthetic'], timeout=60, key='fake-map')
    assert group == 'g261201-123456-abcdef'
    result = suite.wait_group(group, 1)
    assert result['finished'] and result['jobs'][0]['item'] == 'synthetic'
    assert suite.group_result(group) == result


@pytest.fixture
def pf(tmp_path, monkeypatch):
    sys.path.insert(0, str(ROOT / 'tools'))
    import permute_farm
    monkeypatch.setattr(permute_farm, 'MJS_RUNS', tmp_path / 'runs')
    return permute_farm


def test_permuter_worker_and_repeat_collection_synthetic(pf, tmp_path, monkeypatch, capsys):
    run=pf.MJS_RUNS / ('pf-'+'a'*16)
    run.mkdir(parents=True)
    spec=dict(rev='b'*40,func='Synthetic',unit='main/synthetic',version='us',seconds=1)
    (run/'request.json').write_text(json.dumps(spec))
    pkg=tmp_path/'pkg'
    pkg.mkdir()
    for name in pf.FILES: (pkg/name).write_bytes(b'synthetic package')
    (pkg/'output-7-1').mkdir()
    for name in ('source.c','score.txt','diff.txt'): (pkg/'output-7-1'/name).write_bytes(b'synthetic result')
    monkeypatch.setattr(pf.subprocess,'run',lambda *a,**kw: subprocess.CompletedProcess(a,0))
    monkeypatch.setattr(pf.pm,'prepare',lambda *a,**k: (dict(name='main/synthetic'),pkg))
    monkeypatch.setattr(pf.pm,'check_start',lambda *a: 'synthetic preflight')
    monkeypatch.setattr(pf.pm,'run_permuter',lambda *a: 0)
    assert pf.mjs_permute_worker(str(run),tmp_path)==0
    job='261201-123456-abcdef'
    record=dict(id=job,key='mml-mjswire1-pm-'+spec['rev']+'-token',argv=['--mjs-worker',str(run)],state='done',exit=0)
    monkeypatch.setattr(pf,'mjs_status',lambda _: record)
    dest=tmp_path/'collected'
    assert pf.mjs_collect(job,dest,tmp_path)==0
    assert pf.mjs_collect(job,dest,tmp_path)==0
    assert (dest/'output-7-1/source.c').read_bytes()==b'synthetic result'
    assert 'permuter score 7' in capsys.readouterr().out
    proof=run/'result/result.json'
    proof.write_text(json.dumps(dict(rev='wrong',func='Synthetic',rc=0)))
    with pytest.raises(ValueError,match='provenance'):
        pf.mjs_collect(job,dest,tmp_path)


@pytest.mark.parametrize('state,exit_code', [('failed',1),('failed',124),('done',1),('lost',0)])
def test_permuter_collection_never_succeeds_for_bad_scheduler_record(pf,tmp_path,monkeypatch,state,exit_code):
    run=pf.MJS_RUNS/('pf-'+'a'*16)
    record=dict(key='mml-mjswire1-pm-test',argv=['--mjs-worker',str(run)],state=state,exit=exit_code)
    monkeypatch.setattr(pf,'mjs_status',lambda _:record)
    with pytest.raises(ValueError): pf.mjs_collect('261201-123456-abcdef',tmp_path/'out',tmp_path)


def test_permuter_partial_and_wrong_job_are_not_collected(pf,tmp_path,monkeypatch):
    run=pf.MJS_RUNS/('pf-'+'a'*16)
    record=dict(key='mml-mjswire1-pm-test',argv=['--mjs-worker',str(run)],state='running',active=True)
    monkeypatch.setattr(pf,'mjs_status',lambda _:record)
    assert pf.mjs_collect('261201-123456-abcdef',tmp_path/'out',tmp_path)==2
    record['key']='unrelated'
    with pytest.raises(ValueError,match='not an MML'): pf.mjs_collect('261201-123456-abcdef',tmp_path/'out',tmp_path)


def test_sweep_mjs_status_resolve_and_cancel_without_ssh(monkeypatch):
    import permute_sweep as ps
    job='261201-123456-abcdef'
    record=dict(id=job,key='own-key',argv=['--mjs-worker','/mjs/own-run'],state='running',active=True)
    monkeypatch.setattr(tip,'status',lambda _:record)
    commands=[]
    def command(args,**kw):
        commands.append(args)
        if args[1]=='ls': return subprocess.CompletedProcess(args,0,json.dumps([record]))
        assert args[:2]==['mjs','cancel']
        record.update(state='cancelled',active=False)
        return subprocess.CompletedProcess(args,0)
    monkeypatch.setattr(ps.subprocess,'run',command)
    scheduler=ps.MJSFarm()
    assert scheduler.state(job)==(False,'running')
    assert scheduler.resolve('own-key','/mjs/own-run')==job
    assert scheduler.resolve('other','/mjs/own-run') is None
    assert scheduler.cancel(job)=='cancelled'
    assert all(args[0]=='mjs' for args in commands)


def test_checksummary_keeps_mjs_revision_and_group():
    sys.path.insert(0, str(ROOT / 'tools'))
    import checksummary as cs
    line = 'pc-functest MJS: PASS (23 checks, 2 function(s); groups g261201-123456-abcdef; rev ' + 'a'*40 + ')'
    assert cs.farm_identity(line) == ('a'*40, ('g261201-123456-abcdef',), False)
    assert cs.kind_of_command('.venv/bin/python tools/pc/functest_farm.py --quick') == 'make pc-test-quick'
    assert cs.check_name('pc-test-mjs') == 'make pc-test'
    assert any(kind == 'make pc-test' and pattern.search(line) for kind, pattern, _ in cs.SUMMARY_PATTERNS)


def test_sanitizer_mjs_mode_preserves_remote_and_local_verdicts(monkeypatch):
    sys.path.insert(0, str(ROOT / 'tools/pc'))
    import san_test as san
    calls = []
    for line, code, passes in [('pc-functest MJS: PASS (3 checks, 2 function(s))', 0, True),
                               ('pc-functest: PASS (3 checks, 2 function(s))', 0, True),
                               ('pc-functest MJS: PASS (3 checks, 2 function(s))', 1, False),
                               ('functest_mjs: NO VERDICT: synthetic failure', 2, False)]:
        monkeypatch.setattr(san, 'run', lambda argv,env,timeout: (calls.append(argv) or code,line+'\n','',1.0))
        report = san.Report()
        san.run_functest(report, san.ROOT/'build/pc-san', {}, 30, 2, mjs=True)
        assert (not report.failed) == passes
    assert all('functest_farm.py' in cmd[1] and '--san' in cmd and '--local-timeout' not in cmd for cmd in calls)


def test_sync_data_caches_are_optional_and_check_never_publishes(tmp_path):
    import shutil
    assert shutil.which('rsync'), 'rsync is required by sync_data.sh'
    source = tmp_path / 'source'
    target = tmp_path / 'published'
    script = source / 'tools/mjs/sync_data.sh'
    script.parent.mkdir(parents=True)
    script.write_text((ROOT / 'tools/mjs/sync_data.sh').read_text().replace('DEST=/mjs/data/mml', 'DEST=' + str(target)))
    items = ['disks/us/MEGAMAN_LEGENDS.chd','disks/us/MML.bin','disks/us/MML.cue',
             'bin/gcc-2.6.3-psx','bin/gcc-2.7.2-cdk','bin/gcc-2.7.2-psx','bin/gcc-2.8.1-psx',
             'bin/dumpsxiso','bin/mkpsxiso','bin/sdl3-src','bin/.sdl3-src.sha256']
    for name in items:
        p = source / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text('invented synthetic input ' + name)
    def run(*args):
        return subprocess.run(['bash',str(script),*args],capture_output=True,text=True)
    assert run('--check').returncode == 1 and not target.exists()
    assert run().returncode == 0
    assert not (target/'extract').exists() and not (target/'expected').exists()
    assert run('--check').returncode == 0
    assert run('--check','--with-caches').returncode == 1
    assert not (target/'extract').exists()
    for name in ('extract','expected'):
        (source/name).mkdir()
        (source/name/'invented').write_text('synthetic cache')
    target.chmod(0o755)
    assert run('--with-caches').returncode == 0
    assert run('--with-caches','--check').returncode == 0
    (target/'expected/invented').chmod(0o644)
    assert run('--with-caches','--check').returncode == 1
    # pytest can remove the read-only synthetic publication on either uid.
    for path in target.rglob('*'):
        if path.is_dir(): path.chmod(0o755)
    target.chmod(0o755)
