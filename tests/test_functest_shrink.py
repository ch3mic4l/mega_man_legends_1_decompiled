"""m7-shrinkbin1: function-test binaries are sent stripped and xz-compressed, the debug file stays home, the worker checks the
unpacked binary's hash before it runs, and a failing sanitizer trace gets file:line back at home. Built from a small C program
(gcc, binutils; ASan for the negative control) in the test's own folder; no scheduler, no game data."""
import base64
import hashlib
import importlib
import json
import lzma
import os
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
REV = 'a' * 40

PROGRAM = r'''#include <stdio.h>
#include <stdlib.h>
#include <string.h>

__attribute__((noinline)) static int control_overflow(int n)
{
    volatile int *cells = malloc(4 * sizeof(int));
    int value = cells[n]; /* SHRINK-CONTROL-LINE */
    free((void *)cells);
    return value;
}

int main(int argc, char **argv)
{
    const char *fault = getenv("SHRINK_CONTROL_FAULT");
    if (argc > 1 && strcmp(argv[1], "--list") == 0) {
        puts("Alpha");
        return 0;
    }
    if (fault)
        return control_overflow(atoi(fault));
    puts("pc-functest: PASS (7 checks, 1 function(s))");
    return 0;
}
'''
CONTROL_LINE = PROGRAM.split('/* SHRINK-CONTROL-LINE */')[0].count('\n') + 1


def need(*tools):
    missing = [t for t in tools if shutil.which(t) is None]
    if missing:
        pytest.fail('MJS GAP: this job lacks ' + ', '.join(missing))


@pytest.fixture
def fm(tmp_path, monkeypatch):
    module = importlib.import_module('functest_mjs')
    monkeypatch.setattr(module, 'RUNS', tmp_path / 'runs')
    monkeypatch.setenv('MML_TMPDIR', str(tmp_path / 'scratch'))
    for name in ('MJS_NODE', 'MJS_JOB_ID', 'MML_PORTABLE_CODE', 'MML_CODE_ONLY', 'MML_PORTABLE_JOB', 'MML_DISC'):
        monkeypatch.delenv(name, raising=False)
    return module


def build(fm, tmp_path, *, san=False):
    need('gcc', 'objcopy', 'readelf', 'addr2line')
    source = tmp_path / 'shrinkctl.c'
    source.write_text(PROGRAM)
    out = tmp_path / ('built-san' if san else 'built-plain')
    out.mkdir()
    binary = out / 'pc_functest'
    flags = ['-fsanitize=address', '-fno-omit-frame-pointer'] if san else []
    subprocess.run(['gcc', '-g', '-O0', '-no-pie', *flags, '-o', str(binary), str(source)], check=True, timeout=120)
    fm.build_rev.sidecar(binary).write_text(json.dumps(dict(rev=REV, dirty=False, sha256=fm.build_rev.sha256_file(binary))))
    return binary


def sections(path):
    return subprocess.run(['readelf', '-S', '-W', str(path)], capture_output=True, text=True, check=True).stdout


def payload(san=False):
    spec = dict(names=['Alpha'], san=san, timeout=120, mem_gb=0, verbose=False, caps={})
    if san:
        spec.update(asan_options='detect_leaks=0:abort_on_error=0', ubsan_options='halt_on_error=1')
    return base64.urlsafe_b64encode(json.dumps(spec).encode()).decode()


def worker_env(**extra):
    """The environment of a bare worker `python3`: an MJS code job sets PYTHONHOME to its bundled stdlib for the venv's
    Python, which a different system python3 cannot start with (m7-shrinkbin1 r2: 'No module named encodings')."""
    env = {k: v for k, v in os.environ.items() if k not in ('MML_TMPDIR', 'MJS_SCRATCH', 'PYTHONHOME', 'PYTHONPATH')}
    env.update(extra)
    return env


def run_worker(fm, sent, unpack, tmp_path, *, san=False, env=None):
    command = [payload(san) if x == '{}' else x for x in fm.portable_command(sent, unpack)]
    work, scratch = tmp_path / 'job', tmp_path / 'mjs-scratch'
    work.mkdir(exist_ok=True)
    scratch.mkdir(exist_ok=True)
    full = worker_env(MJS_INPUTS=str(sent.parent), MJS_SCRATCH=str(scratch), MML_LOCAL_SLOTS='0', **(env or {}))
    return subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=120, env=full)


def test_stage_splits_debug_strips_and_compresses_content_named(fm, tmp_path, capsys):
    binary = build(fm, tmp_path)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage', shrink=True)
    record = json.loads(fm.shrink_record_path(staged).read_text())
    sent = staged.with_name(record['sent'])
    assert fm.SENT_RE.fullmatch(sent.name) and sent.name == 'pc_functest-plain-xz-' + record['sent_sha256']
    assert hashlib.sha256(sent.read_bytes()).hexdigest() == record['sent_sha256']
    assert sorted(p.name for p in staged.parent.iterdir()) == sorted(
        [staged.name, staged.name + '.debug', staged.name + '.shrink.json', sent.name])
    assert record['binary_sha256'] == fm.build_rev.sha256_file(binary) and staged.read_bytes() == binary.read_bytes()
    readelf = subprocess.run(['readelf', '-n', str(binary)], capture_output=True, text=True).stdout
    assert record['build_id'] and record['build_id'] in readelf
    stripped = lzma.decompress(sent.read_bytes())
    assert hashlib.sha256(stripped).hexdigest() == record['stripped_sha256'] and len(stripped) == record['stripped_bytes']
    unpacked = tmp_path / 'unpacked'
    unpacked.write_bytes(stripped)
    assert '.debug_info' in sections(binary) and '.debug_info' not in sections(unpacked)
    assert '.gnu_debuglink' in sections(unpacked) and '.symtab' in sections(unpacked)
    assert '.debug_info' in sections(fm.debug_path(staged))
    assert record['sent_bytes'] < record['stripped_bytes'] < record['binary_bytes']
    assert 'functest_mjs: shrink plain binary' in capsys.readouterr().out
    # deterministic: the same binary gives the same sent name (the farm cache reuses it)
    again = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage2', shrink=True)
    assert fm.sent_input(again)[0].name == sent.name


def test_submit_sends_only_the_shrunk_input(fm, tmp_path, monkeypatch):
    binary = build(fm, tmp_path)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage', shrink=True)
    sent, unpack = fm.sent_input(staged)
    calls = []
    monkeypatch.setattr(fm.subprocess, 'run', lambda args, **kw: calls.append(args) or
                        subprocess.CompletedProcess(args, 0, 'g261214-123456-abcdef\n'))
    assert fm.submit_portable(REV, staged, [payload()], cpus=1, timeout=60, key='synthetic-key') == 'g261214-123456-abcdef'
    args, = calls
    assert [args[i + 1] for i, x in enumerate(args) if x == '--input'] == [str(sent)]
    assert not any('.debug' in x or x.endswith(staged.name) for x in args)
    command = args[args.index('--') + 1:args.index(':::')]
    assert command[-2] == sent.name and json.loads(base64.urlsafe_b64decode(command[-1])) == unpack
    assert unpack == {k: json.loads(fm.shrink_record_path(staged).read_text())[k]
                      for k in ('codec', 'binary_sha256', 'stripped_sha256', 'build_id')}


def test_worker_unpacks_checks_and_runs(fm, tmp_path):
    binary = build(fm, tmp_path)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage', shrink=True)
    sent, unpack = fm.sent_input(staged)
    p = run_worker(fm, sent, unpack, tmp_path)
    assert p.returncode == 0, p.stdout + p.stderr
    record = json.loads(p.stdout.split('mjs-ft-batch: ')[1])
    assert record['summary'] == 'pc-functest: PASS (7 checks, 1 function(s))' and record['code'] == 0
    assert record['sha256'] == unpack['binary_sha256'] and record['build_id'] == unpack['build_id']
    assert f"sent=xz:{fm.SENT_RE.fullmatch(sent.name)[2]}" in p.stdout
    # unpacked into MJS's scratch folder, never the job folder MJS copies back
    assert (tmp_path / 'mjs-scratch/scratch/unpacked' / staged.name).is_file()
    assert not (tmp_path / 'job/scratch').exists()


@pytest.mark.parametrize('fault', ['sent-bytes', 'stripped-hash', 'no-record', 'not-xz', 'record-on-raw'])
def test_worker_refuses_a_wrong_input_before_running_it(fm, tmp_path, fault):
    binary = build(fm, tmp_path)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage', shrink=True)
    sent, unpack = fm.sent_input(staged)
    record = base64.urlsafe_b64encode(json.dumps(unpack).encode()).decode()
    command = [payload() if x == '{}' else x for x in fm.portable_command(sent, unpack)]
    if fault == 'sent-bytes':
        sent.write_bytes(lzma.compress(b'#!/bin/sh\necho EXECUTED-WRONG-BINARY\n'))
    elif fault == 'stripped-hash':
        record = base64.urlsafe_b64encode(json.dumps(dict(unpack, stripped_sha256='0' * 64)).encode()).decode()
    elif fault == 'not-xz':
        data = b'#!/bin/sh\necho EXECUTED-WRONG-BINARY\n'
        sent = sent.with_name('pc_functest-plain-xz-' + hashlib.sha256(data).hexdigest())
        sent.write_bytes(data)
    elif fault == 'record-on-raw':
        sent = staged
    command[-2:] = [sent.name] + ([] if fault == 'no-record' else [record])
    work = tmp_path / 'job'
    work.mkdir()
    env = worker_env(MJS_INPUTS=str(sent.parent), MML_LOCAL_SLOTS='0')
    p = subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=60, env=env)
    assert p.returncode == 2 and 'NO VERDICT' in p.stderr, p.stdout + p.stderr
    assert 'EXECUTED' not in p.stdout and 'PASS' not in p.stdout
    expected = {'sent-bytes': 'portable binary hash mismatch', 'stripped-hash': 'unpacked binary hash mismatch',
                'no-record': 'without its unpack record', 'not-xz': 'does not unpack',
                'record-on-raw': 'unpack record for an uncompressed'}[fault]
    assert expected in p.stderr


def test_raw_form_still_runs_for_send_raw_and_queued_jobs(fm, tmp_path):
    binary = build(fm, tmp_path)
    staged = fm.stage_binary(binary, REV, san=False, directory=tmp_path / 'stage')
    assert fm.sent_input(staged) == (staged, None)
    p = run_worker(fm, staged, None, tmp_path)
    assert p.returncode == 0, p.stdout + p.stderr
    assert 'sent=raw:' + staged.name.rsplit('-', 1)[1] in p.stdout


def test_shrink_failure_is_an_mjs_gap_and_sends_the_old_form(fm, tmp_path, capsys):
    script = tmp_path / 'pc_functest'
    script.write_text('#!/bin/sh\necho not an ELF\n')
    script.chmod(0o755)
    fm.build_rev.sidecar(script).write_text(json.dumps(dict(rev=REV, dirty=False, sha256=fm.build_rev.sha256_file(script))))
    staged = fm.stage_binary(script, REV, san=False, directory=tmp_path / 'stage', shrink=True)
    assert 'MJS GAP: functest binary shrink failed' in capsys.readouterr().out
    assert [p.name for p in staged.parent.iterdir()] == [staged.name]
    assert fm.sent_input(staged) == (staged, None)


def test_symbolize_leaves_text_without_a_debug_file(fm, tmp_path):
    text = '    #0 0x401234 in Alpha (/mjs/x/pc_functest-san-' + 'b' * 64 + '+0x401234)\n'
    assert fm.symbolize(text, tmp_path) == text and fm.symbolize(text, None) == text


def test_negative_control_sanitizer_trace_gets_file_line_at_home(fm, tmp_path):
    """A deliberately failing sanitized batch (a heap overflow; synthetic control, not a game function): the worker runs the
    stripped binary, so its trace has no file:line; home symbolization with the kept debug file restores it."""
    binary = build(fm, tmp_path, san=True)
    staged = fm.stage_binary(binary, REV, san=True, directory=tmp_path / 'stage', shrink=True)
    sent, unpack = fm.sent_input(staged)
    p = run_worker(fm, sent, unpack, tmp_path, san=True, env={'SHRINK_CONTROL_FAULT': '6'})
    log = p.stdout + p.stderr
    assert p.returncode == 1, log
    assert 'AddressSanitizer' in log and f'shrinkctl.c:{CONTROL_LINE}' not in log, log
    frame = '(' + str(tmp_path / 'mjs-scratch/scratch/unpacked' / staged.name) + '+0x'
    assert frame in log, log
    symbolized = fm.symbolize(log, staged.parent)
    assert f'shrinkctl.c:{CONTROL_LINE}' in symbolized, symbolized
    line = next(l for l in symbolized.splitlines() if f'shrinkctl.c:{CONTROL_LINE}' in l)
    assert 'control_overflow' in line and frame in line
    print(line)
