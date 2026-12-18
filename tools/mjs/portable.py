"""Audited MJS kinds, including the user's single-function permuter exception."""
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import tarfile
import tempfile


GTE_COMMAND = ['sh', 'tools/mjs/portable_gte.sh']
PERMUTER_COMMAND = ['python3', 'tools/mjs/portable_permuter_entry.py']
KINDS = {
    # Dynamic function/tool closure is built by portable_permuter after the
    # house linked preflight; generic run.py cannot select a function package.
    'permuter': ('tools/mjs/portable_permuter_entry.py',),
    'pc-gte-unit': (
        'include/gte.h', 'include/common.h', 'include/version.h', 'include/pc_hooks.h',
        'include/include_asm.h', 'include/memmap.h', 'include/ps1ptr.h',
        'src/pc/gte/gte.c', 'src/pc/gte/gte_state.h',
        'src/pc/gtetest/gtetest.c', 'src/pc/gtetest/replay.c',
        'src/pc/runtime/runtime.h', 'tools/mjs/gte_ram.c',
        'tools/mjs/portable_gte.sh', 'tools/mjs/portable_entry.sh',
        'tools/mjs/game/entry.sh',  # m7-farmtail1fix1: its `--workbase` rule picks a local work folder on a farm node
    ),
}
FORBIDDEN = {'disks', 'extract', 'asm', 'assets', 'expected', 'build'}
SUFFIXES = {'.bin', '.cue', '.chd', '.iso', '.img'}


def command(kind):
    if kind not in KINDS:
        raise ValueError(f'kind {kind!r} is not portable: disc-derived reads or source/tool closure not proved; '
                         'allowed: ' + ', '.join(KINDS))
    return (PERMUTER_COMMAND if kind == 'permuter' else GTE_COMMAND).copy()


def validate_archive(data, expected):
    """Reject links, hidden extra members, forbidden data, and escaping paths before staging."""
    hashes = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:') as archive:
        for member in archive:
            path = PurePosixPath(member.name)
            if (path.is_absolute() or '..' in path.parts or '\\' in member.name
                    or any(part.lower() in FORBIDDEN for part in path.parts)
                    or path.suffix.lower() in SUFFIXES):
                raise ValueError('forbidden portable bundle path: ' + member.name)
            if member.isdir():
                continue
            if not member.isfile() or member.name not in expected or member.name in hashes:
                raise ValueError('unlisted, duplicate or non-regular portable member: ' + member.name)
            hashes[member.name] = hashlib.sha256(archive.extractfile(member).read()).hexdigest()
    if hashes.keys() != set(expected):
        raise ValueError('portable bundle is missing audited source files')
    return hashes


def bundle(root, sha, kind):
    """Archive the committed closure in a private, hash-named submission folder."""
    command(kind)
    if kind == 'permuter':
        raise ValueError('permuter needs a named one-function package: use tools/permute_farm.py FUNC')
    data = subprocess.check_output(['git', 'archive', '--format=tar', sha, '--', *KINDS[kind]], cwd=root)
    hashes = validate_archive(data, KINDS[kind])
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:') as archive:
        entry = archive.extractfile('tools/mjs/portable_entry.sh').read()
    manifest = (json.dumps(dict(rev=sha, kind=kind, files=hashes, compilers=[]), sort_keys=True, indent=2) + '\n').encode()
    files = {'source.tar': data, 'entry.sh': entry, 'manifest.json': manifest}
    sums = ''.join(hashlib.sha256(content).hexdigest() + '  ' + name + '\n' for name, content in sorted(files.items())).encode()
    files['SHA256SUMS'] = sums
    if sum(map(len, files.values())) > 2 * 1024**3:
        raise ValueError('portable bundle exceeds the 2 GiB staging limit')
    digest = hashlib.sha256(sums).hexdigest()
    cache = Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'mjs-portable'
    cache.mkdir(parents=True, exist_ok=True)
    prune(cache)
    # Different jobs must not share a folder whose terminal receipt another
    # submitter could prune before the new job has copied its inputs.
    dest = Path(tempfile.mkdtemp(prefix=kind + '-' + digest + '-', dir=cache))
    for name, content in files.items():
        (dest / name).write_bytes(content)
    return dest, digest


def options(values):
    """A small scheduler-option surface: no cwd, environment, image, input or post-command escape."""
    result = []
    seen = set()
    flags = {'-d', '--detach', '--portable'}
    pairs = {'-c': 'cpu', '--cpus': 'cpu', '-m': 'memory', '--mem': 'memory',
             '-t': 'time', '--timeout': 'time', '-n': 'name', '--name': 'name',
             '--key': 'key', '--priority': 'priority'}
    i = 0
    while i < len(values):
        value = values[i]
        if value in flags:
            result.append(value)
            i += 1
            continue
        if value == '--rerun-failed':  # MJS F75, once (m7-rerunfail1; run.py refuses it without --key)
            if 'rerun' in seen:
                raise ValueError('duplicate portable scheduler option: rerun-failed')
            seen.add('rerun')
            result.append(value)
            i += 1
            continue
        if value not in pairs or i + 1 == len(values):
            raise ValueError('unsupported portable scheduler option: ' + value)
        field, arg = pairs[value], values[i + 1]
        if field in seen:
            raise ValueError('duplicate portable scheduler option: ' + field)
        seen.add(field)
        if field == 'cpu' and (not arg.isdigit() or not 1 <= int(arg) <= 16):
            raise ValueError('portable cpus must be 1..16')
        if field == 'memory':
            match = re.fullmatch(r'([1-9][0-9]*)([KMG])', arg)
            if not match or int(match[1]) * (1024 ** ('KMG'.index(match[2]) + 1)) > 6 * 1024**3:
                raise ValueError('portable memory must be at most 6G (K/M/G units)')
        if field == 'time' and not re.fullmatch(r'[1-9][0-9]*[smh]?', arg):
            raise ValueError('invalid portable timeout')
        if field == 'priority' and not re.fullmatch(r'-?[0-9]+', arg):   # MJS --priority (m7-mjsdefprio1)
            raise ValueError('invalid portable priority')
        if field in {'key', 'name'} and not re.fullmatch(r'[A-Za-z0-9_.-]+', arg):
            raise ValueError('invalid portable ' + field)
        result.extend([value, arg])
        i += 2
    if not {'cpu', 'memory', 'time', 'key'} <= seen:
        raise ValueError('portable submits require -c, -m, -t and --key')
    return result


def submitted(staged, returncode, output=''):
    """Acceptance is not staging: retain input and a receipt until a terminal result."""
    jobs = re.findall(r'^(\d{6}-\d{6}-[0-9a-f]{6})$', output, re.M)
    if len(jobs) == 1:
        staged.with_name(staged.name + '.job.json').write_text(json.dumps({'job': jobs[0]}) + '\n')
    print('mjs-submit: retained input ' + str(staged) + '; prune after its terminal result', flush=True)
    return returncode


def prune(cache):
    """Next submit sweeps confirmed terminal jobs; unknown/live inputs stay intact."""
    for receipt in cache.glob('*.job.json'):
        staged = receipt.with_name(receipt.name.removesuffix('.job.json'))
        if receipt.is_symlink() or staged.is_symlink() or not staged.is_dir():
            continue
        try:
            job = json.loads(receipt.read_text())['job']
            if not isinstance(job, str) or not re.fullmatch(r'\d{6}-\d{6}-[0-9a-f]{6}', job):
                continue
            status = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True, timeout=10))
            if (not isinstance(status, dict) or status.get('id') != job
                    or status.get('state') not in {'done', 'failed', 'cancelled', 'lost'}):
                continue
            shutil.rmtree(staged, ignore_errors=True)
            if not staged.exists():
                receipt.unlink(missing_ok=True)
        except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError):
            # A failed query cannot prove the scheduler has finished with input.
            continue
