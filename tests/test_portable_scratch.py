"""m7-scratchwork1: portable entries keep their work tree in MJS's scratch folder ($MJS_SCRATCH, never copied back), not in the job
folder MJS copies back; without a usable scratch (older MJS, a local run) the job folder as before, with one note. Invented inputs
only: a fake portable_gte.sh and a fake pytest command, no game data."""
import hashlib
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools/mjs')]
import portable_pytest  # noqa: E402

GTE_ENTRY = ROOT / 'tools/mjs/portable_entry.sh'
PROBE = b'echo "probe cwd=$(pwd -P) tmp=$TMPDIR home=$HOME"\n'


def tar_of(files):
    out = io.BytesIO()
    with tarfile.open(fileobj=out, mode='w') as t:
        for name, body in files.items():
            info = tarfile.TarInfo(name)
            info.size = len(body)
            t.addfile(info, io.BytesIO(body))
    return out.getvalue()


def gte_job(tmp_path):
    """A job folder holding one pc-gte-unit bundle whose source.tar's portable_gte.sh only reports where it runs."""
    job = tmp_path / 'job'
    files = {'source.tar': tar_of({'tools/mjs/portable_gte.sh': PROBE}), 'entry.sh': GTE_ENTRY.read_bytes(),
             'manifest.json': b'{"kind": "pc-gte-unit"}\n'}
    sums = ''.join(hashlib.sha256(b).hexdigest() + '  ' + n + '\n' for n, b in sorted(files.items())).encode()
    digest = hashlib.sha256(sums).hexdigest()
    bundle = job / ('pc-gte-unit-' + digest + '-invented')
    bundle.mkdir(parents=True)
    for name, body in dict(files, SHA256SUMS=sums).items():
        (bundle / name).write_bytes(body)
    return job, ['sh', bundle.name + '/entry.sh', bundle.name, digest, 'pc-gte-unit']


def probe(stdout):
    line, = [x for x in stdout.splitlines() if x.startswith('probe ')]
    return dict(part.split('=', 1) for part in line.split()[1:])


@pytest.mark.skipif(shutil.which('cc', path='/usr/bin:/bin') is None, reason='the entry checks for a standard cc')
@pytest.mark.parametrize('mode', ['scratch', 'none', 'inside', 'relative'])
def test_gte_entry_works_in_mjs_scratch(tmp_path, mode):
    job, argv = gte_job(tmp_path)
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    (job / 'inner').mkdir()
    (job / 'portable-run.old').mkdir()  # an earlier attempt's job-folder work tree
    env = {'PATH': '/usr/bin:/bin', 'HOME': str(tmp_path)}
    if mode != 'none':
        env['MJS_SCRATCH'] = {'scratch': str(scratch), 'inside': str(job / 'inner'), 'relative': 'inner'}[mode]
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env=env, timeout=60)
    assert r.returncode == 0, r.stdout + r.stderr
    where = probe(r.stdout)
    parent = scratch.resolve() if mode == 'scratch' else job.resolve()
    work = Path(where['cwd']).parent
    assert work.parent == parent and work.name.startswith('portable-run.')
    assert (where['tmp'], where['home']) == (str(work / 'tmp'), str(work / 'home'))
    assert not (job / 'portable-run.old').exists()
    runs = [p for p in job.iterdir() if p.name.startswith('portable-run.')]
    if mode == 'scratch':
        # before the fix the source tree, tmp and home were job/portable-run.XXXXXX (copied back)
        assert runs == [] and 'MJS_SCRATCH' not in r.stderr
    else:
        assert runs == [work] and 'work tree in the job folder' in r.stderr


@pytest.mark.parametrize('mode', ['scratch', 'none', 'inside'])
def test_pytest_shard_worker_extracts_into_mjs_scratch(tmp_path, mode):
    job, scratch, inputs = tmp_path / 'job', tmp_path / 'scratch', tmp_path / 'inputs'
    for d in (job / 'inner', scratch, inputs):
        d.mkdir(parents=True)
    (job / 'source').mkdir()  # an earlier attempt's job-folder tree
    (inputs / 'source.tar').write_bytes(tar_of({'tests/test_functest_portable.py': b'# invented\n'}))
    exec_line = ' [ -n "$lw" ] || exec /opt/venv/bin/python "$@"\n /opt/venv/bin/python "$@"\n'
    assert exec_line in portable_pytest.WORKER
    worker = portable_pytest.WORKER.replace(exec_line, ' echo "probe cwd=$(pwd -P)"; ls tests\n')
    env = dict(os.environ, MJS_INPUTS=str(inputs))
    env.pop('MJS_SCRATCH', None)
    if mode != 'none':
        env['MJS_SCRATCH'] = str(scratch if mode == 'scratch' else job / 'inner')
    r = subprocess.run(['bash', '-ec', worker], cwd=job, capture_output=True, text=True, env=env, timeout=30)
    assert r.returncode == 0, r.stdout + r.stderr
    assert 'test_functest_portable.py' in r.stdout
    cwd = probe(r.stdout)['cwd']
    if mode == 'scratch':
        assert cwd == str(scratch.resolve() / 'source') and not (job / 'source').exists()
    else:
        assert cwd == str(job.resolve() / 'source') and 'no usable MJS_SCRATCH' in r.stderr
