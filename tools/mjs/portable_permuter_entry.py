#!/usr/bin/env python3
"""Stdlib-only verifier/worker for the one-function portable permuter kind."""
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import signal
import struct
import subprocess
import sys
import tarfile
import tempfile
import time

CAP = 96 * 1024**2
FILE_CAP = 48 * 1024**2
FUNC = re.compile(r'[A-Za-z_][A-Za-z0-9_]{0,63}')
FORBIDDEN = {'disks', 'extract', 'asm', 'assets', 'expected', 'build'}
DISC_SUFFIXES = {'.bin', '.cue', '.chd', '.iso', '.img', '.exe', '.ram'}
PACKAGE = {'base.c', 'base.o', 'compile.sh', 'settings.toml', 'target.s', 'target.o'}
# The search job's MJS timeout is the search time plus JOB_SLACK (tools/mjs/portable_permuter.py submit). Start-up (verify,
# unpack, the base compile and score) and the stop and copy of the outputs must fit in it, or the timeout (exit 124) loses
# every output (m7-permtune1: three 25-minute rows ran 1638 s). The search therefore ends at the earlier of its own --time
# and STOP_RESERVE seconds before the job's timeout, counted from this worker's start.
JOB_SLACK = 120
STOP_RESERVE = 75


def sha(data):
    return hashlib.sha256(data).hexdigest()


def object_function(data, func):
    """Prove an ELF32 MIPS REL object has exactly the named function's text.

    Undefined call targets and local labels are fine. A second defined FUNC,
    another executable section, trailing code, or bulk data is not. Symbol
    names alone are insufficient: the function must cover all of .text.
    """
    try:
        if data[:7] != b'\x7fELF\x01\x01\x01':
            raise ValueError('not little-endian ELF32')
        header = struct.unpack_from('<HHIIIIIHHHHHH', data, 16)
        typ, machine, _, _, _, shoff, _, _, _, _, entsize, count, namesidx = header
        if typ != 1 or machine != 8 or entsize != 40 or not 1 <= count <= 256:
            raise ValueError('not a small MIPS relocatable object')
        sections = [struct.unpack_from('<IIIIIIIIII', data, shoff + i * 40) for i in range(count)]

        def content(section):
            start, size = section[4:6]
            if start + size > len(data):
                raise ValueError('truncated section')
            return data[start:start + size]

        def string(table, offset):
            if not 0 <= offset < len(table):
                raise ValueError('invalid string offset')
            return table[offset:table.index(b'\0', offset)].decode('ascii')

        names = content(sections[namesidx])
        text = [i for i, s in enumerate(sections) if string(names, s[0]) == '.text']
        if len(text) != 1:
            raise ValueError('no single .text section')
        textidx = text[0]
        for i, section in enumerate(sections):
            name = string(names, section[0])
            if section[2] & 4 and section[5] and i != textidx:
                raise ValueError('extra executable section')
            if section[2] & 2 and section[5] and i != textidx:
                # Single-function switch tables only; no unrelated data/BSS.
                if name not in {'.rodata', '.reginfo', '.MIPS.abiflags', '.pdr'} or section[5] > 65536:
                    raise ValueError('extra allocated data section')
        defined = []
        for section in sections:
            if section[1] != 2:
                continue
            if section[9] != 16:
                raise ValueError('invalid symbol table')
            strings = content(sections[section[6]])
            symbols = content(section)
            for offset in range(0, len(symbols), 16):
                name, value, size, info, _, index = struct.unpack_from('<IIIBBH', symbols, offset)
                if info & 15 == 2 and index != 0:
                    defined.append((string(strings, name), value, size, index))
        if len(defined) != 1 or defined[0][0] != func or defined[0][1] != 0 or defined[0][3] != textidx:
            raise ValueError('object is not exactly one named function')
        size = defined[0][2]
        text = content(sections[textidx])
        # GAS pads a MIPS .text section to 16 bytes after .end/.size. Only
        # that exact zero-filled alignment tail may lie outside the symbol.
        padded = (size + 15) & ~15
        if (not size or size > len(text) or
                (size != len(text) and (sections[textidx][8] != 16 or len(text) != padded or any(text[size:])))):
            raise ValueError('object contains text outside the named function')
    except (IndexError, struct.error, UnicodeError) as error:
        raise ValueError('invalid one-function ELF object') from error


def allowed_path(name):
    path = PurePosixPath(name)
    if (not name or path.is_absolute() or '..' in path.parts or '\\' in name
            or str(path) != name or any(part.lower() in FORBIDDEN for part in path.parts)
            or path.suffix.lower() in DISC_SUFFIXES):
        return False
    if name.startswith('package/'):
        return len(path.parts) == 2 and path.name in PACKAGE
    if path.suffix.lower() in {'.o', '.s', '.a'}:
        return False
    if name in {'request.json', 'include/macro.inc', 'include/gte_macros.inc', 'tools/extern_absolute.py', 'tools/permute_guard.py',
                'tools/maspsx/maspsx.py', 'tools/decomp-permuter/permuter.py',
                'tools/decomp-permuter/default_weights.toml', 'tools/mjs/portable_permuter_entry.py',
                WORKBASE}:  # m7-farmtail1fix1: the game entry, read only for its --workbase rule
        return True
    if re.fullmatch(r'bin/gcc-[A-Za-z0-9_.-]+/cc1', name):
        return True
    if name in {'bin/cpp', 'bin/as', 'bin/objdump', 'native/cpp', 'native/as', 'native/objdump'}:
        return True
    if len(path.parts) == 3 and path.parts[:2] == ('native', 'lib'):
        return bool(re.fullmatch(r'(?:lib[A-Za-z0-9_.+-]+\.so(?:\.[0-9]+)*|ld-linux[A-Za-z0-9_.-]+\.so(?:\.[0-9]+)*)', path.name))
    trees = ('tools/maspsx/maspsx/', 'tools/maspsx/aspsx/',
             'tools/decomp-permuter/src/', 'tools/decomp-permuter/perm_pycparser/', 'python/toml/')
    return (name.endswith('.py') and name.startswith(trees)
            and not any(p in {'net', 'test', 'tests', '__pycache__'} for p in path.parts))


LAYER = re.compile(r'tools-permuter-([0-9a-f]{64})')
LAYER_FREE = ('package/', 'request.json', 'tools/mjs/portable_permuter_entry.py',   # per submission: never in the layer
              'tools/mjs/game/entry.sh')
# m7-farmtail1fix1: the game entry's `--workbase SCRATCH CANDIDATE...` rule (one copy, tools/mjs/game/entry.sh) names a local
# folder when MJS's scratch is a network filesystem (the farm nodes' NFS /tmp); the portable entries' own room need is smaller.
WORKBASE = 'tools/mjs/game/entry.sh'
LOCAL_MIN_KB = '2097152'


def read_members(data, expected, total=0):
    """{name: (body, mode)} of the tar DATA, every member allowed, regular, listed in EXPECTED and hash-checked, before any
    member is written; TOTAL carries the running size over several archives (one 96 MiB cap)."""
    files = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:') as archive:
        for member in archive:
            if not allowed_path(member.name):
                raise ValueError('forbidden portable permuter path: ' + member.name)
            if not member.isfile() or member.name in files or member.name not in expected:
                raise ValueError('unlisted, duplicate or non-regular portable permuter member: ' + member.name)
            total += member.size
            if not 0 <= member.size <= FILE_CAP or total > CAP:
                raise ValueError('portable permuter exceeds size cap')
            body = archive.extractfile(member).read()
            if sha(body) != expected[member.name]:
                raise ValueError('portable permuter hash mismatch: ' + member.name)
            files[member.name] = (body, member.mode)
    return files, total


def validate_archive(data, expected, func, layer=None, layer_files=None):
    """Validate every member and hash before writing/extracting any member. DATA is source.tar; LAYER, when given, is the
    tools-permuter layer's tar holding exactly LAYER_FILES (m7-toollayers1). With LAYER_FILES but no LAYER (the collector,
    whose job folder may not hold the cached layer) only source.tar's part is checked."""
    if not FUNC.fullmatch(func) or len(data) > CAP:
        raise ValueError('portable permuter function/cap invalid (96 MiB maximum)')
    if (not isinstance(expected, dict) or len(expected) > 2000
            or any(not isinstance(v, str) or not re.fullmatch(r'[0-9a-f]{64}', v) for v in expected.values())):
        raise ValueError('invalid portable permuter file manifest')
    in_layer = set(layer_files or ())
    if not in_layer <= expected.keys() or any(n.startswith(LAYER_FREE) for n in in_layer):
        raise ValueError('invalid portable permuter layer file list')
    files, total = read_members(data, {n: h for n, h in expected.items() if n not in in_layer})
    if layer is not None:
        if not in_layer:
            raise ValueError('portable permuter layer without a file list')
        more, total = read_members(layer, {n: expected[n] for n in in_layer}, total)
        files.update(more)
    want = expected.keys() if layer is not None or not in_layer else expected.keys() - in_layer
    if files.keys() != want:
        raise ValueError('portable permuter missing audited files')
    if not {'package/' + name for name in PACKAGE} <= files.keys():
        raise ValueError('portable permuter incomplete function package')
    target = files['package/target.s'][0].decode('utf-8')
    labels = re.findall(r'^\s*glabel\s+(\w+)\s*$', target, re.M)
    ends = re.findall(r'^\s*endlabel\s+(\w+)\s*$', target, re.M)
    if labels != [func] or ends != [func]:
        raise ValueError('assembly is not exactly the named function')
    if re.search(r'^\s*\.(?:incbin|ent|globl|global)\b', target, re.M):
        raise ValueError('unlisted assembly body/directive')
    if re.findall(r'^\s*\.include\s+(.+)$', target, re.M) != ['"macro.inc"']:
        raise ValueError('unlisted assembly include')
    object_function(files['package/target.o'][0], func)
    object_function(files['package/base.o'][0], func)
    return files


def layer_tar(folder, name):
    """The bytes of FOLDER/layer.tar after checking FOLDER is the plain content-addressed layer NAME (only layer.tar, no link,
    sha256 = the name's hash)."""
    m = LAYER.fullmatch(name)
    folder = Path(folder)
    if not m or folder.is_symlink() or not folder.is_dir():
        raise ValueError('portable permuter layer missing or invalid: ' + str(name))
    entries = list(folder.iterdir())
    tar = folder / 'layer.tar'
    if [p.name for p in entries] != ['layer.tar'] or tar.is_symlink() or not tar.is_file() or tar.stat().st_size > CAP:
        raise ValueError('portable permuter layer must hold only a regular layer.tar: ' + name)
    data = tar.read_bytes()
    if sha(data) != m[1]:
        raise ValueError('portable permuter layer does not match its name: ' + name)
    return data
# A symbol header line (`0000024c <LM50>:`) and a symbol annotation on an instruction (`bne v1,v0,218 <LM50>`).
SYMBOL_LINE = re.compile(rb'^[0-9a-f]+ <[^>\n]*>:$\n?', re.M)
SYMBOL_NOTE = re.compile(rb' <[^>\n]*>$', re.M)


def fingerprint(objdump, path, env=None):
    """SHA-256 of the object's .text: addresses, instruction words and relocation lines (`R_MIPS_* symbol`). Symbol labels
    are left out: the debug line-marker labels (`LM<n>`) are numbered by source line notes, so the permuter's reprinted
    `debug_source.c` names the same code differently from `base.c` (m7-permtune1: four HARD rows refused, exit 2). A
    branch keeps its numeric target and a call its relocation, so no code or relocation difference is hidden."""
    output = subprocess.check_output([str(objdump), '-drz', '-m', 'mips:3000', str(path)], env=env)
    _, found, text = output.partition(b'Disassembly of section .text:')
    if not found:
        raise ValueError('compiler produced no .text disassembly')
    text = SYMBOL_NOTE.sub(b'', SYMBOL_LINE.sub(b'', text))
    return sha(b'\n'.join(line for line in text.splitlines() if line.strip()))


def verify(staged, digest, layer_dir=None):
    """Hash the manifest list, outer files, archive members, and function scope. LAYER_DIR: the folder holding the manifest's
    tools-permuter layer ('cwd': the job folder, where MJS copied it by name; the prepared folder itself holds it as a plain
    layer.tar); None checks source.tar's part only (the collector)."""
    if staged.is_symlink() or not staged.is_dir():
        raise ValueError('invalid staged folder')
    names = {'entry.sh', 'entry.py', 'source.tar', 'manifest.json', 'SHA256SUMS'}
    present = {p.name for p in staged.iterdir()}
    inline = layer_dir is not None and layer_dir != 'cwd' and Path(layer_dir) == staged
    if layer_dir is not None and layer_dir != 'cwd' and not inline:
        raise ValueError('portable permuter layer folder must be the job folder or the prepared folder')
    if present != (names | {'layer.tar'} if inline else names) or any(p.is_symlink() or not p.is_file() for p in staged.iterdir()):
        raise ValueError('unlisted/non-regular staged input')
    if sum(p.stat().st_size for p in staged.iterdir() if p.name in names) > CAP:
        raise ValueError('portable permuter bundle exceeds 96 MiB')
    sums = (staged / 'SHA256SUMS').read_bytes()
    if not re.fullmatch(r'[0-9a-f]{64}', digest) or sha(sums) != digest:
        raise ValueError('manifest-list hash mismatch')
    expected = {}
    for line in sums.decode('ascii').splitlines():
        match = re.fullmatch(r'([0-9a-f]{64})  (entry.sh|entry.py|source.tar|manifest.json)', line)
        if not match or match[2] in expected:
            raise ValueError('invalid outer hash list')
        expected[match[2]] = match[1]
    if expected.keys() != names - {'SHA256SUMS'}:
        raise ValueError('incomplete outer hash list')
    for name, want in expected.items():
        if sha((staged / name).read_bytes()) != want:
            raise ValueError('outer hash mismatch: ' + name)
    manifest = json.loads((staged / 'manifest.json').read_text())
    if manifest.get('kind') != 'permuter':
        raise ValueError('wrong portable kind')
    spec = manifest['request']
    if not re.fullmatch(r'[0-9a-f]{40}', spec['rev']) or not re.fullmatch(r'[0-9a-f]{16}', spec['token']):
        raise ValueError('invalid request identity')
    layer = manifest.get('layer')
    data = None
    if layer is not None:
        if not isinstance(layer, dict) or not LAYER.fullmatch(str(layer.get('name'))) or not isinstance(layer.get('files'), list):
            raise ValueError('invalid portable permuter layer entry')
        if layer_dir is not None:
            folder = Path(layer['name']) if layer_dir == 'cwd' else None
            data = layer_tar(folder, layer['name']) if folder is not None else (staged / 'layer.tar').read_bytes()
            if folder is None and sha(data) != LAYER.fullmatch(layer['name'])[1]:
                raise ValueError('portable permuter layer does not match its name: ' + layer['name'])
    elif inline:
        raise ValueError('unlisted/non-regular staged input')
    files = validate_archive((staged / 'source.tar').read_bytes(), manifest['files'], spec['func'], data,
                             layer['files'] if layer else None)
    if json.loads(files['request.json'][0]) != spec:
        raise ValueError('request/manifest mismatch')
    if not 1 <= spec['cores'] <= 16 or not 1 <= spec['seconds'] <= 21600 or spec['base_score'] <= 0:
        raise ValueError('invalid portable search bounds')
    return manifest, files


def group_rss(pgid):
    """Linux process-group RSS sum (conservative: counts shared pages per process)."""
    total = 0
    for path in Path('/proc').glob('[0-9]*/stat'):
        try:
            fields = path.read_text().rsplit(')', 1)[1].split()
            if int(fields[2]) == pgid:
                total += int(fields[21]) * os.sysconf('SC_PAGE_SIZE')
        except (OSError, ValueError, IndexError):
            continue
    return total


def search_deadline(started, searching, seconds):
    """The monotonic time the search stops: `seconds` after it starts, but never later than STOP_RESERVE seconds before
    the job's timeout (`seconds` + JOB_SLACK after the worker's start `started`)."""
    return min(searching + seconds, started + seconds + JOB_SLACK - STOP_RESERVE)


def search(root, spec, env, started=None):
    started = time.monotonic() if started is None else started
    if fingerprint(root / 'bin/objdump', root / 'package/base.o', env) != spec['base_fingerprint']:
        raise ValueError('packaged base.o differs from preparation fingerprint')
    if spec.get('seed_sha256') is not None and sha((root / 'package/base.c').read_bytes()) != spec['seed_sha256']:
        raise ValueError('packaged seed provenance differs from preparation')
    cmd = [sys.executable, str(root / 'tools/decomp-permuter/permuter.py'), str(root / 'package'),
           '--stack-diffs', '--no-ignore-branch-targets']
    debug = subprocess.run([*cmd, '--debug'], cwd=root, env=env, capture_output=True, text=True)
    print(debug.stdout, end='', flush=True)
    scores = re.findall(r'^\[' + re.escape(spec['func']) + r'\] base score = (\d+)$', debug.stdout, re.M)
    if debug.returncode or scores != [str(spec['base_score'])]:
        raise ValueError('portable base score differs from linked preparation: ' + debug.stderr[-2000:])
    if fingerprint(root / 'bin/objdump', root / 'debug_compiled_object.o', env) != spec['base_fingerprint']:
        raise ValueError('portable compiler output differs from preparation (.text and relocations)')
    print('mjs-permute: base compiler output and score identical to preparation', flush=True)
    # The existing Linux guard supervises the entire recorded process group,
    # including when this worker is killed before its finally block can run.
    deadline = search_deadline(started, time.monotonic(), spec['seconds'])
    guard = [sys.executable, str(root / 'tools/permute_guard.py'), str(os.getpid()),
             str(max(1, int(deadline - time.monotonic())) + 5), '15', '--', *cmd, '-j', str(spec['cores']), '--stop-on-zero']
    proc = subprocess.Popen(guard, cwd=root,
                            env=env, start_new_session=True)
    peak = 0
    try:
        while proc.poll() is None:
            peak = max(peak, group_rss(proc.pid))
            if time.monotonic() >= deadline:
                proc.send_signal(signal.SIGINT)
                break
            time.sleep(0.2)
        try:
            rc = proc.wait(timeout=20)
        except subprocess.TimeoutExpired:
            os.killpg(proc.pid, signal.SIGKILL)
            proc.wait()
            raise ValueError('portable permuter did not stop on SIGINT') from None
        if rc not in (0, -signal.SIGINT):
            raise ValueError('portable permuter failed: ' + str(rc))
    finally:
        if proc.poll() is None:
            proc.send_signal(signal.SIGINT)
            try:
                proc.wait(timeout=20)
            except subprocess.TimeoutExpired:
                os.killpg(proc.pid, signal.SIGKILL)
                proc.wait()
    return peak


def scratch_parent(job):
    """m7-scratchwork1: MJS's local scratch folder ($MJS_SCRATCH, never copied back) when it is an absolute, existing directory
    outside the job folder JOB, else None (an older MJS or a local run: the work tree stays in the job folder) with one note."""
    raw = os.environ.get('MJS_SCRATCH')
    if not raw:
        print('portable permuter: no MJS_SCRATCH (older MJS or a local run): work tree in the job folder', file=sys.stderr)
        return None
    path = Path(raw)
    if path.is_absolute() and path.is_dir():
        real, job = path.resolve(), job.resolve()
        if real != job and job not in real.parents and real / 'permuter-work' not in (job, *job.parents):
            return real
    print('portable permuter: MJS_SCRATCH is not an absolute directory outside the job folder: work tree in the job folder',
          file=sys.stderr)
    return None


def local_work(scratch, files):
    """m7-farmtail1fix1: a private folder for the work tree on a local filesystem when SCRATCH (MJS's scratch, or the job folder
    when there is no usable scratch) is a network one (the bundle's WORKBASE rule, run with bash), else None: the work tree stays
    where it was (also with no bash or a bundle without the rule). Candidates: $MML_ENTRY_LOCAL_DIRS (space-separated, default /var/tmp)."""
    body = files.get(WORKBASE, (None, 0))[0]
    bash = shutil.which('bash', path='/usr/bin:/bin')
    if scratch is None or body is None or bash is None:
        return None
    env = dict(os.environ, MML_ENTRY_LOCAL_MIN_KB=os.environ.get('MML_ENTRY_LOCAL_MIN_KB', LOCAL_MIN_KB))
    dirs = os.environ.get('MML_ENTRY_LOCAL_DIRS', '/var/tmp').split()
    r = subprocess.run([bash, '-s', '--', '--workbase', str(scratch), *dirs], input=body, capture_output=True, env=env,
                       timeout=60)
    base = Path(r.stdout.decode(errors='replace').strip() or '.')
    if r.returncode != 0 or not base.is_absolute() or base == scratch or not base.is_dir():
        return None
    work = Path(tempfile.mkdtemp(prefix='permuter-work.', dir=base))
    print(f'portable permuter: {scratch} is a network filesystem: work tree in local {work}', file=sys.stderr)
    return work


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    started = time.monotonic()
    local = None
    try:
        if len(args) != 3 or args[2] != 'permuter' or Path(args[0]).name != args[0]:
            raise ValueError('expected own-folder bundle digest permuter')
        manifest, files = verify(Path(args[0]), args[1], 'cwd')
        # OUT, in the job folder, keeps only the ownership marker and result/ (what permute_farm.py --collect reads back from
        # work/permuter-work/result); the work tree ROOT (package, tools, home, tmp, the search) is in MJS's scratch folder,
        # which MJS never copies back (m7-scratchwork1), or OUT itself on an older MJS or a local run.
        out = Path('permuter-work').absolute()
        if out.is_symlink():
            raise ValueError('linked portable work directory')
        if out.exists():
            marker = out / '.bundle'
            if marker.is_symlink() or not marker.is_file() or marker.read_text() != args[1]:
                raise ValueError('unowned portable work directory')
            proof = out / 'result/result.json'
            if proof.is_file() and not proof.is_symlink() and not proof.parent.is_symlink():
                prior = json.loads(proof.read_text())
                if all(prior.get(k) == v for k, v in manifest['request'].items()) and prior.get('rc') == 0:
                    print('mjs-permute: reuse completed verified bundle', flush=True)
                    return 0
            shutil.rmtree(out)  # Only this worker's digest-marked partial output, never an input bundle.
        scratch = scratch_parent(Path.cwd())
        local = local_work(scratch or Path.cwd().resolve(), files)  # the job folder too: on a farm node it is NFS as well
        root = local or (out if scratch is None else scratch / 'permuter-work')
        if root not in (out, local):
            if root.is_symlink():
                raise ValueError('linked portable work directory')
            if root.exists():
                shutil.rmtree(root)  # an earlier attempt's scratch tree in the same scratch folder
            root.mkdir()
        out.mkdir()
        (out / '.bundle').write_text(args[1])
        for name, (body, mode) in files.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(body)
            path.chmod(0o755 if mode & 0o111 else 0o644)
        spec = manifest['request']
        if sys.version_info < (3, 10) or os.uname().machine != 'x86_64':
            raise ValueError('MJS GAP: portable permuter needs Python >=3.10 and x86_64 Linux with IA32 execution')
        for name in ('sh', 'bash', 'realpath'):
            if not shutil.which(name, path='/usr/bin:/bin'):
                raise ValueError('MJS GAP: portable permuter needs standard ' + name)
        env = {k: v for k, v in os.environ.items() if k.startswith('MJS_')}
        env.update(PATH=str(root / 'bin') + ':/usr/bin:/bin', HOME=str(root / 'home'),
                   MML_PORTABLE_ROOT=str(root),
                   TMPDIR=str(root / 'tmp'), PYTHONPATH=os.pathsep.join([str(root / 'python'), str(root / 'tools/decomp-permuter')]),
                   PYTHONDONTWRITEBYTECODE='1', PYTHONNOUSERSITE='1', LC_ALL='C')
        for name in ('home', 'tmp'):
            (root / name).mkdir()
        for compiler in manifest.get('compilers', []):
            if not re.fullmatch(r'bin/gcc-[A-Za-z0-9_.-]+/cc1', compiler):
                raise ValueError('invalid pinned compiler name')
            try:
                subprocess.run([str(root / compiler), '-version'], input=b'', stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, env=env, timeout=5)
            except OSError as error:
                raise ValueError('MJS GAP: portable permuter needs executable pinned PS1 compiler (IA32 kernel support)') from error
        peak = search(root, spec, env, started)
        result = out / 'result'
        result.mkdir()
        for source in (root / 'package').rglob('*'):
            rel = source.relative_to(root / 'package')
            if source.is_symlink() or not source.is_file():
                continue
            if str(rel) not in PACKAGE - {'target.s'} and not re.fullmatch(r'output-\d+-\d+/(?:source\.c|score\.txt|diff\.txt)', str(rel)):
                continue
            dest = result / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, dest)
        proof = dict(spec, rc=0, peak_group_rss_bytes=peak)
        (result / 'result.json').write_text(json.dumps(proof, sort_keys=True) + '\n')
        (result / 'job.txt').write_text(f"node={os.environ.get('MJS_NODE', '?')} cpus={spec['cores']} rc=0 rev={spec['rev']} base_score={spec['base_score']} peak_group_rss_bytes={peak}\n")
        print(f"mjs-permute: base score {spec['base_score']}; peak summed group RSS {peak} bytes; result permuter-work/result", flush=True)
        return 0
    except (OSError, ValueError, KeyError, TypeError, tarfile.TarError, subprocess.SubprocessError) as error:
        print('portable permuter: ' + str(error), file=sys.stderr)
        return 2
    finally:
        if local is not None:  # the private local work folder (m7-farmtail1fix1); result/ is in OUT, the job folder
            shutil.rmtree(local, ignore_errors=True)


if __name__ == '__main__':
    sys.exit(main())
