#!/usr/bin/env python3
"""Binary-only portable function batches; their builds take --code-portable first (farm-capable), then --game-data,
then --code-only (disc-free image job on the snapshot) when a snapshot resolves, with a --home-only fallback; large
retries stay on house hosts."""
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
import socket
import subprocess
import sys
import tempfile
import zlib

import build_rev

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
sys.path.append(str(ROOT / 'tools'))
import filenames
import suite
import tip_policy
import codesnap
import mjs_priority
import run as mjs_run
import host as mjs_host
import submit as mjs_submit
import functest_par as fp

BIN_RE = re.compile(r'^pc_functest-(plain|san)-([0-9a-f]{64})$')
# m7-shrinkbin1: what a portable batch is SENT: the binary without its debug sections, xz-compressed, content-named by the
# sha256 of the sent bytes (MJS caches a `<prefix>-<sha256>` file once per name: README "Input files"). The unstripped
# binary and its debug file stay in the home staging folder; the unpack record goes on the command line.
SENT_RE = re.compile(r'^pc_functest-(plain|san)-xz-([0-9a-f]{64})$')
# a stack frame in the stripped binary as a sanitizer prints it without line info: `(MODULE+0xOFFSET)`
FRAME_RE = re.compile(r'\((?P<module>[^()\s]*?(?P<name>pc_functest-(?:plain|san)-[0-9a-f]{64}))\+0x(?P<off>[0-9a-f]+)\)')
# the local binutils the shrink and the home symbolization run (objcopy, readelf, addr2line): bound once so a test that
# stands in for `mjs map` by patching subprocess.run never receives them as submissions (m7-shrinkbin1 r2)
run_tool = subprocess.run
RUNS = Path('/mjs/runs/mml-functest')
# A --code-portable build job writes into its own folder; MJS copies that folder back to JOBS/<id>/work/ (the skill's
# `--portable`: "what it writes there comes back to /mjs/jobs/<id>/work/").
JOBS = Path('/mjs/jobs')
PORTABLE_OUT = 'functest-build'
OUTPUTS = ('pc_functest', 'pc_functest.rev', 'pc_functest.names.json')
ROUTE_KEYS = {'--code-portable': 'portable', '--game-data': 'game', '--code-only': 'codeonly', '--home-only': 'home'}
TERMINAL = {'done', 'failed', 'cancelled', 'lost'}
# These are Python source in the COMMAND, never extra staged inputs. The worker
# uses the existing strict runner, including child cleanup and timeout reruns.
MODULES = [('mml_temp', 'tools/mml_temp.py'), ('jobs', 'tools/pc/jobs.py'),
           ('localslot', 'tools/localslot.py'), ('functest_select', 'tools/pc/functest_select.py'),
           ('functest_par', 'tools/pc/functest_par.py')]


def staging_root():
    mjs_host.require_caller('tools/pc/functest_farm.py')
    return Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'functest-portable'


def receipt_path(directory):
    return directory.with_name(directory.name + '.job.json')


def retain(directory, **record):
    """A key-only receipt is deliberately retained if acceptance is uncertain."""
    receipt_path(directory).write_text(json.dumps(dict(host=socket.gethostname(), pid=os.getpid(), **record)) + '\n')


def active_owner(record):
    """Only the submitting host sweeps, and never while its caller can retry."""
    if record.get('host') != socket.gethostname():
        return True
    pid = record.get('pid')
    if not isinstance(pid, int) or pid <= 0:
        return True
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except (OSError, OverflowError):
        return True
    return True


def remove_copy(directory):
    """The submitting host owns these private copies, including shared runs."""
    try:
        if directory.exists():
            shutil.rmtree(directory)
        receipt_path(directory).unlink(missing_ok=True)
    except OSError as error:
        print(f'functest_mjs: copy retained for submitting host cleanup: {directory}: {error}', flush=True)


def terminal_group(result):
    return (isinstance(result, dict) and result.get('finished') is True
            and isinstance(result.get('jobs'), list) and bool(result['jobs'])
            and all(isinstance(job, dict) and job.get('state') in TERMINAL for job in result['jobs']))


def prune(root):
    """Keep queued, running, unknown and unconfirmed inputs; sweep terminal copies."""
    for receipt in root.glob('*.job.json'):
        directory = receipt.with_name(receipt.name.removesuffix('.job.json'))
        if (receipt.is_symlink() or directory.is_symlink() or not directory.is_dir()
                or not re.fullmatch(r'(?:binary|build)-[A-Za-z0-9_-]+', directory.name)):
            continue
        try:
            record = json.loads(receipt.read_text())
            if active_owner(record):
                continue
            group, job = record.get('group'), record.get('job')
            if isinstance(group, str) and re.fullmatch(suite.GROUP, group):
                result = suite.group_result(group)
                finished = result.get('group') == group and terminal_group(result)
            elif isinstance(job, str) and re.fullmatch(suite.JOB, job):
                result = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True, timeout=10))
                finished = result.get('id') == job and result.get('state') in TERMINAL
            else:
                continue
            if finished:
                remove_copy(directory)
        except (OSError, ValueError, KeyError, TypeError, AttributeError, subprocess.SubprocessError):
            # An unreadable scheduler result cannot authorize deleting an input.
            continue


def house_directories(items):
    directories = set()
    for item in items:
        spec = json.loads(base64.urlsafe_b64decode(item))
        if 'binary' in spec:
            binary = Path(spec['binary'])
            if (binary.parent.parent != RUNS or not BIN_RE.fullmatch(binary.name)
                    or not re.fullmatch(r'binary-[0-9a-f]{24}', binary.parent.name)):
                raise ValueError('invalid house binary namespace')
            directories.add(binary.parent)
    return directories


def submitting(staged, items, *, key, group=None):
    for directory in {staged.parent, *house_directories(items)}:
        retain(directory, key=key, group=group)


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


def inventory_path(binary):
    return Path(binary).with_name(Path(binary).name + '.names.json')


def prepared_names(binary, rev, *, san=False):
    """Read the MJS preparation's inventory without executing a host binary."""
    path = inventory_path(binary)
    digest = binary_digest(binary, rev)
    if digest is None or path.is_symlink() or not path.is_file() or path.stat().st_size > 4 * 1024**2:
        raise ValueError('binary lacks prepared function inventory')
    record = json.loads(path.read_text())
    names = record.get('names') if isinstance(record, dict) else None
    if (not isinstance(record, dict) or record.get('version') != 1 or record.get('rev') != rev or record.get('sha256') != digest
            or record.get('san') is not san or not isinstance(names, list) or not names
            or len(names) > 20000 or any(not isinstance(n, str) or not re.fullmatch(r'[A-Za-z0-9_]{1,80}', n) for n in names)
            or len(names) != len(set(names))):
        raise ValueError('prepared function inventory differs from binary/revision/mode')
    return names


def shrink_record_path(staged):
    return staged.with_name(staged.name + '.shrink.json')


def debug_path(staged):
    return staged.with_name(staged.name + '.debug')


def elf_build_id(path):
    p = run_tool(['readelf', '-n', str(path)], capture_output=True, text=True, timeout=60)
    found = re.search(r'Build ID: ([0-9a-f]+)', p.stdout)
    return found[1] if p.returncode == 0 and found else None


def shrink_staged(staged):
    """m7-shrinkbin1: split STAGED (`pc_functest-KIND-SHA`, the verified unstripped copy) into a home-only debug file
    (`objcopy --only-keep-debug`, `STAGED.debug`) and the input that is sent: the binary without debug sections (with a
    gnu-debuglink to that file; the build id stays), xz-compressed with the stdlib (`lzma`, preset 9; the workers' Python 3.12
    and the image have no `compression.zstd`), named `pc_functest-KIND-xz-<sha256 of the sent bytes>`. A small sidecar
    (`STAGED.shrink.json`) records the original binary's sha256, its build id, the stripped binary's sha256 (checked by the
    worker after it unpacks) and the sizes. Deterministic: the same binary gives the same sent name. Returns the record."""
    import lzma
    import time
    match = BIN_RE.fullmatch(staged.name)
    if not match:
        raise ValueError('invalid staged binary name')
    started = time.process_time() + sum(os.times()[2:4])
    debug, stripped = debug_path(staged), staged.with_name(staged.name + '.stripped')
    try:
        for args in (['objcopy', '--only-keep-debug', str(staged), str(debug)],
                     ['objcopy', '--strip-debug', '--add-gnu-debuglink=' + str(debug), str(staged), str(stripped)]):
            p = run_tool(args, capture_output=True, text=True, timeout=600)
            if p.returncode:
                raise ValueError(f'{args[0]} {args[1]} failed: {p.stderr.strip()[-300:]}')
        data = stripped.read_bytes()
    finally:
        stripped.unlink(missing_ok=True)
    packed = lzma.compress(data, format=lzma.FORMAT_XZ, check=lzma.CHECK_CRC64, preset=9)
    sent_sha = hashlib.sha256(packed).hexdigest()
    sent = staged.with_name(f'pc_functest-{match[1]}-xz-{sent_sha}')
    sent.write_bytes(packed)
    sent.chmod(0o644)
    if lzma.decompress(sent.read_bytes()) != data:
        raise ValueError('compressed binary does not unpack to the stripped binary')
    record = dict(version=1, codec='xz', binary=staged.name, binary_sha256=match[2], build_id=elf_build_id(staged),
                  binary_bytes=staged.stat().st_size, stripped_sha256=hashlib.sha256(data).hexdigest(),
                  stripped_bytes=len(data), sent=sent.name, sent_sha256=sent_sha, sent_bytes=len(packed),
                  debug=debug.name, debug_bytes=debug.stat().st_size)
    shrink_record_path(staged).write_text(json.dumps(record, sort_keys=True) + '\n')
    cpu = time.process_time() + sum(os.times()[2:4]) - started
    mib = lambda n: f'{n / 2**20:.1f} MiB'
    print(f"functest_mjs: shrink {match[1]} binary {mib(record['binary_bytes'])} -> stripped {mib(len(data))} -> xz "
          f"{mib(len(packed))} sent as {sent.name} (build id {record['build_id']}; debug {mib(record['debug_bytes'])} kept "
          f"home; {cpu:.1f} s host CPU)", flush=True)
    return record


def sent_input(staged):
    """(path to send, unpack record or None): the shrunk input when stage_binary made one, else STAGED itself (the old,
    uncompressed form: `--send-raw`, or a shrink that failed with its MJS GAP line)."""
    path = shrink_record_path(staged)
    if not path.is_file():
        return staged, None
    record = json.loads(path.read_text())
    sent = staged.with_name(str(record.get('sent')))
    match = SENT_RE.fullmatch(sent.name)
    if (not match or record.get('binary_sha256') != BIN_RE.fullmatch(staged.name)[2] or record.get('codec') != 'xz'
            or match[2] != record.get('sent_sha256') or build_rev.sha256_file(sent) != match[2]):
        raise ValueError('shrunk binary differs from its record: ' + sent.name)
    return sent, {k: record[k] for k in ('codec', 'binary_sha256', 'stripped_sha256', 'build_id')}


def symbolize(text, directory):
    """Home symbolization of a failing batch's log (m7-shrinkbin1): a frame of the stripped binary printed as
    `(…/pc_functest-KIND-SHA+0xOFF)` gets `file:line` from the debug file kept in the staging DIRECTORY (addr2line; inlined
    callers named after it). Frames already carrying file:line, other modules and a missing debug file stay as they are."""
    if not text or directory is None:
        return text
    wanted = {}
    for m in FRAME_RE.finditer(text):
        debug = Path(directory) / (m['name'] + '.debug')
        if debug.is_file() and not debug.is_symlink():
            wanted.setdefault(m['name'], (debug, set()))[1].add(int(m['off'], 16))
    places = {}
    for name, (debug, offsets) in wanted.items():
        offsets = sorted(offsets)
        try:
            p = run_tool(['addr2line', '-e', str(debug), '-f', '-i', '-a', *(hex(o) for o in offsets)],
                               capture_output=True, text=True, timeout=120, check=True)
        except (OSError, subprocess.SubprocessError) as error:
            print(f'functest_mjs: symbolize: addr2line failed on {debug.name}: {error}', flush=True)
            continue
        chain, address = {}, None
        for line in p.stdout.splitlines():
            if re.fullmatch(r'0x[0-9a-f]+', line):
                address = int(line, 16)
                chain[address] = []
            elif address is not None:
                chain[address].append(line)
        for address, lines in chain.items():
            pairs = [(lines[i], lines[i + 1]) for i in range(0, len(lines) - 1, 2) if not lines[i + 1].startswith('??')]
            if pairs:
                place = pairs[0][1].split(' (discriminator')[0]
                place += ''.join(f' inlined into {f} at {loc.split(" (discriminator")[0]}' for f, loc in pairs[1:])
                places[(name, address)] = place
    if not places:
        return text
    return FRAME_RE.sub(lambda m: (places[(m['name'], int(m['off'], 16))] + ' ' + m[0]
                                   if (m['name'], int(m['off'], 16)) in places else m[0]), text)


def stage_binary(binary, rev, *, san, directory=None, shrink=False):
    """Copy the verified binary into a fresh staging folder (`pc_functest-KIND-SHA`). SHRINK (functest_farm.py's default):
    also make the stripped, compressed input and the home debug file (shrink_staged); a shrink that fails prints an MJS GAP
    line and the uncompressed binary is sent as before."""
    mjs_host.require_caller('tools/pc/functest_farm.py')
    digest = binary_digest(binary, rev)
    if digest is None:
        raise ValueError('binary lacks clean revision/hash provenance')
    if directory is None:
        root = staging_root()
        root.mkdir(parents=True, exist_ok=True)
        prune(root)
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
    # Build results are host-owned flat directories. Unlinking their worker-uid
    # files requires directory ownership, not ownership of each copied file.
    source = Path(binary).parent
    if source.parent == RUNS and re.fullmatch(r'build-[0-9a-f]{24}', source.name):
        remove_copy(source)
    if shrink:
        try:
            shrink_staged(staged)
        except (OSError, ValueError, subprocess.SubprocessError) as error:
            for leftover in staged.parent.iterdir():
                if leftover != staged:
                    leftover.unlink()
            print(f'MJS GAP: functest binary shrink failed ({error}); sending the unstripped binary', flush=True)
    return staged


def portable_worker(payload, filename, unpack=None):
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
        # pc_functest-KIND-SHA (the unstripped binary: old form, --send-raw) or pc_functest-KIND-xz-SHA (m7-shrinkbin1: stripped,
        # xz; SHA is that of the sent bytes, UNPACK names the stripped binary's sha256)
        match = re.fullmatch(r'pc_functest-(plain|san)-(xz-)?([0-9a-f]{64})', filename)
        # Image jobs receive inputs outside their cwd; native portable jobs
        # keep the historical cwd fallback.
        binary = Path(os.environ.get('MJS_INPUTS', '.')) / filename
        if not match or binary.is_symlink() or not binary.is_file():
            raise ValueError('invalid portable binary name')
        sent = binary.read_bytes()
        if hashlib.sha256(sent).hexdigest() != match[3]:
            raise ValueError('portable binary hash mismatch')
        built, build_id = match[3], None
        if match[2]:
            if unpack is None:
                raise ValueError('compressed portable binary without its unpack record')
            record = json.loads(base64.urlsafe_b64decode(unpack))
            if (not isinstance(record, dict) or record.get('codec') != 'xz'
                    or not all(re.fullmatch(r'[0-9a-f]{64}', str(record.get(k)))
                               for k in ('binary_sha256', 'stripped_sha256'))):
                raise ValueError('invalid unpack record')
            try:
                import lzma
            except ImportError:
                raise ValueError('MJS GAP: this worker Python has no lzma module to unpack the xz binary') from None
            try:
                data = lzma.decompress(sent, format=lzma.FORMAT_XZ)
            except lzma.LZMAError as error:
                raise ValueError('portable binary does not unpack: ' + str(error)) from None
            if hashlib.sha256(data).hexdigest() != record['stripped_sha256']:
                raise ValueError('unpacked binary hash mismatch')
            built, build_id = record['binary_sha256'], record.get('build_id')
            # MJS's scratch folder (never copied back; the bootstrap's MML_TMPDIR), else the job folder
            folder = Path(os.environ.get('MML_TMPDIR') or '.') / 'unpacked'
            folder.mkdir(parents=True, exist_ok=True)
            binary = folder / f'pc_functest-{match[1]}-{built}'
            binary.write_bytes(data)
            del sent, data
        elif unpack is not None:
            raise ValueError('unpack record for an uncompressed portable binary')
        spec = json.loads(base64.urlsafe_b64decode(payload))
        names = spec['names']
        if (not names or any(not re.fullmatch(r'[A-Za-z0-9_]{1,80}', n) for n in names)
                or len(names) != len(set(names)) or type(spec['san']) is not bool
                or spec['san'] != (match[1] == 'san')):
            raise ValueError('invalid portable batch names/mode')
        fail_on = None
        if spec['san']:
            os.environ['ASAN_OPTIONS'] = spec['asan_options']
            os.environ['UBSAN_OPTIONS'] = spec['ubsan_options']
            fail_on = re.compile(r'AddressSanitizer|LeakSanitizer|runtime error:|UndefinedBehaviorSanitizer')
        jobs = int(os.environ.get('MJS_CPUS', '1'))
        mem_gb = float(spec['mem_gb'])
        if not 1 <= jobs <= 16 or not (0 <= mem_gb <= 5) or (mem_gb and jobs * mem_gb > 5):
            raise ValueError('portable concurrency exceeds memory budget')
        binary.chmod(0o755)
        print(f'functest-portable: python={platform.python_version()} libc={platform.libc_ver()} '
              f'node={os.environ.get("MJS_NODE", "?")} sha256={built} build_id={build_id} '
              f'sent={"xz" if match[2] else "raw"}:{match[3]}', flush=True)
        # ASan reserves terabytes of virtual address space; never RLIMIT_AS it.
        mem = 0 if spec['san'] else int(mem_gb * (1 << 30))
        with fp.Supervisor() as sup:
            available, why = fp.discover(sup, binary.resolve(), 60, mem)
            if available is None or not set(names) <= set(available):
                raise ValueError('batch differs from staged binary: ' + str(why))
            code, line = fp.run(sup, names, binary.resolve(), jobs, spec['timeout'], mem,
                                spec['verbose'], fp.BUILD_DIR / 'functest-times.json', caps=spec['caps'],
                                fail_on=fail_on)
        print(line or 'pc-functest: interrupted', flush=True)
        print('mjs-ft-batch: ' + json.dumps(dict(names=names, code=code, summary=line,
              node=os.environ.get('MJS_NODE', '?'), cpus=jobs, sha256=built, build_id=build_id)), flush=True)
        return code
    except (OSError, ValueError, KeyError, TypeError) as error:
        print('functest-portable: NO VERDICT: ' + str(error), file=sys.stderr)
        return 2


def portable_command(staged, unpack=None):
    """The batch command for the sent input STAGED; UNPACK (sent_input's record) for a shrunk one, base64 on the command
    line (no `{}` for mjs map to substitute)."""
    if not (SENT_RE if unpack is not None else BIN_RE).fullmatch(staged.name):
        raise ValueError('invalid staged binary name')
    sources = [(name, path, (ROOT / path).read_text()) for name, path in MODULES]
    packed = base64.b64encode(zlib.compress(json.dumps(sources).encode())).decode()
    bootstrap = '''import base64,json,os,sys,types,zlib
if sys.version_info < (3,10):
    sys.exit('MJS GAP: portable functest needs Python >= 3.10')
# m7-scratchwork1: temporary files and the times file go to MJS's scratch folder (never copied back) when it is an
# absolute directory outside the job folder; else (older MJS, a local run) the job folder, with one note
job = os.path.realpath(os.getcwd())
base = os.environ.get('MJS_SCRATCH', '')
if base and os.path.isabs(base) and os.path.isdir(base):
    base = os.path.realpath(base)
    if base == job or base.startswith(job + os.sep):
        base = ''
else:
    base = ''
if not base:
    print('functest-portable: no usable MJS_SCRATCH (older MJS or a local run): work files in the job folder', file=sys.stderr)
    base = job
os.environ['MML_TMPDIR'] = os.path.join(base, 'scratch')
os.environ['MML_LOCAL_SLOTS'] = '0'
for name,path,source in json.loads(zlib.decompress(base64.b64decode(PACKED))):
    module = types.ModuleType(name)
    module.__file__ = os.path.join(base, path)
    sys.modules[name] = module
    exec(compile(source, module.__file__, 'exec'), module.__dict__)
'''.replace('PACKED', repr(packed))
    command = bootstrap + inspect.getsource(portable_worker) + '\nsys.exit(portable_worker(*sys.argv[1:4]))\n'
    extra = [] if unpack is None else [base64.urlsafe_b64encode(json.dumps(unpack, sort_keys=True).encode()).decode()]
    return ['python3', '-c', command, '{}', staged.name, *extra]


def rerun_option(rerun_failed, key):
    """MJS F75's `--rerun-failed` for a keyed submit (m7-rerunfail1fix1): with KEY, a group or job whose key's newest submit
    ended failed, cancelled or lost is queued afresh under the same key; a done, queued or running one's id comes back as
    before. Refused without a key, as tools/mjs/run.py refuses it. functest_farm.py keys every run afresh and never sets it;
    the option is for a caller that resubmits under a key it kept."""
    if not rerun_failed:
        return []
    if not key:
        raise ValueError('--rerun-failed needs --key: it reruns the failed, cancelled or lost newest job under that key '
                         '(MJS F75)')
    return ['--rerun-failed']


def submit_portable(rev, staged, items, *, cpus, timeout, key, rerun_failed=False, priority=None):
    mjs_host.require_caller('tools/pc/functest_farm.py')
    rerun = rerun_option(rerun_failed, key)
    if not 1 <= cpus <= 16 or not items or not key or timeout < 1:
        raise ValueError('invalid portable batch resources/key')
    image = []
    if staged.name.startswith('pc_functest-san-'):
        # Use the build's compiler/runtime image, not the worker's native ABI.
        for path in ('tools/mjs/Containerfile', 'requirements.txt', 'tools/mjs/entry.sh'):
            if subprocess.check_output(['git', 'show', f'{rev}:{path}'], cwd=ROOT) != (ROOT / path).read_bytes():
                raise ValueError('sanitizer image inputs differ at revision: ' + path)
        image = ['--image', mjs_run.image_tag()]
    route = image if image else ['--portable']
    sent, unpack = sent_input(staged)    # only the shrunk input leaves home when there is one (m7-shrinkbin1)
    args = ['mjs', 'map', *route, *tip_policy.priority_args(priority), '-d', '-c', str(cpus), '-m', '6G',
            '-t', str(timeout), '--key', key, *rerun, '-n', 'mml-functest', '--input', str(sent), '--',
            *portable_command(sent, unpack), ':::', *items]
    filenames.check_inputs(args)
    args = mjs_priority.with_default(args)      # a direct `mjs map`: MML's default priority unless set (m7-mjsdefprio1)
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
    try:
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
    except (OSError, ValueError, KeyError, TypeError):
        remove_copy(run)  # No submission can yet be using this copy.
        raise


def wait_build(job, timeout):
    """MJS's start time anchors the run budget.

    MJS also enforces -t on the worker. Bounded wait calls let the caller
    notice that budget without treating a queued job as a failed build.
    Any abandoned wait cancels its own job before returning NO VERDICT.
    """
    budget = timeout if isinstance(timeout, tip_policy.Budget) else tip_policy.Budget(timeout)
    def fetch(job):
        return json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True, timeout=60))
    try:
        return budget.wait(job, fetch, initial=True)
    except (Exception, KeyboardInterrupt) as error:
        try:
            subprocess.run(['mjs', 'cancel', '--wait', '--timeout', '60', job],
                           timeout=90, check=True)
        except (OSError, subprocess.SubprocessError) as cancel_error:
            raise ValueError(f'binary build wait abandoned: {job}; cancellation unconfirmed: '
                             f'{cancel_error}; original error: {error}') from error
        raise ValueError(f'binary build wait abandoned: {job}; cancelled: {error}') from error


class BuildGap(ValueError):
    """One build route could not deliver a verified binary; the next route of build_routes() is tried."""


def build_routes(rev, *, san):
    """The build's routes in order. Default (m7-dualpath1, user 2026-12-13): the plain --game-data job first, which MJS may
    place on the farm (the job finds the disc and tools on home or farm paths: docs/mjs.md "Data paths"), then a home retry.
    The code-prep route stays an explicit option: MML_CODE_PREP=1 in the caller's environment puts --code-portable first
    when a verified revision or split snapshot resolves: --code-portable, --game-data, --code-only, --home-only; when none
    resolves or lookup fails, --game-data, --home-only (one MJS GAP line)."""
    kind = 'sanitizer' if san else 'plain'
    if os.environ.get('MML_CODE_PREP') != '1':
        print(f'functest-build: {kind} build --game-data for {rev[:12]} (plain route; fallback --home-only)', flush=True)
        return ['--game-data', '--home-only']
    try:
        found = codesnap.code_only_available(rev, ROOT)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        why = f'code-only snapshot lookup failed for {rev[:12]} ({type(error).__name__}: {error})'
    else:
        if found:
            print(f'functest-build: {kind} build --code-portable on the code-only snapshot (MML_CODE_PREP=1; '
                  'fallback --game-data, --code-only, then --home-only)', flush=True)
            return ['--code-portable', '--game-data', '--code-only', '--home-only']
        why = f'no code-only snapshot (revision or split) for {rev[:12]}'
    print(f'MJS GAP: functest {kind} build --game-data: {why}', flush=True)
    return ['--game-data', '--home-only']


def clear_outputs(run):
    for name in OUTPUTS:
        path = run / name
        if path.is_symlink() or path.exists():
            path.unlink()


def collect_portable(job, run):
    """Copy the portable build job's three outputs from its copied-back folder (JOBS/<job>/work/functest-build/) into RUN, the
    run folder ensure_binary and functest_farm.py read. A missing, symlinked or oversized file is a BuildGap; nothing is used
    before the caller's provenance and inventory checks."""
    work = JOBS / job / 'work'
    out = work / PORTABLE_OUT
    for path in (JOBS / job, work, out):
        if path.is_symlink() or not path.is_dir():
            raise BuildGap(f'job {job} copied back no {PORTABLE_OUT}/ folder ({out})')
    for name in OUTPUTS:
        source = out / name
        if source.is_symlink() or not source.is_file() or source.stat().st_size > 2 * 1024**3:
            raise BuildGap(f'job {job} copied back no plain file {PORTABLE_OUT}/{name}')
    for name in OUTPUTS:
        shutil.copyfile(out / name, run / name)
        (run / name).chmod(0o755 if name == 'pc_functest' else 0o644)


def build_once(rev, run, route, *, san, timeout, priority, rerun_failed=False):
    """Submit one build on ROUTE under its own key (one keyed retry inside mjs_submit), wait, and return (binary, status).
    A route that cannot deliver (submission refused with exit != 0, a job not done/0, missing outputs, bad provenance or
    inventory) is a BuildGap; an unconfirmed submission or an abandoned wait is final (ValueError). RERUN_FAILED: run.py's
    `--rerun-failed` on this route's keyed submit (rerun_option(), m7-rerunfail1fix1)."""
    key = f'mml-ft-build-{rev}-{run.name}-{ROUTE_KEYS[route]}'
    rerun = rerun_option(rerun_failed, key)
    retain(run, key=key)
    clear_outputs(run)
    seconds = timeout.run if isinstance(timeout, tip_policy.Budget) else timeout
    if route == '--code-portable':
        # outputs go to the job's own folder (build_worker --build-portable); no /mjs path in the command
        command = ['--build-portable', '--rev', rev]
    else:
        command = ['--build', str(run), '--rev', rev]
    args = [sys.executable, str(ROOT / 'tools/mjs/run.py'), rev, route, '-d', '-c', '8', '-m', '12G',
            *tip_policy.priority_args(priority), '-t', str(max(1, int(seconds))), '--key', key, *rerun, '-n', 'mml-functest-build', '--',
            '.venv/bin/python', 'tools/pc/functest_mjs.py', *command]
    if san:
        args.append('--san')
    p = mjs_submit.submit(args, key)
    print(p.stdout, end='', flush=True)
    # run.py already substituted the home entry. Never submit a second
    # home job if that entry fails. Both game entries use portable copy-back.
    home = route == '--game-data' and 'fell back to --home-only' in p.stdout
    failure = ValueError if home else BuildGap
    ids = re.findall(r'^(' + suite.JOB + r')$', p.stdout, re.M)
    if p.returncode:
        raise failure(f'submission refused (run.py exit {p.returncode}; key {key})')
    if len(ids) != 1:
        raise ValueError('binary build submission unconfirmed; retain key ' + key)
    job = ids[0]
    retain(run, key=key, job=job)
    status = wait_build(job, timeout)
    print(subprocess.check_output(['mjs', 'logs', job], text=True, timeout=60)[-12000:], flush=True)
    if status.get('state') != 'done' or status.get('exit') != 0:
        raise failure(f'binary build failed: {job} ended {status.get("state")} exit {status.get("exit")} '
                       f'({status.get("reason")})')
    if route != '--code-only':
        try:
            collect_portable(job, run)
        except BuildGap as error:
            if home:
                raise ValueError(str(error)) from error
            raise
    binary = run / 'pc_functest'
    if binary_digest(binary, rev) is None:
        raise failure('binary build lacks strict provenance: ' + job)
    try:
        prepared_names(binary, rev, san=san)
    except (OSError, ValueError) as error:
        raise failure(f'binary build {job}: {error}') from None
    if home:
        status['build_route'] = '--home-only'
    return binary, job, status


def build_binary(rev, *, san, timeout, rerun_failed=False, priority=None):
    """One MJS build per route, in build_routes() order (--code-portable, --game-data, --code-only, --home-only with a
    snapshot; --game-data, --home-only without), each fallback announced by one `MJS GAP:` line; never a host pin (MJS
    places every job). Returns the run folder's binary.
    RERUN_FAILED: run.py's `--rerun-failed` on each route's keyed submit (rerun_option())."""
    mjs_host.require_caller('tools/pc/functest_farm.py')
    kind = 'sanitizer' if san else 'plain'
    routes = build_routes(rev, san=san)
    run = suite.shared_run(RUNS / ('build-' + secrets.token_hex(12)))
    for index, route in enumerate(routes):
        try:
            binary, job, status = build_once(rev, run, route, san=san, timeout=timeout, priority=priority,
                                              rerun_failed=rerun_failed)
        except BuildGap as gap:
            if index + 1 == len(routes):
                raise
            print(f'MJS GAP: functest {kind} build {route} did not deliver: {gap}; falling back to {routes[index + 1]}',
                  flush=True)
            continue
        node = status.get('node') or status.get('host') or '?'
        route = status.get('build_route', route)
        print(f'functest-build: PASS (MJS {job}; route {route}; node {node}; rev {rev}; binary {binary})', flush=True)
        return binary
    raise AssertionError('unreachable')


def ensure_binary(binary, rev, *, san, timeout, rerun_failed=False, priority=None):
    mjs_host.require_caller('tools/pc/functest_farm.py')
    prune(staging_root())
    prune(RUNS)
    try:
        prepared_names(binary, rev, san=san)
    except (OSError, ValueError):
        if rerun_failed:
            return build_binary(rev, san=san, timeout=timeout, rerun_failed=True, priority=priority)
        return build_binary(rev, san=san, timeout=timeout, priority=priority)
    else:
        print(f'functest-build: reuse prepared binary and inventory at {rev}', flush=True)
        return binary


def game_work():
    """Copy-back root supplied by game/entry.sh, independent of input placement."""
    work = Path(os.environ.get('GAME_WORK', ''))
    if not work.is_absolute() or work.is_symlink() or not work.is_dir():
        raise ValueError('invalid private game job directory')
    return work


def prepare_checkout(root=None):
    """Ignore only the entry's verified tool links in this private MJS clone.

    Directory-only .gitignore patterns do not match symlinks. Keep the normal
    clean-tree and build_rev checks intact, including unrelated untracked files.
    """
    root = Path(root) if root is not None else ROOT
    if os.environ.get('MML_PORTABLE_CODE'):
        # tools/mjs/portable_code_entry.py linked .venv and bin to its closure and excluded them itself
        codesnap.require_checkout(root)
        ignore_pinned_submodules(root)
        return
    if not os.environ.get('MJS_NODE'):
        return
    if os.environ.get('MML_CODE_ONLY'):
        codesnap.require_checkout(root)
    targets = {'.venv': '/opt/venv', 'bin': '/mjs/data/mml/bin',
               'disks': '/mjs/data/mml/disks'}
    # Bind each link to the exact candidate verified by game/entry.sh.
    if os.environ.get('MML_DISC'):
        work = game_work()
        tools = os.environ.get('MML_TOOLS_BIN') or os.environ.get('MML_TOOLS_BIN_SUM', '')
        for link, prefix, pin in [('disks', 'disc', os.environ['MML_DISC']), ('bin', 'tools-bin', tools)]:
            target = os.environ.get('MML_GAME_' + link.upper(), '')
            if (not re.fullmatch(prefix + '-[0-9a-f]{64}', pin)
                    or target not in (targets[link], str(work / pin))):
                raise ValueError('unexpected prepared MJS game inputs: ' + link)
            targets[link] = target
        targets['extract'] = str(root.parent / 'extract')
    verified = []
    for name, target in targets.items():
        path = root / name
        # CI may create its own checkout with real ignored directories.
        if not path.is_symlink():
            continue
        if os.readlink(path) != target:
            raise ValueError('unexpected prepared MJS link: ' + name)
        verified.append('/' + name)
    if not verified:
        return
    exclude = Path(subprocess.check_output(['git', 'rev-parse', '--git-path', 'info/exclude'],
                                          cwd=root, text=True).strip())
    if not exclude.is_absolute():
        exclude = root / exclude
    with exclude.open('a') as stream:
        stream.write('\n# Verified links installed by tools/mjs/entry.sh\n' + '\n'.join(verified) + '\n')


def ignore_pinned_submodules(root):
    """In a portable code job's private clone only: portable_code_entry re-creates each pinned submodule as a new commit of the
    pinned TREE (it checks the tree id and fails otherwise), so git reports every gitlink as modified (` M tools/maspsx`, MJS
    261213-050743-7400c4) and the clean-tree checks (suite.committed, the sidecar's `dirty`) would refuse the build. Mark them
    `ignore = all` in this clone's own .git/config; tracked files and untracked inputs still count."""
    listed = subprocess.run(['git', 'config', '-f', '.gitmodules', '--get-regexp', r'^submodule\..*\.path$'], cwd=root,
                            capture_output=True, text=True)
    for line in listed.stdout.splitlines():
        name = line.split()[0][len('submodule.'):-len('.path')]
        subprocess.run(['git', 'config', f'submodule.{name}.ignore', 'all'], cwd=root, check=True)


def portable_out():
    """The portable build job's output folder: functest-build/ in the job's own folder, which MJS copies back to
    /mjs/jobs/<id>/work/. Only inside a portable code job. The entry names that folder in MML_PORTABLE_JOB: the checkout
    (code-work/repo) is in $MJS_SCRATCH when MJS gives one (m7-scratchwork1), never copied back, so its grandparent is no
    output folder then (m7-lane6land1); an entry without the variable (older REVs) ran the checkout in the job folder."""
    if not os.environ.get('MML_PORTABLE_CODE') or ROOT.parent.name != 'code-work':
        raise ValueError('--build-portable runs only inside a portable code job (code-work/repo)')
    job = os.environ.get('MML_PORTABLE_JOB', '')
    if job and (not os.path.isabs(job) or not os.path.isdir(job) or os.path.islink(job)):
        raise ValueError(f'--build-portable: MML_PORTABLE_JOB is no job folder: {job!r}')
    out = (Path(job) if job else ROOT.parents[1]) / PORTABLE_OUT
    out.mkdir(exist_ok=True)  # a rerun of the job overwrites its own outputs
    return out


def build_worker(run, rev, san, portable=False):
    if portable:
        run = portable_out()
    else:
        run = Path(run)
        if run.parent != RUNS or not re.fullmatch(r'build-[0-9a-f]{24}', run.name):
            raise ValueError('invalid binary output namespace')
        if os.environ.get('MML_DISC'):
            run = game_work() / PORTABLE_OUT
            if run.is_symlink() or not run.is_dir():
                raise ValueError('missing private build output directory')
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
    linked = subprocess.run(['ldd', str(binary)], check=True, capture_output=True, text=True)
    print(linked.stdout or '', end='', flush=True)
    missing = [line.strip() for line in (linked.stdout or '').splitlines() if 'not found' in line]
    if missing:
        raise ValueError('MJS GAP: functest build: the built binary needs shared libraries this host lacks '
                         f'(sanitizer runtime?): {"; ".join(missing)}')
    # Discovery is computation too: bind the preparation job's inventory to
    # the exact exported executable and revision, without a host --list run.
    with fp.Supervisor() as sup:
        names, why = fp.discover(sup, binary, 60, 0 if san else 4 * (1 << 30))
    if not names or len(names) != len(set(names)) or any(not re.fullmatch(r'[A-Za-z0-9_]{1,80}', n) for n in names):
        raise ValueError('binary function discovery failed: ' + str(why))
    for source in (binary, build_rev.sidecar(binary)):
        shutil.copyfile(source, run / source.name)
        (run / source.name).chmod(0o755 if source == binary else 0o644)
    inventory = inventory_path(run / binary.name)
    inventory.write_text(json.dumps(dict(version=1, rev=rev, san=san,
        sha256=build_rev.sha256_file(binary), names=names)) + '\n')
    inventory.chmod(0o644)
    print(f'functest-build: prepared {len(names)} registered functions', flush=True)
    return 0


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    modes = ap.add_mutually_exclusive_group(required=True)
    modes.add_argument('--build')
    modes.add_argument('--build-portable', action='store_true')
    modes.add_argument('--prepare-checkout', action='store_true')
    ap.add_argument('--rev')
    ap.add_argument('--san', action='store_true')
    a = ap.parse_args()
    if a.prepare_checkout:
        prepare_checkout()
    else:
        if not a.rev:
            ap.error('--build/--build-portable requires --rev')
        sys.exit(build_worker(a.build, a.rev, a.san, portable=a.build_portable))
