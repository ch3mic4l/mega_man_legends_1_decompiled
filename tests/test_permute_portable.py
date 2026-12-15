"""Portable permuter boundaries: invented objects/packages and fake MJS only."""
import io
import json
from pathlib import Path
import shutil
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
            'package/target.o': elf(), 'package/base.o': elf()}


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


@pytest.mark.parametrize('name', ['target.o', 'base.o'])
@pytest.mark.parametrize('body', [elf(second=True), elf(extra_text=True), elf('Other'), b'not ELF'])
def test_whole_unit_object_cannot_hide_behind_target_filename(body, name):
    with pytest.raises(ValueError):
        validate(dict(members(), **{'package/' + name: body}))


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
    assert b'/..' not in wrapper and b'MML_PORTABLE_ROOT' in wrapper


@pytest.mark.parametrize('inside_mjs', [False, True])
def test_portable_submit_is_plain_bounded_and_retains_input(tmp_path, monkeypatch, inside_mjs):
    staged = tmp_path / 'prepared'
    stage(staged)
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    if inside_mjs:
        monkeypatch.setenv('MJS_NODE', 'invented-house')
    else:
        monkeypatch.delenv('MJS_NODE', raising=False)
    calls = []
    monkeypatch.setattr(pp.subprocess, 'run', lambda args, **kw: calls.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    if inside_mjs:
        with pytest.raises(ValueError, match='submitting host'):
            pp.submit(tmp_path, staged, request())
        assert calls == []
        assert not (tmp_path / 'scratch').exists()
        return
    job, name = pp.submit(tmp_path, staged, request())
    args, = calls
    assert job == '261202-145000-abcdef' and '--portable' in args and '--when' not in args
    assert '--image' in args and '--game-data' in args
    assert [args[args.index(flag) + 1] for flag in ('-c', '-m', '-t')] == ['2', '1G', '121']
    inputs = Path(args[args.index('--input') + 1])
    assert inputs.name == name and inputs.is_dir()
    assert inputs.parent == tmp_path / 'scratch/mjs-portable'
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
    monkeypatch.setattr(worker, 'fingerprint', lambda *a: spec['base_fingerprint'])
    monkeypatch.setattr(worker.subprocess, 'run', lambda *a, **kw: subprocess.CompletedProcess(a, 0, '[Invented] base score = 8\n', ''))
    monkeypatch.setattr(worker.subprocess, 'Popen', lambda *a, **kw: pytest.fail('must not search'))
    with pytest.raises(ValueError, match='base score differs'):
        worker.search(tmp_path, spec, {})
    monkeypatch.setattr(worker.subprocess, 'run', lambda *a, **kw: subprocess.CompletedProcess(a, 0, '[Invented] base score = 7\n', ''))
    monkeypatch.setattr(worker, 'fingerprint', lambda tool, path, env: spec['base_fingerprint'] if path.name == 'base.o' else '0' * 64)
    with pytest.raises(ValueError, match='compiler output differs'):
        worker.search(tmp_path, spec, {})


def test_caller_always_uses_mjs_preparation_and_nonportable_stays_explicit(tmp_path, monkeypatch):
    monkeypatch.setattr(pf.codesnap, 'resolve', lambda rev, root: None)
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
        assert '--game-data' in submitted[-1]
    assert len(submitted) == 2


@pytest.mark.parametrize('snapshot,logo,flag', [('revision', False, '--code-only'),
    ('split', False, '--code-only'), (None, False, '--game-data'),
    ('revision', True, '--game-data'), ('split', True, '--game-data')])
def test_snapshot_preparation_uses_code_only_without_home_flag(tmp_path, monkeypatch, snapshot, logo, flag):
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'runs')
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setattr(pf.codesnap, 'available', lambda rev: snapshot == 'revision')
    monkeypatch.setattr(pf.codesnap, 'needs_home', lambda *a: logo)
    def resolve(rev, root):
        assert root == tmp_path
        assert not logo, 'LOGO must bypass snapshot selection'
        return (Path('/invented/snapshot'), 'b' * 64, snapshot) if snapshot else None
    monkeypatch.setattr(pf.codesnap, 'resolve', resolve)
    calls = []
    monkeypatch.setattr(pf.subprocess, 'run', lambda args, **kw: calls.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    assert pf.main(['Invented', '--detach'], root=tmp_path) == 0
    args, = calls
    assert flag in args
    assert '--home-only' not in args
    assert ('--game-data' in args) != ('--code-only' in args)
    assert not any('/disks' in a or '/..' in a or '/{bin,' in a for a in args)


def test_compiler_wrapper_has_explicit_worker_root():
    body = pp.compiler_script([['cpp', '-P'], ['bin/gcc-invented/cc1'],
                               ['python3', 'tools/maspsx/maspsx.py'], ['as']])
    assert b'MML_PORTABLE_ROOT' in body and b'/..' not in body


def test_portable_worker_reuses_completed_digest_marked_work(tmp_path, monkeypatch, capsys):
    digest = stage(tmp_path / 'input')
    root = tmp_path / 'permuter-work'
    (root / 'result').mkdir(parents=True)
    (root / '.bundle').write_text(digest)
    (root / 'result/result.json').write_text(json.dumps(dict(request(), rc=0)))
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(worker, 'search', lambda *a: pytest.fail('repeated a finished search'))
    assert worker.main(['input', digest, 'permuter']) == 0
    assert 'reuse completed' in capsys.readouterr().out


@pytest.mark.parametrize('seeded', [False, True])
def test_ready_caller_submits_preparation_without_reading_or_building_game_inputs(tmp_path, monkeypatch, seeded):
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'runs')
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setattr(pf.codesnap, 'resolve', lambda rev, root: None)
    def forbidden(*a, **kw):
        pytest.fail('host inspected or prepared game inputs')
    for name in ('caller_missing', 'prepare_start', 'prepare_portable'):
        monkeypatch.setattr(pf, name, forbidden)
    submissions = []
    monkeypatch.setattr(pf.subprocess, 'run', lambda args, **kw: submissions.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    args = ['Invented', '--time', '2m', '--cores', '2', '--detach']
    if seeded:
        seed = tmp_path / 'seed.c'
        seed.write_bytes(b'int Invented(void) { return 7; }\n')
        args += ['--seed', str(seed)]
    assert pf.main(args, root=tmp_path) == 0
    args, = submissions
    assert '--mjs-worker' in args and '--game-data' in args
    run = Path(args[-1])
    spec = json.loads((run / 'request.json').read_text())
    assert spec['portable'] is True
    assert pf.worker_seed(run, spec) == (b'int Invented(void) { return 7; }\n' if seeded else None)


@pytest.mark.parametrize('variable', ['MJS_NODE', 'MJS_JOB_ID'])
def test_nested_permuter_client_refuses_before_preparation_or_submission(tmp_path, monkeypatch, capsys, variable):
    monkeypatch.setattr(pf, 'MJS_RUNS', tmp_path / 'runs')
    monkeypatch.setattr(pf.mjs_suite, 'committed', lambda root: 'a' * 40)
    monkeypatch.setattr(pf.mjs_suite, 'reachable', lambda: True)
    monkeypatch.setenv(variable, 'invented-job')
    def forbidden(*a, **kw):
        pytest.fail('nested client did work')
    monkeypatch.setattr(pf, 'prepare_start', forbidden)
    monkeypatch.setattr(pf.mjs_suite, 'committed', forbidden)
    monkeypatch.setattr(pf.subprocess, 'run', forbidden)
    assert pf.main(['Invented', '--detach'], root=tmp_path) == 2
    assert 'submitting host' in capsys.readouterr().err
    assert not pf.MJS_RUNS.exists()


def test_caller_readiness_requires_unit_inputs_not_a_global_build(tmp_path, monkeypatch):
    for name in ('extract', 'build/us'):
        (tmp_path/name).mkdir(parents=True)
    for name in ('build.ninja', 'objdiff.json', 'expected.o', 'linked.elf', 'unit.s', 'stamp'):
        (tmp_path/name).touch()
    unit = dict(name='main/invented', target='expected.o')
    monkeypatch.setattr(pf.pm.diff, 'load_units', lambda *a: [unit])
    monkeypatch.setattr(pf.pm.diff, 'linked_elf_path', lambda *a: tmp_path/'linked.elf')
    monkeypatch.setattr(pf.pm, 'expected_paths', lambda *a: (tmp_path/'unit.s', tmp_path/'stamp', tmp_path/'data'))
    spec = dict(request(), unit=unit['name'])
    assert pf.caller_missing(tmp_path, spec) is None
    (tmp_path/'expected.o').unlink()
    assert pf.caller_missing(tmp_path, spec) == 'expected/linked objects missing for main/invented'


def test_code_only_refreshes_expected_and_linked_targets_before_import(tmp_path, monkeypatch):
    monkeypatch.setenv('MML_CODE_ONLY', '1')
    unit = dict(name='main/invented', target='expected/invented.o')
    spec = dict(request(), unit=unit['name'])
    events = []
    monkeypatch.setattr(pf, 'worker_seed', lambda *a: None)
    monkeypatch.setattr(pf.pm, 'build_missing', lambda *a: events.append('missing'))
    monkeypatch.setattr(pf.pm.diff, 'resolve', lambda *a: unit)
    monkeypatch.setattr(pf.pm.diff, 'linked_elf_path', lambda *a: tmp_path/'build/us/main.elf')
    monkeypatch.setattr(pf.pm, 'build_jobs', lambda: 2)
    def ninja(args, **kwargs):
        assert args == ['ninja', '-j2', 'expected/invented.o', 'build/us/main.elf']
        assert kwargs == dict(cwd=tmp_path, check=True)
        events.append('ninja')
    monkeypatch.setattr(pf.subprocess, 'run', ninja)
    def prepare(*args, **kw):
        assert events == ['missing', 'ninja']
        events.append('import')
        return unit, tmp_path/'package'
    monkeypatch.setattr(pf.pm, 'prepare', prepare)
    def score(*args):
        assert events == ['missing', 'ninja', 'import']
        return 'linked score'
    monkeypatch.setattr(pf.pm, 'check_start', score)
    assert pf.prepare_start(tmp_path/'run', spec, tmp_path)[2] == 'linked score'


def test_seed_is_compiled_before_linked_score_and_portable_fingerprint(tmp_path, monkeypatch):
    run = tmp_path / 'run'
    run.mkdir()
    source = b'int Invented(void) { return 7; }\n'
    spec = dict(request(), seed_sha256=pf.stage_seed(run, source))
    pkg = tmp_path / 'package'
    pkg.mkdir()
    (pkg / 'base.c').write_bytes(b'imported source')
    (pkg / 'base.o').write_bytes(b'stale imported object')
    unit = dict(name='main/invented')
    monkeypatch.setattr(pf.pm, 'build_missing', lambda *a: None)
    monkeypatch.setattr(pf.pm, 'prepare', lambda *a, **kw: (unit, pkg))
    def compile_seed(args, **kw):
        assert args == ['bash', str(pkg/'compile.sh'), str(pkg/'base.c'), '-o', str(pkg/'base.o')]
        assert not (pkg/'base.o').exists()
        assert (pkg/'base.c').read_bytes() == source
        (pkg/'base.o').write_bytes(elf())
        return subprocess.CompletedProcess(args, 0)
    monkeypatch.setattr(pf.subprocess, 'run', compile_seed)
    def score(*args):
        assert (pkg/'base.o').read_bytes() == elf()
        return 'Invented: imported start score 7; full-unit linked DIFFER; single-function linked DIFFER'
    monkeypatch.setattr(pf.pm, 'check_start', score)
    assert pf.prepare_start(run, spec, tmp_path)[:2] == (unit, pkg)


@pytest.mark.parametrize('fault', ['object', 'seed'])
def test_packaged_seed_and_object_are_checked_before_search(tmp_path, monkeypatch, fault):
    spec = request()
    (tmp_path/'package').mkdir()
    (tmp_path/'package/base.c').write_bytes(b'invented seed')
    spec['seed_sha256'] = '0' * 64
    monkeypatch.setattr(worker, 'fingerprint', lambda *a: '0' * 64 if fault == 'object' else spec['base_fingerprint'])
    monkeypatch.setattr(worker.subprocess, 'run', lambda *a, **kw: pytest.fail('permuter started before validation'))
    with pytest.raises(ValueError, match='base.o differs' if fault == 'object' else 'seed provenance'):
        worker.search(tmp_path, spec, {})


# --- m7-toollayers1: the permuter's tools are the content-addressed layer tools-permuter-<sha> ---------------------------------
TOOLS = {'tools/permute_guard.py': b'# invented guard\n', 'bin/objdump': b'#!/bin/sh\nexit 0\n',
         'tools/mjs/portable_permuter_entry.py': b'# invented verifier\n'}


def stage_layered(path, base_c=b'void Invented(void) {}\n', token='b' * 16):
    """A prepared folder of the layered form (build()'s outputs: the four outer files, SHA256SUMS, layer.tar). Returns
    (digest, layer name)."""
    spec = dict(request(), token=token)
    files = dict(members(), **TOOLS, **{'request.json': json.dumps(spec).encode(), 'package/base.c': base_c})
    files = {n: (b, 0o644) for n, b in files.items()}
    layer_files = sorted(n for n in files if not n.startswith(worker.LAYER_FREE))
    layer = pp.deterministic_tar({n: files[n] for n in layer_files})
    data = pp.deterministic_tar({n: v for n, v in files.items() if n not in layer_files})
    name = 'tools-permuter-' + worker.sha(layer)
    manifest = dict(kind='permuter', request=spec, files={n: worker.sha(b) for n, (b, _m) in files.items()},
                    layer=dict(name=name, files=layer_files))
    outer = {'source.tar': data, 'entry.sh': pp.BOOTSTRAP, 'entry.py': files['tools/mjs/portable_permuter_entry.py'][0],
             'manifest.json': json.dumps(manifest).encode()}
    sums = ''.join(worker.sha(body) + '  ' + n + '\n' for n, body in sorted(outer.items())).encode()
    path.mkdir(parents=True)
    for n, body in dict(outer, SHA256SUMS=sums, **{'layer.tar': layer}).items():
        (path / n).write_bytes(body)
    return worker.sha(sums), name


def test_permuter_layer_holds_only_tools_and_is_the_same_for_another_function(tmp_path):
    """Fails at BASE (one source.tar of tools and package per submission: every search re-sent the whole closure)."""
    _d1, first = stage_layered(tmp_path / 'one')
    _d2, second = stage_layered(tmp_path / 'two', base_c=b'void Invented(void) { /* another start */ }\n', token='c' * 16)
    assert first == second                                       # new package, same tools: the same layer, nothing re-sent
    with tarfile.open(tmp_path / 'one' / 'layer.tar') as t:
        assert sorted(t.getnames()) == ['bin/objdump', 'tools/permute_guard.py']
    with tarfile.open(tmp_path / 'one' / 'source.tar') as t:
        assert not any(n in t.getnames() for n in ('bin/objdump', 'tools/permute_guard.py'))
    assert (tmp_path / 'one' / 'layer.tar').read_bytes() == (tmp_path / 'two' / 'layer.tar').read_bytes()


def test_portable_submit_passes_the_layer_as_its_own_plain_input(tmp_path, monkeypatch):
    prepared = tmp_path / 'prepared'
    digest, name = stage_layered(prepared)
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    monkeypatch.delenv('MJS_NODE', raising=False)
    calls = []
    monkeypatch.setattr(pp.subprocess, 'run', lambda args, **kw: calls.append(args) or
                        subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    job, staged_name = pp.submit(tmp_path, prepared, request())
    args, = calls
    inputs = [args[i + 1] for i, a in enumerate(args) if a == '--input']
    cache = tmp_path / 'scratch/mjs-portable'
    assert inputs == [str(cache / staged_name), str(cache / name)]
    assert sorted(p.name for p in (cache / name).iterdir()) == ['layer.tar']
    assert not any(p.is_symlink() for p in (cache / name).rglob('*'))
    assert 'layer.tar' not in {p.name for p in (cache / staged_name).iterdir()}
    assert args[-5:] == ['sh', staged_name + '/entry.sh', staged_name, digest, 'permuter']     # the collector's argv shape
    inode = (cache / name / 'layer.tar').stat().st_ino
    pp.submit(tmp_path, prepared, dict(request(), token='d' * 16))
    assert (cache / name / 'layer.tar').stat().st_ino == inode    # a complete layer folder is never rewritten


def test_a_layer_over_the_per_file_cap_but_within_the_bundle_cap_is_submitted(tmp_path, monkeypatch):
    """Failed at b89ade3e65 (MJS GAP: 'needs regular bounded input .../prepared/layer.tar' on a real 55 MB layer: the
    caller bounded the whole layer by the per-file cap)."""
    prepared = tmp_path / 'prepared'
    _digest, name = stage_layered(prepared)
    size = (prepared / 'layer.tar').stat().st_size
    monkeypatch.setattr(worker, 'FILE_CAP', size - 1)              # the layer is now bigger than one file may be
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    monkeypatch.delenv('MJS_NODE', raising=False)
    monkeypatch.setattr(pp.subprocess, 'run', lambda args, **kw: subprocess.CompletedProcess(args, 0, '261202-145000-abcdef\n'))
    pp.submit(tmp_path, prepared, request())
    assert (tmp_path / 'scratch/mjs-portable' / name / 'layer.tar').stat().st_size == size
    monkeypatch.setattr(worker, 'CAP', size - 1)                   # over the bundle cap: still refused
    shutil.rmtree(tmp_path / 'scratch')
    # entry.verify refuses the inline bundle first ('bundle exceeds'); layer_folder's own bound ('bounded input') backs it up
    with pytest.raises(ValueError, match='bundle exceeds|bounded input'):
        pp.submit(tmp_path, prepared, request())


@pytest.mark.parametrize('how', ['missing', 'mismatched', 'extra file'])
def test_worker_refuses_a_missing_or_mismatched_layer(tmp_path, monkeypatch, how):
    job = tmp_path / 'job'
    digest, name = stage_layered(job / 'input')
    layer = job / name
    layer.mkdir()
    (job / 'input' / 'layer.tar').rename(layer / 'layer.tar')
    monkeypatch.chdir(job)
    manifest, files = worker.verify(job / 'input', digest, 'cwd')     # the complete job folder verifies
    assert {'bin/objdump', 'package/base.o'} <= files.keys()
    if how == 'missing':
        shutil.rmtree(layer)
    elif how == 'mismatched':
        (layer / 'layer.tar').write_bytes(pp.deterministic_tar({'bin/objdump': (b'other', 0o755)}))
    else:
        (layer / 'x').write_bytes(b'')
    monkeypatch.setattr(worker, 'search', lambda *a: pytest.fail('searched without its layer'))
    assert worker.main(['input', digest, 'permuter']) == 2
    assert not (job / 'permuter-work').exists()
    # the collector (no layer in the finished job's folder) still verifies the submission's own part
    if how == 'missing':
        assert worker.verify(job / 'input', digest)[0]['layer']['name'] == name
# --- m7-scratchwork1: the search works in MJS's scratch folder; the job folder keeps the marker and result/ only -------------------
def fake_search(seen):
    def search(root, spec, env, started=None):
        seen.append(root)
        out = root / 'package/output-3-1'
        out.mkdir(parents=True)
        for name, text in [('source.c', 'invented improvement'), ('score.txt', '3'), ('diff.txt', 'invented diff')]:
            (out / name).write_text(text)
        (root / 'package/scratch-only.bin').write_bytes(b'invented intermediate')
        return 123
    return search


@pytest.mark.parametrize('mode', ['scratch', 'none', 'inside', 'relative'])
def test_portable_worker_searches_in_scratch_and_leaves_only_results(tmp_path, monkeypatch, capsys, mode):
    job = tmp_path / 'job'
    digest = stage(job / 'input')
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    (job / 'inner').mkdir()
    if mode == 'none':
        monkeypatch.delenv('MJS_SCRATCH', raising=False)
    else:
        monkeypatch.setenv('MJS_SCRATCH', {'scratch': str(scratch), 'inside': str(job / 'inner'), 'relative': 'inner'}[mode])
    monkeypatch.chdir(job)
    seen = []
    monkeypatch.setattr(worker, 'search', fake_search(seen))
    assert worker.main(['input', digest, 'permuter']) == 0
    err = capsys.readouterr().err
    out = job / 'permuter-work'
    if mode == 'scratch':
        # before the fix the search ran in job/permuter-work (package, tools, home, tmp: all copied back by MJS)
        assert seen == [scratch.resolve() / 'permuter-work'] and err == ''
        assert sorted(p.name for p in out.iterdir()) == ['.bundle', 'result']
    else:
        assert seen == [out] and 'work tree in the job folder' in err
    # what permute_farm.py --collect reads (work/permuter-work/result): the package files, the outputs, result.json, job.txt
    result = out / 'result'
    assert sorted(str(p.relative_to(result)) for p in result.rglob('*') if p.is_file()) == sorted(
        [n for n in worker.PACKAGE if n != 'target.s'] + ['output-3-1/source.c', 'output-3-1/score.txt',
                                                          'output-3-1/diff.txt', 'result.json', 'job.txt'])
    assert json.loads((result / 'result.json').read_text())['peak_group_rss_bytes'] == 123
    # a rerun of the same job reuses the result in the job folder without searching again
    monkeypatch.setattr(worker, 'search', lambda *a: pytest.fail('repeated a finished search'))
    assert worker.main(['input', digest, 'permuter']) == 0
    assert 'reuse completed' in capsys.readouterr().out


def test_portable_worker_rerun_clears_an_earlier_scratch_tree(tmp_path, monkeypatch):
    job = tmp_path / 'job'
    digest = stage(job / 'input')
    scratch = tmp_path / 'scratch'
    (scratch / 'permuter-work/stale').mkdir(parents=True)
    monkeypatch.setenv('MJS_SCRATCH', str(scratch))
    monkeypatch.chdir(job)
    monkeypatch.setattr(worker, 'search', fake_search([]))
    assert worker.main(['input', digest, 'permuter']) == 0
    assert not (scratch / 'permuter-work/stale').exists()


def test_search_stops_inside_the_job_timeout_counted_from_worker_start():
    """m7-permtune1: three 25-minute searches ran into the 1620 s job timeout (exit 124) and lost every output, because
    start-up came on top of --time. The search ends STOP_RESERVE seconds before the timeout at the latest."""
    seconds = 1500
    timeout = seconds + worker.JOB_SLACK
    # quick start-up: the full --time
    assert worker.search_deadline(0, 10, seconds) == 10 + seconds
    # slow start-up (base compile on a loaded node): cut so the stop and copy still fit
    end = worker.search_deadline(0, 200, seconds)
    assert end < 200 + seconds and timeout - end == worker.STOP_RESERVE
    # the stop waits up to 20 s for SIGINT; copying the outputs is fast: the reserve covers both with room
    assert worker.STOP_RESERVE >= 20 + 30 and worker.JOB_SLACK > worker.STOP_RESERVE


def test_search_sigints_at_the_capped_deadline_and_keeps_outputs(tmp_path, monkeypatch):
    spec = request()
    spec['seconds'] = 1500
    clock = {'now': 0.0}
    monkeypatch.setattr(worker.time, 'monotonic', lambda: clock['now'])
    monkeypatch.setattr(worker.time, 'sleep', lambda s: clock.__setitem__('now', clock['now'] + 10))
    monkeypatch.setattr(worker, 'fingerprint', lambda *a: spec['base_fingerprint'])

    def run(*a, **kw):
        clock['now'] = 300.0                     # start-up and the base compile took 300 s of the job's 1620
        return subprocess.CompletedProcess(a, 0, '[Invented] base score = 7\n', '')
    monkeypatch.setattr(worker.subprocess, 'run', run)
    monkeypatch.setattr(worker, 'group_rss', lambda pgid: 0)
    events = []

    class Proc:
        pid = 4242
        def __init__(self, argv, **kw):
            events.append(('guard', int(argv[3])))
        def poll(self):
            return -2 if events[-1][0] == 'sigint' else None
        def send_signal(self, sig):
            events.append(('sigint', clock['now']))
        def wait(self, timeout=None):
            return -2
    monkeypatch.setattr(worker.subprocess, 'Popen', Proc)
    worker.search(tmp_path, spec, {}, started=0.0)
    deadline = 1500 + worker.JOB_SLACK - worker.STOP_RESERVE
    assert events[0] == ('guard', int(deadline - 300) + 5)
    assert events[1][0] == 'sigint' and deadline <= events[1][1] < deadline + 10
    assert events[1][1] + 20 < 1500 + worker.JOB_SLACK


def test_fingerprint_ignores_line_marker_labels_but_not_code_or_relocations(tmp_path):
    """m7-permtune1: base.o and the permuter's debug_compiled_object.o carry the same code under differently numbered
    line-marker labels (LM<n>); the fingerprint must match them and still tell a changed word or relocation apart.
    Synthetic assembly only (no game instructions)."""
    import shutil
    if not (shutil.which('mipsel-linux-gnu-as') and shutil.which('mipsel-linux-gnu-objdump')):
        pytest.skip('MIPS binutils missing')

    def obj(name, body):
        src = tmp_path / (name + '.s')
        src.write_text('.set noreorder\n.text\n.globl Invented\nInvented:\n' + body)
        out = tmp_path / (name + '.o')
        subprocess.run(['mipsel-linux-gnu-as', '-march=r3000', '-o', str(out), str(src)], check=True)
        return worker.fingerprint('mipsel-linux-gnu-objdump', out)

    code = ('{a}:\n lbu $2,15($17)\n{b}:\n bne $3,$2,{c}\n nop\n jal Other\n nop\n'
            '{c}:\n addiu $5,$16,13\n jr $31\n nop\n')
    base = obj('base', code.format(a='LM50', b='LM51', c='LM52'))
    assert obj('renumbered', code.format(a='LM51', b='LM52', c='LM53')) == base
    assert obj('extra_label', 'LM9:\n' + code.format(a='LM50', b='LM51', c='LM52')) == base
    assert obj('other_word', code.format(a='LM50', b='LM51', c='LM52').replace('15($17)', '14($17)')) != base
    assert obj('other_reloc', code.format(a='LM50', b='LM51', c='LM52').replace('jal Other', 'jal Another')) != base
    assert obj('other_target', code.format(a='LM50', b='LM51', c='LM52').replace('bne $3,$2,LM52', 'bne $3,$2,LM50')) != base
