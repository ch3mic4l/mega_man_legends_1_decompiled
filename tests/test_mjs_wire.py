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
    r=dict(group='g261201-123456-abcdef',argv=args,finished=True,jobs=[dict(id='261201-123456-abcdef',state='done',exit=0,item=args[-1])])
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


def test_shared_result_permissions_cross_runtime_identities(tmp_path):
    import stat
    run = tmp_path / 'runs' / 'invented'
    previous = os.umask(0o077)
    try:
        assert suite.shared_run(run) == run
        assert stat.S_IMODE(run.stat().st_mode) == 0o1777
        assert stat.S_IMODE(run.parent.stat().st_mode) == 0o755
        result = run / 'result'
        result.mkdir()
        (result / 'nested').mkdir()
        (result / 'nested/proof.json').write_text('{}')
        program = result / 'program'
        program.write_text('invented executable')
        program.chmod(0o700)
        suite.readable_tree(result)
        assert stat.S_IMODE(result.stat().st_mode) == 0o755
        assert stat.S_IMODE((result / 'nested').stat().st_mode) == 0o755
        assert stat.S_IMODE((result / 'nested/proof.json').stat().st_mode) == 0o644
        assert stat.S_IMODE(program.stat().st_mode) == 0o755
        run.chmod(0o755)
        with pytest.raises(FileExistsError):
            suite.shared_run(run)
        assert stat.S_IMODE(run.stat().st_mode) == 0o755
        (result / 'link').symlink_to(program)
        with pytest.raises(ValueError, match='symlink'):
            suite.readable_tree(result)
    finally:
        os.umask(previous)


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
    # Protocol tests fake the build/staging boundary; dedicated synthetic tests
    # exercise the real binary/hash/input-list implementation.
    fm = functest_farm.mjs_binary
    monkeypatch.setattr(fm, 'ensure_binary', lambda p, *a, **kw: p)
    monkeypatch.setattr(fm, 'prepared_names', lambda *a, **kw: ['Alpha', 'Beta'])
    monkeypatch.setattr(fm, 'stage_binary', lambda *a, **kw: tmp_path / 'stage' / ('pc_functest-plain-'+'b'*64))
    monkeypatch.setattr(fm, 'house_payloads', lambda p, values, **kw: values)
    monkeypatch.setattr(fm, 'submit_portable', lambda rev, staged, values, **kw: suite.submit_map(rev, [], values, **kw))
    return functest_farm


@pytest.mark.parametrize('reason', ['uncommitted work', 'MJS unavailable', 'custom binary'])
@pytest.mark.parametrize('compat', [False, True])
@pytest.mark.parametrize('san', [False, True])
def test_functest_default_reports_mjs_gap_before_any_execution(ff, monkeypatch, tmp_path, capsys,
                                                             reason, compat, san):
    args = (['--local-in-window'] if compat else []) + (['--san'] if san else [])
    if reason == 'uncommitted work':
        monkeypatch.setattr(suite, 'committed', lambda *a: (_ for _ in ()).throw(ValueError('dirty')))
    elif reason == 'MJS unavailable':
        monkeypatch.setattr(suite, 'reachable', lambda: False)
    else:
        args += ['--binary', str(tmp_path / 'custom_functest')]
    def forbidden(*a, **kw):
        pytest.fail('automatic fallback discovered, built, staged, submitted or ran a binary')
    monkeypatch.setattr(ff.fp, 'discover', forbidden)
    monkeypatch.setattr(ff.fp, 'run', forbidden)
    monkeypatch.setattr(ff.mjs_binary, 'ensure_binary', forbidden)
    monkeypatch.setattr(ff.mjs_binary, 'stage_binary', forbidden)
    monkeypatch.setattr(suite, 'submit_map', forbidden)
    assert ff.main(args) == 2
    output = capsys.readouterr()
    assert output.out == ''
    assert output.err == (f'functest_mjs: NO VERDICT: MJS GAP: {reason}; function-test batches are MJS jobs only '
                          '(user 2026-12-01 22:11); report it\n')


def test_functest_local_backend_refuses_on_submitting_host(ff, monkeypatch, capsys):
    def forbidden(*a, **kw):
        pytest.fail('host --local discovered, built, submitted or executed a binary')
    monkeypatch.setattr(ff.fp, 'discover', forbidden)
    monkeypatch.setattr(ff.fp, 'run', forbidden)
    monkeypatch.setattr(ff.mjs_binary, 'ensure_binary', forbidden)
    monkeypatch.setattr(suite, 'submit_map', forbidden)
    assert ff.main(['--local']) == 2
    assert 'run it inside an MJS job' in capsys.readouterr().err


@pytest.mark.parametrize('custom', [False, True])
@pytest.mark.parametrize('exit_code', [0, 1, 130])
def test_functest_explicit_in_job_backend_keeps_fake_local_path(ff, monkeypatch, tmp_path, capsys,
                                                              custom, exit_code):
    args = ['--local']
    monkeypatch.setenv('MJS_NODE', 'synthetic-worker')
    binary = ff.ROOT / 'build/pc/pc_functest'
    if custom:
        binary = tmp_path / 'custom_functest'
        args += ['--binary', str(binary)]
    def forbidden(*a, **kw):
        pytest.fail('explicit or scheduled backend probed MJS, built, staged or submitted')
    monkeypatch.setattr(suite, 'committed', forbidden)
    monkeypatch.setattr(suite, 'reachable', forbidden)
    monkeypatch.setattr(suite, 'submit_map', forbidden)
    monkeypatch.setattr(ff.mjs_binary, 'ensure_binary', forbidden)
    monkeypatch.setattr(ff.mjs_binary, 'stage_binary', forbidden)
    ran = []
    monkeypatch.setattr(ff.fp, 'run', lambda *a, **kw: (ran.append((a[1], a[2])) or exit_code,
                                                     'synthetic local result'))
    assert ff.main(args) == exit_code
    assert ran == [(['Alpha', 'Beta'], binary)]
    output = capsys.readouterr()
    assert output.out == 'functest_mjs: local backend: requested\nsynthetic local result\n'
    assert output.err == ''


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


@pytest.mark.parametrize('suffix,expected', [
    ('; rerun alone after a timeout: {first} PASS 106 s', 0),          # a function past its cap that passed alone (m7-ftrerun1)
    ('; rerun alone after a timeout: {first} FAIL 106 s', 2),          # a failed rerun is never a PASS
    ('; rerun alone after a timeout: Nobody PASS 106 s', 2),           # a rerun of a function outside the batch
    ('; rerun alone after a timeout: {first} PASS soon', 2),           # garbage in the suffix
    ('; something else', 2),                                           # any other suffix
    ('WRONGCOUNT; rerun alone after a timeout: {first} PASS 106 s', 2),  # the function count must still equal the batch's
])
def test_batch_pass_with_rerun_suffix(ff, monkeypatch, suffix, expected):
    import base64
    items = []
    monkeypatch.setattr(suite, 'submit_map', lambda rev,cmd,values,**kw: (items.extend(values) or 'g261213-063652-1981e2'))
    monkeypatch.setattr(suite, 'wait_group', lambda *a: dict(finished=True, jobs=[
        dict(id=f'261213-063652-1981e{i}', item=x, state='done', exit=0) for i, x in enumerate(items)]))
    def log(args, **kw):
        names = json.loads(base64.urlsafe_b64decode(items[int(args[-1][-1])]))['names']
        count = len(names) + 1 if suffix.startswith('WRONGCOUNT') else len(names)
        tail = suffix.replace('WRONGCOUNT', '').format(first=names[0])
        return 'mjs-ft-batch: ' + json.dumps(dict(names=names, code=0, summary=f'pc-functest: PASS (3 checks, {count} function(s){tail})')) + '\n'
    monkeypatch.setattr(ff.subprocess, 'check_output', log)
    assert ff.main(['--max-jobs', '2']) == expected


def test_batch_pass_checks_exact_tip_record(ff):
    # the exact record of tip t1004's batch (MJS 261213-063652-1981e2), refused before m7-ftrerun1
    names = ['st05_Stg_step_intro_player_walk'] + [f'f{i}' for i in range(40)]
    record = ('pc-functest: PASS (9756575 checks, 41 function(s); '
              'rerun alone after a timeout: st05_Stg_step_intro_player_walk PASS 106 s)')
    assert ff.batch_pass_checks(record, names) == 9756575
    assert ff.batch_pass_checks(record.replace(' PASS 106', ' FAIL 106'), names) is None
    assert ff.batch_pass_checks(record.replace('41 function', '40 function'), names) is None
    assert ff.batch_pass_checks(record.replace('PASS 106 s)', 'PASS 106 s, junk)'), names) is None
    assert ff.batch_pass_checks(record.replace('PASS 106 s)', 'PASS 106 s, f1 PASS 3 s)'), names) == 9756575
    assert ff.batch_pass_checks(record.replace('PASS 106 s)', 'PASS 106 s, st05_Stg_step_intro_player_walk PASS 3 s)'), names) is None
    assert ff.batch_pass_checks('pc-functest: PASS (0 checks, 41 function(s))', names) is None
    assert ff.batch_pass_checks('pc-functest: PASS (5 checks, 41 function(s))', names) == 5
    assert ff.batch_pass_checks(None, names) is None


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
    # One worker keeps this portable retry control to one batch.
    assert ff.main(['--max-jobs','1','-j','1']) == 0
    assert len(submissions)==2 and submissions[0]==submissions[1]


def test_map_submission_and_retained_group_result(fake, monkeypatch):
    monkeypatch.setattr(suite, 'ROOT', fake)
    group = suite.submit_map('a'*40, ['echo','{}'], ['synthetic'], timeout=60, key='fake-map')
    assert group == 'g261201-123456-abcdef'
    record = json.loads((fake / 'record').read_text())
    assert '--game-data' in record['argv']
    result = suite.wait_group(group, 1)
    assert result['finished'] and result['jobs'][0]['item'] == 'synthetic'
    assert suite.group_result(group) == result


@pytest.fixture
def pf(tmp_path, monkeypatch):
    sys.path.insert(0, str(ROOT / 'tools'))
    import permute_farm
    monkeypatch.setattr(permute_farm, 'MJS_RUNS', tmp_path / 'runs')
    return permute_farm


def test_permuter_unavailable_reports_mjs_only(pf, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: False)
    monkeypatch.setattr(pf.subprocess, 'run', lambda *a, **kw: pytest.fail('must not launch work'))
    assert pf.main(['Synthetic'], root=tmp_path) == 2
    output = capsys.readouterr()
    assert output.err == ('permute_farm: MJS unavailable; permuter runs are MJS jobs only '
                          '(user 2026-12-01 22:11); report it\n')
    assert not pf.MJS_RUNS.exists()


@pytest.mark.parametrize('func,unit,route', [('Synthetic', 'logo/game', '--game-data'),
                                             ('Logo_synthetic', None, '--game-data'),
                                             ('Synthetic', 'main/game', '--code-only')])
def test_a_logo_function_is_prepared_at_home_even_with_a_snapshot(pf, tmp_path, monkeypatch, func, unit, route):
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setattr(pf.mjs_suite, 'shared_run', lambda run: run.mkdir(parents=True))
    monkeypatch.setattr(pf.codesnap, 'code_only_available', lambda rev, root: True)
    submitted = []

    def submit(args, key):
        submitted.append(args)
        return subprocess.CompletedProcess(args, 0, '261201-123456-abcdef\n', '')

    monkeypatch.setattr(pf.mjs_submit, 'submit', submit)
    assert pf.main([func, '--detach', *(['--unit', unit] if unit else [])], root=tmp_path) == 0
    args, = submitted
    assert [a for a in args if a in ('--game-data', '--code-only')] == [route]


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
    monkeypatch.setattr(pf.subprocess,'check_output',lambda *a,**kw: spec['rev'])
    monkeypatch.setattr(pf.pm,'prepare',lambda *a,**k: (dict(name='main/synthetic'),pkg))
    monkeypatch.setattr(pf.pm,'build_missing',lambda *a,**k: None)
    monkeypatch.setattr(pf.pm,'check_start',lambda *a: 'synthetic preflight')
    monkeypatch.setattr(pf.pm,'run_permuter',lambda *a: 0)
    assert pf.mjs_permute_worker(str(run),tmp_path)==0
    job='261201-123456-abcdef'
    record=dict(id=job,key='mml-pm-'+spec['rev']+'-'+run.name[3:],argv=['--mjs-worker',str(run)],state='done',exit=0)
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
    record=dict(key='mml-pm-test',argv=['--mjs-worker',str(run)],state=state,exit=exit_code)
    monkeypatch.setattr(pf,'mjs_status',lambda _:record)
    with pytest.raises(ValueError): pf.mjs_collect('261201-123456-abcdef',tmp_path/'out',tmp_path)


def test_permuter_partial_and_wrong_job_are_not_collected(pf,tmp_path,monkeypatch):
    run=pf.MJS_RUNS/('pf-'+'a'*16)
    record=dict(key='mml-pm-test',argv=['--mjs-worker',str(run)],state='running',active=True)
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


@pytest.mark.parametrize('job_marker', [None, 'MJS_NODE', 'MJS_JOB_ID'])
def test_sanitizer_mjs_mode_preserves_remote_and_local_verdicts(monkeypatch, job_marker):
    sys.path.insert(0, str(ROOT / 'tools/pc'))
    import san_test as san
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.delenv('MJS_JOB_ID', raising=False)
    if job_marker:
        monkeypatch.setenv(job_marker, 'invented-job')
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
    assert all(('--local' in cmd) == bool(job_marker) for cmd in calls)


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


@pytest.fixture
def gate(tmp_path, monkeypatch):
    sys.path.insert(0, str(ROOT/'tools/orch'))
    import gate_pytest_farm as g
    (tmp_path/'config').mkdir()
    (tmp_path/'config/gate_pytest.tsv').write_text('tests/test_invented.py\tfarm\tsynthetic\n')
    (tmp_path/'tests').mkdir()
    (tmp_path/'tests/test_invented.py').write_text('def test_invented(): assert True\n')
    monkeypatch.setattr(g,'MJS_RUNS',tmp_path/'runs')
    monkeypatch.setattr(suite,'committed',lambda *a:'a'*40)
    monkeypatch.setattr(suite,'reachable',lambda:True)
    monkeypatch.setattr(g.subprocess,'check_output',lambda *a,**k:'a'*40+'\n')
    return g


def test_gate_mjs_unavailable_reports_gap_without_starting_work(gate, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(suite, 'reachable', lambda: False)
    def forbidden(*a, **kw):
        pytest.fail('unavailable gate built, submitted or ran work')
    monkeypatch.setattr(gate.subprocess, 'run', forbidden)
    monkeypatch.setattr(suite, 'submit_map', forbidden)
    out = tmp_path / 'out'
    assert gate.main(['--out', str(out), 'tests/test_invented.py'], root=tmp_path) == 2
    assert capsys.readouterr().out == ('gate-pytest-farm: no verdict (MJS): MJS unavailable; '
                                     'pytest shards are MJS jobs only (user 2026-12-01 22:11); '
                                     'report the MJS gap\n')
    assert not out.exists() and not gate.MJS_RUNS.exists()


@pytest.mark.parametrize('code', [0,1,2])
def test_gate_mjs_worker_publishes_test_verdict_only(gate,tmp_path,monkeypatch,code):
    import base64
    spec=dict(token='b'*16,shard='farm00-a0',rev='a'*40,files=['tests/test_invented.py'],timeout=5)
    payload=base64.urlsafe_b64encode(json.dumps(spec).encode()).decode()
    monkeypatch.setenv('TMPDIR',str(tmp_path/'scratch'))
    def run(args,**kw):
        assert '--basetemp='+str(tmp_path/'scratch/farm00-a0') in args
        Path(next(a.split('=',1)[1] for a in args if a.startswith('--junitxml='))).write_text('<testsuites/>')
        kw['stdout'].write('synthetic pytest verdict\n')
        return subprocess.CompletedProcess(args,code)
    monkeypatch.setattr(gate.subprocess,'run',run)
    dest=gate.MJS_RUNS/spec['token']/spec['shard']
    if code==2:
        with pytest.raises(ValueError,match='no test verdict'): gate.mjs_shard_worker(payload,tmp_path)
        assert not dest.exists()
    else:
        assert gate.mjs_shard_worker(payload,tmp_path)==0
        assert json.loads((dest/'result.json').read_text())['rc']==code


@pytest.mark.parametrize('fault', ['none','test_failure','missing','wrong_rev','symlink','retry'])
def test_gate_mjs_aggregation_preserves_each_shard_proof(gate,tmp_path,monkeypatch,fault):
    import base64
    from types import SimpleNamespace
    payloads=[]
    attempts=[]
    def submit(rev,cmd,items,**kw):
        payloads[:]=items
        attempts.append(kw)
        for item in items:
            spec=json.loads(base64.urlsafe_b64decode(item))
            dest=gate.MJS_RUNS/spec['token']/spec['shard']
            dest.mkdir(parents=True)
            (dest/'result.json').write_text(json.dumps(dict(rev='wrong' if fault=='wrong_rev' else rev,
                files=spec['files'],rc=1 if fault=='test_failure' else 0)))
            (dest/'pytest.log').write_text('synthetic pytest output')
            (dest/'junit.xml').write_text('<testsuites/>')
            if fault=='symlink':
                (dest/'pytest.log').unlink()
                (dest/'pytest.log').symlink_to(tmp_path/'tests/test_invented.py')
        return 'g261201-123456-abcde'+str(len(attempts))
    def wait(*a):
        retry=fault=='retry' and len(attempts)==1
        return dict(finished=True,jobs=[] if fault=='missing' else [dict(item=p,id='261201-123456-abcdef',
            state='failed' if retry else 'done',exit=137 if retry else 0) for p in payloads])
    monkeypatch.setattr(suite,'submit_map',submit)
    monkeypatch.setattr(suite,'wait_group',wait)
    args=SimpleNamespace(rev='HEAD',files=['tests/test_invented.py'],out=tmp_path/'out',deadline=60,
                         shard_timeout=5,cpus=2,mem='12G')
    if fault in ('missing','wrong_rev','symlink'):
        with pytest.raises(ValueError): gate.mjs_shards(args,{'farm00':args.files},tmp_path)
        assert not (args.out/'farm00.rc').exists()
    else:
        assert gate.mjs_shards(args,{'farm00':args.files},tmp_path)==(1 if fault=='test_failure' else 0)
        assert (args.out/'farm00.rev').read_text().strip()=='a'*40
        assert (args.out/'farm00.rc').read_text().strip()==('1' if fault=='test_failure' else '0')
        assert len(attempts)==(2 if fault=='retry' else 1)


def test_gate_refuses_unclassified_files(gate,tmp_path):
    with pytest.raises(ValueError,match='class-farm'): gate.allowed_files(['tests/test_other.py'],tmp_path)


@pytest.mark.parametrize('reason,exit_code,retries', [('timeout',124,2), ('',137,2), ('lost',143,2), ('exit code 1',1,1)])
def test_permuter_retry_is_bounded_and_gets_new_owned_identity(pf,tmp_path,monkeypatch,reason,exit_code,retries):
    monkeypatch.setattr(pf.codesnap, 'code_only_available', lambda rev, root: False)
    monkeypatch.setattr(suite,'committed',lambda *a:'b'*40)
    monkeypatch.setattr(suite,'reachable',lambda:True)
    submissions=[]
    def run(args,**kw):
        if 'tools/mjs/run.py' in str(args[1]):
            submissions.append(args)
            return subprocess.CompletedProcess(args,0,'261201-123456-abcde'+str(len(submissions))+'\n')
        return subprocess.CompletedProcess(args,0)
    monkeypatch.setattr(pf.subprocess,'run',run)
    monkeypatch.setattr(pf.subprocess,'check_output',lambda *a,**kw:'synthetic log')
    monkeypatch.setattr(pf,'mjs_status',lambda j: dict(state='lost' if reason=='lost' else 'failed',exit=exit_code,reason=reason) if len(submissions)==1 else dict(state='done',exit=0))
    collected=[]
    monkeypatch.setattr(pf,'mjs_collect',lambda j,*a: collected.append(j) or (0 if len(submissions)==2 else 2))
    assert pf.main(['Synthetic','--time','2s','--deadline','1200'],root=tmp_path)==(0 if retries==2 else 2)
    assert len(submissions)==retries and len(collected)==1
    assert submissions[0][submissions[0].index('-m')+1]=='12G'
    if retries==2:
        assert submissions[1][submissions[1].index('-m')+1]=='24G'
        assert submissions[0][-1]!=submissions[1][-1]
        assert submissions[0][submissions[0].index('--key')+1]!=submissions[1][submissions[1].index('--key')+1]


def test_remote_real_test_failure_is_fail_not_infrastructure(ff,monkeypatch):
    import base64
    items=[]
    monkeypatch.setattr(suite,'submit_map',lambda rev,cmd,values,**kw: items.extend(values) or 'g261201-123456-abcdef')
    monkeypatch.setattr(suite,'wait_group',lambda *a: dict(finished=True,jobs=[dict(id='261201-123456-abcdef',item=items[0],state='failed',exit=1)]))
    def log(*a,**k):
        names=json.loads(base64.urlsafe_b64decode(items[0]))['names']
        return 'mjs-ft-batch: '+json.dumps(dict(names=names,code=1,summary='pc-functest: FAIL (1 of 3 checks, 2 function(s)); failed: Alpha'))
    # The historical failure summary has a failed-name suffix.
    monkeypatch.setattr(ff.subprocess,'check_output',log)
    # One worker keeps the synthetic failure verdict to one portable batch.
    assert ff.main(['--max-jobs','1','-j','1'])==1


@pytest.mark.parametrize('args',[['--since','HEAD'],['--quick','--slow-over','nan'],['--quick','--slow-over','-1']])
def test_invalid_quick_options_refused(ff,args):
    with pytest.raises(SystemExit): ff.mjs_parse(args)


@pytest.fixture
def pcb(tmp_path,monkeypatch):
    sys.path.insert(0,str(ROOT/'tools/pc'))
    import pc_farm_build as b
    monkeypatch.setattr(b,'MJS_RUNS',tmp_path/'runs')
    return b


def synthetic_build_outputs(pcb,root,rev):
    import hashlib
    for mode in ('pc','pc-san'):
        dest=root/'build'/mode
        dest.mkdir(parents=True,exist_ok=True)
        (dest/'pc_functest').write_bytes(b'invented executable')
        (dest/'pc_functest.rev').write_text(json.dumps(dict(rev=rev,dirty=False,sha256=hashlib.sha256(b'invented executable').hexdigest())))
        (dest/'syms.ld').write_text('invented symbols')
    for name in pcb.DISC_PROGRAMS: (root/name).write_bytes(b'invented disc check')


def test_pc_build_worker_uses_container_cpus_and_host_runtime_root(pcb,tmp_path,monkeypatch):
    run=pcb.MJS_RUNS/('pcb-'+'c'*16)
    run.mkdir(parents=True)
    rev='a'*40
    (run/'request.json').write_text(json.dumps(dict(rev=rev,repo_root='/invented/runtime/root')))
    monkeypatch.setattr(pcb.subprocess,'check_output',lambda *a,**k:rev+'\n')
    monkeypatch.setenv('MJS_CPUS','4')
    calls=[]
    def cmd(args,**kw):
        calls.append(args)
        if 'ninja' in args: synthetic_build_outputs(pcb,tmp_path,rev)
        return subprocess.CompletedProcess(args,0)
    monkeypatch.setattr(pcb.subprocess,'run',cmd)
    assert pcb.mjs_build_worker(str(run),tmp_path)==0
    assert len([a for a in calls if 'ninja' in a and a[a.index('-j')+1]=='4'])==2
    assert len([a for a in calls if '--repo-root' in a and '/invented/runtime/root' in a])==2
    proof=json.loads((run/'result/manifest.json').read_text())
    assert proof['rev']==rev and len(proof['files'])==9


@pytest.mark.parametrize('fault',['none','checksum','wrong_rev','missing','dirty','sidecar_rev','symlink','active','wrong_key','traversal','ancestor_symlink','destination_symlink'])
def test_pc_build_collect_requires_complete_hash_bound_revision(pcb,tmp_path,monkeypatch,fault):
    run=pcb.MJS_RUNS/('pcb-'+'c'*16)
    result=run/'result'
    result.mkdir(parents=True)
    rev='a'*40
    (run/'request.json').write_text(json.dumps(dict(rev=rev,repo_root=str(tmp_path))))
    synthetic_build_outputs(pcb,result,rev)
    files={str(p.relative_to(result)):pcb.build_rev.sha256_file(p) for p in result.rglob('*') if p.is_file()}
    manifest=dict(rev='b'*40 if fault=='wrong_rev' else rev,repo_root=str(tmp_path),files=files)
    if fault=='missing': files.pop('build/pc/pc_cdcheck')
    if fault=='traversal': files['../outside']='invented'
    if fault=='checksum': (result/'build/pc/pc_functest').write_bytes(b'changed')
    if fault in ('dirty','sidecar_rev'):
        path=result/'build/pc/pc_functest.rev'
        rec=json.loads(path.read_text())
        if fault=='dirty': rec['dirty']=True
        else: rec['rev']='a'*12+'b'*28
        path.write_text(json.dumps(rec))
        files[str(path.relative_to(result))]=pcb.build_rev.sha256_file(path)
    if fault=='symlink':
        p=result/'build/pc/pc_cdcheck'
        p.unlink(); p.symlink_to(result/'build/pc/pc_functest')
    (result/'manifest.json').write_text(json.dumps(manifest))
    if fault=='ancestor_symlink':
        (result/'build').rename(result/'elsewhere')
        (result/'build').symlink_to(result/'elsewhere',target_is_directory=True)
    if fault=='destination_symlink':
        (tmp_path/'outside').mkdir()
        (tmp_path/'build').symlink_to(tmp_path/'outside',target_is_directory=True)
    record=dict(key='mml-mjswire1-pcb-'+rev+'-'+'c'*16,argv=['--mjs-worker',str(run)],state='running' if fault=='active' else 'done',exit=0)
    if fault=='wrong_key': record['key']='unowned'
    monkeypatch.setattr(pcb,'mjs_status',lambda _:record)
    if fault=='none':
        assert pcb.mjs_build_collect('261201-123456-abcdef',tmp_path)==0
        assert pcb.mjs_build_collect('261201-123456-abcdef',tmp_path)==0
        assert (tmp_path/'build/pc/pc_functest').read_bytes()==b'invented executable'
    else:
        with pytest.raises(ValueError): pcb.mjs_build_collect('261201-123456-abcdef',tmp_path)
        assert not (tmp_path/'build/pc/pc_functest').exists()


@pytest.mark.parametrize('why', ['dirty', 'offline'])
@pytest.mark.parametrize('args', [[], ['--local-in-window']])
def test_pc_builder_default_never_falls_back(pcb, tmp_path, monkeypatch, capsys, why, args):
    monkeypatch.delenv('MJS_NODE', raising=False)
    def committed(root):
        if why == 'dirty':
            raise ValueError('refuse dirty tree; commit first')
        return 'a' * 40
    monkeypatch.setattr(suite, 'committed', committed)
    monkeypatch.setattr(suite, 'reachable', lambda: why != 'offline')
    calls = []
    monkeypatch.setattr(pcb.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    assert pcb.main(args, root=tmp_path) == 2
    output = capsys.readouterr().out
    if why == 'offline':
        assert output == ('pc-farm-build: NO VERDICT: MJS unavailable; PC builds are MJS jobs only '
                          '(user 2026-12-01 22:11); report it\n')
    else:
        assert output == 'pc-farm-build: NO VERDICT: MJS: refuse dirty tree; commit first\n'
    assert calls == []
    assert not pcb.MJS_RUNS.exists()


@pytest.mark.parametrize('why',['inside','requested','windows'])
def test_pc_builder_explicit_or_mjs_backend_never_submits(pcb,tmp_path,monkeypatch,why):
    monkeypatch.delenv('MJS_NODE',raising=False)
    monkeypatch.setattr(suite,'committed',lambda *a:pytest.fail('backend must not inspect commit'))
    monkeypatch.setattr(suite,'reachable',lambda:pytest.fail('backend must not probe MJS'))
    if why=='inside': monkeypatch.setenv('MJS_NODE','invented')
    calls=[]
    monkeypatch.setattr(pcb.subprocess,'run',lambda args,**kw: calls.append(args) or subprocess.CompletedProcess(args,0))
    args=['--local'] if why=='requested' else ['--win-check'] if why=='windows' else []
    assert pcb.main(args,root=tmp_path)==0
    assert calls==[['nice','make','PC_JOBS=8',*(['win-check'] if why=='windows' else ['pc','pc-san'])]]


@pytest.mark.parametrize('exit_code', [0, 7])
def test_pc_builder_explicit_backend_keeps_result(pcb, tmp_path, monkeypatch, exit_code):
    monkeypatch.delenv('MJS_NODE', raising=False)
    # Explicit backend selection bypasses both scheduler preconditions; it is used in an MJS job.
    monkeypatch.setattr(suite, 'committed', lambda root: pytest.fail('must not inspect commit for explicit backend'))
    monkeypatch.setattr(suite, 'reachable', lambda: pytest.fail('must not probe MJS for explicit backend'))
    calls = []
    monkeypatch.setattr(pcb.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, exit_code))
    assert pcb.main(['--local'], root=tmp_path) == (0 if exit_code == 0 else 1)
    assert calls == [['nice', 'make', 'PC_JOBS=8', 'pc', 'pc-san']]


def test_pc_builder_custom_root_explicit_backend_refused(pcb,tmp_path,monkeypatch):
    monkeypatch.setattr(pcb.subprocess,'run',lambda *a,**kw:pytest.fail('must not build with wrong runtime root'))
    assert pcb.main(['--local','--repo-root','/invented/runtime'],root=tmp_path)==2


@pytest.mark.parametrize('fault', ['missing', 'unreadable', 'encoding'])
def test_sweep_validates_pool_before_preparation(tmp_path, monkeypatch, capsys, fault):
    sys.path.insert(0, str(ROOT / 'tools'))
    import permute_sweep as sweep
    pool = tmp_path / 'pool'
    if fault == 'unreadable':
        pool.mkdir()  # EISDIR is deterministic, including when tests run as root.
    elif fault == 'encoding':
        pool.write_bytes(b'\xff')
    ledger, work = tmp_path / 'ledger', tmp_path / 'work'
    assert sweep.main([str(pool), '--ledger', str(ledger), '--work', str(work)]) == 2
    output = capsys.readouterr()
    assert len(output.err.splitlines()) == 1
    assert 'cannot read pool' in output.err and 'Traceback' not in output.err
    assert not work.exists()
    assert not ledger.exists()
    assert not Path(str(ledger) + '.lock').exists()


def test_explicit_infrastructure_attempt_changes_key(fake, capsys):
    rev, targets = 'e'*40, ['check']
    assert tip.key(rev, targets) == tip.key(rev, targets, 0)
    assert tip.key(rev, targets, 1) != tip.key(rev, targets, 0)
    assert tip.launch(rev, targets, wait=1, attempt=1) == 0
    out = fake / 'out'
    out.write_text(capsys.readouterr().out)
    assert json.loads((fake / 'record').read_text())['key'] == tip.key(rev, targets, 1)
    assert tip.check(rev, targets, out, attempt=1) == 0
    with pytest.raises(ValueError, match='key'):
        tip.check(rev, targets, out)
    assert tip.launch(rev, targets, wait=1, attempt=1) == 0


def test_tip_attempt_cli_rejects_negative(capsys):
    assert tip.main(['launch', 'HEAD', '--attempt', '-1']) == 2
    assert '--attempt must be nonnegative' in capsys.readouterr().out


def test_servbot_attempt_template():
    import yaml
    config = yaml.safe_load((ROOT / 'config/servbot.yaml').read_text())
    for command in ('launch', 'check'):
        argv = config['jobs']['mjstest'][command]
        assert argv[argv.index('--attempt') + 1] == '{attempt|0}'


def test_permuter_prepared_seed_is_staged_checked_and_used(pf, tmp_path, monkeypatch, capsys):
    """An explicit house search stages a private base.c in its own run folder; the worker checks its
    sha256 and starts the search from it, and the collected proof names the same seed."""
    monkeypatch.setattr(pf.codesnap, 'code_only_available', lambda rev, root: False)
    monkeypatch.setattr(suite,'committed',lambda *a:'b'*40)
    monkeypatch.setattr(suite,'reachable',lambda:True)
    seed=tmp_path/'seed-base.c'
    seed.write_text('int synthetic_seed(void) { return 1; }\n')
    submissions=[]
    def run(args,**kw):
        if 'tools/mjs/run.py' in str(args[1]):
            submissions.append(args)
            return subprocess.CompletedProcess(args,0,'261201-123456-abcdef\n')
        if args[0] == 'bash':
            Path(args[-1]).write_bytes(b'compiled synthetic seed')
        return subprocess.CompletedProcess(args,0)
    monkeypatch.setattr(pf.subprocess,'run',run)
    monkeypatch.setattr(pf.subprocess,'check_output',lambda *a,**kw:'synthetic log')
    monkeypatch.setattr(pf,'mjs_status',lambda j: dict(state='done',exit=0))
    monkeypatch.setattr(pf,'mjs_collect',lambda j,*a: 0)
    assert pf.main(['Synthetic','--time','2s','--seed',str(seed),'--non-portable'],root=tmp_path)==0
    args=submissions[0]
    assert '--portable' not in args and '--input' not in args and '--when' not in args
    run_dir=Path(args[-1])
    spec=json.loads((run_dir/'request.json').read_text())
    assert spec['seed_sha256']==pf.hashlib.sha256(seed.read_bytes()).hexdigest()
    assert (run_dir/'seed/base.c').read_bytes()==seed.read_bytes()
    assert oct((run_dir/'seed/base.c').stat().st_mode & 0o777)=='0o644'
    # The worker: prepare's imported base.c is replaced by the seed before the start is scored.
    pkg=tmp_path/'pkg'
    pkg.mkdir()
    for name in pf.FILES: (pkg/name).write_bytes(b'imported start')
    started=[]
    monkeypatch.setattr(pf.subprocess,'check_output',lambda *a,**kw: spec['rev'])
    monkeypatch.setattr(pf.pm,'prepare',lambda *a,**k: (dict(name='main/synthetic'),pkg))
    monkeypatch.setattr(pf.pm,'build_missing',lambda *a,**k: None)
    monkeypatch.setattr(pf.pm,'check_start',lambda root,unit,func,d: started.append((d/'base.c').read_bytes()) or 'synthetic preflight')
    monkeypatch.setattr(pf.pm,'run_permuter',lambda *a: 0)
    assert pf.mjs_permute_worker(str(run_dir),tmp_path)==0
    assert started==[seed.read_bytes()]
    proof=json.loads((run_dir/'result/result.json').read_text())
    assert proof['seed_sha256']==spec['seed_sha256']
    assert 'seed='+spec['seed_sha256'] in (run_dir/'result/job.txt').read_text()
    monkeypatch.undo()
    monkeypatch.setattr(pf,'MJS_RUNS',tmp_path/'runs')
    job='261201-123456-abcdef'
    record=dict(id=job,key='mml-pm-'+spec['rev']+'-'+run_dir.name[3:],argv=['--mjs-worker',str(run_dir)],state='done',exit=0)
    monkeypatch.setattr(pf,'mjs_status',lambda _: record)
    assert pf.mjs_collect(job,tmp_path/'out',tmp_path)==0
    # A result whose proof names another (or no) seed is not collected.
    proof['seed_sha256']=None
    (run_dir/'result/result.json').write_text(json.dumps(proof))
    with pytest.raises(ValueError,match='provenance'):
        pf.mjs_collect(job,tmp_path/'out2',tmp_path)


def test_permuter_seed_tampered_or_unsafe_is_refused(pf, tmp_path):
    run=pf.MJS_RUNS/('pf-'+'c'*16)
    run.mkdir(parents=True)
    sha=pf.stage_seed(run,b'int a;\n')
    spec=dict(seed_sha256=sha)
    assert pf.worker_seed(run,spec)==b'int a;\n'
    assert pf.worker_seed(run,{}) is None
    (run/'seed/base.c').chmod(0o644)
    (run/'seed/base.c').write_bytes(b'int b;\n')
    with pytest.raises(ValueError,match='hash mismatch'): pf.worker_seed(run,spec)
    with pytest.raises(ValueError,match='invalid seed hash'): pf.worker_seed(run,dict(seed_sha256='x'))
    (run/'seed/base.c').unlink()
    (run/'seed/base.c').symlink_to(tmp_path/'elsewhere.c')
    with pytest.raises(ValueError,match='symlink'): pf.worker_seed(run,spec)
    binary=tmp_path/'bin.c'
    binary.write_bytes(b'\0\1')
    with pytest.raises(ValueError,match='binary'): pf.seed_bytes(binary)
    with pytest.raises(ValueError,match='regular'): pf.seed_bytes(tmp_path/'missing.c')


def load_run_helper():
    spec = importlib.util.spec_from_file_location('mjs_run_helper', ROOT / 'tools/mjs/run.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


@pytest.mark.parametrize('options,refused', [
    (['-d', '-c', '8', '-m', '12G', '--key', 'k'], None),
    (['-d', '--when', 'now'], '--when'),
    (['--when=now'], '--when'),
    (['--w=now'], '--when'),
    (['-d', '--portable'], '--portable'),
    (['--input', 'seed'], '--input'),
    (['--input=seed'], '--input'),
    (['--when', 'farm-open'], '--when'),
    (['--when=farm-open'], '--when'),
])
def test_run_helper_generic_route_refuses_portability(options, refused, monkeypatch, capsys):
    """The generic entry reads shared game inputs; only an audited kind may request portability. `--when` is refused with
    any value: MJS removed it and MML never passes it (m7-postsweep1)."""
    helper = load_run_helper()
    assert helper.non_portable(options) == refused
    if refused:
        monkeypatch.setattr(helper, 'git', lambda *a, **k: pytest.fail('published before refusing'))
        assert helper.main(['b' * 40, *options, '--', 'true']) == 2
        assert refused + ' refused' in capsys.readouterr().err


def test_submit_helpers_build_non_portable_runs():
    """The adapters that reach run.py (map batches, tip tests, permuter, PC build) pass no portable option."""
    for rel in ('tools/mjs/tip_test.py', 'tools/permute_farm.py', 'tools/pc/pc_farm_build.py',
                'tools/pc/functest_farm.py', 'tools/permute_sweep.py', 'tools/orch/gate_pytest_farm.py'):
        text = (ROOT / rel).read_text()
        assert "'--portable'" not in text and '"--portable"' not in text and "'--input'" not in text, rel


@pytest.mark.parametrize('mode', [[], ['--map']])
@pytest.mark.parametrize('options,refused', [
    (['--portable'], '--portable'),
    (['--port'], '--portable'),
    (['--por'], '--portable'),
    (['--p'], '--p (ambiguous MJS option prefix)'),
    (['--inp=seed'], '--input'),
    (['--when', 'farm-open'], '--when'),
    (['--w', 'farm-open'], '--when'),
    (['--w=farm-open'], '--when'),
    (['--wh', 'farm-open'], '--when'),
    (['--n', 'x'], '--n (ambiguous MJS option prefix)'),
    (['--w', 'now', '--key', 'k', '--det'], '--when'),
    (['--w=now', '--host', 'h', '--notify', 'u'], '--when'),
    (['--key', 'k', '--det', '--host', 'h', '--notify', 'u'], None),
])
def test_run_helper_refuses_portable_abbreviations(mode, options, refused, monkeypatch, capsys):
    """toolcarry3fix1 (review P2): MJS's run and map parsers accept unique prefixes of long options (argparse allow_abbrev), so
    '--port' is --portable and '--w farm-open' / '--w=farm-open' is --when farm-open: the guard resolves spellings the same way
    and refuses them in both modes before publishing; an ambiguous prefix is refused too. `--when` is refused with any value
    since MJS removed it (m7-postsweep1)."""
    helper = load_run_helper()
    assert helper.non_portable(options) == refused
    if refused:
        monkeypatch.setattr(helper, 'git', lambda *a, **k: pytest.fail('published before refusing'))
        assert helper.main([*mode, 'b' * 40, *options, '--', 'true']) == 2
        assert refused + ' refused' in capsys.readouterr().err


def test_run_helper_option_list_matches_mjs_parser():
    """When the MJS source is installed here, its run and map parsers have exactly the helper's long options, and every
    spelling MJS reads as portable or farm-open is one the helper refuses (read-only parser probe; no job is submitted)."""
    source = Path('/home/chris/mega_job_scheduler')
    if not (source / 'mjs/cli.py').is_file():
        pytest.skip('MJS source not installed')
    sys.path.insert(0, str(source))
    try:
        cli = pytest.importorskip('mjs.cli')
        root = cli.parser()
    finally:
        sys.path.remove(str(source))
    helper = load_run_helper()
    subs = next(a for a in root._actions if a.__class__.__name__ == '_SubParsersAction').choices
    for mode in ('run', 'map'):
        sub = subs[mode]
        names = {s for a in sub._actions for s in a.option_strings if s.startswith('--')}
        assert names == set(helper.MJS_LONG_OPTIONS), mode
        for option in sorted(names):
            for cut in range(3, len(option) + 1):
                spelling = option[:cut]
                for args in ([spelling], [spelling, 'farm-open'], [spelling + '=farm-open']):
                    try:
                        parsed = sub.parse_args([*args, '--', 'true'])
                    except SystemExit:
                        continue
                    if parsed.portable or parsed.input or parsed.when != 'now':
                        assert helper.non_portable(args), (mode, args)
