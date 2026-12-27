"""Portable boundary and submission tests, using invented archives and fake MJS only."""
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import subprocess
import sys
import tarfile

import pytest
import ready_clock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import portable
import suite

spec = importlib.util.spec_from_file_location('mml_mjs_run', ROOT / 'tools/mjs/run.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


def archive(members):
    output = io.BytesIO()
    with tarfile.open(fileobj=output, mode='w') as tar:
        for name, body, kind in members:
            member = tarfile.TarInfo(name)
            member.type = kind
            member.size = len(body) if kind == tarfile.REGTYPE else 0
            member.linkname = '/invented/private' if kind == tarfile.SYMTYPE else ''
            tar.addfile(member, io.BytesIO(body) if member.isfile() else None)
    return output.getvalue()


@pytest.mark.parametrize('path', [f'{root}/synthetic.c' for root in ('disks', 'extract', 'asm', 'assets', 'expected', 'build')]
                         + ['nested/build/synthetic.c', 'DISKS/synthetic.c', '../synthetic.c', '/synthetic.c',
                            'nested\\escape.c']
                         + [f'input{suffix}' for suffix in ('.bin', '.cue', '.chd', '.iso', '.img', '.BIN')])
def test_bundle_rejects_disc_paths_even_if_requested(path):
    with pytest.raises(ValueError, match='forbidden'):
        portable.validate_archive(archive([(path, b'invented', tarfile.REGTYPE)]), {path})


@pytest.mark.parametrize('kind', [tarfile.SYMTYPE, tarfile.LNKTYPE, tarfile.FIFOTYPE])
def test_bundle_rejects_nonregular_members(kind):
    with pytest.raises(ValueError, match='non-regular'):
        portable.validate_archive(archive([('tools/test.py', b'', kind)]), {'tools/test.py'})


def test_bundle_checks_complete_exact_closure_and_duplicates():
    member = ('tools/test.py', b'invented test\n', tarfile.REGTYPE)
    assert portable.validate_archive(archive([member]), {'tools/test.py'}) == {
        'tools/test.py': hashlib.sha256(member[1]).hexdigest()}
    for members, expected in [([member], set()), ([], {'tools/test.py'}), ([member, member], {'tools/test.py'})]:
        with pytest.raises(ValueError):
            portable.validate_archive(archive(members), expected)


def test_git_bundle_uses_committed_files_and_lists_hashes(tmp_path, monkeypatch):
    root = tmp_path / 'repo'
    root.mkdir()
    subprocess.run(['git', 'init', '-q', str(root)], check=True)
    for name in portable.KINDS['pc-gte-unit']:
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('invented committed source: ' + name)
    subprocess.run(['git', '-C', str(root), 'add', '.'], check=True)
    subprocess.run(['git', '-C', str(root), '-c', 'user.name=Unit', '-c', 'user.email=unit@example.invalid',
                    'commit', '-qm', 'invented input'], check=True)
    sha = subprocess.check_output(['git', '-C', str(root), 'rev-parse', 'HEAD'], text=True).strip()
    (root / 'src/pc/gte/gte.c').write_text('uncommitted sentinel must not be staged')
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    staged, digest = portable.bundle(root, sha, 'pc-gte-unit')
    assert hashlib.sha256((staged / 'SHA256SUMS').read_bytes()).hexdigest() == digest
    manifest = json.loads((staged / 'manifest.json').read_text())
    assert manifest['rev'] == sha and manifest['compilers'] == []
    with tarfile.open(staged / 'source.tar') as tar:
        assert b'uncommitted' not in tar.extractfile('src/pc/gte/gte.c').read()
        assert set(manifest['files']) == {m.name for m in tar if m.isfile()}
    other, other_digest = portable.bundle(root, sha, 'pc-gte-unit')
    assert other != staged and other_digest == digest
    extra = staged / 'private.img'
    extra.write_text('invented forbidden extra input')
    (staged / 'entry.sh').write_text('corrupt cached input')
    fresh, fresh_digest = portable.bundle(root, sha, 'pc-gte-unit')
    assert fresh_digest == digest and fresh not in (staged, other)
    assert not (fresh / 'private.img').exists()
    assert (fresh / 'entry.sh').read_bytes() != (staged / 'entry.sh').read_bytes()
    assert extra.exists(), 'an unconfirmed submission must retain its original inputs'


OPTIONS = ['--portable', '-d', '-c', '1', '-m', '2G', '-t', '10m', '--key', 'synthetic-key']


@pytest.mark.parametrize('kind', sorted(portable.KINDS))
def test_each_allowed_kind_submits_only_staged_source(tmp_path, monkeypatch, kind):
    calls = []
    monkeypatch.setattr(runner, 'git', lambda *a: 'a' * 40)
    monkeypatch.setattr(runner, 'image_tag', lambda: pytest.fail('portable requires no image'))
    staged = tmp_path / 'invented-bundle'
    monkeypatch.setattr(portable, 'bundle', lambda *a: (staged, 'b' * 64))
    monkeypatch.setattr(runner, 'publish', lambda *a: pytest.fail('portable published mirror'))
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: pytest.fail('portable published private verdict'))
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    assert runner.main(['HEAD', '--kind', kind, *OPTIONS, '--', *portable.command(kind)]) == 0
    args, = calls
    assert args[:2] == ['mjs', 'run'] and args.count('--portable') == 1
    assert '--image' not in args and '--home-only' not in args
    assert args[args.index('--input') + 1] == str(staged)
    assert args[args.index('--') + 1:] == ['sh', staged.name + '/entry.sh', staged.name, 'b' * 64, kind]
    assert all('/mjs/repos' not in arg and '/mjs/data' not in arg and '/opt/' not in arg for arg in args)


@pytest.mark.parametrize('kind', ['tip-test', 'pc-check', 'pytest-shard', 'functest', 'permute', 'pc-build', 'release-replay'])
def test_unproved_kinds_refused_before_any_publication(monkeypatch, kind):
    monkeypatch.setattr(runner, 'git', lambda *a: pytest.fail('looked up revision before refusal'))
    argv = ['HEAD', *OPTIONS]
    if kind is not None:
        argv += ['--kind', kind]
    with pytest.raises(ValueError, match='not portable'):
        runner.main([*argv, '--', 'invented'])


@pytest.mark.parametrize('extra', [['--input', '/invented/disc'], ['--input=/invented/disc'],
                                  ['-C', '/mjs/data'], ['-e', 'CPATH=/mjs/data'],
                                  ['--image', 'unproved'], ['--post', 'invented'],
                                  ['-c', '17'], ['-m', '7G'], ['--when', 'tomorrow'],
                                  ['--port'], ['--w=farm-open'], ['--inp=/invented/disc'], ['--p']])
def test_portable_option_escapes_are_refused(extra):
    with pytest.raises(ValueError):
        runner.main(['HEAD', '--kind', 'pc-gte-unit', *OPTIONS, *extra, '--', *portable.GTE_COMMAND])


def test_no_arbitrary_command_map_or_replay():
    for prefix, command in [([], ['bash', '-ec', 'invented']),
                            ([], [*portable.GTE_COMMAND, '--replay', 'invented', 'output']),
                            (['--map'], [*portable.GTE_COMMAND, ':::', 'invented'])]:
        with pytest.raises(ValueError, match='fixed command'):
            runner.main([*prefix, 'HEAD', '--kind', 'pc-gte-unit', *OPTIONS, '--', *command])


def test_resources_and_key_required():
    for option in ('-c', '-m', '-t', '--key'):
        args = OPTIONS.copy()
        index = args.index(option)
        del args[index:index + 2]
        with pytest.raises(ValueError, match='require'):
            portable.options(args)
    assert portable.options(OPTIONS) == OPTIONS


@pytest.mark.parametrize('value', ['farm-open', 'now', 'tomorrow'])
def test_portable_when_is_always_refused(value):
    with pytest.raises(ValueError, match='unsupported portable scheduler option: --when'):
        portable.options(['--when', value, *OPTIONS])


def test_dry_run_has_no_publication_or_staging(monkeypatch, capsys):
    monkeypatch.setattr(runner, 'game_paths', lambda sha: ['synthetic'])
    monkeypatch.setattr(runner, 'game_scripts', lambda sha: pytest.fail('dry run staged scripts'))
    monkeypatch.setattr(runner, 'git', lambda *a: 'a' * 40)
    monkeypatch.setattr(portable, 'bundle', lambda *a: pytest.fail('dry run staged input'))
    monkeypatch.setattr(runner, 'publish', lambda *a: pytest.fail('dry run published input'))
    assert runner.main(['HEAD', '--dry-run', '--kind', 'pc-gte-unit', *OPTIONS, '--', *portable.GTE_COMMAND]) == 0
    assert 'source-only' in capsys.readouterr().out
    assert runner.main(['HEAD', '--dry-run', '--', 'make', 'pc-check']) == 0
    assert 'game-data=yes' in capsys.readouterr().out


def test_suite_only_opts_proven_kind_into_portable(monkeypatch):
    calls = []
    monkeypatch.setattr(suite.subprocess, 'check_output', lambda args, **kw: '' if 'status' in args else 'a' * 40)
    monkeypatch.setattr(suite.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    monkeypatch.setattr(suite, 'launch', lambda rev, targets: calls.append(targets) or 0)
    assert suite.main(['pc-gte-unit']) == 0
    assert '--kind' in calls[0] and '--portable' in calls[0]
    assert suite.main(['pc-test']) == 0
    assert calls[1] == ['check', 'pc-check', 'pc-test']


@pytest.mark.parametrize('code', [0, 1])
def test_source_bundle_retained_after_submit_until_terminal_result(tmp_path, monkeypatch, code):
    staged = tmp_path / 'bundle'
    staged.mkdir()
    (staged / 'sentinel').write_text('invented source bundle')
    monkeypatch.setattr(runner, 'git', lambda *a: 'a'*40)
    monkeypatch.setattr(runner, 'image_tag', lambda: 'invented-image')
    monkeypatch.setattr(portable, 'bundle', lambda *a: (staged, 'b'*64))
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: subprocess.CompletedProcess(
        args, code, '261202-123456-abcdef\n'))
    assert runner.main(['HEAD', '--kind', 'pc-gte-unit', *OPTIONS, '--', *portable.GTE_COMMAND]) == code
    assert staged.exists(), 'MJS copies inputs only when the job starts'


@pytest.mark.parametrize('state', ['queued', 'starting', 'running', 'done', 'failed', 'cancelled', 'lost', 'unavailable'])
def test_source_bundle_pruned_only_after_confirmed_terminal_result(tmp_path, monkeypatch, state):
    staged = tmp_path / 'bundle'
    staged.mkdir()
    (staged / 'sentinel').write_text('invented source bundle')
    job = '261202-123456-abcdef'
    assert portable.submitted(staged, 0, job + '\n') == 0
    calls = []
    def status(args, **kw):
        calls.append(args)
        if state == 'unavailable':
            raise subprocess.TimeoutExpired(args, 1)
        return json.dumps(dict(id=job, state=state))
    monkeypatch.setattr(portable.subprocess, 'check_output', status)
    portable.prune(tmp_path)
    assert calls == [['mjs', 'status', job, '--json']]
    assert staged.exists() == (state not in {'done', 'failed', 'cancelled', 'lost'})


def test_unconfirmed_source_submission_is_retained_without_scheduler_query(tmp_path, monkeypatch):
    staged = tmp_path / 'bundle'
    staged.mkdir()
    assert portable.submitted(staged, 1, '') == 1
    monkeypatch.setattr(portable.subprocess, 'check_output', lambda *a, **kw: pytest.fail('queried unknown job'))
    portable.prune(tmp_path)
    assert staged.exists()


JOB = '261212-004232-f7f5b6'


@pytest.mark.parametrize('mode', ['stderr', 'bare', 'missing', 'fast', 'attached', 'source', 'prep'])
def test_submit_timeout(tmp_path, monkeypatch, capfd, mode):
    """Exercise run.py against a real child and pipes, including TimeoutExpired's partial bytes."""
    fake = tmp_path / 'mjs'
    fake.write_text(f"""#!/bin/sh
echo "$*" >> '{tmp_path}/calls'
if [ "$1" = wait ]; then exit 0; fi
case '{mode}' in
    fast) echo diagnostic >&2; echo {JOB}; exit 0 ;;
    missing) echo 'unrelated key {JOB}' >&2 ;;
    bare) echo {JOB} ;;
    prep) case "$*" in *--portable*) echo {JOB}; exit 0 ;; esac
          echo 'mjs: job 261212-000000-aaaaaa' >&2 ;;
    *) echo 'mjs: job {JOB}' >&2 ;;
esac
: > '{tmp_path}/reported'
exec /bin/sleep 600
""")
    fake.chmod(0o755)
    monkeypatch.setenv('PATH', str(tmp_path))
    run = subprocess.run

    def short_run(args, **kw):
        if args[:2] == ['mjs', 'run']:
            # Fast submissions exit normally. Only a stalled one arms the
            # timeout, after writing the partial reply to the real pipe.
            kw['timeout'] = 0.5
            return ready_clock.run(args, mark=tmp_path / 'reported', **kw)
        return run(args, **kw)

    monkeypatch.setattr(subprocess, 'run', short_run)
    monkeypatch.setattr(runner, 'git', lambda *a: 'a' * 40 if a[0] == 'rev-parse' else '')
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *a: (tmp_path, 'b' * 64, 'split'))
    pc = runner.portable_code
    # prepprune1 (runprune.reserve/lock): a well-formed prep key and a private prep root, never /mjs/runs/mml-codeprep.
    # lane6's keyword arguments (rerun, base, known, base_rev; m7-rerunfail1, m7-thinbundle1fix1): stubs take any keywords
    monkeypatch.setattr(pc, 'prep_key', lambda *a, **kw: 'mml-codeprep-' + 'a' * 12 + '-' + 'b' * 20)
    monkeypatch.setattr(pc, 'prep_base', lambda: tmp_path / 'codeprep')
    monkeypatch.setattr(runner, 'image_tag', lambda: 'fake')
    layer = tmp_path / ('tools-python-' + 'c' * 64)      # a well-formed layer folder name (argv_slot's layer_set checks it)
    layer.mkdir()
    monkeypatch.setattr(pc, 'collect', lambda *a, **kw: (tmp_path, 'digest', [layer],
                                                          dict(staged_size=1, layers_size=1, layers=[])))
    monkeypatch.setattr(pc, 'job_argv', lambda *a, **kw: ['true'])
    if mode == 'prep':
        monkeypatch.setattr(runner, 'publish_all', lambda *a, **kw: None)
        monkeypatch.setattr(runner, 'submodules', lambda *a: [])
        monkeypatch.setattr(subprocess, 'check_output', lambda *a, **kw: (ROOT / 'requirements.txt').read_bytes())
        monkeypatch.setattr(pc, 'out_dir', lambda key: tmp_path)
        monkeypatch.setattr(pc, 'prep_command', lambda *a, **kw: ['true'])
        monkeypatch.setattr(runner.code_entry, 'bootstrap', lambda *a, **kw: ['true'])
    else:
        monkeypatch.setattr(runner, 'prep_submit', lambda *a, **kw: 'prep')
    recorded = []
    monkeypatch.setattr(runner, 'record_submission', lambda job, *a: recorded.append(job))
    if mode == 'source':
        monkeypatch.setattr(portable, 'bundle', lambda *a: (tmp_path / 'bundle', 'digest'))
        args = ['HEAD', '--kind', 'pc-gte-unit', *OPTIONS, '--', *portable.GTE_COMMAND]
    else:
        args = ['HEAD', '--code-portable', *OPTIONS[1:], '--', 'true']
        if mode == 'attached':
            args.remove('-d')
    rc = runner.main(args)
    out, err = capfd.readouterr()
    calls = (tmp_path / 'calls').read_text()
    assert calls.count('--key synthetic-key') == 1
    if mode == 'missing':
        assert rc != 0 and not recorded and JOB not in out
        assert 'MJS GAP: submit timed out before MJS returned a job id' in err
        return
    assert rc == (124 if mode == 'attached' else 0)
    assert out.splitlines()[-1] == JOB
    assert recorded == ([] if mode in ('source', 'attached') else [JOB])
    if mode == 'fast':
        assert 'diagnostic' in err and 'timed out' not in err
    else:
        assert 'timed out' in err
    if mode == 'prep':
        assert 'wait 261212-000000-aaaaaa ' in calls
    if mode == 'source':
        assert json.loads((tmp_path / 'bundle.job.json').read_text()) == {'job': JOB}
