"""Portable permuter boundaries: invented objects/packages and fake MJS only."""
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import tarfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/mjs')]
import permute_farm as pf
import portable
import portable_permuter as pp
import portable_permuter_entry as worker


def elf(func='Invented', second=False, extra_text=False, padding=False):
    """A minimal invented ELF32 REL, containing no game instructions."""
    names = b'\0.text\0.shstrtab\0.strtab\0.symtab\0'
    strings = b'\0' + func.encode() + b'\0Other\0'
    symbols = bytes(16) + struct.pack('<IIIBBH', 1, 0, 4, 0x12, 0, 1)
    if second:
        symbols += struct.pack('<IIIBBH', len(func) + 2, 4, 4, 0x12, 0, 1)
    parts = [b'', b'\0' * (16 if padding else 8 if second or extra_text else 4), names, strings, symbols]
    body = bytearray(52)
    sections = []
    for i, part in enumerate(parts):
        offset = len(body)
        body.extend(part)
        sections.append((0 if i == 0 else names.index([b'', b'.text', b'.shstrtab', b'.strtab', b'.symtab'][i]),
                         [0, 1, 3, 3, 2][i], 6 if i == 1 else 0, 0, offset, len(part),
                         3 if i == 4 else 0, 0, 16 if padding and i == 1 else 4, 16 if i == 4 else 0))
    shoff = len(body)
    for section in sections:
        body.extend(struct.pack('<IIIIIIIIII', *section))
    body[:16] = b'\x7fELF\x01\x01\x01' + bytes(9)
    struct.pack_into('<HHIIIIIHHHHHH', body, 16, 1, 8, 1, 0, 0, shoff, 0, 52, 0, 0, 40, len(sections), 2)
    return bytes(body)


def members():
    return {'package/base.c': b'void Invented(void) {}\n', 'package/compile.sh': b'#!/bin/sh\nexit 0\n',
            'package/settings.toml': b'func_name = "Invented"\n',
            'package/target.s': b'.include "macro.inc"\n.section .text\nglabel Invented\n.word 0\nendlabel Invented\n',
            'package/target.o': elf()}


def archive(files, special=None):
    output = io.BytesIO()
    with tarfile.open(fileobj=output, mode='w') as tar:
        for name, body in files.items():
            info = tarfile.TarInfo(name)
            info.size = len(body)
            if name == special:
                info.type, info.linkname, info.size = tarfile.SYMTYPE, '/invented/private', 0
            tar.addfile(info, io.BytesIO(body) if info.isfile() else None)
    return output.getvalue()


def validate(files, **kw):
    return worker.validate_archive(archive(files, **kw), {n: worker.sha(b) for n, b in files.items()}, 'Invented')


def request():
    return dict(rev='a' * 40, func='Invented', unit='main/invented', version='us', token='b' * 16,
                seconds=1, cores=2, search_mem='1G', base_score=7, base_fingerprint='c' * 64)


def stage(path):
    spec = request()
    files = dict(members(), **{'request.json': json.dumps(spec).encode()})
    manifest = dict(kind='permuter', request=spec, files={n: worker.sha(b) for n, b in files.items()})
    outer = {'source.tar': archive(files), 'entry.sh': pp.BOOTSTRAP, 'entry.py': b'# invented verifier',
             'manifest.json': json.dumps(manifest).encode()}
    sums = ''.join(worker.sha(body) + '  ' + name + '\n' for name, body in sorted(outer.items())).encode()
    path.mkdir(parents=True)
    for name, body in dict(outer, SHA256SUMS=sums).items():
        (path / name).write_bytes(body)
    return worker.sha(sums)


def test_one_named_function_is_the_only_disc_derived_exception():
    assert validate(members())['package/target.o'][0] == elf()
    assert portable.command('permuter') == pp.COMMAND
    with pytest.raises(ValueError, match='named one-function'):
        portable.bundle(ROOT, 'a' * 40, 'permuter')
    # GTE's guard never gains this exception.
    with pytest.raises(ValueError, match='forbidden'):
        portable.validate_archive(archive({'expected/Invented.o': elf()}), {'expected/Invented.o'})


@pytest.mark.parametrize('name', [
    'package/Other.s', 'package/Other.o', 'package/unit.s', 'expected/main.o', 'asm/unit.s',
    'disks/source.txt', 'extract/source.txt', 'assets/source.txt', 'build/us/main.exe', 'build/us/ram',
    'nested/DISKS/source.txt', 'tools/decomp-permuter/src/hidden.bin', 'native/disc.iso', 'native/disc.cue',
    'native/disc.chd', 'native/disc.img', '../escape.py', '/escape.py', 'package\\target.o',
    'tools/maspsx/maspsx/second.s', 'tools/decomp-permuter/src/net/network.py',
])
def test_bulk_or_second_function_path_refused_even_when_manifest_lists_it(name):
    with pytest.raises(ValueError, match='forbidden'):
        validate(dict(members(), **{name: b'invented forbidden input'}))


@pytest.mark.parametrize('body', [elf(second=True), elf(extra_text=True), elf('Other'), b'not ELF'])
def test_whole_unit_object_cannot_hide_behind_target_filename(body):
    with pytest.raises(ValueError):
        validate(dict(members(), **{'package/target.o': body}))


def test_only_zero_gas_alignment_padding_may_follow_the_function():
    data = bytearray(elf(padding=True))
    worker.object_function(bytes(data), 'Invented')
    shoff = struct.unpack_from('<I', data, 32)[0]
    textoff = struct.unpack_from('<I', data, shoff + 40 + 16)[0]
    data[textoff + 15] = 1
    with pytest.raises(ValueError, match='outside'):
        worker.object_function(bytes(data), 'Invented')


def test_second_function_assembly_and_hidden_include_refused():
    for tail in (b'\nglabel Other\nendlabel Other\n', b'\n.incbin "image.iso"\n', b'\n.include "/private/unit.s"\n'):
        files = members()
        files['package/target.s'] += tail
        with pytest.raises(ValueError):
            validate(files)


def test_link_hash_and_size_boundaries(monkeypatch):
    with pytest.raises(ValueError, match='non-regular'):
        validate(members(), special='package/base.c')
    files = members()
    with pytest.raises(ValueError, match='hash mismatch'):
        worker.validate_archive(archive(files), {n: '0' * 64 for n in files}, 'Invented')
    monkeypatch.setattr(worker, 'CAP', 1000)
    with pytest.raises(ValueError, match='cap'):
        validate(files)


@pytest.mark.parametrize('changed', ['source.tar', 'manifest.json', 'entry.py', 'SHA256SUMS', 'extra'])
def test_manifest_tamper_is_refused_before_any_extraction(tmp_path, monkeypatch, changed):
    staged = tmp_path / 'input'
    digest = stage(staged)
    (staged / changed).write_bytes(b'tampered')
    monkeypatch.chdir(tmp_path)
    assert worker.main(['input', digest, 'permuter']) == 2
    assert not (tmp_path / 'permuter-work').exists()


def test_native_tools_are_relocated_with_their_loader_and_libraries(tmp_path, monkeypatch):
    program = tmp_path / 'cc1'
    program.write_bytes(b'invented native program')
    lib = tmp_path / 'libc.so.6'
    lib.write_bytes(b'invented library')
    loader = tmp_path / 'ld-linux-x86-64.so.2'
    loader.write_bytes(b'invented loader')
    monkeypatch.setattr(pp.subprocess, 'run', lambda *a, **kw: subprocess.CompletedProcess(a, 0,
                        f'libc.so.6 => {lib} (0x1)\n{loader} (0x2)\n', ''))
    files = {}
    pp.native_tool('cpp', str(program), files)
    wrapper = files['bin/cpp'][0]
    assert b'--library-path "$root/native/lib"' in wrapper and b' -E ' in wrapper
    assert str(tmp_path).encode() not in wrapper and b'/opt/' not in wrapper
    assert files['native/lib/libc.so.6'][0] == lib.read_bytes()


def test_portable_submit_is_plain_bounded_and_retains_input(tmp_path, monkeypatch):
    staged = tmp_path / 'prepared'
    stage(staged)
    for name in ('tools/mjs/Containerfile', 'requirements.txt', 'tools/mjs/entry.sh'):
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('invented image identity')
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    calls = []
    monkeypatch.setattr(pp.subprocess, 'run', lambda args, **kw: calls.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    job, name = pp.submit(tmp_path, staged, request())
    args, = calls
    assert job == '261202-145000-abcdef' and '--portable' in args and '--when' not in args
    assert [args[args.index(flag) + 1] for flag in ('-c', '-m', '-t')] == ['2', '1G', '121']
    inputs = Path(args[args.index('--input') + 1])
    assert inputs.name == name and inputs.is_dir()
    assert inputs.with_name(name + '.job.json').is_file()
    assert args[-5:] == ['sh', name + '/entry.sh', name, worker.sha((inputs / 'SHA256SUMS').read_bytes()), 'permuter']


def test_collect_uses_returned_portable_folder_and_is_repeatable(tmp_path, monkeypatch, capsys):
    job = '261202-145000-abcdef'
    name = 'permuter-' + 'd' * 64 + '-invented'
    monkeypatch.setattr(pf, 'MJS_JOBS', tmp_path / 'jobs')
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'must-not-read-share')
    work = pf.MJS_JOBS / job / 'work'
    digest = stage(work / name)
    result = work / 'permuter-work/result'
    result.mkdir(parents=True)
    for n in pf.FILES:
        (result / n).write_bytes(members()['package/' + n])
    (result / 'result.json').write_text(json.dumps(dict(request(), rc=0)))
    (result / 'output-5-1').mkdir()
    for n, text in [('source.c', 'invented improvement'), ('score.txt', '5'), ('diff.txt', 'invented diff')]:
        (result / 'output-5-1' / n).write_text(text)
    spec = request()
    record = dict(id=job, key=f'mml-pm-{spec["rev"]}-{spec["token"]}-search', state='done', exit=0,
                  argv=['sh', name + '/entry.sh', name, digest, 'permuter'])
    monkeypatch.setattr(pf, 'mjs_status', lambda j: record)
    for _ in range(2):
        assert pf.mjs_collect(job, tmp_path / 'collected', tmp_path) == 0
    assert (tmp_path / 'collected/output-5-1/source.c').read_text() == 'invented improvement'
    assert 'permuter score 5' in capsys.readouterr().out
    assert not pf.MJS_RUNS.exists()
    record['key'] += '-wrong'
    with pytest.raises(ValueError, match='key/request'):
        pf.mjs_collect(job, tmp_path / 'collected', tmp_path)


def test_unconfirmed_prepare_resume_never_submits_twice(tmp_path, monkeypatch):
    calls = []
    monkeypatch.setattr(pp, 'submit', lambda *a: calls.append(a) or (_ for _ in ()).throw(ValueError('uncertain reply')))
    with pytest.raises(ValueError, match='uncertain'):
        pf.portable_resume(tmp_path, request(), None, tmp_path, detach=True)
    with pytest.raises(ValueError, match='already attempted'):
        pf.portable_resume(tmp_path, request(), None, tmp_path, detach=True)
    assert len(calls) == 1


def test_wait_timeout_retains_active_job_without_cancellation_or_resubmit(monkeypatch):
    calls = []
    def expired(args, **kw):
        calls.append(args)
        raise subprocess.TimeoutExpired(args, 1)
    monkeypatch.setattr(pf.subprocess, 'run', expired)
    with pytest.raises(ValueError, match='retained'):
        pf.wait_job('261202-145000-abcdef', 1)
    assert len(calls) == 1 and calls[0][1] == 'wait'


def test_search_score_and_compiler_fingerprint_are_acceptance_gates(tmp_path, monkeypatch):
    spec = request()
    monkeypatch.setattr(worker.subprocess, 'run', lambda *a, **kw: subprocess.CompletedProcess(a, 0, '[Invented] base score = 8\n', ''))
    monkeypatch.setattr(worker.subprocess, 'Popen', lambda *a, **kw: pytest.fail('must not search'))
    with pytest.raises(ValueError, match='base score differs'):
        worker.search(tmp_path, spec, {})
    monkeypatch.setattr(worker.subprocess, 'run', lambda *a, **kw: subprocess.CompletedProcess(a, 0, '[Invented] base score = 7\n', ''))
    monkeypatch.setattr(worker, 'fingerprint', lambda *a: '0' * 64)
    with pytest.raises(ValueError, match='compiler output differs'):
        worker.search(tmp_path, spec, {})


def test_default_client_prepares_in_mjs_and_nonportable_stays_explicit(tmp_path, monkeypatch):
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'runs')
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    submitted = []
    monkeypatch.setattr(pf.subprocess, 'run', lambda args, **kw: submitted.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    for options, portable_expected in [([], True), (['--non-portable'], False)]:
        assert pf.main(['Invented', '--detach', *options], root=tmp_path) == 0
        path = Path(submitted[-1][-1])
        spec = json.loads((path / 'request.json').read_text())
        assert spec['portable'] is portable_expected
        assert 'tools/mjs/run.py' in submitted[-1][1]
    assert len(submitted) == 2


