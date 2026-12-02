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
    assert portable.bundle(root, sha, 'pc-gte-unit') == (staged, digest)
    extra = staged / 'private.img'
    extra.write_text('invented forbidden extra input')
    with pytest.raises(ValueError, match='unlisted'):
        portable.bundle(root, sha, 'pc-gte-unit')
    extra.unlink()
    (staged / 'entry.sh').write_text('corrupt cached input')
    with pytest.raises(ValueError, match='cache differs'):
        portable.bundle(root, sha, 'pc-gte-unit')


OPTIONS = ['--portable', '-d', '-c', '1', '-m', '2G', '-t', '10m', '--key', 'synthetic-key']


@pytest.mark.parametrize('kind', sorted(portable.KINDS))
def test_each_allowed_kind_submits_only_staged_source(tmp_path, monkeypatch, kind):
    calls = []
    monkeypatch.setattr(runner, 'git', lambda *a: 'a' * 40)
    monkeypatch.setattr(runner, 'image_tag', lambda: 'existing-image')
    staged = tmp_path / 'invented-bundle'
    monkeypatch.setattr(portable, 'bundle', lambda *a: (staged, 'b' * 64))
    monkeypatch.setattr(runner, 'publish', lambda *a: pytest.fail('portable published mirror'))
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: pytest.fail('portable published private verdict'))
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    assert runner.main(['HEAD', '--kind', kind, *OPTIONS, '--', *portable.command(kind)]) == 0
    args, = calls
    assert args[:2] == ['mjs', 'run'] and args.count('--portable') == 1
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
    assert portable.options(['--when', 'farm-open', *OPTIONS])


def test_dry_run_has_no_publication_or_staging(monkeypatch, capsys):
    monkeypatch.setattr(runner, 'git', lambda *a: 'a' * 40)
    monkeypatch.setattr(portable, 'bundle', lambda *a: pytest.fail('dry run staged input'))
    monkeypatch.setattr(runner, 'publish', lambda *a: pytest.fail('dry run published input'))
    assert runner.main(['HEAD', '--dry-run', '--kind', 'pc-gte-unit', *OPTIONS, '--', *portable.GTE_COMMAND]) == 0
    assert 'source-only' in capsys.readouterr().out
    assert runner.main(['HEAD', '--dry-run', '--', 'make', 'pc-check']) == 0
    assert 'NONPORTABLE' in capsys.readouterr().out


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
def test_source_bundle_removed_only_after_successful_staging(tmp_path, monkeypatch, code):
    staged = tmp_path / 'bundle'
    staged.mkdir()
    (staged / 'sentinel').write_text('invented source bundle')
    monkeypatch.setattr(runner, 'git', lambda *a: 'a'*40)
    monkeypatch.setattr(runner, 'image_tag', lambda: 'invented-image')
    monkeypatch.setattr(portable, 'bundle', lambda *a: (staged, 'b'*64))
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: subprocess.CompletedProcess(args, code))
    assert runner.main(['HEAD', '--kind', 'pc-gte-unit', *OPTIONS, '--', *portable.GTE_COMMAND]) == code
    assert staged.exists() == (code != 0)
