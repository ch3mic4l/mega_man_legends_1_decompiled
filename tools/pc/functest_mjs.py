#!/usr/bin/env python3
"""Binary-only portable function batches; builds and large retries stay on house hosts."""
import argparse
import base64
import hashlib
import inspect
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess
import sys
import tempfile
import zlib

import build_rev

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite
from run import image_tag

BIN_RE = re.compile(r'^pc_functest-(plain|san)-([0-9a-f]{64})$')
RUNS = Path('/mjs/runs/mml-functest')
# These are Python source in the COMMAND, never extra staged inputs. The worker
# uses the existing strict runner, including child cleanup and timeout reruns.
MODULES = [('mml_temp', 'tools/mml_temp.py'), ('jobs', 'tools/pc/jobs.py'),
           ('localslot', 'tools/localslot.py'), ('functest_select', 'tools/pc/functest_select.py'),
           ('functest_par', 'tools/pc/functest_par.py')]


def binary_digest(binary, rev):
    """Trust only a clean, hash-bound sidecar for this exact committed revision."""
    try:
        binary = Path(binary)
        if binary.is_symlink() or not binary.is_file() or binary.stat().st_size > 2 * 1024**3:
            return None
        rec = json.loads(build_rev.sidecar(binary).read_text())
        digest = build_rev.sha256_file(binary)
        if (isinstance(rec, dict) and rec.get('rev') == rev and rec.get('dirty') is False
                and rec.get('sha256') == digest):
            return digest
    except (OSError, ValueError):
        pass
    return None


def stage_binary(binary, rev, *, san, directory=None):
    digest = binary_digest(binary, rev)
    if digest is None:
        raise ValueError('binary lacks clean revision/hash provenance')
    if directory is None:
        root = Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp/portable2'))
        root.mkdir(parents=True, exist_ok=True)
        directory = Path(tempfile.mkdtemp(prefix='binary-', dir=root))
    else:
        directory = Path(directory)
        directory.mkdir()
    staged = directory / ('pc_functest-' + ('san' if san else 'plain') + '-' + digest)
    shutil.copyfile(binary, staged)
    staged.chmod(0o755)
    if build_rev.sha256_file(staged) != digest:
        shutil.rmtree(directory)
        raise ValueError('binary changed while staging')
    return staged


def portable_worker(payload, filename):
    # Self-contained function: portable_command embeds it after the runner's
    # source modules. No repository, image tools or shared paths are consulted.
    import base64
    import hashlib
    import json
    import os
    from pathlib import Path
    import platform
    import re
    import sys
    import functest_par as fp
    try:
        match = re.fullmatch(r'pc_functest-(plain|san)-([0-9a-f]{64})', filename)
        binary = Path(filename)
        if not match or match[1] != 'plain' or binary.is_symlink() or not binary.is_file():
            raise ValueError('invalid portable binary name')
        if hashlib.sha256(binary.read_bytes()).hexdigest() != match[2]:
            raise ValueError('portable binary hash mismatch')
        spec = json.loads(base64.urlsafe_b64decode(payload))
        names = spec['names']
        if (not names or any(not re.fullmatch(r'[A-Za-z0-9_]{1,80}', n) for n in names)
                or len(names) != len(set(names)) or spec['san']):
            raise ValueError('invalid portable batch names/mode')
        jobs = int(os.environ.get('MJS_CPUS', '1'))
        mem_gb = float(spec['mem_gb'])
        if not 1 <= jobs <= 16 or not (0 <= mem_gb <= 5) or (mem_gb and jobs * mem_gb > 5):
            raise ValueError('portable concurrency exceeds memory budget')
        binary.chmod(0o755)
        print(f'functest-portable: python={platform.python_version()} libc={platform.libc_ver()} '
              f'node={os.environ.get("MJS_NODE", "?")} sha256={match[2]}', flush=True)
        mem = int(mem_gb * (1 << 30))
        with fp.Supervisor() as sup:
            available, why = fp.discover(sup, binary.resolve(), 60, mem)
            if available is None or not set(names) <= set(available):
                raise ValueError('batch differs from staged binary: ' + str(why))
            code, line = fp.run(sup, names, binary.resolve(), jobs, spec['timeout'], mem,
                                spec['verbose'], fp.BUILD_DIR / 'functest-times.json', caps=spec['caps'])
        print(line or 'pc-functest: interrupted', flush=True)
        print('mjs-ft-batch: ' + json.dumps(dict(names=names, code=code, summary=line,
              node=os.environ.get('MJS_NODE', '?'), cpus=jobs)), flush=True)
        return code
    except (OSError, ValueError, KeyError, TypeError) as error:
        print('functest-portable: NO VERDICT: ' + str(error), file=sys.stderr)
        return 2


def portable_command(staged):
    if not BIN_RE.fullmatch(staged.name):
        raise ValueError('invalid staged binary name')
    sources = [(name, path, (ROOT / path).read_text()) for name, path in MODULES]
    packed = base64.b64encode(zlib.compress(json.dumps(sources).encode())).decode()
    bootstrap = '''import base64,json,os,sys,types,zlib
if sys.version_info < (3,10):
    sys.exit('MJS GAP: portable functest needs Python >= 3.10')
os.environ['MML_TMPDIR'] = os.path.join(os.getcwd(), 'scratch')
os.environ['MML_LOCAL_SLOTS'] = '0'
for name,path,source in json.loads(zlib.decompress(base64.b64decode(PACKED))):
    module = types.ModuleType(name)
    module.__file__ = os.path.join(os.getcwd(), path)
    sys.modules[name] = module
    exec(compile(source, module.__file__, 'exec'), module.__dict__)
'''.replace('PACKED', repr(packed))
    command = bootstrap + inspect.getsource(portable_worker) + '\nsys.exit(portable_worker(sys.argv[1], sys.argv[2]))\n'
    return ['python3', '-c', command, '{}', staged.name]


def submit_portable(rev, staged, items, *, cpus, timeout, key):
    if not 1 <= cpus <= 16 or not items or not key or timeout < 1:
        raise ValueError('invalid portable batch resources/key')
    args = ['mjs', 'map', '--image', image_tag(), '--portable', '-d', '-c', str(cpus), '-m', '6G',
            '-t', str(timeout), '--key', key, '-n', 'mml-functest', '--input', str(staged), '--',
            *portable_command(staged), ':::', *items]
    p = subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    for line in p.stdout.splitlines():
        print(line.split()[0] if re.match(r'^' + suite.JOB + r'\s', line) else line, flush=True)
    groups = re.findall(r'^(' + suite.GROUP + r')$', p.stdout, re.M)
    if p.returncode or len(groups) != 1:
        raise ValueError('portable submission unconfirmed; retain key ' + key)
    return groups[0]


def house_payloads(staged, items, *, rev):
    """House-only retries/sanitizers read this private copy, without rebuilding."""
    run = suite.shared_run(RUNS / ('binary-' + secrets.token_hex(12)))
    binary = run / staged.name
    shutil.copyfile(staged, binary)
    binary.chmod(0o755)
    digest = BIN_RE.fullmatch(staged.name)[2]
    if build_rev.sha256_file(binary) != digest:
        raise ValueError('house binary copy hash mismatch')
    result = []
    for item in items:
        spec = json.loads(base64.urlsafe_b64decode(item))
        spec.update(binary=str(binary), sha256=digest, rev=rev)
        result.append(base64.urlsafe_b64encode(json.dumps(spec).encode()).decode())
    return result


def build_binary(rev, *, san, timeout):
    """Exactly one disc-reading MJS build. A failed build has no local fallback."""
    run = suite.shared_run(RUNS / ('build-' + secrets.token_hex(12)))
    key = f'mml-ft-build-{rev}-{run.name}'
    args = [sys.executable, str(ROOT / 'tools/mjs/run.py'), rev, '-d', '-c', '8', '-m', '12G',
            '-t', str(max(1, int(timeout))), '--key', key, '-n', 'mml-functest-build', '--',
            '.venv/bin/python', 'tools/pc/functest_mjs.py', '--build', str(run), '--rev', rev]
    if san:
        args.append('--san')
    p = subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    print(p.stdout, end='', flush=True)
    ids = re.findall(r'^(' + suite.JOB + r')$', p.stdout, re.M)
    if p.returncode or len(ids) != 1:
        raise ValueError('binary build submission unconfirmed; retain key ' + key)
    job = ids[0]
    subprocess.run(['mjs', 'wait', job, '--timeout', str(max(1, int(timeout)))], timeout=timeout+30, check=False)
    status = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True, timeout=60))
    print(subprocess.check_output(['mjs', 'logs', job], text=True, timeout=60)[-12000:], flush=True)
    binary = run / 'pc_functest'
    if status.get('state') != 'done' or status.get('exit') != 0 or binary_digest(binary, rev) is None:
        raise ValueError('binary build failed or lacks strict provenance: ' + job)
    print(f'functest-build: PASS (MJS {job}; rev {rev}; binary {binary})', flush=True)
    return binary


def ensure_binary(binary, rev, *, san, timeout):
    if binary_digest(binary, rev) is not None:
        print(f'functest-build: reuse clean caller binary at {rev}', flush=True)
        return binary
    return build_binary(rev, san=san, timeout=timeout)


def prepare_checkout():
    """Ignore only the entry's verified tool links in this private MJS clone.

    Directory-only .gitignore patterns do not match symlinks. Keep the normal
    clean-tree and build_rev checks intact, including unrelated untracked files.
    """
    if not os.environ.get('MJS_NODE'):
        return
    for name, target in {'.venv':'/opt/venv', 'bin':'/mjs/data/mml/bin',
                         'disks':'/mjs/data/mml/disks'}.items():
        path = ROOT / name
        if not path.is_symlink() or os.readlink(path) != target:
            raise ValueError('unexpected prepared MJS link: ' + name)
    exclude = Path(subprocess.check_output(['git', 'rev-parse', '--git-path', 'info/exclude'],
                                          cwd=ROOT, text=True).strip())
    if not exclude.is_absolute():
        exclude = ROOT / exclude
    with exclude.open('a') as stream:
        stream.write('\n# Verified links installed by tools/mjs/entry.sh\n/.venv\n/bin\n/disks\n')


def build_worker(run, rev, san):
    run = Path(run)
    if run.parent != RUNS or not re.fullmatch(r'build-[0-9a-f]{24}', run.name):
        raise ValueError('invalid binary output namespace')
    prepare_checkout()
    if suite.committed(ROOT) != rev:
        raise ValueError('binary build revision differs')
    subprocess.run(['bash', 'tools/maspsx-patch.sh', 'status'], check=True)
    subprocess.run(['nice', 'make', 'all'], check=True)
    subprocess.run(['.venv/bin/python', 'tools/pc/configure_pc.py', *(['--sanitize'] if san else [])], check=True)
    build = ROOT / ('build/pc-san' if san else 'build/pc')
    binary = build / 'pc_functest'
    subprocess.run(['nice', 'ninja', '-f', str(build / 'build.ninja'), '-j', os.environ.get('MJS_CPUS', '8'), str(binary.relative_to(ROOT))], check=True)
    subprocess.run(['bash', 'tools/maspsx-patch.sh', 'status'], check=True)
    if binary_digest(binary, rev) is None:
        raise ValueError('built binary lacks clean revision/hash provenance')
    subprocess.run(['ldd', str(binary)], check=True)
    for source in (binary, build_rev.sidecar(binary)):
        shutil.copyfile(source, run / source.name)
        (run / source.name).chmod(0o755 if source == binary else 0o644)
    return 0


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', required=True)
    ap.add_argument('--rev', required=True)
    ap.add_argument('--san', action='store_true')
    a = ap.parse_args()
    sys.exit(build_worker(a.build, a.rev, a.san))
