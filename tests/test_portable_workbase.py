"""m7-farmtail1fix1: the four portable entries (code half, pc-gte-unit, permuter, pytest shard) build in a private local folder
when MJS's scratch is a network filesystem (a farm node's NFS /tmp), by the game entry's one `--workbase` rule; on a local scratch
nothing changes; outputs still reach the job folder; the private folder is removed on exit. Filesystem types are given through
MML_ENTRY_FSTYPES (exact paths), candidates through MML_ENTRY_LOCAL_DIRS. Invented inputs only, no game data."""
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools/mjs')]
import portable  # noqa: E402
import portable_code  # noqa: E402
import portable_permuter as pp  # noqa: E402
import portable_permuter_entry as worker  # noqa: E402
import portable_pytest  # noqa: E402

RULE = (ROOT / 'tools/mjs/game/entry.sh').read_bytes()
HELPER = 'tools/mjs/game/entry.sh'
PROBE = b'echo "probe cwd=$(pwd -P) tmp=$TMPDIR"\n'


def tar_of(files):
    out = io.BytesIO()
    with tarfile.open(fileobj=out, mode='w') as t:
        for name, body in files.items():
            info = tarfile.TarInfo(name)
            info.size = len(body)
            t.addfile(info, io.BytesIO(body))
    return out.getvalue()


def places(tmp_path, scratch_fs):
    """(scratch, local candidate, env) with SCRATCH_FS as the scratch's filesystem type and a local xfs candidate."""
    scratch, local = (tmp_path / 'scratch').resolve(), (tmp_path / 'local').resolve()
    scratch.mkdir()
    local.mkdir()
    env = {'MJS_SCRATCH': str(scratch), 'MML_ENTRY_FSTYPES': f'{scratch}={scratch_fs} {local}=xfs',
           'MML_ENTRY_LOCAL_DIRS': str(local), 'MML_ENTRY_LOCAL_MIN_KB': '1'}
    return scratch, local, env


def probe(stdout):
    line, = [x for x in stdout.splitlines() if x.startswith('probe ')]
    return dict(part.split('=', 1) for part in line.split()[1:])


def test_every_portable_bundle_ships_the_one_rule():
    assert portable_code.ENTRY_FILES[2] == HELPER
    assert HELPER in portable.KINDS['pc-gte-unit']
    assert HELPER in worker.LAYER_FREE and worker.WORKBASE == HELPER
    assert f"'{HELPER}']" in (ROOT / 'tools/mjs/portable_permuter.py').read_text()
    assert 'tar -xOf "$MJS_INPUTS/source.tar" tools/mjs/game/entry.sh' in portable_pytest.WORKER
    # one copy of the rule: no entry defines its own filesystem list
    for name in ('portable_code_entry.sh', 'portable_entry.sh', 'portable_permuter_entry.py', 'portable_pytest.py'):
        assert 'nfs4' not in (ROOT / 'tools/mjs' / name).read_text()


# --- pc-gte-unit (portable_entry.sh) ---------------------------------------------------------------------------------------------
def gte_job(tmp_path, probe_body=PROBE):
    job = tmp_path / 'job'
    files = {'source.tar': tar_of({'tools/mjs/portable_gte.sh': probe_body, HELPER: RULE}),
             'entry.sh': (ROOT / 'tools/mjs/portable_entry.sh').read_bytes(), 'manifest.json': b'{"kind": "pc-gte-unit"}\n'}
    sums = ''.join(hashlib.sha256(b).hexdigest() + '  ' + n + '\n' for n, b in sorted(files.items())).encode()
    digest = hashlib.sha256(sums).hexdigest()
    bundle = job / ('pc-gte-unit-' + digest + '-invented')
    bundle.mkdir(parents=True)
    for name, body in dict(files, SHA256SUMS=sums).items():
        (bundle / name).write_bytes(body)
    return job, ['sh', bundle.name + '/entry.sh', bundle.name, digest, 'pc-gte-unit']


@pytest.mark.skipif(shutil.which('cc', path='/usr/bin:/bin') is None, reason='the entry checks for a standard cc')
@pytest.mark.parametrize('fs', ['nfs', 'ext2/ext3'])
def test_gte_entry_works_locally_on_a_network_scratch(tmp_path, fs):
    scratch, local, env = places(tmp_path, fs)
    job, argv = gte_job(tmp_path)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env=dict(env, PATH='/usr/bin:/bin', HOME=str(tmp_path)),
                       timeout=60)
    assert r.returncode == 0, r.stdout + r.stderr
    work = Path(probe(r.stdout)['cwd']).parent
    assert work.name.startswith('portable-run.')
    if fs == 'nfs':
        # before the fix: scratch/portable-run.XXXXXX on the NFS scratch
        assert work.parent == local and 'work tree in local' in r.stderr
        assert list(local.iterdir()) == [] and list(scratch.iterdir()) == []      # removed on exit
    else:
        assert work.parent == scratch and list(local.iterdir()) == [] and 'local' not in r.stderr
    assert not [p for p in job.iterdir() if p.name.startswith('portable-run.')]


@pytest.mark.skipif(shutil.which('cc', path='/usr/bin:/bin') is None, reason='the entry checks for a standard cc')
def test_gte_entry_keeps_the_exit_code_and_cleans_the_local_folder(tmp_path):
    scratch, local, env = places(tmp_path, 'nfs')
    job, argv = gte_job(tmp_path, PROBE + b'exit 3\n')
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env=dict(env, PATH='/usr/bin:/bin', HOME=str(tmp_path)),
                       timeout=60)
    assert r.returncode == 3 and Path(probe(r.stdout)['cwd']).parent.parent == local
    assert list(local.iterdir()) == []


# --- portable code half (portable_code_entry.sh) ---------------------------------------------------------------------------------
def code_job(tmp_path, rc=0):
    """A job folder with a staged code-DIGEST folder holding workbase.sh (the real rule), one python layer whose python3 echoes the
    handover and writes an output into the job folder, and a snapshot folder. Returns (argv, job, staged name)."""
    job = tmp_path / 'job'
    job.mkdir()
    fake = (b'#!/bin/sh\necho "handover $*"\ncase "$1" in -c) exit 0 ;; esac\n'
            b'echo out > "$OLDPWD_JOB/out.txt"\nexit ' + str(rc).encode() + b'\n')
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w') as t:
        info = tarfile.TarInfo('py/bin/python3')
        info.size, info.mode = len(fake), 0o755
        t.addfile(info, io.BytesIO(fake))
    layer = job / f'tools-python-{hashlib.sha256(buf.getvalue()).hexdigest()}'
    layer.mkdir()
    (layer / 'layer.tar').write_bytes(buf.getvalue())
    listing, set_id = portable_code.layers.layer_set([layer.name])
    small = {'manifest.json': b'{}\n', 'entry.py': b'# fake\n', 'layers.txt': listing, 'workbase.sh': RULE,
             'entry.sh': (ROOT / 'tools/mjs/portable_code_entry.sh').read_bytes()}
    sums = ''.join(f'{hashlib.sha256(b).hexdigest()}  {n}\n' for n, b in sorted(small.items())).encode()
    digest = hashlib.sha256(sums).hexdigest()
    staged = job / ('code-' + digest)
    staged.mkdir()
    for name, body in dict(small, SHA256SUMS=sums).items():
        (staged / name).write_bytes(body)
    (job / 'snap').mkdir()
    return ['sh', f'{staged.name}/entry.sh', staged.name, digest, set_id, 'snap', 'make', 'pc-check'], job, staged.name


@pytest.mark.parametrize('fs', ['nfs4', 'ext2/ext3'])
def test_code_entry_works_locally_on_a_network_scratch(tmp_path, fs):
    scratch, local, env = places(tmp_path, fs)
    argv, job, staged = code_job(tmp_path)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True,
                       env=dict(env, HOME=str(tmp_path), OLDPWD_JOB=str(job)), timeout=60)
    assert r.returncode == 0, r.stdout + r.stderr
    line = r.stdout.splitlines()[-1].split()
    assert line[:4] == ['handover', f'{staged}/entry.py', staged, 'snap']
    work = Path(line[4])
    if fs == 'nfs4':
        # before the fix: scratch/code-work on the NFS scratch
        assert work.parent == local and work.name.startswith('code-work.') and 'work tree in local' in r.stderr
    else:
        assert work == scratch / 'code-work' and r.stderr == ''
    assert list(local.iterdir()) == [] and list(scratch.iterdir()) == []           # removed on exit
    assert (job / 'out.txt').read_text() == 'out\n' and not (job / 'code-work').exists()


def test_code_entry_keeps_the_exit_code_and_cleans_the_local_folder(tmp_path):
    scratch, local, env = places(tmp_path, 'nfs')
    argv, job, _staged = code_job(tmp_path, rc=5)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True,
                       env=dict(env, HOME=str(tmp_path), OLDPWD_JOB=str(job)), timeout=60)
    assert r.returncode == 5 and 'work tree in local' in r.stderr and list(local.iterdir()) == []


# --- permuter (portable_permuter_entry.py) ---------------------------------------------------------------------------------------
def permuter_stage(path):
    sys.path[:0] = [str(ROOT / 'tests')]
    import test_permute_portable as tpp
    spec = tpp.request()
    files = dict(tpp.members(), **{'request.json': json.dumps(spec).encode(), HELPER: RULE})
    manifest = dict(kind='permuter', request=spec, files={n: worker.sha(b) for n, b in files.items()})
    outer = {'source.tar': tpp.archive(files), 'entry.sh': pp.BOOTSTRAP, 'entry.py': b'# invented verifier',
             'manifest.json': json.dumps(manifest).encode()}
    sums = ''.join(worker.sha(body) + '  ' + name + '\n' for name, body in sorted(outer.items())).encode()
    path.mkdir(parents=True)
    for name, body in dict(outer, SHA256SUMS=sums).items():
        (path / name).write_bytes(body)
    return worker.sha(sums), tpp.fake_search


@pytest.mark.parametrize('fs', ['nfs', 'xfs', 'fail'])
def test_permuter_searches_locally_on_a_network_scratch(tmp_path, monkeypatch, capsys, fs):
    scratch, local, env = places(tmp_path, 'nfs' if fs == 'fail' else fs)
    for k, v in env.items():
        monkeypatch.setenv(k, v)
    job = tmp_path / 'job'
    digest, fake_search = permuter_stage(job / 'input')
    monkeypatch.chdir(job)
    seen = []
    if fs == 'fail':
        def search(root, *a):
            seen.append(root)
            raise ValueError('invented search failure')
        monkeypatch.setattr(worker, 'search', search)
        assert worker.main(['input', digest, 'permuter']) == 2
        assert seen[0].parent == local and list(local.iterdir()) == []
        return
    monkeypatch.setattr(worker, 'search', fake_search(seen))
    assert worker.main(['input', digest, 'permuter']) == 0
    err = capsys.readouterr().err
    if fs == 'nfs':
        # before the fix: scratch/permuter-work on the NFS scratch
        assert seen[0].parent == local and seen[0].name.startswith('permuter-work.') and 'work tree in local' in err
        assert list(local.iterdir()) == []                                          # removed on exit
    else:
        assert seen == [scratch / 'permuter-work'] and err == ''
    # what permute_farm.py --collect reads still lands in the job folder
    result = job / 'permuter-work/result'
    assert (result / 'output-3-1/source.c').read_text() == 'invented improvement'
    assert json.loads((result / 'result.json').read_text())['rc'] == 0


# --- pytest shard (portable_pytest.WORKER) ---------------------------------------------------------------------------------------
EXEC = ' [ -n "$lw" ] || exec /opt/venv/bin/python "$@"\n /opt/venv/bin/python "$@"\n'


@pytest.mark.parametrize('fs', ['nfs', 'ext2/ext3', 'fail'])
def test_pytest_shard_extracts_locally_on_a_network_scratch(tmp_path, fs):
    scratch, local, env = places(tmp_path, 'nfs' if fs == 'fail' else fs)
    job, inputs = tmp_path / 'job', tmp_path / 'inputs'
    job.mkdir()
    inputs.mkdir()
    (inputs / 'source.tar').write_bytes(tar_of({'tests/test_functest_portable.py': b'# invented\n', HELPER: RULE}))
    assert EXEC in portable_pytest.WORKER
    tail = ' echo "probe cwd=$(pwd -P)"; ls tests\n' + (' exit 4\n' if fs == 'fail' else '')
    r = subprocess.run(['bash', '-o', 'pipefail', '-ec', portable_pytest.WORKER.replace(EXEC, tail)], cwd=job,
                       capture_output=True, text=True, env=dict(os.environ, MJS_INPUTS=str(inputs), **env), timeout=30)
    assert r.returncode == (4 if fs == 'fail' else 0), r.stdout + r.stderr
    assert 'test_functest_portable.py' in r.stdout
    cwd = Path(probe(r.stdout)['cwd'])
    if fs == 'ext2/ext3':
        assert cwd == scratch / 'source' and 'local' not in r.stderr
    else:
        # before the fix: scratch/source on the NFS scratch
        assert cwd.parent.parent == local and cwd.parent.name.startswith('pytest-work.') and 'work tree in local' in r.stderr
        assert list(local.iterdir()) == [] and list(scratch.iterdir()) == []       # removed on exit
    assert not (job / 'source').exists()


# --- no usable MJS_SCRATCH: the job folder is checked the same way (newfarm ran pytest shard 261215-012754-06ab38 so, on NFS) --
def job_nfs(tmp_path, job):
    """Env with no MJS_SCRATCH, JOB typed nfs and a local xfs candidate; returns (local, env)."""
    local = (tmp_path / 'local').resolve()
    local.mkdir()
    return local, {'MML_ENTRY_FSTYPES': f'{job.resolve()}=nfs {local}=xfs', 'MML_ENTRY_LOCAL_DIRS': str(local),
                   'MML_ENTRY_LOCAL_MIN_KB': '1'}


@pytest.mark.skipif(shutil.which('cc', path='/usr/bin:/bin') is None, reason='the entry checks for a standard cc')
def test_gte_entry_on_an_nfs_job_folder_works_locally(tmp_path):
    job, argv = gte_job(tmp_path)
    local, env = job_nfs(tmp_path, job)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env=dict(env, PATH='/usr/bin:/bin', HOME=str(tmp_path)),
                       timeout=60)
    assert r.returncode == 0, r.stdout + r.stderr
    assert Path(probe(r.stdout)['cwd']).parent.parent == local and list(local.iterdir()) == []
    assert not [p for p in job.iterdir() if p.name.startswith('portable-run.')]


def test_code_entry_on_an_nfs_job_folder_works_locally(tmp_path):
    argv, job, _staged = code_job(tmp_path)
    local, env = job_nfs(tmp_path, job)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True,
                       env=dict(env, HOME=str(tmp_path), OLDPWD_JOB=str(job)), timeout=60)
    assert r.returncode == 0, r.stdout + r.stderr
    assert Path(r.stdout.splitlines()[-1].split()[4]).parent == local and 'work tree in local' in r.stderr
    assert list(local.iterdir()) == [] and not (job / 'code-work').exists() and (job / 'out.txt').is_file()


def test_permuter_on_an_nfs_job_folder_searches_locally(tmp_path, monkeypatch):
    job = tmp_path / 'job'
    digest, fake_search = permuter_stage(job / 'input')
    local, env = job_nfs(tmp_path, job)
    monkeypatch.delenv('MJS_SCRATCH', raising=False)
    for k, v in env.items():
        monkeypatch.setenv(k, v)
    monkeypatch.chdir(job)
    seen = []
    monkeypatch.setattr(worker, 'search', fake_search(seen))
    assert worker.main(['input', digest, 'permuter']) == 0
    assert seen[0].parent == local and list(local.iterdir()) == []
    assert sorted(p.name for p in (job / 'permuter-work').iterdir()) == ['.bundle', 'result']


def test_pytest_shard_on_an_nfs_job_folder_extracts_locally(tmp_path):
    job, inputs = tmp_path / 'job', tmp_path / 'inputs'
    job.mkdir()
    inputs.mkdir()
    (inputs / 'source.tar').write_bytes(tar_of({'tests/test_functest_portable.py': b'# invented\n', HELPER: RULE}))
    local, env = job_nfs(tmp_path, job)
    base = {k: v for k, v in os.environ.items() if k != 'MJS_SCRATCH'}
    r = subprocess.run(['bash', '-o', 'pipefail', '-ec', portable_pytest.WORKER.replace(EXEC, ' echo "probe cwd=$(pwd -P)"\n')],
                       cwd=job, capture_output=True, text=True, env=dict(base, MJS_INPUTS=str(inputs), **env), timeout=30)
    assert r.returncode == 0, r.stdout + r.stderr
    assert Path(probe(r.stdout)['cwd']).parent.parent == local and list(local.iterdir()) == []
    assert not (job / 'source').exists()
