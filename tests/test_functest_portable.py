"""Synthetic boundaries for binary-only MJS function-test batches; no scheduler/builds."""
import base64
import importlib
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
REV = 'a' * 40


@pytest.fixture
def fm(tmp_path, monkeypatch):
    try:
        module = importlib.import_module('functest_mjs')
    except ModuleNotFoundError:
        pytest.fail('binary-only portable adapter is absent')
    monkeypatch.setattr(module, 'RUNS', tmp_path / 'runs')
    monkeypatch.setattr(module, 'JOBS', tmp_path / 'jobs', raising=False)
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    monkeypatch.delenv('MJS_NODE', raising=False)
    # these tests may themselves run inside a portable code job (tools/mjs/portable_code_entry.py sets both)
    monkeypatch.delenv('MML_PORTABLE_CODE', raising=False)
    monkeypatch.delenv('MML_CODE_ONLY', raising=False)
    monkeypatch.delenv('MML_PORTABLE_JOB', raising=False)
    monkeypatch.delenv('MML_DISC', raising=False)
    # m7-dualpath1: the code-prep build route is an explicit opt-in now; the route-chain tests below opt in
    monkeypatch.setenv('MML_CODE_PREP', '1')
    return module


@pytest.mark.parametrize('san', [False, True])
def test_default_build_route_is_plain_without_code_prep(fm, monkeypatch, capsys, san):
    # m7-dualpath1 (user 2026-12-13): the plain --game-data job first, then home; no snapshot lookup, no code prep
    monkeypatch.delenv('MML_CODE_PREP')
    monkeypatch.setattr(fm.codesnap, 'code_only_available',
                        lambda *a: (_ for _ in ()).throw(AssertionError('no snapshot lookup by default')))
    assert fm.build_routes('a' * 40, san=san) == ['--game-data', '--home-only']
    out = capsys.readouterr().out
    assert '(plain route; fallback --home-only)' in out and 'MJS GAP' not in out


@pytest.fixture
def binary(tmp_path, fm):
    p = tmp_path / 'pc_functest'
    p.write_text('#!/bin/sh\nif [ "$1" = --list ]; then echo Alpha; else echo "pc-functest: PASS (7 checks, 1 function(s))"; fi\n')
    p.chmod(0o755)
    fm.build_rev.sidecar(p).write_text(json.dumps(dict(rev=REV, dirty=False, sha256=fm.build_rev.sha256_file(p))))
    fm.inventory_path(p).write_text(json.dumps(dict(version=1, rev=REV, san=False,
        sha256=fm.build_rev.sha256_file(p), names=['Alpha'])))
    return p


def portable_outputs(fm, job, *, names=('Alpha',), san=False, rev=REV):
    """What a finished --code-portable build job leaves in its copied-back folder (MJS: /mjs/jobs/<id>/work/): the binary,
    its provenance sidecar and the inventory, in functest-build/ (invented bytes; never executed here)."""
    out = fm.JOBS / job / 'work' / 'functest-build'
    out.mkdir(parents=True, exist_ok=True)
    binary = out / 'pc_functest'
    binary.write_bytes(b'invented portable binary ' + job.encode())
    digest = fm.build_rev.sha256_file(binary)
    fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=rev, dirty=False, sha256=digest)))
    fm.inventory_path(binary).write_text(json.dumps(dict(version=1, rev=rev, san=san, sha256=digest, names=list(names))))
    return out


def fake_build_submit(fm, monkeypatch, resolve):
    """Fake MJS around build_binary: returns the list of submitted argv lists."""
    monkeypatch.setattr(fm.codesnap, 'resolve', resolve)
    calls = []
    def fake_run(args, **kw):
        calls.append(list(args))
        if '--code-portable' in args or '--game-data' in args:
            portable_outputs(fm, '261202-123456-abcdef')
        return subprocess.CompletedProcess(args, 0, '261202-123456-abcdef\n')
    monkeypatch.setattr(fm.subprocess, 'run', fake_run)
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda args, **kw:
        json.dumps(dict(state='done', exit=0)) if 'status' in args else 'invented log')
    monkeypatch.setattr(fm, 'binary_digest', lambda *a: 'b' * 64)
    monkeypatch.setattr(fm, 'prepared_names', lambda *a, **kw: ['Alpha'])
    return calls


# Both build modes prefer a verified snapshot, then private game inputs.
@pytest.mark.parametrize('snapshot,san,flag', [('revision', False, '--code-portable'),
    ('split', False, '--code-portable'), (None, False, '--game-data'),
    ('revision', True, '--code-portable'), ('split', True, '--code-portable'), (None, True, '--game-data')])
def test_binary_build_routes_snapshot_and_game_data_fallback(fm, monkeypatch, capsys, snapshot, san, flag):
    def resolve(rev, root):
        assert root == fm.ROOT and rev == REV
        return (Path('/invented/snapshot'), 'b' * 64, snapshot) if snapshot else None
    calls = fake_build_submit(fm, monkeypatch, resolve)
    fm.build_binary(REV, san=san, timeout=30)
    assert len([a for a in calls if '--key' in a]) == 1  # one build submitted, on one route
    args = calls[0]
    assert flag in args
    assert sum(r in args for r in ('--code-portable', '--game-data', '--code-only', '--home-only')) == 1
    assert ('--san' in args) == san
    assert not any('/..' in a or '/{bin,' in a for a in args)
    command = args[args.index('--') + 1:]
    if flag == '--code-portable':
        # the portable job names no /mjs path (it writes its outputs into its own folder) and never a host
        assert '--build-portable' in command and '--build' not in command
        assert not any(a.startswith('/mjs') for a in command) and '--host' not in args and '--node' not in args
    gaps = [line for line in capsys.readouterr().out.splitlines() if line.startswith('MJS GAP:')]
    if flag == '--game-data':
        assert len(gaps) == 1 and 'no code-only snapshot' in gaps[0] and REV[:12] in gaps[0]
        assert ('sanitizer' if san else 'plain') in gaps[0]
    else:
        assert gaps == []


@pytest.mark.parametrize('san', [False, True])
def test_binary_build_lookup_error_falls_back_game_data_with_gap(fm, monkeypatch, capsys, san):
    def resolve(rev, root):
        raise subprocess.CalledProcessError(128, ['git'])
    calls = fake_build_submit(fm, monkeypatch, resolve)
    fm.build_binary(REV, san=san, timeout=30)
    assert '--game-data' in calls[0] and '--home-only' not in calls[0] and '--code-only' not in calls[0] and '--code-portable' not in calls[0]
    gaps = [line for line in capsys.readouterr().out.splitlines() if line.startswith('MJS GAP:')]
    assert len(gaps) == 1 and 'lookup failed' in gaps[0]


@pytest.mark.parametrize('san', [False, True])
def test_binary_build_one_key_per_build_and_identical_retry(fm, monkeypatch, san):
    """A submit timeout retries the identical argv (same --key, same route), so MJS returns the one job: no second build."""
    fake_build_submit(fm, monkeypatch, lambda rev, root: (Path('/invented/snapshot'), 'b' * 64, 'split'))
    submits = []
    def flaky(args, **kw):
        submits.append(list(args))
        if len(submits) == 1:
            raise subprocess.TimeoutExpired(args, 1)
        portable_outputs(fm, '261202-123456-abcdef')
        return subprocess.CompletedProcess(args, 0, '261202-123456-abcdef\n')
    monkeypatch.setattr(fm.mjs_submit.subprocess, 'run', flaky)
    fm.build_binary(REV, san=san, timeout=30)
    assert len(submits) == 2 and submits[0] == submits[1]
    key = submits[0][submits[0].index('--key') + 1]
    assert key.startswith(f'mml-ft-build-{REV}-build-')
    assert '--code-portable' in submits[0]
    receipts = list((fm.RUNS).glob('*.job.json'))
    assert len(receipts) == 1 and json.loads(receipts[0].read_text())['key'] == key


JOB_P, JOB_G, JOB_C, JOB_H = ('261213-000001-aaaaaa', '261213-000002-bbbbbb',
                              '261213-000003-cccccc', '261213-000004-dddddd')
ROUTE_JOB = {'--code-portable': JOB_P, '--game-data': JOB_G, '--code-only': JOB_C, '--home-only': JOB_H}


def route_of(args):
    return next(r for r in ROUTE_JOB if r in args)


def fake_routes(fm, monkeypatch, outcomes, san=False):
    """Fake MJS per route: OUTCOMES maps a route to 'ok', 'submit' (run.py exit 2 with an MJS GAP line, nothing submitted),
    'failed' (the job ends failed) or 'outputs' (done/0 but nothing copied back). Returns the submitted argv lists."""
    monkeypatch.setattr(fm.codesnap, 'resolve', lambda rev, root: (Path('/invented/snapshot'), 'b' * 64, 'split'))
    submits = []
    def submit(args, key, **kw):
        submits.append(list(args))
        route = route_of(args)
        if outcomes[route] == 'submit':
            return subprocess.CompletedProcess(args, 2, 'MJS GAP: portable code preparation job x failed; nothing submitted\n')
        if route != '--code-only' and outcomes[route] == 'ok':
            portable_outputs(fm, ROUTE_JOB[route], san=san)
        return subprocess.CompletedProcess(args, 0, ROUTE_JOB[route] + '\n')
    monkeypatch.setattr(fm.mjs_submit, 'submit', submit)
    def status(job):
        route = next(r for r, j in ROUTE_JOB.items() if j == job)
        bad = outcomes[route] == 'failed'
        return dict(id=job, state='failed' if bad else 'done', exit=1 if bad else 0, node='invented-node', reason='synthetic')
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda args, **kw:
        json.dumps(status(args[2])) if args[1] == 'status' else 'synthetic build log')
    def run(args, **kw):
        if list(args[:2]) != ['mjs', 'wait']:
            pytest.fail('unexpected scheduler command: ' + repr(args))
        return subprocess.CompletedProcess(args, 0)
    monkeypatch.setattr(fm.subprocess, 'run', run)
    real_digest = fm.binary_digest
    def digest(binary, rev):
        # Only the code-only route writes directly into the run folder.
        if route_of(submits[-1]) == '--code-only' and not binary.exists():
            binary.write_bytes(b'invented house binary')
            fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=rev, dirty=False,
                sha256=fm.build_rev.sha256_file(binary))))
            fm.inventory_path(binary).write_text(json.dumps(dict(version=1, rev=rev, san=san,
                sha256=fm.build_rev.sha256_file(binary), names=['Alpha'])))
        return real_digest(binary, rev)
    monkeypatch.setattr(fm, 'binary_digest', digest)
    return submits


@pytest.mark.parametrize('fault', ['submit', 'failed', 'outputs'])
def test_build_fallback_order_portable_then_game_data(fm, monkeypatch, capsys, fault):
    """A --code-portable build that cannot finish (preparation GAP, a failed job, or no outputs copied back) is one MJS GAP
    line and then the --game-data build under its own key; the home route is not reached."""
    submits = fake_routes(fm, monkeypatch, {'--code-portable': fault, '--game-data': 'ok', '--home-only': 'ok'})
    binary = fm.build_binary(REV, san=False, timeout=30)
    assert [route_of(a) for a in submits] == ['--code-portable', '--game-data']
    keys = [a[a.index('--key') + 1] for a in submits]
    assert len(set(keys)) == 2 and all(k.startswith(f'mml-ft-build-{REV}-build-') for k in keys)
    out = capsys.readouterr().out
    gaps = [line for line in out.splitlines() if line.startswith('MJS GAP: functest')]
    assert len(gaps) == 1 and '--code-portable' in gaps[0] and '--game-data' in gaps[0]
    assert binary.parent.parent == fm.RUNS and fm.prepared_names(binary, REV) == ['Alpha']


def test_build_fallback_order_code_only_before_home(fm, monkeypatch, capsys):
    """When a snapshot resolved and both portable routes fail, --code-only (disc-free image job on the snapshot) runs
    under its own key before --home-only."""
    submits = fake_routes(fm, monkeypatch, {'--code-portable': 'outputs', '--game-data': 'failed',
                                            '--code-only': 'ok', '--home-only': 'failed'}, san=False)
    binary = fm.build_binary(REV, san=False, timeout=30)
    assert [route_of(a) for a in submits] == ['--code-portable', '--game-data', '--code-only']
    keys = [a[a.index('--key') + 1] for a in submits]
    assert len(set(keys)) == 3 and all(k.startswith(f'mml-ft-build-{REV}-build-') for k in keys)
    gaps = [line for line in capsys.readouterr().out.splitlines() if line.startswith('MJS GAP: functest')]
    assert len(gaps) == 2 and '--game-data' in gaps[0] and '--code-only' in gaps[1]
    assert binary.parent.parent == fm.RUNS and fm.prepared_names(binary, REV) == ['Alpha']


def test_build_fallback_order_ends_home_then_fails(fm, monkeypatch, capsys):
    """Order: --code-portable, --game-data, --code-only, --home-only, each once; all four failing is an error, never a PASS."""
    submits = fake_routes(fm, monkeypatch, {'--code-portable': 'outputs', '--game-data': 'failed',
                                            '--code-only': 'failed', '--home-only': 'ok'}, san=True)
    fm.build_binary(REV, san=True, timeout=30)
    assert [route_of(a) for a in submits] == ['--code-portable', '--game-data', '--code-only', '--home-only']
    assert all('--san' in a for a in submits)
    gaps = [line for line in capsys.readouterr().out.splitlines() if line.startswith('MJS GAP: functest')]
    assert len(gaps) == 3 and '--code-only' in gaps[1] and '--home-only' in gaps[2]
    submits.clear()
    fake_routes(fm, monkeypatch, {'--code-portable': 'submit', '--game-data': 'failed',
                                  '--code-only': 'failed', '--home-only': 'failed'}, san=True)
    with pytest.raises(ValueError, match='failed'):
        fm.build_binary(REV, san=True, timeout=30)
    assert 'functest-build: PASS' not in capsys.readouterr().out


def test_portable_build_outputs_land_where_consumers_read(fm, monkeypatch, capsys):
    """The portable job's copied-back binary, sidecar and inventory (MJS: /mjs/jobs/<id>/work/functest-build/) are copied
    into the run folder, where ensure_binary and functest_farm.py read them (real provenance and inventory checks)."""
    submits = fake_routes(fm, monkeypatch, {'--code-portable': 'ok', '--game-data': 'failed', '--home-only': 'failed'})
    binary = fm.build_binary(REV, san=False, timeout=30)
    assert [route_of(a) for a in submits] == ['--code-portable']
    assert binary.parent.parent == fm.RUNS and binary.name == 'pc_functest'
    assert sorted(p.name for p in binary.parent.iterdir()) == ['pc_functest', 'pc_functest.names.json', 'pc_functest.rev']
    source = fm.JOBS / JOB_P / 'work/functest-build/pc_functest'
    assert binary.read_bytes() == source.read_bytes()
    assert fm.prepared_names(binary, REV) == ['Alpha']
    assert fm.ensure_binary(binary, REV, san=False, timeout=30) == binary  # reused as is, no second build
    out = capsys.readouterr().out
    assert f'MJS {JOB_P}' in out and 'node invented-node' in out and 'MJS GAP:' not in out


@pytest.mark.parametrize('fault', ['symlink', 'missing-inventory', 'other-rev'])
def test_portable_outputs_are_checked_before_use(fm, monkeypatch, capsys, fault):
    """A symlinked or missing copied-back file, or one for another revision, is never used: GAP, then --game-data."""
    submits = fake_routes(fm, monkeypatch, {'--code-portable': 'ok', '--game-data': 'ok', '--home-only': 'failed'})
    real = fm.mjs_submit.submit
    def submit(args, key, **kw):
        result = real(args, key, **kw)
        out = fm.JOBS / JOB_P / 'work/functest-build'
        if '--code-portable' in args:
            if fault == 'symlink':
                (out / 'pc_functest.rev').unlink()
                (out / 'pc_functest.rev').symlink_to('/invented/elsewhere')
            elif fault == 'missing-inventory':
                (out / 'pc_functest.names.json').unlink()
            else:
                portable_outputs(fm, JOB_P, rev='c' * 40)
        return result
    monkeypatch.setattr(fm.mjs_submit, 'submit', submit)
    binary = fm.build_binary(REV, san=False, timeout=30)
    assert [route_of(a) for a in submits] == ['--code-portable', '--game-data']
    assert fm.prepared_names(binary, REV) == ['Alpha']
    gaps = [line for line in capsys.readouterr().out.splitlines() if line.startswith('MJS GAP:')]
    assert len(gaps) == 1 and JOB_P in gaps[0]


@pytest.mark.parametrize('outcome', ['failed', 'outputs', 'ok'])
def test_missing_game_inputs_does_not_retry_home_twice(fm, monkeypatch, outcome):
    calls = fake_routes(fm, monkeypatch, {'--game-data': outcome}, san=True)
    monkeypatch.setattr(fm.codesnap, 'resolve', lambda *args: None)
    submit = fm.mjs_submit.submit
    def missing(args, key):
        result = submit(args, key)
        result.stdout = ('MJS GAP: game inputs missing (key x); fell back to --home-only (staged game entry, pinned names)\n'
                         + result.stdout)
        return result
    monkeypatch.setattr(fm.mjs_submit, 'submit', missing)
    if outcome == 'ok':
        binary = fm.build_binary(REV, san=True, timeout=30)
        assert fm.prepared_names(binary, REV, san=True) == ['Alpha']
    else:
        with pytest.raises(ValueError, match='binary build failed|copied back no'):
            fm.build_binary(REV, san=True, timeout=30)
    assert [route_of(a) for a in calls] == ['--game-data']


def game_entry_env(monkeypatch, job, layout):
    """Synthetic game/entry.sh environment after independent input resolution."""
    job.mkdir(exist_ok=True)
    disc, tools, expected = 'disc-' + 'a' * 64, 'tools-bin-' + 'c' * 64, 'expected-' + 'b' * 64
    disks = job / disc if layout == 'staged' else Path('/mjs/data/mml/disks')
    bin_dir = job / tools if layout != 'share' else Path('/mjs/data/mml/bin')
    master = job / expected if layout == 'staged' else Path('/mjs/data/mml/expected')
    monkeypatch.setenv('GAME_WORK', str(job))
    monkeypatch.setenv('MML_DISC', disc)
    monkeypatch.setenv('MML_EXPECTED', expected)
    monkeypatch.setenv('MML_EXPECTED_MASTER', str(master))
    monkeypatch.delenv('MML_TOOLS_BIN', raising=False)
    monkeypatch.setenv('MML_TOOLS_BIN_SUM' if layout == 'share' else 'MML_TOOLS_BIN', tools)
    monkeypatch.setenv('MML_GAME_DISKS', str(disks))
    monkeypatch.setenv('MML_GAME_BIN', str(bin_dir))
    return disks, bin_dir


@pytest.mark.parametrize('private', [False, 'share', 'staged', 'mixed'])
def test_build_worker_portable_writes_into_the_job_folder(fm, tmp_path, monkeypatch, private):
    """--build-portable (in a portable code job: cwd code-work/repo) writes the three outputs into the job's own folder's
    functest-build/, which MJS copies back; nothing under /mjs/runs."""
    job = tmp_path / 'job'
    root = job / 'code-work' / 'repo'
    binary = root / 'build/pc-san/pc_functest'
    binary.parent.mkdir(parents=True)
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setenv('MML_PORTABLE_CODE', '1')
    monkeypatch.setattr(fm.suite, 'committed', lambda *a: REV)
    monkeypatch.setattr(fm, 'prepare_checkout', lambda *a: None)
    def execute(args, **kw):
        if 'ninja' in args:
            binary.write_bytes(b'invented binary, never executed')
            fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False,
                sha256=fm.build_rev.sha256_file(binary))))
        return subprocess.CompletedProcess(args, 0, 'linux-vdso.so.1\n\tlibasan.so.8 => /x/libasan.so.8 (0x1)\n', '')
    monkeypatch.setattr(fm.subprocess, 'run', execute)
    monkeypatch.setattr(fm.fp, 'discover', lambda sup, path, *a: (['Alpha'], None))
    out = job / 'functest-build'
    if private:
        monkeypatch.delenv('MML_PORTABLE_CODE')
        game_entry_env(monkeypatch, job, private)
        shared = fm.RUNS / ('build-' + 'a' * 24)
        with pytest.raises(ValueError, match='missing private build output'):
            fm.build_worker(shared, REV, True)
        out.symlink_to(tmp_path, target_is_directory=True)
        with pytest.raises(ValueError, match='missing private build output'):
            fm.build_worker(shared, REV, True)
        out.unlink()
        out.mkdir()
        assert fm.build_worker(shared, REV, True) == 0
        assert not shared.exists()
    else:
        assert fm.build_worker(None, REV, True, portable=True) == 0
    assert sorted(p.name for p in out.iterdir()) == ['pc_functest', 'pc_functest.names.json', 'pc_functest.rev']
    assert fm.prepared_names(out / 'pc_functest', REV, san=True) == ['Alpha']
    monkeypatch.delenv('MML_PORTABLE_CODE', raising=False)
    with pytest.raises(ValueError, match='portable'):
        fm.build_worker(None, REV, True, portable=True)


def test_build_worker_missing_runtime_is_an_mjs_gap(fm, tmp_path, monkeypatch):
    """A built binary whose shared library (the sanitizer runtime) is missing on the job's host fails as an MJS GAP."""
    runs = tmp_path / 'runs'
    run = runs / ('build-' + 'a' * 24)
    run.mkdir(parents=True)
    root = tmp_path / 'repo'
    binary = root / 'build/pc-san/pc_functest'
    binary.parent.mkdir(parents=True)
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setattr(fm, 'RUNS', runs)
    monkeypatch.setattr(fm.suite, 'committed', lambda *a: REV)
    def execute(args, **kw):
        if 'ninja' in args:
            binary.write_bytes(b'invented')
            fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False,
                sha256=fm.build_rev.sha256_file(binary))))
        return subprocess.CompletedProcess(args, 0, '\tlibasan.so.8 => not found\n', '')
    monkeypatch.setattr(fm.subprocess, 'run', execute)
    monkeypatch.setattr(fm.fp, 'discover', lambda *a: pytest.fail('ran a binary missing its runtime'))
    with pytest.raises(ValueError, match='MJS GAP'):
        fm.build_worker(run, REV, True)


def test_prepared_checkout_in_a_portable_job_keeps_the_entry_links(fm, tmp_path, monkeypatch):
    """In a portable code job the entry linked .venv/bin itself (to its closure) and excluded them: only the snapshot check."""
    (tmp_path / 'bin').symlink_to('/invented/code-work/tools/psx')
    monkeypatch.setattr(fm, 'ROOT', tmp_path)
    monkeypatch.setenv('MJS_NODE', 'invented-farm-node')
    monkeypatch.setenv('MML_PORTABLE_CODE', '1')
    checked = []
    monkeypatch.setattr(fm.codesnap, 'require_checkout', lambda root: checked.append(root))
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda *a, **kw: pytest.fail('touched the exclude file'))
    fm.prepare_checkout()
    assert checked == [tmp_path]


@pytest.mark.parametrize('queue_seconds,run_seconds,passes', [(90, 2, True), (0, 40, False)])
def test_build_timeout_counts_runtime_and_cancels_abandoned_job(
        fm, monkeypatch, queue_seconds, run_seconds, passes, capsys):
    """Synthetic scheduler clock: queue delay exceeds the entire build budget."""
    job = '261210-123456-abcdef'
    clock = [1000.0]
    submitted = clock[0]
    calls = []
    cancelled = []
    monkeypatch.setattr(fm.codesnap, 'resolve', lambda rev, root: None)
    monkeypatch.setattr(fm.mjs_submit, 'submit', lambda *a, **kw:
        subprocess.CompletedProcess([], 0, job + '\n'))
    # Patch the stdlib module so the unchanged implementation can run this test too.
    import time
    monkeypatch.setattr(time, 'time', lambda: clock[0])

    def state():
        elapsed = clock[0] - submitted
        if cancelled:
            return dict(id=job, state='cancelled', exit=None, started=submitted + queue_seconds)
        if elapsed < queue_seconds:
            return dict(id=job, state='queued', exit=None, started=None)
        return dict(id=job, state='done' if elapsed >= queue_seconds + run_seconds else 'running',
                    exit=0 if elapsed >= queue_seconds + run_seconds else None,
                    started=submitted + queue_seconds)

    def fake_run(args, **kw):
        calls.append(args)
        if args[:2] == ['mjs', 'wait']:
            limit = float(args[args.index('--timeout') + 1])
            clock[0] = min(clock[0] + limit, submitted + queue_seconds + run_seconds)
            return subprocess.CompletedProcess(args, 0 if state()['state'] == 'done' else 124)
        if args[:2] == ['mjs', 'cancel']:
            cancelled.append(job)
            return subprocess.CompletedProcess(args, 0)
        pytest.fail('unexpected scheduler command: ' + repr(args))

    monkeypatch.setattr(fm.subprocess, 'run', fake_run)
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda args, **kw:
        json.dumps(state()) if 'status' in args else 'synthetic build log')
    monkeypatch.setattr(fm, 'binary_digest', lambda *a: 'b' * 64)
    monkeypatch.setattr(fm, 'prepared_names', lambda *a, **kw: ['Alpha'])
    if passes:
        portable_outputs(fm, job)
        fm.build_binary(REV, san=False, timeout=10)
        assert 'functest-build: PASS' in capsys.readouterr().out
        assert not cancelled
    else:
        with pytest.raises(ValueError, match='cancelled'):
            fm.build_binary(REV, san=False, timeout=10)
        assert cancelled == [job]
        assert clock[0] <= submitted + queue_seconds + 10


@pytest.mark.parametrize('fault', ['rev', 'dirty', 'hash', 'missing', 'symlink'])
def test_reuse_requires_clean_exact_revision_and_hash(fm, binary, fault, tmp_path):
    side = fm.build_rev.sidecar(binary)
    rec = json.loads(side.read_text())
    if fault == 'missing':
        side.unlink()
    elif fault == 'symlink':
        link = tmp_path / 'linked'
        link.symlink_to(binary)
        binary = link
    else:
        rec[{'rev':'rev', 'dirty':'dirty', 'hash':'sha256'}[fault]] = {'rev':'b'*40, 'dirty':True, 'hash':'0'*64}[fault]
        side.write_text(json.dumps(rec))
    assert fm.binary_digest(binary, REV) is None


def test_stage_copies_only_verified_content(fm, binary, tmp_path):
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage')
    assert fm.BIN_RE.fullmatch(staged.name)
    assert staged.name == 'pc_functest-plain-' + fm.build_rev.sha256_file(binary)
    assert sorted(p.name for p in staged.parent.iterdir()) == [staged.name]
    assert staged.read_bytes() == binary.read_bytes()


def test_staging_uses_neutral_managed_root(fm, binary, tmp_path, monkeypatch):
    monkeypatch.delenv('MML_TMPDIR', raising=False)
    monkeypatch.setattr(Path, 'home', classmethod(lambda cls: tmp_path))
    assert fm.staging_root() == tmp_path / '.cache/mml-tmp/functest-portable'
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'managed'))
    staged = fm.stage_binary(binary, REV, san=False)
    assert staged.parent.parent == tmp_path / 'managed/functest-portable'


def test_inside_mjs_cannot_stage_a_child_input(fm, binary, tmp_path, monkeypatch):
    monkeypatch.setenv('MJS_NODE', 'invented-house')
    with pytest.raises(ValueError, match='submitting host'):
        fm.stage_binary(binary, REV, san=False)
    assert not (tmp_path / 'scratch').exists()


@pytest.mark.parametrize('state,finished,expected', [
    ('done', True, False), ('failed', True, False), ('cancelled', True, False),
    ('lost', True, False), ('queued', False, True), ('running', False, True),
    ('running', True, True), ('done', False, True), ('unknown', True, True),
    ('unconfirmed', True, True), ('wrong-group', True, True), ('unreadable', True, True),
])
def test_next_run_prunes_only_confirmed_terminal_groups(fm, binary, tmp_path, monkeypatch,
                                                       state, finished, expected):
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'managed'))
    monkeypatch.setattr(fm, 'RUNS', tmp_path / 'runs')
    monkeypatch.setattr(fm, 'active_owner', lambda record: False)
    staged = fm.stage_binary(binary, REV, san=False)
    group = 'g261202-123456-abcdef'
    fm.submitting(staged, [payload()], key='synthetic-key',
                  group=None if state == 'unconfirmed' else group)
    receipt = fm.receipt_path(staged.parent)
    assert json.loads(receipt.read_text())['key'] == 'synthetic-key'
    def result(queried):
        assert queried == group
        if state == 'unreadable':
            raise subprocess.TimeoutExpired(['mjs', 'result'], 1)
        return dict(group='g261202-123456-000000' if state == 'wrong-group' else group,
                    finished=finished, jobs=[dict(state=state)])
    monkeypatch.setattr(fm.suite, 'group_result', result)
    monkeypatch.setattr(fm, 'build_binary', lambda *a, **kw: pytest.fail('rebuilt valid binary'))
    assert fm.ensure_binary(binary, REV, san=False, timeout=60) == binary
    assert staged.exists() == expected and receipt.exists() == expected


def test_prune_preserves_live_or_foreign_submitters(fm, tmp_path, monkeypatch):
    directory = tmp_path / 'binary-live'
    directory.mkdir()
    fm.retain(directory, group='g261202-123456-abcdef')
    monkeypatch.setattr(fm.suite, 'group_result', lambda *a: pytest.fail('queried an active caller'))
    fm.prune(tmp_path)
    assert directory.exists() and fm.receipt_path(directory).exists()
    assert fm.active_owner(dict(host='invented-other-host', pid=os.getpid()))
    record = dict(host=fm.socket.gethostname(), pid=os.getpid())
    def dead(*a):
        raise ProcessLookupError
    monkeypatch.setattr(fm.os, 'kill', dead)
    assert not fm.active_owner(record)
    def denied(*a):
        raise PermissionError
    monkeypatch.setattr(fm.os, 'kill', denied)
    assert fm.active_owner(record)


@pytest.mark.parametrize('verified', [True, False])
def test_build_copy_removed_only_after_verified_staging(fm, binary, tmp_path, monkeypatch, verified):
    monkeypatch.setattr(fm, 'RUNS', tmp_path / 'runs')
    run = fm.suite.shared_run(fm.RUNS / ('build-' + 'a'*24))
    source = run / 'pc_functest'
    source.write_bytes(binary.read_bytes())
    fm.build_rev.sidecar(source).write_bytes(fm.build_rev.sidecar(binary).read_bytes())
    fm.retain(run, job='261202-123456-abcdef')
    digest = fm.build_rev.sha256_file
    destination = tmp_path / 'binary-staged'
    if not verified:
        monkeypatch.setattr(fm.build_rev, 'sha256_file',
                            lambda path: '0'*64 if path.parent == destination else digest(path))
        with pytest.raises(ValueError, match='changed while staging'):
            fm.stage_binary(source, REV, san=False, directory=destination)
    else:
        staged = fm.stage_binary(source, REV, san=False, directory=destination)
        assert staged.read_bytes() == binary.read_bytes()
    assert run.exists() == (not verified)
    assert fm.receipt_path(run).exists() == (not verified)


@pytest.mark.parametrize('state', ['queued', 'running', 'done', 'failed', 'cancelled', 'lost'])
def test_shared_build_receipt_keeps_pending_outputs(fm, tmp_path, monkeypatch, state):
    root = tmp_path / 'runs'
    directory = fm.suite.shared_run(root / ('build-' + 'a'*24))
    (directory / 'pc_functest').write_text('invented output')
    fm.retain(directory, job='261202-123456-abcdef')
    monkeypatch.setattr(fm, 'active_owner', lambda record: False)
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda *a, **kw: json.dumps(
        dict(id='261202-123456-abcdef', state=state)))
    fm.prune(root)
    assert directory.exists() == (state in {'queued', 'running'})


def test_portable_submit_pins_exact_input_and_caps(fm, binary, tmp_path, monkeypatch):
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage')
    calls = []
    monkeypatch.setattr(fm.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0, 'g261202-123456-abcdef\n'))
    assert fm.submit_portable(REV, staged, ['invented'], cpus=1, timeout=60, key='synthetic-key') == 'g261202-123456-abcdef'
    args, = calls
    assert args[:2] == ['mjs', 'map'] and args.count('--portable') == 1
    assert '--when' not in args and '--image' not in args and '--game-data' not in args
    assert [args[i+1] for i,x in enumerate(args) if x == '--input'] == [str(staged)]
    assert args[args.index('-c')+1] == '1' and args[args.index('-m')+1] == '6G'
    assert args[args.index('-t')+1] == '60' and args[args.index('--key')+1] == 'synthetic-key'
    command = args[args.index('--')+1:args.index(':::')]
    assert command[0] == 'python3' and '/opt/' not in command[0]
    assert not any('/mjs/' in x for x in command)
    for cpus in (0, 17):
        with pytest.raises(ValueError):
            fm.submit_portable(REV, staged, ['invented'], cpus=cpus, timeout=60, key='synthetic-key')


@pytest.fixture
def batch_argv(fm, binary, tmp_path, monkeypatch):
    """Exercise the real map argv and packing with synthetic names and verdicts."""
    import functest_farm as ff
    names = [f'Function{i:03}' for i in range(100)]
    estimates = {name: 1 for name in names}
    calls, items = [], []
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    monkeypatch.setattr(ff.fp, 'confine_times', lambda *a: tmp_path / 'times')
    monkeypatch.setattr(ff.fp, 'discover', lambda *a: pytest.fail('host executed binary discovery'))
    monkeypatch.setattr(fm, 'prepared_names', lambda *a, **kw: list(names))
    monkeypatch.setattr(ff.fp, 'load_times', lambda *a: estimates)
    monkeypatch.setattr(ff.mjs_suite, 'committed', lambda *a: REV)
    monkeypatch.setattr(ff.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setattr(fm, 'ensure_binary', lambda *a, **kw: binary)
    def submit(args, **kw):
        calls.append(args)
        items.extend(args[args.index(':::') + 1:])
        return subprocess.CompletedProcess(args, 0, 'g261202-123456-abcdef\n')
    monkeypatch.setattr(fm.subprocess, 'run', submit)
    monkeypatch.setattr(ff.mjs_suite, 'wait_group', lambda *a: dict(finished=True, jobs=[
        dict(id=f'261202-123456-{i:06x}', item=item, state='done', exit=0)
        for i, item in enumerate(items)]))
    def log(args, **kw):
        spec = json.loads(base64.urlsafe_b64decode(items[int(args[-1].rsplit('-', 1)[1], 16)]))
        return 'mjs-ft-batch: ' + json.dumps(dict(names=spec['names'], code=0,
            summary=f"pc-functest: PASS (7 checks, {len(spec['names'])} function(s))"))
    monkeypatch.setattr(ff.subprocess, 'check_output', log)
    return ff, names, estimates, calls, items


def test_portable_batches_preserve_requested_parallelism(batch_argv):
    ff, names, _, calls, items = batch_argv
    assert ff.main(['-j', '8']) == 0
    args, = calls
    assert len(items) == 32
    assert args[args.index('-c') + 1] == '1' and args[args.index('-m') + 1] == '6G'
    assert '--portable' in args and '--when' not in args
    batches = [json.loads(base64.urlsafe_b64decode(item))['names'] for item in items]
    assert sorted(name for batch in batches for name in batch) == names


@pytest.mark.parametrize('variable', ['MJS_NODE', 'MJS_JOB_ID'])
def test_nested_function_client_refuses_before_preparation_or_submission(batch_argv, fm, monkeypatch, capsys, variable):
    ff, names, _, calls, items = batch_argv
    monkeypatch.setenv(variable, 'invented-tip-job')
    def forbidden(*a, **kw):
        pytest.fail('nested client prepared, submitted or ran work')
    monkeypatch.setattr(fm, 'ensure_binary', forbidden)
    monkeypatch.setattr(ff.fp, 'run', forbidden)
    assert ff.main(['--only', names[0], '--only', names[1], '-j', '2']) == 2
    assert 'submitting host' in capsys.readouterr().err
    assert calls == items == []


@pytest.mark.parametrize('reason', ['dirty', 'offline'])
def test_plain_tip_job_never_turns_scheduler_gap_into_backend(batch_argv, fm, monkeypatch, reason):
    ff, _, _, calls, _ = batch_argv
    monkeypatch.setenv('MJS_NODE', 'invented-tip-host')
    monkeypatch.setattr(fm, 'prepare_checkout', lambda: None)
    if reason == 'dirty':
        monkeypatch.setattr(ff.mjs_suite, 'committed', lambda *a: (_ for _ in ()).throw(ValueError('dirty')))
    else:
        monkeypatch.setattr(ff.mjs_suite, 'reachable', lambda: False)
    monkeypatch.setattr(ff.fp, 'discover', lambda *a: pytest.fail('gap discovered or ran a binary'))
    assert ff.main([]) == 2
    assert calls == []


def test_longest_function_bounds_its_portable_batch(batch_argv):
    ff, names, estimates, _, items = batch_argv
    estimates[names[0]] = 774
    assert ff.main(['-j', '8']) == 0
    batches = [json.loads(base64.urlsafe_b64decode(item))['names'] for item in items]
    assert len(batches) == 32 and batches[0] == [names[0]]
    assert max(sum(estimates[name] for name in batch) for batch in batches) == 774


def test_house_group_removes_shared_binary_after_terminal_result(batch_argv, fm, tmp_path, monkeypatch):
    ff, _, _, calls, items = batch_argv
    monkeypatch.setattr(fm, 'RUNS', tmp_path / 'runs')
    wait = ff.mjs_suite.wait_group
    def terminal(*a):
        directories = fm.house_directories(items)
        assert len(directories) == 1
        directory, = directories
        assert directory.exists() and fm.receipt_path(directory).exists()
        return wait(*a)
    monkeypatch.setattr(ff.mjs_suite, 'wait_group', terminal)
    assert ff.main(['--non-portable', '-j', '8']) == 0
    assert len(items) == 4
    args, = calls
    assert '--portable' not in args and args[args.index('-m') + 1] == '12G'
    assert list(fm.RUNS.iterdir()) == []
    assert list(fm.staging_root().iterdir()) == []


@pytest.mark.parametrize('terminal', [False, True])
def test_next_run_prunes_shared_house_copy_only_after_terminal(fm, binary, tmp_path, monkeypatch, terminal):
    monkeypatch.setattr(fm, 'RUNS', tmp_path / 'runs')
    monkeypatch.setattr(fm, 'active_owner', lambda record: False)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'binary-staged')
    items = fm.house_payloads(staged, [payload()], rev=REV)
    group = 'g261202-123456-abcdef'
    fm.submitting(staged, items, key='synthetic-key', group=group)
    monkeypatch.setattr(fm.suite, 'group_result', lambda *a: dict(group=group, finished=terminal,
        jobs=[dict(state='done' if terminal else 'running')]))
    directory, = fm.house_directories(items)
    assert next(directory.iterdir()).read_bytes() == binary.read_bytes()
    fm.prune(fm.RUNS)
    assert directory.exists() == (not terminal)
    assert fm.receipt_path(directory).exists() == (not terminal)


def payload():
    return base64.urlsafe_b64encode(json.dumps(dict(names=['Alpha'], san=False, timeout=120, mem_gb=0,
        verbose=False, caps={})).encode()).decode()


@pytest.mark.parametrize('report', [False, True])
def test_sanitizer_worker_keeps_environment_and_rejects_zero_exit_report(fm, binary, tmp_path, report):
    binary.write_text('#!/bin/sh\nif [ "$1" = --list ]; then echo Alpha; exit 0; fi\n'
        '[ "$ASAN_OPTIONS" = detect_leaks=1 ] && [ "$UBSAN_OPTIONS" = halt_on_error=1 ] || exit 3\n'
        + ('echo "runtime error: invented sanitizer control"\n' if report else '')
        + 'echo "pc-functest: PASS (7 checks, 1 function(s))"\n')
    fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False,
        sha256=fm.build_rev.sha256_file(binary))))
    staged = fm.stage_binary(binary, REV, san=True, directory=tmp_path / 'stage')
    spec = json.loads(base64.urlsafe_b64decode(payload()))
    spec.update(san=True, asan_options='detect_leaks=1', ubsan_options='halt_on_error=1')
    item = base64.urlsafe_b64encode(json.dumps(spec).encode()).decode()
    command = [item if arg == '{}' else arg for arg in fm.portable_command(staged)]
    work = tmp_path / 'worker-cwd'
    work.mkdir()
    p = subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=120,
                       env={**os.environ, 'MJS_INPUTS': str(staged.parent)})
    assert p.returncode == (1 if report else 0), p.stdout + p.stderr


def test_sanitizer_submit_pins_build_runtime_image(fm, binary, tmp_path, monkeypatch):
    staged = fm.stage_binary(binary, REV, san=True, directory=tmp_path / 'stage')
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda args, **kw:
        (ROOT / args[-1].split(':', 1)[1]).read_bytes())
    calls = []
    def submit(args, **kw):
        calls.append(args)
        return subprocess.CompletedProcess(args, 0, 'g261202-123456-abcdef\n')
    monkeypatch.setattr(fm.subprocess, 'run', submit)
    fm.submit_portable(REV, staged, [payload()], cpus=2, timeout=30, key='synthetic-san')
    args, = calls
    assert args[args.index('--image') + 1] == fm.mjs_run.image_tag()
    assert '--portable' not in args and '--game-data' not in args
    assert not any(option in args for option in ('--host', '--node', '--when'))
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda *a, **kw: b'wrong image inputs')
    with pytest.raises(ValueError, match='image inputs differ'):
        fm.submit_portable(REV, staged, [payload()], cpus=2, timeout=30, key='synthetic-wrong')
    assert len(calls) == 1


@pytest.mark.parametrize('corrupt', [False, True])
def test_portable_worker_checks_hash_before_execution(fm, binary, tmp_path, corrupt):
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage')
    if corrupt:
        staged.write_text('#!/bin/sh\necho EXECUTED-CORRUPT-BINARY\n')
    command = fm.portable_command(staged)
    command = [payload() if x == '{}' else x for x in command]
    p = subprocess.run(command, cwd=staged.parent, capture_output=True, text=True, timeout=120,
                       env={**os.environ, 'MML_LOCAL_SLOTS':'0'})
    if corrupt:
        assert p.returncode == 2 and 'hash' in p.stderr and 'EXECUTED' not in p.stdout
    else:
        assert p.returncode == 0, p.stdout + p.stderr
        record = json.loads(p.stdout.split('mjs-ft-batch: ')[1])
        assert record['summary'] == 'pc-functest: PASS (7 checks, 1 function(s))'
        assert record['names'] == ['Alpha'] and record['code'] == 0
        assert 'python=' in p.stdout and 'libc=' in p.stdout


def test_missing_binary_uses_one_build_and_never_local(fm, tmp_path, monkeypatch):
    calls = []
    def failed(*a, **kw):
        calls.append(a)
        raise ValueError('binary build failed: synthetic')
    monkeypatch.setattr(fm, 'build_binary', failed)
    with pytest.raises(ValueError, match='binary build failed'):
        fm.ensure_binary(tmp_path / 'absent', REV, san=False, timeout=60)
    assert len(calls) == 1


def test_valid_caller_binary_avoids_build(fm, binary, monkeypatch):
    monkeypatch.setattr(fm, 'build_binary', lambda *a, **kw: pytest.fail('rebuilt valid caller binary'))
    assert fm.ensure_binary(binary, REV, san=False, timeout=60) == binary


@pytest.mark.parametrize('fault', ['missing', 'rev', 'hash', 'san', 'duplicates', 'invalid', 'symlink'])
def test_inventory_must_match_the_prepared_binary(fm, binary, monkeypatch, tmp_path, fault):
    path = fm.inventory_path(binary)
    record = json.loads(path.read_text())
    if fault == 'missing':
        path.unlink()
    elif fault == 'symlink':
        source = tmp_path / 'names-source'
        path.rename(source)
        path.symlink_to(source)
    else:
        field, value = {'rev': ('rev', 'b'*40), 'hash': ('sha256', '0'*64), 'san': ('san', True),
                        'duplicates': ('names', ['Alpha', 'Alpha']), 'invalid': ('names', ['../Alpha'])}[fault]
        record[field] = value
        path.write_text(json.dumps(record))
    with pytest.raises(ValueError):
        fm.prepared_names(binary, REV)
    calls = []
    monkeypatch.setattr(fm, 'build_binary', lambda *a, **kw: calls.append(True) or binary)
    assert fm.ensure_binary(binary, REV, san=False, timeout=60) == binary
    assert calls == [True]


@pytest.mark.parametrize('private,fault', [
    (False, None), (False, 'extra'), (False, 'wrong-link'),
    ('share', None), ('mixed', None), ('staged', None), ('staged', 'disks'),
    ('mixed', 'bin'), ('share', 'extract'), ('share', 'extra')])
def test_prepared_checkout_ignores_only_verified_mjs_links(fm, tmp_path, monkeypatch, private, fault):
    root = tmp_path / 'repo'
    root.mkdir()
    subprocess.run(['git', 'init', '-q', str(root)], check=True)
    subprocess.run(['git', '-C', str(root), '-c', 'user.name=Test', '-c', 'user.email=test@example.invalid',
                    'commit', '-qm', 'synthetic', '--allow-empty'], check=True)
    targets = {'.venv': '/opt/venv', 'bin': '/mjs/data/mml/bin', 'disks': '/mjs/data/mml/disks'}
    monkeypatch.delenv('MML_DISC', raising=False)
    if private:
        inputs = tmp_path / 'inputs'
        disks, bin_dir = game_entry_env(monkeypatch, inputs, private)
        targets.update(disks=disks, bin=bin_dir, extract=tmp_path / 'extract')
        if fault in ('disks', 'extract', 'bin'):
            targets[fault] = tmp_path / 'wrong' / targets[fault].name
    for name, target in targets.items():
        (root / name).symlink_to(target)
    if fault == 'extra':
        (root / 'uncommitted.c').write_text('invented input')
    elif fault == 'wrong-link':
        (root / 'bin').unlink()
        (root / 'bin').symlink_to('/invented/wrong-tools')
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setenv('MJS_NODE', 'invented-node')
    prepare = getattr(fm, 'prepare_checkout', None)
    assert prepare is not None, 'prepared MJS checkout support absent'
    if fault:
        with pytest.raises(ValueError):
            prepare()
            fm.suite.committed(root)
    else:
        prepare()
        assert fm.suite.committed(root) == subprocess.check_output(
            ['git', '-C', str(root), 'rev-parse', 'HEAD'], text=True).strip()
        assert fm.build_rev.git_state(root)[1] is False


def test_prepared_checkout_accepts_ci_owned_directories(fm, tmp_path, monkeypatch):
    for name in ('.venv', 'bin', 'disks'):
        (tmp_path/name).mkdir()
    monkeypatch.setenv('MJS_NODE', 'invented-ci-host')
    monkeypatch.setattr(fm, 'ROOT', tmp_path)
    monkeypatch.setattr(fm.subprocess, 'check_output', lambda *a, **kw: pytest.fail('real directories were excluded'))
    fm.prepare_checkout()


def test_retry_is_nonportable_at_old_size(monkeypatch, tmp_path):
    import functest_farm as ff
    fm = getattr(ff, 'mjs_binary', None)
    assert fm is not None, 'portable batch dispatch absent'
    submissions = []
    monkeypatch.setattr(ff.fp, 'confine_times', lambda *a: tmp_path / 'times')
    monkeypatch.setattr(ff.fp, 'discover', lambda *a, **kw: pytest.fail('host executed discovery'))
    monkeypatch.setattr(fm, 'prepared_names', lambda *a, **kw: ['Alpha'])
    monkeypatch.setattr(ff.fp, 'load_times', lambda *a: {})
    monkeypatch.setattr(ff.mjs_suite, 'committed', lambda *a: REV)
    monkeypatch.setattr(ff.mjs_suite, 'reachable', lambda: True)
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.setattr(fm, 'ensure_binary', lambda p, *a, **kw: p)
    monkeypatch.setattr(fm, 'stage_binary', lambda *a, **kw: tmp_path / 'stage' / ('pc_functest-plain-'+'b'*64))
    monkeypatch.setattr(fm, 'house_payloads', lambda p, values, **kw: values)
    def submit(*args, **kw):
        values = args[2]
        submissions.append((kw, values))
        return 'g261202-123456-abcde' + str(len(submissions))
    monkeypatch.setattr(fm, 'submit_portable', submit)
    monkeypatch.setattr(ff.mjs_suite, 'submit_map', submit)
    def wait(*a):
        return dict(finished=True,jobs=[dict(id='261202-123456-abcdef', item=submissions[-1][1][0],
            state='failed' if len(submissions)==1 else 'done', exit=137 if len(submissions)==1 else 0)])
    monkeypatch.setattr(ff.mjs_suite, 'wait_group', wait)
    monkeypatch.setattr(ff.subprocess, 'check_output', lambda *a, **kw: 'mjs-ft-batch: '+json.dumps(dict(names=['Alpha'],code=0,
        summary='pc-functest: PASS (7 checks, 1 function(s))')))
    assert ff.main(['--max-jobs','1']) == 0
    assert submissions[0][0]['cpus'] == 1
    assert submissions[1][0]['memory'] == '24G'
    assert len(submissions) == 2


def test_build_failure_reports_no_verdict_without_local_execution(monkeypatch, tmp_path):
    import functest_farm as ff
    fm = getattr(ff, 'mjs_binary', None)
    assert fm is not None, 'portable binary build fallback absent'
    monkeypatch.setattr(ff.mjs_suite, 'committed', lambda *a: REV)
    monkeypatch.setattr(ff.mjs_suite, 'reachable', lambda: True)
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.setattr(ff.fp, 'confine_times', lambda *a: tmp_path / 'times')
    monkeypatch.setattr(ff.fp, 'run', lambda *a, **kw: pytest.fail('fell back to local tests'))
    monkeypatch.setattr(ff.fp, 'discover', lambda *a, **kw: pytest.fail('ran absent binary before build'))
    monkeypatch.setattr(fm, 'ensure_binary', lambda *a, **kw: (_ for _ in ()).throw(ValueError('binary build failed: synthetic')))
    assert ff.main([]) == 2


@pytest.mark.parametrize('outcome', ['submit-unconfirmed', 'wait-interrupted', 'unfinished', 'done'])
def test_binary_input_retained_until_group_is_confirmed_finished(monkeypatch, tmp_path, outcome):
    import functest_farm as ff
    staged = tmp_path / 'stage' / ('pc_functest-plain-' + 'b'*64)
    staged.parent.mkdir()
    staged.write_text('invented binary, never executed')
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.setattr(ff.fp, 'confine_times', lambda *a: tmp_path / 'times')
    monkeypatch.setattr(ff.fp, 'discover', lambda *a, **kw: pytest.fail('host executed discovery'))
    monkeypatch.setattr(ff.mjs_binary, 'prepared_names', lambda *a, **kw: ['Alpha'])
    monkeypatch.setattr(ff.fp, 'load_times', lambda *a: {})
    monkeypatch.setattr(ff.mjs_suite, 'committed', lambda *a: REV)
    monkeypatch.setattr(ff.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setattr(ff.mjs_binary, 'ensure_binary', lambda p, *a, **kw: p)
    monkeypatch.setattr(ff.mjs_binary, 'stage_binary', lambda *a, **kw: staged)
    items = []
    def submit(rev, binary, values, **kw):
        assert binary.exists()
        items.extend(values)
        if outcome == 'submit-unconfirmed':
            raise ValueError('submission unconfirmed; retain key synthetic')
        return 'g261202-123456-abcdef'
    def wait(*a):
        assert staged.exists(), 'queued jobs still need the submitter input'
        if outcome == 'wait-interrupted':
            raise subprocess.TimeoutExpired(['mjs', 'wait'], 1)
        return dict(finished=outcome == 'done', jobs=[dict(id='261202-123456-abcdef',
            item=items[0], state='done', exit=0)])
    monkeypatch.setattr(ff.mjs_binary, 'submit_portable', submit)
    monkeypatch.setattr(ff.mjs_suite, 'wait_group', wait)
    monkeypatch.setattr(ff.subprocess, 'check_output', lambda *a, **kw: 'mjs-ft-batch: '+json.dumps(
        dict(names=['Alpha'], code=0, summary='pc-functest: PASS (7 checks, 1 function(s))')))
    assert ff.main(['--max-jobs', '1']) == (0 if outcome == 'done' else 2)
    assert staged.exists() == (outcome != 'done')
    receipt = ff.mjs_binary.receipt_path(staged.parent)
    assert receipt.exists() == (outcome != 'done')
    if outcome != 'done':
        record = json.loads(receipt.read_text())
        assert record['key'].startswith('mml-ft-' + REV)
        assert record['group'] == (None if outcome == 'submit-unconfirmed' else 'g261202-123456-abcdef')


def test_build_worker_targets_only_functest_and_exports_bound_sidecar(fm, tmp_path, monkeypatch):
    root = tmp_path / 'repo'
    binary = root / 'build/pc/pc_functest'
    binary.parent.mkdir(parents=True)
    runs = tmp_path / 'runs'
    run = runs / ('build-' + 'a'*24)
    run.mkdir(parents=True)
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setattr(fm, 'RUNS', runs)
    monkeypatch.setattr(fm.suite, 'committed', lambda *a: REV)
    calls = []
    def execute(args, **kw):
        calls.append(args)
        if 'ninja' in args:
            binary.write_bytes(b'invented binary, never executed')
            fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False,
                sha256=fm.build_rev.sha256_file(binary))))
        return subprocess.CompletedProcess(args, 0)
    monkeypatch.setattr(fm.subprocess, 'run', execute)
    discovered = []
    monkeypatch.setattr(fm.fp, 'discover', lambda sup, path, *a: discovered.append(path) or (['Alpha', 'Beta'], None))
    assert fm.build_worker(run, REV, False) == 0
    ninja, = [a for a in calls if 'ninja' in a]
    assert ninja[-1] == 'build/pc/pc_functest'
    assert fm.binary_digest(run / 'pc_functest', REV) == fm.build_rev.sha256_file(binary)
    assert discovered == [binary]
    assert fm.prepared_names(run / 'pc_functest', REV) == ['Alpha', 'Beta']
    assert sorted(p.name for p in run.iterdir()) == ['pc_functest', 'pc_functest.names.json', 'pc_functest.rev']


@pytest.mark.parametrize('scratch', [True, False])
def test_portable_worker_temporary_files_go_to_mjs_scratch(fm, binary, tmp_path, scratch):
    # m7-scratchwork1: the batch's MML_TMPDIR (and the times file's build/) is in MJS's scratch folder, never copied back;
    # the invented binary drops a marker in MML_TMPDIR to show where the work files go
    binary.write_text('#!/bin/sh\nmkdir -p "$MML_TMPDIR" && : > "$MML_TMPDIR/marker"\n'
                      'if [ "$1" = --list ]; then echo Alpha; else echo "pc-functest: PASS (7 checks, 1 function(s))"; fi\n')
    fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False, sha256=fm.build_rev.sha256_file(binary))))
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage')
    command = [payload() if x == '{}' else x for x in fm.portable_command(staged)]
    job, folder = tmp_path / 'job', tmp_path / 'mjs-scratch'
    job.mkdir()
    folder.mkdir()
    env = {k: v for k, v in os.environ.items() if k not in ('MJS_SCRATCH', 'MML_TMPDIR')}
    env.update(MJS_INPUTS=str(staged.parent), MML_LOCAL_SLOTS='0', **({'MJS_SCRATCH': str(folder)} if scratch else {}))
    p = subprocess.run(command, cwd=job, capture_output=True, text=True, timeout=120, env=env)
    assert p.returncode == 0, p.stdout + p.stderr
    assert json.loads(p.stdout.split('mjs-ft-batch: ')[1])['summary'] == 'pc-functest: PASS (7 checks, 1 function(s))'
    if scratch:
        # before the fix the marker (every batch's temporary files) landed in job/scratch
        assert (folder / 'scratch/marker').is_file() and list(job.iterdir()) == []
        assert 'MJS_SCRATCH' not in p.stderr
    else:
        assert (job / 'scratch/marker').is_file() and 'no usable MJS_SCRATCH' in p.stderr


def test_portable_clone_ignores_only_the_recreated_submodule_gitlinks(fm, tmp_path):
    """The portable entry re-creates a pinned submodule as a new commit of the same tree: git calls the gitlink modified until
    ignore_pinned_submodules marks it; an untracked or changed tracked file still makes the tree dirty."""
    git = lambda *a, cwd: subprocess.run(['git', '-c', 'user.name=T', '-c', 'user.email=t@example.invalid', *a], cwd=cwd,
                                         check=True, capture_output=True, text=True).stdout.strip()
    root, sub = tmp_path / 'repo', tmp_path / 'repo/tools/sub'
    sub.mkdir(parents=True)
    git('init', '-q', cwd=sub)
    (sub / 'f').write_text('pinned')
    git('add', 'f', cwd=sub)
    git('commit', '-qm', 'pinned', cwd=sub)
    pinned = git('rev-parse', 'HEAD', cwd=sub)
    git('init', '-q', cwd=root)
    (root / '.gitmodules').write_text('[submodule "tools/sub"]\n\tpath = tools/sub\n\turl = https://invalid.example/sub\n')
    git('add', '.gitmodules', cwd=root)
    git('update-index', '--add', '--cacheinfo', f'160000,{pinned},tools/sub', cwd=root)
    git('commit', '-qm', 'outer', cwd=root)
    git('commit', '-q', '--amend', '-m', 'recreated', cwd=sub)  # same tree, another commit id
    assert fm.build_rev.git_state(root)[1] is True
    fm.ignore_pinned_submodules(root)
    assert fm.build_rev.git_state(root)[1] is False and fm.suite.committed(root) == git('rev-parse', 'HEAD', cwd=root)
    (root / 'new.c').write_text('untracked input')
    assert fm.build_rev.git_state(root)[1] is True


@pytest.mark.parametrize('scratch', [True, False])
def test_portable_build_outputs_go_to_the_job_folder_with_the_checkout_in_scratch(fm, tmp_path, monkeypatch, scratch):
    """m7-lane6land1: with $MJS_SCRATCH the checkout (code-work/repo) is outside the job folder (m7-scratchwork1), so the
    --build-portable outputs go to MML_PORTABLE_JOB/functest-build (MJS copies that back); without the variable (an entry
    from before it) the checkout's grandparent, as before."""
    job = tmp_path / 'job'
    root = (tmp_path / 'mjs-scratch' if scratch else job) / 'code-work' / 'repo'
    root.mkdir(parents=True)
    job.mkdir(exist_ok=True)   # MJS makes the job folder; with scratch the checkout is not inside it
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setenv('MML_PORTABLE_CODE', '1')
    if scratch:
        monkeypatch.setenv('MML_PORTABLE_JOB', str(job))
    assert fm.portable_out() == job / fm.PORTABLE_OUT and (job / fm.PORTABLE_OUT).is_dir()
    if scratch:
        assert not (root.parents[1] / fm.PORTABLE_OUT).exists()   # before the fix the outputs landed in the scratch folder


@pytest.mark.parametrize('value', ['relative/job', '/nonexistent/job-folder'])
def test_portable_build_refuses_a_job_folder_that_is_none(fm, tmp_path, monkeypatch, value):
    root = tmp_path / 'code-work' / 'repo'
    root.mkdir(parents=True)
    monkeypatch.setattr(fm, 'ROOT', root)
    monkeypatch.setenv('MML_PORTABLE_CODE', '1')
    monkeypatch.setenv('MML_PORTABLE_JOB', value)
    with pytest.raises(ValueError, match='MML_PORTABLE_JOB is no job folder'):
        fm.portable_out()
