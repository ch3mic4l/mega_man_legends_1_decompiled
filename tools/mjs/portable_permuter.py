"""Build and submit the audited portable permuter closure after linked preflight.

No game tree is archived. Only the imported package and its one-function
target, explicit Python source trees, compiler and native dependency closure
are copied. Runtime downloads and environment-specific tool paths are absent.
"""
import io
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile

sys.path.append(str(Path(__file__).resolve().parents[1]))
import filenames
import mjs_priority
import portable
import portable_permuter_entry as entry
import host as mjs_host

COMMAND = ['python3', 'tools/mjs/portable_permuter_entry.py']
BOOTSTRAP = b'#!/bin/sh\nset -eu\ncommand -v python3 >/dev/null || { echo "MJS GAP: portable permuter needs standard python3" >&2; exit 2; }\nexec python3 "$1/entry.py" "$@"\n'


def regular(path, cap=None):
    """PATH's bytes; a link, a non-file or one over CAP (default: the per-file cap, entry.FILE_CAP) is refused."""
    if path.is_symlink() or not path.is_file() or path.stat().st_size > (entry.FILE_CAP if cap is None else cap):
        raise ValueError('MJS GAP: portable permuter needs regular bounded input ' + str(path))
    return path.read_bytes()


def native_tool(name, executable, files):
    """Copy a native program, its ELF interpreter, and ldd's complete dependencies.

    Each native wrapper explicitly uses the bundled loader/library directory.
    Thus image/native glibc versions need not match. No AVX2/native compilation.
    """
    path = Path(executable).resolve()
    files['native/' + name] = (regular(path), 0o755)
    result = subprocess.run(['ldd', str(path)], capture_output=True, text=True)
    output = result.stdout + result.stderr
    if 'not found' in output:
        raise ValueError('MJS GAP: portable permuter needs native dependencies for ' + name)
    deps = re.findall(r'(?:=>\s*)?(/\S+)\s+\(', output)
    if result.returncode and 'not a dynamic executable' not in output and 'statically linked' not in output:
        raise ValueError('MJS GAP: portable permuter cannot audit native dependencies: ' + name)
    loader = None
    for dep in deps:
        source = Path(dep)
        dest = 'native/lib/' + source.name
        value = (regular(source.resolve()), 0o755)
        if dest in files and files[dest] != value:
            raise ValueError('conflicting native libraries: ' + dest)
        files[dest] = value
        if source.name.startswith('ld-linux'):
            loader = source.name
    prefix = '#!/bin/sh\nset -eu\nroot=${MML_PORTABLE_ROOT:?portable worker root required}\n'
    program = '"$root/native/' + name + '"'
    if deps:
        if not loader:
            raise ValueError('MJS GAP: portable permuter needs ELF loader for ' + name)
        program = ('"$root/native/lib/' + loader + '" --inhibit-cache --inhibit-rpath \'\' '
                   '--library-path "$root/native/lib" ' + program)
    extra = ' -E' if name == 'cpp' else ''
    files['bin/' + name] = ((prefix + 'exec ' + program + extra + ' "$@"\n').encode(), 0o755)


def python_tree(root, prefix, files):
    for path in sorted(root.rglob('*.py')):
        if any(p in {'test', 'tests', '__pycache__', 'net'} for p in path.relative_to(root).parts):
            continue
        files[prefix + '/' + path.relative_to(root).as_posix()] = (regular(path), 0o644)


def tool(root, name):
    path = shutil.which(name)
    if not path:
        raise ValueError('MJS GAP: portable permuter needs ' + name + ' at preparation')
    return path


def compiler_script(stages):
    """Rewrite the known four-stage pipeline; never accept arbitrary shell code."""
    if len(stages) != 4:
        raise ValueError('MJS GAP: portable permuter needs known four-stage compiler')
    lines = []
    for i, stage in enumerate(stages):
        words = []
        for j, word in enumerate(stage):
            if i == 0 and j == 0:
                words.append('"$root/bin/cpp"')
            elif i == 3 and j == 0:
                words.append('"$root/bin/as"')
            elif word in {sys.executable, '.venv/bin/python', 'python3', 'python'}:
                words.append('python3')
            elif word.startswith(('bin/', 'tools/')):
                if '..' in Path(word).parts:
                    raise ValueError('escaping compiler tool')
                words.append('"$root/' + word + '"')
            elif word.startswith('/'):
                raise ValueError('MJS GAP: portable permuter needs audited compiler argument ' + word)
            else:
                words.append(shlex.quote(word))
        if i == 0:
            words.append('"$INPUT"')
        if i == 3:
            words.extend(['-o', '"$OUTPUT"'])
        lines.append(' '.join(words))
    return ('#!/bin/bash\nset -euo pipefail\nINPUT=$(realpath "$1")\nOUTPUT=$(realpath "$3")\n'
            'root=${MML_PORTABLE_ROOT:?portable worker root required}\ncd "$root"\n' + ' |\n'.join(lines) + '\n').encode()


def build(root, directory, stages, spec, target_source, prelude):
    """Package the caller's checked single-function start, or the house fallback's."""
    root, directory = Path(root), Path(directory)
    spec = dict(spec)
    files = {}
    for name in ('base.c', 'base.o', 'target.o'):
        files['package/' + name] = (regular(directory / name), 0o644)
    # PRELUDE's sole include is project-authored macro source, never game asm.
    files['package/target.s'] = ((prelude + target_source).encode(), 0o644)
    files['package/compile.sh'] = (compiler_script(stages), 0o755)
    # The prepared folder's pass weights (tools/permute.py weight_overrides: type-rewriting passes off by default).
    import toml
    weights = toml.loads((directory / 'settings.toml').read_text()).get('weight_overrides', {}) if (directory / 'settings.toml').is_file() else {}
    overrides = ''.join(f'{name} = {weights[name]}\n' for name in sorted(weights))
    files['package/settings.toml'] = ((f'func_name = "{spec["func"]}"\ncompiler_type = "gcc"\n'
                                     'objdump_command = "bin/objdump -drz -m mips:3000"\n'
                                     '\n[weight_overrides]\n' + overrides).encode(), 0o644)
    for name in ('macro.inc', 'gte_macros.inc'):
        files['include/' + name] = (regular(root / 'include' / name), 0o644)
    compilers = re.findall(r'bin/gcc-[A-Za-z0-9_.-]+/cc1', ' '.join(stages[1]))
    if len(compilers) != 1:
        raise ValueError('MJS GAP: portable permuter needs exactly one pinned PS1 compiler')
    for name in compilers + ['tools/maspsx/maspsx.py', 'tools/decomp-permuter/permuter.py', 'tools/permute_guard.py',
                             'tools/decomp-permuter/default_weights.toml', 'tools/mjs/portable_permuter_entry.py',
                             'tools/mjs/game/entry.sh']:  # m7-farmtail1fix1: the `--workbase` rule
        files[name] = (regular(root / name), 0o755 if name in compilers else 0o644)
    if any('tools/extern_absolute.py' in s for s in stages):
        files['tools/extern_absolute.py'] = (regular(root / 'tools/extern_absolute.py'), 0o644)
    for name in ('tools/maspsx/maspsx', 'tools/maspsx/aspsx', 'tools/decomp-permuter/src', 'tools/decomp-permuter/perm_pycparser'):
        python_tree(root / name, name, files)
    import toml
    if toml.__version__ != '0.10.2':
        raise ValueError('MJS GAP: portable permuter needs pinned toml 0.10.2')
    python_tree(Path(toml.__file__).parent, 'python/toml', files)
    cpp = stages[0][0]
    cc1 = subprocess.check_output([cpp, '-print-prog-name=cc1'], text=True).strip()
    if not Path(cc1).is_absolute():
        cc1 = tool(root, cc1)
    native_tool('cpp', cc1, files)
    native_tool('as', tool(root, stages[3][0]), files)
    native_tool('objdump', tool(root, 'mipsel-linux-gnu-objdump'), files)
    # base.o is recompiled when seeded; fingerprint code/relocations only.
    spec['base_fingerprint'] = entry.fingerprint(tool(root, 'mipsel-linux-gnu-objdump'), directory / 'base.o')
    files['request.json'] = ((json.dumps(spec, sort_keys=True) + '\n').encode(), 0o644)
    hashes = {name: entry.sha(body) for name, (body, _) in files.items()}
    # m7-toollayers1: the tools (compiler, binutils, maspsx, the permuter, toml) are the content-addressed layer
    # tools-permuter-<sha> (MJS keeps one copy per name: a new function at the same tools re-sends only source.tar)
    layer_files = sorted(n for n in files if not n.startswith(entry.LAYER_FREE))
    layer = deterministic_tar({n: files[n] for n in layer_files})
    data = deterministic_tar({n: v for n, v in files.items() if n not in layer_files})
    layer_name = 'tools-permuter-' + entry.sha(layer)
    entry.validate_archive(data, hashes, spec['func'], layer, layer_files)
    manifest = dict(kind='permuter', rev=spec['rev'], request=spec, files=hashes,
                    layer=dict(name=layer_name, files=layer_files),
                    compilers=compilers, python='>=3.10', toml='0.10.2',
                    submodules={name: subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root / name, text=True).strip()
                                for name in ('tools/maspsx', 'tools/decomp-permuter')})
    outer = {'source.tar': data, 'entry.sh': BOOTSTRAP,
             'entry.py': files['tools/mjs/portable_permuter_entry.py'][0],
             'manifest.json': (json.dumps(manifest, sort_keys=True, indent=2) + '\n').encode()}
    outer['SHA256SUMS'] = ''.join(entry.sha(body) + '  ' + name + '\n' for name, body in sorted(outer.items())).encode()
    if sum(map(len, outer.values())) + len(layer) > entry.CAP:
        raise ValueError('portable permuter bundle exceeds 96 MiB')
    outer['layer.tar'] = layer     # not in SHA256SUMS: the manifest names it by its sha256; submit() moves it into its folder
    return outer


def deterministic_tar(files):
    """A tar of FILES ({name: (body, mode)}): sorted, mtime 0, uid/gid 0, no owner names (same input, same bytes)."""
    output = io.BytesIO()
    with tarfile.open(fileobj=output, mode='w', format=tarfile.PAX_FORMAT) as archive:
        for name, (body, mode) in sorted(files.items()):
            member = tarfile.TarInfo(name)
            member.size, member.mode = len(body), mode
            member.mtime, member.uid, member.gid, member.uname, member.gname = 0, 0, 0, '', ''
            archive.addfile(member, io.BytesIO(body))
    return output.getvalue()


def layer_folder(cache, prepared, name):
    """CACHE/NAME (`tools-permuter-<sha>`) holding only layer.tar: reused when complete, else made from PREPARED/layer.tar
    (hash checked) by rename; never changed once complete."""
    folder = Path(cache) / name
    try:
        entry.layer_tar(folder, name)
        return folder
    except (OSError, ValueError):
        pass
    # the layer is a whole tar of tools (55 MB at 6e9556295f), bounded as the job's entry bounds it (layer_tar: entry.CAP);
    # each member stays under entry.FILE_CAP (validate_archive)
    data = regular(prepared / 'layer.tar', entry.CAP)
    if 'tools-permuter-' + entry.sha(data) != name:
        raise ValueError('prepared layer.tar does not match the manifest layer ' + name)
    tmp = Path(tempfile.mkdtemp(prefix='.' + name[:24] + '-', dir=cache))
    try:
        (tmp / 'layer.tar').write_bytes(data)
        os.chmod(tmp / 'layer.tar', 0o644)
        os.chmod(tmp, 0o755)
        if folder.is_symlink() or folder.is_file():
            folder.unlink()
        elif folder.exists():
            shutil.rmtree(folder)
        tmp.rename(folder)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    entry.layer_tar(folder, name)
    return folder


def submit(root, prepared, spec):
    """Private retained input, fixed command, bounded resources, deterministic key."""
    mjs_host.require_caller('tools/permute.sh --collect PREPARATION_ID')
    digest = entry.sha(regular(prepared / 'SHA256SUMS'))
    inline = (prepared / 'layer.tar').is_file()
    manifest, _files = entry.verify(prepared, digest, prepared if inline else None)
    cache = Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'mjs-portable'
    cache.mkdir(parents=True, exist_ok=True)
    portable.prune(cache)
    layer = []
    if manifest.get('layer'):
        if not inline:
            raise ValueError('MJS GAP: portable permuter preparation lacks its layer.tar')
        layer = ['--input', str(layer_folder(cache, prepared, manifest['layer']['name']))]
    staged = Path(tempfile.mkdtemp(prefix='permuter-' + digest + '-', dir=cache))
    for name in ('source.tar', 'entry.sh', 'entry.py', 'manifest.json', 'SHA256SUMS'):
        shutil.copyfile(prepared / name, staged / name)
    options = portable.options(['-d', '--priority', str(mjs_priority.DEFAULT),     # MML's default (m7-mjsdefprio1)
                                '-c', str(spec['cores']), '-m', spec['search_mem'], '-t', str(spec['seconds'] + entry.JOB_SLACK),
                                '-n', 'mml-permute-portable', '--key', f'mml-pm-{spec["rev"]}-{spec["token"]}-search'])
    from run import image_tag  # target.o comes from expected
    filenames.check_inputs(['--input', str(staged), *layer])
    # m7-toollayers1: the tools-permuter layer is its own --input (MJS sends a name it already holds no more)
    reply = subprocess.run(['mjs', 'run', '--portable', "--game-data", "--image", image_tag(), *options, '--input', str(staged),
                            *layer, '--',
                            'sh', staged.name + '/entry.sh', staged.name, digest, 'permuter'],
                           text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    print(reply.stdout, end='', flush=True)
    portable.submitted(staged, reply.returncode, reply.stdout)
    ids = re.findall(r'^(\d{6}-\d{6}-[0-9a-f]{6})$', reply.stdout, re.M)
    if reply.returncode or len(ids) != 1:
        raise ValueError('portable submit unconfirmed; retained input/key, do not submit again until reconciled')
    return ids[0], staged.name
