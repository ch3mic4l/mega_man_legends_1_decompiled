"""Snapshot boundaries and routing, using invented code and a fake scheduler only."""
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import codesnap as cs
import code_entry
import run as runner

REV = 'a' * 40


def elf():
    body = bytearray(52)
    body[:6] = b'\x7fELF\x01\x01'
    struct.pack_into('<HH', body, 16, 1, 8)
    return bytes(body)


def tree(root):
    files = {'asm/us/main/code.s': b'.text\n.word 0\n', 'asm/us/main/.splat-stamp': b'[]\n',
             'asm/us/ovl/st00/.splat-stamp': b'[]\n',
             'expected/split/main/asm/code.s': b'.text\n.word 0\n',
             'expected/split/main/.splat-stamp': b'[]\n',
             'expected/us/main/src/code.c.o': elf(), 'build/us/main.elf': elf(),
             'build/us/main.ld': b'SECTIONS {}\n', 'build/us/main.undefined_funcs_auto.txt': b''}
    for name, body in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(body)
    return files


@pytest.mark.parametrize('name', ['disks/us/image.chd', 'extract/us/disc/ST00.BIN', 'assets/x.s',
    'build/us/MML.bin', 'build/us/MML.iso', 'build/us/ST00.BIN', 'build/us/ovl/st00.bin',
    'build/us/ram.o.dump', 'captures/image.png', '/asm/us/main/a.s',
    'asm/us/main/../../extract/a.s', 'asm/us/main//a.s', 'asm\\us\\main\\a.s'])
def test_forbidden_paths(name):
    assert not cs.allowed(name)
    with pytest.raises(ValueError, match='forbidden'):
        cs.validate(name, b'invented')


@pytest.mark.parametrize('name,body', [('build/us/disguised.o', b'CHD archive'),
    ('build/us/disguised.elf', b'PS-X EXE'), ('asm/us/main/data.s', b'.incbin "archive.bin"\n'),
    ('build/us/main.ld', b'\x00\xff')])
def test_content_type_is_required(name, body):
    with pytest.raises(ValueError):
        cs.validate(name, body)


def test_publish_is_exact_code_only_and_never_overwrites(tmp_path):
    source = tmp_path / 'source'
    files = tree(source)
    for name in ('build/us/MML.bin', 'build/us/ST00.BIN', 'extract/us/payload', 'assets/image'):
        path = source / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b'invented forbidden resource')
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    manifest, digest = cs.verify(result, REV)
    assert manifest['files'] == {p: cs.sha256(b) for p, b in files.items()}
    previous = (result / 'manifest.json').stat().st_mtime_ns
    (source / 'asm/us/main/code.s').write_text('changed source')
    assert cs.publish(source, REV, tmp_path / 'snapshots') == result
    assert (result / 'manifest.json').stat().st_mtime_ns == previous
    checkout = tmp_path / 'checkout'
    checkout.mkdir()
    cs.install(result, checkout, REV, digest)
    assert all((checkout / p).read_bytes() == b for p, b in files.items())
    assert not any((checkout / n).exists() for n in ('disks', 'extract', 'assets'))


def test_publisher_reuses_a_read_only_lock_from_another_worker(tmp_path):
    source = tmp_path / 'source'
    tree(source)
    snapshots = tmp_path / 'snapshots'
    snapshots.mkdir()
    lock = snapshots / '.publish.lock'
    lock.write_text('')
    lock.chmod(0o444)
    result = cs.publish(source, REV, snapshots)
    assert cs.verify(result, REV)[0]['rev'] == REV
    assert lock.stat().st_mode & 0o222 == 0


@pytest.mark.parametrize('tampered', [False, True])
def test_concurrent_producer_reuses_only_a_verified_complete_snapshot(tmp_path, monkeypatch, tampered):
    source = tmp_path / 'source'
    tree(source)
    snapshots = tmp_path / 'snapshots'
    snapshots.mkdir()
    rename = Path.rename
    published = []

    def competitor(temporary, destination):
        shutil.copytree(temporary, destination)
        if tampered:
            (destination / 'asm/us/main/code.s').write_text('tampered winner')
        published.append((destination / 'manifest.json').stat().st_mtime_ns)
        return rename(temporary, destination)

    monkeypatch.setattr(Path, 'rename', competitor)
    if tampered:
        with pytest.raises(ValueError, match='hash mismatch'):
            cs.publish(source, REV, snapshots)
    else:
        assert cs.publish(source, REV, snapshots) == snapshots / REV
        assert cs.verify(snapshots / REV, REV)[0]['rev'] == REV
    assert (snapshots / REV / 'manifest.json').stat().st_mtime_ns == published[0]
    assert list(snapshots.iterdir()) == [snapshots / REV]


@pytest.mark.parametrize('changed', ['asm/us/main/code.s', 'manifest.json', 'SHA256SUMS', 'extract/raw'])
def test_tamper_refused_before_install(tmp_path, changed):
    source = tmp_path / 'source'
    tree(source)
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    _, digest = cs.verify(result, REV)
    target = result / changed
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(b'tampered')
    checkout = tmp_path / 'checkout'
    with pytest.raises(ValueError):
        cs.install(result, checkout, REV, digest)
    assert not checkout.exists()


def test_links_are_refused_in_inputs_and_outputs(tmp_path):
    source = tmp_path / 'source'
    tree(source)
    (source / 'asm/us/main/linked.s').symlink_to(source / 'asm/us/main/code.s')
    with pytest.raises(ValueError, match='non-regular'):
        cs.publish(source, REV, tmp_path / 'snapshots')
    (source / 'asm/us/main/linked.s').unlink()
    result = cs.publish(source, REV, tmp_path / 'snapshots')
    _, digest = cs.verify(result, REV)
    (result / 'asm/us/main/code.s').unlink()
    (result / 'asm/us/main/code.s').symlink_to(source / 'asm/us/main/code.s')
    with pytest.raises(ValueError, match='non-regular'):
        cs.verify(result, REV, digest)


def test_code_only_submission_is_revision_loaded_without_home_entry(tmp_path, monkeypatch):
    tree(tmp_path / 'source')
    cs.publish(tmp_path / 'source', REV, tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'verify', lambda *a, **k: pytest.fail('host verified snapshot payload'))
    monkeypatch.setattr(runner, 'SHARE', tmp_path / 'repos')
    monkeypatch.setattr(runner, 'git', lambda *a, **kw: REV)
    monkeypatch.setattr(runner, 'submodules', lambda *a: iter(()))
    monkeypatch.setattr(runner, 'publish', lambda *a: None)
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, 'check_output', lambda *a, **k: (ROOT / 'requirements.txt').read_bytes())
    calls = []
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw: calls.append(args) or subprocess.CompletedProcess(args, 0))
    options = ['-d', '-c', '2', '-m', '4G', '-t', '30m', '--key', 'invented']
    assert runner.main([REV, '--code-only', *options, '--', 'ninja', 'expected']) == 0
    args, = calls
    assert '--home-only' not in args and '/opt/mml/entry.sh' not in args
    assert '--image' in args and '--portable' not in args
    assert 'code_entry.py' in args[args.index('-c', args.index('--') + 1) + 1]
    assert not any('disks' in word or 'make extract' in word for word in args)
    assert args[-2:] == ['ninja', 'expected']


def test_host_metadata_reads_no_payload_but_install_rejects_corruption(tmp_path, monkeypatch):
    tree(tmp_path / 'source')
    folder = cs.publish(tmp_path / 'source', REV, tmp_path / 'snapshots')
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path / 'snapshots')
    (folder / 'expected/us/main/src/code.c.o').write_bytes(b'corrupt object')
    original = Path.open
    def metadata_only(path, *args, **kwargs):
        assert path.name in ('manifest.json', 'SHA256SUMS'), str(path)
        return original(path, *args, **kwargs)
    with monkeypatch.context() as guarded:
        guarded.setattr(Path, 'open', metadata_only)
        assert cs.available(REV)
        _, digest = cs.metadata(folder, REV)
    with pytest.raises(ValueError, match='hash mismatch'):
        cs.install(folder, tmp_path / 'checkout', REV, digest)


def test_code_only_missing_or_corrupt_snapshot_never_falls_back(tmp_path, monkeypatch):
    monkeypatch.setattr(cs, 'SNAPSHOTS', tmp_path)
    monkeypatch.setattr(runner, 'git', lambda *a, **kw: REV)
    with pytest.raises(ValueError, match='snapshot missing'):
        runner.main([REV, '--code-only', '--', 'ninja'])
    (tmp_path / REV).mkdir()
    with pytest.raises(ValueError, match='incomplete'):
        runner.main([REV, '--code-only', '--', 'ninja'])
    with pytest.raises(ValueError, match='without --kind or --home-only'):
        runner.main([REV, '--code-only', '--home-only', '--', 'ninja'])


def test_away_paths_cover_command_env_and_named_entry():
    folder = cs.snapshot(REV)
    args = code_entry.bootstrap(REV, folder, 'b' * 64, ['ninja'])
    command = ' '.join(args)
    assert str(folder) in command and '/mjs/repos/mml.git' in command
    assert '--home-only' not in command and '/opt/mml/entry.sh' not in command
    for body in [command, (ROOT / 'tools/mjs/portable_entry.sh').read_text(),
                 (ROOT / 'tools/mjs/portable_gte.sh').read_text()]:
        assert '/mjs ' not in body and '/mjs\n' not in body and '/disks' not in body
        assert '/..' not in body and '/{bin,' not in body
    # The loaded entry creates only verified tool links; no extraction invocation.
    entry = (ROOT / 'tools/mjs/code_entry.py').read_text()
    assert "symlink_to('/mjs/data/mml/bin')" in entry
    assert 'make extract' not in entry and "symlink_to('/mjs/data/mml/disks')" not in entry


@pytest.mark.parametrize('contents', [None, '', '[unrelated]\n    value = invented\n'])
def test_code_entry_handles_dependencies_with_no_submodule_paths(tmp_path, contents):
    if contents is not None:
        (tmp_path / '.gitmodules').write_text(contents)
    code_entry.submodules(tmp_path)


def test_code_entry_refuses_invalid_submodule_configuration(tmp_path):
    (tmp_path / '.gitmodules').write_text('[unfinished\n')
    with pytest.raises(subprocess.CalledProcessError):
        code_entry.submodules(tmp_path)
