"""Audited source-only MJS kinds. No mirrors, verdicts, submodules or game inputs."""
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import subprocess
import tarfile


GTE_COMMAND = ['sh', 'tools/mjs/portable_gte.sh']
KINDS = {
    'pc-gte-unit': (
        'include/gte.h', 'include/common.h', 'include/version.h', 'include/pc_hooks.h',
        'include/include_asm.h', 'include/memmap.h', 'include/ps1ptr.h',
        'src/pc/gte/gte.c', 'src/pc/gte/gte_state.h',
        'src/pc/gtetest/gtetest.c', 'src/pc/gtetest/replay.c',
        'src/pc/runtime/runtime.h', 'tools/mjs/gte_ram.c',
        'tools/mjs/portable_gte.sh', 'tools/mjs/portable_entry.sh',
    ),
}
FORBIDDEN = {'disks', 'extract', 'asm', 'assets', 'expected', 'build'}
SUFFIXES = {'.bin', '.cue', '.chd', '.iso', '.img'}


def command(kind):
    if kind not in KINDS:
        raise ValueError(f'kind {kind!r} is not portable: disc-derived reads or source/tool closure not proved; '
                         'allowed: ' + ', '.join(KINDS))
    return GTE_COMMAND.copy()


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
    """Archive only the committed kind's audited closure; immutable content-addressed staging."""
    command(kind)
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
    dest = cache / (kind + '-' + digest)
    dest.mkdir(parents=True, exist_ok=True)
    if dest.is_symlink() or any(p.name not in files or not p.is_file() or p.is_symlink() for p in dest.iterdir()):
        raise ValueError('unlisted or non-regular portable cache input: ' + str(dest))
    # Never silently replace input bytes already named by a previous submission.
    for name, content in files.items():
        path = dest / name
        try:
            with path.open('xb') as stream:
                stream.write(content)
        except FileExistsError:
            if path.is_symlink() or path.read_bytes() != content:
                raise ValueError('portable bundle cache differs: ' + str(path))
    return dest, digest


def options(values):
    """A small scheduler-option surface: no cwd, environment, image, input or post-command escape."""
    result = []
    seen = set()
    flags = {'-d', '--detach', '--portable'}
    pairs = {'-c': 'cpu', '--cpus': 'cpu', '-m': 'memory', '--mem': 'memory',
             '-t': 'time', '--timeout': 'time', '-n': 'name', '--name': 'name',
             '--key': 'key', '--when': 'when'}
    i = 0
    while i < len(values):
        value = values[i]
        if value in flags:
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
        if field in {'key', 'name'} and not re.fullmatch(r'[A-Za-z0-9_.-]+', arg):
            raise ValueError('invalid portable ' + field)
        if field == 'when' and arg != 'farm-open':
            raise ValueError('portable --when must be farm-open')
        result.extend([value, arg])
        i += 2
    if not {'cpu', 'memory', 'time', 'key'} <= seen:
        raise ValueError('portable submits require -c, -m, -t and --key')
    return result


def submitted(staged, returncode):
    """MJS copied inputs before returning 0; retain failed submissions for diagnosis."""
    if returncode == 0:
        import shutil
        shutil.rmtree(staged, ignore_errors=True)
    return returncode
