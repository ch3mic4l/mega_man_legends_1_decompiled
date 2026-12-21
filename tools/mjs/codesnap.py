#!/usr/bin/env python3
"""Publish and verify revision-pinned code outputs; never stage disc resources."""
import argparse
import errno
import fnmatch
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile

sys.path.append(str(Path(__file__).resolve().parents[1]))
import gitrec  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
SNAPSHOTS = Path('/mjs/runs/mml-codesnap')
FORMAT = 2  # v1 permitted LOGO pictures; never reuse those snapshots.
LIMIT = 3 * 1024 ** 3  # below MJS's 4 GiB input-folder limit
MAX_FILE = 64 * 1024 ** 2
REV = re.compile(r'[0-9a-f]{40}')
DIGEST = re.compile(r'[0-9a-f]{64}')
# A split snapshot (m7-gatecode1) holds only what splat writes from the disc-pinned EXE/overlay payloads: the text assembly, the
# full-disassembly split and splat's link metadata. Those change when these inputs change (configure.splat_inputs: the splat
# yaml and its symbol files; the payload bytes are fixed by the disc and the extract recipe) AND when what splat reads from the
# segment C files changes (m7-codesnapkey1): splat's C scan (do_c_func_detection) takes, per C file, the INCLUDE_ASM and
# INCLUDE_RODATA targets (it writes a nonmatchings/*.s only for those) and the functions the C defines (with the INCLUDE_ASM set
# they decide the undefined_*_auto.txt lists). So the digest covers SPLIT_INPUTS plus those three sets per C file (`c_scan`), never
# the rest of the C text: one home producer serves every revision with the same digest. Compiled objects and ELFs are left out:
# the job's ninja rebuilds them from REV's source.
SPLIT_FORMAT = 2  # v1 keyed on SPLIT_INPUTS only and was reused across INCLUDE_ASM sets: retired
SPLIT_INPUTS = ('config/splat.us.*', 'config/symbols.us.*', 'config/units.us.yaml', 'config/overlays.us.yaml',
                'config/disc.us.yaml', 'tools/split_asm.py', 'tools/expected.py', 'tools/extract_ovl.py', 'tools/mmlarc.py',
                'tools/disc', 'requirements.txt')
# the C files splat scans: every splat yaml's src_path is src/main, src/logo or src/ovl/<overlay>
SPLIT_C_DIRS = ('src/main/', 'src/logo/', 'src/ovl/')
# ninja/configure outputs that sit beside splat's .ld scripts; the code-only graph regenerates them
SPLIT_GENERATED = ('.aliases.ld', '.symbols.ld', '.undefined.ld')


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def needs_home(function, unit=None, root=ROOT):
    """Resolve LOGO requests from source text, without building on the caller."""
    if unit and unit.split('/')[0] == 'logo':
        return True
    tokens = set(re.findall(r'[A-Za-z_][A-Za-z_0-9]*', function))
    if any('logo' in token.lower() for token in tokens):
        return True
    return any(tokens & set(re.findall(r'\b(?:func_[0-9A-Fa-f]+|Logo_\w+)\b', path.read_text()))
               for path in (Path(root) / 'src/logo').rglob('*.c'))


def allowed(name):
    """An explicit path AND content-type allow-list, not a suffix-only archive."""
    if not isinstance(name, str):
        return False
    path = PurePosixPath(name)
    if str(path) != name or path.is_absolute() or '\\' in name:
        return False
    if any(p in ('', '.', '..') for p in path.parts):
        return False
    # LOGO's data assembly and linked objects contain the embedded TIM pictures.
    if (name.startswith(('asm/us/logo/', 'expected/split/logo/', 'expected/us/logo/'))
            or name.startswith(('build/us/logo/', 'build/us/logo.'))):
        return False
    return bool(re.fullmatch(
        r'(?:asm/us/(?:main|ovl/[^/]+)/(?:.+\.s|\.splat-stamp)'
        r'|expected/split/[^/]+/(?:asm/.+\.s|\.splat-stamp)'
        r'|expected/us/.+\.o'
        r'|build/us/(?:.+\.(?:o|elf)|(?:ovl/)?[^/]+\.ld|(?:ovl/)?[^/]+\.undefined_(?:funcs|syms)_auto\.txt))', name))


def split_allowed(name):
    """The split-snapshot subset of `allowed`: splat outputs only (no compiled objects, ELFs or generated link scripts)."""
    return (allowed(name) and not name.endswith(('.o', '.elf')) and not name.startswith('expected/us/')
            and not name.endswith(SPLIT_GENERATED))


def split_input(path):
    """Whether a tracked PATH is one of SPLIT_INPUTS (a glob, or a folder and everything below it)."""
    return any(fnmatch.fnmatchcase(path, spec) or path.startswith(spec + '/') for spec in SPLIT_INPUTS)


# splat's C-scan patterns (splat64 0.50.0, segtypes/common/c.py STRIP_C_COMMENTS_RE / C_FUNC_RE), restated here because the
# job entries import this module before any venv exists; tests/test_gatecode.py checks they still equal the pinned splat's.
SPLAT_STRIP_C_COMMENTS = re.compile(r'//.*?$|/\*.*?\*/|\'(?:\\.|[^\\\'])*\'|"(?:\\.|[^\\"])*"', re.DOTALL | re.MULTILINE)
SPLAT_C_FUNC = re.compile(r"^(?:static\s+)?[^\s]+\s+([^\s(]+)\(([^;)]*)\)[^;]+?{", re.MULTILINE)


def c_scan(text):
    """What splat's C scan (CommonSegC.scan; non-legacy INCLUDE_ASM form, as every splat yaml here) reads from one C file:
    the sorted defined functions, INCLUDE_ASM targets and INCLUDE_RODATA targets of the comment-stripped text."""
    text = SPLAT_STRIP_C_COMMENTS.sub(lambda m: ' ' if m.group(0).startswith('/') else m.group(0), text)

    def targets(macro):
        out, start = set(), 0
        while (pos := text.find(macro + '(', start)) != -1:
            start = pos + len(macro) + 1
            depth, end = 0, start
            while True:  # splat's get_close_parenthesis (an unclosed macro fails, as it does in splat)
                if text[end] == '(':
                    depth += 1
                elif text[end] == ')':
                    if depth == 0:
                        break
                    depth -= 1
                end += 1
            args = text[pos:end + 1].split(',')
            if len(args) >= 2:
                out.add(args[1].strip(' )'))
        return sorted(out)

    return sorted({m.group(1) for m in SPLAT_C_FUNC.finditer(text)}), targets('INCLUDE_ASM'), targets('INCLUDE_RODATA')


def c_scan_listing(rev, root=ROOT):
    """One line per segment C file at REV: its path and `c_scan` sets (read from git objects, not the work tree)."""
    entries = gitrec.tree_entries(subprocess.check_output(
        ['git', 'ls-tree', '-r', '-z', '--full-tree', rev, '--', *(d.rstrip('/') for d in SPLIT_C_DIRS)], cwd=root))
    entries = [(e.oid, e.path) for e in entries
               if e.kind == 'blob' and e.path.endswith('.c') and e.path.startswith(SPLIT_C_DIRS)]
    if not entries:
        return b''
    data = subprocess.run(['git', 'cat-file', '--batch'], cwd=root, check=True, capture_output=True,
                          input=''.join(blob + '\n' for blob, _ in entries).encode()).stdout
    out, pos = [], 0
    for blob, path in entries:
        end = data.index(b'\n', pos)
        size = int(data[pos:end].split()[2])
        text = data[end + 1:end + 1 + size].decode('utf-8')
        pos = end + 1 + size + 1
        defined, asm, rodata = c_scan(text)
        out.append(f'{path}\tD:{",".join(defined)}\tA:{",".join(asm)}\tR:{",".join(rodata)}\n')
    return ''.join(sorted(out)).encode()


def split_digest(rev, root=ROOT):
    """SHA-256 of the split inputs' tree entries at REV (`git ls-tree`: mode, blob id, path) and of splat's C scan of the
    segment C files (`c_scan_listing`), with the split format."""
    if not REV.fullmatch(rev):
        raise ValueError('codesnap: expected a full revision')
    # ls-tree does not expand globs: list the tree and match here (a folder entry matches everything below it)
    lines = subprocess.check_output(['git', 'ls-tree', '-r', '--full-tree', rev], cwd=root).splitlines(keepends=True)
    # the digest hashes git's own lines, so it stays the one of the published snapshots
    listing = b''.join(line for line in lines if split_input(gitrec.tree_entries(line, z=False)[0].path))
    if not listing:
        raise ValueError('codesnap: no split inputs at ' + rev)
    return sha256(b'mml-split-%d\n' % SPLIT_FORMAT + listing + b'c-scan\n' + c_scan_listing(rev, root))


def split_snapshot(digest, base=None):
    if not DIGEST.fullmatch(digest):
        raise ValueError('codesnap: expected a split digest')
    return (SNAPSHOTS if base is None else Path(base)) / ('split-' + digest)


def resource_headers(data):
    """Return offsets/types only. Validate TIM block bounds to avoid opcode hits."""
    hits = []
    for match in re.finditer(b'\x10\x00\x00\x00', data):
        start = match.start()
        if start + 8 > len(data):
            continue
        flags = struct.unpack_from('<I', data, start + 4)[0]
        if flags not in (0, 1, 2, 3, 8, 9):
            continue
        pos = start + 8
        valid = True
        for _ in range(2 if flags & 8 else 1):
            if pos + 12 > len(data):
                valid = False
                break
            size, x, y, w, h = struct.unpack_from('<I4H', data, pos)
            if not w or not h or size != 12 + w * h * 2 or pos + size > len(data):
                valid = False
                break
            pos += size
        if valid:
            hits.append({'offset': start, 'size': pos - start, 'kind': 'TIM'})
    for magic in (b'VAGp', b'pBAV', b'VABp', b'pQES', b'SEQp'):
        for match in re.finditer(re.escape(magic), data):
            hits.append({'offset': match.start(), 'size': len(magic), 'kind': magic.decode('ascii')})
    return hits


def validate(name, data):
    if not allowed(name):
        raise ValueError('codesnap: forbidden path: ' + str(name))
    if len(data) > MAX_FILE:
        raise ValueError('codesnap: oversized file: ' + name)
    if name.endswith(('.o', '.elf')):
        # Only little-endian ELF32 MIPS objects/linked code. No disguised BIN/CHD/host executable.
        if (len(data) < 52 or data[:6] != b'\x7fELF\x01\x01'
                or int.from_bytes(data[16:18], 'little') not in (1, 2)
                or int.from_bytes(data[18:20], 'little') != 8):
            raise ValueError('codesnap: not ELF32 MIPS code: ' + name)
        if resource_headers(data):
            raise ValueError('codesnap: picture/audio header in code: ' + name)
    else:
        try:
            content = data.decode('utf-8')
        except UnicodeDecodeError as error:
            raise ValueError('codesnap: non-text generated code: ' + name) from error
        if '\0' in content or re.search(r'(?im)^\s*\.incbin\b', content):
            raise ValueError('codesnap: binary payload reference: ' + name)


def regular_files(folder):
    """Do not follow links, even for directories or metadata files."""
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError('codesnap: missing snapshot or linked directory: ' + str(folder))
    for parent, dirs, files in os.walk(folder, followlinks=False):
        for name in [*dirs, *files]:
            path = Path(parent) / name
            mode = path.lstat().st_mode
            if not (stat.S_ISREG(mode) or stat.S_ISDIR(mode)):
                raise ValueError('codesnap: non-regular input: ' + str(path))
        for name in files:
            yield Path(parent) / name


def check_manifest(manifest, rev, split):
    """A revision snapshot names REV; a split snapshot names its split digest (REV is its producer, any revision)."""
    if manifest.get('format') != FORMAT or not isinstance(manifest.get('files'), dict):
        raise ValueError('codesnap: manifest revision/format mismatch')
    if split is None:
        if manifest.get('rev') != rev or 'split' in manifest:
            raise ValueError('codesnap: manifest revision/format mismatch')
        return allowed
    if (manifest.get('split') != split or manifest.get('split_format') != SPLIT_FORMAT
            or not REV.fullmatch(str(manifest.get('rev')))):
        raise ValueError('codesnap: split snapshot digest mismatch')
    return split_allowed


def verify(folder, rev, digest=None, split=None):
    folder = Path(folder)
    if not REV.fullmatch(rev):
        raise ValueError('codesnap: expected a full revision')
    paths = {p.relative_to(folder).as_posix(): p for p in regular_files(folder)}
    if not {'manifest.json', 'SHA256SUMS'} <= paths.keys():
        raise ValueError('codesnap: incomplete snapshot: ' + str(folder))
    sums = paths['SHA256SUMS'].read_bytes()
    if digest is not None and sha256(sums) != digest:
        raise ValueError('codesnap: SHA256SUMS differs from submitted digest')
    manifest = json.loads(paths['manifest.json'].read_text())
    permitted = check_manifest(manifest, rev, split)
    files = manifest['files']
    if not files or paths.keys() != files.keys() | {'manifest.json', 'SHA256SUMS'}:
        raise ValueError('codesnap: unlisted or missing file')
    expected_sums = ''.join(f'{value}  {name}\n' for name, value in sorted(
        {**files, 'manifest.json': sha256(paths['manifest.json'].read_bytes())}.items()))
    if sums != expected_sums.encode():
        raise ValueError('codesnap: invalid SHA256SUMS')
    total = 0
    for name, value in files.items():
        if not permitted(name) or not re.fullmatch(r'[0-9a-f]{64}', str(value)):
            raise ValueError('codesnap: forbidden manifest entry: ' + name)
        path = paths[name]
        if path.stat().st_size > MAX_FILE:
            raise ValueError('codesnap: oversized file: ' + name)
        data = path.read_bytes()
        total += len(data)
        if total > LIMIT or sha256(data) != value:
            raise ValueError('codesnap: size limit or hash mismatch: ' + name)
        validate(name, data)
    return manifest, sha256(sums)


def snapshot(rev, base=None):
    if not REV.fullmatch(rev):
        raise ValueError('codesnap: expected a full revision')
    return (SNAPSHOTS if base is None else Path(base)) / rev


def metadata(folder, rev, split=None):
    """Host-side metadata only; install verifies the complete payload in the job."""
    folder = Path(folder)
    if not REV.fullmatch(rev):
        raise ValueError('codesnap: expected a full revision')
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError('codesnap: missing snapshot or linked directory')
    for name in ('manifest.json', 'SHA256SUMS'):
        path = folder / name
        if not path.exists():
            raise ValueError('codesnap: incomplete snapshot: ' + str(folder))
        if not stat.S_ISREG(path.lstat().st_mode):
            raise ValueError('codesnap: non-regular metadata: ' + name)
    raw = (folder / 'manifest.json').read_bytes()
    manifest = json.loads(raw)
    permitted = check_manifest(manifest, rev, split)
    files = manifest['files']
    if not files or any(not permitted(name) or not re.fullmatch(r'[0-9a-f]{64}', str(value))
                        for name, value in files.items()):
        raise ValueError('codesnap: forbidden manifest entry')
    sums = (folder / 'SHA256SUMS').read_bytes()
    expected = ''.join(f'{value}  {name}\n' for name, value in sorted(
        {**files, 'manifest.json': sha256(raw)}.items())).encode()
    if sums != expected:
        raise ValueError('codesnap: invalid SHA256SUMS')
    return manifest, sha256(sums)


def available(rev):
    path = snapshot(rev)
    if not path.exists():
        return False
    metadata(path, rev)  # Payload verification belongs to install, inside the job.
    return True


def resolve(rev, root=ROOT):
    """(folder, SHA256SUMS digest, route) for a code-only job at REV: the revision's own snapshot, else the split snapshot of
    REV's split digest (host metadata only; the job verifies the payload and recomputes the digest from its checkout).
    None when neither exists."""
    folder = snapshot(rev)
    if folder.exists():
        return folder, metadata(folder, rev)[1], 'revision'
    try:
        split = split_digest(rev, root)
    except subprocess.CalledProcessError:
        return None  # REV is not in this repository: no split inputs to match
    folder = split_snapshot(split)
    if folder.exists():
        return folder, metadata(folder, rev, split)[1], 'split'
    return None


def code_only_available(rev, root=ROOT):
    """Whether REV has a usable revision or matching split snapshot (metadata only)."""
    return resolve(rev, root) is not None


def publish(checkout, rev, base=None, split=None):
    """Publish the revision snapshot of REV, or with SPLIT (REV's split digest) the split snapshot every revision of that
    digest reuses."""
    checkout = Path(checkout)
    destination = snapshot(rev, base) if split is None else split_snapshot(split, base)
    permitted = allowed if split is None else split_allowed
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists():
        verify(destination, rev if split is None else json.loads((destination / 'manifest.json').read_text())['rev'],
               split=split)
        return destination
    temporary = Path(tempfile.mkdtemp(prefix='.' + (rev if split is None else 'split-' + split) + '-',
                                      dir=destination.parent))
    try:
        files = {}
        total = 0
        for prefix in ('asm/us', 'expected/split', 'expected/us', 'build/us'):
            source = checkout / prefix
            for parent, dirs, names in os.walk(source, followlinks=False):
                if Path(parent).is_symlink() or any((Path(parent) / d).is_symlink() for d in dirs):
                    raise ValueError('codesnap: linked generated directory')
                for name in sorted(names):
                    path = Path(parent) / name
                    relative = path.relative_to(checkout).as_posix()
                    if not permitted(relative):
                        continue  # raw EXEs, overlay BINs, rebuilt archives/discs are deliberately excluded
                    if not stat.S_ISREG(path.lstat().st_mode) or path.stat().st_size > MAX_FILE:
                        raise ValueError('codesnap: non-regular/oversized code: ' + relative)
                    data = path.read_bytes()
                    validate(relative, data)
                    total += len(data)
                    if total > LIMIT:
                        raise ValueError('codesnap: snapshot exceeds input-folder limit')
                    target = temporary / relative
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(data)
                    files[relative] = sha256(data)
        record = {'format': FORMAT, 'rev': rev, 'files': files}
        if split is not None:
            record.update(split=split, split_format=SPLIT_FORMAT)
        manifest = json.dumps(record, sort_keys=True, indent=2) + '\n'
        (temporary / 'manifest.json').write_text(manifest)
        sums = {**files, 'manifest.json': sha256(manifest.encode())}
        (temporary / 'SHA256SUMS').write_text(''.join(f'{v}  {k}\n' for k, v in sorted(sums.items())))
        verify(temporary, rev, split=split)
        os.chmod(temporary, 0o755)
        try:
            temporary.rename(destination)
        except OSError as error:
            if error.errno not in (errno.EEXIST, errno.ENOTEMPTY):
                raise
            # Another producer atomically published this nonempty revision.
            # It may use a different mapped UID; no shared writable lock is needed.
            verify(destination, rev if split is None else json.loads((destination / 'manifest.json').read_text())['rev'],
                   split=split)
    finally:
        if temporary.exists():
            shutil.rmtree(temporary)
    return destination


def install(folder, checkout, rev, digest, split=False):
    """Install a verified snapshot into the job's checkout of REV. With SPLIT the folder is a split snapshot: its digest must
    equal the one recomputed here from the checkout itself (a host-side claim is never trusted)."""
    checkout = Path(checkout)
    computed = None
    if split:
        computed = split_digest(rev, checkout)
        if Path(folder).name != 'split-' + computed:
            raise ValueError('codesnap: split snapshot does not match the checkout\'s split inputs')
        producer = json.loads((Path(folder) / 'manifest.json').read_text()).get('rev')
        manifest, digest = verify(folder, str(producer), digest, split=computed)
    else:
        manifest, digest = verify(folder, rev, digest)
    if any((checkout / name).exists() for name in ('disks', 'extract', 'assets')):
        raise ValueError('codesnap: code-only checkout contains game resources')
    for name in manifest['files']:
        target = checkout / name
        if target.is_symlink() or any(p.is_symlink() for p in target.parents if p != checkout.parent):
            raise ValueError('codesnap: linked installation destination')
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(Path(folder) / name, target)
    marker = checkout / 'build/us/.codesnap.json'
    marker.write_text(json.dumps({'rev': rev, 'digest': digest, **({'split': computed} if split else {})}) + '\n')
    return manifest


def require_checkout(checkout=ROOT):
    checkout = Path(checkout)
    marker = checkout / 'build/us/.codesnap.json'
    if not marker.is_file() or marker.is_symlink():
        raise ValueError('codesnap: code-only configure requires a verified snapshot installation')
    rev = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=checkout, text=True).strip()
    if json.loads(marker.read_text()).get('rev') != rev:
        raise ValueError('codesnap: installed snapshot revision differs from checkout')
    if any((checkout / n).exists() for n in ('disks', 'extract', 'assets')):
        raise ValueError('codesnap: code-only checkout contains game resources')
    return rev


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('action', choices=('produce', 'verify', 'produce-split', 'verify-split'))
    ap.add_argument('--rev', required=True)
    args = ap.parse_args()
    if args.action in ('produce-split', 'verify-split'):
        split = split_digest(args.rev)
        if args.action == 'produce-split':
            head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
            if head != args.rev or os.environ.get('MML_CODE_ONLY'):
                raise ValueError('codesnap: producer requires the requested normal home checkout')
            subprocess.run(['git', 'diff', '--exit-code', 'HEAD', '--'], cwd=ROOT, check=True)
            # configure runs splat (asm/us, link metadata); `expected` adds the full-disassembly split
            subprocess.run(['make', 'expected'], cwd=ROOT, check=True)
            folder = publish(ROOT, args.rev, split=split)
        else:
            folder = split_snapshot(split)
        manifest, digest = verify(folder, json.loads((folder / 'manifest.json').read_text())['rev'], split=split)
        print(f'codesnap: split={split} producer={manifest["rev"]} files={len(manifest["files"])} SHA256SUMS={digest} '
              f'path={folder}')
        return
    if args.action == 'produce':
        head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
        if head != args.rev or os.environ.get('MML_CODE_ONLY'):
            raise ValueError('codesnap: producer requires the requested normal home checkout')
        subprocess.run(['git', 'diff', '--exit-code', 'HEAD', '--'], cwd=ROOT, check=True)
        untracked = subprocess.check_output(['git', 'ls-files', '--others', '--exclude-standard', '--',
                                            'src', 'include', 'config', 'tools', 'configure.py'], cwd=ROOT)
        if untracked:
            raise ValueError('codesnap: untracked source inputs')
        subprocess.run(['make', 'all', 'expected'], cwd=ROOT, check=True)
        folder = publish(ROOT, args.rev)
    else:
        folder = snapshot(args.rev)
    manifest, digest = verify(folder, args.rev)
    print(f'codesnap: rev={args.rev} files={len(manifest["files"])} SHA256SUMS={digest} path={folder}')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
